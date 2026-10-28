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
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "aud_section.h"
#include "aud_section_inc.h"
#include "anc_process.h"
#include "pmu.h"
#include "audioflinger.h"
#include "analog.h"
#include "hwtimer_list.h"
#include "tgt_hardware.h"
#include "tool_msg.h"
#include "string.h"
#include "anc_ff_fir_lms.h"
#include "app_tota_cmd_code.h"
#include "hal_codec.h"

#if defined(TOTA_v2)
#include "app_tota.h"
#else
#include "app_tota_data_handler.h"
#endif

#include "anc_parse_data.h"
//#include "sys_api_programmer.h"
#include "hal_sleep.h"
#include "psap_process.h"

#ifndef CODEC_OUTPUT_DEV
#define CODEC_OUTPUT_DEV                    CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV
#endif

enum ANC_CMD_T {
    ANC_CMD_CLOSE = 0,
    ANC_CMD_OPEN = 1,
    ANC_CMD_GET_CFG = 2,
    ANC_CMD_APPLY_CFG = 3,
    ANC_CMD_CFG_SETUP = 4,
    ANC_CMD_CHANNEL_SETUP = 5,
    ANC_CMD_SET_SAMP_RATE = 6,
    ANC_CMD_PSAP_GET_CFG = 7,
    ANC_CMD_PSAP_APPLY_CFG = 8,
    ANC_CMD_PSAP_APPLY_GAIN = 9,
    ANC_CMD_SPEAKER_CALIBRATION_GET_CFG = 10,
    ANC_CMD_SPEAKER_CALIBRATION_CFG = 11,
    ANC_CMD_APPLY_FIR = 15,
    ANC_CMD_FIR_OFF = 16,
    ANC_CMD_FIR_ON = 17
};
static bool anc_running = false;

//extern enum PROGRAMMER_STATE programmer_state;
extern enum PARSE_STATE parse_state;
extern struct message_t send_msg;
extern struct message_t recv_msg;
extern unsigned char send_seq;
extern enum PROGRAMMER_STATE programmer_state;
extern ANC_FF_FIR_LMS_CFG_T *anc_fir_cfg_addr;
enum AUD_CHANNEL_MAP_T anc_ff_mic_ch_l;
enum AUD_CHANNEL_MAP_T anc_ff_mic_ch_r;
enum AUD_CHANNEL_MAP_T anc_fb_mic_ch_l;
enum AUD_CHANNEL_MAP_T anc_fb_mic_ch_r;
enum AUD_CHANNEL_MAP_T anc_tt_mic_ch_l;
enum AUD_CHANNEL_MAP_T anc_tt_mic_ch_r;
#ifdef ANC_FF_NUM
#if (ANC_FF_NUM >= 2)
enum AUD_CHANNEL_MAP_T anc_ff1_mic_ch_l;
enum AUD_CHANNEL_MAP_T anc_ff1_mic_ch_r;
#endif
#if (ANC_FF_NUM >= 3)
enum AUD_CHANNEL_MAP_T anc_ff2_mic_ch_l;
enum AUD_CHANNEL_MAP_T anc_ff2_mic_ch_r;
#endif
#if (ANC_FF_NUM >= 4)
enum AUD_CHANNEL_MAP_T anc_ff3_mic_ch_l;
enum AUD_CHANNEL_MAP_T anc_ff3_mic_ch_r;
#endif
#endif
#ifdef ANC_FB_NUM
#if (ANC_FB_NUM >= 2)
enum AUD_CHANNEL_MAP_T anc_fb1_mic_ch_l;
enum AUD_CHANNEL_MAP_T anc_fb1_mic_ch_r;
#endif
#endif

enum PROD_TUNING_CMD_T {
    PROD_TUNING_CMD_ANC = 0x00000001,
};

enum RUNTIME_CMD_T {
    RUNTIME_CMD_GET_EQ_ADDR = 0x00000001,
    RUNTIME_CMD_FLUSH_AUD_SEC = 0x00000001,
};

static struct_psap_cfg g_psap_config;

static struct_spkcalib_cfg g_spkcalib_config;

static void anc_prod_tuning_open(void);

static struct_anc_cfg g_anc_config;
#ifdef CHIP_BEST1000
static uint8_t pcsuppt_vcodec_set = 0x5;
static uint8_t pcsuppt_vana_set = 0xa;
static uint8_t pcsuppt_tx_gain_set = 0x10;
#else
static uint8_t pcsuppt_anc_type = ANC_NOTYPE;
static enum AUD_SAMPRATE_T anc_sample_rate;
#endif

//extern bool app_tota_send(uint8_t * pdata, uint16_t dataLen, APP_TOTA_CMD_CODE_E opCode);

static struct_psap_cfg *get_psap_config(void)
{
    return &g_psap_config;
}

