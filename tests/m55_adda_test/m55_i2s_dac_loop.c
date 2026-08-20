#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_cache.h"
#include "hal_codec.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "audioflinger.h"
#include "m55_dma_audio_sync.h"
#include "cqueue.h"

//#undef DMA_AUDIO_SYNC_CLOCK
//#define AF_DEBUG
#ifdef AF_DEBUG
#define AF_TRACE(attr, str, ...)      TRACE(attr, str, ##__VA_ARGS__)
#else
#define AF_TRACE(attr, str, ...)
#endif

#ifdef DMA_AUDIO_SYNC_CLOCK
#ifndef __AUDIO_RESAMPLE__
#error "AUDIO_RESAMPLE should be enabled for DMA_AUDIO_SYNC_CLOCK !!"
#endif
#endif

#define POSSIBLY_UNUSED                   __attribute__((unused))
#ifndef ALIGN4
#define ALIGN4                            __attribute__((aligned(4)))
#endif

#define TDM_SLAVE                         1
#define I2S_LOOP_SAMPLE_RATE              AUD_SAMPRATE_96000
#define I2S0_AUD_STREAM_ID                AUD_STREAM_ID_1
#define MIDDLE_BUFFER_SIZE                (1536)
#define I2S_BUFFER_SIZE                   (MIDDLE_BUFFER_SIZE)
#define DAC_BUFFER_SIZE                   (MIDDLE_BUFFER_SIZE)
#define I2S_LOOP_OUTPUT_QUEUE_BUFFER_SIZE (MIDDLE_BUFFER_SIZE*4)
/* TDM data format */
#define M55_AUDIO_TDM_ALIGN                AUD_DATA_ALIGN_I2S
#define M55_AUDIO_TDM_FS_EDGE              AUD_FS_FIRST_EDGE_POS
#define M55_AUDIO_TDM_FS_CYCLES            1

static SRAM_BSS_LOC uint8_t ALIGN4 i2s0_capture_buffer[I2S_BUFFER_SIZE];
static SRAM_BSS_LOC uint8_t ALIGN4 i2s0_playback_buffer[I2S_BUFFER_SIZE];
static CQueue i2s0_loop_output_queue;
static SRAM_BSS_LOC uint8_t ALIGN4 i2s0_loop_output_queue_buf[I2S_LOOP_OUTPUT_QUEUE_BUFFER_SIZE];
static POSSIBLY_UNUSED enum AUD_BITS_T  g_cap_samp_bits = 24;
static enum AUD_STREAM_USE_DEVICE_T dma_aud_sync_device[AUD_STREAM_NUM] = {0};

void hal_codec_sw_sync_low_latency_enable(uint32_t intv_us);
void hal_codec_trigger_by_ws_enable(void);
void hal_codec_trigger_by_ws_disable(void);
void hal_codec_timer_set_ws_trigger_cnt(uint32_t cnt);
void hal_codec_set_event_trigger_callback(HAL_CODEC_EVENT_TRIGGER_CALLBACK callback);
int hal_codec_timer_trig_i2s_enable(enum HAL_CODEC_TIMER_TRIG_MODE_T mode, uint32_t ticks, bool periodic);
int hal_codec_timer_trig_i2s_disable(void);
void hal_i2s_ws_codec_enable(enum HAL_I2S_ID_T id);
void hal_i2s_ws_codec_disable(enum HAL_I2S_ID_T id);

static bool is_codec_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    bool codec_device = false;

    if ((device == AUD_STREAM_USE_INT_CODEC)
        || (device == AUD_STREAM_USE_INT_CODEC2)
#ifdef CHIP_SUBSYS_BTH
        || (device == AUD_STREAM_USE_INT_CODEC3)
#endif
        || 0) {
        codec_device = true;
    }
    return codec_device;
}

static bool is_tdm_master_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    bool tdm_device = false;

    if ((device == AUD_STREAM_USE_TDM0_MASTER)
        ||(device == AUD_STREAM_USE_TDM1_MASTER)) {
        tdm_device = true;
    }
    return tdm_device;
}

