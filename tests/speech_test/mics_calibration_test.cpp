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

// 0: calibration flow
// 1: verify
#define MICS_CALIBRATION_MODE   (0)

SPEECH_MICS_CALIBRATION_CFG_T speech_mics_calibration_cfg = {
    .enable = 1,
    .setup_time = 1,
    .calibration_time = 3,
    .verify_time = 3,
};
SPEECH_MICS_CALIBRATION_STATE_T *speech_mics_calibration_st;
float mic2_ps_mse = 0.0f;


#define FRAME_LEN       (256)
#define CHANNEL_NUM     (2)
#define TEMP_BUF_SIZE   (FRAME_LEN * CHANNEL_NUM * 2 * 2)

#define SPEECH_MEM_POOL_SIZE    (1024*70)
// static uint8_t *g_speech_mem_pool = NULL;
static uint8_t g_speech_mem_pool[SPEECH_MEM_POOL_SIZE];

static short *mic1_buf = NULL;
static short *mic2_buf = NULL;
static float *mic2_ft_caliration_coef = NULL;
static uint8_t *af_capture_buf = NULL;

static void print_coef(float *coef, int len)
{
    for (int i = 0; i < len; i++)
    {
        TRACE(1,"%d, ", (int)(coef[i]*1000));
        osDelay(2);
    } 
}

static int loop_en = 1;
static int loop_cnt = 0;
static uint32_t capture_callback(uint8_t *buf, uint32_t len)
{
    short *pcm_buf = (short*)buf;
    uint32_t pcm_len = len / 2;
    uint32_t pcm_mic_len = pcm_len / 2;

    if (!loop_en)
    {
        return len;
    }

    // TRACE(2,"[%s] pcm_len = %d", __func__, pcm_len);
    TRACE(1,"loop count = %d", loop_cnt++);

    audio_dump_clear_up();

    // dc_filter_2mic(pcm_buf, pcm_len, 1.0f, 1.0f);

    for (uint32_t i=0; i<pcm_mic_len; i++)
    {
        mic1_buf[i] = pcm_buf[2*i+0];
        mic2_buf[i] = pcm_buf[2*i+1];
    }

    audio_dump_add_channel_data(0, mic1_buf, pcm_mic_len);
    audio_dump_add_channel_data(1, mic2_buf, pcm_mic_len);

#if MICS_CALIBRATION_MODE == 0
    int res;
    
    res = speech_mics_calibration_process(speech_mics_calibration_st, mic1_buf, mic2_buf, pcm_mic_len);

    if (res == SPEECH_MICS_CALIBRATION_RET_OK)
    {
        speech_mics_calibration_ctl(speech_mics_calibration_st, SPEECH_MICS_CALIBRATION_GET_COEF, mic2_ft_caliration_coef);
        print_coef(mic2_ft_caliration_coef, FRAME_LEN + 1);
        speech_mics_calibration_ctl(speech_mics_calibration_st, SPEECH_MICS_CALIBRATION_GET_PS_MSE, &mic2_ps_mse);
        TRACE(2,"[%s] ps_mse(x10000) = %d", __func__, (int)(mic2_ps_mse*10000));
        
        // Send OK signal to thread 
        system_send_signal(2);

        loop_en = 0;           
    }
#elif MICS_CALIBRATION_MODE == 1
    speech_mics_calibration_test_verify(speech_mics_calibration_st, mic1_buf, mic2_buf, pcm_mic_len);
#else
#error "MICS_CALIBRATION_MODE is invalid!"
#endif

    audio_dump_add_channel_data(2, mic1_buf, pcm_mic_len);
    audio_dump_add_channel_data(3, mic2_buf, pcm_mic_len);

    audio_dump_run();

    return pcm_len * 2;
}

