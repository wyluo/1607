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
#if defined(CHIP_HAS_APSRAM) && (CHIP_APSRAM_CTRL_VER == 2)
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
#include "reg_apsram_v2.h"
#include "hal_cmu.h"
#include "plat_addr_map.h"
#include "apsram_drv.h"

#define APSRAM_QUEUE_IDLE_TIME_US           (10)
#define APSRAM_RX_DQS_NUMBER                APSRAM_RX_8_DQS
#define APSRAM_USE_RCLK                     0
#define APSRAM_RX_DQS_MIN                   0
#define APSRAM_RX_DQS_MAX                   0xF
#define APSRAM_RX_MODE_SLEEP                0
#define APSRAM_RX_MODE_CALIB                2

#define APSRAM_SCAN_REG_CNTS                (132)
#define APSRAM_MC_REG_CNTS                  (4)

#define APSRAM_ALL_BANK_REFRESH
#define APSRAM_CLOCK_GATE_ENABLE
// #define APSRAM_AUTO_LOW_POWER_ENABLE
#define APSRAM_HIGH_PERFORMANCE_MODE
// #define APSRAM_DYN_FP_SUPPORT

#define APSRAM_SPEED_0                      APSRAM_SPEED
#ifdef APSRAM_DYN_FP_SUPPORT
#define APSRAM_DYN_FREQ_EN                  (1)
#define APSRAM_SPEED_1                      (250)
#else
#define APSRAM_DYN_FREQ_EN                  (0)
#define APSRAM_SPEED_1                      (0)
#endif

#ifndef APSRAM_MC_BASE
#define APSRAM_MC_BASE                      (APSRAM_CTRL_BASE + 0x4000)
#endif
#ifndef APSRAM_SCAN_BASE
#define APSRAM_SCAN_BASE                    (APSRAM_CTRL_BASE + 0x8000)
#endif

#ifdef APSRAM_2X64_MODE
#ifndef APSRAM1_MC_BASE
#define APSRAM1_MC_BASE                     (APSRAM_CTRL_BASE + 0x6000)
#endif
#ifndef APSRAM1_SCAN_BASE
#define APSRAM1_SCAN_BASE                   (APSRAM_CTRL_BASE + 0xA000)
#endif
#endif

#ifdef APSRAM1_CTRL_BASE
#ifndef APSRAM1_MC_BASE
#define APSRAM1_MC_BASE                     (APSRAM1_CTRL_BASE + 0x4000)
#endif
#ifndef APSRAM1_SCAN_BASE
#define APSRAM1_SCAN_BASE                   (APSRAM1_CTRL_BASE + 0x8000)
#endif
#endif
#define APSRAM_CTRL_REG_CNTS                (4)

static struct APSRAM_CTRL_T *const apsram[HAL_APSRAM_ID_QTY] = {
    (struct APSRAM_CTRL_T *)APSRAM_CTRL_BASE,
#ifdef APSRAM1_CTRL_BASE
    (struct APSRAM_CTRL_T *)APSRAM1_CTRL_BASE,
#endif
};

POSSIBLY_UNUSED
static struct APSRAM_MC_T *const apsram_mc[HAL_APSRAM_ID_QTY] = {
    (struct APSRAM_MC_T *)APSRAM_MC_BASE,
#ifdef APSRAM1_MC_BASE
    (struct APSRAM_MC_T *)APSRAM1_MC_BASE,
#endif
};

static struct APSRAM_SCAN_T *const apsram_scan[HAL_APSRAM_ID_QTY] = {
    (struct APSRAM_SCAN_T *)APSRAM_SCAN_BASE,
#ifdef APSRAM1_SCAN_BASE
    (struct APSRAM_SCAN_T *)APSRAM1_SCAN_BASE,
#endif
};

BOOT_DATA_LOC struct APSRAM_CTRL_CFG_T apsram_ctrl_cfg = {
    .apsram_dqs_num = APSRAM_RX_DQS_NUMBER,
    .use_rclk = APSRAM_USE_RCLK,
    .rclk_dqs_min = APSRAM_RX_DQS_MIN,
    .rclk_dqs_max = APSRAM_RX_DQS_MAX,
    .calib_use_xdma = 1,
    .dyn_freq_en = APSRAM_DYN_FREQ_EN,
    .apsram_dyn_freq[0] = APSRAM_SPEED_0,
    .apsram_dyn_freq[1] = APSRAM_SPEED_1,
};

#ifdef APSRAM_DYN_FP_SUPPORT
SRAM_BSS_LOC struct APSRAM_DYN_FP_CFG_T dyn_fp_cfg[HAL_APSRAM_ID_QTY][2];
SRAM_BSS_LOC uint8_t dyn_fp_sts[HAL_APSRAM_ID_QTY];
#endif

#ifdef CORE_SLEEP_POWER_DOWN
SRAM_BSS_LOC uint32_t apsram_regs_scan[HAL_APSRAM_ID_QTY][APSRAM_SCAN_REG_CNTS];
SRAM_BSS_LOC uint32_t apsram_regs_mc[HAL_APSRAM_ID_QTY][APSRAM_MC_REG_CNTS];
SRAM_BSS_LOC uint32_t rx_dqs[HAL_APSRAM_ID_QTY][APSRAM_CTRL_REG_CNTS];
SRAM_BSS_LOC volatile uint32_t check_scan_val[2];
#endif

