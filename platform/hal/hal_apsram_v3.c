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
#if defined(CHIP_HAS_APSRAM) && (CHIP_APSRAM_CTRL_VER == 3)
#include "plat_types.h"
#include "plat_addr_map.h"

#include "cmsis.h"
#include "hal_location.h"
#include "hal_psc.h"
#include "hal_apsram.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_cache.h"
#include "pmu.h"
#include "string.h"
#include "reg_apsram_v3.h"
#include "hal_cmu.h"
#include "plat_addr_map.h"
#include "apsram_drv.h"

#define APSRAM_QUEUE_IDLE_TIME_US           (10)

// #define APSRAM_ALL_BANK_REFRESH
#define APSRAM_CLOCK_GATE_ENABLE
#define APSRAM_AUTO_LOW_POWER_ENABLE
#define APSRAM_HIGH_PERFORMANCE_MODE
#define APSRAM_SNOOP_MODE_1
// #define APSRAM_SNOOP_MODE_2
// #define APSRAM_SNOOP_MODE_3

#ifndef APSRAM_DDRV_BASE
#define APSRAM_DDRV_BASE                    (APSRAM_CTRL_BASE + 0x20000)
#endif

#ifdef APSRAM_2X64_MODE
#ifndef APSRAM1_DDRV_BASE
#define APSRAM1_DDRV_BASE                   (APSRAM_CTRL_BASE + 0x30000)
#endif
#elif defined(APSRAM1_CTRL_BASE)
#ifndef APSRAM1_DDRV_BASE
#define APSRAM1_DDRV_BASE                   (APSRAM1_CTRL_BASE + 0x20000)
#endif
#endif

#ifdef APSRAM_256M_MODE
#define APSRAM_DDRV_REG_CNTS                (1169)
#elif APSRAM_128M_MODE
#define APSRAM_DDRV_REG_CNTS                (659)
#else
#define APSRAM_DDRV_REG_CNTS                (404)
#endif

#define APSRAM_RX_DQS_NUMBER                APSRAM_RX_8_DQS
#define APSRAM_USE_RCLK                     0
#define APSRAM_RX_DQS_MIN                   0
#define APSRAM_RX_DQS_MAX                   0xF

static struct APSRAM_CTRL_T *const apsram[HAL_APSRAM_ID_QTY] = {
    (struct APSRAM_CTRL_T *)APSRAM_CTRL_BASE,
#ifdef APSRAM1_CTRL_BASE
    (struct APSRAM_CTRL_T *)APSRAM1_CTRL_BASE,
#endif
};

static struct APSRAM_DDRV_T *const apsram_ddrv[HAL_APSRAM_ID_QTY] = {
    (struct APSRAM_DDRV_T *)APSRAM_DDRV_BASE,
#ifdef APSRAM1_DDRV_BASE
    (struct APSRAM_DDRV_T *)APSRAM1_DDRV_BASE,
#endif
};

BOOT_DATA_LOC struct APSRAM_CTRL_CFG_T apsram_ctrl_cfg = {
    .apsram_dqs_num = APSRAM_RX_DQS_NUMBER,
    .use_rclk = APSRAM_USE_RCLK,
    .rclk_dqs_min = APSRAM_RX_DQS_MIN,
    .rclk_dqs_max = APSRAM_RX_DQS_MAX,
    .calib_use_xdma = 1,
};

#ifdef CORE_SLEEP_POWER_DOWN
BOOT_DATA_LOC uint32_t apsram_regs_ddrv[HAL_APSRAM_ID_QTY][APSRAM_DDRV_REG_CNTS];
BOOT_DATA_LOC uint32_t rx_dqs[HAL_APSRAM_ID_QTY];
#endif

/********************************* hal **************************************/
void hal_apsram_write_fifo(enum HAL_APSRAM_ID_T id, uint32_t mrw, uint32_t val)
{
    apsram_ddrv[id]->REG_330 = val;
    apsram_ddrv[id]->REG_320 = mrw;
    hal_sys_timer_delay_us(20);
}

void hal_apsram_read_fifo(enum HAL_APSRAM_ID_T id, uint32_t *val)
{
    *val = apsram_ddrv[id]->REG_330;
    hal_sys_timer_delay_us(200);
}

void hal_apsram_busy_wait(enum HAL_APSRAM_ID_T id)
{
    uint32_t val;

    do {
        val = apsram[id]->REG_100 & APSRAM_CTRL_BUSY;
    } while (!!val);
}

static int hal_apsram_mc_is_wb_busy(enum HAL_APSRAM_ID_T id)
{
    return !!(apsram[id]->REG_100 & APSRAM_CTRL_WB_FILL_LEVEL_MASK);
}

void hal_apsram_wb_busy_wait(enum HAL_APSRAM_ID_T id)
{
    while (hal_apsram_mc_is_wb_busy(id));
}

void hal_apsram_wait_write_buffer_empty(enum HAL_APSRAM_ID_T id)
{
    uint32_t level;
    uint32_t start = hal_sys_timer_get();

    __DSB();
    do {
        level = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_WB_FILL_LEVEL);
        if (level == 0) {
            break;
        }
    } while (hal_sys_timer_get() - start < MS_TO_TICKS(10));

    ASSERT(level == 0, "%s: Drain timeout: level=%u status=0x%08X", __func__, level, apsram[id]->REG_100);
}

