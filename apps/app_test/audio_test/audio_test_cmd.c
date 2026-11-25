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
#include "stdio.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "plat_types.h"
#include "string.h"
#include <stdlib.h>
#include "audio_test_defs.h"
#include "audio_test_cmd.h"
#include "app_utils.h"
#include "app_trace_rx.h"
#ifdef APP_DEBUG_TOOL_TOTA
#include "app_tota_cmd_handler.h"
#endif
#include "app_key.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include "audioflinger.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "app_bt_audio.h"
#include "audio_player_adapter.h"

#ifndef AF_DEVICE_INT_CODEC_DISABLE
#include CHIP_SPECIFIC_HDR(reg_codec)
#endif

#include "anc_process.h"
#include "audio_test_tool.h"
#include "dma_polling_demo.h"

#if defined(ANC_APP)
#include "app_anc.h"
#include "app_anc_utils.h"
#endif

#if defined(DSP_M55)
#include "mcu_dsp_m55_app.h"
#endif

#if defined(DSP_HIFI4)
#include "mcu_dsp_hifi4_app.h"
#endif

#if (defined(CHIP_SUBSYS_BTH) || defined(__SYS_AS_MAIN__))
#include "mcu_cross_core.h"
#endif

#ifdef DMA_AUDIO_APP
#include "dma_audio_svr.h"
#endif

#ifdef PSAP_SW_APP
#include "psap_sw_app.h"
// #include "psap_sw_app_ctrl.h"
extern void psap_sw_app_ctrl_test(const char *cmd);
#endif

#ifdef ETHOSU_TEST
#include "ethosu_test.h"
#endif

#if defined(MCX_ENABLE) && defined(MCX_DEMO)
#include "mcx_example.h"
#endif

#define AUDIO_TEST_LOG_I(str, ...)      TR_INFO(TR_MOD(TEST), "[AUDIO_TEST]" str, ##__VA_ARGS__)

extern void app_debug_tool_printf(const char *fmt, ...);

static bool g_tool_rsp_flag = false;
static char g_tool_print_buf[512];

bool app_debug_tool_get_rsp_flag(void)
{
    return g_tool_rsp_flag;
}

void app_debug_tool_set_rsp_flag(bool val)
{
    g_tool_rsp_flag = val;
}

WEAK void app_debug_tool_printf(const char *fmt, ...)
{
    va_list arg;
    char *buf_ptr = g_tool_print_buf;

    memset(g_tool_print_buf, 0, sizeof(g_tool_print_buf));

    va_start(arg, fmt);
    vsprintf(buf_ptr, fmt, arg);
    va_end(arg);

    strcat(buf_ptr, "\r");

    ASSERT(strlen(g_tool_print_buf) < sizeof(g_tool_print_buf),
        "[%s] Invalid length: %d", __func__, strlen(g_tool_print_buf));

    TRACE(2, "[%s] %s", __func__, g_tool_print_buf);

    // Response to PC tool
    TRACE(1, "%s", g_tool_print_buf);
    app_debug_tool_set_rsp_flag(true);
}

// Single-packet data upper limit reported to the PC debug tool.
// TOTA: OP_TOTA_SET_CUSTOMER_CMD payload param
// = APP_TOTA_CMD_MAXIMUM_PAYLOAD_SIZE - 2*sizeof(uint16_t) (command header = 4).
// Serial port: bounded by the trace RX buffer size.
// Both keep a 32B margin to stay on the conservative side.
#ifdef APP_DEBUG_TOOL_TOTA
#define AUDIO_TEST_FRAME_SIZE      (APP_TOTA_CMD_MAXIMUM_PAYLOAD_SIZE - 2 * sizeof(uint16_t) - 32)
#else
#define AUDIO_TEST_FRAME_SIZE      (APP_TRACE_RX_BUF_SIZE - 32)
#endif

static void audio_test_get_frame_size(const char *cmd)
{
    TRACE(0, "[%s] cmd len: %d", __func__, strlen(cmd));

    app_debug_tool_printf("[CMD] frame_size: %u", AUDIO_TEST_FRAME_SIZE);
}

/**
 * Usage:
 *  1. CMD Format: e.g. [audio_test,anc_switch]
 **/

static void audio_test_i2c_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

    hal_iomux_set_analog_i2c();
}

static void audio_test_anc_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#if defined(ANC_APP)
    if (strlen(cmd) > 0) {
        uint32_t mode = 0;
        sscanf(cmd, "%d", &mode);

        AUDIO_TEST_LOG_I("[%s] mode: %d", __func__, mode);
        ASSERT(mode < APP_ANC_MODE_QTY, "[%s] mode is invalid: %d", __func__, mode);
        app_anc_switch(mode);
    } else {
        app_anc_loop_switch();
    }
#endif
}

#ifdef AUDIO_ANC_FIR_HW_TEST
#include "anc_fir_coeff_config.h"
#include "anc_process.h"
struct_anc_fir_cfg fir_cfg0 = {
    .anc_fir_cfg_ff_l={
        .fir_bypass_flag=0,
        .fir_len=80,
        .fir_coef[0]=32767*256,
        .fir_step=12,
    },
};
struct_anc_fir_cfg fir_cfg1 = {
    .anc_fir_cfg_ff_l={
        .fir_bypass_flag=0,
        .fir_len=80,
        .fir_coef[0]=32767*256,
        .fir_step=12,
    },
};
struct_anc_fir_cfg fir_cfg2 = {
    .anc_fir_cfg_ff_l={
        .fir_bypass_flag=0,
        .fir_len=80,
        .fir_coef[0]=0,
        .fir_step=12,
    },
};

static const float fir_coef0[80] = {
    #include "fir_800hz_80order_notch.txt"
    // #include "fir_100_800hz_160order_notch"
};
#endif

static void audio_test_fir_test(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#ifdef AUDIO_ANC_FIR_HW_TEST
    static int flag = 0;

    if (flag == 0) {
        for (int i=0; i< sizeof(fir_coef0)/sizeof(fir_coef0[0]); ++i) {
            fir_cfg0.anc_fir_cfg_ff_l.fir_coef[i] = (int32_t)(fir_coef0[i]*32767*256);
        }

        anc_fir_set_status(true);
        anc_fir_set_order_step(160, 12);

        app_anc_switch(APP_ANC_MODE1);
        osDelay(1000);
        anc_fir_open(&fir_cfg0, ANC_FEEDFORWARD);
        anc_fir_coeff_config_init();
        anc_set_fir_cfg(&fir_cfg0, ANC_FEEDFORWARD);
        // anc_fir_set_coeff(ANC_FIR_CHANNEL_FF_L, (float*)fir_coef0, 512);
        TRACE(0, "ANC FIR open !!!!");
    } else if (flag == 1) {
        TRACE(0, "ANC FIR coef setting flag1 !!!!");
        anc_set_fir_cfg(&fir_cfg1, ANC_FEEDFORWARD);
        // anc_fir_set_coeff(ANC_FIR_CHANNEL_FF_L, (float*)fir_coef_bypass, 512); // set fir coeff
    } else if (flag == 2) {
        TRACE(0, "ANC FIR coef setting flag2 !!!!");
        anc_set_fir_cfg(&fir_cfg2, ANC_FEEDFORWARD);
        flag = 0;
    }

    ++flag;
#endif
}


#if defined(PSAP_APP)
extern int32_t assist_psap_ns_set_denoise_level(int32_t level);
#endif
static int32_t uart_psapns_level = -1;
static void audio_test_psap_ns_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s...", __func__, cmd);

    uart_psapns_level = atoi(&cmd[0]);
