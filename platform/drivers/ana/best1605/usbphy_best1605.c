/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "usbphy.h"
#include "cmsis_nvic.h"
#include "hal_cmu.h"
#include "hal_psc.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_location.h"
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(reg_usbphy)

static uint8_t BOOT_BSS_LOC usb_clock_map;

void BOOT_TEXT_FLASH_LOC usbphy_clock_enable(enum USB_CLOCK_USER_T user)
{
    uint32_t lock;

    lock = int_lock();
    if (usb_clock_map == 0) {
        uint16_t val;

        usbphy_read(0x0D, &val);
        val |= CFG_CKOSC_EN;
        usbphy_write(0x0D, val);
    }
    usb_clock_map |= user;
    int_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC usbphy_clock_disable(enum USB_CLOCK_USER_T user)
{
    uint32_t lock;

    lock = int_lock();
    if (usb_clock_map == user) {
        uint16_t val;

        usbphy_read(0x0D, &val);
        val &= ~CFG_CKOSC_EN;
        usbphy_write(0x0D, val);
    }
    usb_clock_map &= ~user;
    int_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void usbpll_freq_pll_config(uint32_t freq)
{
    uint64_t pll_cfg_val;
    uint32_t crystal;
    uint16_t v[3];
    uint16_t cntnum;
    uint16_t val;

    crystal = hal_cmu_get_crystal_freq();

    pll_cfg_val = ((uint64_t)freq * (1 << 25) + crystal / 2) / crystal;

    v[0] = pll_cfg_val & 0xFFFF;
    v[1] = (pll_cfg_val >> 16) & 0xFFFF;
    v[2] = (pll_cfg_val >> 32) & 0xFFFF;

    /* freqword config */
    usbphy_write(USBPHY_REG_88, v[0]);
    usbphy_write(USBPHY_REG_89, v[1]);
    usbphy_read(USBPHY_REG_8A, &val);
    if (v[2]) {
        val |= REG_USBPLL_SDM_FREQWORD_32;
    } else {
        val &= ~REG_USBPLL_SDM_FREQWORD_32;
    }
    usbphy_write(USBPHY_REG_8A, val);

    /* 240m cntnum config */
    cntnum = (uint16_t)((uint64_t)freq * 50 / 4 / crystal);
    usbphy_read(USBPHY_REG_90, &val);
    val = SET_BITFIELD(val, REG_USBPLL_240M_CNTNUM, cntnum);
    usbphy_write(USBPHY_REG_90, val);

    /* freqword enable */
    usbphy_read(USBPHY_REG_87, &val);
    val |= REG_USBPLL_SDM_FREQWORD_EN;
    usbphy_write(USBPHY_REG_87, val);
}

BOOT_TEXT_FLASH_LOC
uint32_t usbpll_init(void)
{
    uint32_t ret;
    uint16_t val;
    uint16_t capbank;

    ret = 0xFF;

    usbpll_freq_pll_config(USBPLL_MHZ * 1000 * 1000);

    usbphy_clock_enable(USB_CLOCK_USER_USBPLL);

    // USBPLL cfg
    usbphy_read(USBPHY_REG_96, &val);
    val = SET_BITFIELD(val, REG_USBPLL_DIV_SWRC, 0x2);
    usbphy_write(USBPHY_REG_96, val);

    usbphy_read(USBPHY_REG_8B, &val);
    val = SET_BITFIELD(val, REG_USBPLL_WAIT_T1_VALUE, 0x14);
    usbphy_write(USBPHY_REG_8B, val);

    usbphy_read(USBPHY_REG_93, &val);
    val = SET_BITFIELD(val, REG_USBPLL_LDO_VRES, 0x4);
    usbphy_write(USBPHY_REG_93, val);

    usbphy_read(USBPHY_REG_95, &val);
    val |= REG_USBPLL_LPF_BYPAS_NOTCH;
    usbphy_write(USBPHY_REG_95, val);

    // Manual pu UBSPLL and force capbak
    // USBPLL calib use digclk as reference clock
    // Reg_usbpll_pstdiv_sel_digclk should be 0 before calib
    // Reg_usbpll_pstdiv_sel_digclk (0: div=4; 1: div=2)
    usbphy_read(USBPHY_REG_9A, &val);
    val &= ~REG_USBPLL_PSTDIV_SEL_DIGCLK;
    usbphy_write(USBPHY_REG_9A, val);

    for (int i = 0; i < 3; i++) {
        hal_cmu_boot_pu_usbpll_enable();
        // HAL_CMU_PLL_LOCKED_TIMEOUT_US
        hal_sys_timer_delay_us(200);

        usbphy_read(USBPHY_REG_71, &val);
        ret = ((val & (REG_USBPLL_LOCK | REG_USBPLL_LOCK_BREAK | REG_ITN_USBPLL_VCO_CAPBANK_DONE)) >> 10);
        if (ret != 0x5 && i < 3) {
            capbank = GET_BITFIELD(val, REG_DIG_USBPLL_VCO_IRES);
            continue;
        }

        hal_cmu_boot_pu_usbpll_disable();

        ret = 0;
        capbank = GET_BITFIELD(val, REG_DIG_USBPLL_VCO_IRES);
        break;
    }

    usbphy_read(USBPHY_REG_85, &val);
    val = SET_BITFIELD(val, REG_BT_VCO_CAPBANK, capbank);
    val |= REG_BT_VCO_CAPBANK_DR;
    usbphy_write(USBPHY_REG_85, val);

#if (USBPLL_SYS_DIV == 2)
    usbphy_read(USBPHY_REG_9A, &val);
    val |= REG_USBPLL_PSTDIV_SEL_DIGCLK;
    usbphy_write(USBPHY_REG_9A, val);
#endif

    return ret;
}

void usbpll_exit(void)
{
    usbphy_clock_disable(USB_CLOCK_USER_USBPLL);

    hal_psc_storage_disable(HAL_PSC_STORAGE_MOD_USBPLL);
}

//#define USBPHY_SERIAL_ITF

void usbphy_ldo_config(int enable)
{
    uint16_t val;

    if (enable) {
        usbphy_read(0x11, &val);
        val &= ~(CFG_USB_3P3_PU_REG | CFG_USB_1P3_PU_REG | CFG_USB_LDO_PU_REG | CFG_USB_FS_1P3_PU | CFG_USB_LDO_PRECHARGE_REG);
        val &= ~(CFG_USB_3P3_PU_DR | CFG_USB_1P3_PU_DR | CFG_USB_LDO_PU_DR | CFG_USB_FS_1P3_PU_DR | CFG_USB_LDO_PRECHARGE_DR);
        val |= CFG_USB_LDO_PU;
        usbphy_write(0x11, val);

        usbphy_read(0x10, &val);
        val |= DIG_USB_1P8_PU_FS;
#ifdef USB_HIGH_SPEED
        val |= DIG_USB_1P8_PU_HS;
#endif
        usbphy_write(0x10, val);

        hal_sys_timer_delay(MS_TO_TICKS(3));

#ifdef USB_HIGH_SPEED
        // Enable ckosc
        usbphy_clock_enable(USB_CLOCK_USER_USB);
#endif
    } else {
#ifdef USB_HIGH_SPEED
        usbphy_clock_disable(USB_CLOCK_USER_USB);
#endif

        usbphy_read(0x11, &val);
        //USB close
        usbphy_write(0x11, 0x207A);

        /* 2G 20M LP CFG USB Vbat */
        usbphy_read(0x13, &val);
        val |= CFG_FS_EN_RFS_DR;
        usbphy_write(0x13, val);

        usbphy_read(0x10, &val);
        val &= ~(DIG_USB_1P8_PU_FS | DIG_USB_1P8_PU_HS);
        usbphy_write(0x10, val);
    }
}

void usbphy_open(void)
{
    unsigned short val_01, val;

    usbphy_read(0x14, &val);
    val = SET_BITFIELD(val, CFG_USB_IBIAS_SEL, 0x6);
    val = SET_BITFIELD(val, CFG_USB_RES, 0x7);
    usbphy_write(0x14, val);

#ifdef USB_HIGH_SPEED
    usbphy_read(0x01, &val_01);
    val_01 &= ~((1 << 0) | (1 << 11));
    usbphy_write(0x01, val_01);
    val_01 |= (1 << 1) | (1 << 2) | (1 << 3) | (1 << 13);
#ifdef USBPHY_SERIAL_ITF
    // cdr_clk polariy=1
    val_01 |= (1 << 4);
#else
    // cdr_clk polariy=0
    val_01 &= ~(1 << 4);
#endif
    usbphy_write(0x01, val_01);

    usbphy_read(0x02, &val);
    val = (val & ~(0x1F << 10)) | (0xC << 10);
    usbphy_write(0x02, val);

    usbphy_read(0x05, &val);
    val |= (1 << 8);
    usbphy_write(0x05, val);

#ifdef USBPHY_SERIAL_ITF
    usbphy_write(0x06, 0x6EE9);
#else
    usbphy_write(0x06, 0xEEEC);
#endif

    usbphy_write(0x07, 0xA912);

    usbphy_write(0x08, 0x13C2);

    usbphy_read(0x09, &val);
    usbphy_write(0x09, val);

    // off fstxen
    usbphy_read(0x0A, &val);
    val |= (1 << 9);
    usbphy_write(0x0A, val);

#ifdef USBPHY_SERIAL_ITF
    usbphy_write(0x0D, 0x2B3E);
#else
    usbphy_write(0x0D, 0x2E3E);
#endif

    // Disable force clocks, and disable hs son signal
    usbphy_write(0x22, 0x031F);

    usbphy_read(0x16, &val);
    val |= USB_FS_RCV_PU | USB_CK60M_EN | USB_CK480M_EN | USB_CKIN4_EN | USB_HS_TX_PU;
    usbphy_write(0x16, val);

    // Ignore all UTMI errors
    usbphy_write(0x12, 0x0003);

    hal_sys_timer_delay(MS_TO_TICKS(1));

    val_01 |= (1 << 0);
    usbphy_write(0x01, val_01);

#ifdef USB_LOOPBACK_TEST
// one time test: Check 0x21 bits: rb_bist_done, rb_bist_fail
// continous test: Check 0x20 upper 8 bits: 0xA5 -- passed (default tx pattern), otherValue -- failed
#define CONTINUOUS_TEST         1
// ana phy loop (including dig phy)
// dig phy loop
#define DIG_PHY_LOOP            0

    usbphy_read(0x0A, &val);
    val |= (1 << 3) | (1 << 4) | (1 << 6);
    usbphy_write(0x0A, val);
    usbphy_read(0x0B, &val);
    val &= ~((1 << 3) | (1 << 4) | (3 << 6));
    usbphy_write(0x0B, val);
    usbphy_read(0x06, &val);
    usbphy_write(0x06, val);

    usbphy_read(0x0D, &val);
    val |= (1 << 5) | (1 << 7);
    usbphy_write(0x0D, val);
    usbphy_read(0x1A, &val);
    val |= (1 << 0);
#if (CONTINUOUS_TEST)
    val |= (1 << 10);
#endif
    usbphy_write(0x1A, val);

    hal_sys_timer_delay(MS_TO_TICKS(1));

    // Enable force clocks
    usbphy_read(0x22, &val);
    val |= (1 << 4) | (1 << 5) | (1 << 6);
#if (DIG_PHY_LOOP)
    val |= (1 << 10);
#endif
    usbphy_write(0x22, val);

    usbphy_read(0x09, &val);
    val |= (1 << 15);
    usbphy_write(0x09, val);
#endif

#else // !USB_HIGH_SPEED

    usbphy_read(0x01, &val_01);
    val_01 &= ~(1 << 0);
    usbphy_write(0x01, val_01);
    val_01 |= (1 << 3);
    usbphy_write(0x01, val_01);

#ifdef USB_USE_USBPLL
    val_01 |= (1 << 2) | (1 << 12);
    usbphy_write(0x01, val_01);

    usbphy_read(0x33, &val);
    val |= (1 << 0);
    usbphy_write(0x33, val);
#endif

    val = 0;
    usbphy_write(0x06, val);

    usbphy_read(0x07, &val);
    usbphy_write(0x07, val);

    val = 0;
    usbphy_write(0x08, val);

    val = 0;
    usbphy_write(0x09, val);

    usbphy_read(0x0A, &val);
    val &= ~(1 << 9);
    usbphy_write(0x0A, val);

    val_01 |= (1 << 0);
    usbphy_write(0x01, val_01);

#endif // USB_HIGH_SPEED

    /* 2G 20M LP CFG USB Vbat */
    usbphy_read(0x13, &val);
    val &= ~(CFG_FS_EN_RFS_DR | CFG_FS_EN_R15K_DR);
    val = SET_BITFIELD(val, CFG_USB_ISEL_SQH, 0xA);
    usbphy_write(0x13, val);

    usbphy_read(0x08, &val);
    val &= ~CFG_FS_EN_R15K;
    usbphy_write(0x08, val);
}

void usbphy_close(void)
{
    uint16_t val;

    /* 2G 20M LP CFG USB Vbat */
    usbphy_read(0x13, &val);
    val |= CFG_FS_EN_RFS_DR;
    usbphy_write(0x13, val);
}

void usbphy_sleep(void)
{
    uint16_t val;

    usbphy_read(0x01, &val);
#ifdef USB_HIGH_SPEED
    val &= ~((1 << 1) | (1 << 2) | (1 << 3));
#elif defined(USB_USE_USBPLL)
    val &= ~((1 << 2) | (1 << 3));
#else
    val &= ~(1 << 3);
#endif
    usbphy_write(0x01, val);

#ifdef USB_HIGH_SPEED
    usbphy_read(0x0D, &val);
    val &= ~(1 << 5);
    usbphy_write(0x0D, val);
#endif

    usbphy_read(0x08, &val);
    val |= (CFG_FS_TX_ON | CFG_FS_EN_RFS);
    usbphy_write(0x08, val);

    usbphy_read(0x11, &val);
    val |= (CFG_USB_FS_1P3_PU_DR | CFG_USB_FS_1P3_PU);
    val &= ~ CFG_USB_LDO_PU;
    usbphy_write(0x11, val);
}

void usbphy_wakeup(void)
{
    uint16_t val;

#ifdef USB_HIGH_SPEED
    usbphy_read(0x0D, &val);
    val |= (1 << 5);
    usbphy_write(0x0D, val);
#endif

    usbphy_read(0x01, &val);
#ifdef USB_HIGH_SPEED
    val |= (1 << 1) | (1 << 2) | (1 << 3);
#elif defined(USB_USE_USBPLL)
    val |= (1 << 2) | (1 << 3);
#else
    val |= (1 << 3);
#endif
    usbphy_write(0x01, val);

    usbphy_read(0x08, &val);
    val &= ~ (CFG_FS_TX_ON | CFG_FS_EN_RFS);
    usbphy_write(0x08, val);

    usbphy_read(0x11, &val);
    val &= ~(CFG_USB_FS_1P3_PU_DR | CFG_USB_FS_1P3_PU);
    val |= CFG_USB_LDO_PU;
    usbphy_write(0x11, val);
}

void usbphy_hs_host_mode_enable(void)
{
#ifdef USB_HIGH_SPEED
    unsigned short val;

    //set cfg_linestate_ctl and cfg_en_hstsof
    usbphy_read(0x04, &val);
    val |= (1 << 7) | (1 << 0);
    usbphy_write(0x04, val);

    //set cfg_discon_det_en
    usbphy_read(0x08, &val);
    val |= (1 << 9);
    usbphy_write(0x08, val);

    //set cfg_dr_fstxen
    usbphy_read(0x0a, &val);
    val |= (1 << 9);
    usbphy_write(0x0a, val);

    usbphy_write(0x12, 0x0007);
#endif
}

void usbphy_hs_host_disconn_clear(void)
{
#ifdef USB_HIGH_SPEED
    unsigned short val;

    //set cfg_force_txck
    usbphy_read(0x22, &val);
    val |= (1 << 4);   //
    usbphy_write(0x22, val);

    //clr rb_hshost_disc_raw
    usbphy_read(0x10, &val);
    val |= (1 << 0);
    usbphy_write(0x10, val);

    //clr cfg_force_txck
    usbphy_read(0x22, &val);
    val &= ~(1 << 4);
    usbphy_write(0x22, val);
#endif
}

//============================================================================================
// USB Pin Status Check
//============================================================================================

static enum PMU_USB_PIN_CHK_STATUS_T usb_pin_status;

static PMU_USB_PIN_CHK_CALLBACK usb_pin_callback;

static int pmu_usb_check_pin_status(enum PMU_USB_PIN_CHK_STATUS_T status)
{
    int dp, dm;

    pmu_usb_get_pin_status(&dp, &dm);

    //TRACE(5,"[%X] %s: status=%d dp=%d dm=%d", hal_sys_timer_get(), __FUNCTION__, status, dp, dm);

    // HOST_RESUME: (resume) dp == 0 && dm == 1, (reset) dp == 0 && dm == 0

    if ( (status == PMU_USB_PIN_CHK_DEV_CONN && (dp == 1 && dm == 0)) ||
            (status == PMU_USB_PIN_CHK_DEV_DISCONN && (dp == 0 && dm == 0)) ||
            (status == PMU_USB_PIN_CHK_HOST_RESUME && dp == 0) ) {
        return 1;
    }

    return 0;
}

static void pmu_usb_pin_irq_handler(void)
{
    uint16_t val;
    uint32_t lock;

    //TRACE(2,"[%X] %s", hal_sys_timer_get(), __FUNCTION__);

    lock = int_lock();
    usbphy_read(USBPHY_REG_1A, &val);
    val |= INTR_CLR;
    usbphy_write(USBPHY_REG_1A, val);
    int_unlock(lock);

    if (usb_pin_callback) {
        if (pmu_usb_check_pin_status(usb_pin_status)) {
            pmu_usb_disable_pin_status_check();
            usb_pin_callback(usb_pin_status);
        }
    }
}

int pmu_usb_config_pin_status_check(enum PMU_USB_PIN_CHK_STATUS_T status, PMU_USB_PIN_CHK_CALLBACK callback, int enable)
{
    uint16_t val;
    uint32_t lock;

    //TRACE(3,"[%X] %s: status=%d", hal_sys_timer_get(), __FUNCTION__, status);

    if (status >= PMU_USB_PIN_CHK_STATUS_QTY) {
        return 1;
    }

    NVIC_DisableIRQ(USB_PIN_IRQn);

    lock = int_lock();

    usb_pin_status = status;
    usb_pin_callback = callback;

    usbphy_read(USBPHY_REG_1A, &val);

    // Mask the irq
    val &= ~USB_INSERT_INTR_MSK;

    // Config pin check
    val |= DEBOUNCE_EN | NOLS_MODE | USBINSERT_DET_EN;

    val &= ~(POL_USB_RX_DP | POL_USB_RX_DM);
    if (status == PMU_USB_PIN_CHK_DEV_CONN) {
        // Check dp 0->1, dm x->0
    } else if (status == PMU_USB_PIN_CHK_DEV_DISCONN) {
        // Check dp 1->0, dm x->0
        val |= POL_USB_RX_DP;
    } else if (status == PMU_USB_PIN_CHK_HOST_RESUME) {
        // Check dp 1->0, dm 0->1 (resume) or dm 0->0 (reset)
        val |= POL_USB_RX_DP;
    }

    if (status != PMU_USB_PIN_CHK_NONE && callback) {
        val |= USBINSERT_INTR_EN | USB_INSERT_INTR_MSK | INTR_CLR;
    }

    usbphy_write(USBPHY_REG_1A, val);

    int_unlock(lock);

    if (enable) {
        // Wait at least 10 cycles of 32K clock for the new status when signal checking polarity is changed
        hal_sys_timer_delay(5);
        pmu_usb_enable_pin_status_check();
    }

    return 0;
}

void pmu_usb_enable_pin_status_check(void)
{
    uint16_t val;
    uint32_t lock;

    if (usb_pin_status != PMU_USB_PIN_CHK_NONE && usb_pin_callback) {
        lock = int_lock();
        usbphy_read(USBPHY_REG_1A, &val);
        val |= INTR_CLR;
        usbphy_write(USBPHY_REG_1A, val);
        int_unlock(lock);
        NVIC_ClearPendingIRQ(USB_PIN_IRQn);

        if (pmu_usb_check_pin_status(usb_pin_status)) {
            pmu_usb_disable_pin_status_check();
            usb_pin_callback(usb_pin_status);
            return;
        }

        NVIC_SetVector(USB_PIN_IRQn, (uint32_t)pmu_usb_pin_irq_handler);
        NVIC_SetPriority(USB_PIN_IRQn, IRQ_PRIORITY_NORMAL);
        NVIC_EnableIRQ(USB_PIN_IRQn);
    }
}

void pmu_usb_disable_pin_status_check(void)
{
    uint16_t val;
    uint32_t lock;

    NVIC_DisableIRQ(USB_PIN_IRQn);

    lock = int_lock();

    usbphy_read(USBPHY_REG_1A, &val);
    val &= ~(USBINSERT_INTR_EN | USBINSERT_DET_EN);
    usbphy_write(USBPHY_REG_1A, val);

    int_unlock(lock);
}

void pmu_usb_get_pin_status(int *dp, int *dm)
{
    uint16_t pol, val;

    usbphy_read(USBPHY_REG_1A, &pol);
    usbphy_read(USBPHY_REG_25, &val);

    *dp = (!(pol & POL_USB_RX_DP)) ^ (!(val & USB_STATUS_RX_DP));
    *dm = (!(pol & POL_USB_RX_DM)) ^ (!(val & USB_STATUS_RX_DM));
}

