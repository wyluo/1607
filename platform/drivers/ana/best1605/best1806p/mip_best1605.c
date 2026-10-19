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
#ifdef CHIP_HAS_MIP
#include "analog.h"
#include EXTPMU_SPECIFIC_HDR(reg_analog1806p)
#include EXTPMU_SPECIFIC_HDR(extanalog)
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"

//#define MIP_DEBUG
#ifdef  MIP_DEBUG
#define MIP_DBG(...)                TR_INFO( TR_MOD(HAL), "//MIP: " __VA_ARGS__)
#else
#define MIP_DBG(...)
#endif
#define MIP_INFO(...)               TR_INFO( TR_MOD(HAL), "//MIP: " __VA_ARGS__)

#define MIP_SRC_CLK_FREQKHZ         (6000)
#define MIP_CLK_DIV(freqkhz)        ((MIP_SRC_CLK_FREQKHZ + freqkhz - 1) / freqkhz - 2)

struct mip_config_t {
    uint16_t freq_khz;
    uint16_t col;
    uint16_t row;
};

static struct mip_config_t mip_cfg = {
    .freq_khz = 1200,
    .col = 240,
    .row = 240,
};

static void (*done_cb)(void) = NULL;

static void pmu_mip_intr(uint16_t st)
{
    uint16_t val = 0;
    pmu_ana_read(ANA_REG_17E, &val);
    pmu_ana_write(ANA_REG_173, 0xFF); /* clear */
    MIP_DBG("MIP INTR: %04x", val);
    if ((val & 0x2) && done_cb)
        done_cb();
}

void pmu_mip_config(void *data)
{
    struct mip_config_t *cfg = (struct mip_config_t *)data;
    if (!data)
        return;

    mip_cfg.freq_khz = cfg->freq_khz;
    mip_cfg.row = cfg->row;
    mip_cfg.col = cfg->col;
}

void pmu_mip_open(void (*cb)(void))
{
    uint16_t val = 0;

    pmu_psc_ana_enable(PMU_PSC_ANA_USER_MIP);
    pmu_mip_power_config(true);
    pmu_set_irq_unified_handler(PMU_IRQ_TYPE_MIP, pmu_mip_intr);

    done_cb = cb;

    pmu_ana_read(ANA_REG_1F, &val);
    val |= MIP_FUNC;
    pmu_ana_write(ANA_REG_1F, val);

    pmu_ana_read(ANA_REG_16A, &val);
    val &= ~REG_CFG_MIP_MODE_PD_MASK;
    val |= REG_CFG_MIP_MODE_PD(0);
    pmu_ana_write(ANA_REG_16A, val);

    pmu_ana_read(ANA_REG_16B, &val);
    val &= ~REG_CFG_CNT_ROW_MASK;
    val |= REG_CFG_CNT_ROW(mip_cfg.row);
    pmu_ana_write(ANA_REG_16B, val);

    pmu_ana_read(ANA_REG_16C, &val);
    val &= ~REG_CFG_CNT_COL_MASK;
    val |= REG_CFG_CNT_COL(mip_cfg.col);
    pmu_ana_write(ANA_REG_16C, val);

    pmu_ana_read(ANA_REG_101, &val);
    val |= REG_PU_OSC;
    pmu_ana_write(ANA_REG_101, val);

    pmu_ana_read(ANA_REG_107, &val);
    val |= EN_CLK_OSC;
    pmu_ana_write(ANA_REG_107, val);

    pmu_ana_read(ANA_REG_112, &val);
    val |= EN_CLK_MIP | EN_CLK_OSC_MIP;
    pmu_ana_write(ANA_REG_112, val);

    pmu_ana_read(ANA_REG_16D, &val);
    val &= ~REG_CFG_MCLK_DIV_MASK;
    val |= REG_CFG_MCLK_DIV(MIP_CLK_DIV(mip_cfg.freq_khz));
    pmu_ana_write(ANA_REG_16D, val);

    pmu_ana_read(ANA_REG_171, &val);
    val &= ~REG_CFG_MCLK_VALUE_PD_MASK;
    val |= REG_CFG_MCLK_VALUE_PD(1023);
    pmu_ana_write(ANA_REG_171, val);

    pmu_ana_read(ANA_REG_172, &val);
    val &= ~REG_CFG_VCOM_VALUE_PD_MASK;
    val |= REG_CFG_VCOM_VALUE_PD(20);
    pmu_ana_write(ANA_REG_172, val);

    pmu_ana_read(ANA_REG_184, &val);
    val &= ~REG_CFG_ROW2GEN_MASK;
    val |= REG_CFG_ROW2GEN(3);
    pmu_ana_write(ANA_REG_184, val);

    pmu_ana_read(ANA_REG_179, &val);
    val &= ~REG_CFG_MIP_RD_START_MASK;
    val |= REG_CFG_MIP_RD_START(0);
    pmu_ana_write(ANA_REG_179, val);

    pmu_ana_read(ANA_REG_185, &val);
    val &= ~REG_CFG_BCKEND_ADD_MASK;
    val |= REG_CFG_BCKEND_ADD(4);
    pmu_ana_write(ANA_REG_185, val);

    pmu_ana_read(ANA_REG_165, &val);
    val &= ~REG_CFG_SMP_SEL_MASK;
    val |= REG_CFG_SMP_SEL(0);
    pmu_ana_write(ANA_REG_165, val);

    pmu_ana_read(ANA_REG_21, &val);
    val = (val & 0xFF00) | 0x1F;
    pmu_ana_write(ANA_REG_21, val);

    pmu_ana_read(ANA_REG_24, &val);
    val = (val & 0xFF00) | 0xFE;
    pmu_ana_write(ANA_REG_24, val);

    pmu_ana_read(ANA_REG_2A, &val);
    val = (val & 0xFF00) | 0xFB;
    pmu_ana_write(ANA_REG_2A, val);

    MIP_INFO("opened.");
}

