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
#ifndef __HAL_APSRAM_H__
#define __HAL_APSRAM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "plat_addr_map.h"
#include "hal_cmu.h"

#if defined(APSRAM1_MULTI_HOST) && defined(CHIP_AS_SUBSYS)
#define APSRAM_DEVICE_VAR_ATTR
#else
#define APSRAM_DEVICE_VAR_ATTR const
#endif

enum HAL_APSRAM_ID_T {
    HAL_APSRAM_ID_0 = 0,
#ifdef APSRAM1_CTRL_BASE
    HAL_APSRAM_ID_1,
#endif
    HAL_APSRAM_ID_QTY,
};

enum APSRAM_TYPE_T {
    APSRAM_TYPE_SCAN = 0,
    APSRAM_TYPE_DDRV,
};

enum APSRAM_DATA_BUS_T {
    APSRAM_DATA_BUS_X64 = 0,
    APSRAM_DATA_BUS_2X64,
    APSRAM_DATA_BUS_X128,
};

enum APSRAM_SIZE_T {
    APSRAM_SIZE_32M = 0,
    APSRAM_SIZE_64M,
    APSRAM_SIZE_128M,
    APSRAM_SIZE_256M,
};

enum MEMIF_CMD_T {
    MEMIF_NO_CMD        = 0x00,
    MEMIF_ACTIVE        = 0x01,
    MEMIF_PRECHARGE     = 0x02,
    MEMIF_RPALL         = 0x03,
    MEMIF_WRITE         = 0x04,
    MEMIF_READ          = 0x05,
    MEMIF_REF_AB        = 0x08,
    MEMIF_REF_PB        = 0x09,
    MEMIF_SREF          = 0x10,
    MEMIF_PD            = 0x20,
    MEMIF_DPD           = 0x40,
    MEMIF_NOP           = 0x80,
    MEMIF_RST           = 0xFF,
};

enum APSRAM_MR_CFG_T {
    APSRAM_MR_0,
    APSRAM_MR_1,
    APSRAM_MR_2,
    APSRAM_MR_3,
};

enum APSRAM_CP_FSM_STATE {
    APSRAM_CP_FSM_SREF_REFRESH = 1,
    APSRAM_CP_FSM_PD           = 2,
    APSRAM_CP_FSM_DPD          = 4,
    APSRAM_CP_FSM_READY        = 8,
};

enum APSRAM_RX_DQS_SEL {
    APSRAM_RX_DQS_SEL0         = 0,
    APSRAM_RX_DQS_SEL1         = 1,
    APSRAM_RX_DQS_SEL2         = 2,
    APSRAM_RX_DQS_SEL3         = 3,
    APSRAM_RX_DQS_SEL4         = 4,
    APSRAM_RX_DQS_SEL5         = 5,
    APSRAM_RX_DQS_SEL6         = 6,
    APSRAM_RX_DQS_SEL7         = 7,
    APSRAM_RX_DQS_SEL_ALL      = 8,
};

enum APSRAM_RX_DQS_NUM {
    APSRAM_RX_1_DQS            = 0,
    APSRAM_RX_8_DQS            = 1,
    APSRAM_RX_16_DQS           = 2,
};

enum APSRAM_DEVICE_VERSION {
    APSRAM_DEVICE_VERSION_A1   = 1,
    APSRAM_DEVICE_VERSION_A2   = 2,
    APSRAM_DEVICE_VERSION_A3   = 3,
};

enum APSRAM_DYN_FREQ_ID_T {
    APSRAM_DYN_FREQ_ID_0 = 0,
    APSRAM_DYN_FREQ_ID_1 = 1,
};

struct HAL_APSRAM_RECTANGLE_T{
    uint8_t x_start;
    uint8_t y_start;
    uint8_t x_end;
    uint8_t y_end;
};

struct APSRAM_MR_T {
    uint8_t mr0;
    uint8_t mr1;
    uint8_t mr2;
    uint8_t mr3;
};

struct APSRAM_DEVICE_TIMING_T {
    uint16_t t_refi_ab;
    uint16_t t_refi_pb;
    uint8_t t_ccd;
    uint8_t t_rcd_wr;
    uint8_t t_rcd_rd;
    uint8_t t_rtp;
    uint8_t t_rrd;
    uint8_t t_rrd_ref2n;
    uint8_t t_rrd_ref;
    uint8_t t_wr;
    uint8_t t_ras;
    uint8_t t_rp;
    uint8_t t_rc;
    uint8_t t_rfc;
    uint8_t t_rfci;
    uint8_t t_wesr;
    uint8_t t_wehr;
    uint8_t t_wesw;
    uint8_t t_wehw;
    uint8_t t_wtr;
    uint8_t t_rtw;
    uint8_t t_ck2dq;
    uint8_t t_xp;
    uint8_t t_srx;
    uint32_t t_xdpd;
    uint8_t t_pd;
    uint16_t t_srf;
    uint32_t t_dpd;
};

struct APSRAM_DDRV_CFG_T {
    uint32_t size;
    uint32_t ddrv_lyr08;
    uint32_t ddrv_lyr20;
    uint32_t ddrv_cap;
};

struct APSRAM_DEVICE_CFG_T {
    uint32_t repair;
    uint32_t crc_val;
    uint32_t turn_on_soft;
    APSRAM_DEVICE_VAR_ATTR struct APSRAM_DDRV_CFG_T *ddrv_cfg;
    uint32_t ddrv_count;
    uint32_t device_ver[HAL_APSRAM_ID_QTY];
};

struct APSRAM_DYN_FP_CFG_T {
    uint32_t dyn_freq;
    uint32_t rx_gate;
    uint32_t rx_dqs_dly[2];
};