#if defined(PSAP_APP)
    assist_psap_ns_set_denoise_level(uart_psapns_level);
#else
    AUDIO_TEST_LOG_I("[%s] please define PSAP_APP first!!!", __func__);
#endif
}

static void audio_test_anc_gain_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#if defined(ANC_APP)
    static bool flag = false;
    if (flag) {
        app_anc_set_gain_f32(ANC_GAIN_USER_TUNING, PSAP_FEEDFORWARD, 1.0, 1.0);
    } else {
        app_anc_set_gain_f32(ANC_GAIN_USER_TUNING, PSAP_FEEDFORWARD, 0.0, 0.0);
    }

    flag = !flag;
#endif
}

extern int32_t audio_test_stream(uint32_t mic_ch_map);
static void audio_test_stream_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));

#if defined(AUDIO_TEST_STREAM)
    uint32_t mic_ch_map = 0;
    if (strlen(cmd) > 0) {
        sscanf(cmd, "%x", &mic_ch_map);

        AUDIO_TEST_LOG_I("[%s] mic_ch_map: 0x%x", __func__, mic_ch_map);
    }
    audio_test_stream(mic_ch_map);
#endif
}

extern int32_t audio_developer_test(bool audio_dump_en, bool data_dump_en, bool plot_en);
static void audio_test_audio_developer(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));

#if defined(AUDIO_TEST_AUDIO_DEVELOPER)
    uint32_t audio_dump_en = true;
    uint32_t data_dump_en = true;
    uint32_t plot_en = true;

    if (strlen(cmd) > 0) {
        sscanf(cmd, "audio_dump:%u, data_dump:%u, plot:%u", &audio_dump_en, &data_dump_en, &plot_en);
    }
    audio_developer_test(audio_dump_en, data_dump_en, plot_en);
#endif
}

extern int32_t audio_test_playback(uint32_t fs, uint32_t type, float gain);
static void audio_test_playback_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));

#if defined(AUDIO_TEST_PLAYBACK)
    uint32_t fs = 48000;
    uint32_t type = 1000;
    int32_t gain = 0;
    if (strlen(cmd) > 0) {
        sscanf(cmd, "fs=%d,type=%d,gain=%d", &fs, &type, &gain);

        AUDIO_TEST_LOG_I("[%s] type: %d", __func__, type);
    }
    audio_test_playback(fs, type, (float)gain);
#endif
}

#ifdef ANC_ASSIST_ENABLED
#include "app_anc_assist.h"
struct voice_assist_user_map {
    char *user_name;
    app_voice_assist_handler_t open;
    app_voice_assist_handler_t close;
};

#if defined(VOICE_ASSIST_ANC_STREAM_ENABLED)
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_anc.h"
static int32_t _app_voice_assist_anc_open(void)
{
    return app_voice_assist_anc_open();
}
static int32_t _app_voice_assist_anc_close(void)
{
    return app_voice_assist_anc_close();
}
#endif
#if defined(VOICE_ASSIST_DEMO_STREAM_ENABLED)
#include "app_voice_assist_demo.h"
#endif
#if defined(VOICE_ASSIST_DEMO_AP_STREAM_ENABLED)
#include "app_voice_assist_demo_ap.h"
#endif
#if defined(VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED)
#include "app_voice_assist_vpu_wsd_standalone.h"
#endif
#if defined(VOICE_ASSIST_BES_LOCAL_KWS_STREAM_ENABLED)
#include "app_voice_assist_bes_local_kws.h"
#endif
#if defined(VOICE_ASSIST_NOISE_ADAPT_ANC_ENABLED)
#include "app_voice_assist_noise_adapt_anc.h"
#endif

static const struct voice_assist_user_map string_map[] = {
#if defined(VOICE_ASSIST_ANC_STREAM_ENABLED)
    {"anc", _app_voice_assist_anc_open, _app_voice_assist_anc_close},
#endif
#if defined(VOICE_ASSIST_BES_LOCAL_KWS_STREAM_ENABLED)
    {"bes_local_kws", app_voice_assist_bes_local_kws_open, app_voice_assist_bes_local_kws_close},
#endif
#if defined(VOICE_ASSIST_DEMO_STREAM_ENABLED)
    {"demo", app_voice_assist_demo_open, app_voice_assist_demo_close},
#endif
#if defined(VOICE_ASSIST_DEMO_AP_STREAM_ENABLED)
    {"demo_ap", app_voice_assist_demo_ap_open, app_voice_assist_demo_ap_close},
#endif
#if defined(VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED)
    {"vpu_wsd_standalone", app_voice_assist_vpu_wsd_standalone_open, app_voice_assist_vpu_wsd_standalone_close},
#endif
#if defined(VOICE_ASSIST_NOISE_ADAPT_ANC_ENABLED)
    {"noise", app_voice_assist_noise_adapt_anc_open, app_voice_assist_noise_adapt_anc_close},
#endif
    {NULL, NULL, NULL}
};

void audio_test_voice_assist_execute(const char *user, const char *action) {
    for (int i = 0; string_map[i].user_name != NULL; i++) {
        if (strcmp(user, string_map[i].user_name) == 0) {
            if (strcmp(action, "open") == 0) {
                string_map[i].open();
            } else if (strcmp(action, "close") == 0) {
                string_map[i].close();
            } else {
                AUDIO_TEST_LOG_I("Invalid action: %s", action);
            }
            return;
        }
    }
    AUDIO_TEST_LOG_I("Invalid user %s. Please check the user name or corresponding macro", user);
}
#endif

static void audio_test_voice_assist_switch(const char *cmd)
{
#ifdef ANC_ASSIST_ENABLED
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
    char user[20];
    char action[10];
    if (sscanf(cmd, "%19s %9s", user, action) == 2) {
        audio_test_voice_assist_execute(user, action);
    } else {
        AUDIO_TEST_LOG_I("Invalid command format. Expected: <user> <open|close>");
    }
#endif
}

#if defined(ANC_ASSIST_ENABLED)
#include "app_voice_assist_ai_voice.h"
#include "audioflinger.h"
#endif

static void audio_test_kws_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_AI_VOICE_ENABLED)

    struct AF_STREAM_CONFIG_T kws_stream_cfg;
    kws_stream_cfg.sample_rate    = AUD_SAMPRATE_16000;
    kws_stream_cfg.channel_num    = AUD_CHANNEL_NUM_1;
    kws_stream_cfg.bits           = AUD_BITS_16;
    kws_stream_cfg.device         = AUD_STREAM_USE_INT_CODEC;
    kws_stream_cfg.io_path        = AUD_INPUT_PATH_ASRMIC;
    kws_stream_cfg.vol            = 12;
    kws_stream_cfg.handler        = NULL;
    kws_stream_cfg.data_ptr       = NULL;
    kws_stream_cfg.data_size      = 0;
    TRACE(0,"111");
    static bool flag = true;
    if (flag) {
        // FIXME: Create a stream_cfg
        app_voice_assist_ai_voice_open(ASSIST_AI_VOICE_MODE_KWS, &kws_stream_cfg, NULL);
    } else {
        app_voice_assist_ai_voice_close();
    }

    flag = !flag;
#endif
}

void audio_test_kws(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#if defined(NN_KWS) && defined(NN_KWS_TEST)
    nn_kws_test();
#endif
}

void audio_test_vad(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#if defined(NN_VAD) && defined(NN_VAD_TEST)
    nn_vad_test();
#endif
}

