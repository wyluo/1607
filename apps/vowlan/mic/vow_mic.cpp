/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>

#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "hal_wifitsf.h"
#include "audioflinger.h"

#include "vow_dev.h"
#include "vow_session.h"
#include "vow_stream.h"
#include "vowlan_main.h"


#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_aud.h"

#include "vow_dev.h"
#include "vow_session.h"
#include "wsink.h"
#include "vow_mic.h"
#include "vow_system.h"
#include "bwifi_interface.h"
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif
#if defined(VOWLAN_SUPPORT_OUTPUT_BY_USB)
#include "wusb.h"
#endif

#ifdef VOWLAN_SUPPORT_INPUT_BY_ADC
#define VOW_MIC_STREAM_DEVICE   AUD_STREAM_USE_INT_CODEC
#else
#define VOW_MIC_STREAM_DEVICE   AUD_STREAM_USE_I2S0_MASTER
#endif
#define VOWLAN_RF_OUTPUT_NUM    1
#define MIC_STREAM_ID           AUD_STREAM_ID_1

static ALIGNED(4)  uint8_t dma_mic_bufffer_sz[DMA_VOW_MIC_SIZE];
static int8_t wmic_tran_vsess_id[VOWLAN_RF_OUTPUT_NUM] = {0};
static VOW_AUDIO_CFG rf_out_audio_cfg;
static uint8_t vow_mic_onoff = 1;
#if VOW_PLAYBACK_1K_TONE
#define VOW_SUP_CH              2
#define VOW_MIC_PAYLOAD         VOW_FRAME_MAX_PAYLOAD_LEN
POSSIBLY_UNUSED static uint8_t vow_mic_payload_buf[VOW_MIC_PAYLOAD];
// I2S test code
static const int16_t tone_1k_samp_48k[] = {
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
    //2ms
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
    //3ms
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
    //4ms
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
static void vow_mic_playback_1k_tone(uint32_t len)
{
    POSSIBLY_UNUSED uint32 i = 0 ,sample_count = len / (sizeof(int) * VOW_SUP_CH);
    uint8_t *buffer_24bit = NULL;
    int16_t* ptr_data = (int16_t*)tone_1k_samp_48k;
    int32_t* dma_ptr = (int32_t*)vow_mic_payload_buf;
    uint64_t i2s_timestamp = hal_wifitsf_dma_time_get() + rf_out_audio_cfg.delay;
    memset(dma_ptr, 0, len);
    //todo fill the buffer
    for (i = 0; i < sample_count; i++) {
        *dma_ptr++ = (*ptr_data << 16);
         ptr_data++;
        *dma_ptr++ = 0;
    }
    dma_ptr = (int32_t*)vow_mic_payload_buf;
    if(vow_stereo_convert_32bit_to_24bit((uint8_t*)dma_ptr, &len, &buffer_24bit) < 0) {
        TRACE(0, "%s, vow_convert_32bit_to_24bit fail!", __func__);
    } else
        dma_ptr = (int32_t*)buffer_24bit;
    if (bwifi_get_current_status() == BWIFI_STATUS_GOT_IP) {
        vow_session_input(wmic_tran_vsess_id[0],(uint8_t *)dma_ptr, len, &i2s_timestamp);
    }
}
#endif

__WEAK void vow_session_updata(VOW_DEVICE *vodev, SceneParam_t *sceneparam)
{
    TRACE(0, "%s ...", __func__);
}

__WEAK void vow_playback_vol_updata(uint32_t level)
{
    TRACE(0, "%s %d", __func__, level);
}

void vow_audio_dump(uint8_t* data, uint32_t len)
{
    uint8_t* pdata = (uint8_t*)data;
    hal_trace_dump("0x%x ",4, 32, pdata);
}

static uint32_t vow_mic_dma_callback(uint8_t *buf, uint32_t len)
{
    uint64_t i2s_timestamp = 0;

    if (vow_mic_onoff == 0) {
        return 0;
    }

    i2s_timestamp = hal_wifitsf_dma_time_get() + rf_out_audio_cfg.delay;

#if VOW_PLAYBACK_1K_TONE
    vow_mic_playback_1k_tone(len);
    return 0;
#endif

    if (bwifi_get_current_status() == BWIFI_STATUS_GOT_IP) {
       vow_session_input(wmic_tran_vsess_id[0],buf, len, &i2s_timestamp);
    }
#if defined(VOWLAN_SUPPORT_OUTPUT_BY_USB)
    wusb_stream_send(buf, len, i2s_timestamp);
#endif
    return 0;
}

void vow_mic_init(VOW_DEVICE *vodev, SceneParam_t *sceneparam)
{
    int i = 0;

    if (!vodev || !sceneparam) {
        TRACE(0,"The param is null %s",__func__);
        return;
    }

    /* net audio session alloc */
    if (vodev) {
        rf_out_audio_cfg.sample_rate = (enum AUD_SAMPRATE_T)VOW_MIC_SAMPLE_FREQ;
        rf_out_audio_cfg.sample_depth = (enum AUD_BITS_T)SAMPLE_BITS;
        rf_out_audio_cfg.delay = sceneparam->play_interval * VOW_BEAT_TIME_NUM;     /* play retardation */
        rf_out_audio_cfg.mute_state = 0;
        rf_out_audio_cfg.channel_num = VOW_MIC_CH_NUM;
        rf_out_audio_cfg.vol = 15;
        rf_out_audio_cfg.burst_size = 1;

     TRACE(0, "[%s] rf_out_audio_cfg: sample rate: %d, sample depth: %d, delay: %d, channel num: %d", __func__, rf_out_audio_cfg.sample_rate,rf_out_audio_cfg.sample_depth,
     rf_out_audio_cfg.delay, rf_out_audio_cfg.channel_num);
        for (i = 0; i < sceneparam->rf_tx_number; i++) {
            wmic_tran_vsess_id[i] = -1;
            if (sceneparam->input_device & VOW_INPUT_ADC) {
                wmic_tran_vsess_id[i] = vow_session_alloc(vodev, &rf_out_audio_cfg, VOW_SOURCE_ADC, VOW_DEST_WIFI);
                TRACE(0, "%s  VOW_SOURCE_ADC VOW_DEST_WIFI...", __func__);
            }else if(sceneparam->input_device & VOW_INPUT_IIS){
                wmic_tran_vsess_id[i] = vow_session_alloc(vodev, &rf_out_audio_cfg, VOW_SOURCE_IIS, VOW_DEST_WIFI);
                TRACE(0, "%s  VOW_SOURCE_IIS VOW_DEST_WIFI...", __func__);
            }
            if (wmic_tran_vsess_id[i] < 0) {
                TRACE(0, "%s:%d, vow_session_alloc fail, wi2s_tran_vsess_id[%d]=%d", __func__, __LINE__, i, wmic_tran_vsess_id[i]);
                goto FAIL;
            }
        }
    }

    struct AF_STREAM_CONFIG_T stream_cfg;
    vow_memset(&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));

    stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
    stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)VOW_MIC_SAMPLE_FREQ;

    /* adc codec for record */
    stream_cfg.channel_num = VOW_MIC_CH_NUM;
    stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);

    stream_cfg.data_ptr = dma_mic_bufffer_sz;
    stream_cfg.data_size = DMA_VOW_MIC_SIZE;
    stream_cfg.handler = vow_mic_dma_callback;
    stream_cfg.device = VOW_MIC_STREAM_DEVICE;
    stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
    stream_cfg.vol = 15;
    TRACE(0, "[%s] Capture: sample rate: %d, sample depth: %d, data size: %d, channel num: %d, device: %d", __func__, stream_cfg.sample_rate,stream_cfg.bits,stream_cfg.data_size,
     stream_cfg.channel_num,stream_cfg.device);
    af_stream_open(MIC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);