/********************************* hal **************************************/
void hal_apsram_write_fifo(enum HAL_APSRAM_ID_T id, uint32_t val)
{
    apsram_scan[id]->REG_230 = val;
    hal_sys_timer_delay_us(12);
}

void hal_apsram_read_fifo(enum HAL_APSRAM_ID_T id, uint32_t *val)
{
    *val = apsram_scan[id]->REG_230;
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

void hal_apsram_bus_halt_disable(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_094 &= ~APSRAM_CTRL_BUS_HALT_EN;
    while (GET_BITFIELD(apsram[id]->REG_094, APSRAM_CTRL_BUS_HALT_STS) != 0);
}

void hal_apsram_bus_halt_enable(enum HAL_APSRAM_ID_T id)
{
    uint32_t status;
    uint32_t start_time;

    while(1) {
        apsram[id]->REG_094 |= APSRAM_CTRL_BUS_HALT_EN;
        start_time = hal_sys_timer_get();
        do {
            status = GET_BITFIELD(apsram[id]->REG_094, APSRAM_CTRL_BUS_HALT_STS);
            if (status == 3) {
                hal_apsram_wait_write_buffer_empty(id);
                hal_apsram_wb_busy_wait(id);
                hal_apsram_busy_wait(id);
                return;
            }
        } while (hal_sys_timer_get() - start_time < MS_TO_TICKS(3));

        hal_apsram_bus_halt_disable(id);
    }
}

void hal_apsram_scan_wait(enum HAL_APSRAM_ID_T id)
{
#ifdef SIMU
    hal_sys_timer_delay_us(2000);
#else
    // wait apsram scan done
    do {
        hal_sys_timer_delay_us(1);
    } while (apsram_scan[id]->REG_220 != 0x410);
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

void hal_apsram_auto_lowpower_enable(enum HAL_APSRAM_ID_T id)
{
    uint32_t val;

#ifdef APSRAM_AUTO_LOW_POWER_ENABLE
    val = apsram[id]->REG_004;
    val |= (APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE | APSRAM_CTRL_AUTOWAKEUP_EN);
    apsram[id]->REG_004 = val;
#else
    val = apsram[id]->REG_004;
    val &= ~(APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE | APSRAM_CTRL_ENTRY_SLEEP_IDLE);
    apsram[id]->REG_004 = val;
#endif
    apsram[id]->REG_060 = APSRAM_CTRL_QUEUE_IDLE_CYCLE(APSRAM_SPEED * APSRAM_QUEUE_IDLE_TIME_US);
}

void hal_apsram_auto_lowpower_disable(enum HAL_APSRAM_ID_T id)
{
    uint32_t val;

    val = apsram[id]->REG_004;
    val &= ~(APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE | APSRAM_CTRL_ENTRY_SLEEP_IDLE);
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

void hal_apsram_mr_write(enum HAL_APSRAM_ID_T id, enum APSRAM_MR_CFG_T mr, const struct APSRAM_MR_T * mr_val)
{
    uint32_t val;

    switch (mr)
    {
    case APSRAM_MR_0:
        val = mr_val->mr0 << 24;
        break;
    case APSRAM_MR_1:
        val = (mr_val->mr0 << 24 | mr_val->mr1 << 16);
        break;
    case APSRAM_MR_2:
        val = (mr_val->mr0 << 24 | mr_val->mr1 << 16 | mr_val->mr2 << 8);
        break;

    default:
        val = (mr_val->mr0 << 24 | mr_val->mr1 << 16 | mr_val->mr2 << 8 | mr_val->mr3);
        break;
    }

    APSRAM_TRACE(0, "set mr:%d = 0x%x", mr, val);

    hal_apsram_write_fifo(id, val);
}

void hal_apsram_mr_read(enum HAL_APSRAM_ID_T id, uint32_t *val)
{
    apsram[id]->REG_108 |= APSRAM_CTRL_EN_CLK_DR;
    hal_sys_timer_delay_us(1);
    apsram_scan[id]->REG_220 = 0x430;
    hal_sys_timer_delay_us(200);

    hal_apsram_read_fifo(id, val);
    apsram[id]->REG_108 &= ~APSRAM_CTRL_EN_CLK_DR;
}

void hal_apsram_mr_set(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
    uint32_t val;

    //disable apsram auto low power
    hal_apsram_auto_lowpower_disable(id);

    hal_apsram_mr_read(id, &val);
    APSRAM_TRACE(0, "get mr = 0x%x", val);

    //set mr0
    hal_apsram_mr_write(id, APSRAM_MR_0, apsram_cfg->mr_cfg);

    //set mr2
    // hal_apsram_mr_write(id, APSRAM_MR_2, apsram_cfg->mr_cfg);

    hal_sys_timer_delay_us(500);
    hal_apsram_mr_read(id, &val);
    APSRAM_TRACE(0, "get mr = 0x%x", val);

#ifdef APSRAM_AUTO_LOW_POWER_ENABLE
    hal_apsram_auto_lowpower_enable(id);
#endif
}

void hal_apsram_set_txclk_dly(enum HAL_APSRAM_ID_T id, uint16_t val)
{
    apsram[id]->REG_0D0 = SET_BITFIELD(apsram[id]->REG_0D0, APSRAM_CTRL_REG_APSRAM_TX_DLY_SEL_0, val);
}

void hal_apsram_set_rx_mode(enum HAL_APSRAM_ID_T id, uint32_t val)
{
    apsram[id]->REG_068 = SET_BITFIELD(apsram[id]->REG_068, APSRAM_CTRL_RX_MODE, val);
}

void hal_apsram_set_rxclk_sel_dly(enum HAL_APSRAM_ID_T id, uint8_t use_rclk)
{
    //set rx dly dqs,or sel dram dly dqs(no dly)
    apsram[id]->REG_068 |= APSRAM_CTRL_RX_CLK_SEL;
    // apsram[id]->REG_0CC &= ~APSRAM_CTRL_RX_DLY_IGNORE;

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
    switch (rx_sel) {
    case APSRAM_RX_DQS_SEL0:
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL0, val);
        break;
    case APSRAM_RX_DQS_SEL1:
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL1, val);
        break;
    case APSRAM_RX_DQS_SEL2:
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL2, val);
        break;
    case APSRAM_RX_DQS_SEL3:
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL3, val);
        break;
    case APSRAM_RX_DQS_SEL4:
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL4, val);
        break;
    case APSRAM_RX_DQS_SEL5:
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL5, val);
        break;
    case APSRAM_RX_DQS_SEL6:
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL6, val);
        break;
    case APSRAM_RX_DQS_SEL7:
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL7, val);
        break;
    case APSRAM_RX_DQS_SEL_ALL:
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL0, val);
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL1, val);
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL2, val);
        apsram[id]->REG_078 = SET_BITFIELD(apsram[id]->REG_078, APSRAM_CTRL_RX_DLY_SEL3, val);
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL4, val);
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL5, val);
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL6, val);
        apsram[id]->REG_07C = SET_BITFIELD(apsram[id]->REG_07C, APSRAM_CTRL_RX_DLY_SEL7, val);
        break;
    default:
        break;
    }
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

