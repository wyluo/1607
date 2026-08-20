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
#include "cmsis.h"
#include "norflash_gd25q32c.h"
#include "hal_norflaship.h"
#include "norflash_drv.h"
#include "hal_norflash.h"
#include "string.h"
#include "crc_c.h"
#include "hal_timer.h"
#include "hal_trace.h"
#ifdef __ARMCC_VERSION
#include "link_sym_armclang.h"
#endif
#include "ramrun_flash_test.h"
#if 0
#define TEST_TRACE TRACE_IMM
#else
#define TEST_TRACE(level,...)
#endif

#define TEST_TRACE_FORCE TRACE_IMM

#define PAGE_SIZE   0x100

#define TEST_STRESS_SIZE 0x2000
#define TEST_1K_PAGE_SIZE   0x400
#define PROGRAM_LOOP_CNT  100

#define TEST_PLANE_PAGE_SIZE    (PAGE_SIZE)
#define TEST_PLANE_SIZE    TEST_PLANE_PAGE_SIZE*32*2

#define PLANE_PROGRAM_LOOP_CNT 1

#define PLANE_PROGRAM_PATTERN0 0xAA
#define PLANE_PROGRAM_PATTERN1 0x55

#define VT_SANC_MAGIC_NUMBER 0xCAC0FFEA

extern uint8_t r_buff[];
extern uint8_t w_buff[];

#ifndef TEST_MODE_DMA
#define TEST_MODE_DMA                       0
#endif

#if (TEST_MODE_DMA)
#include "hal_dma.h"

static uint32_t rx_dma_buf[0x1100 / 4];
#endif

static bool test_mode1_verify = false;
static bool test_mode2_verify = false;
static bool test_mode_read_verify = false;

static inline void _norflash_wpr_pin_ctrl(enum HAL_FLASH_ID_T id, uint32_t v)
{
    norflaship_wpr_pin(id, v);
#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        norflaship_cs1_wpr_pin(id, v);
    }
#endif
}

static inline void _norflash_tx_cmd(enum HAL_FLASH_ID_T id, uint8_t cmd, uint8_t len)
{
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, cmd, len);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);
}

// PUYA BL STESS TEST
// STEP 1
// cmd: 0x96+0x69+0xA8
static int _test_mode_enable(enum HAL_FLASH_ID_T id)
{
#define CHECK_TEST_MODE_LOOP 0
    uint8_t value;
    int ret = 0;
    TEST_TRACE(1, "\n");
    TEST_TRACE_FORCE(1, "ENTER TEST MODE...");
    _norflash_wpr_pin_ctrl(id, 0);
    norflaship_ext_tx_cmd(id, 0x96, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);
    norflaship_ext_tx_cmd(id, 0x69, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);
    norflaship_ext_tx_cmd(id, 0xa8, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);

    do {
        norflaship_clear_fifos(id);
        _norflash_wpr_pin_ctrl(id, 1);
        norflaship_ext_tx_cmd(id, 0x06, 0);
        norflaship_cmd_done(id);
        _norflash_wpr_pin_ctrl(id, 0);
    //    hal_sys_timer_delay_us(1000);
        norflaship_clear_fifos(id);
        _norflash_wpr_pin_ctrl(id, 1);
        norflaship_ext_rx_cmd(id, 0x05, 0, 1);
        norflaship_cmd_done(id);
        _norflash_wpr_pin_ctrl(id, 0);

        norflaship_rxfifo_empty_wait(id);
        value = norflaship_read_rxfifo(id);
        if(value == 0x02) {
            TEST_TRACE_FORCE(1, "ENTER TEST MODE: DONE");
            ret = 0;
        } else {
            TEST_TRACE(1, "ENTER TEST MODE: FALSE");
            TEST_TRACE_FORCE(1, "%s 4 value = 0x%02x", __func__, value);
            ret = 1;
        }
        hal_sys_timer_delay_us(1000);
    } while(CHECK_TEST_MODE_LOOP);

    return ret;
}

// STEP 2
// cmd: 0xD0+0x01000B+0x28
static int _test_mode_set_vbl(enum HAL_FLASH_ID_T id)
{
    uint8_t value;
    uint8_t data[] = {0x0B, 0x00, 0x01, 0x28,};

    norflaship_clear_txfifo(id);
    norflaship_write_txfifo(id, data, 4);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xD0, 4);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);

    norflaship_clear_fifos(id);
    norflaship_write_txfifo(id, data, 4);
    _norflash_wpr_pin_ctrl(id, 1);
    value = 0;
    norflaship_ext_rx_cmd(id, 0xD9, 4, 1);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    norflaship_rxfifo_empty_wait(id);
    value = norflaship_read_rxfifo(id);

    if(value == 0x28) {
        TEST_TRACE_FORCE(1, "SET VBL: DONE");
        return 0;
    } else {
        TEST_TRACE_FORCE(1, "VALUE: 0x%02x", value);
        TEST_TRACE_FORCE(1, "SET VBL: FAIL");
        return 1;
    }
}

// STEP 3
// cmd: 0x05+0x11+0x50
static int _test_qp_mode_set(enum HAL_FLASH_ID_T id)
{
    uint8_t value = 0;

    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0x50, 0);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);

    norflaship_clear_txfifo(id);
    value = 0x50;
    norflaship_write_txfifo(id, &value, 1);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0x11, 1);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);

    norflaship_clear_txfifo(id);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_rx_cmd(id, 0x15, 0, 1);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    norflaship_rxfifo_empty_wait(id);
    value = norflaship_read_rxfifo(id);
    if(value == 0x50) {
        TEST_TRACE_FORCE(1, "QP MODE SET: DONE");
        return 0;
    } else {
        TEST_TRACE_FORCE(1, "VALUE: 0x%02x", value);
        TEST_TRACE_FORCE(1, "QP MODE SET: FAIL");
        return 1;
    }
}

static int _test_write_do(enum HAL_FLASH_ID_T id, uint32_t start_address, const uint8_t *buffer, uint32_t len)
{
    enum HAL_NORFLASH_RET_T ret;
    uint32_t POSSIBLY_UNUSED remains;
    uint8_t cmd;

    cmd = 0x02;
    norflaship_clear_txfifo(id);

#if (CHIP_FLASH_CTRL_VER <= 1)
    norflaship_v1_write_txfifo_all(id, buffer, len);
#else
    remains = norflaship_write_txfifo_start(id, buffer, len);
#endif
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_cmd_addr(id, GD25Q32C_CMD_WRITE_ENABLE, 0);
    _norflash_wpr_pin_ctrl(id, 0);
#if (CHIP_FLASH_CTRL_VER >= 2)
    norflaship_ext_addr(id, start_address);
#endif
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_cmd_addr(id, cmd, start_address);
    _norflash_wpr_pin_ctrl(id, 0);
#if (CHIP_FLASH_CTRL_VER >= 2)
    while (remains > 0) {
        buffer += len - remains;
        len = remains;
        remains = norflaship_write_txfifo_cont(id, buffer, len);
    }
#endif

    norflaship_busy_wait(id);
    _norflash_wpr_pin_ctrl(id, 1);
    ret = norflash_status_WIP_1_wait(id, 0);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    return ret;
}

static void _test_set_buff(uint8_t *buff,uint32_t len, uint32_t page_len, uint8_t pattern0, uint8_t pattern1)
{
    uint8_t *p;
    for(int i = 0; i < len/page_len; i++) {
        p = buff + (page_len/2)*i;
        memset(p, pattern0, (page_len/2));

        p = buff + (page_len/2)*(i+1);
        memset(p, pattern1, (page_len/2));
    }
}

// STEP 4
// cmd: 0x06+0x02+0xFEF000+（128byte 0xAA+128byte 0x55）*4
// 0xFEF000 ~ 0xFFFFFF
static int _test_program(enum HAL_FLASH_ID_T id)
{
    uint32_t n, i;
    uint32_t addr;
    int ret = 0;

    _test_set_buff((uint8_t*)r_buff, TEST_1K_PAGE_SIZE, PAGE_SIZE, 0xAA, 0x55);
    for(n = 0; n < PROGRAM_LOOP_CNT; n++) {
        for(i = 0; i < TEST_STRESS_SIZE/TEST_1K_PAGE_SIZE; i++) {
            addr = 0xFEF000 + i*TEST_1K_PAGE_SIZE;
            ret = _test_write_do(id, addr, r_buff, TEST_1K_PAGE_SIZE);
            if(ret) {
                break;
            }
            TEST_TRACE(1, "PROGRAM: 0x%08x", addr);
        }
        TEST_TRACE(1, "PROGRAM LOOP: %03d", n+1); TRACE_FLUSH();
    }
    TEST_TRACE_FORCE(1, "PROGRAM LOOP: DONE"); TRACE_FLUSH();
    return ret;
}

// STEP 5：Reset VLB register and QP mode
// Reset VBL CMD：0xD0+0x01000B+0x2C
// Reset QP mode CMD: 0x50+0x11+0x40
static int _test_mode_reset_vlb_and_qp(enum HAL_FLASH_ID_T id)
{
    uint8_t value;
    uint8_t data[] = {0x0B, 0x00, 0x01, 0x2C,};
    int ret = 0;

    norflaship_clear_txfifo(id);
    norflaship_write_txfifo(id, data, 4);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xD0, 4);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);

    norflaship_clear_fifos(id);
    norflaship_write_txfifo(id, data, 4);
    _norflash_wpr_pin_ctrl(id, 1);
    value = 0;
    norflaship_ext_rx_cmd(id, 0xD9, 4, 1);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    norflaship_rxfifo_empty_wait(id);
    value = norflaship_read_rxfifo(id);
    if(value == 0x2C) {
        TEST_TRACE_FORCE(1, "VLB RESET: DONE");
    } else {
        TEST_TRACE_FORCE(1, "VLB RESET: FAIL");
        ret = 1;
    }

    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0x50, 0);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);

    norflaship_clear_txfifo(id);
    value = 0x40;
    norflaship_write_txfifo(id, &value, 1);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0x11, 1);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);

    norflaship_clear_txfifo(id);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_rx_cmd(id, 0x15, 0, 1);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    norflaship_rxfifo_empty_wait(id);
    value = norflaship_read_rxfifo(id);
    if(value == 0x40) {
        TEST_TRACE_FORCE(1, "QP RESET: DONE");
    } else {
        TEST_TRACE_FORCE(1, "VALUE: 0x%02x", value);
        TEST_TRACE_FORCE(1, "QP RESET: FAIL");
        ret = 1;
    }
    return ret;
}

// STEP 6 ：CMD 0x66+0x99(exit test mode)
static void _test_mode_disable(enum HAL_FLASH_ID_T id)
{
    TEST_TRACE(1, "\n");
    TEST_TRACE(1, "EXIT TEST MODE");
    _norflash_tx_cmd(id, 0x66, 0);
    _norflash_tx_cmd(id, 0x99, 0);

    TEST_TRACE(1, "EXIT TEST MODE DONE");
}