#if defined(ANC_ASSIST_ENABLED)
int32_t app_voice_assist_wd_open(void);
int32_t app_voice_assist_wd_close(void);
#endif
static void audio_test_wd_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#if defined(ANC_ASSIST_ENABLED)
    static bool flag = true;
    if (flag) {
        app_voice_assist_wd_open();
    } else {
        app_voice_assist_wd_close();
    }

    flag = !flag;
#endif
}

#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_STERO_WSD_ENABLED)
#include "app_voice_assist_stereo_wsd.h"
#endif

static void audio_test_anc_assist_stereo_wsd_switch(const char *cmd)
{
#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_STERO_WSD_ENABLED)
    static bool flag = true;
    if (flag) {
        app_voice_assist_stereo_wsd_open();
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
        flag = 0;
    } else {
        app_voice_assist_stereo_wsd_close();
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
        flag = 1;
    }
#endif
}

#if defined(SPEECH_BONE_SENSOR)
#include "speech_bone_sensor.h"
#endif
static void audio_test_bone_sensor_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#if defined(SPEECH_BONE_SENSOR)
    static bool flag = true;
    if (flag) {
        speech_bone_sensor_open(16000, 120);
        speech_bone_sensor_start();
    } else {
        speech_bone_sensor_stop();
        speech_bone_sensor_close();
    }

    flag = !flag;
#endif
}

static void audio_test_prompt_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#if 1//defined(ANC_ASSIST_ENABLED)
    int prompt_buf[6] = {14, 15, 16, 17, 18, 19};
    static int prompt_cnt = 0;

    AUD_ID_ENUM id_tmp = (AUD_ID_ENUM)prompt_buf[prompt_cnt];
    TRACE(1,"[%s],id = 0x%x",__func__,(int)id_tmp);
    audio_player_play_prompt(id_tmp, 0);

    prompt_cnt++;

    if(6<= prompt_cnt)
        prompt_cnt = 0;

#endif
}

extern int32_t bt_sco_chain_bypass_tx_algo(uint32_t sel_ch);
static void audio_test_bypass_tx_algo(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

    uint32_t ch = 0;
    sscanf(cmd, "ch=%d", &ch);

    AUDIO_TEST_LOG_I("[%s] ch: %d", __func__, ch);
    bt_sco_chain_bypass_tx_algo(ch);
}

static void audio_test_input_param(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

    int32_t val1 = 0;
    int32_t val2 = 0;
    sscanf(cmd, "val1=%d val2=%d", &val1, &val2);

    AUDIO_TEST_LOG_I("[%s] val1: %d, val2: %d", __func__, val1, val2);
}

static void audio_test_call_algo_cfg(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

}

static void audio_test_sco_codec_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

#if defined(AUDIO_TEST_SCO_CODEC)
    extern int32_t audio_test_sco_codec(void);
    audio_test_sco_codec();
#endif
}

static void audio_test_psap_sw(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);
#ifdef PSAP_SW_APP
    if (!strcmp(cmd, "on")) {
        psap_sw_app_open();
    } else if (!strcmp(cmd, "off")) {
        psap_sw_app_close();
    } else {
        AUDIO_TEST_LOG_I("invalid cmd");
    }
#else
    AUDIO_TEST_LOG_I("please define PSAP_SW_APP first!!!");
#endif
}

#ifdef VOICE_ASSIST_LL
extern int32_t voice_assist_ll_app_open(void);
extern int32_t voice_assist_ll_app_close(void);
#endif

static void audio_test_voice_assist_ll(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);
#ifdef VOICE_ASSIST_LL
    if(!strcmp(cmd, "on")){
        voice_assist_ll_app_open();
    }else if(!strcmp(cmd, "off")){
        voice_assist_ll_app_close();
    }else{
        AUDIO_TEST_LOG_I("invalid cmd");
    }
#else
    AUDIO_TEST_LOG_I("please define VOICE_ASSIST_LL first!!!");
#endif
}

#ifdef PSAP_SW_APP
extern int32_t psap_sw_set_reverb(float *data);
#endif
static void audio_test_psap_reverb(const char *cmd)
{
    AUDIO_TEST_LOG_I(" %s...", __func__);
#if defined(PSAP_SW_APP) && !defined(PSAP_SW_THIRDPARTY)
    uint32_t val[10];
    float data[10];
    sscanf(cmd, "%d, %d, %d, %d", &val[0], &val[1], &val[2], &val[3]);
    data[0] = (float)val[0];
    data[1] = (float)val[1];
    data[2] = (float)val[2];
    data[3] = (float)val[3];

    psap_sw_set_reverb(data);
#endif
}

/*
 * audio_test_dma_audio - The test command handler for DMA AUDIO APP.
 * The test command usage:
 *      audio_test:dma_audio on                  - enable dma audio app
 *      audio_test:dma_audio loop_on             - enable adda loop stream
 *      audio_test:dma_audio dac1_on             - enable dac1 stream
 *      audio_test:dma_audio dac2_on             - enable dac2 stream
 *      audio_test:dma_audio adc1_on             - enable adc1 stream

 *      audio_test:dma_audio off                 - disable dma audio app
 *      audio_test:dma_audio loop_off            - disable adda loop stream
 *      audio_test:dma_audio dac1_off            - disable dac1 stream
 *      audio_test:dma_audio dac2_off            - disable dac2 stream
 *      audio_test:dma_audio adc1_off            - disable dac2 stream
 *
 */
static void audio_test_dma_audio(const char *cmd)
{
    if (cmd == NULL) {
        AUDIO_TEST_LOG_I("null cmd");
        return;
    }
#ifdef DMA_AUDIO_APP
    AUDIO_TEST_LOG_I("[%s]: cmd: %s", __func__, cmd);

    if (!strcmp(cmd, "on")) {
        dma_audio_key_on(DAUD_KEY_NORMAL);
    } else if (!strcmp(cmd, "off")) {
        dma_audio_key_off(DAUD_KEY_NORMAL);
    } else if (!strcmp(cmd, "loop_on")) {
        dma_audio_key_on(DAUD_KEY_TEST_LOOP);
    } else if (!strcmp(cmd, "loop_off")) {
        dma_audio_key_off(DAUD_KEY_TEST_LOOP);
    } else if (!strcmp(cmd, "dac1_on")) {
        dma_audio_key_on(DAUD_KEY_TEST_PLAY1);
    } else if (!strcmp(cmd, "dac1_off")) {
        dma_audio_key_off(DAUD_KEY_TEST_PLAY1);
    } else if (!strcmp(cmd, "dac2_on")) {
        dma_audio_key_on(DAUD_KEY_TEST_PLAY2);
    } else if (!strcmp(cmd, "dac2_off")) {
        dma_audio_key_off(DAUD_KEY_TEST_PLAY2);
    } else if (!strcmp(cmd, "adc1_on")) {
        dma_audio_key_on(DAUD_KEY_TEST_CAP1);
    } else if (!strcmp(cmd, "adc1_off")) {
        dma_audio_key_off(DAUD_KEY_TEST_CAP1);
    } else {
        AUDIO_TEST_LOG_I("invalid cmd: %s", cmd);
        AUDIO_TEST_LOG_I("cmd usage: audio_test:dma_audio on");
        AUDIO_TEST_LOG_I("cmd usage: audio_test:dma_audio off");
    }
#else
    AUDIO_TEST_LOG_I("[%s]: dummy cmd: %s", __func__, cmd);
#endif

}

static void audio_test_switch_speech_algo_dsp_test(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

#if defined(AUDIO_TEST_SPEECH_ALGO_DSP_TEST)
    extern int32_t audio_test_speech_algo_dsp_test(void);
    audio_test_speech_algo_dsp_test();
#endif
}