void hal_apsram_mc_init(enum HAL_APSRAM_ID_T id, const struct APSRAM_DEVICE_CFG_T *device_cfg)
{
    //close repair and mapping
#ifdef SIMU
    apsram_mc[id]->REG_020 = device_cfg->repair;
    hal_sys_timer_delay_us(1);
#endif // DEBUG
}

void hal_apsram_ctrl_init(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
#ifdef APSRAM_CLOCK_GATE_ENABLE
    hal_apsram_clock_set_mode(id, false);
#endif
    //apsram address decode
    apsram[id]->REG_010 = APSRAM_CTRL_ADDRESS_DECODE(0) |
        APSRAM_CTRL_STRIPE_DECODE(6) | APSRAM_CTRL_SUB_PAGE_RANGE;
    apsram[id]->REG_004 |= APSRAM_CTRL_REF_BANK_REORDER;

#ifndef APSRAM_HIGH_PERFORMANCE_MODE
    apsram[id]->REG_000 &= ~(APSRAM_CTRL_BK_INTERLEAVE_EN | APSRAM_CTRL_RD_OUT_OF_ORDER_EN);
    // apsram[id]->REG_000 &= ~APSRAM_CTRL_ALIGN_BL_EN;
#endif

#ifdef APSRAM_ALL_BANK_REFRESH
    apsram[id]->REG_004 &= ~APSRAM_CTRL_PER_BANK_REFRESH;
#endif
    // apsram[id]->REG_008 = SET_BITFIELD(apsram[id]->REG_008, APSRAM_CTRL_SNP_HIT_HALT_EN, 3);
    apsram[id]->REG_008 |= APSRAM_CTRL_WB_BYPASS;

    //apsram turn limit
    // apsram[id]->REG_064 = APSRAM_CTRL_TURN_LIMIT(0xF);
    // apsram[id]->REG_000 = SET_BITFIELD(apsram[id]->REG_000, APSRAM_CTRL_BURST_LENGTH, 0);
    if (apsram_cfg->apsram_data_bus == APSRAM_DATA_BUS_2X64) {
        apsram[id]->REG_000 = SET_BITFIELD(apsram[id]->REG_000, APSRAM_CTRL_MEMORY_WIDTH, 3);
        apsram[id]->REG_00C = SET_BITFIELD(apsram[id]->REG_00C, APSRAM_CTRL_COLUMN_BITS, 3);
        apsram[id]->REG_010 = SET_BITFIELD(apsram[id]->REG_010, APSRAM_CTRL_STRIPE_DECODE, 1);
    }

    apsram[id]->REG_068 |= APSRAM_CTRL_RX_POS_NEG_SEL;
    apsram[id]->REG_068 = SET_BITFIELD(apsram[id]->REG_068, APSRAM_CTRL_RX_MODE, APSRAM_RX_MODE_SLEEP);
}