POSSIBLY_UNUSED
static void _test_mode2_enable(enum HAL_FLASH_ID_T id)
{
#if 0
    norflaship_clear_fifos(id);
    uint8_t a[3] = { 0x01, 0x01, 0x00, };
    norflaship_write_txfifo(id, a, 3);
    norflaship_ext_rx_cmd(id, 0xd9, 3, 1);
    norflaship_rxfifo_empty_wait(id);
    a[0] = norflaship_read_rxfifo(id);
    norflaship_cmd_done(id);
    TEST_TRACE(0, "*** Before TEST MODE2 STATUS: 0x%02X", a[0]);
#endif

    norflaship_ext_tx_cmd(id, 0x96, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);
    norflaship_ext_tx_cmd(id, 0x69, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);
    norflaship_ext_tx_cmd(id, 0x8a, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);
    static const uint8_t buf[] =  { 0x01, 0x07, 0xfe, 0xb4, };
    norflaship_clear_fifos(id);
    norflaship_write_txfifo(id, buf, sizeof(buf));
    norflaship_ext_tx_cmd(id, 0xd0, sizeof(buf));
    norflaship_cmd_done(id);
    TEST_TRACE_FORCE(1, "ENTER TEST MODE2: DONE");

#if 0
    norflaship_clear_fifos(id);
    uint8_t b[3] = { 0x01, 0x01, 0x00, };
    norflaship_write_txfifo(id, b, 3);
    norflaship_ext_rx_cmd(id, 0xd9, 3, 1);
    norflaship_rxfifo_empty_wait(id);
    b[0] = norflaship_read_rxfifo(id);
    norflaship_cmd_done(id);
    TEST_TRACE(0, "*** After TEST MODE2 STATUS: 0x%02X", b[0]);
#endif
}

static bool _test_mode_verify_data(enum HAL_FLASH_ID_T id, uint32_t addr, uint32_t len, int dual_chip_en)
{
    int ret = true;
    uint32_t div = 16;
    uint32_t result_cnt = 1;
    uint32_t rx_len;
    uint8_t tx_buf[5];
    uint32_t sector_size = FLASH_SECTOR_SIZE_IN_BYTES;
    uint8_t verif_cmd = 0xDB;

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (dual_chip_en) {
#if (CHIP_FLASH_CTRL_VER <= 6)
        // Quad-input: /4 (1 cycle per 4 bits)
        div /= 4;
        // Dual-chip: x2
        // Quad-input: x4 (1 line valid inside 4 lines)
        result_cnt = result_cnt * 2 * 4;
#else
        result_cnt *= 2;
#endif
        addr /= 2;
        sector_size *= 2;
    }
#endif

    rx_len = len / div + result_cnt;
#if (TEST_MODE_DMA)
    if (TEST_MODE_DMA & (1 << id)) {
        // Align to 4-byte
        rx_len = (rx_len + 3) & ~0x3;
    }
#endif

    ASSERT((len >= sector_size && (len & (sector_size - 1)) == 0 && rx_len <= 0x1FFF), "%s: Bad len=%u", __func__, len);

    norflaship_clear_fifos(id);
    memset(tx_buf, 0, sizeof(tx_buf));
    tx_buf[0] = (addr >> 16) & 0xff;
    tx_buf[1] = (addr >> 8) & 0xff;
    tx_buf[2] = (addr >> 0) & 0xff;
    tx_buf[3] = 0xaa;
    tx_buf[4] = 0x55;
    norflaship_write_txfifo(id, tx_buf, sizeof(tx_buf));

#if (TEST_MODE_DMA)
    enum HAL_DMA_RET_T dma_ret;
    struct HAL_DMA_CH_CFG_T dma_cfg;

    if (TEST_MODE_DMA & (1 << id)) {
        ASSERT(rx_len <= sizeof(rx_dma_buf), "rx_len too large: %u", rx_len);

        norflaship_dma_rx_size(id, 4);
        norflaship_dmactrl_rx_en(id, true);

        enum HAL_DMA_PERIPH_T periph;
        uint8_t ch;

        if (0) {
    #ifdef FLASH1_CTRL_BASE
        } else if (id == HAL_FLASH_ID_1) {
            periph = HAL_GPDMA_FLASH1;
    #endif
    #ifdef FLASH2_CTRL_BASE
        } else if (id == HAL_FLASH_ID_2) {
            periph = HAL_GPDMA_FLASH2;
    #endif
        } else {
            periph = HAL_GPDMA_FLASH0;
        }

        ch = hal_gpdma_get_chan(periph, HAL_DMA_HIGH_PRIO);
        ASSERT(ch != HAL_DMA_CHAN_NONE, "Failed to get dma chan");

        memset(&dma_cfg, 0, sizeof(dma_cfg));
        dma_cfg.handler = NULL;
        dma_cfg.dst = (uint32_t)rx_dma_buf;
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.dst_periph = 0;
        dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
        dma_cfg.src = 0;
        dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.src_periph = periph;
        dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
        dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
        dma_cfg.try_burst = 0;
        dma_cfg.ch = ch;
        dma_cfg.src_tsize = rx_len / 4;

        dma_ret = hal_dma_start(&dma_cfg);
        if (dma_ret != HAL_DMA_OK) {
            ASSERT(false, "%s: Failed to start dma: %d", __func__, dma_ret);
        }
    }
#endif

    if (test_mode1_verify) {
        _norflash_wpr_pin_ctrl(id, 1);
    }

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (dual_chip_en) {
#if (CHIP_FLASH_CTRL_VER <= 6)
        norflaship_cfg_rx_fifo_width(id, 4);
        norflaship_ext_rx_cmd_rx_4x(id, verif_cmd, sizeof(tx_buf), rx_len);
        // Change to word (uint32_t) count
        rx_len /= 4;
#else
        norflaship_ext_rx_cmd(id, verif_cmd, sizeof(tx_buf), rx_len);
#endif
    } else
#endif
    {
        norflaship_ext_rx_cmd(id, verif_cmd, sizeof(tx_buf), rx_len);
    }

#if (TEST_MODE_DMA)
    if (TEST_MODE_DMA & (1 << id)) {
        while (hal_dma_chan_busy(dma_cfg.ch));
        hal_dma_free_chan(dma_cfg.ch);

        norflaship_dma_rx_size(id, 1);
        norflaship_dmactrl_rx_en(id, false);
    }
#endif

    uint32_t buf[2];
    uint8_t val0 = 0;
    uint8_t val1 = 0;
    uint32_t i;
    uint32_t j = 0;

    for (i = 0; ; i++) {
        if (0) {
#if (TEST_MODE_DMA)
        } else if (TEST_MODE_DMA & (1 << id)) {
            if (i >= rx_len) {
                break;
            }
#if (5 <= CHIP_FLASH_CTRL_VER && CHIP_FLASH_CTRL_VER <= 6)
            if (dual_chip_en) {
                // Process by word
                buf[j++] = *((uint32_t *)rx_dma_buf + i);
            } else
#endif
            {
                // Process by byte
                buf[j++] = *((uint8_t *)rx_dma_buf + i);
            }
#endif
        } else {
            if (!norflaship_is_busy(id) && norflaship_rxfifo_is_empty(id)) {
                break;
            }
            norflaship_rxfifo_empty_wait(id);
            buf[j++] = norflaship_read_rxfifo(id);
        }

#if (CHIP_FLASH_CTRL_VER >= 5)
        if (dual_chip_en) {
#if (CHIP_FLASH_CTRL_VER <= 6)
            if (j == 2) {
                uint8_t v0 = 0;
                uint8_t v1 = 0;
                uint32_t k;
                for (k = 0; k < 4; k++) {
                    v0 |= ((buf[0] >> (1 + 8 * k)) & 1) << (7 - k);
                    v1 |= ((buf[0] >> (5 + 8 * k)) & 1) << (7 - k);
                }
                for (k = 0; k < 4; k++) {
                    v0 |= ((buf[1] >> (1 + 8 * k)) & 1) << (3 - k);
                    v1 |= ((buf[1] >> (5 + 8 * k)) & 1) << (3 - k);
                }
                val0 = v0;
                val1 = v1;
                j = 0;
            }
#else
            if (j == 2) {
                val0 = ((buf[0] & 0xF) << 4) | (buf[1] & 0xF);
                buf[0] >>= 4;
                buf[1] >>= 4;
                val1 = ((buf[0] & 0xF) << 4) | (buf[1] & 0xF);
                j = 0;
            }
#endif
        } else
#endif
        {
            val0 = buf[0];
            j = 0;
        }

        if (val0 != 0 || val1 != 0) {
            uint32_t rough_addr, err_addr;
            uint32_t bit_pos;
#if (CHIP_FLASH_CTRL_VER >= 5)
            if (dual_chip_en) {
                rough_addr = (addr << 1) + i / 2 * 16 * 2;
                uint32_t pos0 = __CLZ(val0);
                uint32_t pos1 = __CLZ(val1);
                if (pos0 > pos1) {
                    pos0 = pos1;
                }
                bit_pos = pos0 - 24;
                err_addr = rough_addr + bit_pos * 2 * 2;
            } else
#endif
            {
                rough_addr = addr + i * 16;
                bit_pos = __CLZ(val0);
                bit_pos = bit_pos - 24;
                err_addr = rough_addr + bit_pos * 2;
            }
            //TEST_TRACE(0, "i=0x%X rough_addr=0x%08X val=0x%02X/0x%02X bit_pos=%u err_addr=0x%08X", i, rough_addr, val0, val1, bit_pos, err_addr);
            err_addr += get_flash_base_addr(id);
            TEST_TRACE(0, "Verif failed @ 0x%08X %s", err_addr, dual_chip_en ? "(DUAL-CHIP)" : "");
#if (TEST_MODE_DMA)
            if ((TEST_MODE_DMA & (1 << id)) == 0)
#endif
            {
                // Make sure the cmd is done
                ++i;
                while (norflaship_is_busy(id) || !norflaship_rxfifo_is_empty(id)) {
                    norflaship_rxfifo_empty_wait(id);
                    norflaship_read_rxfifo(id);
                    ++i;
                }
            }
            ret = false;
            break;
        }
    }

#if (TEST_MODE_DMA)
    if ((TEST_MODE_DMA & (1 << id)) == 0)
#endif
    {
        if (i > rx_len) {
            static uint32_t err_cnt = 0;

            if ((err_cnt++ % 0x20) == 0) {
                TEST_TRACE(0, "Warning: [%4u] read_cnt %u (expecting %u)", err_cnt, i, rx_len);
            }
        }
    }

#if (CHIP_FLASH_CTRL_VER >= 5)
#if (CHIP_FLASH_CTRL_VER <= 6)
    if (dual_chip_en) {
        norflaship_cfg_rx_fifo_width(id, 1);
    }
#endif
#endif

    if (test_mode1_verify) {
        _norflash_wpr_pin_ctrl(id, 0);
    }

    return ret;
}

POSSIBLY_UNUSED
static void _test_mode2_disable(enum HAL_FLASH_ID_T id)
{
    norflaship_ext_tx_cmd(id, 0x66, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);
    norflaship_ext_tx_cmd(id, 0x99, 0);
    norflaship_cmd_done(id);

    TEST_TRACE_FORCE(1, "EXIT TEST MODE2");
}