static void audio_test_switch_mcx(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

#if defined(MCX_ENABLE) && defined(MCX_DEMO)
    mcx_example_init();
    osDelay(1000);
    mcx_example_main();
    mcx_example_deinit();
#else
    AUDIO_TEST_LOG_I("please define MCX_ENABLE and MCX_DEMO first!!!");
#endif
}

static void audio_test_switch_app_mcpp(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

#ifdef APP_MCPP_CLI
    extern int32_t audio_test_app_mcpp(const char *cmd);
    audio_test_app_mcpp(cmd);
#else
    AUDIO_TEST_LOG_I("please define APP_MCPP_CLI first!!!");
#endif
}

extern void set_adj_eq_state(int val);
static void audio_test_switch_adj_eq(const char *cmd)
{
#ifdef AUDIO_ADJ_EQ
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);
    if(!strcmp(cmd, "on")){
        //TRACE(0, "[%s] adj eq on", __func__);
        set_adj_eq_state(1);
        //app_debug_tool_printf("cmd, %s", "ADJ_EQ_ON");
    }else if(!strcmp(cmd, "off")){
        //TRACE(0, "[%s] adj eq off", __func__);
        set_adj_eq_state(0);
        //app_debug_tool_printf("cmd, %s", "ADJ_EQ_OFF");
    }else{
        app_debug_tool_printf("cmd, invalid cmd");
    }
#endif
}

static void audio_test_prompt_ctrl_anc(const char *cmd)
{
    AUDIO_TEST_LOG_I(" %s...", __func__);
#if defined(PROMPT_CTRL_ANC)
    extern void app_prompt_ctrl_anc(app_anc_mode_t mode);
    extern void app_prompt_ctrl_anc_volume(uint16_t need_update_mode, uint16_t vol_l, uint16_t vol_r);

    uint32_t val[10];
    if (!strncmp(cmd, "anc_volume", strlen("anc_volume"))) {
        sscanf(cmd + strlen("anc_volume "), "%d, %d, %d", &val[0], &val[1], &val[2]);
        app_prompt_ctrl_anc_volume(val[0], val[1], val[2]);
    } else if (!strncmp(cmd, "anc", strlen("anc"))) {
        sscanf(cmd + strlen("anc "), "%d", &val[0]);
        app_prompt_ctrl_anc(val[0]);
    }else{
        AUDIO_TEST_LOG_I("invalid cmd: %s", cmd);
    }
#endif
}

static void audio_test_set_axi_freq(const char *cmd)
{
    uint32_t POSSIBLY_UNUSED freq_mhz = 24;
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

    if (strlen(cmd) > 0) {
        sscanf(cmd, "%u", &freq_mhz);
        AUDIO_TEST_LOG_I("[%s] freq_mhz: %u", __func__, freq_mhz);
    }

#ifdef CORE_SUPPORT_AXI_FREQ
    if (freq_mhz == 192) {
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_192M);
    } else if (freq_mhz == 96) {
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_96M);
    } else {
        if (freq_mhz != 24) {
            TRACE(0, "[%s] Don't support this freq(%d), set freq=24M", __func__, freq_mhz);
        }
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_24M);
    }
#else
    AUDIO_TEST_LOG_I("[%s] ERROR: Enable CORE_SUPPORT_AXI_FREQ firstly", __func__);
#endif
}

static void audio_test_dsp(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#if (defined(CHIP_SUBSYS_BTH) || defined(__SYS_AS_MAIN__))
    const char *core_str = NULL;
    APP_CROSS_CORE_USER_E core_user = APP_CROSS_CORE_USER_QTY;

    // Get core from cmd
    if (!strncmp(cmd, "cp1", strlen("cp1"))) {
        core_user = APP_CROSS_CORE_M55C1_USER_AUDIO_TEST;
        core_str = "cp1";
    } else if (!strncmp(cmd, "cp2", strlen("cp2"))) {
        core_user = APP_CROSS_CORE_M55C2_USER_AUDIO_TEST;
        core_str = "cp2";
    } else if (!strncmp(cmd, "cp", strlen("cp"))) {
        core_user = APP_CROSS_CORE_M55_USER_AUDIO_TEST;
        core_str = "cp";
    } else if (!strncmp(cmd, "hifi", strlen("hifi"))) {
        core_user = APP_CROSS_CORE_HIFI4_USER_AUDIO_TEST;
        core_str = "hifi";
    } else {
        TRACE(0, "[%s] ERROR: Invalid core(%s)", __func__, cmd);
        TRACE(0, "[%s] audio_test: dsp <cp/cp1/cp2/hifi> <on>/<off>", __func__);
        return;
    }

    TRACE(0, "[%s] core: %s", __func__, core_str);

    cmd += strlen(core_str);
    // skip the spaces between the core name and the action
    while (*cmd == ' ') {
        cmd++;
    }

    // Get on/off from cmd
    if (!strcmp(cmd, "on")) {
        app_cross_core_init(core_user);
    } else if (!strcmp(cmd, "off")) {
        app_cross_core_deinit(core_user);
    } else {
        TRACE(0, "[%s] ERROR: Invalid operation(%s)", __func__, cmd);
        TRACE(0, "[%s] audio_test: dsp <cp/cp1/cp2/hifi> <on>/<off>", __func__);
    }
#endif
}

static void audio_test_m55_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#ifdef DSP_M55
    static bool flag = true;
    if (flag) {
        uint32_t wait_cnt = 0;

        app_cross_core_init(APP_CROSS_CORE_M55_USER_AUDIO_TEST);
        while (app_dsp_m55_is_running() == false) {
            hal_sys_timer_delay_us(10);

            if (wait_cnt++ > 300000) {      // 3s
                ASSERT(0, "%s dsp is hung", __func__);
            }
        }
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_96M);
#endif
    } else {
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_32K);
#endif
        osDelay(10);
        app_cross_core_deinit(APP_CROSS_CORE_M55_USER_AUDIO_TEST);
    }

    flag = !flag;
#endif
}

static void audio_test_hifi(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#ifdef DSP_HIFI4
    static bool flag = false;

    if (!strcmp(cmd, "on")) {
        app_dsp_hifi4_init(APP_DSP_HIFI4_USER_INIT);
        flag = true;
    } else if (!strcmp(cmd, "off")) {
        app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_INIT);
        flag = false;
    } else {
        flag = !flag;
        if (flag) {
            app_dsp_hifi4_init(APP_DSP_HIFI4_USER_INIT);
        } else {
            app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_INIT);
        }
    }
#endif
}

extern void audio_adaptive_volume_switch(int val);
static void audio_test_adaptive_volume_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#ifdef AUDIO_ADAPTIVE_VOLUME
    static bool flag = true;
    if (flag) {
        audio_adaptive_volume_switch(1);
        AUDIO_TEST_LOG_I("[%s]: open", __FUNCTION__);
        flag = 0;
    } else {
        audio_adaptive_volume_switch(0);
        AUDIO_TEST_LOG_I("[%s]: close", __FUNCTION__);
        flag = 1;
    }
#endif
}

static void audio_test_psap_sw_ctrl(const char *cmd)
{
    AUDIO_TEST_LOG_I(" %s...", __func__);
#ifdef PSAP_SW_APP
    psap_sw_app_ctrl_test(cmd);
#endif
}

