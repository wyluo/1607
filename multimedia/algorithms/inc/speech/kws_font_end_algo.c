#include "speech_algo_cfg.h"
#include "custom_allocator.h"
#include "speech_algo.h"
#include "speech_memory.h"
#include "ae_common.h"
#include "string.h"

#define CODE_VERSION 20261027
extern KwsFontEndAlgoConfig kws_font_end_cfg_default;
#if defined(SPEECH_TX_2MIC_PREAF)
static Speech2MicPreafState *speech_tx_2mic_preaf_st = NULL;
#endif
#if defined(SPEECH_TX_2MIC_NS8)
static Speech2MicNs8State *speech_tx_2mic_ns8_st = NULL;
static void *model_data_s = NULL;
static int16_t *af_out_buf = NULL;
#endif

int kws_font_end_algo_open(APP_MCPP_STREAM_PCM_INFO_T *cfg, custom_allocator *allocator)
{
    AE_LOG(allocator,"%s: start !!!",__func__);
    AE_LOG(allocator,"CODE_VERSION: %d",CODE_VERSION);
    AE_LOG(allocator,"%s: sr=%d bytes=%d ch=%d frame_len=%d",__func__, cfg->in.sample_rate, cfg->in.sample_bytes, cfg->in.channel_num, cfg->in.algo_frame_len);
    POSSIBLY_UNUSED int32_t sample_rate = cfg->in.sample_rate;
    POSSIBLY_UNUSED int32_t frame_len = cfg->in.algo_frame_len;
#if defined(SPEECH_TX_2MIC_PREAF)
    AE_LOG(allocator,"SPEECH_TX_2MIC_PREAF");
    speech_tx_2mic_preaf_st = speech_2mic_preaf_create(sample_rate, frame_len, &kws_font_end_cfg_default.tx_2mic_preaf_cfg, allocator);
#endif
#if defined(SPEECH_TX_2MIC_NS8)
    AE_LOG(allocator,"SPEECH_TX_2MIC_NS8");
    model_data_s = speech_nn_ns_get_model_data_95s();
    speech_tx_2mic_ns8_st = speech_2mic_ns8_create(model_data_s, sample_rate, frame_len, &kws_font_end_cfg_default.tx_2mic_ns8_cfg, allocator);
#if defined(SPEECH_TX_2MIC_PREAF)
    speech_2mic_ns8_set_af_state(speech_tx_2mic_ns8_st, speech_tx_2mic_preaf_st, speech_2mic_preaf_reset_coef);
#endif
    af_out_buf = (int16_t *)speech_calloc(frame_len * 2, sizeof(int16_t));
#endif
    AE_LOG(allocator,"%s: end !!!",__func__);
    return 0;
}

int kws_font_end_algo_process(int16_t *pcm_buf, int16_t *ref_buf, int16_t pcm_len, int16_t *out)
{
    #if defined(SPEECH_TX_2MIC_PREAF)
        speech_2mic_preaf_process(speech_tx_2mic_preaf_st, pcm_buf, ref_buf, pcm_len * 2, af_out_buf);
    #endif

    #if defined(SPEECH_TX_2MIC_NS8)
    #if defined(SPEECH_TX_2MIC_PREAF)
        speech_2mic_ns8_process(speech_tx_2mic_ns8_st, pcm_buf, ref_buf, pcm_len * 2, af_out_buf);
        for (int i=0; i<pcm_len; i++)
            pcm_buf[i] = af_out_buf[i];
    #else
        speech_2mic_ns8_process(speech_tx_2mic_ns8_st, pcm_buf, ref_buf, pcm_len * 2, pcm_buf);
    #endif
    #endif

    for (int i=0; i<pcm_len; i++)
        out[i] = pcm_buf[i];
    return 0;
}

int kws_font_end_algo_close(void)
{
#if defined(SPEECH_TX_2MIC_PREAF)
    speech_2mic_preaf_destroy(speech_tx_2mic_preaf_st);
#endif
#if defined(SPEECH_TX_2MIC_NS8)
    speech_2mic_ns8_destroy(speech_tx_2mic_ns8_st);
    if(af_out_buf)speech_free(af_out_buf);
    af_out_buf = NULL;
#endif

    return 0;
}