static bool _test_mode_plane_program_verify(enum HAL_FLASH_ID_T id)
{
    POSSIBLY_UNUSED uint32_t base_addr = get_flash_base_addr(id);
    uint32_t cnt;
    uint32_t addr;
    uint32_t check_len = 0x1000 * 16;
    uint32_t i;
    bool verify_result;
    int dual_chip_en = false;

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        dual_chip_en = true;
#if (CHIP_FLASH_CTRL_VER <= 6)
        check_len = 0x1000 * 4;
#endif
    }
#endif

    cnt = hal_norflash_get_flash_total_size(id) / check_len;

    for(i = 0; i < cnt; i ++) {
        addr = i * check_len;
        verify_result = _test_mode_verify_data(id, addr, check_len, dual_chip_en);
        if(!verify_result) {
            TEST_TRACE(1, "plane program verify: 0x%08x FAIL", addr + base_addr);
            goto _VERIFY_FAIL;
        }
        if((addr & (0x00100000 - 1)) == 0) {
            TEST_TRACE(1, "plane program verify: 0x%08x OK", addr + base_addr);
            TRACE_FLUSH();
        }
    }
    TEST_TRACE_FORCE(1, "PLANE PROGRAM VERIFY: PASS"); TRACE_FLUSH();
    return true;

_VERIFY_FAIL:
    TEST_TRACE_FORCE(1, "PLANE PROGRAM VERIFY: NG"); TRACE_FLUSH();
    return false;
}

static int _test_bl_stress(enum HAL_FLASH_ID_T id)
{
    int ret;

    norflash_pre_operation(id);
    _test_mode_enable(id);
    ret = _test_mode_set_vbl(id);
    if(ret) {
        ret = 2;
        goto _func_fail;
    }

    ret = _test_qp_mode_set(id);
    if(ret) {
        ret = 3;
        goto _func_fail;
    }

    ret = _test_program(id);
    if(ret) {
        ret = 4;
        goto _func_fail;
    }

    ret = _test_mode_reset_vlb_and_qp(id);
    if(ret) {
        ret = 5;
        goto _func_fail;
    }
    _test_mode_disable(id);
    norflash_post_operation(id);
    return 0;
    goto _func_fail;
_func_fail:
    norflash_post_operation(id);
    return ret;
}

static int norflash_testmode_status_WIP1(enum HAL_FLASH_ID_T id)
{
    uint32_t status;

    _norflash_wpr_pin_ctrl(id, 1);
#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        uint8_t s[2];
        norflash_dual_chip_read_status_s0_s7(id, s, s + 1);
        status = s[0] | s[1];
    } else
#endif
    {
        status = norflash_read_status_s0_s7(id);
    }
    _norflash_wpr_pin_ctrl(id,0);

    return !!(status & 1);
}

static int norflash_testmode_status_WIP_1_ext(enum HAL_FLASH_ID_T id)
{
#define WAIT_TIMEOUT_US   1000*1000
#define WAIT_TIMEOUT_SLOT 100
    volatile int wait = WAIT_TIMEOUT_US / WAIT_TIMEOUT_SLOT;
    int r = 0;

    while (norflash_testmode_status_WIP1(id)) {
        hal_sys_timer_delay_us(WAIT_TIMEOUT_SLOT);
        wait--;
        if (wait == 0) {
            TEST_TRACE(1, "%s: timeout %d us", __func__, WAIT_TIMEOUT_US);
#if (CHIP_FLASH_CTRL_VER >= 5)
            if (norflaship_get_dual_chip_mode(id)) {
                uint8_t s[2];
                _norflash_wpr_pin_ctrl(id, 1);
                norflash_dual_chip_read_status_s0_s7(id, s, s + 1);
                _norflash_wpr_pin_ctrl(id,0);
                TEST_TRACE(1, "status_s0_s7: %x %x", s[0], s[1]);
            } else
#endif
            {
                POSSIBLY_UNUSED uint32_t status;
                _norflash_wpr_pin_ctrl(id, 1);
                status = norflash_read_status_s0_s7(id);
                _norflash_wpr_pin_ctrl(id,0);
                TEST_TRACE(1, "status_s0_s7: %x", status);
            }
            r = -1;
            break;
        }
    }
    return r;
}

//cmd: 0x60h
static void _test_chip_erase(enum HAL_FLASH_ID_T id)
{
    // int ret;
    // norflaship_clear_txfifo(id);

    _norflash_tx_cmd(id, GD25Q32C_CMD_WRITE_ENABLE, 0);
    _norflash_tx_cmd(id, GD25Q32C_CMD_CHIP_ERASE, 0);
    norflash_testmode_status_WIP_1_ext(id);

    TEST_TRACE_FORCE(1, "CHIP ERASE DONE"); TRACE_FLUSH();
}

POSSIBLY_UNUSED
static bool _test_chip_erase_verify(enum HAL_FLASH_ID_T id)
{
    uint8_t *p = (uint8_t*)get_flash_base_addr(id);
    uint32_t total_size = hal_norflash_get_flash_total_size(id);
    uint32_t i;

    for(i = 0; i < total_size; i++) {
        if(p[i] != 0xff) {
            TEST_TRACE(1, "%s: data verify fail! @0x%x(0x%02x) != 0xff", __func__, (uint32_t)&p[i], p[i]);
            return false;
        }
    }
    TEST_TRACE_FORCE(1, "CHIP ERASE VERIFY DONE"); TRACE_FLUSH();
    return true;
}

static int _test_plane_program(enum HAL_FLASH_ID_T id, uint32_t start_address, uint8_t *buffer, uint32_t len)
{
    uint32_t remains;
    enum HAL_NORFLASH_RET_T ret;
    uint32_t send_len;
    uint8_t *p = buffer;

    buffer[2] = start_address&0xff;
    buffer[1] = (start_address>>8)&0xff;
    buffer[0] = (start_address>>16)&0xff;

    norflaship_busy_wait(id);
    norflaship_clear_fifos(id);
    send_len = 3;
    remains = norflaship_write_txfifo_start(id, buffer, send_len);
    while (remains > 0) {
        buffer +=  (send_len - remains);
        send_len = remains;
        remains = norflaship_write_txfifo_cont(id, buffer, send_len);
    }

    // jump 4 bytes.
    send_len = len - 1;
    buffer = p + 4;
    norflaship_busy_wait(id);

    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xDA, send_len);
    remains = norflaship_write_txfifo_start(id, buffer, send_len);
    while (remains > 0) {
        //TEST_TRACE(1, "SEND DATA:send_len = %d, remains = %d", send_len, remains);
        buffer += (send_len - remains);
        send_len = remains;
        remains = norflaship_write_txfifo_cont(id, buffer, send_len);
    }
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);
    ret = norflash_testmode_status_WIP_1_ext(id);
    if(ret) {
        TEST_TRACE(1, "%s: norflash_status_WIP_1_wait return %d", __func__, ret);
    }
    hal_sys_timer_delay_us(1000);
    return 0;
}

static int _test_plane_program_p25q32s(enum HAL_FLASH_ID_T id)
{
    uint32_t i;
    uint32_t addr;
    int ret = 0;

    TEST_TRACE_FORCE(0, "PROGRAM P25Q32S"); TRACE_FLUSH();

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        // p25q32s not support test mode2 verify yet
        test_mode1_verify = false;
        test_mode2_verify = false;
        test_mode_read_verify = true;
    } else
#endif
    {
        test_mode1_verify = true;
        test_mode2_verify = false;
        test_mode_read_verify = false;
    }

    addr = 0;
    for (i = 0; i < 8; i++) {
        TEST_TRACE_FORCE(0, "PROGRAM EVEN: 0x%06X", addr); TRACE_FLUSH();
        ret = _test_plane_program(id, addr, (uint8_t *)r_buff, TEST_PLANE_PAGE_SIZE + 4);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x400) {
            addr = 0x1000;
        }
    }

    addr = 0x400;
    for (i = 0; i < 8; i++) {
        TEST_TRACE_FORCE(1, "PROGRAM ODD: 0x%06X", addr); TRACE_FLUSH();
        ret = _test_plane_program(id, addr, (uint8_t *)w_buff, TEST_PLANE_PAGE_SIZE + 4);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x800) {
            addr = 0x1400;
        }
    }

    return 0;
}

static int _test_plane_program_p25q64s(enum HAL_FLASH_ID_T id)
{
    uint32_t i;
    uint32_t addr;
    int ret = 0;

    TEST_TRACE_FORCE(0, "PROGRAM P25Q64S"); TRACE_FLUSH();

    // test mode2 can support dual chip mode
    test_mode1_verify = false;
    test_mode2_verify = true;
    test_mode_read_verify = false;

    addr = 0;
    for (i = 0; i < 16; i++) {
        TEST_TRACE_FORCE(1, "PROGRAM EVEN: 0x%06X", addr); TRACE_FLUSH();
        ret = _test_plane_program(id, addr, (uint8_t *)r_buff, TEST_PLANE_PAGE_SIZE + 4);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x800) {
            addr = 0x10000;
        }
    }

    addr = 0x800;
    for (i = 0; i < 16; i++) {
        TEST_TRACE_FORCE(1, "PROGRAM ODD: 0x%06X", addr); TRACE_FLUSH();
        ret = _test_plane_program(id, addr, (uint8_t *)w_buff, TEST_PLANE_PAGE_SIZE + 4);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x1000) {
            addr = 0x10800;
        }
    }

    return 0;
}

static int _test_plane_program_others(enum HAL_FLASH_ID_T id)
{
    uint32_t i;
    uint32_t addr;
    int ret = 0;
    uint32_t page_cnt = TEST_PLANE_SIZE/TEST_PLANE_PAGE_SIZE;

    TEST_TRACE_FORCE(0, "PROGRAM Others"); TRACE_FLUSH();

    test_mode1_verify = false;
    test_mode2_verify = false;
    test_mode_read_verify = false;

    TEST_TRACE_FORCE(1, "PROGRAM EVEN"); TRACE_FLUSH();
    for(i = 0; i < page_cnt; i += 2) {
        if(i < page_cnt/2) {
            addr = 0 + i*TEST_PLANE_PAGE_SIZE;
        } else {
            addr = 0x010000*1 + (i - page_cnt/2) * TEST_PLANE_PAGE_SIZE;
        }
        //TEST_TRACE(0, "EVEN: 0x%06X", addr);
        ret = _test_plane_program(id, addr, (uint8_t *)r_buff, TEST_PLANE_PAGE_SIZE + 4);
        if(ret) {
            break;
        }
    }
    TEST_TRACE_FORCE(1, "PROGRAM EVEN DONE"); TRACE_FLUSH();

    TEST_TRACE_FORCE(1, "PROGRAM OOB "); TRACE_FLUSH();
    for(i = 1; i < page_cnt; i += 2) {
        if(i < page_cnt/2) {
            addr = 0 + i*TEST_PLANE_PAGE_SIZE;
        } else {
            addr = 0x010000*1 + (i - page_cnt/2) * TEST_PLANE_PAGE_SIZE;
        }
        //TEST_TRACE(0, "ODD: 0x%06X", addr);
        ret = _test_plane_program(id, addr, (uint8_t *)r_buff, TEST_PLANE_PAGE_SIZE + 4);
        if(ret) {
            break;
        }
    }

    TEST_TRACE_FORCE(1, "PROGRAM OOB DONE"); TRACE_FLUSH();
    return ret;
}