static void audio_test_auto_test_anc(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#if defined(ANC_APP)
    uint32_t test_cnt = 0;
    uint32_t anc_mode = 0;
    uint32_t delay = 0;
    uint32_t delay_max = 1000;

    sscanf(cmd, "delay_max=%d", &delay_max);
    TRACE(2, "[%s] delay_max: %d", __func__, delay_max);

    srand(hal_fast_sys_timer_get());
    while (1) {
        test_cnt++;
        anc_mode = rand() % APP_ANC_MODE_QTY;
        delay = rand() % delay_max;
        TRACE(3, "RANDOM SWITCH ANC %5d: anc_mode: %d, delay: %d", test_cnt, anc_mode, delay);
        app_anc_switch(anc_mode);
        osDelay(delay);
    }
#endif
}

static void audio_test_set_dac_volume(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

    uint32_t vol = 0;
    sscanf(cmd, "vol=%d", &vol);

    uint32_t ret;
    ret = af_stream_set_vol(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, vol);
    if (ret) {
        TRACE(0, "[%s] Error: ret: %d", __func__, ret);
    }
}

static void audio_test_read_codec_reg(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));

#ifndef AF_DEVICE_INT_CODEC_DISABLE
    #define LINE_REG_CNT    (32)

    uint32_t start = 0;
    uint32_t end = 0;
    uint32_t *start_addr = NULL;
    uint32_t *end_addr = NULL;
    uint32_t *loop_addr = NULL;
    uint32_t codec_reg_num = sizeof(struct CODEC_T) / sizeof(uint32_t);
    uint32_t *codec_reg_addr = (uint32_t *)CODEC_BASE;

    if ((codec_reg_addr == NULL) || (codec_reg_num == 0)) {
        TRACE(1, "[%s] WARNING: Can not get reg addr", __func__);
        return;
    }

    if (strlen(cmd) > 0) {
        if (strstr(cmd, "~")) {
            sscanf(cmd, "%x~%x", &start, &end);
        } else if (strstr(cmd, "0x")) {
            sscanf(cmd, "%x", &start);
            end = start;
        } else if (strstr(cmd, "addr")) {
            AUDIO_TEST_LOG_I("[%s] Addr range: 0x%x~0x%x", __func__, CODEC_BASE, CODEC_BASE + sizeof(struct CODEC_T));
            return;
        } else {
            AUDIO_TEST_LOG_I("[%s] Invalid cmd: %s", __func__, cmd);
        }
    }

    start_addr = (uint32_t *)start;
    end_addr = (uint32_t *)end;

    // Dump all reg
    if (start == 0 && end == 0) {
        start_addr = codec_reg_addr;
        end_addr = codec_reg_addr + codec_reg_num - 1;
    }

    if (start_addr < codec_reg_addr || start_addr > end_addr || end_addr > codec_reg_addr + codec_reg_num - 1) {
        TRACE(0, "[%s] Invalid dump addr: %p~%p", __func__, start_addr, end_addr);
    }

    loop_addr = end_addr - ((end_addr - start_addr) % LINE_REG_CNT);

    TRACE(3, "[%s] Dump reg 0x%p ~ 0x%p", __func__, start_addr, end_addr);

    TRACE(0, "#################### DUMP CODEC ####################");
    for (uint32_t *addr=start_addr; addr<loop_addr; addr += LINE_REG_CNT) {
        TRACE_NOCRLF(0, "[%p] ", addr);
        DUMP32("%x,", addr, LINE_REG_CNT);
        // hal_sys_timer_delay_us(100);
    }

    TRACE_NOCRLF(0, "[%p] ", loop_addr);
    DUMP32("%x,", loop_addr, ((end_addr - start_addr) % LINE_REG_CNT) + 1);
    TRACE(0, "####################    END     ####################");
#else
    AUDIO_TEST_LOG_I("[%s] WARNING: AF_DEVICE_INT_CODEC is disabled", __func__);
#endif
}

static void audio_test_write_codec_reg(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));

#ifndef AF_DEVICE_INT_CODEC_DISABLE
    uint32_t addr = 0;
    uint32_t value = 0;
    uint32_t read_value = 0;
    uint32_t *reg_addr = NULL;
    uint32_t codec_reg_num = sizeof(struct CODEC_T) / sizeof(uint32_t);
    uint32_t *codec_reg_addr = (uint32_t *)CODEC_BASE;

    if (strlen(cmd) == 0) {
        TRACE(0, "[%s] ERROR: No command parameter", __func__);
        return;
    }

    // Parse command in format: address=value
    if (sscanf(cmd, "%x=%x", &addr, &value) != 2) {
        TRACE(0, "[%s] ERROR: Invalid command format. Use: write_codec_dig 0xXXXXXXX=0xXXXXXXX", __func__);
        return;
    }

    if ((codec_reg_addr == NULL) || (codec_reg_num == 0)) {
        TRACE(0, "[%s] WARNING: Can not get reg addr", __func__);
        return;
    }

    // Convert address to pointer and validate it's within codec register range
    reg_addr = (uint32_t *)addr;
    if (reg_addr < codec_reg_addr || reg_addr > codec_reg_addr + codec_reg_num - 1) {
        TRACE(0, "[%s] ERROR: Invalid register address: 0x%x", __func__, addr);
        TRACE(0, "[%s] Valid range: 0x%p ~ 0x%p", __func__, codec_reg_addr, codec_reg_addr + codec_reg_num - 1);
        return;
    }

    // Write value to register
    TRACE(0, "[%s] Writing 0x%x to address 0x%x", __func__, value, addr);
    *reg_addr = value;

    // Read back value for verification
    read_value = *reg_addr;
    TRACE(0, "[%s] Read back value: 0x%x", __func__, read_value);

    // Verify the write operation
    if (read_value == value) {
        TRACE(0, "[%s] SUCCESS: Wrote 0x%x to 0x%x, read back 0x%x", __func__, value, addr, read_value);
    } else {
        TRACE(0, "[%s] ERROR: Failed to write 0x%x to 0x%x, read back 0x%x", __func__, value, addr, read_value);
    }
#else
    AUDIO_TEST_LOG_I("[%s] WARNING: AF_DEVICE_INT_CODEC is disabled", __func__);
#endif
}

static void audio_test_audio_stereo_mix_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I(" %s...", __func__);
#if defined(A2DP_AUDIO_STEREO_MIX_CTRL)
    extern void a2dp_audio_stereo_set_mix(bool enable);
    static bool flag = true;
    a2dp_audio_stereo_set_mix(flag);
    flag = !flag;
#endif
}

static void audio_test_a2dp_ch_select(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd='%s'", __func__, cmd);

    extern int a2dp_audio_set_channel_select(int chnl_sel);

    int val = -1;
    if (cmd && cmd[0] != '\0') {
        sscanf(cmd, "%d", &val);
    }

    if (val < 0 || val > 3) {
        TRACE(1, "[a2dp_ch_select] invalid: %d (0=STEREO 1=LRMERGE 2=LCHNL 3=RCHNL)", val);
        app_debug_tool_printf("[CMD] res: 1; info: usage: a2dp_ch_select <0|1|2|3>;");
        return;
    }

    a2dp_audio_set_channel_select(val);
    TRACE(1, "[a2dp_ch_select] chnl_sel=%d", val);
    app_debug_tool_printf("[CMD] res: 0; info: ch_select=%d;", val);
}

static void audio_test_process_vol(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

    uint32_t gain = 0;
    uint32_t ms = 0;
    sscanf(cmd, "gain=%d, ms=%d", &gain, &ms);

    extern int32_t audio_process_vol_start(float gain, uint32_t ms);
    audio_process_vol_start(gain / 100.0, ms);
}

