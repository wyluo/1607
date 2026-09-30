 /***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "hal_trace.h"
#include "cmsis_os.h"
#include "audio_test_tool.h"
#include "audio_process.h"
#include "audio_process_tuning.h"
#include "aud_section.h"
#include "app_anc_calib_cfg.h"
#include "anc_process.h"
#include "heap_api.h"
#include "audio_test_defs.h"
#include "stdio.h"

#include "app_anc_table.h"
#ifdef APP_DEBUG_TOOL_TOTA
#include "app_tota_cmd_handler.h"
#include "app_tota.h"
#endif
#define TO_STR_A(s)                     #s
#define TO_STR(s)                       TO_STR_A(s)

#define AUDIO_TEST_LOG_I(str, ...)      TR_INFO(TR_MOD(TEST), "[AUDIO_TEST]" str, ##__VA_ARGS__)

extern void app_debug_tool_set_rsp_flag(bool val);
extern void app_debug_tool_printf(const char *fmt, ...);

static void audio_test_get_audio_info(const char *cmd)
{
    TRACE(0, "[%s] cmd len: %d", __func__, strlen(cmd));

    uint32_t len = *((uint32_t *)cmd);
    const uint8_t *payload = (const uint8_t *)cmd + sizeof(len);

    audio_get_info_callback((uint8_t*)payload, len);

}

#ifdef APP_DEBUG_TOOL_TOTA
// TOTA single-packet data upper limit: OP_TOTA_SET_CUSTOMER_CMD payload param
// = APP_TOTA_CMD_MAXIMUM_PAYLOAD_SIZE - 2*sizeof(uint16_t) (command header = 4).
// Derived from the TOTA payload macro so it stays in sync if the limit changes.
// Reporting this (instead of the old 256) lets the client fill each TOTA packet
// to its maximum, increasing the transfer rate.
#define AUDIO_TEST_TOTA_FRAME_SIZE      (APP_TOTA_CMD_MAXIMUM_PAYLOAD_SIZE - 2 * sizeof(uint16_t))
#else
#define AUDIO_TEST_TOTA_FRAME_SIZE      (256)
#endif

static void audio_test_get_frame_size(const char *cmd)
{
    TRACE(0, "[%s] cmd len: %d", __func__, strlen(cmd));

    app_debug_tool_printf("[CMD] frame_size: %u", AUDIO_TEST_TOTA_FRAME_SIZE);
}

#if defined(ANC_APP) && defined(ANC_CALIB_WITH_CFG)
static struct_anc_cfg anc_cfg;
#endif

#ifdef AUDIO_TEST_MC_TUNING
typedef enum {
    BAND_1_3_OCTAVE = 0,   // 31 frequencies
    BAND_1_6_OCTAVE = 1,   // 61 frequencies
    BAND_1_12_OCTAVE = 2   // 121 frequencies
} FREQ_BAND_TYPE;

extern int32_t audio_test_fb_stream(bool initial, float volume, FREQ_BAND_TYPE band_type);
static void audio_test_fb_stream_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));

#if defined(ANC_APP)
    int volume_integer;
    int volume_decimal;
    float volume;
    int octave;
    int result = sscanf(cmd, "volume=%d.%d octave=%d", &volume_integer, &volume_decimal, &octave);
    if (result == 3) {
        AUDIO_TEST_LOG_I("parser success");
    } else {
        AUDIO_TEST_LOG_I("parser failed");
    }
    volume = (float)volume_integer * 1.0 + (float)volume_decimal * 0.1;
    AUDIO_TEST_LOG_I("%s, cmd:%s",__func__, cmd);
    AUDIO_TEST_LOG_I("Volume: %d.%d, Octave: %d", volume_integer, volume_decimal, octave);
    FREQ_BAND_TYPE band = BAND_1_12_OCTAVE;
    if (octave == 3) {
        band = BAND_1_3_OCTAVE;
    } else if (octave == 6) {
        band = BAND_1_6_OCTAVE;
    }
    audio_test_fb_stream(true, volume, band);
#endif
}

static void audio_test_mc_stream_switch(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));

#if defined(ANC_APP)
    int volume_integer;
    int volume_decimal;
    float volume;
    int octave;
    int result = sscanf(cmd, "volume=%d.%d octave=%d", &volume_integer, &volume_decimal, &octave);
    if (result == 3) {
        AUDIO_TEST_LOG_I("parser success");
    } else {
        AUDIO_TEST_LOG_I("parser failed");
    }
    volume = (float)volume_integer * 1.0 + (float)volume_decimal * 0.1;
    AUDIO_TEST_LOG_I("%s, cmd:%s",__func__, cmd);
    AUDIO_TEST_LOG_I("Volume: %d.%d, Octave: %d", volume_integer, volume_decimal, octave);
    FREQ_BAND_TYPE band = BAND_1_12_OCTAVE;
    if (octave == 3) {
        band = BAND_1_3_OCTAVE;
    } else if (octave == 6) {
        band = BAND_1_6_OCTAVE;
    }
    audio_test_fb_stream(false, volume, band);
#endif
}
#endif

#if defined(ANC_APP)
typedef struct {
    const char* model;
    bool is_stereo;
} ChipInfo;

static const ChipInfo supported_chips[] = {
    {"best1303",  false},
    {"best1305",  false},
    {"best1306",  true},
    {"best1306p",  true},
    {"best1307",  false},
    {"best1307s",  true},
    {"best1307p",  false},
    {"best1501",  false},
    {"best1501p",  false},
    {"best1502x",  true},
    {"best1502p",  true},
    {"best1503",  false},
    {"best1503p",  false},
    {"best1600",  true},
    {"best1605",  true},
    {"best1603",  true},
    {"best1700",  true},
    {"best1701(to)",  true}, //chip name maybe is not correct.
    {"best1702",  true}, //chip name maybe is not correct.
    {"best2003",  true},
    {"best2009",  true},
    {"best3008",  true},
    {NULL,         false}
};

static bool is_stereo_supported(const char* chip_model) {
    if (chip_model == NULL) {
        TRACE(0, "chip_model is NULL");
        return false;
    }
    for (int i = 0; supported_chips[i].model != NULL; i++) {
        if (strcmp(chip_model, supported_chips[i].model) == 0) {
            return supported_chips[i].is_stereo;
        }
    }
    TRACE(0, "chip_model %s is not support yet", chip_model);
    return false;
}
#endif
static void audio_test_get_aud_section_version(const char *cmd)
{
    AUDIO_TEST_LOG_I("[%s] cmd len: %d", __func__, strlen(cmd));
#if defined(ANC_APP)
    int32_t mode_count = APP_ANC_MODE_QTY;
    int32_t anc_struct_version = AUD_SECTION_STRUCT_VERSION;
    int32_t iir_count = 0;
    uint32_t anc_type = 0;
    bool psap_is_open = false;
    bool stereo_is_support = is_stereo_supported(TO_STR(CHIP));
    if (anc_struct_version == 1) {
        iir_count = 6;
    } else if (anc_struct_version == 2 || anc_struct_version == 3) {
        iir_count = 8;
    } else if (anc_struct_version == 4) {
        iir_count = 13;
    } else {
        TRACE(0,"Can not support this version!!!");
        return;
    }
    for (int i = 0; i < APP_ANC_MODE_QTY; i++) {
        anc_type = app_anc_table_get_types(i);
        if ((anc_type & PSAP_FEEDFORWARD)||(anc_type & PSAP_SW)) {
            psap_is_open = true;
        }
    }

    char buffer[128] = {0};
    uint32_t POSSIBLY_UNUSED pos = 0;
    if (strcmp(cmd, "all_cfg") == 0) {
        pos = snprintf(buffer, sizeof(buffer), "chip:%s, mode_count:%d, anc_struct_version:%d, iir_count:%d, psap_is_open:%d, stereo_is_support:%d", \
         TO_STR(CHIP), mode_count, anc_struct_version, iir_count, psap_is_open, stereo_is_support);
    } else if (strcmp(cmd, "chip") == 0) {
        pos = snprintf(buffer, sizeof(buffer), "chip:%s", TO_STR(CHIP));
    } else if (strcmp(cmd, "mode_count") == 0) {
        pos = snprintf(buffer, sizeof(buffer), "mode_count:%d", mode_count);
    } else if (strcmp(cmd, "anc_struct_version") == 0) {
        pos = snprintf(buffer, sizeof(buffer), "anc_struct_version:%d", anc_struct_version);
    } else if (strcmp(cmd, "iir_count") == 0) {
        pos = snprintf(buffer, sizeof(buffer), "iir_count:%d", iir_count);
    } else if (strcmp(cmd, "psap_is_open") == 0) {
        pos = snprintf(buffer, sizeof(buffer), "psap_is_open:%d", psap_is_open);
    } else if (strcmp(cmd, "stereo_is_support") == 0) {
        pos = snprintf(buffer, sizeof(buffer), "stereo_is_support:%d", stereo_is_support);
    } else {
        TRACE(0, "Unknown cmd: %s", cmd);
        return;
    }
    app_debug_tool_printf("%s", buffer);
#endif
}

#ifdef __HW_DAC_DRC__
#include "psap_process.h"
static struct_psap_cfg hw_dac_drc;
#endif
static void audio_test_hw_dac_drc(const char *cmd)
{
#ifdef __HW_DAC_DRC__
    uint32_t len = *((uint32_t *)cmd);

    if (len != sizeof(aud_item_psap)) {
        app_debug_tool_printf("[CMD] res: 1; info: EQ len is invalid: %d, %d;", len, sizeof(aud_item_psap));
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(aud_item_psap));
        return;
    }

    memcpy(&hw_dac_drc.psap_cfg_l, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] hw_dac_drc: %d, %d, %d", __func__,
        hw_dac_drc.psap_cfg_l.psap_total_gain,
        hw_dac_drc.psap_cfg_l.psap_band_num,
        hw_dac_drc.psap_cfg_l.psap_type);

    if (audio_process_is_opened() == false) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

    psap_set_cfg_coef(&hw_dac_drc);

    app_debug_tool_printf("[CMD] res: 0; info: HW DRC applied!");
#else
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable HW_DAC_DRC!");
    TRACE(0, "[%s] Need to enable __HW_DAC_DRC__", __func__);
#endif
}

#include "iir_process.h"
static void audio_test_get_audio_eq_bands(const char *cmd)
{
    TRACE(0, "[%s] cmd len: %d", __func__, strlen(cmd));

    app_debug_tool_printf("[CMD] audio_eq_bands: %d", IIR_PARAM_NUM);
}

static void audio_test_get_psap_band_gain_Q(const char *cmd)
{
    TRACE(0, "[%s] cmd len: %d", __func__, strlen(cmd));

#if defined(CHIP_BEST1501) || defined(CHIP_BEST1501P) || defined(CHIP_BEST1502)
    app_debug_tool_printf("[CMD] psap_band_gain_Q: %d", false);
#else
    app_debug_tool_printf("[CMD] psap_band_gain_Q: %d", true);
#endif
}

static void audio_test_get_aud_item_ver(const char *cmd)
{
    TRACE(0, "[%s] cmd len: %d", __func__, strlen(cmd));

    app_debug_tool_printf("[CMD] aud_item_ver: %d", AUD_SECTION_STRUCT_VERSION);
}

extern int audio_eq_hw_dac_iir_callback(uint8_t *buf, uint32_t  len);
static void audio_test_audio_eq_cfg(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    static IIR_CFG_T audio_eq_cfg;

    if (len != sizeof(IIR_CFG_T)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(IIR_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: EQ len is invalid: %d, %d;", len, sizeof(IIR_CFG_T));
        return;
    }

    memcpy(&audio_eq_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] audio_eq_cfg: %d, %d, %d", __func__,
        (int32_t)(audio_eq_cfg.gain0 * 100),
        (int32_t)(audio_eq_cfg.gain1 * 100),
        audio_eq_cfg.num);

#if defined(__HW_DAC_IIR_EQ_PROCESS__)
    audio_eq_hw_dac_iir_callback((uint8_t *)&audio_eq_cfg, len);
#elif defined(__SW_IIR_EQ_PROCESS__)
    audio_eq_sw_iir_callback((uint8_t *)&audio_eq_cfg, len);
#else
    TRACE(0, "[%s] Need to enable EQ MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable EQ MACRO;");
#endif
}

static void audio_test_dac_iir_eq(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    if (len != sizeof(IIR_CFG_T)) {
        TRACE(0, "[%s] len invalid: %u (expect %u)", __func__, len, (unsigned)sizeof(IIR_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: DAC IIR len invalid: %u vs %u;", len, (unsigned)sizeof(IIR_CFG_T));
        return;
    }

    static IIR_CFG_T s_new_cfg;
    memcpy(&s_new_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] new IIR: g0=%d, g1=%d, num=%d",
                   __func__, (int)(s_new_cfg.gain0 * 100), (int)(s_new_cfg.gain1 * 100), s_new_cfg.num);

    if (!audio_process_is_opened()) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

#if defined(__HW_DAC_IIR_EQ_PROCESS__)
    audio_eq_hw_dac_iir_callback((uint8_t *)&s_new_cfg, len);
#else
    TRACE(0, "[%s] Need to enable HW_DAC_IIR_EQ_PROCESS", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable HW_DAC_IIR_EQ_PROCESS;");
#endif
}

extern int audio_eq_iir_channel_select_callback(uint8_t *buf, uint32_t len);
void audio_test_eq_iir_channel_select(const char *cmd)
{
#if defined(__IIR_EQ_PROCESS_LR_2CH__)
    uint32_t len = *((uint32_t *)cmd);
    if (len != sizeof(int)) {
        TRACE(0, "[%s] len invalid: %u (expect %u)", __func__, len, (unsigned)sizeof(int));
        app_debug_tool_printf("[CMD] res: 1; info: IIR CH len invalid: %u vs %u;", len, (unsigned)sizeof(int));
        return;
    }

    int32_t iir_channel_status = *(int *)(cmd + sizeof(int));
    audio_eq_iir_channel_select_callback((uint8_t *)&iir_channel_status, len);
    TRACE(3,"[%s] iir_channel_status = %d !", __func__, iir_channel_status);
#else
    TRACE(3,"[%s] Need enable IIR_EQ_PROCESS_LR_2CH", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need enable IIR_EQ_PROCESS_LR_2CH;");
#endif
}

extern int audio_eq_sw_iir_callback(uint8_t *buf, uint32_t  len);
static void audio_test_sw_iir_eq(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    IIR_CFG_T audio_eq_cfg;

    if (len != sizeof(IIR_CFG_T)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(IIR_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: SW IIR len is invalid: %d, %d;", len, sizeof(IIR_CFG_T));
        return;
    }

    memcpy(&audio_eq_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] audio_eq_cfg: %d, %d, %d", __func__,
        (int32_t)(audio_eq_cfg.gain0 * 100),
        (int32_t)(audio_eq_cfg.gain1 * 100),
        audio_eq_cfg.num);

    if (audio_process_is_opened() == false) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

#if defined(__SW_IIR_EQ_PROCESS__)
    audio_eq_sw_iir_callback((uint8_t *)&audio_eq_cfg, len);
#else
    TRACE(0, "[%s] Need to enable SW_IIR_EQ_PROCESS", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable SW_IIR_EQ_PROCESS;");
#endif
}

#ifdef APP_DEBUG_TOOL_TOTA
// Unified response head for all data responses sent via app_tota_send_data
// with cmdCode OP_TOTA_SET_CUSTOMER_CMD (0x6308). Payload layout:
//   [cmdCode 2B LE][paramLen 2B LE] + head(8B) + IIR_CFG_T(cfgSize bytes)
// The head keeps the response self-describing: the receiver can check the
// status and parse IIR_CFG_T by cfgSize without hard-coding the struct size
// (differs across chips, e.g. 20 bands on best1702, 58 on best1607).
typedef struct __attribute__((packed)) {
    uint8_t  status;    // 0 = OK, 1 = not available
    uint8_t  version;   // protocol version, current = 1
    uint16_t cfgSize;   // sizeof(IIR_CFG_T) actually attached
    uint32_t reserved;  // 0, kept for future use (e.g. request sequence number)
} audio_eq_rsp_head_t;

#define AUDIO_EQ_RSP_STATUS_OK          0
#define AUDIO_EQ_RSP_STATUS_NOT_AVAIL   1
#define AUDIO_EQ_RSP_VERSION            1

static void audio_eq_send_eq_rsp(IIR_CFG_T *cfg)
{
    audio_eq_rsp_head_t head = {
        .status = (cfg != NULL) ? AUDIO_EQ_RSP_STATUS_OK : AUDIO_EQ_RSP_STATUS_NOT_AVAIL,
        .version = AUDIO_EQ_RSP_VERSION,
        .cfgSize = (cfg != NULL) ? sizeof(IIR_CFG_T) : 0,
        .reserved = 0,
    };
    uint8_t buf[sizeof(head) + sizeof(IIR_CFG_T)];
    memcpy(buf, &head, sizeof(head));
    if (cfg != NULL) {
        memcpy(buf + sizeof(head), cfg, sizeof(IIR_CFG_T));
    }
    // debug print at DEBUG level: silent by default, enable via trace level
    // config when EQ read-back verification is needed
    TR_DEBUG(TR_MOD(TEST), "[EQ_GET] status=%d version=%d cfgSize=%d",
             head.status, head.version, head.cfgSize);
    if (cfg != NULL) {
        int band_num = cfg->num;
        int band_max = sizeof(cfg->param) / sizeof(cfg->param[0]);
        if (band_num > band_max) {
            band_num = band_max;
        }
        TR_DEBUG(TR_MOD(TEST), "[EQ_GET] gain0=%d(0.01dB) gain1=%d(0.01dB) num=%d",
                 (int)(cfg->gain0 * 100), (int)(cfg->gain1 * 100), cfg->num);
        for (int i = 0; i < band_num; i++) {
            TR_DEBUG(TR_MOD(TEST), "[EQ_GET] band[%d] type=%d gain=%d(0.01dB) fc=%dHz Q=%d(0.001)",
                     i, cfg->param[i].type, (int)(cfg->param[i].gain * 100),
                     (int)cfg->param[i].fc, (int)(cfg->param[i].Q * 1000));
        }
    }
    app_debug_tool_set_rsp_flag(true);
    app_tota_send_data(OP_TOTA_SET_CUSTOMER_CMD, buf, sizeof(head) + head.cfgSize);
}

static void audio_test_get_sw_iir_eq(const char *cmd)
{
    audio_eq_send_eq_rsp(audio_eq_get_sw_iir_cfg());
}

static void audio_test_get_dac_iir_eq(const char *cmd)
{
    audio_eq_send_eq_rsp(audio_eq_get_hw_dac_iir_cfg());
}
#endif

#include "hw_dac_iir_limiter.h"
static void audio_test_dac_limiter(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    hw_dac_limiter_cfg_t hw_dac_limiter_cfg;
    TRACE(3,"[%s] len = %d, sizeof(struct) = %d", __func__, len, sizeof(hw_dac_limiter_cfg_t));

    if (len != sizeof(hw_dac_limiter_cfg_t)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(hw_dac_limiter_cfg_t));
        app_debug_tool_printf("[CMD] res: 1; info: DAC limiter len is invalid: %d, %d;", len, sizeof(hw_dac_limiter_cfg_t));
        return;
    }

    memcpy(&hw_dac_limiter_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0,"L ch, enable = %d, delay=%d, thd=%d , att_ms=%d, rls_ms=%d", hw_dac_limiter_cfg.limiter_param_ch0.enable,
                                                                                hw_dac_limiter_cfg.limiter_param_ch0.delay_samples,
                                                                                (int32_t)(hw_dac_limiter_cfg.limiter_param_ch0.thd),
                                                                                (int32_t)(hw_dac_limiter_cfg.limiter_param_ch0.att_ms),
                                                                                (int32_t)(hw_dac_limiter_cfg.limiter_param_ch0.rls_ms));
    TRACE(0,"R ch, enable = %d, delay=%d, thd=%d , att_ms=%d, rls_ms=%d", hw_dac_limiter_cfg.limiter_param_ch1.enable,
                                                                                hw_dac_limiter_cfg.limiter_param_ch1.delay_samples,
                                                                                (int32_t)(hw_dac_limiter_cfg.limiter_param_ch1.thd),
                                                                                (int32_t)(hw_dac_limiter_cfg.limiter_param_ch1.att_ms),
                                                                                (int32_t)(hw_dac_limiter_cfg.limiter_param_ch1.rls_ms));

    if (audio_process_is_opened() == false) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

#if defined(__HW_DAC_IIR_LIMITER__)
    hw_dac_limiter_set_cfg(&hw_dac_limiter_cfg);
#else
    TRACE(0, "[%s] Need to enable HW_DAC_IIR_LIMITER", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable HW_DAC_IIR_LIMITER;");
#endif

}
#if defined(__AUDIO_DYNAMIC_EQ__)
#include "dynamic_eq.h"
#endif
extern int audio_dynamic_eq_callback(uint8_t *buf, uint32_t  len);
static void audio_test_dynamic_eq(const char *cmd)
{
#if defined(__AUDIO_DYNAMIC_EQ__)
    uint32_t len = *((uint32_t *)cmd);
    uint8_t* POSSIBLY_UNUSED payload = (uint8_t*)cmd + sizeof(uint32_t);

    if (len != sizeof(DynamicEqConfig)) {
        TRACE(0, "[%s] len invalid: %u (expect %u)", __func__, len, (unsigned)sizeof(DynamicEqConfig));
        app_debug_tool_printf("[CMD] res: 1; info: len invalid: %u vs %u;", len, (unsigned)sizeof(DynamicEqConfig));
        return;
    }

    if (!audio_process_is_opened()) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

    int rc = audio_dynamic_eq_callback(payload, len);

    app_debug_tool_printf("[CMD] res: %d; info: set dynamic EQ;", rc);
#else
    TRACE(0, "[%s] Need __AUDIO_DYNAMIC_EQ__", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: enable __AUDIO_DYNAMIC_EQ__;");
    return;
#endif
}

#if defined(__AUDIO_BASS_ENHANCER__)
#include "bass_enhancer.h"
#endif
extern int audio_bass_enhancer_callback(uint8_t *buf, uint32_t len);
static void audio_test_bass_enhancer_cfg(const char *cmd)
{
#if defined(__AUDIO_BASS_ENHANCER__)
    uint32_t len = *((uint32_t *)cmd);
    uint8_t* POSSIBLY_UNUSED payload = (uint8_t*)cmd + sizeof(uint32_t);

    if (len != sizeof(BassEnhancerConfig)) {
        TRACE(0, "[%s] len invalid: %u (expect %u)", __func__, len, (unsigned)sizeof(BassEnhancerConfig));
        app_debug_tool_printf("[CMD] res: 1; info: len invalid: %u vs %u;", len, (unsigned)sizeof(BassEnhancerConfig));
        return;
    }

    if (!audio_process_is_opened()) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

    int rc = audio_bass_enhancer_callback(payload, len);

    app_debug_tool_printf("[CMD] res: %d; info: set bass enhance;", rc);
#else
    TRACE(0, "[%s] Need __AUDIO_BASS_ENHANCER__", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: enable __AUDIO_BASS_ENHANCER__;");
    return;
#endif
}

#if defined (__VIRTUAL_SURROUND__) || defined (__VIRTUAL_SURROUND_STEREO__)
#include "stereo_process.h"
#endif
extern int audio_virtual_surround_callback(uint8_t *buf, uint32_t len);
static void audio_test_virtual_surround_cfg(const char *cmd)
{
#if defined (__VIRTUAL_SURROUND__) || defined (__VIRTUAL_SURROUND_STEREO__)
    uint32_t len = *((uint32_t *)cmd);
    uint8_t* POSSIBLY_UNUSED payload = (uint8_t*)cmd + sizeof(uint32_t);

    if (len != sizeof(VirtualSurroundConfig)) {
        TRACE(0, "[%s] len invalid: %u (expect %u)", __func__, len, (unsigned)sizeof(VirtualSurroundConfig));
        app_debug_tool_printf("[CMD] res: 1; info: len invalid: %u vs %u;", len, (unsigned)sizeof(VirtualSurroundConfig));
        return;
    }
    if (!audio_process_is_opened()) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

    int rc = audio_virtual_surround_callback(payload, len);

    app_debug_tool_printf("[CMD] res: %d; info: set Spa Audio;", rc);
#else
    TRACE(0, "[%s] Need __VIRTUAL_SURROUND__", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: enable __VIRTUAL_SURROUND__;");
    return;
#endif
}

#if defined(__AUDIO_LIMITER__)
#include "limiter.h"
#endif
extern int audio_limiter_callback(uint8_t *buf, uint32_t  len);
static void audio_test_limiter_cfg(const char *cmd)
{
#if defined(__AUDIO_LIMITER__)
    uint32_t len = *((uint32_t *)cmd);
    uint8_t* POSSIBLY_UNUSED payload = (uint8_t*)cmd + sizeof(uint32_t);

    if (len != sizeof(LimiterConfig)) {
        TRACE(0, "[%s] len invalid: %u (expect %u)", __func__, len, (unsigned)sizeof(LimiterConfig));
        app_debug_tool_printf("[CMD] res: 1; info: len invalid: %u vs %u;", len, (unsigned)sizeof(LimiterConfig));
        return;
    }

    if (!audio_process_is_opened()) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

    int rc = audio_limiter_callback(payload, len);

    app_debug_tool_printf("[CMD] res: %d; info: set Limiter;", rc);
#else
    TRACE(0, "[%s] Need __AUDIO_LIMITER__", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: enable __AUDIO_LIMITER__;");
    return;
#endif
}

#if defined(__AUDIO_DRC__)
#include "drc.h"
#endif
extern int audio_drc_callback(uint8_t *buf, uint32_t  len);
static void audio_test_sw_drc_cfg(const char *cmd)
{
#if defined(__AUDIO_DRC__)
    uint32_t len = *((uint32_t *)cmd);
    uint8_t* POSSIBLY_UNUSED payload = (uint8_t*)cmd + sizeof(uint32_t);

    if (len != sizeof(DrcConfig)) {
        TRACE(0, "[%s] len invalid: %u (expect %u)", __func__, len, (unsigned)sizeof(DrcConfig));
        app_debug_tool_printf("[CMD] res: 1; info: len invalid: %u vs %u;", len, (unsigned)sizeof(DrcConfig));
        return;
    }
    if (!audio_process_is_opened()) {
        TRACE(0, "[%s] Failed: audio_process is closed", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: Music is stopped;");
        return;
    }

    int rc = audio_drc_callback(payload, len);

    app_debug_tool_printf("[CMD] res: %d; info: set Drc;", rc);
#else
    TRACE(0, "[%s] Need __AUDIO_DRC__", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: enable __AUDIO_DRC__;");
    return;
#endif
}

#ifdef AUDIO_SECTION_ENABLE
static void audio_test_burn_anc_cfg(const char *cmd)
{
#if defined(ANC_APP) && defined(ANC_CALIB_WITH_CFG)
    uint32_t len = *((uint32_t *)cmd);
    if (len > sizeof(struct_anc_cfg)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(struct_anc_cfg));
        return;
    }
    memcpy(&anc_cfg, cmd + sizeof(uint32_t) + 64, len - 64);
    // memcpy(&anc_cfg, cmd + sizeof(uint32_t) + 64, len - 64);
    memset((uint8_t*)&anc_cfg + len - 64, 0, sizeof(struct_anc_cfg) - len + 64);
    TRACE(0,"before anc_cfg.anc_cfg_ff_l.total_gain:%d",anc_cfg.anc_cfg_ff_l.total_gain);
    TRACE(0,"before anc_cfg.anc_cfg_ff_l.iir_bypass_flag:%d",anc_cfg.anc_cfg_ff_l.iir_bypass_flag);
    // app_anc_store_calib_cfg_to_flash((uint8_t *)&anc_cfg);
    // app_anc_load_calib_cfg_from_flash(&anc_cfg);
    TRACE(0,"anc_cfg.anc_cfg_ff_l.total_gain:%d",anc_cfg.anc_cfg_ff_l.total_gain);
    TRACE(0,"anc_cfg.anc_cfg_ff_l.iir_bypass_flag:%d",anc_cfg.anc_cfg_ff_l.iir_bypass_flag);
#endif
}


static void POSSIBLY_UNUSED audio_test_save_anc_calib(const char *cmd)
{
#ifdef ANC_CALIB_WITH_GAIN
    app_anc_calib_gain_section_init();
    app_anc_store_calib_gain_to_flash(ANC_FEEDFORWARD, 1,2);
    app_anc_store_calib_gain_to_flash(ANC_FEEDBACK, 3,4);
    app_anc_store_calib_gain_to_flash(ANC_TALKTHRU, 5,6);
    app_anc_store_calib_gain_to_flash(ANC_MUSICCANCLE,7,8);
#endif
}

static void POSSIBLY_UNUSED audio_test_get_anc_calib(const char *cmd)
{
#ifdef ANC_CALIB_WITH_GAIN
    float ff_l[1], fb_l[1], mc_l[1], tt_l[1];
    float ff_r[1], fb_r[1], mc_r[1], tt_r[1];
    app_anc_load_calib_gain_from_flash(ANC_FEEDFORWARD, ff_l,ff_r);
    app_anc_load_calib_gain_from_flash(ANC_FEEDBACK, fb_l,fb_r);
    app_anc_load_calib_gain_from_flash(ANC_TALKTHRU, tt_l,tt_r);
    app_anc_load_calib_gain_from_flash(ANC_MUSICCANCLE, mc_l,mc_r);
    TRACE(1, "%s: ff_l=%d, fb_l=%d, mc_l=%d, tt_l=%d", __func__, (int)(ff_l[0]), (int)(fb_l[0]), (int)(mc_l[0]), (int)(tt_l[0]));
    TRACE(1, "%s: ff_r=%d, fb_r=%d, mc_r=%d, tt_r=%d", __func__, (int)(ff_r[0]), (int)(fb_r[0]), (int)(mc_r[0]), (int)(tt_r[0]));
#endif
}

#include "audio_cfg.h"
static void audio_test_burn_sw_iir_eq_cfg(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    static IIR_CFG_T audio_eq_cfg;

    if (len != sizeof(IIR_CFG_T)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(IIR_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: EQ len is invalid: %d, %d;", len, sizeof(IIR_CFG_T));
        return;
    }

    memcpy(&audio_eq_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] audio_eq_cfg: %d, %d, %d", __func__,
        (int32_t)(audio_eq_cfg.gain0 * 100),
        (int32_t)(audio_eq_cfg.gain1 * 100),
        audio_eq_cfg.num);

#if defined(__HW_DAC_IIR_EQ_PROCESS__) || defined(__SW_IIR_EQ_PROCESS__)
    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_SW_IIR_EQ, (uint8_t *)&audio_eq_cfg);
#else
    TRACE(0, "[%s] Need to enable EQ MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable EQ MACRO;");
#endif
}

static void audio_test_burn_hw_dac_iir_eq_cfg(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    static IIR_CFG_T hw_dac_iir_eq_cfg;

    if (len != sizeof(IIR_CFG_T)) {
        TRACE(0, "[%s] len invalid: %u != %u", __func__, len, (uint32_t)sizeof(IIR_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: HW DAC IIR len invalid: %u != %u;", len, (uint32_t)sizeof(IIR_CFG_T));
        return;
    }

    memcpy(&hw_dac_iir_eq_cfg, cmd + sizeof(uint32_t), len);

    // Print key fields without float: gain0/gain1 in 0.1 dB step, num
    TRACE(0, "[%s] gain0=%d, gain1=%d, num=%d", __func__,
                   (int)(hw_dac_iir_eq_cfg.gain0), (int)(hw_dac_iir_eq_cfg.gain1), hw_dac_iir_eq_cfg.num);

#if defined(__HW_DAC_IIR_EQ_PROCESS__)
    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_HW_DAC_IIR_EQ, (uint8_t *)&hw_dac_iir_eq_cfg);
#else
    TRACE(0, "[%s] Need to enable HW_DAC_IIR_EQ MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable HW_DAC_IIR_EQ MACRO;");
#endif
}

#if defined(__AUDIO_DYNAMIC_EQ__)
#include "dynamic_eq.h"
#endif
static void audio_test_burn_dynamic_eq_cfg(const char *cmd)
{
#if defined(__AUDIO_DYNAMIC_EQ__)
    uint32_t len = *((uint32_t *)cmd);
    static DynamicEqConfig dynamic_eq_cfg;

    if (len != sizeof(DynamicEqConfig)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(DynamicEqConfig));
        app_debug_tool_printf("[CMD] res: 1; info: Dynamic eq len is invalid: %d, %d;", len, sizeof(DynamicEqConfig));
        return;
    }

    memcpy(&dynamic_eq_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] switch_on = %d, debug = %d, offset = %d, gain = %d, eq_num = %d", __func__, dynamic_eq_cfg.switch_on, \
                                                                                dynamic_eq_cfg.debug, \
                                                                                (uint32_t)(10*dynamic_eq_cfg.offset), \
                                                                                (uint16_t)(10*dynamic_eq_cfg.gain), \
                                                                                dynamic_eq_cfg.eq_num);

    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_DYNAMIC_EQ, (uint8_t *)&dynamic_eq_cfg);
#else
    TRACE(0, "[%s] Need to enable Dynamic eq MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable Dynamic eq MACRO;");
#endif
}

#if defined(__AUDIO_DRC__)
#include "drc.h"
#endif
static void audio_test_burn_drc_cfg(const char *cmd)
{
#if defined(__AUDIO_DRC__)
    uint32_t len = *((uint32_t *)cmd);
    static DrcConfig drc_cfg;

    if (len != sizeof(DrcConfig)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(DrcConfig));
        app_debug_tool_printf("[CMD] res: 1; info: DRC len is invalid: %d, %d;", len, sizeof(DrcConfig));
        return;
    }

    memcpy(&drc_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] knee = %d, band_num = %d, look_ahead_time = %d", __func__,
        drc_cfg.knee, \
        drc_cfg.band_num, \
        drc_cfg.look_ahead_time);

    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_DRC, (uint8_t *)&drc_cfg);
#else
    TRACE(0, "[%s] Need to enable DRC MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable DRC MACRO;");
#endif
}

static void audio_test_burn_hw_drc_cfg(const char *cmd)
{
#ifdef __HW_DAC_DRC__
    uint32_t len = *((uint32_t *)cmd);
    static struct_psap_cfg hw_drc_cfg;

    if (len != sizeof(struct_psap_cfg)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(struct_psap_cfg));
        app_debug_tool_printf("[CMD] res: 1; info: hw drc len is invalid: %d, %d;", len, sizeof(struct_psap_cfg));
        return;
    }

    memcpy(&hw_drc_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] total_gain = %d, band_num = %d, psap_type = %d", __func__,
        hw_drc_cfg.psap_cfg_l.psap_total_gain, \
        hw_drc_cfg.psap_cfg_l.psap_band_num, \
        hw_drc_cfg.psap_cfg_l.psap_type);

    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_DRC, (uint8_t *)&hw_drc_cfg);
#else
    TRACE(0, "[%s] Need to enable __HW_DAC_DRC__", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable hw drc MACRO;");
#endif
}

#if defined(__AUDIO_LIMITER__)
#include "limiter.h"
#endif
static void audio_test_burn_limiter_cfg(const char *cmd)
{
#if defined(__AUDIO_LIMITER__)
    uint32_t len = *((uint32_t *)cmd);
    static LimiterConfig limiter_cfg;

    if (len != sizeof(LimiterConfig)) {
        TRACE(0, "[%s] len is invalid: %d, %d", __func__, len, sizeof(LimiterConfig));
        app_debug_tool_printf("[CMD] res: 1; info: Limiter len is invalid: %d, %d;", len, sizeof(LimiterConfig));
        return;
    }

    memcpy(&limiter_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] limiter_cfg: keen=%d, look_ahead_time=%d, release_time=%d", __func__,
        limiter_cfg.knee,
        limiter_cfg.look_ahead_time,
        limiter_cfg.release_time);

    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_LIMITER, (uint8_t *)&limiter_cfg);
#else
    TRACE(0, "[%s] Need to enable Limiter MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable Limiter MACRO;");
#endif
}

static void audio_test_burn_hw_dac_limiter_cfg(const char *cmd)
{
    uint32_t len = *((uint32_t *)cmd);
    static hw_dac_limiter_cfg_t dac_limiter_cfg;

    if (len != sizeof(hw_dac_limiter_cfg_t)) {
        TRACE(0, "[%s] len invalid: %u != %u", __func__, len, (uint32_t)sizeof(hw_dac_limiter_cfg_t));
        app_debug_tool_printf("[CMD] res: 1; info: DAC limiter len invalid: %u != %u;", len, (uint32_t)sizeof(hw_dac_limiter_cfg_t));
        return;
    }

    memcpy(&dac_limiter_cfg, cmd + sizeof(uint32_t), len);

    // Print essential fields with scaled floats (x100) to avoid float in TRACE
    const hw_dac_limiter_param_t *p0 = &dac_limiter_cfg.limiter_param_ch0;
    const hw_dac_limiter_param_t *p1 = &dac_limiter_cfg.limiter_param_ch1;
    TRACE(0, "[%s] CH0: en=%d, delay=%dms, thd=%d, att=%d, rls=%d", __func__,
                   p0->enable, p0->delay_samples,
                   (int)(p0->thd * 100), (int)(p0->att_ms * 100), (int)(p0->rls_ms * 100));
    TRACE(0, "[%s] CH1: en=%d, delay=%dms, thd=%d, att=%d, rls=%d", __func__,
                   p1->enable, p1->delay_samples,
                   (int)(p1->thd * 100), (int)(p1->att_ms * 100), (int)(p1->rls_ms * 100));

#if defined(__HW_DAC_IIR_LIMITER__)
    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_HW_DAC_LIMITER, (uint8_t *)&dac_limiter_cfg);
#else
    TRACE(0, "[%s] Need to enable HW_DAC_IIR_LIMITER MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable HW_DAC_IIR_LIMITER MACRO;");
#endif
}

static void audio_test_burn_virtual_3D(const char *cmd)
{
#if defined(__VIRTUAL_SURROUND_STEREO__)
    uint32_t len = *((uint32_t *)cmd);
    static VirtualSurroundConfig vs_cfg;

    if (len != sizeof(VirtualSurroundConfig)) {
        TRACE(0, "[%s] len invalid: %u != %u", __func__, len, (uint32_t)sizeof(VirtualSurroundConfig));
        app_debug_tool_printf("[CMD] res: 1; info: Virtual3D len invalid: %u != %u;", len, (uint32_t)sizeof(VirtualSurroundConfig));
        return;
    }

    memcpy(&vs_cfg, cmd + sizeof(uint32_t), len);

    // Print key fields (floats scaled x100)
    TRACE(0, "[%s] on=%d, pre_delay=%d,%d,%d, allpass=%d,%d,%d,%d,%d,%d", __func__,
                   vs_cfg.switch_on, vs_cfg.pre_delay_1, vs_cfg.pre_delay_2, vs_cfg.pre_delay_3,
                   vs_cfg.allpass_len1, vs_cfg.allpass_len2, vs_cfg.allpass_len3,
                   vs_cfg.allpass_len4, vs_cfg.allpass_len5, vs_cfg.allpass_len6);
    TRACE(0, "[%s] reverb_in=%d,%d, k=%d,%d,%d, center=%d, surround=%d, out=%d", __func__,
                   (int)(vs_cfg.reverb_input_ratio_1 * 100), (int)(vs_cfg.reverb_input_ratio_2 * 100),
                   (int)(vs_cfg.k1 * 100), (int)(vs_cfg.k2 * 100), (int)(vs_cfg.k3 * 100),
                   (int)(vs_cfg.center_channel_ratio * 100), (int)(vs_cfg.surround_channel_ratio * 100),
                   (int)(vs_cfg.output_ratio * 100));
    TRACE(0, "[%s] hrtf_in=%d, hrtf_out=%d, hrtf_idx=%d", __func__,
                   (int)(vs_cfg.hrtf_input_ratio * 100), (int)(vs_cfg.hrtf_output_ratio * 100), vs_cfg.hrtf_select_index);

    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_VIRTUAL_3D, (uint8_t *)&vs_cfg);
#else
    TRACE(0, "[%s] Need to enable VIRTUAL_SURROUND_STEREO MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable VIRTUAL_SURROUND_STEREO MACRO;");
#endif
}

static void audio_test_burn_virtualbass_cfg(const char *cmd)
{
#if defined(__AUDIO_BASS_ENHANCER__)
    uint32_t len = *((uint32_t *)cmd);
    static BassEnhancerConfig be_cfg;

    if (len != sizeof(BassEnhancerConfig)) {
        TRACE(0, "[%s] len invalid: %u != %u", __func__, len, (uint32_t)sizeof(BassEnhancerConfig));
        app_debug_tool_printf("[CMD] res: 1; info: BassEnhancer len invalid: %u != %u;", len, (uint32_t)sizeof(BassEnhancerConfig));
        return;
    }

    memcpy(&be_cfg, cmd + sizeof(uint32_t), len);

    TRACE(0, "[%s] on=%d, low_cut=%d, high_cut=%d, gain0=%d, gain1=%d", __func__,
                   be_cfg.switch_on, be_cfg.low_cut_freq, be_cfg.high_cut_freq,
                   (int)(be_cfg.gain0 * 10), (int)(be_cfg.gain1 * 10));

    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_VIRTUALBASS, (uint8_t *)&be_cfg);
#else
    TRACE(0, "[%s] Need to enable AUDIO_BASS_ENHANCER MACRO", __func__);
    app_debug_tool_printf("[CMD] res: 1; info: Need to enable AUDIO_BASS_ENHANCER MACRO;");
#endif
}
#endif

#include "anc_ff_fir_lms.h"
#include "app_voice_assist_fir_lms.h"
extern void fir_tool_fir_anc_open(int32_t current_mode);
extern void fir_tool_fir_anc_close(void);
extern void set_bth_cfg(ANC_FF_FIR_LMS_CFG_T* cfg);
extern void anc_switch_byspp(bool on);
static void audio_test_anc_adapt_fir(const char *cmd)
{
#ifdef VOICE_ASSIST_FF_FIR_LMS
    static ANC_FF_FIR_LMS_CFG_T anc_fir_cfg;
    uint32_t len = 0;
    int32_t fir_off = 0;
    int32_t mode = 0;
    memcpy(&len, cmd, 4);
    memcpy(&fir_off, cmd + 4, 4);
    memcpy(&mode, cmd + 8, 4);
    AUDIO_TEST_LOG_I("mode: %d, fir_off: %d", mode, fir_off);
    cmd = cmd + 12;
    len = len - 8;
    if (len != sizeof(ANC_FF_FIR_LMS_CFG_T)) {
        app_debug_tool_set_rsp_flag(true);
        AUDIO_TEST_LOG_I("[%s] len is invalid: %d, %d", __func__, len, sizeof(ANC_FF_FIR_LMS_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: FIR CFG len is invalid: %d, %d;", len, sizeof(ANC_FF_FIR_LMS_CFG_T));
        return;
    }

    memcpy(&anc_fir_cfg, cmd, len);
    DUMP8("%2x ", &anc_fir_cfg, sizeof(anc_fir_cfg) > 36 ? 36 : sizeof(anc_fir_cfg));
    AUDIO_TEST_LOG_I("mode: %d, fir_off: %d", mode, fir_off);
    fir_tool_fir_anc_close();
    AUDIO_TEST_LOG_I("anc_fir_cfg.max_cnt:%d", anc_fir_cfg.max_cnt);
    AUDIO_TEST_LOG_I("mic_speech_detection_cfg.energy_clac_end:%d",anc_fir_cfg.event_cfg.mic_speech_detection_cfg.energy_clac_end);
    set_bth_cfg(&anc_fir_cfg);
    AUDIO_TEST_LOG_I("filt_cfg size:%d", sizeof(FIR_LMS_FILTER_CFG_T));
    if(!fir_off)
    {
        anc_switch_byspp(true);
        fir_tool_fir_anc_open(mode+1);
    }
#else
    app_debug_tool_set_rsp_flag(true);
    app_debug_tool_printf("[CMD] res: 1; Need enable VOICE_ASSIST_FF_FIR_LMS;");
#endif
}

extern void iir_tool_iir_anc_open(int32_t current_mode, void *cfg);
extern void iir_tool_iir_anc_close(void);
extern void app_voice_assist_iir_lms_set_bth_cfg(void* cfg);
extern struct_anc_cfg *get_anc_config(void);
static void audio_test_anc_adapt_iir(const char *cmd)
{
#ifdef VOICE_ASSIST_FF_IIR_LMS
    static ANC_FF_IIR_LMS_CFG_T anc_iir_cfg;
    uint32_t len = 0;
    int32_t iir_off = 0;
    int32_t mode = 0;
    memcpy(&len, cmd, 4);
    memcpy(&iir_off, cmd + 4, 4);
    memcpy(&mode, cmd + 8, 4);
    AUDIO_TEST_LOG_I("mode: %d, iir_off: %d", mode, iir_off);
    cmd = cmd + 12;
    len = len - 8;
    if (len != sizeof(ANC_FF_IIR_LMS_CFG_T)) {
        app_debug_tool_set_rsp_flag(true);
        AUDIO_TEST_LOG_I("[%s] len is invalid: %d, %d", __func__, len, sizeof(ANC_FF_IIR_LMS_CFG_T));
        app_debug_tool_printf("[CMD] res: 1; info: IIR CFG len is invalid: %d, %d;", len, sizeof(ANC_FF_IIR_LMS_CFG_T));
        return;
    }

    memcpy(&anc_iir_cfg, cmd, len);
    AUDIO_TEST_LOG_I("mode: %d, iir_off: %d", mode, iir_off);
    DUMP8("%2x ", &anc_iir_cfg, sizeof(anc_iir_cfg) > 36 ? 36 : sizeof(anc_iir_cfg));
    iir_tool_iir_anc_close();
    AUDIO_TEST_LOG_I("anc_iir_cfg.max_cnt:%d", anc_iir_cfg.iir_cfg.max_cnt);
    AUDIO_TEST_LOG_I("window_size:%d", anc_iir_cfg.event_cfg.noise_cfg.window_size);
    app_voice_assist_iir_lms_set_bth_cfg(&anc_iir_cfg);
    AUDIO_TEST_LOG_I("filt_cfg size:%d", sizeof(ANC_FF_IIR_LMS_CFG_T));
    if (!iir_off)
    {
        anc_switch_byspp(true);
        struct_anc_cfg *anccfg = get_anc_config();
        iir_tool_iir_anc_open(mode, anccfg);
    }
#else
    app_debug_tool_set_rsp_flag(true);
    app_debug_tool_printf("[CMD] res: 1; Need enable VOICE_ASSIST_FF_IIR_LMS;");
#endif
}

static void audio_test_anc_cfg(const char *cmd)
{
#ifdef ANC_APP
    uint32_t len = *((uint32_t *)cmd);
    static struct_anc_cfg anc_cfg;

    if (len != sizeof(anc_cfg)) {
        app_debug_tool_set_rsp_flag(true);
        AUDIO_TEST_LOG_I("[%s] len is invalid: %d, %d", __func__, len, sizeof(struct_anc_cfg));
        app_debug_tool_printf("[CMD] res: 1; info: ANC len is invalid: %d, %d;", len, sizeof(struct_anc_cfg));
        return;
    }

    memcpy(&anc_cfg, cmd + sizeof(uint32_t), len);

    anc_set_cfg(&anc_cfg, ANC_FEEDFORWARD, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_FEEDBACK, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_MUSICCANCLE, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_TALKTHRU, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_FEEDFORWARD1, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_FEEDFORWARD2, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_FEEDFORWARD3, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_FEEDBACK1, ANC_GAIN_NO_DELAY);
    anc_set_cfg(&anc_cfg, ANC_MUSICCANCLE1, ANC_GAIN_NO_DELAY);
#else
    TRACE(0, "[%s] Need to enable ANC_APP", __func__);
#endif
}

#define AUD_BURN_TEST (0)
#if AUD_BURN_TEST
#include "audio_cfg.h"
#include "drc.h"
#include "limiter.h"
// #include "dynamic_eq.h"
#include "iir_process.h"
extern const IIR_CFG_T audio_eq_hw_dac_iir_cfg;
extern const DrcConfig audio_drc_cfg;
extern const LimiterConfig audio_limiter_cfg;
// extern const DynamicEqConfig audio_dynamic_eq_cfg;

static void audio_test_aud_burn_test_store(const char *cmd)
{
    TRACE(0, "------store eq cfg----------, num = %d", audio_eq_hw_dac_iir_cfg.num);
    for (int i = 0; i < audio_eq_hw_dac_iir_cfg.num; i++) {
        TRACE(0, "type = %d, gain = %d, freq = %d, Q = %d, ", (uint32_t)(audio_eq_hw_dac_iir_cfg.param[0].type*10), \
                                                                                (uint32_t)(audio_eq_hw_dac_iir_cfg.param[0].gain*10), \
                                                                                (uint32_t)(audio_eq_hw_dac_iir_cfg.param[0].fc*10), \
                                                                                (uint32_t)(audio_eq_hw_dac_iir_cfg.param[0].Q*10));
    }
    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_HW_DAC_IIR_EQ, (uint8_t *)&audio_eq_hw_dac_iir_cfg);
    osDelay(1000);

    TRACE(0, "------store drc cfg----------");
    TRACE(0, "knee = %d, band_num = %d, look_ahead_time = %d, ", audio_drc_cfg.knee, \
                                                                                audio_drc_cfg.band_num, \
                                                                                audio_drc_cfg.look_ahead_time);
    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_DRC, (uint8_t *)&audio_drc_cfg);
    osDelay(1000);

    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_LIMITER, (uint8_t *)&audio_limiter_cfg);
    osDelay(1000);

/*
    TRACE(0, "------store dynamic eq cfg----------");
    TRACE(0, "switch_on = %d, debug = %d, offset = %d, gain = %d, eq_num = %d", audio_dynamic_eq_cfg.switch_on, \
                                                                                audio_dynamic_eq_cfg.debug, \
                                                                                (uint32_t)(10*audio_dynamic_eq_cfg.offset), \
                                                                                (uint16_t)(10*audio_dynamic_eq_cfg.gain), \
                                                                                audio_dynamic_eq_cfg.eq_num);
    store_audio_cfg_into_audio_section(AUDIO_PROCESS_TYPE_DYNAMIC_EQ, (uint8_t *)&audio_dynamic_eq_cfg);
    osDelay(1000);
*/
}

