#include "bt_sco_chain.h"
#include "speech_memory.h"
#include "speech_utils.h"
#include "hal_trace.h"
#include "audio_dump.h"
#include "bt_sco_chain_cfg.h"
#include "bt_sco_chain_tuning.h"
#include "speech_cfg.h"
#include "hw_dac_drc.h"

#if defined(SCO_CP_ACCEL)
#include "hal_location.h"
#include "bt_sco_chain_cp.h"
#endif

#if defined(SPEECH_ALGO_DSP)
#include "bt_sco_chain_mcpp.h"
#endif

#if defined(SPEECH_ALGO_DSP_TEST)
#include "speech_algo_dsp_test.h"
#endif

#include "audio_manager.h"
#include "app_bt_media_manager.h"

// #define BT_SCO_CHAIN_AUDIO_DUMP
// #define SPEEHC_THIRDPARTY_REFRAME
#define SPEECH_RX_NS2FLOAT_CORE 0
#define BT_SCO_LOW_RAM

#define SPEECH_TX_CH_NUM            (SPEECH_CODEC_CAPTURE_CHANNEL_NUM)

#ifndef CODEC_OUTPUT_DEV
#define CODEC_OUTPUT_DEV                    CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV
#endif

#if defined(SPEECH_TX_24BIT)
typedef int     SPEECH_PCM_T;
#else
typedef short   SPEECH_PCM_T;
#endif

SPEECH_PCM_T *aec_echo_buf = NULL;
// Use to free buffer
static SPEECH_PCM_T *aec_echo_buf_ptr;

#if defined(SPEEHC_THIRDPARTY_REFRAME)
#include "bt_sco_chain_reframe.h"
#define SPEECH_HEAP_RESERVE_SIZE (1024 * 70)
SPEECH_PCM_T *g_pcm_tmp_buf = NULL;
#else
// TODO: #include "thirdparty_algo.h"
#define SPEECH_HEAP_RESERVE_SIZE (1024 * 12)
#endif

#if defined(SPEECH_TX_DC_FILTER)
SpeechDcFilterState *speech_tx_dc_filter_st = NULL;
#endif

#if defined(SPEECH_RX_NS2FLOAT)
static uint32_t g_ringtone_cnt = 0;
static POSSIBLY_UNUSED bool g_bt_call_flag = false;
SpeechNs2FloatState *speech_rx_ns2float_st = NULL;
#endif

#if defined(SPEECH_RX_COMPEXP)
static MultiCompexpState *speech_rx_compexp_st = NULL;
#endif

#if defined(SPEECH_RX_EQ)
EqState *speech_rx_eq_st = NULL;
#endif

#if defined(SPEECH_RX_DAC_EQ)
SpeechDacEqState *speech_rx_dac_eq_st = NULL;
#endif

extern const SpeechConfig speech_cfg_default;
#if defined(MEMMAP_CMD_01)
extern const SpeechConfig speech_cvsd_cfg_default;
extern const SpeechConfig speech_msbc_cfg_default;
extern const SpeechConfig speech_le_cfg_default;
#endif
static SpeechConfig *speech_cfg = NULL;

FrameResizeState *speech_frame_resize_st = NULL;

static int speech_tx_frame_len = 256;
static int speech_rx_frame_len = 256;
static int speech_sco_frame_len = 240;
static bool speech_tx_frame_resizer_enable = false;
static bool speech_rx_frame_resizer_enable = false;

#if defined(SPEECH_BONE_SENSOR)
#include "speech_bone_sensor.h"
static SPEECH_PCM_T *vpu_buf = NULL;
#endif

#ifdef BT_SCO_CHAIN_AUDIO_DUMP
typedef SPEECH_PCM_T    _DUMP_PCM_T;
static _DUMP_PCM_T audio_dump_buf[256];
#endif

int _speech_tx_process_(void *_pcm_buf, void *_ref_buf, int *_pcm_len);
int _speech_rx_process_(void *pcm_buf, int *pcm_len);

extern bool is_le_call_mode(void);
extern bool bt_sco_codec_is_cvsd(void);
extern bool bt_sco_is_record_mode(void);