void pmu_mip_close(void)
{
    uint16_t val;

    pmu_set_irq_unified_handler(PMU_IRQ_TYPE_MIP, NULL);

    done_cb = NULL;

    pmu_ana_read(ANA_REG_101, &val);
    val &= ~REG_PU_OSC;
    pmu_ana_write(ANA_REG_101, val);

    pmu_ana_read(ANA_REG_107, &val);
    val &= ~EN_CLK_OSC;
    pmu_ana_write(ANA_REG_107, val);

    pmu_ana_read(ANA_REG_112, &val);
    val &= ~(EN_CLK_MIP | EN_CLK_OSC_MIP);
    pmu_ana_write(ANA_REG_112, val);

    pmu_psc_ana_disable(PMU_PSC_ANA_USER_MIP);
    pmu_mip_power_config(false);

    MIP_INFO("closed.");
}

void pmu_mip_start(void)
{
    uint16_t val;

    pmu_ana_read(ANA_REG_60, &val);
    val |= REG_CFG_MIP_AON_SEL | REG_CFG_MIP_CKGEN_EN;
    pmu_ana_write(ANA_REG_60, val);

    pmu_ana_read(ANA_REG_61, &val);
    val = REG_CFG_MCLK_VALUE_AON(32);
    pmu_ana_write(ANA_REG_61, val);

    pmu_ana_read(ANA_REG_62, &val);
    val = REG_CFG_VCOM_VALUE_AON(10);
    pmu_ana_write(ANA_REG_62, val);

    pmu_ana_read(ANA_REG_165, &val);
    val |= REG_CFG_SOFT_PU;
    pmu_ana_write(ANA_REG_165, val);
    hal_sys_timer_delay(MS_TO_TICKS(5));
    MIP_INFO("start transfer.");
}

void pmu_mip_stop(void)
{
    uint16_t val;

    pmu_ana_read(ANA_REG_60, &val);
    val |= REG_CFG_MIP_AON_SEL | REG_CFG_MIP_CKGEN_EN;
    pmu_ana_write(ANA_REG_60, val);

    pmu_ana_read(ANA_REG_61, &val);
    val = REG_CFG_MCLK_VALUE_AON(32);
    pmu_ana_write(ANA_REG_61, val);

    pmu_ana_read(ANA_REG_62, &val);
    val = REG_CFG_VCOM_VALUE_AON(10);
    pmu_ana_write(ANA_REG_62, val);

    pmu_ana_read(ANA_REG_165, &val);
    val &= ~REG_CFG_SOFT_PU;
    pmu_ana_write(ANA_REG_165, val);

    MIP_INFO("stop transfer.");
}

void pmu_mip_sleep(void)
{
    pmu_mip_power_config(false);
    MIP_DBG("sleep.");
}

void pmu_mip_wakeup(void)
{
    pmu_mip_power_config(true);
    MIP_DBG("wakeup.");
}

#endif /* CHIP_HAS_MIP */