static int _test_plane_program_full_chip(enum HAL_FLASH_ID_T id)
{
    int ret;
    uint8_t dev_id[3];

    _test_set_buff((uint8_t*)r_buff + 4, TEST_PLANE_PAGE_SIZE, TEST_PLANE_PAGE_SIZE, PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1);
    _test_set_buff((uint8_t*)w_buff + 4, TEST_PLANE_PAGE_SIZE, TEST_PLANE_PAGE_SIZE, PLANE_PROGRAM_PATTERN1, PLANE_PROGRAM_PATTERN0);

    hal_norflash_get_id(id, dev_id, sizeof(dev_id));

    if (0) {
    } else if (dev_id[1] == 0x60 && dev_id[2] == 0x16) {
        ret = _test_plane_program_p25q32s(id);
    } else if (dev_id[1] == 0x60 && dev_id[2] == 0x17) {
        ret = _test_plane_program_p25q64s(id);
    } else {
        ret = _test_plane_program_others(id);
    }

    return ret;
}

static bool _test_mode_read_full_flash(enum HAL_FLASH_ID_T id)
{
    uint32_t base = get_flash_base_addr(id);
    uint32_t size = hal_norflash_get_flash_total_size(id);
    uint32_t i, j;
    uint32_t addr;
    uint32_t val;
    const uint32_t pattern0 = 0xAAAAAAAA;
    const uint32_t pattern1 = 0x55555555;
    uint32_t odd_flag;

    if (size <= 0x00400000) {
        odd_flag = 0x400;
    } else {
        odd_flag = 0x800;
    }
    for (i = 0; i < size; i += PAGE_SIZE) {
        addr = base + i;
        if (i & odd_flag) {
            for (j = 0; j < PAGE_SIZE / 2; j += 4) {
                val = *(volatile uint32_t *)(addr + j);
                if (val != pattern1) {
                    TEST_TRACE_FORCE(0, "Bad val: 0x%08X != 0x%08X @ 0x%08X", val, pattern1, addr + j);
                    return false;
                }
            }
            for (; j < PAGE_SIZE; j += 4) {
                val = *(volatile uint32_t *)(addr + j);
                if (val != pattern0) {
                    TEST_TRACE_FORCE(0, "Bad val: 0x%08X != 0x%08X @ 0x%08X", val, pattern0, addr + j);
                    return false;
                }
            }
        } else {
            for (j = 0; j < PAGE_SIZE / 2; j += 4) {
                val = *(volatile uint32_t *)(addr + j);
                if (val != pattern0) {
                    TEST_TRACE_FORCE(0, "Bad val: 0x%08X != 0x%08X @ 0x%08X", val, pattern0, addr + j);
                    return false;
                }
            }
            for (; j < PAGE_SIZE; j += 4) {
                val = *(volatile uint32_t *)(addr + j);
                if (val != pattern1) {
                    TEST_TRACE_FORCE(0, "Bad val: 0x%08X != 0x%08X @ 0x%08X", val, pattern1, addr + j);
                    return false;
                }
            }
        }
    }
    TEST_TRACE_FORCE(0, "Flash data all OK. size=0x%08X", size);
    return true;
}

#define U16_HALF_BYTE_EXCHANGE(b) (((b & 0x000F)<<4) | ((b & 0xF000)>>4) | ((b & 0x00F0) << 8) | ((b&0x0F00)>>8))
#define DUAL_CHIP_DATA_RESTORE(a) (U16_HALF_BYTE_EXCHANGE((a & 0xffff)) | (U16_HALF_BYTE_EXCHANGE(((a>>16) & 0xffff)) << 16))

static bool _data_verify(uint32_t start_address, const uint8_t *buffer, uint32_t len, int dual_chip_en)
{
    uint32_t *p, *pbuff;
    uint32_t i;
    uint32_t val;
    bool ret = true;

    p = (uint32_t *)start_address;
    pbuff = (uint32_t *)buffer;
#if (CHIP_FLASH_CTRL_VER >= 5)
    if (dual_chip_en) {
        for (i = 0; i < len / 4; i++) {
            val = DUAL_CHIP_DATA_RESTORE(p[i]);
            if (val != pbuff[i]) {
                ret = false;
                break;
            }
        }
    } else
#endif
    {
        for (i = 0; i < len / 4; i++) {
            val = p[i];
            if (val != pbuff[i]) {
                ret = false;
                break;
            }
        }
    }
    if(!ret) {
        TEST_TRACE_FORCE(1, "%s: data verify fail! @0x%08x(0x%08x) != 0x%08x", __func__, (uint32_t)&p[i], val, pbuff[i]);
        DUMP32("0x%x,", &p[i], 16);
    }
    return ret;
}


static bool _test_plane_program_verify(enum HAL_FLASH_ID_T id)
{
    uint32_t i;
    uint32_t base_addr = get_flash_base_addr(id);
    uint32_t page_cnt;
    uint32_t addr;
    bool verify_result;
    uint32_t factor = 1;

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        factor = 2;
    }
#endif

    page_cnt = hal_norflash_get_flash_total_size(id)/(TEST_PLANE_PAGE_SIZE*factor);
    _test_set_buff((uint8_t*)r_buff, TEST_PLANE_PAGE_SIZE*factor, TEST_PLANE_PAGE_SIZE*factor, PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1);

    for(i = 0; i < page_cnt; i ++) {
        addr = base_addr + i*TEST_PLANE_PAGE_SIZE*factor;
        verify_result = _data_verify(addr, (uint8_t *)r_buff, TEST_PLANE_PAGE_SIZE*factor, (factor == 2));
        if(!verify_result) {
            TEST_TRACE_FORCE(1, "plane program verify: 0x%08x FAIL", addr);
            goto _VERIFY_FAIL;
        }
        if(i%0x800 == 0) {
            TEST_TRACE_FORCE(1, "plane program verify: 0x%08x OK", addr);
            TRACE_FLUSH();
        }
    }
    TEST_TRACE_FORCE(1, "PLANE PROGRAM VERIFY: PASS"); TRACE_FLUSH();
    return true;

_VERIFY_FAIL:
    TEST_TRACE_FORCE(1, "PLANE PROGRAM VERIFY: NG"); TRACE_FLUSH();
    return false;
}

static int _test_scratch(enum HAL_FLASH_ID_T id)
{
    int ret;
    bool verify_ret;

    norflash_pre_operation(id);

    _test_mode_enable(id);

    // Step 1 chip erase
    _test_chip_erase(id);

    // Setp 2 plane program
    ret = _test_plane_program_full_chip(id);
    if(ret) {
        ret = 2;
        norflash_post_operation(id);
        return ret;
    }

    // Step 3 verify
    _test_mode_disable(id);

    norflash_post_operation(id);

    if (test_mode1_verify || test_mode2_verify) {
#if 0
        uint32_t addr = get_flash_base_addr(id);
        TEST_TRACE(0, "[0x%08X]", addr);
        DUMP8("%02X ", (uint8_t *)addr, 16);
        addr += 128;
        TEST_TRACE(0, "[0x%08X]", addr);
        DUMP8("%02X ", (uint8_t *)addr, 16);

        //_test_mode_read_full_flash(id);

#if 1
        const uint8_t tt[8] = { 0, };
        uint32_t offset;
        offset = 0x003e9878;
        //offset = 0x007e9878;
        //offset = 0x00fe9878;
        addr = get_flash_base_addr(id);
        addr += offset;
        ret = hal_norflash_write(id, addr, tt, sizeof(tt));
        ASSERT(ret == 0, "Failed to erase addr=0x%08X len=%u", addr, sizeof(tt));

        TEST_TRACE(0, "[0x%08X / 0x%08X]", (addr & ~0x1F), addr);
        DUMP8("%02X ", (uint32_t *)(addr & ~0x1F), 16);
        DUMP8("%02X ", (uint32_t *)((addr & ~0x1F) + 0x10), 16);
#endif
#endif

        norflash_pre_operation(id);

        if (test_mode1_verify) {
            _test_mode_enable(id);
        } else {
            _test_mode2_enable(id);
        }

        verify_ret = _test_mode_plane_program_verify(id);

        if (test_mode1_verify) {
            _test_mode_disable(id);
        } else {
            _test_mode2_disable(id);
        }

        norflash_post_operation(id);
    } else if (test_mode_read_verify) {
        verify_ret = _test_mode_read_full_flash(id);
    } else {
        verify_ret = _test_plane_program_verify(id);
    }

    if(!verify_ret) {
        ret = 3;
        return ret;
    }

    ret = 0;
    return ret;
}

// PUYA VT SCAN TEST
enum PUYA_VT_SCAN_TEST_CELL {
    PUYA_VT_SCAN_TEST_CELL0 = 0,
    PUYA_VT_SCAN_TEST_CELL1 = 1,
    PUYA_VT_SCAN_TEST_CELL1_L = 2,
    PUYA_VT_SCAN_TEST_CELL_CNT,
};

#ifndef PUYA_VT_SCAN_START_OFFSET
#define PUYA_VT_SCAN_START_OFFSET   0x0
#endif

#ifndef PUYA_VT_SCAN_TEST_LEN
#define PUYA_VT_SCAN_TEST_LEN       0x500000
#endif

#ifndef VT_SCAN_TOTAL_NUMBER
#define VT_SCAN_TOTAL_NUMBER        1
#endif

#ifndef PUYA_VT_SCAN_CRC_SECTION_OFFSET
#define PUYA_VT_SCAN_CRC_SECTION_OFFSET   0xFF0000
#endif

#ifndef PUYA_VT_SCAN_CRC_SECTION_LEN
#define PUYA_VT_SCAN_CRC_SECTION_LEN   0x8000
#endif

//#define VT_TEST_PATTERN 0X55

#define SET_VT_MODE_CMD_LEN            8
#define SET_VT_MODE_VERIFY_LEN         5
#define SET_VT_MODE_VERIFY_DATA_LEN    4
#define SET_VT_VAL_CMD_LEN             4
#define SET_VT_VAL_VERIFY_LEN          1
#define SET_VT_VAL_DATA_LEN            4


