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
#include "psramphy.h"
#include "hal_timer.h"
#include "hal_psram.h"

static void psramphy_read(enum PSRAM_ANAPHY_ID_T id, uint16_t reg, uint16_t *val)
{
    psramphy0_read(reg, val);
}

static void psramphy_write(enum PSRAM_ANAPHY_ID_T id, uint16_t reg, uint16_t val)
{
    psramphy0_write(reg, val);
}

void psramphy_open(uint32_t clk)
{
    ///TODO:
}

void psramphy_sleep(void)
{
    ///TODO:
}

void psramphy_wakeup(void)
{
    ///TODO:
}

void psramphy_bg_config(enum PSRAM_ANAPHY_ID_T id)
{
    uint16_t val;

    psramphy_read(id, PSRAMPHY_REG_01, &val);
    val = SET_BITFIELD(val, REG0_PSRAM_ODT, 0);
    val &= ~REG0_PSRAM_PLDN_OFF;
    psramphy_write(id, PSRAMPHY_REG_01, val);

    psramphy_read(id, PSRAMPHY_REG_02, &val);
    val &= ~REG0_PSRAM_PU_RCV;
    val |= REG0_PSRAM_PU_SCHMMITT;
    psramphy_write(id, PSRAMPHY_REG_02, val);

    //Configure psram phy drive strength to x1
    psramphy_read(id, PSRAMPHY_REG_04, &val);
    val = SET_BITFIELD(val, REG0_PSRAM_TXDRV, 0x2);
    val = SET_BITFIELD(val, REG0_PSRAM_TXDRV_CLK, 0x2);
    val = SET_BITFIELD(val, REG0_PSRAM_TXDRV_DQS, 0x2);
    psramphy_write(id, PSRAMPHY_REG_04, val);

    psramphy_read(id, PSRAMPHY_REG_20, &val);
    val &= ~REG0_PSRAM_PU_RCV1;
    val |= REG0_PSRAM_PU_SCHMMITT1;
    psramphy_write(id, PSRAMPHY_REG_20, val);

    psramphy_read(id, PSRAMPHY_REG_21, &val);
    val = SET_BITFIELD(val, REG1_PSRAM_ODT, 0);
    val &= ~REG1_PSRAM_PLDN_OFF;
    psramphy_write(id, PSRAMPHY_REG_21, val);

    psramphy_read(id, PSRAMPHY_REG_22, &val);
    val &= ~REG1_PSRAM_PU_RCV;
    val |= REG1_PSRAM_PU_SCHMMITT;
    psramphy_write(id, PSRAMPHY_REG_22, val);

    //Configure psram phy drive strength to x1
    psramphy_read(id, PSRAMPHY_REG_24, &val);
    val = SET_BITFIELD(val, REG1_PSRAM_TXDRV, 0x2);
    val = SET_BITFIELD(val, REG1_PSRAM_TXDRV_CLK, 0x2);
    val = SET_BITFIELD(val, REG1_PSRAM_TXDRV_DQS, 0x2);
    psramphy_write(id, PSRAMPHY_REG_24, val);

    psramphy_read(id, PSRAMPHY_REG_40, &val);
    val &= ~REG1_PSRAM_PU_RCV1;
    val |= REG1_PSRAM_PU_SCHMMITT1;
    psramphy_write(id, PSRAMPHY_REG_40, val);

    psramphy_read(id, PSRAMPHY_REG_53, &val);
    val &= ~((1 << 0) | (1 << 1));
    psramphy_write(id, PSRAMPHY_REG_53, val);
}