void hal_apsram_scan_init(enum HAL_APSRAM_ID_T id, const struct APSRAM_DEVICE_CFG_T *device_cfg)
{
    apsram_scan[id]->REG_210 = device_cfg->crc_val;
    hal_sys_timer_delay_us(500);

    if (device_cfg->device_ver[id] == APSRAM_DEVICE_VERSION_A1) {
        apsram_scan[id]->REG_244 = 0x8000001;
    } else if (device_cfg->device_ver[id] == APSRAM_DEVICE_VERSION_A3) {
        apsram_scan[id]->REG_24C = 0x00800000;
    }
    apsram_scan[id]->REG_220 |= device_cfg->turn_on_soft;
    hal_sys_timer_delay_us(500);

    // apsram_scan[id]->REG_210 = device_cfg->crc_val;
    // hal_sys_timer_delay_us(1);
    // hal_sys_timer_delay_us(200);
    // apsram_scan[id]->REG_220 = device_cfg->turn_on_soft;
    // hal_sys_timer_delay_us(200);

    hal_apsram_scan_wait(id);
    APSRAM_TRACE(0, "id[%d] REG_220 : val = 0x%x", id, apsram_scan[id]->REG_220);
    hal_sys_timer_delay_us(200);
}

void hal_apsram_set_timing(enum HAL_APSRAM_ID_T id, const struct APSRAM_DEVICE_TIMING_T *device_timing)
{
    apsram[id]->REG_044 = SET_BITFIELD(apsram[id]->REG_044, APSRAM_CTRL_T_RFI, device_timing->t_refi_pb);

    apsram[id]->REG_020 = SET_BITFIELD(apsram[id]->REG_020, APSRAM_CTRL_T_RCD_WR, device_timing->t_rcd_wr + device_timing->t_wesr - 1);
    apsram[id]->REG_020 = SET_BITFIELD(apsram[id]->REG_020, APSRAM_CTRL_T_RCD_RD, device_timing->t_rcd_rd + device_timing->t_wesr - 1);

    apsram[id]->REG_024 = SET_BITFIELD(apsram[id]->REG_024, APSRAM_CTRL_T_RTP, device_timing->t_rtp);
    apsram[id]->REG_028 = SET_BITFIELD(apsram[id]->REG_028, APSRAM_CTRL_T_RRD, 2);
    apsram[id]->REG_028 = SET_BITFIELD(apsram[id]->REG_028, APSRAM_CTRL_T_RRD_REF2N, device_timing->t_rrd_ref2n);

    apsram[id]->REG_02C = SET_BITFIELD(apsram[id]->REG_02C, APSRAM_CTRL_T_WR, device_timing->t_wr);
    apsram[id]->REG_030 = SET_BITFIELD(apsram[id]->REG_030, APSRAM_CTRL_T_RAS, device_timing->t_ras);
    apsram[id]->REG_034 = SET_BITFIELD(apsram[id]->REG_034, APSRAM_CTRL_T_RP, device_timing->t_rp);
    apsram[id]->REG_038 = SET_BITFIELD(apsram[id]->REG_038, APSRAM_CTRL_T_RC, device_timing->t_rc);

    apsram[id]->REG_03C = SET_BITFIELD(apsram[id]->REG_03C, APSRAM_CTRL_T_RFC, device_timing->t_rfc);
    apsram[id]->REG_040 = SET_BITFIELD(apsram[id]->REG_040, APSRAM_CTRL_T_RFCI, device_timing->t_rfci);

    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WESR, device_timing->t_wesr);
    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WEHR, device_timing->t_wehr);
    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WESW, device_timing->t_wesw);
    apsram[id]->REG_048 = SET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WEHW, device_timing->t_wehw);

    apsram[id]->REG_04C = SET_BITFIELD(apsram[id]->REG_04C, APSRAM_CTRL_T_WTR, device_timing->t_wtr);
    apsram[id]->REG_050 = SET_BITFIELD(apsram[id]->REG_050, APSRAM_CTRL_T_RTW, device_timing->t_rtw);

    apsram[id]->REG_054 = SET_BITFIELD(apsram[id]->REG_054, APSRAM_CTRL_T_CK2DQ, device_timing->t_ck2dq + 2);

    apsram[id]->REG_058 = SET_BITFIELD(apsram[id]->REG_058, APSRAM_CTRL_T_XP, device_timing->t_xp);
    apsram[id]->REG_058 = SET_BITFIELD(apsram[id]->REG_058, APSRAM_CTRL_T_SRX, device_timing->t_srx);
    apsram[id]->REG_058 = SET_BITFIELD(apsram[id]->REG_058, APSRAM_CTRL_T_XDPD, device_timing->t_xdpd);

    apsram[id]->REG_05C = SET_BITFIELD(apsram[id]->REG_05C, APSRAM_CTRL_T_PD, device_timing->t_pd);
    apsram[id]->REG_05C = SET_BITFIELD(apsram[id]->REG_05C, APSRAM_CTRL_T_SRF, device_timing->t_srf);
    apsram[id]->REG_05C = SET_BITFIELD(apsram[id]->REG_05C, APSRAM_CTRL_T_DPD, device_timing->t_dpd);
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

    APSRAM_TRACE(0, "apsram open id[%d], apsram 0x%x, apsram_mc 0x%x, apsram_scan 0x%x,",
        id, (uint32_t)apsram[id], (uint32_t)apsram_mc[id], (uint32_t)apsram_scan[id]);

    apsram[id]->REG_108 |= APSRAM_CTRL_PWR_UP_REQ;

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
    // volatile uint32_t check_val[2];
    uint32_t * scan = (uint32_t *)apsram_scan[id];
    uint32_t * mc = (uint32_t *)apsram_mc[id];

    for (int i = 0; i < APSRAM_SCAN_REG_CNTS; i++) {
        apsram_regs_scan[id][i] = scan[i];
    }
    for (int i = 0; i < APSRAM_MC_REG_CNTS; i++) {
        apsram_regs_mc[id][i] = mc[i];
    }

    rx_dqs[id][cnt++] = apsram[id]->REG_068;
    rx_dqs[id][cnt++] = apsram[id]->REG_078;
    rx_dqs[id][cnt++] = apsram[id]->REG_07C;
    rx_dqs[id][cnt++] = apsram[id]->REG_0D0;
    __DSB();