static bool is_tdm_slave_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    bool tdm_device = false;

    if ((device == AUD_STREAM_USE_TDM0_SLAVE)
        || (device == AUD_STREAM_USE_TDM1_SLAVE) ||(AUD_STREAM_USE_I2S0_SLAVE) ) {
        tdm_device = true;
    }
    return tdm_device;
}

static void i2s_codec_sync_timer_callback(void)
{
    static uint32_t old_time = 0, old_codec_time = 0;
    static uint32_t irq_cnt = 0;

    POSSIBLY_UNUSED uint32_t time, codec_time, diff_time;

    irq_cnt++;

    time = hal_fast_sys_timer_get();
    if (old_time == 0) {
        old_time = time;
    }

    codec_time = hal_codec_timer_get();
    diff_time = codec_time - old_codec_time;
    old_codec_time = codec_time;

#if defined(DAUD_HOST_DBG_SYNC_VERBOSE) && (DAUD_HOST_DBG_SYNC_VERBOSE > 0)
    if ((irq_cnt % 500) == 0) {
        TRACE(0, "[SYNC_TIMER]: cnt=%d, period=%d, codec_time=%d, diff_time=%d",
            irq_cnt, FAST_TICKS_TO_US(time-old_time),codec_time,diff_time);
    }
#elif defined(DAUD_HOST_DBG_SYNC_VERBOSE) && (DAUD_HOST_DBG_SYNC_VERBOSE > 1)
    TRACE(0, "[SYNC_TIMER]: cnt=%d, period=%d, codec_time=%d, diff_time=%d",
        irq_cnt, FAST_TICKS_TO_US(time-old_time),codec_time,diff_time);
#endif

    old_time = time;
}

static uint32_t calc_tdm_ws_trigger_cnt(struct AF_STREAM_CONFIG_T *cfg)
{
#define WS_TRIGGER_CNT 16384
    uint32_t trig_cnt = WS_TRIGGER_CNT;

    return trig_cnt;
}

static int dma_audio_device_sync_start(void)
{
    enum AUD_STREAM_USE_DEVICE_T play_device, cap_device;

    play_device = dma_aud_sync_device[AUD_STREAM_PLAYBACK];
    cap_device = dma_aud_sync_device[AUD_STREAM_PLAYBACK];

    TRACE(1, "[%s]:", __func__);

    if (is_codec_device(play_device) && is_codec_device(cap_device)) {
        // CODEC ADC capture --> CODEC DAC play
        hal_codec_sw_sync_low_latency_enable(0);
    }
    else if (is_codec_device(play_device) && is_tdm_slave_device(cap_device)) {
        // I2S recv --> CODEC DAC play
        if (play_device == AUD_STREAM_USE_INT_CODEC) {
            hal_codec_sw_sync_play_enable();
        } else if (play_device == AUD_STREAM_USE_INT_CODEC2) {
            hal_codec_sw_sync_play2_enable();
#ifdef CHIP_SUBSYS_BTH
        } else if (play_device == AUD_STREAM_USE_INT_CODEC3) {
            hal_codec_sw_sync_play3_enable();
#endif
        } else {
            ASSERT(false, "[%s]: Bad play_device=%d", __func__, play_device);
        }
    }
    else if (is_tdm_master_device(play_device) && is_codec_device(cap_device)) {
        // CODEC ADC capture  --> I2S send
        if (play_device == AUD_STREAM_USE_INT_CODEC) {
            hal_codec_sw_sync_cap_enable();
        } else if (play_device == AUD_STREAM_USE_INT_CODEC2) {
            hal_codec_sw_sync_cap2_enable();
        } else {
            ASSERT(false, "[%s]: Bad cap_device=%d", __func__, play_device);
        }
    }
    else {
        ASSERT(false ,"[%s]: Bad cap_device=%d, play_device=%d", __func__, cap_device, play_device);
    }
    return 0;
}

