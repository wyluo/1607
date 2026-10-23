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
#include "usbphy.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_psc.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(reg_usbphy)

//#define USBPHY_SERIAL_ITF

BOOT_TEXT_FLASH_LOC
static void usbphy_ldo_off(void)
{
    uint16_t val;
    usbphy_read(0x11, &val);
    val &= ~CFG_USB_LDO_EN;
    usbphy_write(0x11, val);

    usbphy_read(0x16, &val);
    val &= ~USB_FS_RCV_PU;
    usbphy_write(0x16, val);

    // internal ldo_bias
    usbphy_read(0x33, &val);
    val &= ~((1 << 8) | (1 << 9));
    usbphy_write(0x33, val);
}

BOOT_TEXT_FLASH_LOC
static void usbphy_ldo_on(void)
{
    uint16_t val;
    usbphy_read(0x11, &val);
    val |= CFG_USB_LDO_EN;
    usbphy_write(0x11, val);

    usbphy_read(0x16, &val);
    val |= USB_FS_RCV_PU;
    usbphy_write(0x16, val);

    // internal ldo_bias
    usbphy_read(0x33, &val);
    val |= ((1 << 8) | (1 << 9));
    usbphy_write(0x33, val);
}

BOOT_TEXT_FLASH_LOC
void usbphy_ldo_config(int enable)
{
    uint16_t POSSIBLY_UNUSED val;

    if (enable) {
        hal_psc_usb_enable();

        usbphy_ldo_on();

        osDelay(2);

#ifdef USB_HIGH_SPEED
        // Enable ckosc
        usbphy_read(0x0D, &val);
        val |= CFG_CKOSC_EN;
        usbphy_write(0x0D, val);
#endif
    } else {
#ifdef USB_HIGH_SPEED
        usbphy_read(0x0D, &val);
        val &= ~CFG_CKOSC_EN;
        usbphy_write(0x0D, val);
#endif

        usbphy_ldo_off();

        hal_psc_usb_disable();
    }
}

void usbphy_open(void)
{
    unsigned short val_01, val;

#ifdef USB_HIGH_SPEED

    usbphy_read(0x01, &val_01);
    val_01 &= ~(CFG_ANAPHY_RESETN | CFG_POL_CLKPLL);
    usbphy_write(0x01, val_01);
    val_01 |= CFG_CKCDR_EN | CFG_CKPLL_EN | CFG_EN_CLKMAC | CFG_MODE_HS_LINES_TX;
#ifdef USBPHY_SERIAL_ITF
    // cdr_clk polariy=1
    val_01 |= CFG_POL_CDRCLK;
#else
    // cdr_clk polariy=0
    val_01 &= ~CFG_POL_CDRCLK;
#endif
    usbphy_write(0x01, val_01);

    usbphy_read(0x02, &val);
    val = SET_BITFIELD(val, CFG_EBUF_THRD, 0xC);
    usbphy_write(0x02, val);

    usbphy_read(0x05, &val);
    val |= CFG_UTMISRP_BVALID;
    usbphy_write(0x05, val);

#ifdef USBPHY_SERIAL_ITF
    usbphy_write(0x06, 0x6EE9);
#else
    usbphy_write(0x06, 0xF1C8);
#endif

    usbphy_write(0x07, 0x01C2);

    usbphy_write(0x08, 0x01C0);

#ifdef USBPHY_SERIAL_ITF
    usbphy_write(0x0D, 0x2B1E);
#else
    usbphy_write(0x0D, 0x2EFE);
#endif

    usbphy_write(0x13, 0x954A);
    usbphy_write(0x14, 0x2108);

    // Disable force clocks, and disable hs son signal
    usbphy_write(0x22, 0x0B2F);

    usbphy_read(0x16, &val);
    val |= USB_FS_RCV_PU | USB_CK60M_EN | USB_CK480M_EN | USB_CKIN4_EN | USB_HS_TX_PU | USB_EMPHASIS_EN;
    val = SET_BITFIELD(val, USB_EM_SEL, 0x7);
    usbphy_write(0x16, val);

    usbphy_write(0x17, 0xB190);

    // Ignore all UTMI errors
    usbphy_write(0x12, 0x0003);

    hal_sys_timer_delay(MS_TO_TICKS(1));

    val_01 |= CFG_ANAPHY_RESETN;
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
    val |= CFG_BISTEN;
    usbphy_write(0x09, val);
#endif

#else // !USB_HIGH_SPEED

    usbphy_read(0x01, &val_01);
    val_01 &= ~CFG_ANAPHY_RESETN;
    usbphy_write(0x01, val_01);
    val_01 |= CFG_EN_CLKMAC;
    usbphy_write(0x01, val_01);

    val = 0;
    usbphy_write(0x06, val);

    val = 0;
    usbphy_write(0x08, val);

    usbphy_read(0x09, &val);
    val &= ~CFG_BISTEN;
    usbphy_write(0x09, val);

    val_01 |= CFG_ANAPHY_RESETN;
    usbphy_write(0x01, val_01);

#ifdef USB_LOOPBACK_TEST
    usbphy_read(0x0A, &val);
    val |= (7 << 9);
    usbphy_write(0x0A, val);

    usbphy_read(0x1A, &val);
    val = (val & ~(3 << 5)) | (1 << 2);
    usbphy_write(0x1A, val);

    usbphy_read(0x0B, &val);
    val |= (1 << 9);
    usbphy_write(0x0B, val);

    int flag = 0;
    while (1) {
        usbphy_read(0x0B, &val);
        val = (val & ~(3 << 10)) | ((flag & 3) << 10);
        usbphy_write(0x0B, val);

        // Wait >= 60us
        hal_sys_timer_delay_us(200);

        usbphy_read(0x1E, &val);
        val &= 3;
        TRACE(0, "flag=%X val=%X", flag, val);
        flag++;
        if (flag >= 4) {
            flag = 0;
        }

        hal_sys_timer_delay(MS_TO_TICKS(1000));
    }
#endif

#endif // USB_HIGH_SPEED
}