void psramphy_ana_bypass_bg_config(enum PSRAM_ANAPHY_ID_T id)
{
    uint16_t val;

    psramphy_read(id, PSRAMPHY_REG_01, &val);
    val = SET_BITFIELD(val, REG0_PSRAM_ODT, 0);
    val &= ~REG0_PSRAM_PLDN_OFF;
    psramphy_write(id, PSRAMPHY_REG_01, val);

    psramphy_read(id, PSRAMPHY_REG_02, &val);
    val &= ~REG0_PSRAM_PU_RCV;
    val |= (REG0_PSRAM_PU_SCHMMITT | REG0_PSRAM_PAD_EN_SEL);
    psramphy_write(id, PSRAMPHY_REG_02, val);

    psramphy_read(id, PSRAMPHY_REG_04, &val);
    val = SET_BITFIELD(val, REG0_PSRAM_TXDRV, 0x2);
    val = SET_BITFIELD(val, REG0_PSRAM_TXDRV_CLK, 0x2);
    val = SET_BITFIELD(val, REG0_PSRAM_TXDRV_DQS, 0x2);
    psramphy_write(id, PSRAMPHY_REG_04, val);

    psramphy_read(id, PSRAMPHY_REG_20, &val);
    val &= ~REG0_PSRAM_PU_RCV1;
    val |= REG0_PSRAM_PU_SCHMMITT1;
    psramphy_write(id, PSRAMPHY_REG_20, val);

    psramphy_read(id, PSRAMPHY_REG_21, &val);
    val = SET_BITFIELD(val, REG1_PSRAM_ODT, 0);
    val &= ~REG1_PSRAM_PLDN_OFF;
    psramphy_write(id, PSRAMPHY_REG_21, val);

    psramphy_read(id, PSRAMPHY_REG_22, &val);
    val &= ~REG1_PSRAM_PU_RCV;
    val |= (REG1_PSRAM_PU_SCHMMITT | REG1_PSRAM_PAD_EN_SEL);
    psramphy_write(id, PSRAMPHY_REG_22, val);

    psramphy_read(id, PSRAMPHY_REG_24, &val);
    val = SET_BITFIELD(val, REG1_PSRAM_TXDRV, 0x2);
    val = SET_BITFIELD(val, REG1_PSRAM_TXDRV_CLK, 0x2);
    val = SET_BITFIELD(val, REG1_PSRAM_TXDRV_DQS, 0x2);
    psramphy_write(id, PSRAMPHY_REG_24, val);

    psramphy_read(id, PSRAMPHY_REG_40, &val);
    val &= ~REG1_PSRAM_PU_RCV1;
    val |= REG1_PSRAM_PU_SCHMMITT1;
    psramphy_write(id, PSRAMPHY_REG_40, val);

    psramphy_read(id, PSRAMPHY_REG_53, &val);
    val &= ~((1 << 0) | (1 << 1));
    psramphy_write(id, PSRAMPHY_REG_53, val);
}

uint16_t psramphy_tx_ceb_dly_get(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part)
{
    uint16_t reg, val;

    reg = PSRAM_ANAPHY_PART_L == part ? PSRAMPHY_REG_05 : PSRAMPHY_REG_25;
    psramphy_read(id, reg, &val);
    val = GET_BITFIELD(val,REG0_PSRAM_TX_CEB_DLY);

    return val;
}

uint16_t psramphy_dll_range_val_get(enum PSRAM_ANAPHY_ID_T id)
{
    uint16_t reg, val;

    reg =  PSRAMPHY_REG_52;
    psramphy_read(id, reg, &val);
    val = GET_BITFIELD(val,REG_PSRAM_DLL_RANGE);

    return val;
}

void psramphy_tx_ceb_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_05;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_CEB_DLY, dly);    // REG0_PSRAM_TX_CEB_DLY
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_25;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_CEB_DLY, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_clk_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_05;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_CLK_DLY, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_25;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_CLK_DLY, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_dqs_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_05;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_DQS_DLY, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_25;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_DQS_DLY, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_dm_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_06;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_DM_DLY, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_26;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_DM_DLY, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_rx_dqs_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_06;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_RX_DQS_DLY, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_26;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_RX_DQS_DLY, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_rx_clk_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_06;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_RX_CLK_DLY, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_26;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_RX_CLK_DLY, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_dq_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    dly &= 0x1f;
    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_07;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_27;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_cmd_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    dly &= 0x1f;
    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_0A;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_2A;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
}