static void dump_af_stream_cfg(int id, int stream, struct AF_STREAM_CONFIG_T *cfg)
{
    TRACE(1, "[af_stream_cfg][%d][%d]: cfg=%x", id, stream, (int)cfg);
    TRACE(1, "sample_rate         =%d",  cfg->sample_rate);
    TRACE(1, "bits                =%d", cfg->bits);
    TRACE(1, "channel_map         =%x", cfg->channel_map);
    TRACE(1, "channel_num         =%d", cfg->channel_num);
    TRACE(1, "device              =%d", cfg->device);
    TRACE(1, "vol                 =%d", cfg->vol);
    TRACE(1, "io_path             =%d", cfg->io_path);
    TRACE(1, "data_ptr            =%x", (int)cfg->data_ptr);
    TRACE(1, "data_size           =%d", cfg->data_size);
    TRACE(1, "data_handler        =%x", (int)cfg->handler);
    TRACE(1, "------------end");
}

static int dma_audio_i2s_trig_codec_enable(enum AUD_STREAM_T stream,
    struct AF_STREAM_CONFIG_T *cfg, bool enable)
{
    enum AUD_STREAM_USE_DEVICE_T cap_device, play_device;
    enum HAL_I2S_ID_T i2s_id;

    ASSERT((stream == AUD_STREAM_CAPTURE), "[%s]: Bad stream %d", __func__, stream);

    play_device = dma_aud_sync_device[AUD_STREAM_PLAYBACK];
    cap_device = dma_aud_sync_device[AUD_STREAM_CAPTURE];

    if (cap_device == AUD_STREAM_USE_TDM0_SLAVE) {
        i2s_id = HAL_I2S_ID_0;
    } else if (cap_device == AUD_STREAM_USE_TDM1_SLAVE) {
        i2s_id = HAL_I2S_ID_1;
    } else {
        ASSERT(false, "[%s]: Bad cap_device=%d", __func__, cap_device);
    }

    TRACE(1, "[%s]: stream=%d, enable=%d, play_device=%d, cap_device=%d",
        __func__, stream, enable, play_device, cap_device);

