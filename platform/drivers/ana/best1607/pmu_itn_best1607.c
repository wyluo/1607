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
#define PMU_LDO_PU_STABLE_TIME_US           1800
#define PMU_ITN_VCORE_L_BIAS_STABLE_US      200
#define PMU_BIG_BG_STABLE_TIME_US           200

enum PMU_REG_T {
    PMU_REG_METAL_ID            = ITNPMU_REG(0x00),
    PMU_REG_VBG_SLEEP_CFG       = ITNPMU_REG(0x03),
    PMU_REG_ITF_RESET           = ITNPMU_REG(0x06),
    PMU_REG_BIAS_CFG            = ITNPMU_REG(0x08),
    PMU_REG_BIAS_CFG_09         = ITNPMU_REG(0x09),
    PMU_REG_FAST_RAMP_CFG       = ITNPMU_REG(0x0F),
    PMU_REG_VCORE_L_VOLT        = ITNPMU_REG(0x10),
    PMU_REG_VCORE_L_CFG         = ITNPMU_REG(0x11),
    PMU_REG_VCORE_L_RES_CFG     = ITNPMU_REG(0x12),
    PMU_REG_VCORE_L_PP_CFG      = ITNPMU_REG(0x13),
    PMU_REG_VCORE_L_BYPASS      = ITNPMU_REG(0x17),
};

enum PMU_ITN_MODULE_T {
    PMU_CORE_L,
};

static BOOT_BSS_LOC uint8_t bandgap_user_map;

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
#ifdef PMU_LDO_VCORE_CALIB
union LDO_DIG_COMP_T {
    struct LDO_DIG_COMP_FIELD_T {
        uint16_t dig_l_v: 6;     //vcore0p6: bit[5:0]: 0 ~ 63
        uint16_t dig_l_f: 1;     //bit[6]  : 1: negative, 0: positive
    } f;
    uint16_t v;
};

extern unsigned short pmu_reg_val_add(unsigned short val, int delta, unsigned short max);

static int8_t pmu_ldo_dig_l_comp = 0;

void pmu_itn_get_ldo_dig_calib_value(void)
{
    union LDO_DIG_COMP_T lg;

    pmu_get_efuse(PMU_EFUSE_PAGE_A, &lg.v);
    if (lg.f.dig_l_f) {
        pmu_ldo_dig_l_comp = -(int8_t)(lg.f.dig_l_v);
    } else {
        pmu_ldo_dig_l_comp =  (int8_t)(lg.f.dig_l_v);
    }
}
#endif
#endif

void BOOT_TEXT_FLASH_LOC pmu_itn_init(void)
{
    uint16_t POSSIBLY_UNUSED val;

#ifdef PMU_ALREADY_INIT
    pmu_read(PMU_REG_ITNPMU_17, &val);
    val |= ITNPMU_REG_LDO_VCORE_L_BYPASS_DR | ITNPMU_REG_LDO_VCORE_L_BYPASS;
    pmu_write(PMU_REG_ITNPMU_17, val);
    hal_sys_timer_delay(MS_TO_TICKS(1));
#else
    // Reset PMU (to recover from a possible insane state, e.g., ESD reset)
    pmu_write(PMU_REG_METAL_ID, 0xCAFE);
    pmu_write(PMU_REG_METAL_ID, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));
#endif

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
    // Disable vcore-l oscp func
    pmu_read(PMU_REG_VCORE_L_PP_CFG, &val);
    val &= ~REG_VCORE_L_OSCP_FUNC_EN;
    pmu_write(PMU_REG_VCORE_L_PP_CFG, val);

    pmu_itn_bandgap_enable(PMU_ITN_BG_USER_VCORE_L, true);
    // Split VCORE in pmu_open() so we can rm delay.
    // hal_sys_timer_delay_us(PMU_BIG_BG_STABLE_TIME_US);
#endif

    return;
}

