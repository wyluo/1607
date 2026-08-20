/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

#if defined(MTEST_AUD_TEST) || defined(AUDIO_OUTPUT_DC_PROD_TEST)
#include "audioflinger.h"
#include "analog.h"
#include "hwtimer_list.h"
#include "hal_aud.h"
#include "hal_timer.h"
#include "mem_test.h"
#if defined(MTEST_AUD_ADDA_LOOP) || defined(MTEST_AUD_ADDA_TOOL)
#include "aud_adda_loop.h"
#endif
#ifdef MTEST_AUD_ADDA_LOOP2
#include "hwtest.h"
#endif
#ifdef MTEST_AUD_I2S_ITF
#include "i2s_audio.h"
#endif
#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
#include "codec_calib.h"
#endif

#if defined(AUD_ADDA_LOOP_MIC1)
#define AUD_TEST_ADDA_LOOP_CH AUD_TEST_ADDA_LOOP_CH0
#elif defined(AUD_ADDA_LOOP_MIC2)
#define AUD_TEST_ADDA_LOOP_CH AUD_TEST_ADDA_LOOP_CH1
#elif defined(AUD_ADDA_LOOP_MIC3)
#define AUD_TEST_ADDA_LOOP_CH AUD_TEST_ADDA_LOOP_CH2
#elif defined(AUD_ADDA_LOOP_MIC4)
#define AUD_TEST_ADDA_LOOP_CH AUD_TEST_ADDA_LOOP_CH3
#elif defined(AUD_ADDA_LOOP_MIC5)
#define AUD_TEST_ADDA_LOOP_CH AUD_TEST_ADDA_LOOP_CH4
#else
#define AUD_TEST_ADDA_LOOP_CH AUD_TEST_ADDA_LOOP_CH0
#endif

#define AUD_TEST_CMD_ADDR 0x20000000
#define AUD_TEST_ACK_ADDR 0x20000008

#define AUD_TEST_CMD_DUMMY 0xdeadc0de

#define mem_read32(addr)       (*(volatile uint32_t *)(addr))
#define mem_write32(addr, val) (*(volatile uint32_t *)(addr) = (val))

#define audio_test_clear_cmd() mem_write32(AUD_TEST_CMD_ADDR, AUD_TEST_CMD_DUMMY)
#define audio_test_clear_ack() mem_write32(AUD_TEST_ACK_ADDR, AUD_TEST_CMD_DUMMY)
#define audio_test_get_cmd()   mem_read32(AUD_TEST_CMD_ADDR)
#define audio_test_set_cmd(cmd) mem_write32(AUD_TEST_CMD_ADDR, cmd)

enum AUD_TEST_CMD_T {
    AUD_TEST_ADDA_LOOP_CH0 = 0x81,
    AUD_TEST_ADDA_LOOP_CH1 = 0x82,
    AUD_TEST_ADDA_LOOP_CH2 = 0x83,
    AUD_TEST_ADDA_LOOP_CH3 = 0x84,
    AUD_TEST_ADDA_LOOP_CH4 = 0x85,
    AUD_TEST_ADDA_LOOP_OFF = 0x86,
    AUD_TEST_SPK_TONE_ON   = 0x87,
    AUD_TEST_SPK_TONE_OFF  = 0x88,
    AUD_TEST_EXIT          = 0x89,
    AUD_TEST_EQ_ON         = 0x8A,
    AUD_TEST_EQ_OFF        = 0x8B,
    AUD_TEST_ANC_SPKCALIB_ON      = 0x8C,
    AUD_TEST_ANC_SPKCALIB_OFF     = 0x8D,
    AUD_TEST_FIR_TEST             = 0x8E,
    AUD_TEST_PSAP_ON              = 0x8F,
    AUD_TEST_PSAP_OFF             = 0x91,
    AUD_TEST_I2S_AUD_CALL_ON      = 0xA0,
    AUD_TEST_I2S_AUD_CALL_OFF     = 0xA1,
    AUD_TEST_I2S_AUD_ADDA_ON      = 0xA2,
    AUD_TEST_I2S_AUD_ADDA_OFF     = 0xA3,
    AUD_TEST_I2S_AUD_ITF_TEST_ON  = 0xA4,
    AUD_TEST_I2S_AUD_ITF_TEST_OFF = 0xA5,
};