static struct_spkcalib_cfg *get_spkcalib_config(void)
{
    return &g_spkcalib_config;
}

static struct_anc_cfg *get_anc_config(void)
{
    return &g_anc_config;
}

#ifdef PROGRAMMER_ANC_DEBUG
//BEST1000 ANC programmer debug.
static const struct_anc_cfg POSSIBLY_UNUSED wf_cust_auditem = {
    .anc_cfg_ff_l = {
        .gain0 = 0,
        .gain1 = 0x62,
        .len = 500,
        .coef =
        {
            28192
        },
    },
    .anc_cfg_ff_r = {
        .gain0 = 0,
        .gain1 = 0x62,
        .len = 500,
        .coef =
        {
            28192
        },
    }
};

void anc_prod_tuning_wf_coef(){
    anc_set_cfg(&wf_cust_auditem,ANC_FEEDFORWARD,ANC_GAIN_NO_DELAY);
#endif

#ifdef CHIP_BEST1000
static uint32_t anc_cmd_setup()
{
    uint8_t vcodec = pcsuppt_vcodec_set;
    uint8_t vana = pcsuppt_vana_set;
    uint8_t tx_gain = pcsuppt_tx_gain_set;

    /*dcdc vana set*/
    if (pmu_debug_config_ana(vana)) {
        return 1;
    }
    /*vcodec set*/
    if (pmu_debug_config_codec(vcodec)) {
        return 1;
    }
    if(tx_gain > 0x1f)
        return 1;
    analog_aud_set_dac_gain(tx_gain);
    /*anc cmd custom:*/
    // anc_set_gpio();
    return 0;
}
#else
static void best2000_prod_tuning_anccfg_apply(void)
{
    struct_anc_cfg *anccfg = get_anc_config();

    if(pcsuppt_anc_type & ANC_FEEDFORWARD)
    {
        anc_set_cfg(anccfg, ANC_FEEDFORWARD, ANC_GAIN_NO_DELAY);
#ifdef ANC_FF_NUM
#if (ANC_FF_NUM >= 2)
        anc_set_cfg(anccfg, ANC_FEEDFORWARD1, ANC_GAIN_NO_DELAY);
#endif
#if (ANC_FF_NUM >= 3)
        anc_set_cfg(anccfg, ANC_FEEDFORWARD2, ANC_GAIN_NO_DELAY);
#endif
#if (ANC_FF_NUM >= 4)
        anc_set_cfg(anccfg, ANC_FEEDFORWARD3, ANC_GAIN_NO_DELAY);
#endif
#endif
    }

    if(pcsuppt_anc_type & ANC_FEEDBACK)
    {
        anc_set_cfg(anccfg, ANC_FEEDBACK, ANC_GAIN_NO_DELAY);
#ifdef  AUDIO_ANC_FB_MC_HW
        anc_set_cfg(anccfg, ANC_MUSICCANCLE, ANC_GAIN_NO_DELAY);
#endif
#if defined(ANC_FB_NUM) && (ANC_FB_NUM >= 2)
        anc_set_cfg(anccfg, ANC_FEEDBACK1, ANC_GAIN_NO_DELAY);
#ifdef  AUDIO_ANC_FB_MC1_HW
        anc_set_cfg(anccfg, ANC_MUSICCANCLE1, ANC_GAIN_NO_DELAY);
#endif
#endif
    }

#ifdef  AUDIO_ANC_TT_HW
    if(pcsuppt_anc_type & ANC_TALKTHRU)
    {
        anc_set_cfg(anccfg, ANC_TALKTHRU, ANC_GAIN_NO_DELAY);
    }
#endif

#if 0
#ifdef AUDIO_ANC_FB_MC_HW
        if(anccfg->anc_cfg_mc_l.adc_gain_offset==0)
        {
            anc_adc_data_select(ANC_ADC_ADC_ADD_MC);
            TRACE(0,"ADC ADD MC........");
        }
        else
        {
            anc_adc_data_select(ANC_ADC_ONLY_MC);
            TRACE(0,"ONLY MC........");
        }
#endif
#ifdef AUDIO_ANC_FB_MC1_HW
        if(anccfg->anc_cfg_mc1_l.adc_gain_offset==0)
        {
            anc_mc1_adc_data_select(ANC_ADC_ADC_ADD_MC);
            TRACE(0,"ADC ADD MC1........");
        }
        else
        {
            anc_mc1_adc_data_select(ANC_ADC_ONLY_MC);
            TRACE(0,"ONLY MC1........");
        }
#endif

        if ( 0
#ifdef AUDIO_ANC_FB_MC_HW
        || anccfg->anc_cfg_mc_l.dac_gain_offset == 0
#endif
#ifdef AUDIO_ANC_FB_MC1_HW
        || anccfg->anc_cfg_mc1_l.dac_gain_offset == 0
#endif
        )
        {
            analog_aud_codec_nomute();
            TRACE(0,"DAC UNMUTE........");
        }
        else
        {
            analog_aud_codec_mute();
            TRACE(0,"DAC MUTE........");
        }
#endif
}

static void prod_tuning_anc_open_internal(void)
{
    enum AUD_SAMPRATE_T play_rate, capture_rate;
    enum ANC_TYPE_T anc_type;

    play_rate = anc_sample_rate;
    capture_rate = anc_sample_rate;

    if(pcsuppt_anc_type & ANC_FEEDFORWARD)
    {
        // TR_DEBUG(2,"==============================================func %s,ln %d========================================",__FUNCTION__,__LINE__);
        anc_type = ANC_FEEDFORWARD;
#ifdef ANC_FF_NUM
#if (ANC_FF_NUM >= 2)
        anc_type |= ANC_FEEDFORWARD1;
#endif
#if (ANC_FF_NUM >= 3)
        anc_type |= ANC_FEEDFORWARD2;
#endif
#if (ANC_FF_NUM >= 4)
        anc_type |= ANC_FEEDFORWARD3;
#endif
#endif
        af_anc_open(anc_type, play_rate, capture_rate, NULL);
        anc_open(ANC_FEEDFORWARD);
        anc_select_coef(play_rate, 0, ANC_FEEDFORWARD, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_FEEDFORWARD);
#ifdef ANC_FF_NUM
#if (ANC_FF_NUM >= 2)
        anc_open(ANC_FEEDFORWARD1);
        anc_select_coef(play_rate, 0, ANC_FEEDFORWARD1, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_FEEDFORWARD1);
#endif
#if (ANC_FF_NUM >= 3)
        anc_open(ANC_FEEDFORWARD2);
        anc_select_coef(play_rate, 0, ANC_FEEDFORWARD2, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_FEEDFORWARD2);
#endif
#if (ANC_FF_NUM >= 4)
        anc_open(ANC_FEEDFORWARD3);
        anc_select_coef(play_rate, 0, ANC_FEEDFORWARD3, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_FEEDFORWARD3);
#endif
#endif

        // TR_DEBUG(2,"============================func %s, pcsuppt_anc_type 0x%x=========================",__FUNCTION__, pcsuppt_anc_type);
        //anc_select_coef(play_rate,cur_coef_index,ANC_FEEDFORWARD,ANC_GAIN_DELAY);
    }

    if(pcsuppt_anc_type & ANC_FEEDBACK)
    {
        // TR_DEBUG(2,"==============================================func %s,ln %d========================================",__FUNCTION__,__LINE__);
        anc_type = ANC_FEEDBACK;
#if defined(ANC_FB_NUM) && (ANC_FB_NUM >= 2)
        anc_type |= ANC_FEEDBACK1;
#endif
        af_anc_open(anc_type, play_rate, capture_rate, NULL);
        anc_open(ANC_FEEDBACK);
        anc_select_coef(play_rate, 0, ANC_FEEDBACK, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_FEEDBACK);
#ifdef  AUDIO_ANC_FB_MC_HW
        anc_open(ANC_MUSICCANCLE);
        anc_select_coef(play_rate, 0, ANC_MUSICCANCLE, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_MUSICCANCLE);
#endif

#if defined(ANC_FB_NUM) && (ANC_FB_NUM >= 2)
        anc_open(ANC_FEEDBACK1);
        anc_select_coef(play_rate, 0, ANC_FEEDBACK1, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_FEEDBACK1);
#ifdef  AUDIO_ANC_FB_MC1_HW
        anc_open(ANC_MUSICCANCLE1);
        anc_select_coef(play_rate, 0, ANC_MUSICCANCLE1, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_MUSICCANCLE1);
#endif
#endif
        //anc_select_coef(play_rate,cur_coef_index,ANC_FEEDBACK,ANC_GAIN_DELAY);
    }

#ifdef  AUDIO_ANC_TT_HW
    if(pcsuppt_anc_type & ANC_TALKTHRU)
    {
        af_anc_open(ANC_TALKTHRU, play_rate, capture_rate, NULL);
        anc_open(ANC_TALKTHRU);

        anc_tt_pass_mc_enable(true);

        anc_select_coef(play_rate, 0, ANC_TALKTHRU, ANC_GAIN_DELAY);
        anc_set_gain(512, 512, ANC_TALKTHRU);
    }
#endif

#if defined(PSAP_APP)
    af_anc_open(ANC_TALKTHRU, anc_sample_rate, anc_sample_rate, NULL);
    psap_open(CODEC_OUTPUT_DEV);
    psap_enable(CODEC_OUTPUT_DEV);
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
    anc_open(ANC_SPKCALIB);
#endif
}

#if 0
static void prod_tuning_anc_close_internal(void)
{
    if(pcsuppt_anc_type & ANC_FEEDFORWARD)
    {
        anc_close(ANC_FEEDFORWARD);
        af_anc_close(ANC_FEEDFORWARD);
    }

    if(pcsuppt_anc_type & ANC_FEEDBACK)
    {
        anc_close(ANC_FEEDBACK);
        af_anc_close(ANC_FEEDBACK);
#ifdef  AUDIO_ANC_FB_MC_HW
        af_anc_close(ANC_MUSICCANCLE);
#endif
    }
#ifdef  AUDIO_ANC_TT_HW
    af_anc_close(ANC_TALKTHRU);
#endif
#if defined(PSAP_APP)
    psap_disable(CODEC_OUTPUT_DEV);
    psap_close();
    af_anc_close(ANC_TALKTHRU);
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
    anc_close(ANC_SPKCALIB);
#endif

}
#endif

static void best2000_prod_tuning_anc_open(void)
{
    enum HAL_CMU_FREQ_T freq;

    freq = HAL_CMU_FREQ_52M;
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_1, freq);
    pmu_anc_config(1);
    prod_tuning_anc_open_internal();
}
#endif