static void audio_test_aud_burn_test_lord(const char *cmd)
{
    IIR_CFG_T *eq_cfg = (IIR_CFG_T *)load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_HW_DAC_IIR_EQ, 0);
    TRACE(0, "------lord eq cfg----------, num = %d", eq_cfg->num);
    for (int i = 0; i < eq_cfg->num; i++) {
        TRACE(0, "type = %d, gain = %d, freq = %d, Q = %d, ", (uint32_t)(eq_cfg->param[0].type*10), \
                                                                                (uint32_t)(eq_cfg->param[0].gain*10), \
                                                                                (uint32_t)(eq_cfg->param[0].fc*10), \
                                                                                (uint32_t)(eq_cfg->param[0].Q*10));
    }

    osDelay(1000);
    DrcConfig *drc_cfg = load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_DRC, 0);
    if (drc_cfg) {
        TRACE(0, "------lord drc cfg----------");
        TRACE(0, "knee = %d, band_num = %d, look_ahead_time = %d, ", drc_cfg->knee, \
                                                                                    drc_cfg->band_num, \
                                                                                    drc_cfg->look_ahead_time);
    }

    osDelay(1000);
    load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_LIMITER, 0);
/*
    // osDelay(1000);
    // DynamicEqConfig *dy_eq = load_audio_cfg_from_audio_section(AUDIO_PROCESS_TYPE_DYNAMIC_EQ, 0);
    // TRACE(0, "------lord dynamic eq cfg----------");
    // TRACE(0, "switch_on = %d, debug = %d, offset = %d, gain = %d, eq_num = %d", dy_eq->switch_on, \
    //                                                                             dy_eq->debug, \
    //                                                                             (uint32_t)(10*dy_eq->offset), \
    //                                                                             (uint16_t)(10*dy_eq->gain), \
    //                                                                             dy_eq->eq_num);
*/
}
#endif