struct aud_test_cmd_msg {
    uint32_t cmd;
};

struct aud_test_ack_msg {
    uint32_t cmd;
    uint32_t result;
};

static void audio_test_send_ack(struct aud_test_ack_msg *msg)
{
    uint32_t len = sizeof(*msg), i;
    uint32_t *pd = (uint32_t *)msg;
    uint32_t addr = AUD_TEST_ACK_ADDR;

    for(i = 0; i < len / 4; i++) {
        mem_write32(addr, pd[i]);
        addr += 4;
    }
}

#ifdef AUDIO_OUTPUT_DC_PROD_TEST
#ifdef DC_TST_VCORE_DCDC_VOLT_MV
#define TST_VCORE_DCDC_VOLT_MV (DC_TST_VCORE_DCDC_VOLT_MV*1000)
#else
#define TST_VCORE_DCDC_VOLT_MV  (850)
#endif
#ifdef DC_TST_VCORE_LOGIC_VOLT_MV
#define TST_VCORE_LOGIC_VOLT_MV (DC_TST_VCORE_LOGIC_VOLT_MV*1000)
#else
#define TST_VCORE_LOGIC_VOLT_MV (850)
#endif
#ifdef DC_TST_VCORE_LDO_VOLT_MV
#define TST_VCORE_LDO_VOLT_MV   (DC_TST_VCORE_LDO_VOLT_MV*1000)
#else
#define TST_VCORE_LDO_VOLT_MV   (TST_VCORE_DCDC_VOLT_MV)
#endif

#ifdef AUD_DMA_CLK_GATE_TEST
#include "string.h"
#include "tgt_hardware.h"

#define AUD_DMA_CLK_GATE_TIMEOUT        50
#define ADDA_SAMPLE_RATE                48000
#define ADDA_SAMPLE_SIZE                4
#define ADDA_PLAYBACK_CHAN              2
#define ADDA_CAPTURE_CHAN               1

#define RATE_TO_SIZE(n)                 (((n) + (1000 - 1)) / 1000)

#define ADDA_PLAYBACK_FRAME_SIZE        (RATE_TO_SIZE(ADDA_SAMPLE_RATE) * ADDA_SAMPLE_SIZE * ADDA_PLAYBACK_CHAN)
#define ADDA_CAPTURE_FRAME_SIZE         (RATE_TO_SIZE(ADDA_SAMPLE_RATE) * ADDA_SAMPLE_SIZE * ADDA_CAPTURE_CHAN)

#define PLAYBACK_FRAME_NUM              4
#define CAPTURE_FRAME_NUM               8

#define ADDA_NON_EXP_ALIGN(val, exp)    (((val) + ((exp) - 1)) / (exp) * (exp))
#define BUFF_ALIGN                      (4 * 4)

#define PLAYBACK_SIZE                   ADDA_NON_EXP_ALIGN(ADDA_PLAYBACK_FRAME_SIZE * PLAYBACK_FRAME_NUM, BUFF_ALIGN)
#define CAPTURE_SIZE                    ADDA_NON_EXP_ALIGN(ADDA_CAPTURE_FRAME_SIZE * CAPTURE_FRAME_NUM, BUFF_ALIGN)

static uint8_t  ALIGNED(4) adda_playback_buf[PLAYBACK_SIZE];
static uint8_t  ALIGNED(4) adda_capture_buf[CAPTURE_SIZE];

static uint32_t aud_dma_test = 0;
static uint32_t aud_play_dma_gate_test_handler(uint8_t *buf, uint32_t len)
{
    TRACE(0, "%s", __func__);
    aud_dma_test |= 1 << 0;
    return 0;
}