void usbphy_close(void)
{
    unsigned short val;

    TRACE(2, "%s %d ", __FUNCTION__, __LINE__);
    // reset digtal state
    usbphy_read(0x1, &val);
    val &= ~(CFG_ANAPHY_RESETN | CFG_RESETN_MAC | CFG_RESETNCDR);
    usbphy_write(0x1, val);
    val |= CFG_ANAPHY_RESETN | CFG_RESETN_MAC | CFG_RESETNCDR;
    usbphy_write(0x1, val);

    usbphy_read(0x2, &val);
    val |= CFG_RXRESET;
    usbphy_write(0x2, val);
    val &= ~CFG_RXRESET;
    usbphy_write(0x2, val);

    usbphy_read(0x4, &val);
    val |= CFG_TXSTATE_RESET;
    usbphy_write(0x4, val);
    val &= ~CFG_TXSTATE_RESET;
    usbphy_write(0x4, val);

    usbphy_read(0xD, &val);
    val &= ~(CFG_RESETN_HSTXP | CFG_RESETN_HSRXP);
    usbphy_write(0xD, val);
    val |= (CFG_RESETN_HSTXP | CFG_RESETN_HSRXP);
    usbphy_write(0xD, val);

    usbphy_read(0x22, &val);
    val &= ~(CFG_RESETNTX | CFG_RESETNRX);
    usbphy_write(0x22, val);
    val |= CFG_RESETNTX | CFG_RESETNRX;
    usbphy_write(0x22, val);
}

void usbphy_sleep(void)
{
    uint16_t val;

    usbphy_read(0x01, &val);
#ifdef USB_HIGH_SPEED
    val &= ~(CFG_CKCDR_EN |CFG_CKPLL_EN | CFG_EN_CLKMAC);
#else
    val &= ~CFG_EN_CLKMAC;
#endif
    usbphy_write(0x01, val);

#ifdef USB_HIGH_SPEED
    usbphy_read(0x0D, &val);
    val &= ~CFG_CKOSC_EN;
    usbphy_write(0x0D, val);
#endif
}

void usbphy_wakeup(void)
{
    uint16_t val;

#ifdef USB_HIGH_SPEED
    usbphy_read(0x0D, &val);
    val |= CFG_CKOSC_EN;
    usbphy_write(0x0D, val);
#endif

    usbphy_read(0x01, &val);
#ifdef USB_HIGH_SPEED
    val |= CFG_CKCDR_EN |CFG_CKPLL_EN | CFG_EN_CLKMAC;
#else
    val |= CFG_EN_CLKMAC;
#endif
    usbphy_write(0x01, val);
}

