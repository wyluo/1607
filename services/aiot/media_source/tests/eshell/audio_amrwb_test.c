#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "hal_timer.h"
#include "audio_amrwb_decode.h"
#include "audio_amrwb_encode.h"
#include "audio_source_api.h"
#include "cmsis_pthread.h"
#include "media_log.h"

#define SOURCE_AMRWB        (0)
#if 0
static void* audio_process_task(void* arg)
{
    int i = 500;
    struct audio_config out_cfg = {
        .sample_rates = 16000,
        .channels = 1,
        .codec_id = 0,
    };

    struct audio_config in_cfg = {
        .sample_rates = 16000,
        .channels = 1,
        .codec_id = 0,
    };
#if SOURCE_AMRWB
    struct audio_capture_ops* capture_ops = get_audio_amrwb_ops();
#else
    struct audio_capture_ops* capture_ops = get_audio_pcm_ops();
#endif
    struct audio_player_ops* speaker_ops = get_audio_pcm_player_ops();
    void* capture_handler = capture_ops->open(&out_cfg);
    void* speaker_handler = speaker_ops->open(&in_cfg);
#if !SOURCE_AMRWB
    void* amrwb_enc = audio_amrwb_encoder_init();
#endif
    void* amrwb_dec = audio_amrwb_decoder_init();
    #if !SOURCE_AMRWB
    short pcm0[320];
    int pcm0_len = 0;
    #endif

    short amrwb[68];
    int amrwb_len = 0;

    short pcm1[320];
    int pcm1_len = 0;

    unsigned t0, t1;
    unsigned tms0, tms1;

    while(i--) {
        #if SOURCE_AMRWB
        t0 = hal_fast_sys_timer_get();
        amrwb_len = capture_ops->read(capture_handler, (uint8_t*)amrwb, sizeof(amrwb));
        tms0 = FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - t0);
        #else
        pcm0_len = capture_ops->read(capture_handler, (uint8_t*)pcm0, sizeof(pcm0));
        t0 = hal_fast_sys_timer_get();
        amrwb_len = audio_amrwb_encoder_encode(amrwb_enc, (int8_t*)pcm0, sizeof(pcm0), (uint8_t*)amrwb, sizeof(amrwb));
        tms0 = FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - t0);
        #endif
        if(amrwb_len > 0) {
            t1 = hal_fast_sys_timer_get();
            pcm1_len = audio_amrwb_decoder_decode(amrwb_dec, (uint8_t*)amrwb, amrwb_len, (uint8_t*)pcm1, sizeof(pcm1));
            tms1 = FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - t1);
            if(pcm1_len > 0) {
                DBG_LOG_I("enc:%u dec:%u %u", tms0, tms1, tms0 + tms1);
                speaker_ops->write(speaker_handler, (uint8_t*)pcm1, sizeof(pcm1));
            }
        }

    }
    capture_ops->close(capture_handler);
    speaker_ops->close(speaker_handler);
#if !SOURCE_AMRWB
    audio_amrwb_encoder_deinit(amrwb_enc);
#endif
    audio_amrwb_decoder_deinit(amrwb_dec);
    return NULL;
}
#else
static void* audio_process_task(void* arg)
{
    int i = 500;
    struct audio_config out_cfg = {
        .sample_rates = 16000,
        .channels = 1,
        .codec_id = 0,
    };

    struct audio_config in_cfg = {
        .sample_rates = 16000,
        .channels = 1,
        .codec_id = 0,
    };

    struct audio_capture_ops* capture_ops = get_audio_pcm_ops();
    struct audio_player_ops* speaker_ops = get_audio_pcm_player_ops();
    void* capture_handler = capture_ops->open(&out_cfg);
    void* speaker_handler = speaker_ops->open(&in_cfg);

    short pcm0[320];
    int pcm0_len = 0;
    while(i--) {
        pcm0_len = capture_ops->read(capture_handler, (uint8_t*)pcm0, sizeof(pcm0));
        if(pcm0_len > 0) {
            speaker_ops->write(speaker_handler, (uint8_t*)pcm0, pcm0_len);
        }
    }
    capture_ops->close(capture_handler);
    speaker_ops->close(speaker_handler);
    return NULL;
}
#endif
int amr_wb_audio_test()
{
    cpthread_t pid;
    cpthread_create(&pid, NULL, audio_process_task, NULL);
    return 0;
}





