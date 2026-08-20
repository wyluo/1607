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
#ifdef APSRAM_ENABLE

#include "plat_types.h"
#include "plat_addr_map.h"
#include "cmsis.h"
#include "hal_cache.h"
#include "hal_location.h"
#include "hal_psc.h"
#include "hal_apsram.h"
#include "hal_timer.h"
#include "hal_dma.h"
#include "hal_trace.h"
#include "string.h"
#include "apsram_drv.h"

#define PSRAM_WINDOW_SIZE                   (0x20)
#define APSRAM_VERSION_A1                   (0x052E)
#define APSRAM_VERSION_A2                   (0x066C)
#define APSRAM_VERSION_A3                   (0x0887)

/********************************* drv **************************************/
int find_apsram_largest_window_of_1d_array(uint8_t *array, uint8_t volume)
{
    uint8_t val_cnt = 0;
    uint8_t win_l = 0, win_r = 0;
    uint32_t ret;

    for (int i = 1;i <= volume;i++) {
        if (array[i] == 1 && array[i - 1] == 1) {
            val_cnt++;
            if (i == volume && val_cnt > (win_r - win_l)) {
                win_r = i;
                win_l = i - val_cnt;
                val_cnt = 0;
            }
        } else if (val_cnt > (win_r - win_l)) {
            win_r = i - 1;
            win_l = i - 1 - val_cnt;
            val_cnt = 0;
        } else {
            val_cnt = 0;
        }
    }

    ret = (win_r & 0xFF) | ((win_l & 0xFF) << 8);
    return ret;
}

static uint8_t apsram_check_8dqs_wr_valid(enum HAL_APSRAM_ID_T id, uint8_t use_xdma)
{
    uint32_t i;
    uint32_t val, val0, val1;
    uint32_t val2, val3;
    volatile uint32_t *apsram_base[4];
    uint32_t POSSIBLY_UNUSED src_addr, dst_addr;
    uint32_t size, offset;
    uint8_t valid = 0xFF;
    uint8_t test_cnt = 1;

    size = 0x4000;
    offset = 0x100000;
    if (HAL_APSRAM_ID_0 == id) {
        apsram_base[0] = (volatile uint32_t *)APSRAM_BASE;
        apsram_base[1] = (volatile uint32_t *)(APSRAM_BASE + size);
        apsram_base[2] = (volatile uint32_t *)(APSRAM_BASE + offset);
        apsram_base[3] = (volatile uint32_t *)(APSRAM_BASE + offset + size);
        src_addr = APSRAM_NC_BASE;
        dst_addr = (APSRAM_NC_BASE + offset);
    } else {
        apsram_base[0] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000);
        apsram_base[1] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000 + size);
        apsram_base[2] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000 + offset);
        apsram_base[3] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000 + offset + size);
        src_addr = (APSRAM_NC_BASE + 0x2000000);
        dst_addr = (APSRAM_NC_BASE + 0x2000000 + offset);
    }

    for (i = 0; i < (size / 4); i++) {
        val = i & 0xFF;
        val = val | (val << 8) | (val << 16) | (val << 24);
        val0 = (val & 0x00FF00FF) | ((~val) & 0xFF00FF00);
        val1 = (val & 0xFF0000FF) | ((~val) & 0x00FFFF00);
        *(apsram_base[0] + i) = val0;
        *(apsram_base[1] + i) = val1;
    }
    __DSB();
    hal_cache_sync_invalidate_all(HAL_CACHE_ID_D_CACHE);
    hal_apsram_wait_write_buffer_empty(id);
    hal_apsram_wb_busy_wait(id);
    hal_apsram_busy_wait(id);

#if defined(SYS_XDMA0_BASE) || defined(SYS_XDMA_BASE)
    if (use_xdma == 1) {
        test_cnt = 2;
        hal_dma_boot_memcpy(src_addr, dst_addr, size * 2);
        // APSRAM_TRACE(0, "xdma wr apsram completed");
    }