#ifdef AOB_MOBILE_ENABLED
static void aob_start_stream_for_audio_test_new(float frame_len, uint32_t playback_context, uint32_t playback_sample_rate, uint32_t capture_context, uint16_t capture_sample_rate)
{
    const bes_gaf_codec_id_t *AOB_CODEC_ID_LC3 = (bes_gaf_codec_id_t *)"\x06\x00\x00\x00\x00";

    bes_lea_ase_cfg_param_t ase_to_start[] =
    {
        {BES_BLE_GAF_SAMPLE_FREQ_16000, 40, BES_BLE_GAF_DIRECTION_SINK, AOB_CODEC_ID_LC3, BES_BLE_GAF_CONTEXT_TYPE_CONVERSATIONAL},
        {BES_BLE_GAF_SAMPLE_FREQ_16000, 40, BES_BLE_GAF_DIRECTION_SRC, AOB_CODEC_ID_LC3, BES_BLE_GAF_CONTEXT_TYPE_CONVERSATIONAL},
    };

    uint32_t sample_rate[BLE_AUDIO_CONNECTION_CNT];
    uint16_t context_type[BLE_AUDIO_CONNECTION_CNT];

    sample_rate[0] = playback_sample_rate;
    sample_rate[1] = capture_sample_rate;

    context_type[0] = (uint16_t)(1 << playback_context);
    context_type[1] = (uint16_t)(1 << capture_context);

    for (uint32_t i=0; i<BLE_AUDIO_CONNECTION_CNT; i++)
    {
        switch (sample_rate[i])
        {
            case (8000):
                ase_to_start[i].sample_rate = BES_BLE_GAF_SAMPLE_FREQ_8000;
            break;
            case (16000):
                ase_to_start[i].sample_rate = BES_BLE_GAF_SAMPLE_FREQ_16000;
            break;
            case (24000):
                ase_to_start[i].sample_rate = BES_BLE_GAF_SAMPLE_FREQ_24000;
            break;
            case (32000):
                ase_to_start[i].sample_rate = BES_BLE_GAF_SAMPLE_FREQ_32000;
            break;
            case (48000):
                ase_to_start[i].sample_rate = BES_BLE_GAF_SAMPLE_FREQ_48000;
            break;
            default:
            return;
        }

        ase_to_start[i].frame_octet = (uint16_t)(frame_len * sample_rate[i] / 1000 / 4);
        ase_to_start[i].context_type = context_type[i];
    }

    for (uint32_t i = 0; i < BLE_AUDIO_CONNECTION_CNT; i++)
    {
        bes_lea_mobile_stream_start(i, ase_to_start, true);
    }
}
#endif

static void audio_test_le_stream_start(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);

#ifdef AOB_MOBILE_ENABLED
    uint32_t sample_rate = 0;
    uint32_t bap_context = 0;
    sscanf(cmd, "%d,%d", &sample_rate, &bap_context);

    AUDIO_TEST_LOG_I("[%s] sample_rate: %d, bap_context %d", __func__, sample_rate, bap_context);

    aob_start_stream_for_audio_test_new(10, sample_rate, bap_context, sample_rate, bap_context);
#endif
}

static void audio_test_tdm_relay(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

#ifdef TDM_RELAY
    extern int32_t tdm_relay_test_cmd(const char *cmd);
    tdm_relay_test_cmd(cmd);
#endif
}

static void audio_test_audio_sync_tunning(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

#ifdef TDM_RELAY_SYNC_TUNING_ALGO
    uint32_t mode = 0;
    uint32_t Kp = 0;
    uint32_t Ki = 0;
    uint32_t Kd = 0;
    uint32_t coef = 0;

    sscanf(cmd, "mode=%d, Kp=%d, Ki=%d, Kd=%d, coef=%d", &mode, &Kp, &Ki, &Kd, &coef);

    extern void audio_sync_tuning_algo(uint32_t mode, float Kp, float Ki, float Kd, float coef);
    audio_sync_tuning_algo(mode, Kp / 1000.0, Ki / 1000.0, Kd / 1000.0, coef / 1000000.0);
#endif
}

static void audio_test_ethosu(const char *cmd)
{
    uint32_t freq_mhz = 24;
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

    if (strlen(cmd) > 0) {
        sscanf(cmd, "freq=%u", &freq_mhz);
        AUDIO_TEST_LOG_I("[%s] freq_mhz: %u", __func__, freq_mhz);
    }

#ifdef ETHOSU_TEST
    ethosu_test(freq_mhz);
#endif
}

typedef struct {
    char    name[8];
    int     gain0;
    int     gain1;
    int     num;
} PARAM_CFG_T;

static void audio_test_param_cfg(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    PARAM_CFG_T param_cfg;

    if (len != sizeof(PARAM_CFG_T)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(PARAM_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: len is invalid: %d, %d;", len, sizeof(PARAM_CFG_T));
        return;
    }

    memcpy(&param_cfg, cmd + sizeof(uint32_t), len);

    AUDIO_TEST_LOG_I("[%s] param_cfg: %s, %d, %d, %d", __func__,
        param_cfg.name,
        param_cfg.gain0,
        param_cfg.gain1,
        param_cfg.num);
}

#ifdef AUDIO_BASS_ENHANCER
extern void audio_virtual_bass_switch(bool onoff);
#endif
static void audio_test_virtual_bass_switch(const char *cmd)
{
#ifdef AUDIO_BASS_ENHANCER
    if (!strcmp(cmd, "on")) {
        audio_virtual_bass_switch(1);
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
    } else if (!strcmp(cmd, "off")) {
        audio_virtual_bass_switch(0);
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
    } else {
        AUDIO_TEST_LOG_I("invalid cmd: %s", cmd);
        AUDIO_TEST_LOG_I("cmd usage: audio_test: virtual_bass on");
        AUDIO_TEST_LOG_I("cmd usage: audio_test: virtual_bass off");
    }
#endif
}


#ifdef AUDIO_DYNAMIC_BOOST
extern int audio_dynamic_boost_switch(int val);
extern int audio_dynamic_boost_set_dynamic_level(int val);
#endif

static void audio_test_dynamic_boost_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#ifdef AUDIO_DYNAMIC_BOOST
    if (!strcmp(cmd, "on")) {
        audio_dynamic_boost_switch(1);
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
    } else if (!strcmp(cmd, "off")) {
        audio_dynamic_boost_switch(0);
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
    } else {
        AUDIO_TEST_LOG_I("invalid cmd: %s", cmd);
        AUDIO_TEST_LOG_I("cmd usage: audio_test: dynamic_boost on");
        AUDIO_TEST_LOG_I("cmd usage: audio_test: dynamic_boost off");
    }
#endif
}

static void audio_test_dynamic_boost_set_dynamic_level(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#ifdef AUDIO_DYNAMIC_BOOST
    int32_t val;
    sscanf(cmd, "%d", &val);
    audio_dynamic_boost_set_dynamic_level(val);
#endif
}

#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
#include "app_voice_assist_fir_lms.h"
#endif
static void audio_test_fir_status_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
    uint32_t onoff = 0;
    sscanf(cmd, "%d", &onoff);

    AUDIO_TEST_LOG_I("[%s] onoff: %d", __func__, onoff);

    app_voice_assist_fir_lms_set_fir_status(onoff);
#endif
}

static void audio_test_prompt_stereo_test(const char *cmd)
{
#ifdef MEDIA_STEREO_ENABLE
    media_PlayAudio(AUD_ID_STEREO_TEST, 0);
#endif
}

#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_VPU_VAD_ENABLED)
#include "app_voice_assist_vpu_vad.h"
#endif

