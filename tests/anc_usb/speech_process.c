/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "speech_process.h"
#include "hal_aud.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"

#if defined(SPEECH_TX_AEC2FLOAT) && !defined(KEEP_SAME_LATENCY)
#error "capture/playback size should be equal when enable AEC"
#endif

#include "bt_sco_chain.h"
#include "iir_resample.h"
#include "speech_utils.h"
#include "speech_memory.h"
#include "arm_math_ex.h"

#ifndef NO_OVERLAY
#include "app_overlay.h"
#endif

#if defined(ANC_ASSIST_ENABLED)
#include "app_anc_assist.h"
#endif

#define MED_MEM_POOL_SIZE (1024*160)
static uint8_t *g_medMemPool = NULL;

static uint32_t tx_sample_bytes = sizeof(int16_t);
static uint32_t tx_sample_bits = 16;
static uint32_t usb_sample_bytes = sizeof(int16_t);
static enum AUD_SAMPRATE_T codec_sample_rate = AUD_SAMPRATE_16000;
static enum AUD_SAMPRATE_T vqe_sample_rate = AUD_SAMPRATE_16000;
static enum AUD_SAMPRATE_T g_usb_sample_rate = AUD_SAMPRATE_16000;
static int tx_channel_num = AUD_CHANNEL_NUM_1;
static bool is_speech_init = false;

static uint32_t tx_codec_frame_len;
static uint32_t tx_vqe_frame_len;

// resample related
static uint8_t *resample_buf = NULL;
static IirResampleState *tx_resample_codec2vqe_st = NULL;
static IirResampleState *tx_resample_vqe2usb_st = NULL;

static uint8_t *aec_echo_buf = NULL;

#ifdef USB_AUDIO_SPEECH_MCPP
#include "app_mcpp.h"
static APP_MCPP_CONFIG_T *g_mcpp_usb_audio_st = NULL;
#endif

void speech_process_reset_speech_buffer(void)
{
    g_medMemPool = NULL;
}

enum AUD_SAMPRATE_T speech_process_get_codec_sample_rate(void)
{
    enum AUD_SAMPRATE_T sample_rate;

#if defined(SPEECH_CODEC_FIXED_SAMPLE_RATE)
    sample_rate = (enum AUD_SAMPRATE_T)SPEECH_CODEC_FIXED_SAMPLE_RATE;
#else
    sample_rate = AUD_SAMPRATE_16000;
#endif

    return sample_rate;
}

static enum AUD_SAMPRATE_T speech_process_get_vqe_sample_rate(void)
{
    enum AUD_SAMPRATE_T sample_rate;

#if defined(SPEECH_VQE_FIXED_SAMPLE_RATE)
    sample_rate = (enum AUD_SAMPRATE_T)SPEECH_VQE_FIXED_SAMPLE_RATE;
#else
    sample_rate = AUD_SAMPRATE_16000;
#endif

    return sample_rate;
}

void speech_algo_init(int tx_sample_rate, int rx_sample_rate, int frame_len)
{
    if (g_medMemPool == NULL) {
        g_medMemPool = syspool_malloc(MED_MEM_POOL_SIZE);
    }

    speech_init(vqe_sample_rate, vqe_sample_rate, SPEECH_PROCESS_FRAME_MS, SPEECH_PROCESS_FRAME_MS, SPEECH_PROCESS_FRAME_MS, g_medMemPool, MED_MEM_POOL_SIZE);
}

void speech_algo_deinit(void)
{
    speech_deinit();
}

void speech_algo_capture_process(uint8_t *buf, uint32_t *len)
{
#ifdef SPEECH_TX_24BIT
    int32_t *pcm_buf = (int32_t *)buf;
    int32_t *echo_buf = (int32_t *)aec_echo_buf;
#else
    int16_t *pcm_buf = (int16_t *)buf;
    int16_t *echo_buf = (int16_t *)aec_echo_buf;
#endif
    int32_t pcm_len = *len / tx_sample_bytes;

    /* ANC Assist Capture Process Position */
#if (VOICE_ASSIST_USE_ADCX == 1)
    if (app_anc_assist_is_runing()) {
        app_anc_assist_process(buf, *len);
    }
    app_anc_assist_parser_app_mic_buf(buf, len);
    pcm_len = *len / tx_sample_bytes;
#endif

    if (tx_resample_codec2vqe_st) {
        iir_resample_process(tx_resample_codec2vqe_st, pcm_buf, pcm_buf, pcm_len);
        pcm_len = (int32_t)(pcm_len * ((float)vqe_sample_rate / codec_sample_rate));
    }

#if defined(SPEECH_TX_AEC_CODEC_REF)
    ASSERT(pcm_len % (SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1) == 0, "[%s] pcm_len(%d) should be divided by %d", __FUNCTION__, pcm_len, SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1);
    for (int i = SPEECH_CODEC_CAPTURE_CHANNEL_NUM, j = 0; i < pcm_len; i += SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1, j++) {
        echo_buf[j] = pcm_buf[i];
    }

    for (int i = 0, j = 0; i < pcm_len; i += SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1, j += SPEECH_CODEC_CAPTURE_CHANNEL_NUM) {
        for (int k = 0; k < SPEECH_CODEC_CAPTURE_CHANNEL_NUM; k++)
            pcm_buf[j + k] = pcm_buf[i + k];
    }
    pcm_len = pcm_len / (SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1) * SPEECH_CODEC_CAPTURE_CHANNEL_NUM;
#endif

    speech_tx_process(pcm_buf, echo_buf, &pcm_len);
}