#endif

    for (int loops = 0; loops < test_cnt; loops++) {
        for (i = 0; i < (size / 4) / 2; i++) {
            val = (2 * i) & 0xFF;
            val = val | (val << 8) | (val << 16) | (val << 24);
            val0 = (val & 0x00FF00FF) | ((~val) & 0xFF00FF00);
            val1 = (val & 0xFF0000FF) | ((~val) & 0x00FFFF00);
            val2 = *(apsram_base[2 * loops] + i * 2);
            val3 = *(apsram_base[2 * loops + 1] + i * 2);

            if (((val2 & 0xFF) != (val0 & 0xFF) || (val3 & 0xFF) != (val1 & 0xFF)) && !!(valid & (1 << 0))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs0: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs0: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 0);
            }
            if (((val2 & 0xFF00) != (val0 & 0xFF00) || (val3 & 0xFF00) != (val1 & 0xFF00)) && !!(valid & (1 << 1))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs1: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs1: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 1);
            }
            if (((val2 & 0xFF0000) != (val0 & 0xFF0000) || (val3 & 0xFF0000) != (val1 & 0xFF0000)) && !!(valid & (1 << 2))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs2: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs2: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 2);
            }
            if (((val2 & 0xFF000000) != (val0 & 0xFF000000) || (val3 & 0xFF000000) != (val1 & 0xFF000000)) && !!(valid & (1 << 3))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs3: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs3: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 3);
            }

            val = (i * 2 + 1) & 0xFF;
            val = val | (val << 8) | (val << 16) | (val << 24);
            val0 = (val & 0x00FF00FF) | ((~val) & 0xFF00FF00);
            val1 = (val & 0xFF0000FF) | ((~val) & 0x00FFFF00);
            val2 = *(apsram_base[2 * loops] + i * 2 + 1);
            val3 = *(apsram_base[2 * loops + 1] + i * 2 + 1);

            if (((val2 & 0xFF) != (val0 & 0xFF) || (val3 & 0xFF) != (val1 & 0xFF)) && !!(valid & (1 << 4))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs4: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs4: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 4);
            }
            if (((val2 & 0xFF00) != (val0 & 0xFF00) || (val3 & 0xFF00) != (val1 & 0xFF00)) && !!(valid & (1 << 5))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs5: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs5: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 5);
            }
            if (((val2 & 0xFF0000) != (val0 & 0xFF0000) || (val3 & 0xFF0000) != (val1 & 0xFF0000)) && !!(valid & (1 << 6))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs6: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs6: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 6);
            }
            if (((val2 & 0xFF000000) != (val0 & 0xFF000000) || (val3 & 0xFF000000) != (val1 & 0xFF000000)) && !!(valid & (1 << 7))) {
                APSRAM_TRACE(0, "loops %d, addr0 %s:dqs7: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                APSRAM_TRACE(0, "loops %d, addr1 %s:dqs7: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                valid &= ~(1 << 7);
            }

            if (valid == 0) {
                break;
            }
        }
    }
    return valid;
}

static uint8_t apsram_check_wr_valid(enum HAL_APSRAM_ID_T id, uint8_t use_xdma)
{
    uint32_t i;
    uint32_t val, val0, val1;
    uint32_t val2, val3;
    uint32_t size, offset;
    uint32_t POSSIBLY_UNUSED src_addr, dst_addr;
    volatile uint32_t *apsram_base[4];
    uint8_t test_cnt = 1;

    size = 0x4000;
    offset = 0x100000;
    if (HAL_APSRAM_ID_0 == id) {
        apsram_base[0] = (volatile uint32_t *)APSRAM_BASE;
        apsram_base[1] = (volatile uint32_t *)(APSRAM_BASE + size);
        apsram_base[2] = (volatile uint32_t *)(APSRAM_BASE + offset);
        apsram_base[3] = (volatile uint32_t *)(APSRAM_BASE + offset + size);
        src_addr = APSRAM_NC_BASE;
        dst_addr = (APSRAM_NC_BASE + offset);
    } else {
        apsram_base[0] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000);
        apsram_base[1] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000 + size);
        apsram_base[2] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000 + offset);
        apsram_base[3] = (volatile uint32_t *)(APSRAM_BASE + 0x2000000 + offset + size);
        src_addr = (APSRAM_NC_BASE + 0x2000000);
        dst_addr = (APSRAM_NC_BASE + 0x2000000 + offset);
    }

    for (i = 0; i < size / 4; ++i) {
        val = i & 0xFF;
        val = val | (val << 8) | (val << 16) | (val << 24);
        val0 = (val & 0x00FF00FF) | ((~val) & 0xFF00FF00);
        val1 = (val & 0xFF0000FF) | ((~val) & 0x00FFFF00);
        *(apsram_base[0] + i) = val0;
        *(apsram_base[1] + i) = val1;
    }
    __DSB();
    hal_cache_sync_invalidate_all(HAL_CACHE_ID_D_CACHE);
    hal_apsram_wait_write_buffer_empty(id);
    hal_apsram_wb_busy_wait(id);
    hal_apsram_busy_wait(id);