struct APSRAM_CTRL_CFG_T {
    enum APSRAM_RX_DQS_NUM apsram_dqs_num;
    uint8_t use_rclk;
    uint8_t rclk_dqs_min;
    uint8_t rclk_dqs_max;
    uint8_t calib_use_xdma;
    uint8_t dyn_freq_en;
    uint8_t dyn_freq_id;
    uint32_t apsram_dyn_freq[2];
};

struct APSRAM_CONFIG_T {
    uint32_t apsram_type;
    uint32_t apsram_data_bus;
    enum APSRAM_SIZE_T apsram_size;

    struct APSRAM_CTRL_CFG_T *ctrl_cfg;
    struct APSRAM_DEVICE_CFG_T *device_cfg;
    APSRAM_DEVICE_VAR_ATTR struct APSRAM_DEVICE_TIMING_T *device_timing;
    APSRAM_DEVICE_VAR_ATTR struct APSRAM_MR_T *mr_cfg;
};

void hal_apsram_init(void);
void hal_apsram_subsys_init(void);
void hal_apsram_mc_set_freq(uint32_t clk);
void hal_apsram_wait_write_buffer_empty(enum HAL_APSRAM_ID_T id);
void hal_apsram_wb_busy_wait(enum HAL_APSRAM_ID_T id);
void hal_apsram_busy_wait(enum HAL_APSRAM_ID_T id);
uint32_t hal_apsram_get_rxdqs_dly(enum HAL_APSRAM_ID_T id);
void hal_apsram_set_rx_mode(enum HAL_APSRAM_ID_T id, uint32_t val);
void hal_apsram_set_rx_mode_calib(enum HAL_APSRAM_ID_T id);
void hal_apsram_set_rx_edge_sel(enum HAL_APSRAM_ID_T id, uint32_t neg);
void hal_apsram_set_rx_range_dly(enum HAL_APSRAM_ID_T id, uint16_t val);
void hal_apsram_set_rxdqs_dly(enum HAL_APSRAM_ID_T id, uint32_t rx_sel, uint16_t val);
void hal_apsram_set_tx_range_dly(enum HAL_APSRAM_ID_T id, uint16_t val);
void hal_apsram_set_txclk_dly(enum HAL_APSRAM_ID_T id, uint16_t val);
void hal_apsram_set_rxclk_sel_dly(enum HAL_APSRAM_ID_T id, uint8_t use_rclk);

void hal_apsram_power_up(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg);
void hal_apsram_mc_init(enum HAL_APSRAM_ID_T id, const struct APSRAM_DEVICE_CFG_T *device_cfg);
void hal_apsram_ctrl_init(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg);
void hal_apsram_set_timing(enum HAL_APSRAM_ID_T id, const struct APSRAM_DEVICE_TIMING_T *device_timing);
void hal_apsram_device_init(enum HAL_APSRAM_ID_T id, uint32_t apsram_size, const struct APSRAM_DEVICE_CFG_T *device_cfg);
void hal_apsram_init_complete(enum HAL_APSRAM_ID_T id);
void hal_apsram_set_cmd_nop(enum HAL_APSRAM_ID_T id);
void hal_apsram_mr_set(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg);
void hal_apsram_auto_lowpower_enable(enum HAL_APSRAM_ID_T id);
void hal_apsram_auto_lowpower_disable(enum HAL_APSRAM_ID_T id);
void hal_apsram_clk_gate_enable(enum HAL_APSRAM_ID_T id);
void hal_apsram_clk_gate_disable(enum HAL_APSRAM_ID_T id);
void hal_apsram_bist(uint32_t scan);
void hal_apsram_remap_cfg(struct APSRAM_CONFIG_T *apsram_cfg);
void hal_apsram_sleep_save(enum HAL_APSRAM_ID_T id, const struct APSRAM_CONFIG_T *apsram_cfg);
void hal_apsram_sleep_restore(enum HAL_APSRAM_ID_T id, const struct APSRAM_CONFIG_T *apsram_cfg);
void hal_apsram_init_bypass(enum HAL_APSRAM_ID_T id);
void hal_apsram_wakeup_dr(enum HAL_APSRAM_ID_T id);
void hal_apsram_mc_sleep(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode);
void hal_apsram_mc_wakeup(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode);
void hal_apsram_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode);
void hal_apsram_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode);
void hal_apsram_clock_set_mode(enum HAL_APSRAM_ID_T id, uint32_t manual);
void hal_apsram_mr_read(enum HAL_APSRAM_ID_T id, uint32_t *val);
void hal_apsram_mc_sleep_scan_info(void);
void hal_apsram_monitor_start(enum HAL_APSRAM_ID_T id);
void hal_apsram_monitor_end(enum HAL_APSRAM_ID_T id);
void hal_apsram_get_device_cfg(enum HAL_APSRAM_ID_T id, struct APSRAM_DEVICE_CFG_T *device_cfg);
void hal_apsram_get_device_timing(enum HAL_APSRAM_ID_T id, struct APSRAM_DEVICE_TIMING_T *device_timing);
void hal_apsram_get_eid(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg, uint32_t * eid);
void hal_apsram_ctrl_reset(void);
void hal_apsram_dpd(void);
void hal_apsram_dpd_wakeup(void);
void hal_apsram_set_rx_gate_lat(enum HAL_APSRAM_ID_T id, uint32_t val);
void hal_apsram_save_calib_info(enum HAL_APSRAM_ID_T id, enum APSRAM_DYN_FREQ_ID_T freq_id);
void hal_apsram_dyn_freq_select(enum HAL_APSRAM_ID_T id, enum APSRAM_DYN_FREQ_ID_T freq_id);

#ifdef __cplusplus
}
#endif
#endif