void hal_apsram_ddrv_wait(enum HAL_APSRAM_ID_T id)
{
#ifdef SIMU
    hal_sys_timer_delay_us(2000);
#else
    // wait apsram ddrv done
    do {
        hal_sys_timer_delay_us(1);
    } while (apsram_ddrv[id]->REG_320 != 0x410);
#endif
}

void hal_apsram_set_cmd(enum HAL_APSRAM_ID_T id, uint8_t cmd)
{
    apsram[id]->REG_074 = APSRAM_CTRL_MGR_CMD(cmd);
    hal_apsram_busy_wait(id);
}

void hal_apsram_set_cmd_nop(enum HAL_APSRAM_ID_T id)
{
    hal_apsram_set_cmd(id, MEMIF_NOP);
}

void hal_apsram_set_cmd_sref(enum HAL_APSRAM_ID_T id)
{
    hal_apsram_set_cmd(id, MEMIF_SREF);
}

void hal_apsram_set_cmd_pd(enum HAL_APSRAM_ID_T id)
{
    hal_apsram_set_cmd(id, MEMIF_PD);
}

void hal_apsram_set_cmd_dpd(enum HAL_APSRAM_ID_T id)
{
    hal_apsram_set_cmd(id, MEMIF_DPD);
}

void hal_apsram_clk_gate_enable(enum HAL_APSRAM_ID_T id)
{
#ifdef APSRAM_CLOCK_GATE_ENABLE
    //bus clk gate
    apsram[id]->REG_084 &= ~APSRAM_CTRL_CACTIVE_OUT_M_MAN;

    //mc clk gate
    // apsram[id]->REG_108 &= ~APSRAM_CTRL_EN_CLK_DR;
#endif
}

void hal_apsram_clk_gate_disable(enum HAL_APSRAM_ID_T id)
{
    //bus clk gate
    apsram[id]->REG_084 |= APSRAM_CTRL_CACTIVE_OUT_M_MAN;

    //mc clk gate
    // apsram[id]->REG_108 &= ~APSRAM_CTRL_EN_CLK_DR;
}

void hal_apsram_refresh_enable(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_004 |= APSRAM_CTRL_REFRESH_EN;
}

void hal_apsram_refresh_disable(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_004 &= ~APSRAM_CTRL_REFRESH_EN;
}

void hal_apsram_auto_lowpower_enable(enum HAL_APSRAM_ID_T id)
{
    uint32_t val;

#ifdef APSRAM_AUTO_LOW_POWER_ENABLE
    val = apsram[id]->REG_004;
    val |= (APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE | APSRAM_CTRL_AUTOWAKEUP_EN);
    apsram[id]->REG_004 = val;

    apsram[id]->REG_060 = APSRAM_CTRL_QUEUE_IDLE_CYCLE(APSRAM_SPEED * APSRAM_QUEUE_IDLE_TIME_US);
#else
    val = apsram[id]->REG_004;
    val &= ~(APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE | APSRAM_CTRL_ENTRY_SLEEP_IDLE);
    apsram[id]->REG_004 = val;
#endif
}

void hal_apsram_auto_lowpower_disable(enum HAL_APSRAM_ID_T id)
{
    uint32_t val;

    val = apsram[id]->REG_004;
    val &= ~APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE;
    apsram[id]->REG_004 = val;

    do {
        val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_CP_FSM_STATE);
    } while (val != APSRAM_CP_FSM_READY);
}

void hal_apsram_auto_entry_sleep_disable(enum HAL_APSRAM_ID_T id)
{
    uint32_t val;

    val = apsram[id]->REG_004;
    val &= ~(APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE | APSRAM_CTRL_ENTRY_SLEEP_IDLE);
    apsram[id]->REG_004 = val;
}

void hal_apsram_csysreq_enable(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_1C8 &= ~APSRAM_CTRL_CSYSREQ_MASK;
}

void hal_apsram_csysreq_disable(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_1C8 |= APSRAM_CTRL_CSYSREQ_MASK;
}

void hal_apsram_mr_write(enum HAL_APSRAM_ID_T id, enum APSRAM_MR_CFG_T mr, const struct APSRAM_MR_T * mr_val)
{
    uint32_t mrw;
    uint32_t val;

    hal_apsram_mr_read(id, &val);
    APSRAM_TRACE(0, "get mr = 0x%x", val);

    if (mr == APSRAM_MR_0) {
        val &= ~(0xff << 24);
        val |= (mr_val->mr0 << 24);
        mrw = 0x21410;
    } else if (mr == APSRAM_MR_2) {
        val &= ~(0xff << 8);
        val |= (mr_val->mr2 << 8);
        mrw = 0x22410;
    } else {
        return;
    }

    hal_apsram_write_fifo(id, mrw ,val);
    APSRAM_TRACE(0, "set mr:%d val = 0x%x, mrw = 0x%x", mr, val, mrw);
}

void hal_apsram_mr_read(enum HAL_APSRAM_ID_T id, uint32_t *val)
{
    apsram_ddrv[id]->REG_320 = 0x20420;
    hal_sys_timer_delay_us(200);
    hal_apsram_read_fifo(id, val);
}

void hal_apsram_mr_set(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
    uint32_t val;

    //disable apsram auto low power
    hal_apsram_auto_lowpower_disable(id);
    //disable apsram refresh
    hal_apsram_refresh_disable(id);

    //set mr0
    hal_apsram_mr_write(id, APSRAM_MR_0, apsram_cfg->mr_cfg);
    hal_sys_timer_delay_us(100);

    //set mr2
    // hal_apsram_mr_write(id, APSRAM_MR_2, apsram_cfg->mr_cfg);

    hal_apsram_mr_read(id, &val);

    hal_apsram_refresh_enable(id);
    APSRAM_TRACE(0, "get mr = 0x%x", val);
}