// ---- Streaming (subpackage STREAM mode) consumers ----
// Glue between app_trace_rx streaming events and the ANC calib 3-stage flash
// writer (app_anc_calib_start/write/finish). Each frame is written to flash by
// offset, so peak RAM is only one sector instead of the whole package.
#include "app_anc_calib_cfg.h"

typedef struct {
    const char *name;
    int (*handler)(uint8_t *buf, uint32_t len, uint32_t offset, uint32_t total_len);
} streaming_func_handler_t;

static int audio_test_burn_anc_data_stream(uint8_t *buf, uint32_t len, uint32_t offset, uint32_t total_len)
{
    int res = 0;
#ifdef ANC_CALIB_WITH_CFG
    if (offset == 0) {
        res = app_anc_calib_start(total_len);
        if (res) return res;
    }
    if (buf != NULL && len > 0) {
        res = app_anc_calib_write(offset, buf, len);
        if (res) return res;
    }
    if ((offset + len) >= total_len) {
        res = app_anc_calib_finish();
    }
#endif
    return res;
}

static const streaming_func_handler_t g_streaming_handlers[] = {
    {"burn_anc_data", audio_test_burn_anc_data_stream},
};

static const streaming_func_handler_t *g_current_streaming_handler = NULL;
static uint32_t g_streaming_offset = 0;
static int g_streaming_res = 0;
static uint32_t g_streaming_data_tgt_len = 0;