void usbphy_hs_host_mode_enable(void)
{
#ifdef USB_HIGH_SPEED
    unsigned short val;

    usbphy_read(0x04, &val);
    val |= CFG_EN_HSTSOF | CFG_LINESTATE_CTL;
    usbphy_write(0x04, val);

    //set cfg_discon_det_en
    usbphy_read(0x08, &val);
    val |= CFG_DISCON_DET_EN;
    usbphy_write(0x08, val);

    //set cfg_dr_fstxen
    usbphy_read(0x0a, &val);
    val |= CFG_DR_FSTXEN;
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
    val |= CFG_FORCE_TXCK;
    usbphy_write(0x22, val);

    //clr rb_hshost_disc_raw
    usbphy_read(0x10, &val);
    val |= RB_HSHOST_DISC_RAW;
    usbphy_write(0x10, val);

    //clr cfg_force_txck
    usbphy_read(0x22, &val);
    val &= ~CFG_FORCE_TXCK;
    usbphy_write(0x22, val);
#endif
}

BOOT_TEXT_FLASH_LOC
void usbpll_freq_pll_config(uint32_t freq)
{
    uint64_t pll_cfg_val;
    uint32_t crystal;
    uint16_t v[3];
    uint16_t val;

    crystal = hal_cmu_get_crystal_freq();

    pll_cfg_val = ((uint64_t)freq * (1 << 24) + crystal / 2) / crystal;

    v[0] = pll_cfg_val & 0xFFFF;
    v[1] = (pll_cfg_val >> 16) & 0xFFFF;
    v[2] = (pll_cfg_val >> 32) & 0xFFFF;

    usbphy_write(0x3C, v[0]);
    usbphy_write(0x3D, v[1]);
    usbphy_read(0x3B, &val);
    val = (val & ~(1 << 15)) | ((v[2] & 1) << 15) | (1 << 14);
    usbphy_write(0x3B, val);
}

BOOT_TEXT_FLASH_LOC
void usbpll_set_dig_div(uint32_t div)
{
    uint16_t val;

    if (div == 2) {
        div = 0;
    } else if (div < 2 || div > 15) {
        ASSERT(false, "%s Bad usb pll core div:%d", __func__, div);
    }

    usbphy_read(0x3B, &val);
    val = SET_BITFIELD(val, REG_USBPLL_POSTDIVN_SYS, div);
    val &= ~REG_USBPLL_POSTDIVN_SYS_RST;
    usbphy_write(0x3B, val);
}

BOOT_TEXT_FLASH_LOC
void usbpll_set_dsi_div(uint8_t div)
{
    uint16_t val;

    if (div > 15)
        div = 15;

    usbphy_read(0x3B, &val);
    val = (val & ~(0xF << 3)) | ((div & 0xF) << 3) | (1 << 7);
    usbphy_write(0x3B, val);

    val = (val & ~(1 << 7));
    usbphy_write(0x3B, val);
}

// dsipll is divided from usbpl (division factor 2~15)
#if (defined(SYS_USE_USBPLL) || defined(DSI_USE_USBPLL)) && !defined(USB_HIGH_SPEED)
#ifndef USBPLL_MHZ
#define USBPLL_MHZ          (960)
#endif
#ifndef DSIPLL_MHZ
#define DSIPLL_MHZ          (480)
#endif
#define USBPLL_SYS_DIV      (4)
#else
// usbpll freq can't be changed
#define USBPLL_MHZ          (960)
#ifndef DSIPLL_MHZ
#define DSIPLL_MHZ          (480)
#endif
#define USBPLL_SYS_DIV      (4)
#endif