void hal_apsram_set_rx_mode(enum HAL_APSRAM_ID_T id, uint32_t val)
{
    apsram[id]->REG_068 = SET_BITFIELD(apsram[id]->REG_068, APSRAM_CTRL_RX_MODE, val);
}

void hal_apsram_set_rxclk_sel_dly(enum HAL_APSRAM_ID_T id, uint8_t use_rclk)
{
    //set rx dly dqs,or sel dram dly dqs(no dly)
    apsram[id]->REG_068 |= APSRAM_CTRL_RX_CLK_SEL;

    if (use_rclk == 1) {
        // =0 controller, clk =1 dram dqs
        apsram[id]->REG_0D0 &= ~APSRAM_CTRL_REG_RCLK0_SRC_SEL;
        // 0x249249---1,0x492492---2,0x6db6db---3,0x924924---4,0xb6db6d---5,0xdb6db6---6
        // apsram[id]->REG_068 = SET_BITFIELD(apsram[id]->REG_068, APSRAM_CTRL_RX_GATE_LAT, 0x249249);
    }
}

void hal_apsram_set_rx_gate_lat(enum HAL_APSRAM_ID_T id, uint32_t val)
{
    uint32_t result = 0;

    for (int i = 0; i < 8; i++) {
        result |= (val << (i * 3));
    }
    apsram[id]->REG_068 = SET_BITFIELD(apsram[id]->REG_068, APSRAM_CTRL_RX_GATE_LAT, result);
}

void hal_apsram_set_rx_range_dly(enum HAL_APSRAM_ID_T id, uint16_t val)
{
    if (val == 0) {
        apsram[id]->REG_0D0 = SET_BITFIELD(apsram[id]->REG_0D0, APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_0, 0);
        apsram[id]->REG_0D0 = SET_BITFIELD(apsram[id]->REG_0D0, APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_1, 0);
    } else {
        apsram[id]->REG_0D0 = SET_BITFIELD(apsram[id]->REG_0D0, APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_0, 0xFF);
        apsram[id]->REG_0D0 = SET_BITFIELD(apsram[id]->REG_0D0, APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_1, 0xFF);
    }
}

void hal_apsram_set_rxdqs_dly(enum HAL_APSRAM_ID_T id, uint32_t rx_sel, uint16_t val)
{
}

uint32_t hal_apsram_get_rxdqs_dly(enum HAL_APSRAM_ID_T id)
{
    return 0;
}

void hal_apsram_set_rx_edge_sel(enum HAL_APSRAM_ID_T id, uint32_t neg)
{
    int val;

    val = apsram[id]->REG_068;
    if (neg == 1) {
        val |= APSRAM_CTRL_RX_POS_NEG_SEL;
    } else {
        val &= ~APSRAM_CTRL_RX_POS_NEG_SEL;
    }
    apsram[id]->REG_068 = val;
}

void hal_apsram_ddrv_init(enum HAL_APSRAM_ID_T id, uint32_t apsram_size, const struct APSRAM_DEVICE_CFG_T *device_cfg)
{
    apsram_ddrv[id]->REG_044 = device_cfg->ddrv_cfg[apsram_size].ddrv_cap;
    apsram_ddrv[id]->REG_020 = device_cfg->ddrv_cfg[apsram_size].ddrv_lyr20;
    apsram_ddrv[id]->REG_008 = device_cfg->ddrv_cfg[apsram_size].ddrv_lyr08;
    apsram_ddrv[id]->REG_310 = device_cfg->crc_val;
#ifdef SIMU
    apsram_ddrv[id]->REG_040 = device_cfg->repair;
#endif
    apsram_ddrv[id]->REG_344 = 0x8000001;
    hal_sys_timer_delay_us(100);
    apsram_ddrv[id]->REG_320 = device_cfg->turn_on_soft;
    hal_sys_timer_delay_us(100);

    hal_apsram_ddrv_wait(id);
    APSRAM_TRACE(0, "id[%d] REG_320 : val = 0x%x", id, apsram_ddrv[id]->REG_320);

    // APSRAM_TRACE(0, "id[%d] REG_044 : val = 0x%x", id, apsram_ddrv[id]->REG_044);
    // APSRAM_TRACE(0, "id[%d] REG_020 : val = 0x%x", id, apsram_ddrv[id]->REG_020);
    // APSRAM_TRACE(0, "id[%d] REG_008 : val = 0x%x", id, apsram_ddrv[id]->REG_008);
    // APSRAM_TRACE(0, "id[%d] REG_310 : val = 0x%x", id, apsram_ddrv[id]->REG_310);
    // APSRAM_TRACE(0, "id[%d] REG_040 : val = 0x%x", id, apsram_ddrv[id]->REG_040);
}