#endif
}

void hal_apsram_sleep_restore(enum HAL_APSRAM_ID_T id, const struct APSRAM_CONFIG_T *apsram_cfg)
{
#ifdef CORE_SLEEP_POWER_DOWN
    uint32_t cnt = 0;
    bool cdc_flag;
    uint32_t * scan = (uint32_t *)apsram_scan[id];
    uint32_t * mc = (uint32_t *)apsram_mc[id];

    for (int i = 0; i < APSRAM_SCAN_REG_CNTS; i++) {
        scan[i] = apsram_regs_scan[id][i];
    }

    check_scan_val[id] = 0;
    do
    {
        cdc_flag = false;
        for (int i = 0; i < APSRAM_SCAN_REG_CNTS; i++) {
            if (scan[i] != apsram_regs_scan[id][i]) {
                cdc_flag = true;
                scan[i] = apsram_regs_scan[id][i];
            }
        }
        check_scan_val[id]++;
    } while (cdc_flag);

    for (int i = 0; i < APSRAM_MC_REG_CNTS; i++) {
        mc[i] = apsram_regs_mc[id][i];
    }

    apsram[id]->REG_068 = rx_dqs[id][cnt++];
    apsram[id]->REG_078 = rx_dqs[id][cnt++];
    apsram[id]->REG_07C = rx_dqs[id][cnt++];
    apsram[id]->REG_0D0 = rx_dqs[id][cnt++];
    __DSB();
#endif
}

void hal_apsram_get_device_cfg(enum HAL_APSRAM_ID_T id, struct APSRAM_DEVICE_CFG_T *device_cfg)
{
    device_cfg->repair = apsram_mc[id]->REG_020;
}

void hal_apsram_get_device_timing(enum HAL_APSRAM_ID_T id, struct APSRAM_DEVICE_TIMING_T *device_timing)
{
    device_timing->t_refi_ab = GET_BITFIELD(apsram[id]->REG_044, APSRAM_CTRL_T_RFI);
    device_timing->t_refi_pb = GET_BITFIELD(apsram[id]->REG_044, APSRAM_CTRL_T_RFI);
    device_timing->t_rcd_wr = GET_BITFIELD(apsram[id]->REG_020, APSRAM_CTRL_T_RCD_WR);
    device_timing->t_rcd_rd = GET_BITFIELD(apsram[id]->REG_020, APSRAM_CTRL_T_RCD_RD);
    device_timing->t_rtp = GET_BITFIELD(apsram[id]->REG_024, APSRAM_CTRL_T_RTP);
    device_timing->t_rrd_ref2n = GET_BITFIELD(apsram[id]->REG_028, APSRAM_CTRL_T_RRD_REF2N);
    device_timing->t_wr = GET_BITFIELD(apsram[id]->REG_02C, APSRAM_CTRL_T_WR);
    device_timing->t_ras = GET_BITFIELD(apsram[id]->REG_030, APSRAM_CTRL_T_RAS);
    device_timing->t_rp = GET_BITFIELD(apsram[id]->REG_034, APSRAM_CTRL_T_RP);
    device_timing->t_rc = GET_BITFIELD(apsram[id]->REG_038, APSRAM_CTRL_T_RC);
    device_timing->t_rfc = GET_BITFIELD(apsram[id]->REG_03C, APSRAM_CTRL_T_RFC);
    device_timing->t_rfci = GET_BITFIELD(apsram[id]->REG_040, APSRAM_CTRL_T_RFCI);
    device_timing->t_wesr = GET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WESR);
    device_timing->t_wehr = GET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WEHR);
    device_timing->t_wesw = GET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WESW);
    device_timing->t_wehw = GET_BITFIELD(apsram[id]->REG_048, APSRAM_CTRL_T_WEHW);
    device_timing->t_wtr = GET_BITFIELD(apsram[id]->REG_04C, APSRAM_CTRL_T_WTR);
    device_timing->t_rtw = GET_BITFIELD(apsram[id]->REG_050, APSRAM_CTRL_T_RTW);
    device_timing->t_ck2dq= GET_BITFIELD(apsram[id]->REG_054, APSRAM_CTRL_T_CK2DQ);
    device_timing->t_xp = GET_BITFIELD(apsram[id]->REG_058, APSRAM_CTRL_T_XP);
    device_timing->t_srx = GET_BITFIELD(apsram[id]->REG_058, APSRAM_CTRL_T_SRX);
    device_timing->t_xdpd = GET_BITFIELD(apsram[id]->REG_058, APSRAM_CTRL_T_XDPD);
    device_timing->t_pd = GET_BITFIELD(apsram[id]->REG_05C, APSRAM_CTRL_T_PD);
    device_timing->t_srf = GET_BITFIELD(apsram[id]->REG_05C, APSRAM_CTRL_T_SRF);
    device_timing->t_dpd = GET_BITFIELD(apsram[id]->REG_05C, APSRAM_CTRL_T_DPD);
}

