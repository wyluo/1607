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
#include "speech_test.h"
#include "cmsis_os.h"

#include "app_utils.h"
#include "audioflinger.h"
#include "app_overlay.h"

#include "speech_mics_calibration.h"
#include "speech_memory.h"
#include "speech_ssat.h"
#include "arm_math.h"
#include "audio_dump.h"

#include "bt_sco_chain.h"
static int tx_sample_rate = 16000;
static int rx_sample_rate = 16000;

#define FRAME_LEN       (240)
#define CHANNEL_NUM     (SPEECH_CODEC_CAPTURE_CHANNEL_NUM)
#define TEMP_BUF_SIZE   (FRAME_LEN * CHANNEL_NUM * 2 * 2)

#define SPEECH_MEM_POOL_SIZE    (1024*100)
static uint8_t speech_buf[SPEECH_MEM_POOL_SIZE];
static int speech_len = SPEECH_MEM_POOL_SIZE;

static short POSSIBLY_UNUSED mic1_buf[FRAME_LEN];
static short POSSIBLY_UNUSED mic2_buf[FRAME_LEN];
static float POSSIBLY_UNUSED mic2_ft_caliration_coef[FRAME_LEN+1];
static uint8_t af_capture_buf[TEMP_BUF_SIZE];

static uint32_t cnt = 0;
static uint32_t speech_com_capture_callback(uint8_t *buf, uint32_t len)
{
    short *pcm_buf = (short*)buf;
    int pcm_len = len / 2;
    // uint32_t pcm_mic_len = pcm_len / 2;

    speech_tx_process(pcm_buf, NULL, &pcm_len);
    // TRACE(2,"[%s] cnt = %d", __func__, cnt++);
    // TRACE(0,"[test] trace manager!!!");

    // TRACE(0,"[audio dump] Test huoyj");
    // TRACE(0,"[audio dump] huoyj AUDIO_DUMP")

    return pcm_len * 2;
}

int speech_com_start(bool on)
{
    static bool isRun =  false;
    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_104M;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (isRun == on)
    {
        return 0;
    }

    if (on)
    {
        af_set_priority(AF_USER_TEST, osPriorityHigh);
        freq = APP_SYSFREQ_208M;

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);
        TRACE(1,"bt_sco_player: app_sysfreq_req %d", freq);
        //TRACE(1,"sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));

        app_overlay_select(APP_OVERLAY_HFP);
        
        // Initialize Cqueue
        cnt = 0;

        // Initialize stream process
        speech_init(tx_sample_rate, rx_sample_rate, SPEECH_PROCESS_FRAME_MS, SPEECH_PROCESS_FRAME_MS, SPEECH_SCO_FRAME_MS, speech_buf, speech_len);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)CHANNEL_NUM;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = speech_com_capture_callback;
        stream_cfg.data_ptr = af_capture_buf;

        TRACE(2,"capture sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);

        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        // TRACE(0,"af start on");
    }
    else
    {
        // Close stream
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);       
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);

        // deinitialize stream process
        speech_deinit();

        TRACE(0,"bt_sco_player off");
        app_overlay_unloadall();
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
    }

    isRun=on;
    return 0;   
}

static bool speech_com_status = true;
void speech_com_test(void)
{
    TRACE(2,"[%s] status = %d", __func__, speech_com_status);

    speech_com_start(speech_com_status);
    speech_com_status = !speech_com_status;
}