int _test_norflash_test_mode_read(enum HAL_FLASH_ID_T id, uint32_t start_address, uint8_t *buffer, uint32_t len)
{
    uint32_t index = 0;
    uint8_t cmd = 0x03;
    uint8_t dummy_cnt = cmd == 0x0B ? 1 : 0;
    uint8_t *current_buffer;
    uint32_t remain_len, current_address, read_size;
    uint32_t i;
    uint8_t addr[4];

    start_address &= HAL_NORFLASH_ADDR_MASK;

    read_size       = NORFLASHIP_RXFIFO_SIZE;
    remain_len      = len;
    current_address = start_address;
    current_buffer  = buffer;

    //TEST_TRACE(1, "read_size = 0x%x, remain_len = 0x%x, current_address = 0x%x", read_size, remain_len, current_address);
    while (remain_len > 0) {
        read_size = (remain_len > NORFLASHIP_RXFIFO_SIZE) ? NORFLASHIP_RXFIFO_SIZE : remain_len;

        norflaship_clear_fifos(id);
        addr[3] = 0;
        addr[2] = current_address&0xff;
        addr[1] = (current_address>>8)&0xff;
        addr[0] = (current_address>>16)&0xff;
        norflaship_write_txfifo(id, (uint8_t*)addr, 3 + dummy_cnt);
            _norflash_wpr_pin_ctrl(id, 1);

        norflaship_ext_rx_cmd(id, cmd, 3 + dummy_cnt, read_size);

        norflaship_cmd_done(id);

        _norflash_wpr_pin_ctrl(id, 0);

        for (i = 0; i < read_size; i++) {
            norflaship_rxfifo_empty_wait(id);
            buffer[index++] = norflaship_read_rxfifo(id);
        }

       //TEST_TRACE(1, "SEND: 0x%02x 0x%08x",
      //                cmd, start_address);
       // TEST_TRACE(1, "RECV:");
       // DUMP32("0x%02x,", (uint32_t*)buffer, 8);
        current_address += read_size;
        current_buffer  += read_size;
        remain_len      -= read_size;
    }

    return HAL_NORFLASH_OK;
}

#ifdef VT_TEST_REBUILD_PATTERN
static void _test_vt_set_pattern(uint32_t addr, uint32_t *buffer, uint32_t len)
{
    uint32_t i;
    //TEST_TRACE(1, "%s, addr = 0x%x", __func__, addr);
    for(i = 0; i < len/4; i++) {
#ifdef VT_TEST_PATTERN
        buffer[i] = VT_TEST_PATTERN;
#else
        buffer[i] = addr + i*4;
#endif
    }
    //TEST_TRACE(1, "%s, addr = 0x%x done", __func__, addr);
}

static int _test_vt_get_cmp_pattern(enum HAL_FLASH_ID_T id, uint32_t addr, uint8_t *buffer, uint32_t len)
{
    _test_vt_set_pattern(addr, (uint32_t*)buffer, len);
    return 0;
}

// Write original pattern.
static int _test_vt_write_original_pattern(enum HAL_FLASH_ID_T id, uint32_t start_addr, uint32_t len)
{
    uint32_t i, j, n;
    uint32_t *p;
    uint32_t *p1;
    uint32_t addr;
    bool is_same;
    enum HAL_NORFLASH_RET_T ret;

    TEST_TRACE_FORCE(1, "WRITE PATTERN(%d, 0x%x, 0x%x)", id, start_addr, len);
    for(i = 0; i < len/FLASH_TEST_BUFF_SIZE; i++) {

        addr = start_addr + i*FLASH_TEST_BUFF_SIZE;
        _test_vt_set_pattern(addr, (uint32_t*)w_buff, FLASH_TEST_BUFF_SIZE);
    #ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        p = (uint32_t*)r_buff;
        hal_norflash_read(id, addr, r_buff, FLASH_TEST_BUFF_SIZE);
    #else
        p = (uint32_t*)addr;
    #endif
        p1 = (uint32_t*)w_buff;
        for(j = 0; j < FLASH_TEST_BUFF_SIZE/4; j ++ ) {
            is_same = true;
            if(p[j] != (uint32_t)p1[j]) {
                TEST_TRACE(1, "@0x%x p[%d] 0x%02x != p1[%d] 0x%02x",
                    (uint32_t)addr,
                    j,
                    (uint32_t)p[j],
                    j,
                    p1[j]);
                is_same = false;
                break;
            }
        }

        if(!is_same) {
            ret = hal_norflash_erase(id, addr, FLASH_TEST_BUFF_SIZE);
            if(ret) {
                TEST_TRACE(1, "hal_norflash_erase(%d, 0x%x, 0x%x) fail ret = %d",
                id, addr, FLASH_TEST_BUFF_SIZE, ret);
                ret = 1;
                goto _func_fail;
            }
            ret = hal_norflash_write(id, addr, w_buff, FLASH_TEST_BUFF_SIZE);
            if(ret) {
                TEST_TRACE(1, "hal_norflash_write(%d, 0x%x, 0x%x 0x%x) fail ret = %d",
                id, addr, (uint32_t)w_buff, FLASH_TEST_BUFF_SIZE, ret);
                ret = 2;
                goto _func_fail;
            }
#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
            p = (uint32_t*)r_buff;
            hal_norflash_read(id, addr, r_buff, FLASH_TEST_BUFF_SIZE);
#else
            p = (uint32_t*)addr;
#endif

            p1 = (uint32_t*)w_buff;
            for(n = 0; n < FLASH_TEST_BUFF_SIZE/4; n ++) {
                if(p[n] != p1[n]) {
                    TEST_TRACE(1, "@0x%x p[%d] 0x%08x != p1[%d] 0x%08x",
                        addr,
                        n,
                        p[n],
                        n,
                        p1[n]);
                    ret = 3;
                    goto _func_fail;
                }
            }
        }
    }
    TEST_TRACE(1, "%s(%d, 0x%x, 0x%x) done", __func__, id, start_addr, len);
    return 0;
_func_fail:
    TEST_TRACE(1, "%s (%d, 0x%x, 0x%x) fail",__func__, id, start_addr, len);
    return ret;
}

// function: Check pattern.
// send command: 03h+addr.
static bool _test_check_pattern_is_pass(enum HAL_FLASH_ID_T id, enum PUYA_VT_SCAN_TEST_CELL cell, uint32_t addr, uint32_t len)
{
    uint32_t i, j;
    uint32_t unit_len = FLASH_TEST_BUFF_SIZE;
    uint32_t cnt = len/FLASH_TEST_BUFF_SIZE;
    uint32_t r_len;
    int ret;

    TEST_TRACE(1, "\n");
    TEST_TRACE(1, "CHECK PATTERN: 0x%x, 0x%x", addr, len);
    for(i = 0; i < cnt; i++) {
        r_len = len - (addr + i*unit_len) >= unit_len ? unit_len :  len - (addr + i*unit_len);
        ret = _test_norflash_test_mode_read(id, addr + i*unit_len, r_buff, r_len);
        if(ret) {
            TEST_TRACE(1, "read flash fail ret = %d", ret);
            ret = -1;
            goto _func_fail;
        }
        if(cell < PUYA_VT_SCAN_TEST_CELL1_L) {
            _test_vt_get_cmp_pattern(id, addr + i*unit_len, w_buff, r_len);
        } else {
            memset(w_buff, 0, r_len);
        }
        for(j = 0; j < r_len; j++) {
            if(r_buff[j] != w_buff[j]) {
                /*
                TEST_TRACE_FORCE(1, "@0x%x 0x%02x != 0x%02x(original)",
                   (addr + i*unit_len + j),
                    r_buff[j], w_buff[j]);
                uint32_t* rp = (uint32_t*)(r_buff+j);
                uint32_t* wp = (uint32_t*)(w_buff+j);
                DUMP32("0x%08x,", rp, 8);
                DUMP32("0x%08x,", wp, 8);
                */
                ret = 1;
                goto _func_fail;
            }
        }
    }
    TEST_TRACE(1, "CHECK PATTERN: 0x%x, 0x%x DONE", addr, len);
    return true;

_func_fail:
    return false;
}

#else

uint32_t vt_crc_table[(FLASH_SIZE/FLASH_SECTOR_SIZE)];
#ifdef VT_TEST_SAVE_SECTOR_CRC
// build and save crc table.
static int _test_vt_build_and_save_crc_table(enum HAL_FLASH_ID_T id)
{
    uint32_t i;
    uint32_t addr,crc_addr;
    uint32_t flash_base = get_flash_base_addr(id);
    uint32_t total_size;
    uint32_t sec_offs = 0;
    uint32_t crc_sec = 0;
    uint32_t *crc_table = (uint32_t*)w_buff;
    uint32_t crc_self = 0;

    total_size = hal_norflash_get_flash_total_size(id);
    TEST_TRACE_FORCE(1, "build and save crc table");

    for(i = 0; i < total_size/FLASH_TEST_BUFF_SIZE; i++) {
        addr = flash_base + i*FLASH_TEST_BUFF_SIZE;
        hal_norflash_read(id, addr, r_buff, FLASH_TEST_BUFF_SIZE);
        if(i*FLASH_TEST_BUFF_SIZE >= PUYA_VT_SCAN_CRC_SECTION_OFFSET &&
            i*FLASH_TEST_BUFF_SIZE < PUYA_VT_SCAN_CRC_SECTION_OFFSET + PUYA_VT_SCAN_CRC_SECTION_LEN) {
            vt_crc_table[sec_offs] = 0x5555AAAA;
        } else {
            vt_crc_table[sec_offs] = crc32_c(0, r_buff, FLASH_TEST_BUFF_SIZE);
        }

        sec_offs ++;
        if(sec_offs == FLASH_TEST_BUFF_SIZE/4) {
            crc_addr = flash_base + PUYA_VT_SCAN_CRC_SECTION_OFFSET + crc_sec*FLASH_TEST_BUFF_SIZE;
            hal_norflash_erase(id, crc_addr, FLASH_TEST_BUFF_SIZE);
            hal_norflash_write(id, crc_addr, (uint8_t*)vt_crc_table, FLASH_TEST_BUFF_SIZE);
            TEST_TRACE_FORCE(1, "write crc_table sector[%d]: addr: 0x%x", crc_sec, crc_addr);
            crc_sec ++;
            crc_self = crc32_c(crc_self, (uint8_t*)vt_crc_table, FLASH_TEST_BUFF_SIZE);
            sec_offs = 0;
        }
    }

    memset((uint8_t*)crc_table, 0xff, FLASH_TEST_BUFF_SIZE);
    crc_table[0] = VT_SANC_MAGIC_NUMBER;
    crc_table[1] = crc_self;
    crc_addr = flash_base + PUYA_VT_SCAN_CRC_SECTION_OFFSET + crc_sec*FLASH_TEST_BUFF_SIZE;
    hal_norflash_erase(id, crc_addr, FLASH_TEST_BUFF_SIZE);
    hal_norflash_write(id, crc_addr, (uint8_t*)crc_table, FLASH_TEST_BUFF_SIZE);
    TEST_TRACE_FORCE(1, "write crc table sector[%d](tail): addr: 0x%x, magic: 0x%08x, self_crc: 0x%08x",
        crc_sec, crc_addr, VT_SANC_MAGIC_NUMBER, crc_self);
    TEST_TRACE(1, "%s(%d) done", __func__, id);
    return 0;
}