void psramphy_rx_adq_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    dly &= 0x1f;
    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_0D;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_2D;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_ceb_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_15;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_CEB_DLY2, dly);    // REG0_PSRAM_TX_CEB_DLY
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_35;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_CEB_DLY2, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_clk_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_15;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_CLK_DLY2, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_35;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_CLK_DLY2, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_dqs_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_15;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_DQS_DLY2, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_35;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_DQS_DLY2, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_dm_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_16;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_TX_DM_DLY2, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_36;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_TX_DM_DLY2, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_rx_dqs_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_16;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_RX_DQS_DLY2, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_36;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_RX_DQS_DLY2, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_rx_clk_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_16;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG0_PSRAM_RX_CLK_DLY2, dly);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_36;
        psramphy_read(id, reg, &val);
        val = SET_BITFIELD(val, REG1_PSRAM_RX_CLK_DLY2, dly);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_dq_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    dly &= 0x1f;
    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_17;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_37;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
}

void psramphy_tx_cmd_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    dly &= 0x1f;
    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_1A;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_3A;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
}

void psramphy_rx_adq_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly)
{
    uint16_t reg, val;

    dly &= 0x1f;
    if (PSRAM_ANAPHY_PART_L & part) {
        reg = PSRAMPHY_REG_1D;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
    if (PSRAM_ANAPHY_PART_H & part) {
        reg = PSRAMPHY_REG_3D;
        val = (dly << 10) | (dly << 5) | (dly << 0);
        psramphy_write(id, reg++, val);
        psramphy_write(id, reg++, val);
        val = (dly << 5) | (dly << 0);
        psramphy_write(id, reg, val);
    }
}

bool psramphy_is_dll_lock(enum PSRAM_ANAPHY_ID_T id)
{
    uint16_t val;

    psramphy_read(id, PSRAMPHY_REG_51, &val);
    val &= PSRAM_DLL_LOCK;

    return !!val;
}

bool psramphy_is_dll_all_zero(enum PSRAM_ANAPHY_ID_T id)
{
    uint16_t val;

    psramphy_read(id, PSRAMPHY_REG_51, &val);
    val &= PSRAM_DLL_ALL_ZERO;

    return !!val;
}

bool psramphy_is_dll_all_one(enum PSRAM_ANAPHY_ID_T id)
{
    uint16_t val;

    psramphy_read(id, PSRAMPHY_REG_51, &val);
    val &= PSRAM_DLL_ALL_ONE;

    return !!val;
}

void psramphy_dll_range_set(enum PSRAM_ANAPHY_ID_T id, uint16_t range)
{
    uint16_t val;

    psramphy_read(id, PSRAMPHY_REG_52, &val);
    val = SET_BITFIELD(val, REG_PSRAM_DLL_RANGE, range);
    psramphy_write(id, PSRAMPHY_REG_52, val);
}

enum HAL_PSRAM_ANAPHY_LOCK_RESULT_T psramphy_dll_wait_lock(enum PSRAM_ANAPHY_ID_T id, uint32_t time_out_ms)
{
    uint32_t start_time;
    enum HAL_PSRAM_ANAPHY_LOCK_RESULT_T ret;

    start_time = hal_sys_timer_get();
    while ((!psramphy_is_dll_lock(id)) && ((hal_sys_timer_get() - start_time) < MS_TO_TICKS(time_out_ms))) {}
    if (psramphy_is_dll_lock(id)) {
        if (psramphy_is_dll_all_one(id)) {
            ret = HAL_PSRAM_ANAPHY_LOCK_ALL_ONE;
        } else if (psramphy_is_dll_all_zero(id)) {
            ret = HAL_PSRAM_ANAPHY_LOCK_ALL_ZERO;
        } else {
            ret = HAL_PSRAM_ANAPHY_LOCK_SUCCESS;
        }
    } else {
        ret = HAL_PSRAM_ANAPHY_LOCK_TIME_OUT;
    }

    return ret;
}

uint16_t psramphy_dll_dly_in_get(enum PSRAM_ANAPHY_ID_T id)
{
    uint16_t dly_in;

    psramphy_read(id, PSRAMPHY_REG_51, &dly_in);
    dly_in = GET_BITFIELD(dly_in, PSRAM_DLL_DLY_IN);

    return dly_in;
}