#if defined(SYS_XDMA0_BASE) || defined(SYS_XDMA_BASE)
    if (use_xdma == 1) {
        test_cnt = 2;
        hal_dma_boot_memcpy(src_addr, dst_addr, size * 2);
        // APSRAM_TRACE(0, "xdma wr apsram completed");
    }
#endif

    for (int loops = 0; loops < test_cnt; loops++) {
        for (i = 0; i < size / 4; ++i) {
            val = i & 0xFF;
            val = val | (val << 8) | (val << 16) | (val << 24);
            val0 = (val & 0x00FF00FF) | ((~val) & 0xFF00FF00);
            val1 = (val & 0xFF0000FF) | ((~val) & 0x00FFFF00);
            val2 = *(apsram_base[2 * loops] + i);
            val3 = *(apsram_base[2 * loops + 1] + i);
            if (val2 != val0) {
                APSRAM_TRACE(3, "loops %d, %s:0: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val2, val0);
                return 0;
            }
            if (val3 != val1) {
                APSRAM_TRACE(3, "loops %d, %s:0: i=%d 0x%08x 0x%08x", loops, __FUNCTION__, i, val3, val1);
                return 0;
            }
        }
    }
    return 1;
}

static void apsram_calib_on_1d(enum HAL_APSRAM_ID_T id, struct APSRAM_CTRL_CFG_T *ctrl_cfg)
{
    uint16_t volume;
    uint8_t windows_l[2] = {0}, windows_r[2] = {0};
    uint32_t calib_val;

    uint16_t rx_dqs;
    uint16_t rx_dqs_val = 0;
    uint32_t sel_posedge = 0;
    uint8_t valid_square[PSRAM_WINDOW_SIZE];

    memset(valid_square, 0, sizeof(valid_square));
    rx_dqs_val = hal_apsram_get_rxdqs_dly(id);

    for (int neg = 0; neg < 2; neg ++) {
        hal_apsram_set_rx_edge_sel(id, neg);
        for(rx_dqs = 0; rx_dqs <= 0xf; rx_dqs++) {
            hal_apsram_set_rxdqs_dly(id, 0, rx_dqs);
            __DSB();
            valid_square[rx_dqs] = apsram_check_wr_valid(id, ctrl_cfg->calib_use_xdma);
        }

        volume = 0xf;
        APSRAM_TRACE(0, "apsram id: %d, edge sel: %d", id, neg);
        APSRAM_TRACE_LINEFEED();
        for (int i = 0; i <= volume; i++){
            APSRAM_TRACENOCRLF_NOTS(0, "  %d", valid_square[i]);
        }
        APSRAM_TRACE_LINEFEED();

        //find the longest rx_dqs window
        calib_val = find_apsram_largest_window_of_1d_array(valid_square, volume);
        windows_l[neg] = (calib_val >> 8) & 0xFF;
        windows_r[neg] = calib_val & 0xFF;

        APSRAM_TRACE(2,"windows_l: %d , windows_r: %d",windows_l[neg], windows_r[neg]);
    }

    //0:neg_edge; 1:pos_edge
    if ((windows_r[1] - windows_l[1]) == 0xf) {
        sel_posedge = 1;
        rx_dqs_val = windows_r[0] > 0 ? windows_r[0] - 1 : 0;
    } else if ((windows_r[0] - windows_l[0]) == 0xf) {
        sel_posedge = 0;
        rx_dqs_val = 0;
    } else {
        sel_posedge = 1;
        APSRAM_TRACE(0, "%s: rx dqs training fail", __func__);
    }

    hal_apsram_set_rx_edge_sel(id, sel_posedge);
    hal_apsram_set_rxdqs_dly(id, 0, rx_dqs_val);
    APSRAM_TRACE(2,"apsram id: %d calib result, edge sel: %d, rx_dqs: %d", id, sel_posedge, rx_dqs_val);
}