// This function output remains the same sample rate as input,
// output channel number shoule be CHAN_NUM_CAPTURE as buf is capture buffer.
void speech_process_capture_run(uint8_t **buf, uint32_t *len)
{
    if (is_speech_init == false)
        return;
    //TRACE(2,"[%s], pcm_len: %d", __FUNCTION__, *len / 2);
    uint8_t *pcm_buf = buf[0];
    uint32_t pcm_len = *len / tx_sample_bytes;

#ifdef USB_AUDIO_SPEECH_MCPP
    APP_MCPP_PCM_T pcm_cfg = {0};
    pcm_cfg.in = pcm_buf;
    pcm_cfg.out = pcm_buf;
    app_mcpp_process(g_mcpp_usb_audio_st, 0, &pcm_cfg);
#else
    speech_algo_capture_process(pcm_buf, len);
#endif
    pcm_len = tx_vqe_frame_len;

    if (tx_resample_vqe2usb_st) {
        if (resample_buf) {
            iir_resample_process(tx_resample_vqe2usb_st, pcm_buf, resample_buf, pcm_len);
            *buf = resample_buf;
        } else {
            iir_resample_process(tx_resample_vqe2usb_st, pcm_buf, pcm_buf, pcm_len);
        }
        pcm_len = (uint32_t)(pcm_len * ((float)g_usb_sample_rate / vqe_sample_rate));
    }

#ifdef SPEECH_TX_24BIT
    if (usb_sample_bytes == sizeof(int16_t)) {
        arm_q23_to_q15((int32_t *)*buf, (int16_t *)*buf, pcm_len);
    }
#else
    if (usb_sample_bytes == sizeof(int32_t)) {
        arm_q15_to_q23((int16_t *)*buf, (int32_t *)*buf, pcm_len);
    }
#endif
    *len = pcm_len * usb_sample_bytes;
}

void speech_process_playback_run(uint8_t *buf, uint32_t *len)
{
    return;
}

