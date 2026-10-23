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
#ifndef __PSRAMPHY_BEST1700_H__
#define __PSRAMPHY_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "pmu.h"
#include CHIP_SPECIFIC_HDR(reg_psramphy)

#define ISPI_PSRAMPHY0_REG(reg)             PSRAMPHY_REG(reg)

enum PSRAM_ANAPHY_ID_T {
    PSRAM_ANAPHY_ID_0 = 0,
    PSRAM_ANAPHY_QUANTITY
};

enum PSRAM_ANAPHY_PART_T {
    PSRAM_ANAPHY_PART_L = 1 << 0,
    PSRAM_ANAPHY_PART_H = 1 << 1 ,
    PSRAM_ANAPHY_PART_ALL = PSRAM_ANAPHY_PART_L | PSRAM_ANAPHY_PART_H,
};

enum PSRAM_ANAPHY_CONFIG_FP_T {
    PSRAM_ANAPHY_CONFIG_FP_0 = 0,
    PSRAM_ANAPHY_CONFIG_FP_1,
    PSRAM_ANAPHY_CONFIG_FP_QUANTITY
};

///NOTE: id is useless in best1700
void psramphy_tx_ceb_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_clk_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_dqs_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_dm_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_rx_dqs_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_rx_clk_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_dq_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_cmd_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_rx_adq_dly_set(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_ceb_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_clk_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_dqs_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_rx_dqs_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_dm_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_rx_clk_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_dq_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_tx_cmd_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

void psramphy_rx_adq_dly_set_1(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part, uint16_t dly);

uint16_t psramphy_tx_ceb_dly_get(enum PSRAM_ANAPHY_ID_T id, enum PSRAM_ANAPHY_PART_T part);

bool psramphy_is_dll_lock(enum PSRAM_ANAPHY_ID_T id);

bool psramphy_is_dll_all_zero(enum PSRAM_ANAPHY_ID_T id);

bool psramphy_is_dll_all_one(enum PSRAM_ANAPHY_ID_T id);

void psramphy_dll_range_set(enum PSRAM_ANAPHY_ID_T id, uint16_t range);

enum HAL_PSRAM_ANAPHY_LOCK_RESULT_T psramphy_dll_wait_lock(enum PSRAM_ANAPHY_ID_T id, uint32_t time_out_ms);

uint16_t psramphy_dll_range_val_get(enum PSRAM_ANAPHY_ID_T id);

uint16_t psramphy_dll_dly_in_get(enum PSRAM_ANAPHY_ID_T id);

void psramphy_bg_config(enum PSRAM_ANAPHY_ID_T id);

void psramphy_ana_bypass_bg_config(enum PSRAM_ANAPHY_ID_T id);

#ifdef __cplusplus
}
#endif

#endif