#if defined(SPEECH_TUNING_CALL_VIA_CMD)
static call_algo_cfg_t g_tuning_call_cfg;
static bool g_tuning_call_cfg_flag = false;

int speech_tuning_call_algo_set_cfg(const uint8_t *buf, uint32_t len)
{
    ASSERT(buf != NULL, "[%s] buf is NULL", __func__);

    if (len != sizeof(call_algo_cfg_t)) {
        TRACE(3, "[%s] Invalid len: %d != %d", __func__, len, sizeof(call_algo_cfg_t));
        return 1;
    }

    uint32_t lock = int_lock();
    memcpy((uint8_t *)&g_tuning_call_cfg, buf, len);
    g_tuning_call_cfg_flag = true;
    int_unlock(lock);

    return 0;
}
#endif

int speech_get_lea_algo_ram_usage(void)
{
    TRACE(1, "[%s] FIXME: Check Call tx algo RAM usage", __func__);
    return 1024 * 60;
}

int speech_store_config(const SpeechConfig *cfg)
{
    if (speech_cfg) {
        memcpy(speech_cfg, cfg, sizeof(SpeechConfig));
    } else {
        TRACE(1,"[%s] WARNING: Please phone call...", __func__);
    }

    return 0;
}

int speech_set_config(const SpeechConfig *cfg)
{
#if defined(SPEECH_TX_DC_FILTER)
    speech_dc_filter_set_config(speech_tx_dc_filter_st, &cfg->tx_dc_filter);
#endif
#if defined(SPEECH_RX_COMPEXP)
    multi_compexp_set_config(speech_rx_compexp_st, &cfg->rx_compexp);
#endif
#if defined(SPEECH_RX_EQ)
    eq_set_config(speech_rx_eq_st, &cfg->rx_eq);
#endif

    return 0;
}