static int _test_vt_read_crc_section(enum HAL_FLASH_ID_T id)
{
    uint32_t crc_addr;
    uint32_t flash_base = get_flash_base_addr(id);

    crc_addr = flash_base + PUYA_VT_SCAN_CRC_SECTION_OFFSET;

    hal_norflash_read(id, crc_addr, (uint8_t*)vt_crc_table, sizeof(vt_crc_table));
    TEST_TRACE_FORCE(1, "READ CRC SECTION addr: 0x%x, len: 0x%x", crc_addr, sizeof(vt_crc_table));

    return 0;
}

// check crc table.
static bool _test_vt_crc_section_is_valid(enum HAL_FLASH_ID_T id)
{

    uint32_t crc_tail_addr;
    uint32_t flash_base = get_flash_base_addr(id);
    uint32_t total_size;
    uint32_t crc_sec_cnt = 0;
    uint32_t *crc_table_tail = (uint32_t*)r_buff;
    uint32_t crc_self;
    bool ret;

    total_size = hal_norflash_get_flash_total_size(id);

    crc_sec_cnt = (((total_size/FLASH_TEST_BUFF_SIZE)*4)/FLASH_TEST_BUFF_SIZE);
    TEST_TRACE_FORCE(1, "CRC SECTION SECTOR COUNT: 0x%08x", crc_sec_cnt);

    crc_tail_addr = flash_base + PUYA_VT_SCAN_CRC_SECTION_OFFSET + crc_sec_cnt*FLASH_TEST_BUFF_SIZE;
    memset((uint8_t*)crc_table_tail, 0xff, FLASH_TEST_BUFF_SIZE);
    hal_norflash_read(id, crc_tail_addr, (uint8_t*)crc_table_tail, FLASH_TEST_BUFF_SIZE);

    crc_self = crc32_c(0, (uint8_t*)vt_crc_table, crc_sec_cnt*FLASH_TEST_BUFF_SIZE);

    if(crc_table_tail[0] == VT_SANC_MAGIC_NUMBER && crc_table_tail[1] == crc_self) {
        TEST_TRACE_FORCE(1, "CRC SECTION IS VALID");
        ret = true;
    } else {
        TEST_TRACE_FORCE(1, "CRC SECTION IS INVALID");
        TEST_TRACE_FORCE(1, "crc_table_tail[0] = 0x%x, crc_table_tail[1] = 0x%x",
            crc_table_tail[0], crc_table_tail[1]);
        ret = false;
    }

    return ret;
}

#else

static int _test_vt_build_crc_table(enum HAL_FLASH_ID_T id, uint32_t vt_scan_addr, uint32_t vt_scan_len)
{
    uint32_t i;
    uint32_t addr;
    uint32_t sec_offs = 0;

    TEST_TRACE_FORCE(1, "build flash(%d) crc table: 0x%x ~ 0x%x", id, vt_scan_addr, vt_scan_addr + vt_scan_len);

    for(i = 0; i < vt_scan_len/FLASH_SECTOR_SIZE; i++) {
        addr = vt_scan_addr + i*FLASH_SECTOR_SIZE;
        sec_offs = (vt_scan_addr & HAL_NORFLASH_ADDR_MASK)/FLASH_SECTOR_SIZE + i;
        hal_norflash_read(id, addr, r_buff, FLASH_SECTOR_SIZE);
        vt_crc_table[sec_offs] = crc32_c(0, r_buff, FLASH_SECTOR_SIZE);
        //TEST_TRACE_FORCE(1, "vt_crc_table[%d] = 0x%x", sec_offs, vt_crc_table[sec_offs]);
    }

    TEST_TRACE_FORCE(1, "Build flash(%d) crc table done", id);
    return 0;
}
#endif

static int _test_vt_crc_table_value(enum HAL_FLASH_ID_T id, uint32_t addr)
{
    uint32_t sec;

    sec = (addr & HAL_NORFLASH_ADDR_MASK)/FLASH_TEST_BUFF_SIZE;
    return vt_crc_table[sec];
}

static bool _test_vt_crc_table_size_is_rightful(enum HAL_FLASH_ID_T id)
{
    uint32_t total_size = hal_norflash_get_flash_total_size(id);
    if(total_size == FLASH_SIZE) {
        TEST_TRACE_FORCE(1, "FLASH_SIZE = total_size = 0x%x", total_size);
        return true;
    } else {
        TEST_TRACE_FORCE(1, "FLASH_SZIE(0x%x) != total_size(0x%x)!", FLASH_SIZE, total_size);
        TEST_TRACE_FORCE(1, "Please add build options: FLASH_SIZE=0x%x", total_size);
        return false;
    }
}

static bool _test_check_pattern_is_pass(enum HAL_FLASH_ID_T id, enum PUYA_VT_SCAN_TEST_CELL cell, uint32_t start_addr, uint32_t len)
{
    uint32_t i, j;
    uint32_t addr;
    uint32_t r_len = FLASH_TEST_BUFF_SIZE;
    uint32_t cnt = len/FLASH_TEST_BUFF_SIZE;
    int ret;
    uint32_t crc1, crc2;
    uint32_t flash_base = get_flash_base_addr(id);
    uint32_t crc_sec_cnt;

    crc_sec_cnt = PUYA_VT_SCAN_CRC_SECTION_LEN/FLASH_TEST_BUFF_SIZE;
    for(i = 0; i < cnt; i++) {
        addr = start_addr + i*r_len;
        if(addr >= flash_base + PUYA_VT_SCAN_CRC_SECTION_OFFSET &&
           addr < flash_base + PUYA_VT_SCAN_CRC_SECTION_OFFSET + crc_sec_cnt*FLASH_TEST_BUFF_SIZE){
           TEST_TRACE_FORCE(1, "@0x%x in crc section,skip",addr);
           continue;
        }
        ret = _test_norflash_test_mode_read(id, addr, r_buff, r_len);
        if(ret) {
            ret = -1;
            goto _func_fail;
        }
        if(cell < PUYA_VT_SCAN_TEST_CELL1_L) {
            crc1 = crc32_c(0, r_buff, FLASH_TEST_BUFF_SIZE);
            crc2 = _test_vt_crc_table_value(id, addr);
            if(crc1 != crc2) {
                TEST_TRACE(1, "@0x%x crc1 = 0x%x crc2 = 0x%x,",addr, crc1, crc2);
                goto _func_fail;
            }
        } else {
                for(j = 0; j < r_len; j ++) {
                    if(r_buff[j] != 0) {
                        TEST_TRACE(1, "@0x%x value = 0x%x",addr + j, r_buff[j]);
                        goto _func_fail;
                    }
                }
        }
    }
    return true;

_func_fail:
    return false;
}
#endif

// function: enter test mode.
// cmd: 0x96+0x69+0xA8
//_test_mode_enable()

// function: set vt_scan mode.
// send command: cell0:   DCh + 00h + 00h + 00h + C0h + 00h + 04h + 60h + 00h
//               cell1:   DCh + 00h + 00h + 00h + C0h + 00h + 04h + 00h + 00h
//               cell1_L: DCh + 00h + 00h + 00h + C0h + 00h + 00h + 60h + 00h
// Check:
// sned command: D3h + 00h + 00h + 00h + 1dummy buty
// Die output:
// CELL 0:   C0h + 00h + 04h + 60h + 00h
// CELL 1:   C0h + 00h + 04h + 00h + 00h
// CELL 1_L: C0h + 00h + 00h + 60h + 00h