    // capture stream: the I2S TRIGGER CODEC ADC
    // I2S_SLAVE receive --> CODEC_ADC playback
    if (enable) {
        uint32_t ws_trig_cnt = 0;

        ASSERT(cap_device == cfg->device, "[%s]: Bad cap_device=%d, cfg->device=%d",
            __func__, cap_device, cfg->device);

        if (!is_tdm_slave_device(cap_device)) {
            ASSERT(false, "[%s]: Not tdm slave cap_device=%d", __func__, cap_device);
        }

        // enable BT trigger CODEC DAC mode
        af_codec_sync_device_config(play_device, AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);

        // select I2S WS trigger CODEC
        hal_codec_trigger_by_ws_enable();

        // enable I2S WS trigger CODEC
        hal_i2s_ws_codec_enable(i2s_id);

        /* setup CODEC TIMER param */
        // set trigger interval
        ws_trig_cnt = calc_tdm_ws_trigger_cnt(cfg);
        TRACE(1, "ws_trig_cnt=%d", ws_trig_cnt);
        hal_codec_timer_set_ws_trigger_cnt(ws_trig_cnt);
//        hal_codec_trigger_delay_cnt_by_ws(cnt);
        // setup trigger callback
#ifndef DMA_AUDIO_NO_CODEC_TIMER_IRQ
        hal_codec_set_event_trigger_callback(i2s_codec_sync_timer_callback);
#endif
        // enable trigger DAC mode
        hal_codec_timer_trig_i2s_enable(HAL_CODEC_TIMER_TRIG_MODE_DAC, 0, false);

    } else {
        hal_codec_timer_trig_i2s_disable();
        hal_codec_set_event_trigger_callback(NULL);
        hal_codec_trigger_by_ws_disable();

        hal_i2s_ws_codec_disable(i2s_id);
        af_codec_sync_device_config(play_device, AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
    }
    return 0;
}

static int dma_audio_device_sync_open(enum AUD_STREAM_T stream, struct AF_STREAM_CONFIG_T *cfg)
{
    enum AUD_STREAM_USE_DEVICE_T device = cfg->device;

    dma_aud_sync_device[stream] = device;

    if (stream == AUD_STREAM_PLAYBACK) {
        if (is_codec_device(device)) {
            if (device == AUD_STREAM_USE_INT_CODEC) {
                hal_codec_sw_sync_play_open();
            } else if (device == AUD_STREAM_USE_INT_CODEC2) {
                hal_codec_sw_sync_play2_open();
#ifdef CHIP_SUBSYS_BTH
            } else if (device == AUD_STREAM_USE_INT_CODEC3) {
                hal_codec_sw_sync_play3_open();
#endif
            } else {
                ASSERT(false, "[%s][%d]: Bad playback codec device=%d",
                    __func__, __LINE__, device);
            }
#if defined(DMA_AUDIO_USE_TDM0_MASTER) || defined(DMA_AUDIO_USE_TDM1_MASTER)
        } else if (is_tdm_master_device(device)) {
            dma_audio_codec_trig_i2s_enable(stream, cfg, true);
#endif
        } else {
            ASSERT(false, "[%s]: Bad playback device=%d", __func__, device);
        }
        TRACE(1, "[%s]: playback device(%d)", __func__, device);
    } else {
        if (is_codec_device(device)) {
            if (device == AUD_STREAM_USE_INT_CODEC) {
                hal_codec_sw_sync_cap_open();
#ifdef CHIP_SUBSYS_BTH
            } else if (device == AUD_STREAM_USE_INT_CODEC2) {
                hal_codec_sw_sync_cap2_open();
#endif
            } else {
                ASSERT(false, "[%s][%d]: Bad capture codec device=%d",
                    __func__, __LINE__, device);
            }
#if defined(DMA_AUDIO_USE_TDM0_SLAVE) || defined(DMA_AUDIO_USE_TDM1_SLAVE)
        } else if (is_tdm_slave_device(device)) {
            dma_audio_i2s_trig_codec_enable(stream, cfg, true);
#endif
        } else {
            ASSERT(false, "[%s]: Bad capture device=%d", __func__, device);
        }
        TRACE(1, "[%s]: capture device(%d)", __func__, device);
    }
    return 0;
}

static uint32_t i2s0_input_cb(uint8_t *buf, uint32_t len)
{
    uint32_t queue_len = 0;
    uint32_t old_queue_len = 0;
    static uint32_t index = 0;

#ifdef DMA_AUDIO_SYNC_CLOCK
    m55_dma_audio_stream_sync_callback(I2S0_AUD_STREAM_ID, AUD_STREAM_CAPTURE);
#endif
    old_queue_len = LengthOfCQueue(&i2s0_loop_output_queue);
    if (CQ_OK != EnCQueue(&i2s0_loop_output_queue, buf, len))
    {
        TRACE(0,"adc en queue error.");
    }
    queue_len = LengthOfCQueue(&i2s0_loop_output_queue);

    AF_TRACE(0,"[INPUT] old_len = %d, queue_len = %d, len = %d, index = 0x%x",
            old_queue_len, queue_len, len, index++);

    return len;
}

static uint32_t i2s0_output_cb(uint8_t *buf, uint32_t len)
{
    uint32_t queue_len = 0;
    uint32_t old_queue_len = 0;
    static uint32_t index = 0;

#ifdef DMA_AUDIO_SYNC_CLOCK
    m55_dma_audio_stream_sync_callback(I2S0_AUD_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
    memset(buf, 0, len);
    old_queue_len = LengthOfCQueue(&i2s0_loop_output_queue);
    if (CQ_OK != PullCQueue(&i2s0_loop_output_queue, buf, len))
    {
        TRACE(0,"dac PULL queue error.");
    }
    queue_len = LengthOfCQueue(&i2s0_loop_output_queue);
    AF_TRACE(0,"[OUTPUT] old_len = %d queue_len = %d len = %d, index = 0x%x",
            old_queue_len, queue_len, len, index++);

    return len;
}

static void i2s_loopback_test(uint8_t mode, enum AUD_STREAM_USE_DEVICE_T in_dev, enum AUD_STREAM_USE_DEVICE_T out_dev)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    uint32_t ret;

    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
    InitCQueue(&i2s0_loop_output_queue, I2S_LOOP_OUTPUT_QUEUE_BUFFER_SIZE, (CQItemType *)i2s0_loop_output_queue_buf);

    if(mode == 1)
    {
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits = AUD_BITS_24;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 /*| AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH3*/);
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.sample_rate = I2S_LOOP_SAMPLE_RATE;
        stream_cfg.vol = 20;
        stream_cfg.device = out_dev;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = i2s0_output_cb;
        stream_cfg.data_ptr = i2s0_playback_buffer;
        stream_cfg.data_size = DAC_BUFFER_SIZE;
        dump_af_stream_cfg(I2S0_AUD_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ret = af_stream_open(I2S0_AUD_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        TRACE(1, "%s: af_stream_open(playback) = %d", __func__, ret);
#ifdef DMA_AUDIO_SYNC_CLOCK
        struct AUD_STREAM_SYNC_CONFIG_T sync_cfg;

        sync_cfg.sample_rate = stream_cfg.sample_rate;
        sync_cfg.bits = stream_cfg.bits;
        sync_cfg.channel_num = stream_cfg.channel_num;
        sync_cfg.data_ptr = stream_cfg.data_ptr;
        sync_cfg.data_size = stream_cfg.data_size;
        sync_cfg.pair_id = I2S0_AUD_STREAM_ID;
        sync_cfg.pair_stream = AUD_STREAM_CAPTURE;
        m55_dma_audio_stream_sync_open(I2S0_AUD_STREAM_ID, AUD_STREAM_PLAYBACK, &sync_cfg);
        m55_dma_audio_stream_sync_start(I2S0_AUD_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits = AUD_BITS_24;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 /*| AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH3*/);
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.sample_rate = I2S_LOOP_SAMPLE_RATE;
        stream_cfg.vol = 13;
        stream_cfg.device = in_dev;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = i2s0_input_cb;
        stream_cfg.data_ptr = i2s0_capture_buffer;
        stream_cfg.data_size = I2S_BUFFER_SIZE;
#if TDM_SLAVE
        if (is_tdm_slave_device(in_dev)) {
            if (g_cap_samp_bits == AUD_BITS_24) {
                g_cap_samp_bits = AUD_BITS_32;
            }
            stream_cfg.sync_start = false;
            stream_cfg.slot_cycles = g_cap_samp_bits;
            stream_cfg.align       = M55_AUDIO_TDM_ALIGN;
            stream_cfg.fs_edge     = M55_AUDIO_TDM_FS_EDGE;
            stream_cfg.fs_cycles   = M55_AUDIO_TDM_FS_CYCLES;
        }
#endif
        dump_af_stream_cfg(I2S0_AUD_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ret = af_stream_open(I2S0_AUD_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        TRACE(1, "%s: af_stream_open(capture) = %d", __func__, ret);
#ifdef DMA_AUDIO_SYNC_CLOCK
        sync_cfg.sample_rate = stream_cfg.sample_rate;
        sync_cfg.bits = stream_cfg.bits;
        sync_cfg.channel_num = stream_cfg.channel_num;
        sync_cfg.data_ptr = stream_cfg.data_ptr;
        sync_cfg.data_size = stream_cfg.data_size;
        sync_cfg.pair_id = I2S0_AUD_STREAM_ID;
        sync_cfg.pair_stream = AUD_STREAM_PLAYBACK;
        m55_dma_audio_stream_sync_open(I2S0_AUD_STREAM_ID, AUD_STREAM_CAPTURE, &sync_cfg);
        m55_dma_audio_stream_sync_start(I2S0_AUD_STREAM_ID, AUD_STREAM_CAPTURE);
#endif

        ret = af_stream_start(I2S0_AUD_STREAM_ID, AUD_STREAM_PLAYBACK);
        TRACE(1, "%s: af_stream_start(playback) = %d", __func__, ret);
        ret = af_stream_start(I2S0_AUD_STREAM_ID, AUD_STREAM_CAPTURE);
        TRACE(1, "%s: af_stream_start(capture) = %d", __func__, ret);
    } else {

    }
}

int m55_i2s_loopback_test(void)
{
    af_open();
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_1, HAL_CMU_FREQ_390M);
#if TDM_SLAVE
    i2s_loopback_test(1, AUD_STREAM_USE_TDM0_SLAVE, AUD_STREAM_USE_INT_CODEC);
#else
    i2s_loopback_test(1, AUD_STREAM_USE_I2S0_SLAVE, AUD_STREAM_USE_INT_CODEC);
#endif
}