int speech_init2(int tx_sample_rate, int rx_sample_rate,
                     int tx_frame_len, int rx_frame_len,
                     int sco_frame_len,
                     uint8_t *buf, int len)
{
    // we shoule keep a minmum buffer for speech heap
    // sample rate 8k : 4k bytes
    // sample rate 16k: 10k bytes
    speech_heap_init(buf, len);

    speech_tx_frame_len = tx_frame_len;
    speech_rx_frame_len = rx_frame_len;
    speech_sco_frame_len = rx_frame_len;

    speech_cfg = (SpeechConfig *)speech_calloc(1, sizeof(SpeechConfig));

#if defined(MEMMAP_CMD_01)
    if (bt_sco_codec_is_cvsd()) {
        speech_store_config(&speech_cvsd_cfg_default);
#if BLE_AUDIO_ENABLED
    } else if (is_le_call_mode()) {
        speech_store_config(&speech_le_cfg_default);
#endif
    } else {
        speech_store_config(&speech_msbc_cfg_default);
    }
#else
    if (bt_sco_codec_is_cvsd()) {
        speech_store_config(&speech_cfg_default);
#if BLE_AUDIO_ENABLED
    } else if (is_le_call_mode()) {
        speech_store_config(&speech_cfg_default);
#endif
    } else {
        speech_store_config(&speech_cfg_default);
    }
#endif

#if defined(SPEECH_TUNING_CALL_VIA_CMD)
    g_tuning_call_cfg_flag = false;
#endif

#ifdef AUDIO_DEBUG
    speech_tuning_open();
#endif

    int aec_enable = 0;
#if defined(SPEECH_TX_AEC) || defined(SPEECH_TX_AEC2) || defined(SPEECH_TX_AEC3) || defined(SPEECH_TX_AEC2FLOAT)
    aec_enable = 1;
#endif

    int capture_sample_size = sizeof(int16_t), playback_sample_size = sizeof(int16_t);
#if defined(SPEECH_TX_24BIT)
    capture_sample_size = sizeof(int32_t);
#endif
#if defined(SPEECH_RX_24BIT)
    playback_sample_size = sizeof(int32_t);
#endif

    CAPTURE_HANDLER_T tx_handler = (tx_frame_len == sco_frame_len) ? NULL : _speech_tx_process_;
    PLAYBACK_HANDLER_T rx_handler = ((rx_sample_rate/rx_frame_len) == (tx_sample_rate/sco_frame_len)) ? NULL : _speech_rx_process_;

    speech_tx_frame_resizer_enable = (tx_handler != NULL);
    speech_rx_frame_resizer_enable = (rx_handler != NULL);

    if (speech_tx_frame_resizer_enable || speech_rx_frame_resizer_enable) {
        speech_frame_resize_st = frame_resize_create(speech_sco_frame_len,
                                                     SPEECH_CODEC_CAPTURE_CHANNEL_NUM,
                                                     speech_tx_frame_len,
                                                     capture_sample_size,
                                                     playback_sample_size,
                                                     aec_enable,
                                                     tx_handler,
                                                     rx_handler
                                                    );
    }

#if defined(SCO_CP_ACCEL)
    // NOTE: change channel number for different case.
    sco_cp_init(speech_tx_frame_len, 1);
#endif

#if defined(SPEECH_ALGO_DSP)
    BT_SCO_CHAIN_MCPP_PCM_INFO_T dsp_pcm_info = {0};
    dsp_pcm_info.sample_rate = tx_sample_rate;
    dsp_pcm_info.sample_bytes = capture_sample_size;
    dsp_pcm_info.frame_len = speech_tx_frame_len;
    dsp_pcm_info.algo_frame_len = speech_tx_frame_len;
    dsp_pcm_info.channel_num = SPEECH_CODEC_CAPTURE_CHANNEL_NUM;
    bt_sco_chain_mcpp_capture_open(&dsp_pcm_info, bt_sco_codec_is_cvsd() == false, true);

    dsp_pcm_info.sample_rate = rx_sample_rate;
    dsp_pcm_info.sample_bytes = playback_sample_size;
    dsp_pcm_info.frame_len = speech_rx_frame_len;
    dsp_pcm_info.algo_frame_len = speech_rx_frame_len;
    dsp_pcm_info.channel_num = 1;
    bt_sco_chain_mcpp_playback_open(&dsp_pcm_info);
#endif

#if defined(SPEECH_ALGO_DSP_TEST)
    speech_algo_dsp_cfg_t dsp_cfg;
    memset(&dsp_cfg, 0, sizeof(dsp_cfg));
    dsp_cfg.sample_rate = tx_sample_rate;
    dsp_cfg.frame_len   = frame_len;
    dsp_cfg.mic_num     = SPEECH_TX_CH_NUM;
    dsp_cfg.mode        = (bt_sco_codec_is_cvsd() == false);
    speech_algo_dsp_test_open(&dsp_cfg);
#endif

    aec_echo_buf = (SPEECH_PCM_T *)speech_calloc(speech_tx_frame_len, sizeof(SPEECH_PCM_T));
    aec_echo_buf_ptr = aec_echo_buf;

#if defined(SPEECH_TX_DC_FILTER)
    int channel_num = SPEECH_TX_CH_NUM;
    int data_separation = 0;

    speech_tx_dc_filter_st = speech_dc_filter_create(tx_sample_rate, speech_tx_frame_len, &speech_cfg->tx_dc_filter);
    speech_dc_filter_ctl(speech_tx_dc_filter_st, SPEECH_DC_FILTER_SET_CHANNEL_NUM, &channel_num);
    speech_dc_filter_ctl(speech_tx_dc_filter_st, SPEECH_DC_FILTER_SET_DATA_SEPARATION, &data_separation);
#endif

#if defined(SPEECH_RX_NS2FLOAT)
    g_ringtone_cnt = 0;
#ifdef BT_SCO_LOW_RAM
    if (bt_media_is_media_active_by_type(BT_STREAM_VOICE)) {
        g_bt_call_flag = true;
        speech_rx_ns2float_st = speech_ns2float_create_with_custom_allocator(rx_sample_rate, speech_rx_frame_len / 2, SPEECH_RX_NS2FLOAT_CORE, &speech_cfg->rx_ns2float, default_allocator());
    } else {
        g_bt_call_flag = false;
        speech_rx_ns2float_st = speech_ns2float_create_with_custom_allocator(rx_sample_rate, speech_rx_frame_len, SPEECH_RX_NS2FLOAT_CORE, &speech_cfg->rx_ns2float, default_allocator());
    }
#else
    speech_rx_ns2float_st = speech_ns2float_create_with_custom_allocator(rx_sample_rate, speech_rx_frame_len, SPEECH_RX_NS2FLOAT_CORE, &speech_cfg->rx_ns2float, default_allocator());
#endif
#endif

#if defined(SPEECH_RX_COMPEXP)
    speech_rx_compexp_st = multi_compexp_create(rx_sample_rate, speech_rx_frame_len, &speech_cfg->rx_compexp);
#endif

#if defined(SPEECH_RX_EQ)
    speech_rx_eq_st = eq_init(rx_sample_rate, speech_rx_frame_len, &speech_cfg->rx_eq);
#endif

#if defined(SPEECH_RX_DAC_EQ)
    //dac sample rate should be same as codec sample rate. With default setting is fixed to 16K
    int32_t dac_sample_rate = rx_sample_rate;
#if defined(__AUDIO_RESAMPLE__)
    dac_sample_rate = hal_codec_get_real_sample_rate(dac_sample_rate, 1);
#endif
    speech_rx_dac_eq_st = speech_dac_eq_init(dac_sample_rate, speech_rx_frame_len, &speech_cfg->rx_dac_eq);
#endif

#if defined(SPEECH_RX_HW_DAC_DRC)
    hw_dac_drc_open(CODEC_OUTPUT_DEV);
    hw_dac_drc_set_cfg(rx_sample_rate, 0);
    hw_dac_drc_enable(CODEC_OUTPUT_DEV);
#endif

#if defined(SPEEHC_THIRDPARTY_REFRAME)
    g_pcm_tmp_buf = (SPEECH_PCM_T *)speech_calloc(speech_tx_frame_len, sizeof(SPEECH_PCM_T));
    bt_sco_chain_reframe_open(tx_sample_rate, speech_tx_frame_len);
#else
    // TODO: Call thridpart algo init function
#endif

#if defined(SPEECH_BONE_SENSOR)
    vpu_buf = (SPEECH_PCM_T *)speech_calloc(frame_len, sizeof(SPEECH_PCM_T));
#endif

#if defined(BT_SCO_CHAIN_AUDIO_DUMP)
    audio_dump_init(speech_tx_frame_len, sizeof(_DUMP_PCM_T), 3);
#endif

    return 0;
}