// float mic2_ft_gain[] = {0.395000,0.809000,0.939000,1.748000,1.904000,1.957000,1.944000,1.906000,1.935000,1.940000,1.937000,1.931000,1.929000,1.911000,1.887000,1.871000,1.846000,1.779000,1.748000,2.086000,2.055000,2.002000,1.903000,1.885000,1.854000,1.848000,1.848000,1.844000,1.852000,1.870000,1.866000,1.843000,1.838000,1.824000,1.861000,1.871000,1.866000,1.833000,1.800000,1.769000,1.749000,1.690000,1.664000,1.573000,1.602000,1.692000,1.759000,1.758000,1.698000,1.628000,1.525000,1.509000,1.492000,1.515000,1.530000,1.644000,1.653000,1.617000,1.667000,1.746000,1.663000,1.606000,1.560000,1.500000,1.579000,1.632000,1.623000,1.549000,1.524000,1.512000,1.493000,1.476000,1.421000,1.396000,1.386000,1.459000,1.463000,1.496000,1.568000,1.544000,1.555000,1.547000,1.619000,1.630000,1.574000,1.491000,1.414000,1.383000,1.352000,1.464000,1.474000,1.450000,1.419000,1.425000,1.411000,1.479000,1.517000,1.486000,1.428000,1.389000,1.330000,1.284000,1.267000,1.249000,1.256000,1.215000,1.250000,1.402000,1.386000,1.334000,1.287000,1.329000,1.337000,1.292000,1.226000,1.212000,1.142000,1.087000,1.086000,1.112000,1.145000,1.194000,1.163000,1.131000,1.162000,1.166000,1.259000,1.218000,1.218000,1.322000,1.347000,1.436000,1.890000,1.693000,1.591000,1.518000,1.422000,1.345000,1.331000,1.308000,1.330000,1.305000,1.218000,1.286000,1.340000,1.399000,1.406000,1.353000,1.280000,1.246000,1.185000,1.129000,1.014000,0.985000,0.981000,1.189000,1.533000,1.694000,1.613000,1.464000,1.419000,1.448000,1.449000,1.442000,1.367000,1.283000,1.232000,1.381000,1.484000,1.497000,1.554000,1.438000,1.365000,1.326000,1.332000,1.335000,1.367000,1.301000,1.288000,1.168000,1.103000,1.067000,1.026000,1.076000,1.126000,1.068000,1.045000,0.978000,0.926000,0.939000,0.854000,0.772000,0.902000,0.742000,1.073000,1.220000,1.177000,1.762000,1.573000,1.390000,1.406000,1.148000,1.054000,1.210000,1.344000,1.849000,2.078000,1.756000,1.646000,1.597000,1.447000,1.322000,1.279000,1.007000,0.921000,0.871000,0.864000,1.067000,1.129000,1.128000,1.027000,0.983000,0.889000,0.774000,0.759000,0.724000,0.949000,1.237000,1.499000,1.658000,1.837000,1.492000,1.452000,1.151000,1.100000,0.996000,0.986000,1.023000,1.071000,1.252000,1.295000,1.309000,1.343000,1.220000,1.161000,1.142000,1.041000,0.974000,0.885000,0.799000,0.669000,0.732000,0.953000,0.861000,0.881000,0.988000,0.891000};
float mic2_ft_gain[] = {0.484000,0.721000,1.591000,3.140000,3.178000,3.156000,3.161000,3.170000,3.124000,3.136000,3.134000,3.131000,3.122000,3.093000,3.077000,3.105000,3.107000,3.076000,3.065000,3.026000,2.979000,2.943000,2.924000,2.958000,2.918000,2.831000,2.814000,2.790000,2.878000,2.867000,2.817000,2.784000,2.767000,2.807000,2.842000,2.821000,2.791000,2.756000,2.722000,2.741000,2.802000,2.800000,2.801000,2.837000,2.852000,2.959000,2.616000,2.305000,2.285000,2.283000,2.283000,2.314000,2.338000,2.338000,2.331000,2.306000,2.309000,2.287000,2.311000,2.333000,2.311000,2.308000,2.318000,2.377000,2.362000,2.329000,2.263000,2.214000,2.092000,2.039000,2.064000,2.097000,2.105000,2.070000,2.064000,2.073000,2.082000,2.075000,2.044000,2.015000,2.022000,1.985000,1.947000,1.963000,1.974000,1.943000,1.944000,1.888000,1.874000,1.951000,2.025000,2.020000,2.022000,2.007000,1.980000,1.972000,1.933000,1.927000,1.920000,1.940000,1.950000,1.867000,1.768000,1.733000,1.747000,1.736000,1.724000,1.678000,1.709000,1.742000,1.767000,1.754000,1.738000,1.735000,1.760000,1.731000,1.686000,1.718000,1.745000,1.738000,1.747000,1.718000,1.690000,1.712000,1.713000,1.747000,1.751000,1.699000,1.704000,1.752000,1.721000,1.618000,1.572000,1.486000,1.360000,1.379000,1.378000,1.369000,1.420000,1.448000,1.419000,1.426000,1.456000,1.500000,1.533000,1.591000,1.584000,1.538000,1.530000,1.550000,1.579000,1.594000,1.603000,1.625000,1.625000,1.620000,1.598000,1.558000,1.522000,1.495000,1.464000,1.444000,1.451000,1.432000,1.408000,1.398000,1.368000,1.359000,1.405000,1.421000,1.391000,1.396000,1.407000,1.425000,1.447000,1.417000,1.415000,1.448000,1.462000,1.427000,1.392000,1.362000,1.320000,1.293000,1.280000,1.283000,1.282000,1.287000,1.267000,1.260000,1.290000,1.300000,1.263000,1.283000,1.306000,1.268000,1.291000,1.296000,1.292000,1.317000,1.359000,1.349000,1.348000,1.367000,1.372000,1.379000,1.376000,1.388000,1.402000,1.420000,1.435000,1.387000,1.356000,1.372000,1.357000,1.329000,1.318000,1.309000,1.293000,1.288000,1.276000,1.267000,1.272000,1.247000,1.228000,1.221000,1.227000,1.241000,1.217000,1.208000,1.219000,1.163000,1.134000,1.168000,1.212000,1.222000,1.263000,1.311000,1.317000,1.269000,1.262000,1.240000,1.206000,1.194000,1.207000,1.237000,1.242000,1.203000,1.173000,1.122000,1.177000,1.213000,1.158000,1.163000,1.166000,1.199000,2.949000};
int test_mode_2mic_calibrate(bool on)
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

        // app_audio_mempool_init();

        loop_en = 1;
        loop_cnt = 0;
        
        // Initialize Cqueue

        // Initialize speech heap
        // app_audio_mempool_get_buff(&g_speech_mem_pool, SPEECH_MEM_POOL_SIZE);
        speech_heap_init(&g_speech_mem_pool[0], SPEECH_MEM_POOL_SIZE);

        mic1_buf = (short *)speech_calloc(FRAME_LEN, sizeof(short));
        mic2_buf = (short *)speech_calloc(FRAME_LEN, sizeof(short));
        mic2_ft_caliration_coef = (float *)speech_calloc(256+1, sizeof(float));

        // Initialize stream process
        speech_mics_calibration_st = speech_mics_calibration_create(&speech_mics_calibration_cfg, FRAME_LEN, 16000);

