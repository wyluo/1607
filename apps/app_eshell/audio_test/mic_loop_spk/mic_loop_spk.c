#include "audioflinger.h"
#include "stdlib.h"
#include "string.h"
#include "hal_trace.h"
#include "hal_location.h"
#include "cqueue.h"
#include "eshell.h"
#include "app_eshell.h"

#define AUDIO_USE_DEVICE_I2S            0
#define AUDIO_STREAM_CH                 AUD_STREAM_ID_0
#define AUDIO_CH_NUM                    AUD_CHANNEL_NUM_2
#define AUDIO_INTERVAL                  2 // ms
#define AUDIO_SAMPLE_BITS               (AUD_BITS_24)
#define AUDIO_SAMPLE_BYTES              (2 * ((AUDIO_SAMPLE_BITS + 8) / 16))
#define AUDIO_SAMPLE_RATE               AUD_SAMPRATE_48000
#define MIDDLE_BUFFER_SIZE              ((AUD_SAMPRATE_48000/1000) * AUDIO_SAMPLE_BYTES * AUDIO_CH_NUM * AUDIO_INTERVAL)
#define ADC_BUFFER_SIZE                 (MIDDLE_BUFFER_SIZE * 2)
#define DAC_BUFFER_SIZE                 (MIDDLE_BUFFER_SIZE * 2)
#define ADC_LOOP_DAC_QUEUE_BUFFER_SIZE  (MIDDLE_BUFFER_SIZE * 4)

static SRAM_BSS_LOC uint8_t adc_loop_dac_queue_buf[ADC_LOOP_DAC_QUEUE_BUFFER_SIZE];
static SRAM_BSS_LOC uint8_t adc_buffer[ADC_BUFFER_SIZE];
static SRAM_BSS_LOC uint8_t dac_buffer[DAC_BUFFER_SIZE];

static CQueue adc_loop_dac_queue;

POSSIBLY_UNUSED static const int16_t tone_1k_samp_48k[] = {
    0,
    3422,
    6785,
    10032,
    13107,
    15958,
    18536,
    20797,
    22702,
    24219,
    25321,
    25990,
    26214,
    25990,
    25321,
    24219,
    22702,
    20797,
    18536,
    15958,
    13107,
    10032,
    6785,
    3422,
    0,
    -3422,
    -6785,
    -10032,
    -13107,
    -15958,
    -18536,
    -20797,
    -22702,
    -24219,
    -25321,
    -25990,
    -26214,
    -25990,
    -25321,
    -24219,
    -22702,
    -20797,
    -18536,
    -15958,
    -13107,
    -10032,
    -6785,
    -3422,
};

POSSIBLY_UNUSED static int16_t get_one_sample_of_1k_tone(void)
{
    static uint32_t offset_of_1k_tone = 0;
    int16_t sample = tone_1k_samp_48k[offset_of_1k_tone];
    uint32_t total_tone_sample_count = sizeof(tone_1k_samp_48k) / sizeof(int16_t);
    offset_of_1k_tone++;
    if (offset_of_1k_tone == total_tone_sample_count)
    {
        offset_of_1k_tone = 0;
    }
    return sample;
}

POSSIBLY_UNUSED static void replace_1k_tone(int16_t *buf, uint32_t len, uint8_t ch_num)
{
    uint32_t remain_sample_count;
    uint32_t offset = 0;
    int16_t sample = 0;

    if (ch_num == 2)
    {
        remain_sample_count = len / sizeof(int16_t) / 2;
        while (remain_sample_count)
        {
            sample = get_one_sample_of_1k_tone();
            buf[offset++] = sample;
            buf[offset++] = sample;
            remain_sample_count--;
        }
        return;
    }

    if (ch_num == 1)
    {
        remain_sample_count = len / sizeof(int16_t);
        while (remain_sample_count)
        {
            sample = get_one_sample_of_1k_tone();
            buf[offset++] = sample;
            remain_sample_count--;
        }
        return;
    }
}

static uint32_t adc_cb(uint8_t *buf, uint32_t len)
{
    static uint32_t adc_cb_count = 0;
    POSSIBLY_UNUSED uint32_t queue_len = 0;

    if (CQ_OK != EnCQueue(&adc_loop_dac_queue, buf, len)) {
        TRACE(0,"adc en queue error.");
    }
    queue_len = LengthOfCQueue(&adc_loop_dac_queue);
    if (adc_cb_count++ % 100 == 0) {
        TRACE(0,"[adc_cb] queue_len = %d len:%d", queue_len, len);
    }

    return len;
}

static uint32_t dac_cb(uint8_t *buf, uint32_t len)
{
    static uint32_t dac_cb_count = 0;
    POSSIBLY_UNUSED uint32_t queue_len = 0;

    // memset(buf, 0, len);

#if 0
    replace_1k_tone((int16_t*)buf, len, 2);
#else
    if (CQ_OK != PeekCQueueToBuf(&adc_loop_dac_queue, buf, len)) {
        TRACE(0,"dac peek queue error.");
    }
    if (CQ_OK != DeCQueue(&adc_loop_dac_queue, NULL, len)) {
        TRACE(0,"dac de queue error.");
    }
    queue_len = LengthOfCQueue(&adc_loop_dac_queue);
    if (dac_cb_count++ % 100 == 0) {
        TRACE(0,"[dac_cb] queue_len = %d len:%d", queue_len, len);
    }
#endif
    return len;
}

void adc_loop_dac_test(int on)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    static uint8_t q_inited = 0;

    TRACE(0,"%s, sample_rate = %d", __func__, AUDIO_SAMPLE_RATE);
    if (on) {
        if (!q_inited) {
            InitCQueue(&adc_loop_dac_queue, ADC_LOOP_DAC_QUEUE_BUFFER_SIZE, (CQItemType *)adc_loop_dac_queue_buf);
            q_inited = 1;
        }
        // enable adc
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH1 | AUD_CHANNEL_MAP_CH0);
        stream_cfg.channel_num = AUDIO_CH_NUM;
        stream_cfg.sample_rate = AUDIO_SAMPLE_RATE;
        stream_cfg.vol = 12;
#if AUDIO_USE_DEVICE_I2S
        stream_cfg.device = AUD_STREAM_USE_I2S1_MASTER;
#else
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
#endif
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = adc_cb;
        stream_cfg.data_ptr = adc_buffer;
        stream_cfg.data_size = ADC_BUFFER_SIZE;
        af_stream_open(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE, &stream_cfg);
        af_stream_start(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE);

        // enable dac
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        stream_cfg.channel_num = AUDIO_CH_NUM;
        stream_cfg.sample_rate = AUDIO_SAMPLE_RATE;
        stream_cfg.vol = 12;
#if AUDIO_USE_DEVICE_I2S
        stream_cfg.device = AUD_STREAM_USE_I2S1_MASTER;
#else
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
#endif
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = dac_cb;
        stream_cfg.data_ptr = dac_buffer;
        stream_cfg.data_size = DAC_BUFFER_SIZE;
        af_stream_open(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK, &stream_cfg);
        af_stream_start(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK);
    } else {
        af_stream_stop(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK);
        af_stream_stop(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE);
        af_stream_close(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK);
        af_stream_close(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE);
    }
}


static void app_audio_loop_test(int argc, char *argv[])
{
    static int audio_on = 0;
    if (argc >=2) {
        audio_on = atoi(argv[1]);
    } else {
        audio_on = !audio_on;
    }
    adc_loop_dac_test(audio_on);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "audio_loop_test", "none", app_audio_loop_test);