FAIL:
    return;
}

static bool mic_capture_start = false;
void vow_mic_capture_start(void)
{
    if (mic_capture_start == true)
        return;
    af_stream_start(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    mic_capture_start = true;
}

void vow_mic_capture_stop(void)
{
    if (mic_capture_start == false)
        return;
    af_stream_stop(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    mic_capture_start = false;
}

void vow_mic_ctrl_onff(uint8_t onoff)
{
    vow_mic_onoff = onoff;
}

void vow_mic_deinit(void)
{
    memset(dma_mic_bufffer_sz, 0, sizeof(dma_mic_bufffer_sz));
    memset(&rf_out_audio_cfg, 0, sizeof(VOW_AUDIO_CFG));
    wmic_tran_vsess_id[0] = -1;
    vow_mic_onoff = 0;
    mic_capture_start = false;
}

#ifdef UTILS_ESHELL_EN
static void vow_mic_ctrl(int argc, char *argv[])
{
    if (argc < 2) {
        return ;
    }
    vow_mic_onoff = atoi(argv[1]);
    if (vow_mic_onoff) {
        vow_mic_capture_start();
    } else {
        vow_mic_capture_stop();
    }
    TRACE(0,"### vow_mic_onoff = %u", vow_mic_onoff);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "mic_onoff", "mic_onoff 0/1/2", vow_mic_ctrl);
#endif