int audio_test_streaming_callback(uint8_t *buf, uint32_t len, APP_TRACE_RX_STREAM_EVENT_E event, uint32_t total_len)
{
    if (event == APP_TRACE_RX_STREAM_START) {
        uint32_t index = 0;
        char name_buf[32] = {0};
        int name_len = 0;

        while (index < len && buf[index] == ' ') index++;
        uint32_t start = index;
        while (index < len && buf[index] != ' ' && buf[index] != ':' && buf[index] != ']') {
            name_len++;
            index++;
            if (name_len >= (int)sizeof(name_buf) - 1) break;
        }
        if (name_len > 0) {
            memcpy(name_buf, buf + start, name_len);
            name_buf[name_len] = '\0';
        }

        g_current_streaming_handler = NULL;
        for (uint32_t i = 0; i < ARRAY_SIZE(g_streaming_handlers); i++) {
            if (strcmp(name_buf, g_streaming_handlers[i].name) == 0) {
                g_current_streaming_handler = &g_streaming_handlers[i];
                break;
            }
        }
        if (g_current_streaming_handler == NULL) {
            AUTO_TEST_TRACE(0, "[%s] Unknown streaming cmd: %s", __func__, name_buf);
            return 0;
        }

        g_streaming_offset = 0;
        g_streaming_res = 0;
        g_streaming_data_tgt_len = 0;

        AUTO_TEST_TRACE(0, "[%s] Start: %s, total_len=%u", __func__, name_buf, total_len);

        // Skip optional "bin" keyword between the command name and the payload.
        while (index < len && buf[index] == ' ') index++;
        if ((len - index) >= 3 && strncmp((char *)buf + index, "bin", 3) == 0) {
            index += 3;
            while (index < len && buf[index] == ' ') index++;
        }
        // read len
        if ((len - index) >= 4) {
            g_streaming_data_tgt_len =
                ((uint32_t)buf[index + 0]      ) |
                ((uint32_t)buf[index + 1] <<  8) |
                ((uint32_t)buf[index + 2] << 16) |
                ((uint32_t)buf[index + 3] << 24);

            index += 4;
        } else {
            g_streaming_data_tgt_len = 0;
            AUTO_TEST_TRACE(0, "[%s] Error! data_tgt_len=%d", __func__, g_streaming_data_tgt_len);
        }

        AUTO_TEST_TRACE(0, "[%s] stream_tgt_len=%d, index=%d", __func__, g_streaming_data_tgt_len, index);

        if (index < len && g_current_streaming_handler->handler) {
            g_streaming_res = g_current_streaming_handler->handler(buf + index, len - index, g_streaming_offset, g_streaming_data_tgt_len);
            g_streaming_offset += (len - index);
        }
    } else if (event == APP_TRACE_RX_STREAM_DATA) {
        if (g_current_streaming_handler && g_current_streaming_handler->handler && g_streaming_res == 0) {
            g_streaming_res = g_current_streaming_handler->handler(buf, len, g_streaming_offset, g_streaming_data_tgt_len);
            g_streaming_offset += len;
        }
    } else if (event == APP_TRACE_RX_STREAM_END) {
        if (g_current_streaming_handler && g_current_streaming_handler->handler) {
            if (g_streaming_res == 0) {
                g_streaming_res = g_current_streaming_handler->handler(NULL, 0, g_streaming_offset, g_streaming_data_tgt_len);
            }
            AUTO_TEST_TRACE(0, "[%s] End: %s, written=%u, data_tgt=%u, tgt_len=%u, res=%d", __func__,
                g_current_streaming_handler->name, g_streaming_offset, g_streaming_data_tgt_len, total_len, g_streaming_res);
            if (g_streaming_res == 0) {
                app_debug_tool_printf("[CMD] res: 0;");
            } else {
                app_debug_tool_printf("[CMD] res: 1; info: %s burn fail(%d);",
                    g_current_streaming_handler->name, g_streaming_res);
            }
        }
        g_current_streaming_handler = NULL;
        g_streaming_offset = 0;
    }
    return 0;
}