static void audio_test_assist_vpu_vad_switch(const char *cmd)
{
#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_VPU_VAD_ENABLED)
    static bool flag = true;
    if (flag) {
        app_voice_assist_vpu_vad_open();
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
        flag = 0;
    } else {
        app_voice_assist_vpu_vad_close();
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
        flag = 1;
    }
    flag = !flag;
#endif
}

#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_ASC_ENABLED)
#include "app_voice_assist_asc.h"
#endif

static void audio_test_assist_asc_switch(const char *cmd)
{
#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_ASC_ENABLED)
    static bool flag = true;
    if (flag) {
        app_voice_assist_asc_open();
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
        flag = 0;
    } else {
        app_voice_assist_asc_close();
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
        flag = 1;
    }
#endif
}

#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_CONVERSATION_AWARENESS_ENABLED)
#include "app_voice_assist_conversation_awareness.h"
#endif

static void audio_test_assist_conversation_awareness_switch(const char *cmd)
{
#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_CONVERSATION_AWARENESS_ENABLED)
    static bool flag = true;
    if (flag) {
        app_voice_assist_conversation_awareness_open();
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
        flag = 0;
    } else {
        app_voice_assist_conversation_awareness_close();
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
        flag = 1;
    }
#endif
}

#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_VPU_WSD_ENABLED)
#include "app_voice_assist_vpu_wsd.h"
#endif

static void audio_test_assist_vpu_wsd_switch(const char *cmd)
{
#if defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_VPU_WSD_ENABLED)
    static bool flag = true;
    if (flag) {
        app_voice_assist_vpu_wsd_open();
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
        flag = 0;
    } else {
        app_voice_assist_vpu_wsd_close();
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
        flag = 1;
    }
#endif
}

#if defined(ANC_APP) && defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_ADAPTIVE_MODE_ENABLED)
#include "app_voice_assist_adaptive_mode.h"
#endif

static void audio_test_assist_adaptive_mode_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] ...", __func__);
#if defined(ANC_APP) && defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_ADAPTIVE_MODE_ENABLED)

    static bool flag = false;
    if (flag == false) {
        app_voice_assist_adaptive_mode_open();
    } else {
        app_voice_assist_adaptive_mode_close();
    }
    flag = !flag;
#endif
}

static void audio_test_assist_adaptive_mode_set_gain_db(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd: %s", __func__, cmd);
#if defined(ANC_APP) && defined(ANC_ASSIST_ENABLED) && defined(VOICE_ASSIST_ADAPTIVE_MODE_ENABLED)
    if (strlen(cmd) >= 1) {
        char *end;
        float gain_db = strtof(cmd, &end);
        if(end != cmd){
            app_voice_assist_adaptive_mode_set_gain_db(gain_db);
        }else{
            AUDIO_TEST_LOG_I("[%s] error cmd or param, cmd: %s", __func__, cmd);
        }
    }else{
        AUDIO_TEST_LOG_I("[%s] error cmd or param, cmd: %s", __func__, cmd);
    }
#endif
}

#ifdef AUDIO_ADJ_EQ_REV
extern void app_voice_assist_adj_eq_rev_set_status(int val);
#endif
static void audio_test_switch_adj_eq_rev(const char *cmd)
{
#ifdef AUDIO_ADJ_EQ_REV
    static bool flag = true;
    if (flag) {
        app_voice_assist_adj_eq_rev_set_status(1);
        AUDIO_TEST_LOG_I("[%s]:open", __FUNCTION__);
        flag = 0;
    } else {
        app_voice_assist_adj_eq_rev_set_status(0);
        AUDIO_TEST_LOG_I("[%s]:close", __FUNCTION__);
        flag = 1;
    }
#endif
}

#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
#include "tt_noise_reduction.h"
extern int32_t app_voice_assist_fir_lms_set_tt_ns_cfg(void *cfg);
#endif

static void audio_test_set_tt_ns_cfg(const char *cmd)
{
#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
#define TT_NS_TAPS  (40)

    AUDIO_TEST_LOG_I("[%s] ...", __func__);

    int32_t alpha = 0, denoise_db[2] = {0}, noise_psd_db[2] = {0}, start_freq = 0, end_freq = 0;
    sscanf(cmd, "%d %d %d %d %d %d %d", &alpha, &denoise_db[0], &denoise_db[1], &noise_psd_db[0], &noise_psd_db[1], &start_freq, &end_freq);

    TtNsConfig ns_cfg = {
        .alpha = alpha / 100.f,
        .denoise_dB = {denoise_db[0], denoise_db[1]},
        .noise_psd_dB = {0},
        .start_freq = start_freq,
        .end_freq = end_freq,
    };

    POSSIBLY_UNUSED uint32_t start_idx = MAX(ns_cfg.start_freq * TT_NS_TAPS * 2 / 32000, 0);
    uint32_t end_idx = MIN(ns_cfg.end_freq * TT_NS_TAPS * 2 / 32000, TT_NS_TAPS);

    for (uint32_t i = 0; i < end_idx; i++) {
        ns_cfg.noise_psd_dB[i] = noise_psd_db[0];
    }
    for (uint32_t i = end_idx; i < ARRAY_SIZE(ns_cfg.noise_psd_dB); i++) {
        ns_cfg.noise_psd_dB[i] = noise_psd_db[1];
    }
    ns_cfg.noise_psd_dB[0] -= 6;
    ns_cfg.noise_psd_dB[1] -= 2;

    app_voice_assist_fir_lms_set_tt_ns_cfg(&ns_cfg);
#endif
}
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_STEREO__)
extern int32_t audio_process_stereo_surround_onoff(int32_t onoff);
extern int32_t audio_process_stereo_surround_onoff(int32_t onoff);
int open_flag = 0;
int32_t stereo_surround_status = 0;
#include "app_bt_stream.h"
#endif

static void audio_test_virtual_surround_on(const char *cmd){
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_STEREO__)
    open_flag = 1;
    // app_anc_switch(open_flag);
    stereo_surround_status = open_flag;
    audio_process_stereo_surround_onoff(open_flag);
#endif
}

static void audio_test_virtual_surround_off(const char *cmd){
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_STEREO__)
    open_flag = 0;
    // app_anc_switch(open_flag);
    stereo_surround_status = open_flag;
    audio_process_stereo_surround_onoff(open_flag);
#endif
}

static void audio_test_speech_tuning(const char *cmd)
{
#ifdef SPEECH_TUNING
    extern unsigned int speech_tuning_rx_callback(unsigned char *buf, unsigned int len);

    uint32_t len = 0;
    uint32_t res = 0;

    if (cmd == NULL) {
        app_debug_tool_printf("[CMD] res: 1; info: cmd is null;");
        return;
    }

    memcpy(&len, cmd, sizeof(uint32_t));
    cmd += sizeof(uint32_t);

    res = speech_tuning_rx_callback((unsigned char*)cmd, len);
    if (res) {
        app_debug_tool_printf("[CMD] res: %d; info: Failed to apply parameters;", res);
    }
#else
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable SPEECH_TUNING;");
#endif
}

static void audio_test_dma_polling(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);
#ifdef DMA_POLLING
    if (!strcmp(cmd, "on")) {
        app_dma_polling_demo_open();
    } else if (!strcmp(cmd, "off")) {
        app_dma_polling_demo_close();
    } else {
        AUDIO_TEST_LOG_I("invalid cmd");
    }
#endif
}