int speech_init(int tx_sample_rate, int rx_sample_rate,
                     int tx_frame_ms, int rx_frame_ms,
                     int sco_frame_ms,
                     uint8_t *buf, int len)
{
    int tx_frame_len = SPEECH_FRAME_MS_TO_LEN(tx_sample_rate, tx_frame_ms);
    int rx_frame_len = SPEECH_FRAME_MS_TO_LEN(rx_sample_rate, rx_frame_ms);
    int sco_frame_len = SPEECH_FRAME_MS_TO_LEN(tx_sample_rate, sco_frame_ms);

    return speech_init2(tx_sample_rate, rx_sample_rate,
                        tx_frame_len, rx_frame_len,
                        sco_frame_len,
                        buf, len);
}

int speech_deinit(void)
{
#if defined(SCO_CP_ACCEL)
    wait_sco_cp_idle();
#endif

#if defined(SPEECH_BONE_SENSOR)
    speech_free(vpu_buf);
#endif

#if defined(SPEEHC_THIRDPARTY_REFRAME)
    bt_sco_chain_reframe_close();
    speech_free(g_pcm_tmp_buf);
#else
    // TODO: Call thridpart algo deinit function
#endif

#if defined(SPEECH_RX_EQ)
    eq_destroy(speech_rx_eq_st);
#endif

#if defined(SPEECH_RX_DAC_EQ)
    speech_dac_eq_destroy(speech_rx_dac_eq_st);
#endif

#if defined(SPEECH_RX_HW_DAC_DRC)
    hw_dac_drc_disable(0);
    hw_dac_drc_close();
#endif

#if defined(SPEECH_RX_COMPEXP)
    multi_compexp_destroy(speech_rx_compexp_st);
#endif

#if defined(SPEECH_RX_NS2FLOAT)
    speech_ns2float_destroy(speech_rx_ns2float_st);
#endif

#if defined(SPEECH_TX_DC_FILTER)
    speech_dc_filter_destroy(speech_tx_dc_filter_st);
#endif

    speech_free(aec_echo_buf_ptr);

#if defined(SPEECH_ALGO_DSP)
    bt_sco_chain_mcpp_playback_close();
    bt_sco_chain_mcpp_capture_close();
#endif

#if defined(SPEECH_ALGO_DSP_TEST)
    speech_algo_dsp_test_close();
#endif

#if defined(SCO_CP_ACCEL)
    sco_cp_deinit();
#endif

    if (speech_frame_resize_st != NULL) {
        frame_resize_destroy(speech_frame_resize_st);
        speech_tx_frame_resizer_enable = false;
        speech_rx_frame_resizer_enable = false;
        speech_frame_resize_st = NULL;
    }

#ifdef AUDIO_DEBUG
    speech_tuning_close();
#endif

    speech_free(speech_cfg);
    speech_cfg = NULL;

    size_t total = 0, used = 0, max_used = 0;
    speech_memory_info(&total, &used, &max_used);
    TRACE(3,"SPEECH MALLOC MEM: total - %d, used - %d, max_used - %d.", total, used, max_used);
    ASSERT(used == 0, "[%s] used != 0", __func__);

    return 0;
}

