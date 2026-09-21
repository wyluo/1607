#include "speech_algo_cfg.h"
#include "custom_allocator.h"
#include "speech_algo.h"
#include "smf_sco_heap.h"
#include "ae_common.h"
#include "string.h"

#define CODE_VERSION 20260429

#if defined(RECORD_TX_2MIC_NS10)
static Speech2MicNs10State *speech_tx_2mic_ns10_st = NULL;
static void *model_data_s = NULL;
#endif
#if defined(RECORD_TX_NS4)
static SpeechNs4State *speech_tx_ns4_st = NULL;
#endif

int record_algo_open(int32_t sample_rate, int32_t frame_len, custom_allocator *allocator)
{
    AE_LOG(allocator,"%s: start !!!",__func__);
    AE_LOG(allocator,"CODE_VERSION: %d",CODE_VERSION);

#if defined(RECORD_TX_2MIC_NS10)
    AE_LOG(allocator,"RECORD_TX_2MIC_NS10");
    const Speech2MicNs10Config tx_2mic_ns10_cfg = {
        .bypass = 0,
        .dist = 0.07f,
        .ref_delay = 0,
        .wind_supp_enable = 0,
        .af_enabled = 0,
        .echo_supp_enable = 0,
        .clip_enable = 0,
        .post_supp_enable = 1,
        .wdrc_enable = 0,
        .pre_gain = 0,
        .post_gain = 0,
        .denoise_dB = -17,
        .coh_denoise_dB = -10,
        .gamma = 0.8f,
        .wind_gamma = 0.5f,
        .echo_band_start    = 300,
        .echo_band_end      = 3600,
        .min_ovrd           = 3,
        .target_supp        = -50,
        .clip_threshold     = -20,
        .wind_mic_switch_thr = 1.5f,
        .block_energy_thd    = 50,
        .mic_diff_min_thd   = -32,
        .mic_diff_max_thd   = 32,
        .wind_band_num = 2,
        .wind_band_freq = {250, 1000},
    };
    model_data_s = speech_nn_ns_get_model_data_95s();
    speech_tx_2mic_ns10_st = speech_2mic_ns10_create(model_data_s, sample_rate, frame_len, &tx_2mic_ns10_cfg, allocator);
#endif

#if defined(RECORD_TX_NS4)
    AE_LOG(allocator,"RECORD_TX_NS4");
    const SpeechNs4Config tx_ns4_cfg = {
        .bypass     = 0,
        .denoise_dB = -18,
    };
    speech_tx_ns4_st = speech_ns4_create_with_custom_allocator(sample_rate, frame_len, &tx_ns4_cfg, allocator);
#endif

    AE_LOG(allocator,"%s: end !!!",__func__);
    return 0;
}

int record_algo_process(int16_t *pcm_buf, int16_t *ref_buf, int16_t pcm_len, int16_t *out)
{
#if defined(RECORD_TX_2MIC_NS10)
    speech_2mic_ns10_process(speech_tx_2mic_ns10_st, pcm_buf, ref_buf, pcm_len * 2, pcm_buf);
#endif
#if defined(RECORD_TX_NS4)
    speech_ns4_process(speech_tx_ns4_st, pcm_buf, pcm_len);
#endif

    for (int i=0; i<pcm_len; i++)
        out[i] = pcm_buf[i];
    return 0;
}

int record_algo_close(void)
{
#if defined(RECORD_TX_2MIC_NS10)
    speech_2mic_ns10_destroy(speech_tx_2mic_ns10_st);
#endif
#if defined(RECORD_TX_NS4)
    speech_ns4_destroy(speech_tx_ns4_st);
#endif
    return 0;
}