static uint32_t aud_cap_dma_gate_test_handler(uint8_t *buf, uint32_t len)
{
    TRACE(0, "%s", __func__);
    aud_dma_test |= 1 << 1;
    return 0;
}

int aud_dma_clk_gate_test(void)
{
    int ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits        = AUD_BITS_24;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    stream_cfg.sample_rate = ADDA_SAMPLE_RATE;
    stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.vol         = 16;
    stream_cfg.handler     = aud_play_dma_gate_test_handler;
    stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.data_ptr    = adda_playback_buf;
    stream_cfg.data_size   = sizeof(adda_playback_buf);
    TRACE(3,"[%s] playback sample_rate: %d, bits = %d", __func__, stream_cfg.sample_rate, stream_cfg.bits);

    ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

#ifndef DA_MUTE_APP
    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits        = AUD_BITS_24;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0;
    stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
    stream_cfg.sample_rate = ADDA_SAMPLE_RATE;
    stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.vol         = CODEC_SADC_VOL;
    stream_cfg.handler     = aud_cap_dma_gate_test_handler;
    stream_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
    stream_cfg.data_ptr    = adda_capture_buf;
    stream_cfg.data_size   = sizeof(adda_capture_buf);

    TRACE(3,"[%s] capture sample_rate: %d, bits = %d", __func__, stream_cfg.sample_rate, stream_cfg.bits);
    ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open catpure failed: %d", ret);
#endif

    af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);

    af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, true);

    ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);

#ifndef DA_MUTE_APP
    ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    ASSERT(ret == 0, "af_stream_start catpure failed: %d", ret);
#endif

    extern void af_thread(void const *argument);
    uint32_t time = hal_sys_timer_get();
    while(1) {
        af_thread(NULL);
        if (TICKS_TO_MS(hal_sys_timer_get() - time) > AUD_DMA_CLK_GATE_TIMEOUT) {
            break;
        }
    }

    af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#ifndef DA_MUTE_APP
    af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
#endif

    if (aud_dma_test) {
        TRACE(0, "AUD DMA GATE TEST FAIL:%x", aud_dma_test);
        return aud_dma_test;
    }

    return 0;
}
#endif