void hal_apsram_ctrl_init(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
    uint32_t row_bit;
    //apsram address decode
    apsram[id]->REG_010 = APSRAM_CTRL_ADDRESS_DECODE(0) |
        APSRAM_CTRL_STRIPE_DECODE(6) | APSRAM_CTRL_SUB_PAGE_RANGE;
    apsram[id]->REG_004 |= APSRAM_CTRL_REF_BANK_REORDER;

#ifndef APSRAM_HIGH_PERFORMANCE_MODE
    apsram[id]->REG_000 &= ~(APSRAM_CTRL_BK_INTERLEAVE_EN | APSRAM_CTRL_RD_OUT_OF_ORDER_EN);
    // apsram[id]->REG_000 &= ~APSRAM_CTRL_ALIGN_BL_EN;
#endif

#ifndef AP_APSRAM_ENABLE
    hal_apsram_csysreq_disable(id);
#endif

#ifdef APSRAM_ALL_BANK_REFRESH
    apsram[id]->REG_004 &= ~APSRAM_CTRL_PER_BANK_REFRESH;
#endif
    // apsram[id]->REG_008 = SET_BITFIELD(apsram[id]->REG_008, APSRAM_CTRL_SNP_HIT_HALT_EN, 3);
    // apsram[id]->REG_008 |= APSRAM_CTRL_WB_BYPASS;
#ifdef APSRAM_SNOOP_MODE_1
    apsram[id]->REG_008 &= ~APSRAM_CTRL_WB_BYPASS;
    apsram[id]->REG_008 |= (APSRAM_CTRL_SNP_DISABLE | APSRAM_CTRL_WB_BYPASS1);
    apsram[id]->REG_090 |= APSRAM_CTRL_RB_BYPASS;
    apsram[id]->REG_08C = SET_BITFIELD(apsram[id]->REG_08C, APSRAM_CTRL_RB_REGSLICE_BYPASS, 3);
    APSRAM_TRACE(3, "apsram sel APSRAM_SNOOP_MODE_1");
#elif defined(APSRAM_SNOOP_MODE_2)
    apsram[id]->REG_008 |= APSRAM_CTRL_WB_BYPASS;
    apsram[id]->REG_008 &= ~(APSRAM_CTRL_SNP_DISABLE | APSRAM_CTRL_WB_BYPASS1);
    apsram[id]->REG_090 |= APSRAM_CTRL_RB_BYPASS;
    apsram[id]->REG_08C = SET_BITFIELD(apsram[id]->REG_08C, APSRAM_CTRL_RB_REGSLICE_BYPASS, 3);
    APSRAM_TRACE(3, "apsram sel APSRAM_SNOOP_MODE_2");
#elif defined(APSRAM_SNOOP_MODE_3)
    apsram[id]->REG_008 &= ~(APSRAM_CTRL_WB_BYPASS | APSRAM_CTRL_SNP_DISABLE | APSRAM_CTRL_WB_BYPASS1);
    apsram[id]->REG_090 &= ~APSRAM_CTRL_RB_BYPASS;
    apsram[id]->REG_08C = SET_BITFIELD(apsram[id]->REG_08C, APSRAM_CTRL_RB_REGSLICE_BYPASS, 0);
    APSRAM_TRACE(3, "apsram sel APSRAM_SNOOP_MODE_3");
#endif

    //apsram turn limit
    // apsram[id]->REG_064 = APSRAM_CTRL_TURN_LIMIT(0xF);
    // apsram[id]->REG_000 = SET_BITFIELD(apsram[id]->REG_000, APSRAM_CTRL_BURST_LENGTH, 0);
    if (apsram_cfg->apsram_data_bus == APSRAM_DATA_BUS_2X64) {
        apsram[id]->REG_000 = SET_BITFIELD(apsram[id]->REG_000, APSRAM_CTRL_MEMORY_WIDTH, 3);
        apsram[id]->REG_00C = SET_BITFIELD(apsram[id]->REG_00C, APSRAM_CTRL_COLUMN_BITS, 3);
        apsram[id]->REG_010 = SET_BITFIELD(apsram[id]->REG_010, APSRAM_CTRL_STRIPE_DECODE, 6);
    } else if (apsram_cfg->apsram_data_bus == APSRAM_DATA_BUS_X128) {
        apsram[id]->REG_000 = SET_BITFIELD(apsram[id]->REG_000, APSRAM_CTRL_MEMORY_WIDTH, 3);
        apsram[id]->REG_00C = SET_BITFIELD(apsram[id]->REG_00C, APSRAM_CTRL_COLUMN_BITS, 3);
        apsram[id]->REG_00C = SET_BITFIELD(apsram[id]->REG_00C, APSRAM_CTRL_BANK_BITS, 2);
        apsram[id]->REG_010 = SET_BITFIELD(apsram[id]->REG_010, APSRAM_CTRL_STRIPE_DECODE, 6);
        apsram[id]->REG_000 |= APSRAM_CTRL_AP_WRAPPER_SEL;
        APSRAM_TRACE(3, "apsram sel x128 mode");
    }

    //set apsram row bit
    if (apsram_cfg->apsram_size == APSRAM_SIZE_32M) {
        row_bit = 1;
    } else if (apsram_cfg->apsram_size == APSRAM_SIZE_64M) {
        row_bit = 2;
    } else if (apsram_cfg->apsram_size == APSRAM_SIZE_128M) {
        row_bit = 3;
    } else {
        row_bit = 4;
    }
    apsram[id]->REG_00C = SET_BITFIELD(apsram[id]->REG_00C, APSRAM_CTRL_ROW_BITS, row_bit);
    apsram[id]->REG_068 |= APSRAM_CTRL_RX_POS_NEG_SEL;
    // apsram[id]->REG_068 &= ~APSRAM_CTRL_RX_CLK_SEL;

    // rx mode sel: bit15=0
    apsram[id]->REG_09C = SET_BITFIELD(apsram[id]->REG_09C, APSRAM_CTRL_REG_APSRAM_RESERVED1, 0x7fff);

    //Improve ctrl performance
    apsram[id]->REG_128 |= APSRAM_CTRL_WB_FULL_QOS_DR;
    apsram[id]->REG_0B8 |= (APSRAM_CTRL_WRITE_THRESHOLD_ENABLE | APSRAM_CTRL_READ_THRESHOLD_ENABLE);
    apsram[id]->REG_0A8 = SET_BITFIELD(apsram[id]->REG_0A8, APSRAM_CTRL_WRITE_FILL_PRIORITY_1_16THS, 0);
    apsram[id]->REG_0A8 = SET_BITFIELD(apsram[id]->REG_0A8, APSRAM_CTRL_WRITE_FILL_PRIORITY_2_16THS, 0);
    apsram[id]->REG_0A8 = SET_BITFIELD(apsram[id]->REG_0A8, APSRAM_CTRL_WRITE_FILL_PRIORITY_3_16THS, 0);
    apsram[id]->REG_0A8 = SET_BITFIELD(apsram[id]->REG_0A8, APSRAM_CTRL_WRITE_FILL_PRIORITY_4_16THS, 0);
    apsram[id]->REG_0A8 = SET_BITFIELD(apsram[id]->REG_0A8, APSRAM_CTRL_WRITE_FILL_PRIORITY_5_16THS, 0);
    apsram[id]->REG_0A8 = SET_BITFIELD(apsram[id]->REG_0A8, APSRAM_CTRL_WRITE_FILL_PRIORITY_6_16THS, 0);
    apsram[id]->REG_0A8 = SET_BITFIELD(apsram[id]->REG_0A8, APSRAM_CTRL_WRITE_FILL_PRIORITY_7_16THS, 0);
    apsram[id]->REG_118 = SET_BITFIELD(apsram[id]->REG_118, APSRAM_CTRL_WRITE_FILL_PRIORITY_8_16THS, 0);
    apsram[id]->REG_118 = SET_BITFIELD(apsram[id]->REG_118, APSRAM_CTRL_WRITE_FILL_PRIORITY_9_16THS, 0);
    apsram[id]->REG_118 = SET_BITFIELD(apsram[id]->REG_118, APSRAM_CTRL_WRITE_FILL_PRIORITY_10_16THS, 0);
    apsram[id]->REG_118 = SET_BITFIELD(apsram[id]->REG_118, APSRAM_CTRL_WRITE_FILL_PRIORITY_11_16THS, 0);

    apsram[id]->REG_064 = SET_BITFIELD(apsram[id]->REG_064, APSRAM_CTRL_TURN_LIMIT, 0x3f);
    apsram[id]->REG_064 = SET_BITFIELD(apsram[id]->REG_064, APSRAM_CTRL_TURN_PRIORITY, 0);
    apsram[id]->REG_064 = SET_BITFIELD(apsram[id]->REG_064, APSRAM_CTRL_HIT_LIMIT, 0x3f);

    apsram[id]->REG_0A4 = SET_BITFIELD(apsram[id]->REG_0A4, APSRAM_CTRL_RD_QOS0_PRIORITY, 0x0);
    apsram[id]->REG_150 = SET_BITFIELD(apsram[id]->REG_150, APSRAM_CTRL_READ_TIMEOUT_PRESCALAR, 4);
    apsram[id]->REG_154 = SET_BITFIELD(apsram[id]->REG_154, APSRAM_CTRL_BK_TIMEOUT_PRESCALAR, 4);

    APSRAM_TRACE(0, "id[%d] REG_004 : val = 0x%x", id, apsram[id]->REG_004);
    APSRAM_TRACE(0, "id[%d] REG_00C : val = 0x%x", id, apsram[id]->REG_00C);
    APSRAM_TRACE(0, "id[%d] REG_008 : val = 0x%x", id, apsram[id]->REG_008);
    APSRAM_TRACE(0, "id[%d] REG_090 : val = 0x%x", id, apsram[id]->REG_090);
    APSRAM_TRACE(0, "id[%d] REG_08C : val = 0x%x", id, apsram[id]->REG_08C);
    APSRAM_TRACE(0, "id[%d] REG_09C : val = 0x%x", id, apsram[id]->REG_09C);
}