void hal_apsram_mc_sleep(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    uint32_t val;

    if (0) {
#ifdef CORE_SLEEP_POWER_DOWN
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_apsram_clk_gate_disable(id);
        hal_apsram_auto_entry_sleep_disable(id);
        hal_sys_timer_delay_us(2);
        hal_apsram_set_cmd_nop(id);
        do {
            val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_CP_FSM_STATE);
        } while (val != APSRAM_CP_FSM_READY);

        hal_sys_timer_delay_us(10);
        hal_apsram_busy_wait(id);
        // hal_apsram_set_cmd_sref(id);
        apsram[id]->REG_004 |= APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE;
#endif
    } else {
        hal_apsram_busy_wait(id);

#ifdef APSRAM_CLOCK_GATE_ENABLE
        hal_apsram_clk_gate_disable(id);
#endif

#ifndef APSRAM_AUTO_LOW_POWER_ENABLE
        apsram[id]->REG_004 |= (APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE | APSRAM_CTRL_AUTOWAKEUP_EN);
#endif
    }

    do {
        val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_CP_FSM_STATE);
    } while (val != APSRAM_CP_FSM_SREF_REFRESH);

    hal_apsram_set_rx_mode(id, APSRAM_RX_MODE_SLEEP);
}

void hal_apsram_mc_wakeup(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    uint32_t val;

    hal_apsram_auto_entry_sleep_disable(id);
    hal_sys_timer_delay_us(2);
    hal_apsram_set_cmd_nop(id);
    do {
        val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_CP_FSM_STATE);
    } while (val != APSRAM_CP_FSM_READY);

    hal_apsram_set_rx_mode(id, APSRAM_RX_MODE_CALIB);
    __DSB();

    hal_apsram_auto_lowpower_enable(id);
#ifdef APSRAM_CLOCK_GATE_ENABLE
    hal_apsram_clk_gate_enable(id);
#endif

#if defined(APSRAM_DYN_FP_SUPPORT) && defined(CORE_SLEEP_POWER_DOWN)
    if (dyn_fp_sts[id] == 1) {
        hal_apsram_dyn_freq_select(id, APSRAM_DYN_FREQ_ID_1);
    }
#endif
}

/********************************* bist **************************************/
void hal_psram_bist_scan_dump(enum HAL_APSRAM_ID_T id, uint32_t bank)
{
    APSRAM_TRACE(1,"APSRAM BIST SCAN DUMP TEST");
    apsram_mc[id]->REG_030 = 0x80000000; //clrea :bit31, bit16~17
    apsram_mc[id]->REG_038 = 0xff0fff;
    apsram_mc[id]->REG_048 = (0x80000000 | (bank << 12)); // bank:bit12~bit15

    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x40D;
    apsram_mc[id]->REG_04C = 0x240001;
    apsram_mc[id]->REG_04C = 0x820;
    apsram_mc[id]->REG_04C = 0x280001;

    apsram_mc[id]->REG_050 = 0x80000001;
    APSRAM_TRACE(1,"APSRAM BIST SCAN DONE");
    hal_sys_timer_delay_us(500000);
    APSRAM_TRACE(1,"APSRAM BIST SCAN read status, bank=%d,  status 0x%x", bank, apsram[id]->REG_100);
}

void hal_psram_bist_scan(enum HAL_APSRAM_ID_T id, uint32_t bank)
{
    APSRAM_TRACE(1,"APSRAM BIST SCAN TEST");
    apsram_mc[id]->REG_050 = 1;
    apsram_mc[id]->REG_048 = 0;
    apsram_mc[id]->REG_030 = 0;

    apsram_mc[id]->REG_030 = 0x80000000; //clrea :bit31, bit16~17
    apsram_mc[id]->REG_038 = 0xff0fff;
    apsram_mc[id]->REG_048 = (0x80000000 | (bank << 12)); // bank:bit12~bit15
    apsram_mc[id]->REG_034 = 0xa5a5a5a5;

    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x40D;
    apsram_mc[id]->REG_04C = 0x240001;
    apsram_mc[id]->REG_04C = 0x820;
    apsram_mc[id]->REG_04C = 0x280001;
    apsram_mc[id]->REG_04C = 0x3C00;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x409;
    apsram_mc[id]->REG_04C = 0x240001;
    apsram_mc[id]->REG_04C = 0x820;
    apsram_mc[id]->REG_04C = 0x280001;
    apsram_mc[id]->REG_04C = 0x24C0;
    apsram_mc[id]->REG_04C = 0;

    apsram_mc[id]->REG_050 = 0x80000001;
    while(1){
        if (!!(apsram[id]->REG_100 & (1 << 14))) {
            break;
        }
    }
    APSRAM_TRACE(1,"APSRAM BIST SCAN DONE");

    hal_sys_timer_delay_us(500000);
    APSRAM_TRACE(1,"APSRAM BIST SCAN read status, bank=%d,  status 0x%x", bank, apsram[id]->REG_100);
    hal_sys_timer_delay_us(1000);

    uint32_t val = apsram[id]->REG_100 & (1 << 13);
    if(val != 0)
    {
        APSRAM_TRACE(1,"APSRAM BIST SCAN fail");
        while(1);
    }
}

