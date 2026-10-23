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
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(pmu_itn)
#include CHIP_SPECIFIC_HDR(reg_pmu_itn)
#include "analog.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#include "hal_aud.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "tgt_hardware.h"
#include "usbphy.h"

#define MAX_LDO_VCORE_L_VBIT_VAL            (REG_LDO_VCORE_L_VBIT_NORMAL_MASK << REG_LDO_VCORE_L_VBIT_NORMAL_SHIFT)
#define PMU_ITN_LDO_BIAS_VAL_ACT            1
#define PMU_ITN_VCORE_L_BIAS_STABLE_US      200

enum PMU_REG_T {
    PMU_REG_METAL_ID            = ITNPMU_REG(0x00),
    PMU_REG_POWER_KEY_CFG       = ITNPMU_REG(0x02),
    PMU_REG_VBG_SLEEP_CFG       = ITNPMU_REG(0x03),
    PMU_REG_VCORE_L_VOLT        = ITNPMU_REG(0x04),
    PMU_REG_VCORE_L_VOLT_RC     = ITNPMU_REG(0x05),
    PMU_REG_VCORE_L_CFG         = ITNPMU_REG(0x06),
    PMU_REG_VCORE_L_PP_CFG      = ITNPMU_REG(0x08),
    PMU_REG_ITF_RESET           = ITNPMU_REG(0x0D),
    PMU_REG_VCORE_L_BYPASS      = ITNPMU_REG(0x10),
    PMU_REG_BIAS_CFG            = ITNPMU_REG(0x12),
    PMU_REG_BG_REFRESH_CFG      = ITNPMU_REG(0x14),
};

enum PMU_MODULE_T {
    PMU_CORE_L,
};

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
static bool itn_vcore_l_need_ramp;

#ifdef PMU_LDO_VCORE_CALIB
union LDO_DIG_COMP_T {
    struct LDO_DIG_COMP_FIELD_T {
        uint16_t dig_l_v: 6;     //vcore0p6: bit[5:0]: 0 ~ 63
        uint16_t dig_l_f: 1;     //bit[6]  : 1: negative, 0: positive
        uint16_t valid:   1;     //bit[7]  : calib valid
        uint16_t reserved:8;     //reserved: [15:8]
    } f;
    uint16_t v;
};

extern unsigned short pmu_reg_val_add(unsigned short val, int delta, unsigned short max);

static int8_t pmu_ldo_dig_l_comp = 0;

void pmu_itn_get_ldo_dig_calib_value(void)
{
    union LDO_DIG_COMP_T lg;

    pmu_get_efuse(PMU_EFUSE_PAGE_LDO_CALIB_NEW, &lg.v);
    if (lg.f.valid) {
        if (lg.f.dig_l_f) {
            pmu_ldo_dig_l_comp = -(int8_t)(lg.f.dig_l_v);
        } else {
            pmu_ldo_dig_l_comp =  (int8_t)(lg.f.dig_l_v);
        }
    } else {
        pmu_get_efuse(PMU_EFUSE_PAGE_LDO_CALIB, &lg.v);
        if (lg.f.valid) {
            if (lg.f.dig_l_f) {
                pmu_ldo_dig_l_comp = -(int8_t)(lg.f.dig_l_v);
            } else {
                pmu_ldo_dig_l_comp =  (int8_t)(lg.f.dig_l_v);
            }
        }
    }
}
#endif
#endif

void BOOT_TEXT_FLASH_LOC pmu_itn_init(void)
{
#ifndef PMU_ALREADY_INIT
    // Reset PMU (to recover from a possible insane state, e.g., ESD reset)
    pmu_write(PMU_REG_METAL_ID, 0xCAFE);
    pmu_write(PMU_REG_METAL_ID, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));
#endif

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
    uint16_t val;

    // Disable vcore-l oscp func
    pmu_read(PMU_REG_VCORE_L_PP_CFG, &val);
    val &= ~REG_VCORE_L_OSCP_FUNC_EN;
    pmu_write(PMU_REG_VCORE_L_PP_CFG, val);

    pmu_read(PMU_REG_VBG_SLEEP_CFG, &val);
    val |= BG_BIAS_EN_REG | BG_CORE_EN_REG | BG_BIAS_EN_DR | BG_CORE_EN_DR;
    pmu_write(PMU_REG_VBG_SLEEP_CFG, val);
    // Split VCORE in pmu_open() so we can rm delay.
    //hal_sys_timer_delay_us(PMU_BIG_BG_STABLE_TIME_US);