#if defined(SCO_CP_ACCEL)
CP_TEXT_SRAM_LOC
int sco_cp_algo(short *pcm_buf, short *ref_buf, short *fb_buf, int *_pcm_len, sco_status_t *status)
{
#if defined(SCO_TRACE_CP_ACCEL)
    TRACE(1,"[%s] ...", __func__);
#endif

    //TRACE("[%s] cp vad = %d", __FUNCTION__, status->vad);

    return 0;
}
#endif

int _speech_tx_process_(void *_pcm_buf, void *_ref_buf, int *_pcm_len)
{
    sco_status_t POSSIBLY_UNUSED  status = {
        .vad = true,
    };

    SPEECH_PCM_T POSSIBLY_UNUSED *pcm_buf = (SPEECH_PCM_T *)_pcm_buf;
    SPEECH_PCM_T POSSIBLY_UNUSED *ref_buf = (SPEECH_PCM_T *)_ref_buf;

    int POSSIBLY_UNUSED pcm_len = *_pcm_len;
    int POSSIBLY_UNUSED frame_len = pcm_len / SPEECH_TX_CH_NUM;

/**
 * BT support headset hand-free voice recognition feature, we call this as record mode.
 * If it's record mode, you can bypass all MIC algo.
 * Normally, there are two cases which can trigger record mode:
 *  1. Voice recognition via BT hfp
 *  2. Some APP on phone can record voice via BT hfp
 */
#if 0
    if (bt_sco_is_record_mode() == true) {
        for (int i = 0; i < frame_len; i++) {
            // 10: 20dB
#if defined(SPEECH_TX_24BIT)
            pcm_buf[i] = speech_ssat_int16((pcm_buf[i * SPEECH_TX_CH_NUM + 0] * 10)  / 256);
#else
            pcm_buf[i] = speech_ssat_int16((int32_t)pcm_buf[i * SPEECH_TX_CH_NUM + 0] * 10);
#endif
        }
        *_pcm_len = frame_len;

        return 0;
    }
#endif

#if defined(SPEECH_BONE_SENSOR)
#if defined(SPEECH_TX_24BIT)
    speech_bone_sensor_get_data(vpu_buf, frame_len, SPEECH_BS_CHANNEL_X, 24);
#else
    speech_bone_sensor_get_data(vpu_buf, frame_len, SPEECH_BS_CHANNEL_X, 16);
#endif
#endif

#ifdef AUDIO_DEBUG
    if (speech_tuning_get_status())
    {
        speech_set_config(speech_cfg);

        speech_tuning_set_status(false);

        // If has MIPS problem, can move this block code into speech_rx_process or return directly
        // return 0
    }
#endif

#if defined(BT_SCO_CHAIN_AUDIO_DUMP)
    uint32_t dump_ch = 0;
    audio_dump_clear_up();
    audio_dump_add_channel_data(dump_ch++, ref_buf, frame_len);
    audio_dump_add_channel_data_from_multi_channels(dump_ch++, pcm_buf, frame_len, SPEECH_TX_CH_NUM, 0);
    // audio_dump_add_channel_data_from_multi_channels(dump_ch++, pcm_buf, frame_len, SPEECH_TX_CH_NUM, 1);
    // audio_dump_add_channel_data_from_multi_channels(dump_ch++, pcm_buf, frame_len, SPEECH_TX_CH_NUM, 2);
#if defined(SPEECH_BONE_SENSOR)
    audio_dump_add_channel_data(dump_ch++, vpu_buf, frame_len);
#endif
#endif

#if defined(SPEECH_TX_DC_FILTER)
#if defined(SPEECH_TX_24BIT)
    speech_dc_filter_process_int24(speech_tx_dc_filter_st, pcm_buf, pcm_len);
#else
    speech_dc_filter_process(speech_tx_dc_filter_st, pcm_buf, pcm_len);
#endif
#endif

    // Add your algrithm here and disable #if macro
#if defined(SPEEHC_THIRDPARTY_REFRAME)
    REFRAME_TX_PCM_T pcm_cfg = {0};
    pcm_cfg.in = pcm_buf;
    pcm_cfg.ref = ref_buf;
#if defined(SPEECH_BONE_SENSOR)
    pcm_cfg.vpu = vpu_buf;
#else
    pcm_cfg.vpu = NULL;
#endif
    pcm_cfg.out = pcm_buf;
    pcm_cfg.frame_len = frame_len;

    bt_sco_chain_reframe_tx_process(&pcm_cfg);
#elif defined(SPEECH_ALGO_DSP_TEST)
    speech_algo_dsp_pcm_t pcm_cfg = {0};
    memset(&pcm_cfg, 0, sizeof(pcm_cfg));
    pcm_cfg.mic = pcm_buf;
    pcm_cfg.ref = ref_buf;
#if defined(SPEECH_BONE_SENSOR)
    pcm_cfg.vpu = vpu_buf;
#else
    pcm_cfg.vpu = NULL;
#endif
    pcm_cfg.out = pcm_buf;
    pcm_cfg.len = frame_len;
    speech_algo_dsp_test_process(&pcm_cfg);
#elif defined(SPEECH_ALGO_DSP)
#if defined(SPEECH_BONE_SENSOR)
    bt_sco_chain_mcpp_capture_process(pcm_buf, ref_buf, vpu_buf, pcm_buf, frame_len);
#else
    bt_sco_chain_mcpp_capture_process(pcm_buf, ref_buf, NULL, pcm_buf, frame_len);
#endif
#else
    // TODO: Call thirdparty algo process function

    for (int i = 0; i < frame_len; i++) {
        // choose main microphone data
        pcm_buf[i] = pcm_buf[i * SPEECH_TX_CH_NUM + 0];
        // choose reference data, i.e. loopback
        // pcm_buf[i] = ref_buf[j];
    }

    // Choose bone sensor data
// #if defined(SPEECH_BONE_SENSOR)
//     memcpy(pcm_buf, vpu, frame_len);
// #endif
#endif

#if defined(SCO_CP_ACCEL)
    sco_cp_process((short*)pcm_buf, (short*)ref_buf, NULL, &frame_len, &status);
#endif

#if defined(BT_SCO_CHAIN_AUDIO_DUMP)
    audio_dump_add_channel_data(dump_ch++, pcm_buf, frame_len);

    audio_dump_run();
#endif

    *_pcm_len = frame_len;

    return 0;
}