void speech_process_init(int usb_sample_rate, int usb_sample_bit, int frame_len,
                        int channel_num, int usb_channel_num)
{
    codec_sample_rate = speech_process_get_codec_sample_rate();
    vqe_sample_rate = speech_process_get_vqe_sample_rate();
    ASSERT(codec_sample_rate >= vqe_sample_rate, "[%s] codec sample rate(%d) should be large than vqe sample rate(%d)", __FUNCTION__, codec_sample_rate, vqe_sample_rate);

    if (usb_sample_rate >= vqe_sample_rate) {
        ASSERT(usb_sample_rate % vqe_sample_rate == 0, "[%s] usb_sample_rate(%d) should be divided by vqe_sample_rate(%d)", __FUNCTION__, usb_sample_rate, vqe_sample_rate);
    } else {
        ASSERT(vqe_sample_rate % usb_sample_rate == 0, "[%s] vqe_sample_rate(%d) should be divided by usb_sample_rate(%d)", __FUNCTION__, vqe_sample_rate, usb_sample_rate);
    }

    tx_codec_frame_len = frame_len;
    tx_vqe_frame_len = (uint32_t)(frame_len / ((float)codec_sample_rate / vqe_sample_rate));

#ifdef SPEECH_TX_24BIT
    tx_sample_bytes = sizeof(int32_t);
    tx_sample_bits = 24;
#else
    tx_sample_bytes = sizeof(int16_t);
    tx_sample_bits = 16;
#endif

    usb_sample_bytes = usb_sample_bit <= AUD_BITS_16 ? 2 : 4;
    tx_channel_num = channel_num;
    g_usb_sample_rate = usb_sample_rate;

    /* ANC Assist Init Position */
#if (VOICE_ASSIST_USE_ADCX == 1)
    app_anc_assist_set_app_capture_info(SPEECH_PROCESS_FRAME_MS, codec_sample_rate);
#endif

#if defined(ANC_ASSIST_ENABLED)
    app_anc_assist_set_mode(ANC_ASSIST_MODE_PHONE_CALL);
#endif

#ifndef NO_OVERLAY
    app_overlay_select(APP_OVERLAY_HFP);
#endif

#ifdef USB_AUDIO_SPEECH_MCPP
    APP_MCPP_CONFIG_T app_mcpp_usb_audio_cfg = {
        .name = "USB_Audio",
        .stream = {
            {
                .stream_enable = true,
                .pcm_info = {
                    {
                        .algo_name = "USB_Capture",
                    },
                },
                .in_data_mode = {
                    DATA_PROCESS_MODE_NONE,
                },
                .out_data_mode = {
                    DATA_PROCESS_MODE_NONE,
                },
                .is_low_priority_task = {
                    false,
                },
                .wait_server_process = true,
            },
        },
    };

    app_mcpp_usb_audio_cfg.stream[0].server_core[0] = g_mcpp_core;
    if (g_mcpp_usb_audio_st == NULL) {
        g_mcpp_usb_audio_st = app_mcpp_create_new_config(&app_mcpp_usb_audio_cfg);
    }

    APP_MCPP_STREAM_PCM_INFO_T *cap_pcm_info = &(g_mcpp_usb_audio_st->stream[0].pcm_info[0]);
    cap_pcm_info->in.sample_rate = codec_sample_rate;
    cap_pcm_info->in.sample_bytes = tx_sample_bytes;
    cap_pcm_info->in.io_frame_len = frame_len;
    cap_pcm_info->in.algo_frame_len = codec_sample_rate * SPEECH_PROCESS_FRAME_MS / 1000;
    cap_pcm_info->in.channel_num = tx_channel_num;
    cap_pcm_info->out.sample_rate = vqe_sample_rate;
    cap_pcm_info->out.channel_num = 1;
    cap_pcm_info->out.io_frame_len = tx_vqe_frame_len;
    cap_pcm_info->out.frame_len = vqe_sample_rate * SPEECH_PROCESS_FRAME_MS / 1000;
    cap_pcm_info->out.delay = 2 * cap_pcm_info->out.frame_len;

    app_mcpp_open(g_mcpp_usb_audio_st, 0);
#else
    speech_algo_init(codec_sample_rate, codec_sample_rate, frame_len);
#endif

#ifdef SPEECH_TX_AEC_CODEC_REF
    aec_echo_buf = speech_malloc(vqe_sample_rate * SPEECH_PROCESS_FRAME_MS / 1000 * tx_sample_bytes);
#endif

    if (codec_sample_rate != vqe_sample_rate) {
        tx_resample_codec2vqe_st = multi_iir_resample_init(codec_sample_rate * SPEECH_PROCESS_FRAME_MS / 1000 * tx_channel_num,
            tx_sample_bits,
#ifdef SPEECH_TX_AEC_CODEC_REF
            SPEECH_CODEC_CAPTURE_CHANNEL_NUM + 1,
#else
            SPEECH_CODEC_CAPTURE_CHANNEL_NUM,
#endif
            iir_resample_choose_mode(codec_sample_rate, vqe_sample_rate));
    }

    if (vqe_sample_rate != usb_sample_rate) {
        tx_resample_vqe2usb_st = iir_resample_init(tx_vqe_frame_len,
            tx_sample_bits,
            iir_resample_choose_mode(vqe_sample_rate, usb_sample_rate));
    }

    if (usb_sample_rate * usb_channel_num >= codec_sample_rate * tx_channel_num) {
        resample_buf = speech_malloc((uint32_t)((float)usb_sample_rate / codec_sample_rate * frame_len * usb_channel_num * MAX(tx_sample_bytes, usb_sample_bytes)));
    }
        
    is_speech_init = true;
}

void speech_process_deinit(void)
{
    if (is_speech_init == false)
        return;

#ifdef SPEECH_TX_AEC_CODEC_REF
    speech_free(aec_echo_buf);
    aec_echo_buf = NULL;
#endif

    if (tx_resample_codec2vqe_st) {
        iir_resample_destroy(tx_resample_codec2vqe_st);
        tx_resample_codec2vqe_st = NULL;
    }

    if (tx_resample_vqe2usb_st) {
        iir_resample_destroy(tx_resample_vqe2usb_st);
        tx_resample_vqe2usb_st = NULL;
    }
    
    if (resample_buf) {
        speech_free(resample_buf);
        resample_buf = NULL;
    }
#ifdef USB_AUDIO_SPEECH_MCPP
    app_mcpp_close(g_mcpp_usb_audio_st, 0);
    g_mcpp_usb_audio_st = NULL;
#else
    speech_algo_deinit();
#endif

#ifndef NO_OVERLAY
    app_overlay_unloadall();
#endif

    /* ANC Assist Deinit Position */
#if defined(ANC_ASSIST_ENABLED)
    app_anc_assist_set_playback_info(AUD_SAMPRATE_NULL);
    app_anc_assist_set_mode(ANC_ASSIST_MODE_STANDALONE);
#endif

    is_speech_init = false;
}

enum HAL_CMU_FREQ_T speech_process_need_freq(void)
{
    return HAL_CMU_FREQ_208M;
}