#ifndef NO_SLEEP
    val |= SLEEP_ALLOW | RC_ALLOW;
    pmu_write(PMU_REG_VBG_SLEEP_CFG, val);
#endif

    pmu_read(PMU_REG_BG_REFRESH_CFG, &val);
    val = (val & ~(SLEEP_AUTO_REFRESH_MSK | BG_REFRESH_EN_REG)) | BG_REFRESH_EN_DR;
    pmu_write(PMU_REG_BG_REFRESH_CFG, val);
#endif

    return;
}

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
static void pmu_module_set_volt(unsigned char module, unsigned short sleep_v,unsigned short normal_v)
{
    unsigned short val, rc_v;
    static bool inited = false;

    if (module != PMU_CORE_L) {
        return;
    }

#ifdef PMU_VCORE_RC_MODE_FIXED
    rc_v = RC_FIXED_ITN_DIG_L_VOLT;
#else
    rc_v = normal_v;
#endif

    if (rc_v < PMU_ITN_VDIG_0_6V) {
        rc_v = PMU_ITN_VDIG_0_6V;
    }

#ifdef PMU_LDO_VCORE_CALIB
    normal_v = pmu_reg_val_add(normal_v, pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
    sleep_v = pmu_reg_val_add(sleep_v, pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
    rc_v = pmu_reg_val_add(rc_v, pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
#endif

    pmu_read(PMU_REG_VCORE_L_VOLT, &val);
    val = SET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_NORMAL, normal_v);
    val = SET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_DSLEEP, sleep_v);
    pmu_write(PMU_REG_VCORE_L_VOLT, val);

    if (!inited) {
        pmu_read(PMU_REG_VCORE_L_VOLT_RC, &val);
        val = SET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_RC, rc_v);
        pmu_write(PMU_REG_VCORE_L_VOLT_RC, val);
    }

#ifdef PMU_VCORE_RC_MODE_FIXED
    inited = true;
#endif

    if (!pmu_get_dcdc_ramp_enable_status()) {
        if (normal_v > sleep_v || rc_v > sleep_v) {
            itn_vcore_l_need_ramp = true;
        } else {
            itn_vcore_l_need_ramp = false;
        }
    }
}

static int pmu_module_get_volt(unsigned char module, unsigned short *sleep_vp,unsigned short *normal_vp)
{
    unsigned short val;

    if (module == PMU_CORE_L) {
        pmu_read(PMU_REG_VCORE_L_VOLT, &val);
        if (normal_vp) {
            *normal_vp = GET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_NORMAL);
        }
        if (sleep_vp) {
            *sleep_vp = GET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_DSLEEP);
        }
#ifdef PMU_LDO_VCORE_CALIB
        *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
        *sleep_vp = pmu_reg_val_add(*sleep_vp, -pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
#endif
    } else {
        *normal_vp = 0;
        *sleep_vp = 0;
    }

    return 0;
}

static void POSSIBLY_UNUSED pmu_module_ramp_volt(unsigned char module, unsigned short sleep_v, unsigned short normal_v)
{
    uint16_t old_normal_v;
    uint16_t old_sleep_v;

    if (module == PMU_CORE_L) {
        pmu_module_get_volt(module, &old_sleep_v, &old_normal_v);

        if (old_normal_v < normal_v) {
            while (old_normal_v++ < normal_v) {
                pmu_module_set_volt(module, sleep_v, old_normal_v);
            }
        } else if (old_normal_v != normal_v || old_sleep_v != sleep_v) {
            pmu_module_set_volt(module, sleep_v, normal_v);
        }
    }
}

void pmu_itn_vcore_l_get_volt(unsigned short *normal, unsigned short *sleep)
{
    pmu_module_get_volt(PMU_CORE_L, sleep, normal);
}