int _speech_rx_process_(void *pcm_buf, int *pcm_len)
{
#if defined(SPEECH_ALGO_DSP)
    bt_sco_chain_mcpp_playback_process(pcm_buf, pcm_buf, *pcm_len);
#endif

#if defined(SPEECH_RX_24BIT)
#if defined(SPEECH_RX_NS2FLOAT)
    int32_t POSSIBLY_UNUSED *pcm_buf32 = (int32_t *)pcm_buf;
    if (amgr_is_bt_sco_ringtone_mode() == false) {
#ifdef BT_SCO_LOW_RAM
        if (g_bt_call_flag) {
            speech_ns2float_process_int24(speech_rx_ns2float_st, pcm_buf32, *pcm_len/2);
            speech_ns2float_process_int24(speech_rx_ns2float_st, pcm_buf32+*pcm_len/2, *pcm_len/2);
        } else {
            speech_ns2float_process_int24(speech_rx_ns2float_st, pcm_buf, *pcm_len);
        }
#else
        speech_ns2float_process_int24(speech_rx_ns2float_st, pcm_buf, *pcm_len);
#endif
    } else {
        if (g_ringtone_cnt % 400 == 0) {
            TRACE(2, "[%s] Bypass denoise during Ringtone: %d", __func__, g_ringtone_cnt);
        }
        g_ringtone_cnt++;
    }
#endif

#if defined(SPEECH_RX_COMPEXP)
    multi_compexp_process_int24(speech_rx_compexp_st, pcm_buf, *pcm_len);
#endif

#if defined(SPEECH_RX_EQ)
    eq_process_int24(speech_rx_eq_st, pcm_buf, *pcm_len);
#endif

#else
#if defined(SPEECH_RX_NS2FLOAT)
    int16_t POSSIBLY_UNUSED *pcm_buf16 = (int16_t *)pcm_buf;
    for(int i=0; i<*pcm_len; i++)
    {
        pcm_buf16[i] = (int16_t)(pcm_buf16[i] * 0.94);
    }
    if (amgr_is_bt_sco_ringtone_mode() == false) {
#ifdef BT_SCO_LOW_RAM
        if (g_bt_call_flag) {
            speech_ns2float_process(speech_rx_ns2float_st, pcm_buf16, *pcm_len/2);
            speech_ns2float_process(speech_rx_ns2float_st, pcm_buf16+*pcm_len/2, *pcm_len/2);
        } else {
            speech_ns2float_process(speech_rx_ns2float_st, pcm_buf, *pcm_len);
        }
#else
        speech_ns2float_process(speech_rx_ns2float_st, pcm_buf, *pcm_len);
#endif
    } else {
        if (g_ringtone_cnt % 400 == 0) {
            TRACE(2, "[%s] Bypass denoise during Ringtone: %d", __func__, g_ringtone_cnt);
        }
        g_ringtone_cnt++;
    }
#endif

#if defined(SPEECH_RX_COMPEXP)
    multi_compexp_process(speech_rx_compexp_st, pcm_buf, *pcm_len);
#endif

#if defined(SPEECH_RX_EQ)
    eq_process(speech_rx_eq_st, pcm_buf, *pcm_len);
#endif
#endif

    return 0;
}

int speech_tx_process(void *pcm_buf, void *ref_buf, int *pcm_len)
{
    if (speech_tx_frame_resizer_enable == false) {
        _speech_tx_process_(pcm_buf, ref_buf, (int32_t *)pcm_len);
    } else {
        // MUST use (int32_t *)??????
        frame_resize_process_capture(speech_frame_resize_st, pcm_buf, ref_buf, (int32_t *)pcm_len);
    }

    return 0;
}

int speech_rx_process(void *pcm_buf, int *pcm_len)
{
    if (speech_rx_frame_resizer_enable == false) {
        _speech_rx_process_(pcm_buf, (int32_t *)pcm_len);
    } else {
        frame_resize_process_playback(speech_frame_resize_st, pcm_buf, (int32_t *)pcm_len);
    }

    return 0;
}