const audio_test_func_t audio_test_tool_func[]= {
    {"get_info",            audio_test_get_audio_info},
    {"get_frame_size",      audio_test_get_frame_size},
    {"get_audio_eq_bands",  audio_test_get_audio_eq_bands},
    {"get_psap_band_gain_Q",audio_test_get_psap_band_gain_Q},
    {"get_aud_item_ver",    audio_test_get_aud_item_ver},
    {"audio_eq_cfg",        audio_test_audio_eq_cfg},
    {"sw_iir_eq",           audio_test_sw_iir_eq},
    {"iir_channel",         audio_test_eq_iir_channel_select},
    {"dac_iir_eq",          audio_test_dac_iir_eq},
#ifdef APP_DEBUG_TOOL_TOTA
    {"get_sw_iir_eq",       audio_test_get_sw_iir_eq},
    {"get_dac_iir_eq",      audio_test_get_dac_iir_eq},
#endif
    {"dyeq",                audio_test_dynamic_eq},
    {"drc",                 audio_test_sw_drc_cfg},
    {"hw_psap_cfg",         audio_test_hw_dac_drc},
    {"limiter",             audio_test_limiter_cfg},
    {"dac_limiter",         audio_test_dac_limiter},
    {"virtual_3D",          audio_test_virtual_surround_cfg},
    {"virtualbass",         audio_test_bass_enhancer_cfg},
#ifdef AUDIO_TEST_MC_TUNING
    {"fb_stream_switch",    audio_test_fb_stream_switch},
    {"mc_stream_switch",    audio_test_mc_stream_switch},
#endif
    {"get_aud_version",     audio_test_get_aud_section_version},
#ifdef AUDIO_SECTION_ENABLE
    {"aud_burn_eq",         audio_test_burn_sw_iir_eq_cfg},// sw eq
    {"aud_burn_hw_dac_eq",  audio_test_burn_hw_dac_iir_eq_cfg},// two dac eq
    {"aud_burn_dy_eq",      audio_test_burn_dynamic_eq_cfg},
    {"aud_burn_drc",        audio_test_burn_drc_cfg},
    {"aud_burn_hw_drc",     audio_test_burn_hw_drc_cfg},
    {"aud_burn_limiter",    audio_test_burn_limiter_cfg},
    {"aud_burn_dac_limiter",audio_test_burn_hw_dac_limiter_cfg},
    {"burn_virtual_3D",     audio_test_burn_virtual_3D},
    {"burn_virtualbass",    audio_test_burn_virtualbass_cfg},
    {"burn_anc_data",       audio_test_burn_anc_cfg},
#endif
    {"anc_cfg",             audio_test_anc_cfg},
    {"anc_adapt_fir",       audio_test_anc_adapt_fir},
    {"anc_adapt_iir",       audio_test_anc_adapt_iir},
#if AUD_BURN_TEST
    {"aud_burn_store",       audio_test_aud_burn_test_store},
    {"aud_burn_lord",       audio_test_aud_burn_test_lord},
#endif
};

void audio_test_tool_get_func(const audio_test_func_t **func, uint32_t *size)
{
    *func = audio_test_tool_func;
    *size = ARRAY_SIZE(audio_test_tool_func);
}