void pmu_itn_vcore_l_set_volt(unsigned short normal, unsigned short sleep)
{
    pmu_module_set_volt(PMU_CORE_L, sleep, normal);
}

void pmu_itn_vcore_l_ramp_volt(unsigned short normal, unsigned short sleep)
{
    pmu_module_ramp_volt(PMU_CORE_L, sleep, normal);
}

int8_t pmu_itn_vcore_l_get_volt_comp(void)
{
#ifdef PMU_LDO_VCORE_CALIB
    return pmu_ldo_dig_l_comp;
#else
    return 0;
#endif
}

void pmu_itn_vcore_l_ramp_enable(bool enable)
{
    if (itn_vcore_l_need_ramp) {
        unsigned short val;

        pmu_read(PMU_REG_VCORE_L_CFG, &val);
        if (enable) {
            val |= REG_VCORE_L_RAMP_EN;
        } else {
            val &= ~REG_VCORE_L_RAMP_EN;
        }
        pmu_write(PMU_REG_VCORE_L_CFG, val);
    }
}

void pmu_itn_vcore_l_enable(void)
{
    unsigned short val;

    pmu_read(PMU_REG_VCORE_L_CFG, &val);
    val |= REG_PU_LDO_VCORE_L_DR | REG_PU_LDO_VCORE_L | REG_PU_LDO_VCORE_L_DSLEEP;
    if (pmu_get_dcdc_ramp_enable_status()) {
        val |= REG_VCORE_L_RAMP_EN;
        val = SET_BITFIELD(val, REG_VCORE_L_RAMP_STEP, 0x8);
    } else {
        val &= ~REG_VCORE_L_RAMP_EN;
    }
    pmu_write(PMU_REG_VCORE_L_CFG, val);
}
#endif

void pmu_itn_vcore_l_bypass_enable(bool en)
{
    unsigned short val;

    pmu_read(PMU_REG_VCORE_L_BYPASS, &val);
    val |= REG_LDO_VCORE_L_BYPASS_DR;
    if (en) {
        val |= REG_LDO_VCORE_L_BYPASS;
    } else {
        val &= ~REG_LDO_VCORE_L_BYPASS;
    }
    pmu_write(PMU_REG_VCORE_L_BYPASS, val);
#ifdef PMU_ITN_DIG_L_ON
    unsigned short val_bias;

    // Use default bias value setup VCORE-L and ramp down bias after setup.
    if (!en) {
        hal_sys_timer_delay_us(PMU_ITN_VCORE_L_BIAS_STABLE_US);
        pmu_read(PMU_REG_BIAS_CFG, &val);
        val_bias = GET_BITFIELD(val, REG_LDO_BIAS_VBIT_NORMAL);

        while (val_bias-- > PMU_ITN_LDO_BIAS_VAL_ACT) {
            val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_NORMAL, val_bias);
            val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_RC, PMU_ITN_LDO_BIAS_VAL_ACT);
            val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_DSLEEP, PMU_ITN_LDO_BIAS_VAL_ACT);
            pmu_write(PMU_REG_BIAS_CFG, val);
        }
        hal_sys_timer_delay_us(PMU_ITN_VCORE_L_BIAS_STABLE_US);
    }
#endif
}

BOOT_TEXT_FLASH_LOC
void pmu_itn_reset_psram_itf(int set)
{
    uint16_t val;

    pmu_read(PMU_REG_ITF_RESET, &val);
    if (set) {
        val = (val & ~REG_RESETN_PSRAM) | RESETN_PSRAM_DR;
    } else {
        val = (val & ~RESETN_PSRAM_DR) | REG_RESETN_PSRAM;
    }
    pmu_write(PMU_REG_ITF_RESET, val);
}

BOOT_TEXT_FLASH_LOC
void pmu_itn_reset_usb_itf(int set)
{
    uint16_t val;

    pmu_read(PMU_REG_ITF_RESET, &val);
    if (set) {
        val = (val & ~REG_RESETN_USB) | RESETN_USB_DR;
    } else {
        val = (val & ~RESETN_USB_DR) | REG_RESETN_USB;
    }
    pmu_write(PMU_REG_ITF_RESET, val);
}