static int _test_vt_set_mode(enum HAL_FLASH_ID_T id, uint8_t cell)
{
    uint8_t cmd_cell0[SET_VT_MODE_CMD_LEN] =       {0x00, 0x00, 0x00, 0xC0, 0x00, 0x04, 0x60, 0x00};
    uint8_t cmd_cell1[SET_VT_MODE_CMD_LEN] =       {0x00, 0x00, 0x00, 0xC0, 0x00, 0x04, 0x00, 0x00};
    uint8_t cmd_cell1_L[SET_VT_MODE_CMD_LEN] =     {0x00, 0x00, 0x00, 0xC0, 0x00, 0x00, 0x60, 0x00};
    uint8_t verify_cell0[SET_VT_MODE_VERIFY_LEN] =                   {0xC0, 0x00, 0x04, 0x60, 0x00};
    uint8_t verify_cell1[SET_VT_MODE_VERIFY_LEN] =                   {0xC0, 0x00, 0x04, 0x00, 0x00};
    uint8_t verify_cell1_L[SET_VT_MODE_VERIFY_LEN] =                 {0xC0, 0x00, 0x00, 0x60, 0x00};
    uint8_t data[SET_VT_MODE_VERIFY_DATA_LEN] = {0x00, 0x00, 0x00, 0x00,};
    uint8_t value[SET_VT_MODE_VERIFY_LEN] = {0x0,};
    uint8_t *cmd;
    uint8_t *verify;
    int i;

    TEST_TRACE(1, "\n");
    TEST_TRACE(1, "SET VT MODE");
    //cmd = cell == 0 ? (uint8_t*)cmd_cell0 : (uint8_t*)cmd_cell1;
    if(cell == 0) {
        cmd = (uint8_t*)cmd_cell0;
    } else if(cell == 1) {
        cmd = (uint8_t*)cmd_cell1;
    } else {
        cmd = (uint8_t*)cmd_cell1_L;
    }

    //verify = cell == 0 ? (uint8_t*)verify_cell0 : (uint8_t*)verify_cell1;
    if(cell == 0) {
        verify = (uint8_t*)verify_cell0;
    } else if(cell == 1) {
        verify = (uint8_t*)verify_cell1;
    } else {
        verify = (uint8_t*)verify_cell1_L;
    }
    norflaship_clear_txfifo(id);
    norflaship_write_txfifo(id, cmd, SET_VT_MODE_CMD_LEN);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xDC, SET_VT_MODE_CMD_LEN);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    TEST_TRACE(1, "SEND: 0xDC 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                  cmd[0],cmd[1],cmd[2],cmd[3],cmd[4],cmd[5],cmd[6],cmd[7]);

    hal_sys_timer_delay_us(1000);
    if(1) {
        norflaship_clear_fifos(id);
        norflaship_write_txfifo(id, data, SET_VT_MODE_VERIFY_DATA_LEN);
        _norflash_wpr_pin_ctrl(id, 1);
        norflaship_ext_rx_cmd(id, 0xD3, SET_VT_MODE_VERIFY_DATA_LEN, SET_VT_MODE_VERIFY_LEN);
        norflaship_cmd_done(id);
        _norflash_wpr_pin_ctrl(id, 0);

        for (i = 0; i < SET_VT_MODE_VERIFY_LEN; i++) {
            norflaship_rxfifo_empty_wait(id);
            value[i] = norflaship_read_rxfifo(id);
        }

        TEST_TRACE(1, "SEND: 0xD3 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                       data[0],data[1],data[2],data[3]);
        TEST_TRACE(1, "EXPECT:");
        // DUMP8("0x%02x,", verify, SET_VT_MODE_VERIFY_LEN);
        TEST_TRACE(1, "RECV:");
        // DUMP8("0x%02x,", value, SET_VT_MODE_VERIFY_LEN);

        for(i = 0; i < SET_VT_MODE_VERIFY_LEN; i++) {
            if(value[i] != verify[i]) {
                break;
            }
        }
        if(i == SET_VT_MODE_VERIFY_LEN) {
            TEST_TRACE(1, "SET VT MODE DONE");
            return 0;
        } else {
            TEST_TRACE_FORCE(1, "SET VT MODE FAIL");
            return 1;
        }
    } else {
        return 0;
    }
}

// function: set vt val.
// send command: cell0:   D1h + 00h + 00h + 20h + XXh
//               cell1:   D1h + 00h + 00h + 20h + XXh
//               cell1_L: D1h + 00h + 00h + 1Ch + XXh
// Check:
// send command: cell0: D4h + 00h + 00h + 28h + 1dummy
//               cell1: D4h + 00h + 00h + 18h + 1dummy
// Die output:
// XXh
static int _test_set_vt_val(enum HAL_FLASH_ID_T id, uint8_t cell, uint8_t val)
{
    uint8_t cmd_cell0[SET_VT_VAL_CMD_LEN + 1] =   {0x00, 0x00, 0x20, val};
    uint8_t cmd_cell1[SET_VT_VAL_CMD_LEN + 1] =   {0x00, 0x00, 0x20, val};
    uint8_t cmd_cell1_L[SET_VT_VAL_CMD_LEN + 1] = {0x00, 0x00, 0x1C, val};

    uint8_t data_cell0[SET_VT_VAL_DATA_LEN] =   {0x00, 0x00, 0x20, 0x00};
    uint8_t data_cell1[SET_VT_VAL_DATA_LEN] =   {0x00, 0x00, 0x20, 0x00};
    uint8_t data_cell1_L[SET_VT_VAL_DATA_LEN] = {0x00, 0x00, 0x1C, 0x00};
    uint8_t value = 0;
    uint8_t *cmd;
    uint8_t *data;

    TEST_TRACE(1, "\n");
    TEST_TRACE(1, "SET VT VALUE: 0x%02x", val);

    //cmd = cell == 0 ? (uint8_t*)cmd_cell0 : (uint8_t*)cmd_cell1;
    //data = cell == 0 ? (uint8_t*)data_cell0 : (uint8_t*)data_cell1;

    if(cell == 0) {
        cmd = (uint8_t*)cmd_cell0;
    } else if(cell == 1) {
        cmd = (uint8_t*)cmd_cell1;
    } else {
        cmd = (uint8_t*)cmd_cell1_L;
    }

    if(cell == 0) {
        data = (uint8_t*)data_cell0;
    } else if(cell == 1) {
        data = (uint8_t*)data_cell1;
    } else {
        data = (uint8_t*)data_cell1_L;
    }
    norflaship_clear_txfifo(id);
    norflaship_write_txfifo(id, cmd, SET_VT_VAL_CMD_LEN);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xD1, SET_VT_VAL_CMD_LEN);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    TEST_TRACE(1, "SEND: 0xD1 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                  cmd[0],cmd[1],cmd[2],cmd[3]);
    hal_sys_timer_delay_us(1000);
    if(1) {
        norflaship_clear_fifos(id);
        norflaship_write_txfifo(id, data, SET_VT_VAL_DATA_LEN);
        _norflash_wpr_pin_ctrl(id, 1);


        value = 0;
        norflaship_ext_rx_cmd(id, 0xD4, SET_VT_VAL_DATA_LEN, 1);
        norflaship_cmd_done(id);
        _norflash_wpr_pin_ctrl(id, 0);

        norflaship_rxfifo_empty_wait(id);
        value = norflaship_read_rxfifo(id);

        TEST_TRACE(1, "SEND: 0xD4 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                       data[0],data[1],data[2],data[3]);
        TEST_TRACE(1, "EXPECT: 0x%02x", val);
        TEST_TRACE(1, "RECV:   0x%02x", value);

        if(value == val) {
            TEST_TRACE(1, "SET VT VALUE DONE");
            return 0;
        } else {
            TEST_TRACE(1, "SET VT VALUE FAIL");
            TEST_TRACE(1, "value = 0x%02x", value);
            return 1;
        }
    } else {
        return 0;
    }
}

// function: restore mode.
// send command: DCh + 00h + 00h + 00h + 00h + 00h + 00h + 00h + 00h
// Check:
// send command: D3h + 00h + 00h + 00h + 1dummy buty
// Die output:
// E0h + 00h + 00h + 00h + 00h
static int _test_vt_restore_mode(enum HAL_FLASH_ID_T id, uint8_t cell)
{
    uint8_t cmd_cell0[SET_VT_MODE_CMD_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,};
    uint8_t verify_cell0[SET_VT_MODE_VERIFY_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00,};
    uint8_t data[SET_VT_MODE_VERIFY_DATA_LEN+1] = {0x00, 0x00, 0x00, 0x00,};
    uint8_t value[SET_VT_MODE_VERIFY_LEN] = {0x0,};
    uint8_t *cmd;
    uint8_t *verify;
    int i;

    TEST_TRACE(1, "\n");
    TEST_TRACE(1, "RESOTRE MODE");
    cmd = (uint8_t*)cmd_cell0;
    verify = (uint8_t*)verify_cell0;
    norflaship_clear_txfifo(id);
    norflaship_write_txfifo(id, cmd, SET_VT_MODE_CMD_LEN);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xDC, SET_VT_MODE_CMD_LEN);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    TEST_TRACE(1, "SEND: 0xDC 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                      cmd[0],cmd[1],cmd[2],cmd[3],cmd[4],cmd[5],cmd[6],cmd[7]);
    if(1) {
        norflaship_clear_fifos(id);
        norflaship_write_txfifo(id, data, SET_VT_MODE_VERIFY_DATA_LEN);
        _norflash_wpr_pin_ctrl(id, 1);
        norflaship_ext_rx_cmd(id, 0xD3, SET_VT_MODE_VERIFY_DATA_LEN, 5);
        norflaship_cmd_done(id);
        _norflash_wpr_pin_ctrl(id, 0);

        for (i = 0; i < SET_VT_MODE_VERIFY_LEN; i++) {
            norflaship_rxfifo_empty_wait(id);
            value[i] = norflaship_read_rxfifo(id);
        }

        TEST_TRACE(1, "SEND: 0xD3 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                       data[0],data[1],data[2],data[3]);
        TEST_TRACE(1, "EXPECT:");
        // DUMP8("0x%02x,", verify, SET_VT_MODE_VERIFY_LEN);
        TEST_TRACE(1, "RECV:");
        // DUMP8("0x%02x,", value, SET_VT_MODE_VERIFY_LEN);

        for(i = 0; i < SET_VT_MODE_VERIFY_LEN; i++) {
            if(value[i] != verify[i]) {
                break;
            }
        }

        if(i == SET_VT_MODE_VERIFY_LEN) {
            TEST_TRACE(1, "RESOTRE MODE DONE");
            return 0;
        } else {
            TEST_TRACE(1, "RESOTRE MODE FAIL");
            return 1;
        }
    } else {
        return 0;
    }
}

// function: Restore VT LEVEL.
// send command: cell 0   D1h + 00h + 00h + 20h + FFh
//               cell 1   D1h + 00h + 00h + 20h + FFh
//               cell 1_L D1h + 00h + 00h + 1Ch + DDh

static int _test_vt_restore_level(enum HAL_FLASH_ID_T id, uint8_t cell)
{
    static uint8_t cmd_cell0[SET_VT_VAL_DATA_LEN] =   {0x00, 0x00, 0x20, 0xFF,};
    static uint8_t cmd_cell1[SET_VT_VAL_DATA_LEN] =   {0x00, 0x00, 0x20, 0xFF,};
    static uint8_t cmd_cell1_L[SET_VT_VAL_DATA_LEN] = {0x00, 0x00, 0x1C, 0xDD,};
    uint8_t *cmd;

    TEST_TRACE(1, "\n");
    TEST_TRACE(1, "RESOTRE VT LEVEL");
   // cmd = cell == 0 ? (uint8_t*)cmd_cell0 : (uint8_t*)cmd_cell1;
    if(cell == 0) {
        cmd = (uint8_t*)cmd_cell0;
    } else if(cell == 1) {
        cmd = (uint8_t*)cmd_cell1;
    } else {
        cmd = (uint8_t*)cmd_cell1_L;
    }
    norflaship_clear_txfifo(id);
    norflaship_write_txfifo(id, cmd, SET_VT_VAL_DATA_LEN);
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xD1, SET_VT_VAL_DATA_LEN);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    TEST_TRACE(1, "SEND: 0xD1 0x%02x, 0x%02x, 0x%02x, 0x%02x", cmd[0],cmd[1],cmd[2],cmd[3]);
    TEST_TRACE(1, "RESOTRE VT DONE");
    return 0;
}

typedef struct {
    uint8_t is_valid;
    uint8_t index;
}VT_SCAN_BOUNDARY;

static void _test_vt_print_test_result(uint32_t level_cnt, uint8_t *vt_level_list, uint32_t *test_result, VT_SCAN_BOUNDARY *boundary)
{
    uint8_t pass_pre = 0;
    uint8_t pass_cur = 0;
    int32_t i;

    boundary[0].is_valid = 0;
    boundary[0].index = 0;
    for(i = 0; i < level_cnt/2; i++) {
        if(test_result[0] & (0x1 << i)) {
            pass_cur = 1;
        } else {
            pass_cur = 0;
        }
        if(i == 0) {
            pass_pre = pass_cur;
        }
        if(pass_pre != pass_cur) {
            if(pass_cur == 1) {
                boundary[0].index = i;
                boundary[0].is_valid = 1;
                break;
            } else {
                boundary[0].index = i - 1;
                boundary[0].is_valid = 1;
                break;
            }
        }
        pass_pre = pass_cur;
    }

    boundary[1].is_valid = 0;
    boundary[1].index = 0;
    for(i = level_cnt - 1; i >=0 ; i--) {
        if(test_result[1] & (0x1 << i)) {
            pass_cur = 1;
        } else {
            pass_cur = 0;
        }
        if(i == level_cnt - 1) {
            pass_pre = pass_cur;
        }
        if(pass_pre != pass_cur) {
            if(pass_cur == 1) {
                boundary[1].index = i;
                boundary[1].is_valid = 1;
                break;
            } else {
                boundary[1].index = i + 1;
                boundary[1].is_valid = 1;
                break;
            }
        }
        pass_pre = pass_cur;
    }

    boundary[2].is_valid = 0;
    boundary[2].index = 0;
    for(i = level_cnt - 1; i >=0 ; i--) {
        if(test_result[2] & (0x1 << i)) {
            pass_cur = 1;
        } else {
            pass_cur = 0;
        }
        if(i == level_cnt - 1) {
            pass_pre = pass_cur;
        }
        if(pass_pre != pass_cur) {
            if(pass_cur == 1) {
                boundary[2].index = i;
                boundary[2].is_valid = 1;
                break;
            } else {
                boundary[2].index = i + 1;
                boundary[2].is_valid = 1;
                break;
            }
        }
        pass_pre = pass_cur;
    }
    TEST_TRACE_FORCE(1, "\n");
    TEST_TRACE_FORCE(1, "-----------VT SCAN RESULT------------------");
#ifdef VT_TEST_PATTERN
    TEST_TRACE_FORCE(1, "VT TEST PATTERN: 0x%x", VT_TEST_PATTERN);
#else
    TEST_TRACE_FORCE(1, "VT TEST PATTERN: ADDRESS");
#endif
    if(boundary[0].is_valid || boundary[1].is_valid != 0 || boundary[2].is_valid != 0) {
        if(boundary[0].is_valid) {
            TEST_TRACE_FORCE(1, "VT SCAN CELL 0    BOUNDARY_VTL[TRUE]:   0x%02X", vt_level_list[boundary[0].index] /*& 0xF0*/);
        }
        else {
            TEST_TRACE_FORCE(1, "VT SCAN CELL 0    NO BOUNDARY_VTL");
        }

        if(boundary[1].is_valid) {
            TEST_TRACE_FORCE(1, "VT SCAN CELL 1    BOUNDARY_VTL[TRUE]:   0x%02X", vt_level_list[boundary[1].index]);
        }
        else {
            TEST_TRACE_FORCE(1, "VT SCAN CELL 1    NO BOUNDARY_VTL");
        }

        if(boundary[2].is_valid) {
            TEST_TRACE_FORCE(1, "VT SCAN CELL 1(L) BOUNDARY_VTL[TRUE]:   0x%02X", vt_level_list[boundary[2].index]);
        }
        else {
            TEST_TRACE_FORCE(1, "VT SCAN CELL 1(L) NO BOUNDARY_VTL");
        }
    } else {

            TEST_TRACE_FORCE(1, "VT SCAN CELL 0    NO BOUNDARY_VTL");
            TEST_TRACE_FORCE(1, "VT SCAN CELL 1    NO BOUNDARY_VTL");
            TEST_TRACE_FORCE(1, "VT SCAN CELL 1(L) NO BOUNDARY_VTL");
            TEST_TRACE_FORCE(1, "------------------------------------------");
            TEST_TRACE_FORCE(1, "\n");
    }
    TEST_TRACE_FORCE(1, "------------------------------------------");
    TEST_TRACE_FORCE(1, "\n");
    return;
}

static int _test_vt_scan(enum HAL_FLASH_ID_T id)
{
    int ret;
    enum PUYA_VT_SCAN_TEST_CELL cell;
    bool verify_ret;
    //uint8_t _list_0[16] = {0x80, 0x90, 0xAA, 0xB0, 0xCC, 0xD0, 0xEE, 0xF0,
    //                      0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70,};
    uint8_t _list_1[16] = {0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF,
                          0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,};
    uint8_t *vt_level_list = _list_1;
    uint8_t vt_level;
    uint32_t vt_level_list_len = 16;
    uint32_t scan_i;
    int i;
    uint32_t index;
    uint32_t test_result[PUYA_VT_SCAN_TEST_CELL_CNT] = {0, 0,};
    VT_SCAN_BOUNDARY vt_boundary[PUYA_VT_SCAN_TEST_CELL_CNT];

    TEST_TRACE(1, "FLASH %d VT TEST", id);
#ifdef VT_TEST_REBUILD_PATTERN
    // Step 0: Write original pattern.
    ret = _test_vt_write_original_pattern(id, get_flash_base_addr(id) + PUYA_VT_SCAN_START_OFFSET, PUYA_VT_SCAN_TEST_LEN);
    if(ret) {
        TEST_TRACE(1, "write original pattern fail, ret = %d", ret);
        ret = 1;
        goto _func_fail;
    }
#else // VT_TEST_REBUILD_PATTERN
    // Step 0: Set vt_crc_table.
    if(!_test_vt_crc_table_size_is_rightful(id)) {
        ret = 2;
        goto _func_fail;
    }
#ifdef VT_TEST_SAVE_SECTOR_CRC
    _test_vt_read_crc_section(id);
    if(!_test_vt_crc_section_is_valid(id)) {
        _test_vt_build_and_save_crc_table(id);
        _test_vt_read_crc_section(id);
        if(!_test_vt_crc_section_is_valid(id))
        {
            TEST_TRACE(1, "set vt_crc_table fail!");
            ret = 3;
            goto _func_fail;
        }
    }
#else // VT_TEST_SAVE_SECTOR_CRC
    _test_vt_build_crc_table(id, get_flash_base_addr(id) + PUYA_VT_SCAN_START_OFFSET, PUYA_VT_SCAN_TEST_LEN);
#endif
#endif
    norflash_pre_operation(id);
    TEST_TRACE_FORCE(1, "VT scan start address: 0x%x, len: 0x%x", get_flash_base_addr(id) + PUYA_VT_SCAN_START_OFFSET, PUYA_VT_SCAN_TEST_LEN);
    for(scan_i = 0; scan_i < VT_SCAN_TOTAL_NUMBER; scan_i++)
    {
        if(VT_SCAN_TOTAL_NUMBER > 1) {
            TEST_TRACE_FORCE(1, "VT Scan Index: %d", scan_i);
        }
        TEST_TRACE_FORCE(1, "\n");
        for(cell = PUYA_VT_SCAN_TEST_CELL0; cell < PUYA_VT_SCAN_TEST_CELL_CNT; cell ++) {

            // VT SCAN Cell 0,1
            TEST_TRACE_FORCE(1, "CELL %d SCAN.",  cell);

            // Step 1 Enter test mode.
            _test_mode_enable(id);

            // Step 2 Set vt mode
            ret = _test_vt_set_mode(id, cell);
            if(ret != 0) {
                //TEST_TRACE(1, "set vt mode fail");
                ret = 4;
                goto _func_fail;
            }
            test_result[cell] = 0;
            vt_level_list = _list_1;
            // Step 5 Loop step 03-04 with xx change from 0x88-0xff the 0x00-0x77
            for(i = 0; i < vt_level_list_len; i++) {
                if(cell == PUYA_VT_SCAN_TEST_CELL0 && i == vt_level_list_len/2) {
                    break;
                }
                index = cell == PUYA_VT_SCAN_TEST_CELL0 ? i : (vt_level_list_len - 1) - i;
                // Step 3 Set vt mode
                vt_level = cell == 0 ? (vt_level_list[index] /*& 0xF0*/) : vt_level_list[index];

                ret = _test_set_vt_val(id, cell, vt_level);
                if(ret != 0) {
                    TEST_TRACE(1, "set vt mode fail");
                    ret = 5;
                    goto _func_fail;
                }

                // Stap 4 Check pattern
                verify_ret = _test_check_pattern_is_pass(id, cell, get_flash_base_addr(id) + PUYA_VT_SCAN_START_OFFSET, PUYA_VT_SCAN_TEST_LEN);
                if(verify_ret) {
                   test_result[cell] |= (1<<index);
                   TEST_TRACE_FORCE(1, "VERIFY PATTERN PASS. CELL %d, VTL: 0x%02x", cell, vt_level);
                } else {
                   TEST_TRACE_FORCE(1, "VERIFY PATTERN FAIL. CELL %d, VTL: 0x%02x", cell, vt_level);

                }
            }

            // Step 6 Restore mode
            ret = _test_vt_restore_mode(id, cell);
            if(ret != 0) {
                TEST_TRACE(1, "set vt mode fail");
                ret = 6;
                goto _func_fail;
            }

            // Step 7 Restore vt mode
            ret = _test_vt_restore_level(id, cell);
            if(ret != 0) {
                TEST_TRACE(1, "set vt mode fail");
                ret = 7;
                goto _func_fail;
            }

            // Step 8 Exit test mode
            _test_mode_disable(id);
            TEST_TRACE_FORCE(1, "CELL %d SCAN DONE.",  cell);
            TEST_TRACE_FORCE(1, "\n");
        }

        //TEST_TRACE_FORCE(1, "vt_check_result = 0x%08x, 0x%08x", vt_check_result[0], vt_check_result[1]);

        _test_vt_print_test_result(vt_level_list_len, vt_level_list, test_result, vt_boundary);

    }
    norflash_post_operation(id);
    TEST_TRACE_FORCE(1, "FLASH %d VT TEST DONE", id);
    return 0;

_func_fail:

    TEST_TRACE_FORCE(1, "\n");
    TEST_TRACE_FORCE(1, "FLASH %d VT TEST FAIL", id);
    norflash_post_operation(id);
    return ret;
}

void flash_test_puya_bl_stress(enum HAL_FLASH_ID_T id)
{
    int ret;

    SET_TEST_CASE_BMP(id, TEST_CASE_BL_STRESS);
    TEST_TRACE_FORCE(1, "FLASH TEST BL STRESS");
    TRACE_FLUSH();

    ret = _test_bl_stress(id);
    if(ret) {
        goto _ERR;
    }

    TEST_TRACE_FORCE(1, "FLASH TEST BL STRESS PASS");
    TRACE_FLUSH();
    SET_TEST_CASE_PASS(id, TEST_CASE_BL_STRESS);
    return;
_ERR:
    TEST_TRACE_FORCE(1, "FLASH TEST BL STRESS NG");
    TRACE_FLUSH();
}


void flash_test_puya_scratch(enum HAL_FLASH_ID_T id)
{
    uint8_t flash_id[3];
    int ret;

    SET_TEST_CASE_BMP(id, TEST_CASE_SCRATCH);
    TEST_TRACE_FORCE(1, "FLASH TEST SCRATCH");
    TRACE_FLUSH();

    hal_norflash_get_id(id, flash_id, 3);
    if(flash_id[0] != 0x85) {
        TEST_TRACE_FORCE(1, "This test case only supports flash Puya64m!");
        goto _ERR;
    }

    ret = _test_scratch(id);
    if(ret) {
        goto _ERR;
    }

    TEST_TRACE_FORCE(1, "FLASH TEST SCRATCH PASS");
    TRACE_FLUSH();
    SET_TEST_CASE_PASS(id, TEST_CASE_SCRATCH);
    return;
_ERR:
    TEST_TRACE_FORCE(1, "FLASH TEST SCRATCH NG");
    TRACE_FLUSH();
}

void flash_test_puya_vt_scan(enum HAL_FLASH_ID_T id)
{
    uint8_t flash_id[3];
    int ret;

    SET_TEST_CASE_BMP(id, TEST_CASE_VT_SCAN);
    TEST_TRACE_FORCE(1, "FLASH TEST VT SCAN");
    TRACE_FLUSH();

    hal_norflash_get_id(id, flash_id, 3);
    if(flash_id[0] != 0x85) {
        TEST_TRACE_FORCE(1, "This test case only supports flash PUYA!");
        goto _ERR;
    }

    ret = _test_vt_scan(id);
    if(ret) {
        goto _ERR;
    }

    TEST_TRACE_FORCE(1, "FLASH TEST VT SCAN PASS");
    TRACE_FLUSH();
    SET_TEST_CASE_PASS(id, TEST_CASE_VT_SCAN);
    return;
_ERR:
    TEST_TRACE_FORCE(1, "FLASH TEST VT SCAN NG");
    TRACE_FLUSH();
}