BOOT_TEXT_FLASH_LOC
void usbpll_init(void)
{
    uint16_t val, val_42, val_46, val_48;

    hal_psc_usbpll_enable();

    usbphy_ldo_off();

    // dr to calib pll
    usbphy_read(0x42, &val_42);
    val_42 |= REG_USB_BBPLL_PU | REG_USB_BBPLL_PU_DR;
    usbphy_write(0x42, val_42);

    // Confirm freqword calibration completion. (dr)
    usbphy_read(0x48, &val_48);
    val_48 |= REG_USBPLL_PFD_RST_DR | REG_USBPLL_VCO_PRECHARGE_DR
        | REG_USBPLL_VCO_PRECHARGE | REG_USBPLL_CP_PRECHARGE_DR
        | REG_USBPLL_CP_PRECHARGE;
    val_48 &= ~REG_USBPLL_PFD_RST;
    usbphy_write(0x48, val_48);

    usbphy_read(0x46, &val_46);
    val_46 |= REG_USBPLL_LPF_PRECHARGE_DR | REG_USBPLL_LPF_PRECHARGE;
    usbphy_write(0x46, val_46);

    uint16_t cnt_num;
    uint32_t crystal;
    /* dsipll = usbpll / (dsidiv + 4) * 2;
     * dsidiv = usbpll / (dsipll / 2) - 4; */
    int dsi_div = USBPLL_MHZ / (DSIPLL_MHZ / 2) - 4;
    if (dsi_div < 0)
        dsi_div = 0;

    crystal = hal_cmu_get_crystal_freq();
    cnt_num = (uint16_t)((uint64_t)(USBPLL_MHZ * 1000 * 1000) / USBPLL_SYS_DIV / crystal * 50);

    usbpll_set_dsi_div(dsi_div);
    usbpll_set_dig_div(USBPLL_SYS_DIV);

    usbpll_freq_pll_config(USBPLL_MHZ * 1000 * 1000);

    usbphy_read(0x41, &val);
    val = SET_BITFIELD(val, REG_USB_BBPLL_240M_CNTNUM, cnt_num);
    usbphy_write(0x41, val);

    usbphy_read(0x3A, &val);
#ifdef USB_HIGH_SPEED
    val |= REG_USBPLL_POSTDIVN_EN_USB;
#else
    val &= ~REG_USBPLL_POSTDIVN_EN_USB;
#endif
    usbphy_write(0x3A, val);

    usbphy_read(0x40, &val);
    val = REG_USB_BBPLL_CAL_EN_DR;
    val &= ~REG_USB_BBPLL_CAL_EN;
    usbphy_write(0x40, val);
    hal_sys_timer_delay(1);
    val |= REG_USB_BBPLL_CAL_EN_DR | REG_USB_BBPLL_CAL_EN;
    usbphy_write(0x40, val);
    hal_sys_timer_delay(1);
    val |= REG_USB_BBPLL_CAL_EN_DR;
    val &= ~REG_USB_BBPLL_CAL_EN;
    usbphy_write(0x40, val);

    val_46 |= REG_USBPLL_LPF_PRECHARGE_DR;
    val_46 &= ~REG_USBPLL_LPF_PRECHARGE;
    usbphy_write(0x46, val_46);

    // Confirm freqword calibration completion.
    val_48 |= REG_USBPLL_VCO_PRECHARGE_DR | REG_USBPLL_CP_PRECHARGE_DR | REG_USBPLL_PFD_RST | REG_USBPLL_PFD_RST_DR;
    usbphy_write(0x48, val_48);

    usbphy_read(0x49, &val);
    val |= REG_USBPLL_CAPBANK_CAL_BYPASS | REG_USBPLL_CAL_RESETN_DR | REG_USBPLL_CAL_RESETN;
    usbphy_write(0x49, val);

    val_42 |= REG_USB_BBPLL_PU_DR;
    val_42 &= ~REG_USB_BBPLL_PU;
    usbphy_write(0x42, val_42);
    hal_sys_timer_delay(1);
    val_42 &= ~(REG_USB_BBPLL_PU_DR | REG_USB_BBPLL_PU);
    usbphy_write(0x42, val_42);
}

void usbphy_reg_val_print(void)
{
    uint16_t reg, val;

    TRACE(0, "%s start", __func__);
    for (reg = 0x0; reg <= 0x4A; reg++) {
        usbphy_read(reg, &val);
        TRACE_IMM(0, "0x%04X=0x%04X", reg, val);
    }
    TRACE(0, "%s done", __func__);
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
    usbphy_read(0x1A, &val);
    val |= INTR_CLR;
    usbphy_write(0x1A, val);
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

    usbphy_read(0x1A, &val);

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

    usbphy_write(0x1A, val);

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
        usbphy_read(0x1A, &val);
        val |= INTR_CLR;
        usbphy_write(0x1A, val);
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

    usbphy_read(0x1A, &val);
    val &= ~(USBINSERT_INTR_EN | USBINSERT_DET_EN);
    usbphy_write(0x1A, val);

    int_unlock(lock);
}

void pmu_usb_get_pin_status(int *dp, int *dm)
{
    uint16_t pol, val;

    usbphy_read(0x1A, &pol);
    usbphy_read(0x1D, &val);

    *dp = (!(pol & POL_USB_RX_DP)) ^ (!(val & RX_DP_STATUS));
    *dm = (!(pol & POL_USB_RX_DM)) ^ (!(val & RX_DM_STATUS));
}