int audio_output_dc_test(void)
{
    int err = 0;
    uint32_t time;
    bool success;

    time = flash_hal_sys_timer_get();

    uint16_t vcore_mv = TST_VCORE_DCDC_VOLT_MV;
    uint16_t logic_vcore_mv = TST_VCORE_LOGIC_VOLT_MV;
    uint16_t ldo_mv = TST_VCORE_LDO_VOLT_MV;

    TRACE(1,"SET VCORE VOLT=[%d, %d, %d]", vcore_mv, logic_vcore_mv, ldo_mv);
    success = mem_test_set_vcore_volt(vcore_mv, logic_vcore_mv, ldo_mv);
    if (!success) {
        err = 1;
        TRACE(1, "set vcore volt failed");
        goto _error;
    }
    TRACE(1,"TEST DAC DC ...");
    err = codec_dac_dc_prod_test(0);

#ifdef AUD_DMA_CLK_GATE_TEST
    err += aud_dma_clk_gate_test();
#endif

    if (err) {
        TRACE(1,"dac dc test failed");
        goto _error;
    }
    TRACE(1,"RESTORE VCORE VOLT");
    success = mem_test_restore_vcore_volt();
    if (!success) {
        err = 2;
        TRACE(1,"restore vcore volt failed");
        goto _error;
    }
    mem_test_set_module_state(MTEST_MODULE_CPU, MTEST_CASE_CODEC_DAC_DC, MEM_TEST_PASSED);
    TRACE(1,"DAC DC TEST SUCCESS !!");
    TRACE(1,"DAC DC test time cost: %5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    return 0;

_error:
    TRACE(2,"%s: DAC DC TEST FAILED ###, err=%d", __func__, err);
    hal_cmu_simu_fail();
    mem_test_save_error2(err, 0, MTEST_ERRCODE_CODEC, 0);
    mem_test_set_module_state(MTEST_MODULE_CPU, MTEST_CASE_CODEC_DAC_DC, MEM_TEST_FAILED);
    mem_test_update_info();
    test_exit();
    return err;
}
#endif

int bbpll_calib_test(void *arguments);

void audio_test(void)
{
    bool exit = false;
    uint32_t cmd;
    uint32_t param;
    uint32_t result = 0;
    struct aud_test_ack_msg ack;

    TRACE(3,"%s: start", __func__);

    analog_open();
    af_open();

#ifdef AUDIO_OUTPUT_DC_PROD_TEST
    audio_output_dc_test();
    af_close();
    return;
#endif

    audio_test_clear_cmd();
    audio_test_clear_ack();

    /* DAC DC auto calibration */
#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    codec_dac_dc_auto_load(false, false, false);
#endif

    /* I2S audio test */
#ifdef MTEST_AUD_I2S_ITF
    i2s_audio_init(true);
    //audio_test_set_cmd(AUD_TEST_I2S_AUD_ADDA_ON);
#ifdef MTEST_I2S_AUD_CALL_STREAM
    i2s_audio_cmd_enqueue(AUD_CMD_START_CALL);
#else
    i2s_audio_cmd_enqueue(AUD_CMD_ITF_TEST_ON);
#endif
#endif

    /* MCU adda loopback test */
#if defined(MTEST_AUD_ADDA_LOOP) || defined(MTEST_AUD_ADDA_TOOL)
    aud_adda_loop_init();
    audio_test_set_cmd(AUD_TEST_ADDA_LOOP_CH);
#endif

    /* SENSOR HUB adda loopback test */
#ifdef MTEST_AUD_ADDA_LOOP2
    af_close();
    sensor_hub_test();
#endif

    do {
        cmd = audio_test_get_cmd();
        if (cmd != AUD_TEST_CMD_DUMMY) {
            param = cmd>>8;
            cmd   = cmd & 0xFF;
            (void)param;
            TRACE(3,"cmd=%x, param=%x", cmd, param);
            result = 0;
            switch (cmd) {
#if defined(MTEST_AUD_ADDA_LOOP) || defined(MTEST_AUD_ADDA_TOOL)
            case AUD_TEST_ADDA_LOOP_CH0:
                TRACE(1,"AUD_TEST_ADDA_LOOP_CH0");
                aud_adda_setup_mic_ch(AUD_CHANNEL_MAP_CH0);
                aud_adda_loop_app(true);
                break;
            case AUD_TEST_ADDA_LOOP_CH1:
                TRACE(1,"AUD_TEST_ADDA_LOOP_CH1");
                aud_adda_setup_mic_ch(AUD_CHANNEL_MAP_CH1);
                aud_adda_loop_app(true);
                break;
            case AUD_TEST_ADDA_LOOP_CH2:
                TRACE(1,"AUD_TEST_ADDA_LOOP_CH2");
                aud_adda_setup_mic_ch(AUD_CHANNEL_MAP_CH2);
                aud_adda_loop_app(true);
                break;
            case AUD_TEST_ADDA_LOOP_CH3:
                TRACE(1,"AUD_TEST_ADDA_LOOP_CH3");
                aud_adda_setup_mic_ch(AUD_CHANNEL_MAP_CH3);
                aud_adda_loop_app(true);
                break;
            case AUD_TEST_ADDA_LOOP_CH4:
                TRACE(1,"AUD_TEST_ADDA_LOOP_CH4");
                aud_adda_setup_mic_ch(AUD_CHANNEL_MAP_CH4);
                aud_adda_loop_app(true);
                break;
            case AUD_TEST_ADDA_LOOP_OFF:
                TRACE(1,"AUD_TEST_ADDA_LOOP_OFF");
                aud_adda_loop_app(false);
                break;
            case AUD_TEST_SPK_TONE_ON:
                TRACE(1,"AUD_TEST_SPK_TONE_ON  ");
                aud_adda_spk_tone(true);
                break;
            case AUD_TEST_SPK_TONE_OFF:
                TRACE(1,"AUD_TEST_SPK_TONE_OFF ");
                aud_adda_spk_tone(false);
                break;
            case AUD_TEST_EXIT:
                TRACE(1,"AUD_TEST_EXIT         ");
                aud_adda_eq_start(false);
                aud_adda_loop_app(false);
                exit = true;
                break;
            case AUD_TEST_EQ_ON:
                TRACE(1,"AUD_TEST_EQ_ON        ");
                aud_adda_eq_start(true);
                break;
            case AUD_TEST_EQ_OFF:
                TRACE(1,"AUD_TEST_EQ_OFF       ");
                aud_adda_eq_start(false);
                break;
#ifdef AUDIO_ANC_SPKCALIB_HW
            case AUD_TEST_ANC_SPKCALIB_ON:
                TRACE(1,"AUD_TEST_ANC_SPKCALIB_ON       ");
                aud_adda_anc_spkcalib_start(true);
                break;
            case AUD_TEST_ANC_SPKCALIB_OFF:
                TRACE(1,"AUD_TEST_ANC_SPKCALIB_OFF      ");
                aud_adda_anc_spkcalib_start(false);
                break;
#endif
#ifdef __HW_FIR_EQ_PROCESS__
            case AUD_TEST_FIR_TEST:
                TRACE(1,"AUD_TEST_FIR_TEST     ");
                result = aud_adda_fir_test();
                if (result == 0) {
                    result = 0x9A55;
                }
                break;
#endif
#ifdef PSAP_APP
            case AUD_TEST_PSAP_ON:
                TRACE(1,"AUD_TEST_PSAP_ON     ");
                aud_adda_psap_start(true);
                break;
            case AUD_TEST_PSAP_OFF:
                TRACE(1,"AUD_TEST_PSAP_OFFS     ");
                aud_adda_psap_start(false);
                break;
#endif
#endif /* MTEST_AUD_ADDA_LOOP */
#ifdef MTEST_AUD_I2S_ITF
            case AUD_TEST_I2S_AUD_CALL_ON:
                i2s_audio_cmd_enqueue(AUD_CMD_START_CALL);
                break;
            case AUD_TEST_I2S_AUD_CALL_OFF:
                i2s_audio_cmd_enqueue(AUD_CMD_STOP_CALL);
                break;
            case AUD_TEST_I2S_AUD_ADDA_ON:
                i2s_audio_cmd_enqueue(AUD_CMD_ADDA_LOOP_ON);
                break;
            case AUD_TEST_I2S_AUD_ADDA_OFF:
                i2s_audio_cmd_enqueue(AUD_CMD_ADDA_LOOP_OFF);
                break;
            case AUD_TEST_I2S_AUD_ITF_TEST_ON:
                i2s_audio_cmd_enqueue(AUD_CMD_ITF_TEST_ON);
                break;
            case AUD_TEST_I2S_AUD_ITF_TEST_OFF:
                i2s_audio_cmd_enqueue(AUD_CMD_ITF_TEST_OFF);
                break;
#endif
            default:
                break;
            }
            audio_test_clear_cmd();

            ack.cmd = (1<<28)|cmd;
            ack.result = result;
            audio_test_send_ack(&ack);
        }
#if defined(MTEST_AUD_ADDA_LOOP) || defined(MTEST_AUD_ADDA_TOOL)
        aud_adda_loop_app_loop();
#endif
#ifdef MTEST_AUD_I2S_ITF
        i2s_audio_run();
#endif
#ifdef CLOCK_BBPLL_CALIB
        bbpll_calib_test(NULL);
#endif
    } while (!exit);
    TRACE(3,"%s: exit", __func__);
}

#endif /* MTEST_AUD_TEST */