void hal_apsram_set_timing(enum HAL_APSRAM_ID_T id, const struct APSRAM_DEVICE_TIMING_T *device_timing)
{
#ifndef AP_APSRAM_ENABLE
    apsram[id]->REG_044 = SET_BITFIELD(apsram[id]->REG_044, APSRAM_CTRL_T_RFI, device_timing->t_refi_pb);
    apsram[id]->REG_020 = SET_BITFIELD(apsram[id]->REG_020, APSRAM_CTRL_T_RCD, device_timing->t_rcd_wr);

    apsram[id]->REG_024 = SET_BITFIELD(apsram[id]->REG_024, APSRAM_CTRL_T_RTP, device_timing->t_rtp);
    apsram[id]->REG_028 = SET_BITFIELD(apsram[id]->REG_028, APSRAM_CTRL_T_RRD, device_timing->t_rrd);
    apsram[id]->REG_028 = SET_BITFIELD(apsram[id]->REG_028, APSRAM_CTRL_T_RRD_REF2N, device_timing->t_rrd_ref2n);
    apsram[id]->REG_028 = SET_BITFIELD(apsram[id]->REG_028, APSRAM_CTRL_T_RRD_REF, device_timing->t_rrd_ref);

    apsram[id]->REG_02C = SET_BITFIELD(apsram[id]->REG_02C, APSRAM_CTRL_T_WR, device_timing->t_wr);
    apsram[id]->REG_030 = SET_BITFIELD(apsram[id]->REG_030, APSRAM_CTRL_T_RAS, device_timing->t_ras);
    apsram[id]->REG_034 = SET_BITFIELD(apsram[id]->REG_034, APSRAM_CTRL_T_RP, device_timing->t_rp);
    apsram[id]->REG_038 = SET_BITFIELD(apsram[id]->REG_038, APSRAM_CTRL_T_RC, device_timing->t_ras + device_timing->t_rp);

    apsram[id]->REG_03C = SET_BITFIELD(apsram[id]->REG_03C, APSRAM_CTRL_T_RFC, device_timing->t_rfc + device_timing->t_ras + device_timing->t_rp);
    apsram[id]->REG_040 = SET_BITFIELD(apsram[id]->REG_040, APSRAM_CTRL_T_RFCI, device_timing->t_ras + device_timing->t_rp);

    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WESR, device_timing->t_wesr);
    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WEHR, device_timing->t_wehr);
    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WESW, device_timing->t_wesw);
    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WEHW, device_timing->t_wehw);

    apsram[id]->REG_04C = SET_BITFIELD(apsram[id]->REG_04C, APSRAM_CTRL_T_WTR, device_timing->t_wtr);
    apsram[id]->REG_050 = SET_BITFIELD(apsram[id]->REG_050, APSRAM_CTRL_T_RTW, device_timing->t_rtw);

    apsram[id]->REG_054 = SET_BITFIELD(apsram[id]->REG_054, APSRAM_CTRL_T_CK2DQ, device_timing->t_ck2dq);

    apsram[id]->REG_190 = SET_BITFIELD(apsram[id]->REG_190, APSRAM_CTRL_T_XP, device_timing->t_xp);
    apsram[id]->REG_190 = SET_BITFIELD(apsram[id]->REG_190, APSRAM_CTRL_T_SRX, device_timing->t_srx);
    apsram[id]->REG_194 = SET_BITFIELD(apsram[id]->REG_194, APSRAM_CTRL_T_XDPD, device_timing->t_xdpd);

    apsram[id]->REG_198 = SET_BITFIELD(apsram[id]->REG_198, APSRAM_CTRL_T_PD, device_timing->t_pd);
    apsram[id]->REG_198 = SET_BITFIELD(apsram[id]->REG_198, APSRAM_CTRL_T_SRF, device_timing->t_srf);
    apsram[id]->REG_19C = SET_BITFIELD(apsram[id]->REG_19C, APSRAM_CTRL_T_DPD, device_timing->t_dpd);