static void apsram_rx_gate_lat_calib(enum HAL_APSRAM_ID_T id, struct APSRAM_CTRL_CFG_T *ctrl_cfg)
{
    uint32_t rx_gate_val = 0;
    uint32_t rx_gate_calib = 0;
    uint32_t rx_dqs_min;
    uint32_t rx_dqs_max;
    uint8_t valid_square[PSRAM_WINDOW_SIZE];

    memset(valid_square, 0, sizeof(valid_square));
    hal_apsram_set_rx_range_dly(id, 0);
    hal_apsram_set_rxclk_sel_dly(id, ctrl_cfg->use_rclk);
    hal_apsram_set_rx_edge_sel(id, 0);

    rx_dqs_min = ctrl_cfg->rclk_dqs_min;
    rx_dqs_max = ctrl_cfg->rclk_dqs_max;
    APSRAM_TRACE(0, "rx_dqs_min = 0x%x, rx_dqs_max = 0x%x", rx_dqs_min, rx_dqs_max);
    APSRAM_TRACE_LINEFEED();
    APSRAM_TRACE(0, "apsram rx gate latency calib start:");

    for (int rx_gate = 0; rx_gate <= 7; rx_gate++) {
        APSRAM_TRACE(0, "rx_gate = 0x%x", rx_gate);
        hal_apsram_set_rx_gate_lat(id, rx_gate);
        for(int rdqs = rx_dqs_min; rdqs <= rx_dqs_max; rdqs += 1) {
            hal_apsram_set_rxdqs_dly(id, APSRAM_RX_DQS_SEL_ALL, rdqs);
            APSRAM_TRACE(0, "rxdqs_dly = 0x%x", rdqs);
            valid_square[rdqs] = apsram_check_wr_valid(id, ctrl_cfg->calib_use_xdma);
        }

        int volume = 0xf;
        APSRAM_TRACE_LINEFEED();
        for (int i = 0; i <= volume; i++){
            APSRAM_TRACENOCRLF_NOTS(0, "  %d", valid_square[i]);
        }
        APSRAM_TRACE_LINEFEED();

        int calib_val = find_apsram_largest_window_of_1d_array(valid_square, volume);
        int windows_l = (calib_val >> 8) & 0xFF;
        int windows_r = calib_val & 0xFF;

        APSRAM_TRACE(2,"windows_l: %d , windows_r: %d, windows_r - windows_l: %d",windows_l, windows_r,  windows_r - windows_l);
        if (windows_r - windows_l > rx_gate_calib) {
            rx_gate_calib = windows_r - windows_l;
            rx_gate_val = rx_gate;
        }
        APSRAM_TRACE(2,"rx_gate_calib: %d, rx_gate_val: %d", rx_gate_calib, rx_gate_val);
    }

    hal_apsram_set_rx_gate_lat(id, rx_gate_val);
}