#if MICS_CALIBRATION_MODE == 1
        speech_mics_calibration_ctl(speech_mics_calibration_st, SPEECH_MICS_CALIBRATION_SET_COEF, mic2_ft_gain);
#endif

        audio_dump_init(FRAME_LEN, sizeof(short), 4);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = capture_callback;
        // app_audio_mempool_get_buff(&af_capture_buf, stream_cfg.data_size);
        af_capture_buf = (uint8_t *)speech_calloc(stream_cfg.data_size, sizeof(uint8_t));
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
        speech_mics_calibration_destroy(speech_mics_calibration_st);

        // deinitialize Cqueue
        speech_free(mic1_buf);
        speech_free(mic2_buf);
        speech_free(mic2_ft_caliration_coef);
        speech_free(af_capture_buf);
        
        // deinitialize speech heap
        size_t total = 0, used = 0, max_used = 0;
        speech_memory_info(&total, &used, &max_used);
        TRACE(3,"SPEECH MALLOC MEM: total - %d, used - %d, max_used - %d.", total, used, max_used);
        ASSERT(used == 0, "[%s] used != 0", __func__);

        TRACE(0,"bt_sco_player off");
        app_overlay_unloadall();
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
    }

    isRun=on;
    return 0;   
}

static bool mics_calibration_mode = true;
void mics_calibration_test(void)
{
    TRACE(2,"[%s] mode = %d", __func__, mics_calibration_mode);

    test_mode_2mic_calibrate(mics_calibration_mode);
    mics_calibration_mode = !mics_calibration_mode;
}