#endif
}

void hal_apsram_init_bypass(enum HAL_APSRAM_ID_T id)
{
    uint32_t val;

    apsram[id]->REG_108 |= APSRAM_CTRL_INIT_BYPASS;
    do {
        val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_RST_INIT_STATUS);
    } while (val != 3);
}

void hal_apsram_power_up(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
    uint32_t val;

    APSRAM_TRACE(0, "apsram open id[%d], apsram 0x%x, apsram_ddrv 0x%x", id, (uint32_t)apsram[id], (uint32_t)apsram_ddrv[id]);

    apsram[id]->REG_108 |= APSRAM_CTRL_PWR_UP_REQ;

    //x64 sel 128M
    if (apsram_cfg->apsram_size > APSRAM_SIZE_64M) {
        apsram[id]->REG_180 |= APSRAM_CTRL_BK_CCD_D_EN;
        apsram[id]->REG_180 = SET_BITFIELD(apsram[id]->REG_180, APSRAM_CTRL_T_CCD_D, 2);
    }

    do {
        val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_RST_INIT_STATUS);
    } while (val != 3);
}

void hal_apsram_init_complete(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_108 |= APSRAM_CTRL_INIT_DONE_REQ;
}

void hal_apsram_wakeup_dr(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_070 = (SET_BITFIELD(apsram[id]->REG_070, APSRAM_CTRL_REG_PDN, 1) | APSRAM_CTRL_REG_PDN_DR);
}

void hal_apsram_sleep_save(enum HAL_APSRAM_ID_T id, const struct APSRAM_CONFIG_T *apsram_cfg)
{
#ifdef CORE_SLEEP_POWER_DOWN
    uint32_t cnt = 0;
    uint32_t * ddrv = (uint32_t *)apsram_ddrv[id];

    //R44
    apsram_regs_ddrv[id][cnt++] = ddrv[0x44 / 4];
    //R100~R350
    for (int i = 0x100; i <= 0x350; i+=4) {
        apsram_regs_ddrv[id][cnt++] = ddrv[i / 4];
    }
    //R1100~R14F8
    for (int i = 0x1100; i <= 0x14F8; i+=4) {
        apsram_regs_ddrv[id][cnt++] = ddrv[i / 4];
    }
    //1Gb reg
    if (apsram_cfg->apsram_size >= APSRAM_SIZE_128M) {
        //R2100~R24F8
        for (int i = 0x2100; i <= 0x24F8; i+=4) {
            apsram_regs_ddrv[id][cnt++] = ddrv[i / 4];
        }
    }
    //2Gb reg
    if (apsram_cfg->apsram_size >= APSRAM_SIZE_256M) {
        //R3100~R34F8
        for (int i = 0x3100; i <= 0x34F8; i+=4) {
            apsram_regs_ddrv[id][cnt++] = ddrv[i / 4];
        }

        //R4100~R44F8
        for (int i = 0x4100; i <= 0x44F8; i+=4) {
            apsram_regs_ddrv[id][cnt++] = ddrv[i / 4];
        }
    }
    __DSB();
#endif
}