static void apsram_calib_on_8dqs_1d(enum HAL_APSRAM_ID_T id, struct APSRAM_CTRL_CFG_T *ctrl_cfg)
{
    uint16_t volume;
    uint32_t calib_val;
    uint32_t rx_dqs;
    uint32_t rx_dqs_min;
    uint32_t rx_dqs_max;
    uint32_t val;
    uint8_t windows_l = 0, windows_r = 0;
    uint8_t valid_square[8][PSRAM_WINDOW_SIZE];

    memset(valid_square, 0, sizeof(valid_square));

    hal_apsram_set_rx_range_dly(id, 0);
    hal_apsram_set_rxclk_sel_dly(id, ctrl_cfg->use_rclk);
    hal_apsram_set_rx_edge_sel(id, 0);

    rx_dqs_min = ctrl_cfg->rclk_dqs_min;
    rx_dqs_max = ctrl_cfg->rclk_dqs_max;
    APSRAM_TRACE_LINEFEED();
    APSRAM_TRACE(0, "apsram rx dqs calibi start: ");

    for(int rdqs = rx_dqs_min; rdqs <= rx_dqs_max; rdqs += 1) {
        hal_apsram_set_rxdqs_dly(id, APSRAM_RX_DQS_SEL_ALL, rdqs);
        APSRAM_TRACE(0, "rxdqs_dly = 0x%x", rdqs);
        val = apsram_check_8dqs_wr_valid(id, ctrl_cfg->calib_use_xdma);
        for (int i = 0; i < 8; i++) {
            valid_square[i][rdqs] = ((val >> i) & 1);
        }
    }

    APSRAM_TRACE_LINEFEED();
    for (int i_dqs = 0; i_dqs < 8; i_dqs++) {
        APSRAM_TRACE(2,"apsram dqs %d", i_dqs);
        APSRAM_TRACE_LINEFEED();
        for (int j = 0; j <= 0xF; j++) {
            APSRAM_TRACENOCRLF_NOTS(0, "  %d", valid_square[i_dqs][j]);
        }
        APSRAM_TRACE_LINEFEED();
        APSRAM_TRACE_LINEFEED();
    }

    volume = 0xF;
    for (int i = 0; i < 8; i++) {
        calib_val = find_apsram_largest_window_of_1d_array(&valid_square[i][0], volume);
        windows_l = (calib_val >> 8) & 0xFF;
        windows_r = calib_val & 0xFF;
        // APSRAM_TRACE(2,"windows_l: %d, windows_r: %d", windows_l, windows_r);
        rx_dqs = ((windows_l + windows_r) >> 1);
        APSRAM_TRACE(2,"dqs %d, rx_dqs: %d", i, rx_dqs);
        hal_apsram_set_rxdqs_dly(id, i, rx_dqs);
    }
}

void apsram_rx_calib(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
    // apsram rx mode select
    hal_apsram_set_rx_mode_calib(id);

    if (apsram_cfg->ctrl_cfg->use_rclk == 1) {
        apsram_rx_gate_lat_calib(id, apsram_cfg->ctrl_cfg);
    }

    if (apsram_cfg->ctrl_cfg->apsram_dqs_num == APSRAM_RX_1_DQS) {
        apsram_calib_on_1d(id, apsram_cfg->ctrl_cfg);
    } else if (apsram_cfg->ctrl_cfg->apsram_dqs_num == APSRAM_RX_8_DQS) {
        apsram_calib_on_8dqs_1d(id, apsram_cfg->ctrl_cfg);
    } else {
        // To do
    }

    if (apsram_cfg->ctrl_cfg->dyn_freq_en == 1) {
        hal_apsram_save_calib_info(id, apsram_cfg->ctrl_cfg->dyn_freq_id);
    }
}

void apsram_calib(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
    if (apsram_cfg->ctrl_cfg->dyn_freq_en == 1) {
        // dyn_freq_1 calib
        apsram_cfg->ctrl_cfg->dyn_freq_id = 1;
        hal_apsram_mc_set_freq(apsram_cfg->ctrl_cfg->apsram_dyn_freq[1] * 1000000);
        APSRAM_TRACE(2,"apsram speed %d", apsram_cfg->ctrl_cfg->apsram_dyn_freq[1]);
        apsram_rx_calib(id, apsram_cfg);

        // dyn_freq_0 calib
        apsram_cfg->ctrl_cfg->dyn_freq_id = 0;
        hal_apsram_mc_set_freq(apsram_cfg->ctrl_cfg->apsram_dyn_freq[0] * 1000000);
        APSRAM_TRACE(2,"apsram speed %d", apsram_cfg->ctrl_cfg->apsram_dyn_freq[0]);
        apsram_rx_calib(id, apsram_cfg);
    } else {
        apsram_rx_calib(id, apsram_cfg);
    }
}