void anc_set_gpio(enum HAL_GPIO_PIN_T io_pin, bool set_flag)
{
// #define ANC_SET_GPIO_PIN   HAL_IOMUX_PIN_P2_4
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_anc_set_gpio[1] = {
        {io_pin, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux_anc_set_gpio, ARRAY_SIZE(pinmux_anc_set_gpio));
    hal_gpio_pin_set_dir(io_pin, HAL_GPIO_DIR_OUT, 0);
    if(set_flag)
        hal_gpio_pin_set(io_pin);
    else
        hal_gpio_pin_clr(io_pin);
}

static enum ERR_CODE anc_check_msg_hdr(struct CUST_CMD_PARAM *param)
{
    const struct message_t *msg = param->msg;

    if (msg->hdr.type != TYPE_PROD_TUNING) {
        return ERR_TYPE_INVALID;
    }

    if (msg->hdr.len < 4 || msg->hdr.len > 30) {
        TR_DEBUG(1,"PROD_TUNING  msg length error: %d", msg->hdr.len);
        return ERR_LEN;
    }

    return ERR_NONE;
}


void anc_switch_byspp(bool on)
{
    TR_DEBUG(2,"%s: on=%d", __func__, on);

    if (anc_running==on)
        return;
    else
        anc_running=on;

    if (on) {
        anc_enable();
    } else {
        anc_disable();
    }

#ifdef CFG_HW_ANC_LED_PIN
    if (on) {
        hal_gpio_pin_set(CFG_HW_ANC_LED_PIN);
    } else {
        hal_gpio_pin_clr(CFG_HW_ANC_LED_PIN);
    }
#endif
#ifdef CFG_HW_ANC_LED_PIN2
    if (on) {
        hal_gpio_pin_set(CFG_HW_ANC_LED_PIN2);
    } else {
        hal_gpio_pin_clr(CFG_HW_ANC_LED_PIN2);
    }
#endif
}


//extern bool app_tota_send(uint8_t * pdata, uint16_t dataLen, APP_TOTA_CMD_CODE_E opCode = OP_TOTA_NONE);

int send_data(const unsigned char *buf, size_t len)
{
    //send data by spp
    int ret=0;

#if defined(TOTA_v2)
    ret = app_tota_send((uint8_t *)buf, (uint16_t)len, OP_TOTA_ANC_CONTROL_DATA_CMD);
#else
    app_anc_tota_send_data(APP_TOTA_VIA_SPP, (uint8_t*)buf,(uint32_t)len);
#endif
    return ret;
}

static unsigned char check_sum(const unsigned char *buf, unsigned char len)
{
    int i;
    unsigned char sum = 0;

    for (i = 0; i < len; i++) {
        sum += buf[i];
    }

    return sum;
}


int send_reply(const unsigned char *payload, unsigned int len)
{
    int ret = 0;

    if (len + 1 > sizeof(send_msg.data)) {
        TR_DEBUG(1,"Packet length too long: %u", len);
        return -1;
    }
    send_msg.hdr.type = recv_msg.hdr.type;
    send_msg.hdr.seq = recv_msg.hdr.seq;
    send_msg.hdr.len = len;
    memcpy(&send_msg.data[0], payload, len);
    send_msg.data[len] = ~check_sum((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg) - 1);

    ret = send_data((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg));

    return ret;
}

static enum AUD_CHANNEL_MAP_T tool_mic_to_ch_map(uint8_t mic)
{
    static const enum AUD_CHANNEL_MAP_T channel_map_arr[16] = {
        AUD_CHANNEL_MAP_CH0,
        AUD_CHANNEL_MAP_CH1,
        AUD_CHANNEL_MAP_CH2,
        AUD_CHANNEL_MAP_CH3,
        AUD_CHANNEL_MAP_CH4,
        AUD_CHANNEL_MAP_CH5,
        AUD_CHANNEL_MAP_CH6,
        AUD_CHANNEL_MAP_CH7,
        AUD_CHANNEL_MAP_DIGMIC_CH0,
        AUD_CHANNEL_MAP_DIGMIC_CH1,
        AUD_CHANNEL_MAP_DIGMIC_CH2,
        AUD_CHANNEL_MAP_DIGMIC_CH3,
        AUD_CHANNEL_MAP_DIGMIC_CH4,
        AUD_CHANNEL_MAP_DIGMIC_CH5,
        AUD_CHANNEL_MAP_DIGMIC_CH6,
        AUD_CHANNEL_MAP_DIGMIC_CH7,
    };
    enum AUD_CHANNEL_MAP_T map = 0;

    if (mic < ARRAY_SIZE(channel_map_arr)) {
        // Analog or digital mic (chan index <= 7, compatible with old version)
        map = channel_map_arr[mic];
    } else if (mic < 20) {
        // Bad value
    } else if (mic < 30) {
        // Analog mic (chan index >= 8)
        map = (AUD_CHANNEL_MAP_CH0 << (mic - 20 + 8));
        if ((map & AUD_CHANNEL_MAP_ANA_ALL) == 0) {
            map = 0;
        }
    } else if (mic < 40) {
        // Digital mic (chan index >= 8)
        map = (AUD_CHANNEL_MAP_DIGMIC_CH0 << (mic - 30 + 8));
        if ((map & AUD_CHANNEL_MAP_DIGMIC_ALL) == 0) {
            map = 0;
        }
    } else {
        // Bad value
    }

    return map;
}

static enum ERR_CODE anc_cmd_handler(enum ANC_CMD_T cmd, const uint8_t *data, uint32_t len)
{
    unsigned char cret = ERR_NONE;
    TRACE(0, "%s, cmd:%d",__func__, cmd);
    switch (cmd) {
        case ANC_CMD_CLOSE:
            if (len != 0) {
                return ERR_LEN;
            }
            anc_switch_byspp(false);
            hal_cpu_wake_unlock(HAL_CPU_WAKE_LOCK_USER_5);
            send_reply(&cret, 1);
            break;
        case ANC_CMD_OPEN: {
            if (len != 0) {
                return ERR_LEN;
            }
            analog_debug_config_anc_calib_mode(true);
            anc_prod_tuning_open();
            hal_cpu_wake_lock(HAL_CPU_WAKE_LOCK_USER_5);
#ifdef CHIP_BEST1000
            TR_DEBUG(2,"ANC_CMD_OPEN with pcsuppt_vcodec_set = 0x%x, pcsuppt_vana_set = 0x%x", pcsuppt_vcodec_set, pcsuppt_vana_set);
            cret = anc_cmd_setup();
#else
            cret = 0;
#endif
            anc_switch_byspp(true);
            send_reply(&cret, 1);
#ifdef PROGRAMMER_ANC_DEBUG
            //BEST1000 ANC programmer debug.
            anc_prod_tuning_wf_coef();
            hal_iomux_set_analog_i2c();
#endif
            break;
        }
        case ANC_CMD_GET_CFG: {
                struct_anc_cfg *anccfg_addr = get_anc_config();
                uint32_t addr = (uint32_t)anccfg_addr;

                if (len != 0) {
                    return ERR_LEN;
                }

                TR_DEBUG(1,"send anccfg address 0x%x ------",addr);
                send_reply((unsigned char *)&addr, sizeof(addr));
                break;
            }
        case ANC_CMD_APPLY_CFG: {
                if (len != 0) {
                    return ERR_LEN;
                }
                TR_DEBUG(0,"apply anccfg ------");
#ifdef CHIP_BEST1000
                anc_set_cfg(get_anc_config(),ANC_FEEDFORWARD,ANC_GAIN_NO_DELAY);
#else
            best2000_prod_tuning_anccfg_apply();
#endif
            send_reply(&cret, 1);
            break;
            }
        case ANC_CMD_FIR_OFF: {
            TR_DEBUG(0,"fir off");
            memset(anc_fir_cfg_addr, 0, sizeof(ANC_FF_FIR_LMS_CFG_T));
            // app_voice_assist_fir_lms_set_bth_cfg(anc_fir_cfg_addr);
            send_reply(&cret, 1);
            break;
        }
        case ANC_CMD_FIR_ON:
        case ANC_CMD_APPLY_FIR: {
            TR_DEBUG(0,"apply fircfg ------");
            // app_voice_assist_fir_lms_set_bth_cfg(anc_fir_cfg_addr);
            TRACE(0,"anc_fir_cfg_addr->debug_en:%d, anc_fir_cfg_addr->max_cnt:%d", anc_fir_cfg_addr->debug_en, anc_fir_cfg_addr->max_cnt);
            TRACE(0,"event_cfg.energy_detection_cfg.timer:%d", anc_fir_cfg_addr->event_cfg.energy_detection_cfg.timer);
            send_reply(&cret, 1);
            break;
        }
        case ANC_CMD_CFG_SETUP:
        {
#if 0
#ifdef CHIP_BEST1000
            pcsuppt_vcodec_set = data[0];
            pcsuppt_vana_set = data[1];
            pcsuppt_tx_gain_set = data[2];
            TR_DEBUG(2,"ANC_CMD_CFG_SETUP pcsuppt_vcodec_set = %d, pcsuppt_vana_set = %d", pcsuppt_vcodec_set, pcsuppt_vana_set);
#else
            int ret = 0;
            bool diff;
            bool high_performance_adc;
            bool vcrystal_on;
            uint16_t vcodec;
            pctool_iocfg *iocfg1, *iocfg2;

            pcsuppt_anc_type = data[0];
            vcodec = (data[1] | (data[2] << 8));
            diff = (bool)data[3];
            high_performance_adc = false; //(bool)data[4]; // default 0
            anc_sample_rate = (data[5] | (data[6] << 8) | (data[7] << 16) | (data[8] << 24));
            vcrystal_on = data[9]; //(bool)data[?]; // default 0
            TR_DEBUG(4,"vcodec:%d,diff:%d,anc_sample_rate:%d,vcrystal_on:%d.", vcodec,diff,anc_sample_rate,vcrystal_on);
            ret |= pmu_debug_config_vcrystal(vcrystal_on);
            ret |= analog_debug_config_audio_output(diff);
            ret |= analog_debug_config_codec(vcodec);
            ret |= analog_debug_config_low_power_adc(!high_performance_adc);
            if (anc_sample_rate == AUD_SAMPRATE_50781) {
                hal_cmu_audio_resample_enable();
            } else {
                hal_cmu_audio_resample_disable();
            }
            iocfg1 = (pctool_iocfg *)(&data[10]);
            iocfg2 = (pctool_iocfg *)(&data[12]);
            TR_DEBUG(4,"io cfg:%d    %d    %d    %d",iocfg1->io_pin,iocfg1->set_flag,iocfg2->io_pin,iocfg2->set_flag);
            if(0 != iocfg1->io_pin)
                anc_set_gpio(iocfg1->io_pin,iocfg1->set_flag);
            if(0 != iocfg2->io_pin)
                anc_set_gpio(iocfg2->io_pin,iocfg2->set_flag);
          //  hal_iomux_set_dig_mic_clock_index(data[13]);
#endif
            cret = ret ? ERR_INTERNAL : ERR_NONE;
#else
            if (data[0] == 1)
            {
                pcsuppt_anc_type = ANC_FEEDFORWARD;
            }
            else if (data[0] == 2)
            {
                pcsuppt_anc_type = ANC_FEEDBACK;
            }
            else if (data[0] == 3)
            {
                pcsuppt_anc_type = ANC_FEEDFORWARD|ANC_FEEDBACK|ANC_TALKTHRU;
            }
            else
            {
                pcsuppt_anc_type = ANC_FEEDFORWARD|ANC_FEEDBACK|ANC_TALKTHRU;
            }

            anc_sample_rate = (data[5] | (data[6] << 8) | (data[7] << 16) | (data[8] << 24));
#endif
            send_reply((unsigned char *)&cret, 1);
            break;
        }
        case ANC_CMD_CHANNEL_SETUP:
        {
            // NOTE: No need to setup channel for anc spp tool. Just print param here.
            anc_ff_mic_ch_l = tool_mic_to_ch_map(data[0]);
            anc_ff_mic_ch_r = tool_mic_to_ch_map(data[1]);
            anc_fb_mic_ch_l = tool_mic_to_ch_map(data[2]);
            anc_fb_mic_ch_r = tool_mic_to_ch_map(data[3]);
            TRACE(0, "anc_ff_mic_ch_l 0x%x,anc_ff_mic_ch_r 0x%x,anc_fb_mic_ch_l 0x%x,anc_fb_mic_ch_r 0x%x",
                anc_ff_mic_ch_l, anc_ff_mic_ch_r, anc_fb_mic_ch_l, anc_fb_mic_ch_r);

#if (defined(ANC_FF_NUM) && (AC_FF_NUM >= 2)) || (defined(ANC_FB_NUM) && (ANC_FB_NUM >= 2))
            anc_tt_mic_ch_l = tool_mic_to_ch_map(data[4]);
            anc_tt_mic_ch_r = tool_mic_to_ch_map(data[5]);
            TRACE(0, "anc_tt_mic_ch_l 0x%x,anc_tt_mic_ch_r 0x%x", anc_tt_mic_ch_l, anc_tt_mic_ch_r);
#ifdef ANC_FF_NUM
#if (ANC_FF_NUM >= 2)
            anc_ff1_mic_ch_l = tool_mic_to_ch_map(data[6]);
            anc_ff1_mic_ch_r = tool_mic_to_ch_map(data[7]);
            TRACE(0, "anc_ff1_mic_ch_l 0x%x,anc_ff1_mic_ch_r 0x%x", anc_ff1_mic_ch_l, anc_ff1_mic_ch_r);
#endif
#if (ANC_FF_NUM >= 3)
            anc_ff2_mic_ch_l = tool_mic_to_ch_map(data[8]);
            anc_ff2_mic_ch_r = tool_mic_to_ch_map(data[9]);
            TRACE(0, "anc_ff2_mic_ch_l 0x%x,anc_ff2_mic_ch_r 0x%x", anc_ff2_mic_ch_l, anc_ff2_mic_ch_r);
#endif
#if (ANC_FF_NUM >= 4)
            anc_ff3_mic_ch_l = tool_mic_to_ch_map(data[10]);
            anc_ff3_mic_ch_r = tool_mic_to_ch_map(data[11]);
            TRACE(0, "anc_ff3_mic_ch_l 0x%x,anc_ff3_mic_ch_r 0x%x", anc_ff3_mic_ch_l, anc_ff3_mic_ch_r);
#endif
#endif
#ifdef ANC_FB_NUM
#if (ANC_FB_NUM >= 2)
            anc_fb1_mic_ch_l = tool_mic_to_ch_map(data[12]);
            anc_fb1_mic_ch_r = tool_mic_to_ch_map(data[13]);
            TRACE(0, "anc_fb1_mic_ch_l 0x%x,anc_fb1_mic_ch_r 0x%x", anc_fb1_mic_ch_l, anc_fb1_mic_ch_r);
#endif
#endif

            TRACE(0, "dig_mic_clock: 0=0x%x 1=0x%x 2=0x%x 3=0x%x 4=0x%x",
                data[14], data[15], data[16], data[17], data[18]);
            TRACE(0, "dig_mic_data: 0=0x%x 1=0x%x 2=0x%x 3=0x%x 4=0x%x, phase: 0x%x",
                data[19], data[20], data[21], data[22], data[23], data[24]);
#else // ANC_FF_NUM >= 2 || ANC_FB_NUM >= 2
#ifndef CHIP_BEST1000
            uint8_t phase = data[8];
#if defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)
            phase &= ~(1 << 7);
#endif
#endif
            TRACE(0, "dig_mic_clock 0x%x,dig_mic_data0 0x%x,dig_mic_data1 0x%x,dig_mic_data2 0x%x,phase 0x%x",
                data[4], data[5], data[6], data[7], phase);

            anc_tt_mic_ch_l = tool_mic_to_ch_map(data[9]);
            anc_tt_mic_ch_r = tool_mic_to_ch_map(data[10]);
            TRACE(0, "anc_tt_mic_ch_l 0x%x,anc_tt_mic_ch_r 0x%x", anc_tt_mic_ch_l, anc_tt_mic_ch_r);
#endif

            cret = ERR_NONE;
            send_reply((unsigned char *)&cret, 1);
            break;
        }
        case ANC_CMD_SET_SAMP_RATE:
        {
#if 0
#ifndef CHIP_BEST1000
            bool opened;

            opened = (anc_opened(ANC_FEEDFORWARD) || anc_opened(ANC_FEEDBACK));
            if (opened) {
                anc_switch_byspp(false);
                prod_tuning_anc_close_internal();
            }
            anc_sample_rate = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
            if (anc_sample_rate == AUD_SAMPRATE_50781) {
                hal_cmu_audio_resample_enable();
            } else {
                hal_cmu_audio_resample_disable();
            }
            if (opened) {
                prod_tuning_anc_close_internal();
                anc_switch_byspp(true);
            }
#endif
#endif
            cret = ERR_NONE;
            send_reply((unsigned char *)&cret, 1);
            break;
        }
        case ANC_CMD_PSAP_GET_CFG:
        {
            struct_psap_cfg *psapcfg_addr = get_psap_config();
            uint32_t addr = (uint32_t)psapcfg_addr;

            if (len != 0) {
                return ERR_LEN;
            }

            TRACE(1,"send psapcfg address 0x%x ------",addr);
            send_reply((unsigned char *)&addr, sizeof(addr));
            break;
        }
        case ANC_CMD_PSAP_APPLY_CFG:
        {
            if (len != 0) {
                return ERR_LEN;
            }
            TRACE(0,"apply psapcfg ------");
#if defined(PSAP_APP)
            psap_set_cfg_coef(get_psap_config());
#else
            TRACE(0,"PSAP_APP need to be opened!");
#endif

            cret = ERR_NONE;
            send_reply((unsigned char *)&cret, 1);
            break;
        }
        case ANC_CMD_PSAP_APPLY_GAIN:
        {

            TRACE(0,"apply left psap gain ------");
#if defined(PSAP_APP)
            int32_t gain_ch_l=data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
            int32_t gain_ch_r=data[4] | (data[5] << 8) | (data[6] << 16) | (data[7] << 24);
            uint32_t band_index=data[8];
            psap_set_gain(gain_ch_l,gain_ch_r, band_index);
#else
            TRACE(0,"PSAP_APP need to be opened!");
#endif
            cret = ERR_NONE;
            send_reply((unsigned char *)&cret, 1);
            break;
        }
        case ANC_CMD_SPEAKER_CALIBRATION_GET_CFG:
        {
            struct_spkcalib_cfg *spkcalibcfg_addr = get_spkcalib_config();
            uint32_t addr = (uint32_t)spkcalibcfg_addr;

            if (len != 0) {
                return ERR_LEN;
            }

            TRACE(1,"send spkcalibcfg_addr address 0x%x ------",addr);
            send_reply((unsigned char *)&addr, sizeof(addr));
            break;
        }
        case ANC_CMD_SPEAKER_CALIBRATION_CFG:
        {
            if (len != 0) {
                return ERR_LEN;
            }
            TRACE(0,"apply spkcalib cfg ------");
#if defined(AUDIO_ANC_SPKCALIB_HW)
            anc_set_spkcalib_cfg(get_spkcalib_config());
#else
            TRACE(0,"AUDIO_ANC_SPKCALIB_HW need to be opened!");
#endif
            cret = ERR_NONE;
            send_reply((unsigned char *)&cret, 1);
            break;
        }

    }

    return ERR_NONE;
}

static enum ERR_CODE anc_handle_data(struct CUST_CMD_PARAM *param)
{
    const struct message_t *msg = param->msg;
    uint32_t cmd;

    if (msg->hdr.type != TYPE_PROD_TUNING) {
        return ERR_TYPE_INVALID;
    }

    cmd = msg->data[0] | (msg->data[1] << 8) | (msg->data[2] << 16) | (msg->data[3] << 24);
    if (cmd != PROD_TUNING_CMD_ANC) {
        return ERR_TYPE_INVALID;
    }

    if (msg->hdr.len < 5) {
        //TR_DEBUG(1,"PROD_TUNING/ANC msg length error: %d", msg->hdr.len);
        return ERR_LEN;
    }

    return anc_cmd_handler(msg->data[4], &msg->data[5], msg->hdr.len - 5);
}

static enum ERR_CODE anc_prod_tuning(struct CUST_CMD_PARAM *param)
{
    if (param->stage == CUST_CMD_STAGE_HEADER) {
        return anc_check_msg_hdr(param);
    } else if (param->stage == CUST_CMD_STAGE_DATA) {
        return anc_handle_data(param);
    } else {
        return ERR_TYPE_INVALID;
    }
}

static void anc_prod_tuning_open(void)
{
    #if 0
    //int ret;
    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_SYS);
    hal_cmu_sys_select_pll(HAL_CMU_PLL_AUD);

    hwtimer_init();
    hal_audma_open();
    ret = pmu_open();
    ASSERT(ret == 0, "Failed to open pmu");
    analog_open();
    af_open();
    #endif

    best2000_prod_tuning_anc_open();

}


//init
void anc_prod_tuning_init(void)
{
    return;
}

#if 1
void send_sync_cmd_to_tool()
{
    TR_DEBUG(1,"%s",__func__);

    send_msg.hdr.type = TYPE_SYNC;
    send_msg.hdr.seq = send_seq++;
    send_msg.hdr.len = 3;
    send_msg.data[0] = 0x00;
    send_msg.data[1] = COMMAND_PARSER_VERSION & 0xFF;
    send_msg.data[2] = (COMMAND_PARSER_VERSION >> 8) & 0xFF;
    send_msg.data[3] = ~check_sum((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg) - 1);

    send_data((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg));
}
#else
void send_sync_cmd_to_tool()
{
    TR_DEBUG(1,"%s",__func__);
    send_msg.hdr.type = TYPE_SYNC;
    send_msg.hdr.seq = 0x00;
    send_msg.hdr.len = 1;
    send_msg.data[0] = 0x00;
    send_msg.data[1] = ~check_sum((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg) - 1);
    send_msg.data[2] =0xef;
    send_data((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg));
}
#endif

static const CUST_CMD_HANDLER_T CUST_CMD_HDLR_TBL_LOC mod_hldr[] = {
    anc_prod_tuning,
};