void hal_apsram_sleep_restore(enum HAL_APSRAM_ID_T id, const struct APSRAM_CONFIG_T *apsram_cfg)
{
#ifdef CORE_SLEEP_POWER_DOWN
    uint32_t cnt = 0;
    uint32_t * ddrv = (uint32_t *)apsram_ddrv[id];

    //R44
    ddrv[0x44 / 4] = apsram_regs_ddrv[id][cnt++];
    //R100~R350
    for (int i = 0x100; i <= 0x350; i+=4) {
        ddrv[i / 4] = apsram_regs_ddrv[id][cnt++];
    }
    //R1100~R14F8
    for (int i = 0x1100; i <= 0x14F8; i+=4) {
        ddrv[i / 4] = apsram_regs_ddrv[id][cnt++];
    }
    //1Gb reg
    if (apsram_cfg->apsram_size >= APSRAM_SIZE_128M) {
        //R2100~R24F8
        for (int i = 0x2100; i <= 0x24F8; i+=4) {
            ddrv[i / 4] = apsram_regs_ddrv[id][cnt++];
        }
    }

    if (apsram_cfg->apsram_size >= APSRAM_SIZE_256M) {
        //R3100~R34F8
        for (int i = 0x3100; i <= 0x34F8; i+=4) {
            ddrv[i / 4] = apsram_regs_ddrv[id][cnt++];
        }
        //R4100~R44F8
        for (int i = 0x4100; i <= 0x44F8; i+=4) {
            ddrv[i / 4] = apsram_regs_ddrv[id][cnt++];
        }
    }
    __DSB();
#endif
}

void hal_apsram_mc_sleep(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    uint32_t val;

#ifdef APSRAM_CLOCK_GATE_ENABLE
        hal_apsram_clk_gate_disable(id);
#endif

        hal_apsram_busy_wait(id);

#ifndef APSRAM_AUTO_LOW_POWER_ENABLE
        hal_apsram_set_cmd_sref(id);
#endif

    do {
        val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_CP_FSM_STATE);
    } while (val != APSRAM_CP_FSM_SREF_REFRESH);
}

void hal_apsram_mc_wakeup(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    hal_apsram_auto_lowpower_enable(id);

#ifdef APSRAM_CLOCK_GATE_ENABLE
    hal_apsram_clk_gate_enable(id);
#endif
}

/********************************* bist **************************************/
void hal_psram_bist_scan_dump(enum HAL_APSRAM_ID_T id, uint32_t bank)
{

}

void hal_psram_bist_scan(enum HAL_APSRAM_ID_T id, uint32_t bank)
{

}

void hal_psram_bist_match(enum HAL_APSRAM_ID_T id, uint32_t bank)
{

}

void hal_apsram_bist_test(enum HAL_APSRAM_ID_T id, uint32_t scan)
{
    if (scan == 1) {
        hal_psram_bist_scan(id, 0); //bank0
        hal_psram_bist_scan(id, 2); //bank1
        hal_psram_bist_scan(id, 4); //bank2
        hal_psram_bist_scan(id, 6); //bank3
        hal_psram_bist_scan(id, 8); //bank4
        hal_psram_bist_scan(id, 0xA); //bank5
        hal_psram_bist_scan(id, 0xC); //bank6
        hal_psram_bist_scan(id, 0xE); //bank7
    } else {
        hal_psram_bist_match(id, 0);
        hal_psram_bist_match(id, 2);
        hal_psram_bist_match(id, 4);
        hal_psram_bist_match(id, 6);
        hal_psram_bist_match(id, 8);
        hal_psram_bist_match(id, 0xA);
        hal_psram_bist_match(id, 0xC);
        hal_psram_bist_match(id, 0xE);
    }
}

void hal_apsram_bist(uint32_t scan)
{
    hal_apsram_bist_test(HAL_APSRAM_ID_0, scan);
#ifdef APSRAM1_CTRL_BASE
    hal_apsram_bist_test(HAL_APSRAM_ID_1, scan);
#endif
}

/********************************* driver **************************************/
void hal_apsram_mc_init(enum HAL_APSRAM_ID_T id, const struct APSRAM_DEVICE_CFG_T *device_cfg)
{
    apsram_ddrv[id]->REG_040 = device_cfg->repair;
}

void hal_apsram_remap_cfg(struct APSRAM_CONFIG_T *apsram_cfg)
{
#ifdef AP_APSRAM_ENABLE
    if (((apsram_cfg->apsram_data_bus == APSRAM_DATA_BUS_2X64) && (apsram_cfg->apsram_size > APSRAM_SIZE_64M)) ||
        ((apsram_cfg->apsram_data_bus != APSRAM_DATA_BUS_2X64) && (apsram_cfg->apsram_size > APSRAM_SIZE_128M))) {
        hal_cmu_apsram_remap_cfg(0);
    }
#elif defined(NO_APSRAM1)
    if ((apsram_cfg->apsram_data_bus != APSRAM_DATA_BUS_2X64) && (apsram_cfg->apsram_size > APSRAM_SIZE_32M)) {
        if (apsram_cfg->apsram_size == APSRAM_SIZE_64M) {
            hal_cmu_apsram_remap_cfg(1);
        } else {
            hal_cmu_apsram_remap_cfg(2);
        }

    }
#else
    if ((apsram_cfg->apsram_data_bus != APSRAM_DATA_BUS_2X64) && (apsram_cfg->apsram_size > APSRAM_SIZE_32M)) {
        hal_cmu_apsram_remap_cfg(4);
    }
#endif
}