#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
#include "app_voice_assist_fir_lms.h"
#include "anc_ff_fir_lms.h"
#endif
static void audio_test_set_fir_lms_cfg(const char *cmd)
{
#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
    AUDIO_TEST_LOG_I("[%s] %s", __func__, cmd);

    uint32_t len = *((uint32_t *)cmd);

    if (len != sizeof(ANC_FF_FIR_LMS_CFG_T)) {
        AUDIO_TEST_LOG_I("[%s] len is invalid: %d, %d", __func__, len, sizeof(ANC_FF_FIR_LMS_CFG_T));
        return;
    }

    app_voice_assist_fir_lms_set_bth_cfg((void *)(cmd + sizeof(uint32_t)));
    app_voice_assist_fir_tool_trace_cfg();
#endif
}

const audio_test_func_t audio_test_func[]= {
    {"adj_eq_rev_switch",   audio_test_switch_adj_eq_rev},
    {"i2c_switch",          audio_test_i2c_switch},
    {"anc_switch",          audio_test_anc_switch},
    {"stream_switch",       audio_test_stream_switch},
    {"audio_developer",     audio_test_audio_developer},
    {"playback_switch",     audio_test_playback_switch},
    {"voice_assist",        audio_test_voice_assist_switch},
    {"voice_assist_vpu_wsd_switch", audio_test_assist_vpu_wsd_switch},
    {"voice_assist_vpu_vad_switch", audio_test_assist_vpu_vad_switch},
    {"voice_assist_ca_switch",      audio_test_assist_conversation_awareness_switch},
    {"voice_assist_asc_switch", audio_test_assist_asc_switch},
    {"kws_switch",          audio_test_kws_switch},
    {"nn_kws",              audio_test_kws},
    {"nn_vad",              audio_test_vad},
    {"wd_switch",           audio_test_wd_switch},
    {"anc_gain_switch",     audio_test_anc_gain_switch},
    {"bone_sensor_switch",  audio_test_bone_sensor_switch},
    {"prompt_switch",       audio_test_prompt_switch},
    {"bypass_tx_algo",      audio_test_bypass_tx_algo},
    {"input_param",         audio_test_input_param},
    {"call_algo_cfg",       audio_test_call_algo_cfg},
    {"sco_codec",           audio_test_sco_codec_switch},
    {"mcx"   ,              audio_test_switch_mcx},
    {"app_mcpp",            audio_test_switch_app_mcpp},
    {"speech_algo_dsp_test",audio_test_switch_speech_algo_dsp_test},
    {"adj_eq_switch",       audio_test_switch_adj_eq},
    {"psap_ns",             audio_test_psap_ns_switch},
    {"fir_test",            audio_test_fir_test},
    {"psap_sw",             audio_test_psap_sw},
    {"voice_assist_ll",     audio_test_voice_assist_ll},
    {"psap_reverb",         audio_test_psap_reverb},
    {"dma_audio",           audio_test_dma_audio},
    {"set_axi_freq",        audio_test_set_axi_freq},
    {"dsp",                 audio_test_dsp},
    {"m55_switch",          audio_test_m55_switch},
    {"hifi",                audio_test_hifi},
    {"prompt_ctrl_anc",     audio_test_prompt_ctrl_anc},
    {"psap_sw_ctrl",        audio_test_psap_sw_ctrl},
    {"auto_test_anc",       audio_test_auto_test_anc},
    {"set_dac_volume",      audio_test_set_dac_volume},
    {"dump_codec_reg",      audio_test_read_codec_reg},
    {"read_codec_reg",      audio_test_read_codec_reg},
    {"write_codec_reg",     audio_test_write_codec_reg},
    {"audio_stereo_mix",    audio_test_audio_stereo_mix_switch},
    {"a2dp_ch_select",       audio_test_a2dp_ch_select},
    {"audio_process_vol",   audio_test_process_vol},
    {"le_stream_start",     audio_test_le_stream_start},
    {"tdm_relay",           audio_test_tdm_relay},
    {"audio_sync_tunning",  audio_test_audio_sync_tunning},
    {"param_cfg",           audio_test_param_cfg},
    {"speech_tuning",       audio_test_speech_tuning},
    {"virtual_bass_switch",    audio_test_virtual_bass_switch},
    {"dynamic_boost_switch",   audio_test_dynamic_boost_switch},
    {"dynamic_boost_set_dynamic_level",   audio_test_dynamic_boost_set_dynamic_level},
    {"assist_stereo_wsd_switch",  audio_test_anc_assist_stereo_wsd_switch},
    {"fir_status_switch",   audio_test_fir_status_switch},
    {"set_tt_ns_cfg",       audio_test_set_tt_ns_cfg},
    {"stereo_prompt_test",  audio_test_prompt_stereo_test},
    {"ethosu",              audio_test_ethosu},
    {"assist_adaptive_mode_switch",     audio_test_assist_adaptive_mode_switch},
    {"assist_adaptive_mode_set_gain_db", audio_test_assist_adaptive_mode_set_gain_db},
    {"adaptive_volume_switch",  audio_test_adaptive_volume_switch},
    {"virtual_surround_on",     audio_test_virtual_surround_on},
    {"virtual_surround_off",    audio_test_virtual_surround_off},
    {"dma_polling",         audio_test_dma_polling},
    {"fir_lms_cfg",         audio_test_set_fir_lms_cfg},
    {"get_frame_size",      audio_test_get_frame_size},
};

static uint32_t audio_test_cmd_callback(uint8_t *buf, uint32_t len)
{
    uint32_t index = 0, i;
    char *cmd = (char *)buf;
    func_handler_t func_handler = NULL;

    // filter ' ' before function
    for (i = 0; i < strlen(cmd); i++) {
        if (cmd[i] != ' ') {
            cmd += i;
            break;
        }
    }

    // Separate function and value with ' '
    for (index = 0; index < strlen(cmd); index++) {
        if (cmd[index] == ' ' || cmd[index] == '\r' || cmd[index] == '\n') {
            break;
        }
    }

    for (i = 0; i < ARRAY_SIZE(audio_test_func); i++) {
        uint32_t name_len = strlen(audio_test_func[i].name);
        if ((index == name_len) && !strncmp((char *)cmd, audio_test_func[i].name, name_len)) {
            func_handler = audio_test_func[i].handler;
            break;
        }
    }

#ifdef APP_DEBUG_TOOL
    if (func_handler == NULL) {
        const audio_test_func_t *audio_test_tool_func = NULL;
        uint32_t tool_debug_size;
        audio_test_tool_get_func(&audio_test_tool_func, &tool_debug_size);

        for (uint8_t i = 0; i < tool_debug_size; i++) {
            if (strncmp((char *)cmd, audio_test_tool_func[i].name, index) == 0) {
                func_handler = audio_test_tool_func[i].handler;
                break;
            }
        }
    }
#endif

    // filter ' ' before value
    for (; index<strlen(cmd); index++) {
        if (cmd[index] != ' ') {
            break;
        }
    }

    if (func_handler) {
        if (strncmp(cmd + index, "bin ", strlen("bin ")) == 0) {
            index += strlen("bin ");
        }

        app_debug_tool_set_rsp_flag(false);
        func_handler(cmd + index);

        if (app_debug_tool_get_rsp_flag() == false) {
            app_debug_tool_printf("[CMD] res: 0;");
        }
    } else {
        cmd[index] = 0;
        app_debug_tool_printf("[CMD] res: 1; info: Can not find cmd(%s);", cmd);
    }

    return 0;
}

int32_t audio_test_cmd_init(void)
{
    app_trace_rx_register("audio_test", audio_test_cmd_callback);
    app_trace_rx_register_streaming("audio_test", audio_test_streaming_callback);

    return 0;
}