void apsram_struct_init(struct APSRAM_CONFIG_T *apsram_cfg)
{
    if (apsram_cfg->apsram_type == APSRAM_TYPE_SCAN) {
        apsram_cfg->device_cfg = &apsram_device_64a_cfg;
        apsram_cfg->device_timing = &apsram_64a_timing;
        apsram_cfg->mr_cfg = &apsram_64a_mr;
        apsram_cfg->ctrl_cfg = &apsram_ctrl_cfg;
    } else if (apsram_cfg->apsram_type == APSRAM_TYPE_DDRV) {
        apsram_cfg->device_cfg = &apsram_device_64b_cfg;
        apsram_cfg->device_timing = &apsram_64b_timing;
        apsram_cfg->mr_cfg = &apsram_64b_mr;
        apsram_cfg->ctrl_cfg = &apsram_ctrl_cfg;
    }
}

int apsram_data_bus_init(struct APSRAM_CONFIG_T *apsram_cfg)
{
    uint32_t type;
    uint32_t size;
    uint32_t data_bus;

#if defined(APSRAM_CLASSIFY_DDRV)
    type = APSRAM_TYPE_DDRV;
#else
    type = APSRAM_TYPE_SCAN;
#endif

#ifdef APSRAM_64M_MODE
    size = APSRAM_SIZE_64M;
#elif defined(APSRAM_128M_MODE)
    size = APSRAM_SIZE_128M;
#elif defined(APSRAM_256M_MODE)
    size = APSRAM_SIZE_256M;
#else
    size = APSRAM_SIZE_32M;
#endif

#ifdef APSRAM_X128_MODE
    data_bus = APSRAM_DATA_BUS_X128;
#elif defined(APSRAM_2X64_MODE)
    data_bus = APSRAM_DATA_BUS_2X64;
#else
    data_bus = APSRAM_DATA_BUS_X64;
#endif

    apsram_cfg->apsram_type = type;
    apsram_cfg->apsram_size = size;
    apsram_cfg->apsram_data_bus = data_bus;

    APSRAM_TRACE(1, "apsram cfg type = %d, data bus = %d, size = %d", type, data_bus, size);

    return 0;
}

void apsram_device_check(struct APSRAM_CONFIG_T *apsram_cfg)
{
    uint32_t eid[2] = {0};
    uint32_t apsram_ver;
    enum HAL_APSRAM_ID_T id;

    for (id = HAL_APSRAM_ID_0; id < HAL_APSRAM_ID_QTY; id++) {
        apsram_ver = 0;
        hal_apsram_get_eid(id, apsram_cfg, eid);
        APSRAM_TRACE(1, "apsram id: %d, APMLOT= 0x%x, WAFER = 0x%x", id, eid[0], eid[1]);

        if (eid[0] == APSRAM_VERSION_A1 && eid[1] == 1) {
            apsram_ver = APSRAM_DEVICE_VERSION_A1;
        } else if (eid[0] == APSRAM_VERSION_A2 && ((eid[1] > 2 && eid[1] < 9) || eid[1] == 0x11)) {
            apsram_ver = APSRAM_DEVICE_VERSION_A1;
        } else if (eid[0] == APSRAM_VERSION_A3 && (eid[1] > 2 && eid[1] < 6)) {
            apsram_ver = APSRAM_DEVICE_VERSION_A3;
        }

        apsram_cfg->device_cfg->device_ver[id] = apsram_ver;
        APSRAM_TRACE(1, "apsram id %d: device_type[0]= 0x%x", id, apsram_cfg->device_cfg->device_ver[id]);
    }

    hal_apsram_ctrl_reset();
}


#endif