void hal_psram_bist_match(enum HAL_APSRAM_ID_T id, uint32_t bank)
{
    APSRAM_TRACE(1,"APSRAM BIST MATCH TEST");
    apsram_mc[id]->REG_050 = 1;
    apsram_mc[id]->REG_048 = 0;
    apsram_mc[id]->REG_030 = 0;

    apsram_mc[id]->REG_030 = 0x80000000; //clrea :bit31
    // apsram_mc[id]->REG_038 = 0x30007;
    apsram_mc[id]->REG_038 = 0xff0fff;
    apsram_mc[id]->REG_044 = 1;
    apsram_mc[id]->REG_048 = (0x80000000 | (bank << 12)); // bank:bit12~bit15

    apsram_mc[id]->REG_034 = 0xa5a5a5a5;

    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x40D;
    apsram_mc[id]->REG_04C = 0x240001;
    apsram_mc[id]->REG_04C = 0x820;
    apsram_mc[id]->REG_04C = 0x280001;
    apsram_mc[id]->REG_04C = 0x3C00;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x2809;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x43D;
    apsram_mc[id]->REG_04C = 0x240001;
    apsram_mc[id]->REG_04C = 0x840;
    apsram_mc[id]->REG_04C = 0x280001;
    apsram_mc[id]->REG_04C = 0x3C00;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x1C80;
    apsram_mc[id]->REG_04C = 0;
    apsram_mc[id]->REG_04C = 0x409;
    apsram_mc[id]->REG_04C = 0x240001;
    apsram_mc[id]->REG_04C = 0x820;
    apsram_mc[id]->REG_04C = 0x280001;
    apsram_mc[id]->REG_04C = 0x2560;
    apsram_mc[id]->REG_04C = 0;

    apsram_mc[id]->REG_050 = 0x80000001;
    APSRAM_TRACE(1,"APSRAM BIST MATCH DONE");
    // APSRAM_TRACE(1,"APSRAM BIST MATCH apsram_mc[id]->REG_050 0x%x", apsram_mc[id]->REG_050);

    hal_sys_timer_delay_us(500000);
    APSRAM_TRACE(1,"APSRAM BIST MATCH read status, bank=%d, status 0x%x", bank, apsram[id]->REG_100);
    // hal_sys_timer_delay_us(1000);

    uint32_t val = apsram[id]->REG_100 & (1 << 13);
    if(val != 0)
    {
        APSRAM_TRACE(1,"APSRAM BIST SCAN fail");
        while(1);
    }

    // apsram_mc[id]->REG_050 = 0;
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

void hal_apsram_clock_set_mode(enum HAL_APSRAM_ID_T id, uint32_t manual)
{
    if (manual) {
        apsram[id]->REG_0C4 |= (APSRAM_CTRL_APSRAM_PCK_CLK_FORCE_0 | APSRAM_CTRL_APSRAM_PCK_CLK_FORCE_1);
    } else {
        apsram[id]->REG_0C4 &= ~(APSRAM_CTRL_APSRAM_PCK_CLK_FORCE_0 | APSRAM_CTRL_APSRAM_PCK_CLK_FORCE_1);
    }
}

/********************************* driver **************************************/
void hal_apsram_ctrl_reset(void)
{
    hal_cmu_apsram_reset_set();
    hal_cmu_apsram_reset_clear();
}

void hal_apsram_remap_cfg(struct APSRAM_CONFIG_T *apsram_cfg)
{
    hal_cmu_apsram_remap_cfg();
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
    hal_apsram_mc_init(id, device_cfg);
    hal_apsram_scan_init(id, device_cfg);
}

void hal_apsram_monitor_start(enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_200 = APSRAM_CTRL_PMU_MONITOR_START;
}

void hal_apsram_monitor_end(enum HAL_APSRAM_ID_T id)
{
    uint32_t total_clk_0, total_clk_1;
    uint32_t wr_byte_0, wr_byte_1;
    uint32_t rd_byte_0, rd_byte_1;

    apsram[id]->REG_200 = APSRAM_CTRL_PMU_MONITOR_END;

    total_clk_0 = apsram[id]->REG_20C;
    total_clk_1 = apsram[id]->REG_218;
    APSRAM_TRACE(0, "pmu monitor: total clk cycle0 = 0x%x, cycle1 = 0x%x", total_clk_0, total_clk_1);

    wr_byte_0 = apsram[id]->REG_210;
    wr_byte_1 = apsram[id]->REG_21C;
    APSRAM_TRACE(0, "pmu monitor: total wr data byte0 = 0x%x, byte1 = 0x%x", wr_byte_0, wr_byte_1);

    rd_byte_0 = apsram[id]->REG_214;
    rd_byte_1 = apsram[id]->REG_220;
    APSRAM_TRACE(0, "pmu monitor: total rd data byte0 = 0x%x, byte1 = 0x%x", rd_byte_0, rd_byte_1);
}

void hal_apsram_get_eid(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg, uint32_t * eid)
{
    uint32_t eid_lsb;
    uint32_t eid_msb;

    //apsram die power up
    hal_apsram_power_up(id, apsram_cfg);
    hal_apsram_device_init(id, apsram_cfg->apsram_size, apsram_cfg->device_cfg);

    eid_lsb = apsram_scan[id]->REG_020;
    eid_msb = apsram_scan[id]->REG_024;

    eid[0] = ((eid_lsb & 0xFE000000) >> 25) | ((eid_msb & 0xFF) << 7);
    eid[1] = ((eid_lsb & 0x1F00000) >> 20);
}

void hal_apsram_set_rx_mode_calib(enum HAL_APSRAM_ID_T id)
{
    hal_sys_timer_delay_us(2);
    hal_apsram_set_rx_mode(id, APSRAM_RX_MODE_CALIB);
}

void hal_apsram_save_calib_info(enum HAL_APSRAM_ID_T id, enum APSRAM_DYN_FREQ_ID_T freq_id)
{
#ifdef APSRAM_DYN_FP_SUPPORT
    dyn_fp_cfg[id][freq_id].rx_gate = GET_BITFIELD(apsram[id]->REG_068, APSRAM_CTRL_RX_GATE_LAT);
    dyn_fp_cfg[id][freq_id].rx_dqs_dly[0] = apsram[id]->REG_078;
    dyn_fp_cfg[id][freq_id].rx_dqs_dly[1] = apsram[id]->REG_07C;
    // APSRAM_TRACE(0, "id[%d] rx_gate : val = 0x%x", id, dyn_fp_cfg[id][freq_id].rx_gate);
    // APSRAM_TRACE(0, "id[%d] rx_dqs_dly[0] : val = 0x%x", id, dyn_fp_cfg[id][freq_id].rx_dqs_dly[0]);
    // APSRAM_TRACE(0, "id[%d] rx_dqs_dly[1] : val = 0x%x", id, dyn_fp_cfg[id][freq_id].rx_dqs_dly[1]);
    // APSRAM_TRACE(0, "id[%d] REG_078 : val = 0x%x", id, apsram[id]->REG_078);
    // APSRAM_TRACE(0, "id[%d] REG_07C : val = 0x%x", id, apsram[id]->REG_07C);
#endif
}

#ifdef APSRAM_DYN_FP_SUPPORT
void hal_apsram_set_dyn_fp_timing(enum APSRAM_DYN_FREQ_ID_T freq_id, enum HAL_APSRAM_ID_T id)
{
    apsram[id]->REG_068 = SET_BITFIELD(apsram[id]->REG_068, APSRAM_CTRL_RX_GATE_LAT, dyn_fp_cfg[id][freq_id].rx_gate);
    apsram[id]->REG_078 = dyn_fp_cfg[id][freq_id].rx_dqs_dly[0];
    apsram[id]->REG_07C = dyn_fp_cfg[id][freq_id].rx_dqs_dly[1];
    __DSB();
}

void hal_apsram_dyn_freq_select(enum HAL_APSRAM_ID_T id, enum APSRAM_DYN_FREQ_ID_T freq_id)
{
    uint32_t val;

    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);
    __DSB();

    // for (id = HAL_APSRAM_ID_0; id < HAL_APSRAM_ID_QTY; id++) {
    //     hal_apsram_wait_write_buffer_empty(id);
    //     hal_apsram_wb_busy_wait(id);
    //     hal_apsram_busy_wait(id);
    // }

    hal_apsram_auto_entry_sleep_disable(id);
    hal_sys_timer_delay_us(2);
    hal_apsram_set_cmd_nop(id);
    do {
           val = GET_BITFIELD(apsram[id]->REG_100, APSRAM_CTRL_CP_FSM_STATE);
    } while (val != APSRAM_CP_FSM_READY);

    hal_apsram_bus_halt_enable(id);

    hal_apsram_set_dyn_fp_timing(freq_id, id);

    if (freq_id == APSRAM_DYN_FREQ_ID_0) {
        dyn_fp_sts[id] = 0;
        if (id == HAL_APSRAM_ID_0)
            hal_cmu_apsram0_set_freq(APSRAM_SPEED_0 * 1000000);
        else
            hal_cmu_apsram1_set_freq(APSRAM_SPEED_0 * 1000000);
    } else {
        dyn_fp_sts[id] = 1;
        if (id == HAL_APSRAM_ID_0)
            hal_cmu_apsram0_set_freq(APSRAM_SPEED_1 * 1000000);
        else
            hal_cmu_apsram1_set_freq(APSRAM_SPEED_1 * 1000000);
    }

    hal_apsram_bus_halt_disable(id);
    hal_apsram_auto_lowpower_enable(id);
}
#endif
#endif