void pmu_itn_sleep_en(unsigned char sleep_en)
{
    unsigned short val;

    pmu_read(PMU_REG_VBG_SLEEP_CFG, &val);
    if (sleep_en) {
        val |= SLEEP_ALLOW | RC_ALLOW;
    } else {
        val &= ~(SLEEP_ALLOW | RC_ALLOW);
    }
    pmu_write(PMU_REG_VBG_SLEEP_CFG, val);
}

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
static void pmu_module_set_volt(unsigned char module, unsigned short sleep_v,unsigned short normal_v)
{
    unsigned short val, rc_v;

    if (module != PMU_CORE_L) {
        return;
    }

#ifdef PMU_VCORE_RC_MODE_FIXED
    rc_v = RC_FIXED_ITN_DIG_L_VOLT;
#else
    rc_v = normal_v;
#endif

#ifdef PMU_LDO_VCORE_CALIB
    normal_v = pmu_reg_val_add(normal_v, pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
    sleep_v = pmu_reg_val_add(sleep_v, pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
    rc_v = pmu_reg_val_add(rc_v, pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
#endif

    pmu_read(PMU_REG_VCORE_L_VOLT, &val);
    val = SET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_NORMAL, normal_v);
    val = SET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_DSLEEP, sleep_v);
    pmu_write(PMU_REG_VCORE_L_VOLT, val);

#ifdef RC_CLK_ENABLE
    static bool inited = false;

    if (!inited) {
        pmu_read(PMU_REG_VCORE_L_CFG, &val);
        val = SET_BITFIELD(val, REG_LDO_VCORE_L_VBIT_RC, rc_v);
        pmu_write(PMU_REG_VCORE_L_CFG, val);
    }
#ifdef PMU_VCORE_RC_MODE_FIXED
    inited = true;
#endif
#endif

    pmu_read(PMU_REG_VCORE_L_RES_CFG, &val);
    val |= REG_LDO_VCORE_L1_VBIT_LOAD;
    pmu_write(PMU_REG_VCORE_L_RES_CFG, val);

#ifndef DCDC_VOLT_HW_RAMP_ONLY
    if (normal_v > sleep_v || rc_v > sleep_v) {
        pmu_vcore_l_ramp_map_ctrl(true);
    } else {
        pmu_vcore_l_ramp_map_ctrl(false);
    }
#endif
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

void pmu_itn_sleep(void)
{
    unsigned short val;

    pmu_read(PMU_REG_VCORE_L_RES_CFG, &val);
    val &= ~REG_LDO_VCORE_L1_RES_SEL_DR;
    pmu_write(PMU_REG_VCORE_L_RES_CFG, val);
}

void pmu_itn_wakeup(void)
{
    unsigned short val;

    pmu_read(PMU_REG_VCORE_L_RES_CFG, &val);
    val |= REG_LDO_VCORE_L1_RES_SEL_DR;
    pmu_write(PMU_REG_VCORE_L_RES_CFG, val);
}

void pmu_itn_vcore_l_enable(void)
{
    unsigned short val;

    pmu_read(PMU_REG_BIAS_CFG_09, &val);
    val |= REG_LDO_BIAS_RES_SEL_DR;
    pmu_write(PMU_REG_BIAS_CFG_09, val);

    pmu_read(PMU_REG_VCORE_L_RES_CFG, &val);
    val |= REG_LDO_VCORE_L1_RES_SEL_DR;
    pmu_write(PMU_REG_VCORE_L_RES_CFG, val);

    pmu_read(PMU_REG_BIAS_CFG, &val);
    val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_NORMAL, 0x7);
    val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_RC, 0x7);
    val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_DSLEEP, 0x1);
    pmu_write(PMU_REG_BIAS_CFG, val);

    pmu_read(PMU_REG_VCORE_L_CFG, &val);
    val |= REG_PU_LDO_VCORE_L_DR | REG_PU_LDO_VCORE_L | REG_PU_LDO_VCORE_L_DSLEEP;
    val = SET_BITFIELD(val, REG_VCORE_L_RAMP_STEP, 0x2);
    pmu_write(PMU_REG_VCORE_L_CFG, val);
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
}

#ifdef RC_FAST_WAKEUP
void pmu_itn_fast_wakeup_enable(void)
{
    uint16_t val;

    pmu_read(PMU_REG_FAST_RAMP_CFG, &val);
    val |= REG_RAMP_MODE_SEL;
    val = SET_BITFIELD(val, REG_2M_RAMP_GATE_MSK, 0x3);
    pmu_write(PMU_REG_FAST_RAMP_CFG, val);
}
#endif
#endif

void pmu_itn_vcore_l_bypass_enable(bool en)
{
    unsigned short val, val_bias;

    pmu_read(PMU_REG_VCORE_L_BYPASS, &val);
    val |= REG_LDO_VCORE_L_BYPASS_DR;
    if (en) {
        val |= REG_LDO_VCORE_L_BYPASS;
    } else {
        val &= ~REG_LDO_VCORE_L_BYPASS;
    }
    pmu_write(PMU_REG_VCORE_L_BYPASS, val);

    if (!en) {
        // Wait Vcore-l startup
        hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);

        pmu_read(PMU_REG_BIAS_CFG, &val);
        val_bias = GET_BITFIELD(val, REG_LDO_BIAS_VBIT_NORMAL);
        // Ramp down bias
        while (val_bias-- > 1) {
            val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_NORMAL, val_bias);
            val = SET_BITFIELD(val, REG_LDO_BIAS_VBIT_RC, val_bias);
            pmu_write(PMU_REG_BIAS_CFG, val);
        }
        hal_sys_timer_delay_us(PMU_ITN_VCORE_L_BIAS_STABLE_US);

        pmu_read(PMU_REG_BIAS_CFG_09, &val);
        val = (val & ~REG_LDO_BIAS_RES_SEL_DR) | REG_BIAS_RAMP_EN | REG_LDO_BIAS_VBIT_LOAD;
        pmu_write(PMU_REG_BIAS_CFG_09, val);
    }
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

BOOT_TEXT_FLASH_LOC
void pmu_itn_bandgap_enable(enum PMU_ITN_BG_USER_T user, int enable)
{
    uint16_t val;

    if (enable) {
        if (bandgap_user_map == 0) {
            pmu_read(PMU_REG_VBG_SLEEP_CFG, &val);
            val |= BG_CORE_EN_REG | BG_CORE_EN_DR;
            pmu_write(PMU_REG_VBG_SLEEP_CFG, val);
            if (user != PMU_ITN_BG_USER_VCORE_L) {
                hal_sys_timer_delay_us(PMU_BIG_BG_STABLE_TIME_US);
            }
        }
        bandgap_user_map |= (1 << user);
    } else {
        bandgap_user_map &= ~(1 << user);
        if (bandgap_user_map == 0) {
            pmu_read(PMU_REG_VBG_SLEEP_CFG, &val);
            val &= ~(BG_CORE_EN_REG | BG_CORE_EN_DR);
            pmu_write(PMU_REG_VBG_SLEEP_CFG, val);
        }
    }
}