void hal_apsram_mc_set_freq(uint32_t clk)
{
    hal_cmu_apsram0_set_freq(clk);
#ifdef APSRAM1_CTRL_BASE
    hal_cmu_apsram1_set_freq(clk);
#endif
}

void hal_apsram_device_init(enum HAL_APSRAM_ID_T id, uint32_t apsram_size, const struct APSRAM_DEVICE_CFG_T *device_cfg)
{
    hal_apsram_ddrv_init(id, apsram_size, device_cfg);
}

void hal_apsram_ctrl_reset(void)
{
}

void hal_apsram_get_eid(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg, uint32_t * eid)
{
}

void hal_apsram_monitor_start(enum HAL_APSRAM_ID_T id)
{
    hal_cmu_apsram_clock_gate_disable();
    hal_apsram_clk_gate_disable(id);

    apsram[id]->REG_200 = (APSRAM_CTRL_PMU_MONITOR_START | APSRAM_CTRL_PMU_MONITOR_START_1);
    apsram[id]->REG_234 = SET_BITFIELD(apsram[id]->REG_234, APSRAM_CTRL_SEL_ID_S0, 7);
    apsram[id]->REG_238 = SET_BITFIELD(apsram[id]->REG_238, APSRAM_CTRL_SEL_ID_S1, 7);
    apsram[id]->REG_224 = SET_BITFIELD(apsram[id]->REG_224, APSRAM_CTRL_SEL_ID0_MONITOR_S0, 0x1FFFF);
    apsram[id]->REG_228 = SET_BITFIELD(apsram[id]->REG_228, APSRAM_CTRL_SEL_ID1_MONITOR_S0, 0x1FFFF);
    apsram[id]->REG_22C = SET_BITFIELD(apsram[id]->REG_22C, APSRAM_CTRL_SEL_ID2_MONITOR_S0, 0x1FFFF);
    apsram[id]->REG_230 = SET_BITFIELD(apsram[id]->REG_230, APSRAM_CTRL_SEL_ID3_MONITOR_S0, 0x1FFFF);
    apsram[id]->REG_260 = SET_BITFIELD(apsram[id]->REG_260, APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S0, 0x1FFFF);
    apsram[id]->REG_264 = SET_BITFIELD(apsram[id]->REG_264, APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S0, 0x1FFFF);
    apsram[id]->REG_268 = SET_BITFIELD(apsram[id]->REG_268, APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S0, 0x1FFFF);
    apsram[id]->REG_26C = SET_BITFIELD(apsram[id]->REG_26C, APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S0, 0x1FFFF);

    apsram[id]->REG_23C = SET_BITFIELD(apsram[id]->REG_23C, APSRAM_CTRL_SEL_ID0_MONITOR_S1, 0x1FFFF);
    apsram[id]->REG_240 = SET_BITFIELD(apsram[id]->REG_240, APSRAM_CTRL_SEL_ID1_MONITOR_S1, 0x1FFFF);
    apsram[id]->REG_244 = SET_BITFIELD(apsram[id]->REG_244, APSRAM_CTRL_SEL_ID2_MONITOR_S1, 0x1FFFF);
    apsram[id]->REG_248 = SET_BITFIELD(apsram[id]->REG_248, APSRAM_CTRL_SEL_ID3_MONITOR_S1, 0x1FFFF);
    apsram[id]->REG_270 = SET_BITFIELD(apsram[id]->REG_270, APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S1, 0x1FFFF);
    apsram[id]->REG_274 = SET_BITFIELD(apsram[id]->REG_274, APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S1, 0x1FFFF);
    apsram[id]->REG_278 = SET_BITFIELD(apsram[id]->REG_278, APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S1, 0x1FFFF);
    apsram[id]->REG_27C = SET_BITFIELD(apsram[id]->REG_27C, APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S1, 0x1FFFF);
}

void hal_apsram_monitor_end(enum HAL_APSRAM_ID_T id)
{
    uint32_t total_clk_0, total_clk_1;
    uint32_t wr_byte_0, wr_byte_1;
    uint32_t rd_byte_0, rd_byte_1;

    apsram[id]->REG_200 = (APSRAM_CTRL_PMU_MONITOR_END | APSRAM_CTRL_PMU_MONITOR_END_1);
    total_clk_0 = apsram[id]->REG_20C;
    total_clk_1 = apsram[id]->REG_218;

    wr_byte_0 = apsram[id]->REG_210;
    wr_byte_1 = apsram[id]->REG_21C;

    rd_byte_0 = apsram[id]->REG_214;
    rd_byte_1 = apsram[id]->REG_220;

    hal_apsram_clk_gate_enable(id);
    hal_cmu_apsram_clock_gate_enable();

    APSRAM_TRACE(0, "pmu monitor: total cycle, s0 = %d , s1 = %d", total_clk_0, total_clk_1);
    APSRAM_TRACE(0, "pmu monitor: total wr data byte0 = 0x%x, byte1 = 0x%x", wr_byte_0, wr_byte_1);
    APSRAM_TRACE(0, "pmu monitor: total rd data byte0 = 0x%x, byte1 = 0x%x", rd_byte_0, rd_byte_1);
}

void hal_apsram_set_rx_mode_calib(enum HAL_APSRAM_ID_T id)
{
}
void hal_apsram_save_calib_info(enum HAL_APSRAM_ID_T id, enum APSRAM_DYN_FREQ_ID_T freq_id)
{
}

#endif

