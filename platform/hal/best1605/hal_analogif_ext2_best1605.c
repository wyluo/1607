/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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
#ifndef NO_ISPI

#include "plat_types.h"
#include "cmsis.h"
#include "hal_analogif.h"
#include "hal_location.h"
#include "hal_spi.h"
#include "hal_trace.h"
#include "hal_memsc.h"
#include "pmu.h"
#include "string.h"

#define ISPI_NORMAL_PAGE_REG            0x00

#define PADDING_CYCLES                  0

#define ANA_READ_CMD(r)                 (((1 << 26) | (((r) & 0x3FF) << 16)) << PADDING_CYCLES)
#define ANA_WRITE_CMD(r, v)             (((((r) & 0x3FF) << 16) | ((v) & 0xFFFF)) << PADDING_CYCLES)
#define ANA_READ_VAL(v)                 (((v) >> PADDING_CYCLES) & 0xFFFF)

#define ANA_READ_CMD_8_BIT(r)           ((1 << 24) | (((r) & 0xFF) << 16))
#define ANA_WRITE_CMD_8_BIT(r, v)       ((((r) & 0xFF) << 16) | ((v) & 0xFFFF))
#define ANA_READ_VAL_8_BIT(v)           ((v) & 0xFFFF)

#define ANA_PAGE_0                      (0xA000)
#define ANA_PAGE_1                      (0xA010)
#define ANA_PAGE_2                      (0xA020)
#define ANA_PAGE_3                      (0xA030)
#define ANA_PAGE_QTY                    4

#define ISPI_REG_CS(r)                  ((r) >> 12)
#define ISPI_REG_PAGE(r)                (((r) >> 10) & 0x3)
#define ISPI_REG_OFFSET(r)              ((r) & 0x3FF)

#define ISPI_REG_PAGE_8_BIT(r)          (((r) >> 8) & 0xF)
#define ISPI_REG_OFFSET_8_BIT(r)        ((r) & 0xFF)

static enum HAL_SPI_ID_T g_spi_id;

static bool g_addr_is_8bit;

static uint8_t ana_cs;

static const struct HAL_SPI_CFG_T spi_cfg = {
    .clk_delay_half = false,
    .clk_polarity = false,
    .slave = false,
    .dma_rx = false,
    .dma_tx = false,
    .rx_sep_line = true,
    .cs = 0,
    .rate = 12000000 / 2,
    .tx_bits = 27 + PADDING_CYCLES,
    .rx_bits = 27 + PADDING_CYCLES,
    .rx_frame_bits = 0,
};

// Max page number is 1
static const uint16_t page_val[ANA_PAGE_QTY] = { ANA_PAGE_0, ANA_PAGE_1, ANA_PAGE_2, ANA_PAGE_3, };

static int hal_analogif_ext2_rawread(unsigned short reg, unsigned short *val)
{
    int ret;
    unsigned int data;
    unsigned int read_val;
    unsigned int cmd;

    data = 0;

    if (g_addr_is_8bit) {
        cmd = ANA_READ_CMD_8_BIT(reg);
    } else {
        cmd = ANA_READ_CMD(reg);
    }
    ret = hal_user_spi_recv(g_spi_id, &cmd, &data, 4);
    if (g_addr_is_8bit) {
        read_val = ANA_READ_VAL_8_BIT(data);
    } else {
        read_val = ANA_READ_VAL(data);
    }

    if (ret) {
        return ret;
    }
    *val = read_val;
    return 0;
}

static int hal_analogif_ext2_rawwrite(unsigned short reg, unsigned short val)
{
    int ret;
    unsigned int cmd;

    if (g_addr_is_8bit) {
        cmd = ANA_WRITE_CMD_8_BIT(reg, val);
    } else {
        cmd = ANA_WRITE_CMD(reg, val);
    }
    ret = hal_user_spi_send(g_spi_id, &cmd, 4);
    if (ret) {
        return ret;
    }
    return 0;
}

static uint8_t hal_analogif_ext2_page_switch(uint8_t cs, uint8_t page)
{
    uint8_t page_reg = 0;

    page_reg = ISPI_NORMAL_PAGE_REG;
    hal_analogif_ext2_rawwrite(page_reg, page_val[page]);

    return page_reg;
}

static void hal_analogif_ext2_page_restore(uint8_t page_reg)
{
    hal_analogif_ext2_rawwrite(page_reg, page_val[0]);
}

int hal_analogif_ext2_reg_read(unsigned short reg, unsigned short *val)
{
    int ret;
    uint32_t lock;
    uint8_t cs;
    uint8_t page;
    uint8_t page_reg = 0;

    cs = ISPI_REG_CS(reg);
    if (g_addr_is_8bit) {
        page = ISPI_REG_PAGE_8_BIT(reg);
        reg = ISPI_REG_OFFSET_8_BIT(reg);
    } else {
        page = ISPI_REG_PAGE(reg);
        reg = ISPI_REG_OFFSET(reg);
    }

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();
    if (cs != ana_cs) {
        hal_user_spi_activate_cs(g_spi_id, cs);
        ana_cs = cs;
    }
    if (page) {
        page_reg = hal_analogif_ext2_page_switch(cs, page);
    }
    ret = hal_analogif_ext2_rawread(reg, val);
    if (page) {
        hal_analogif_ext2_page_restore(page_reg);
    }
    int_unlock(lock);

    return ret;
}

int hal_analogif_ext2_reg_write(unsigned short reg, unsigned short val)
{
    int ret;
    uint32_t lock;
    uint8_t cs = 0;
    uint8_t page;
    uint8_t page_reg = 0;

    cs = ISPI_REG_CS(reg);
    if (g_addr_is_8bit) {
        page = ISPI_REG_PAGE_8_BIT(reg);
        reg = ISPI_REG_OFFSET_8_BIT(reg);
    } else {
        page = ISPI_REG_PAGE(reg);
        reg = ISPI_REG_OFFSET(reg);
    }

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();
    if (cs != ana_cs) {
        hal_user_spi_activate_cs(g_spi_id, cs);
        ana_cs = cs;
    }
    if (page) {
        page_reg = hal_analogif_ext2_page_switch(cs, page);
    }
    ret = hal_analogif_ext2_rawwrite(reg, val);
    if (page) {
        hal_analogif_ext2_page_restore(page_reg);
    }
    int_unlock(lock);

    return ret;
}

int hal_analogif_ext2_open(unsigned short spi_id, unsigned short cs, unsigned short is_8bit)
{
    int ret;
    struct HAL_SPI_CFG_T cfg;

    memcpy(&cfg, &spi_cfg, sizeof(cfg));

    g_spi_id = (enum HAL_SPI_ID_T)spi_id;
    cfg.cs = cs;
    g_addr_is_8bit = is_8bit;
    if (g_addr_is_8bit) {
        cfg.tx_bits = 25;
        cfg.rx_bits = 25;
    }
    ret = hal_user_spi_open(g_spi_id, &cfg);
    if (ret) {
        return ret;
    }
    ana_cs = cfg.cs;

    return 0;
}

int hal_analogif_ext2_close(unsigned short spi_id, unsigned short cs)
{
    int ret;

    ret = hal_user_spi_close(spi_id, cs);
    if (ret) {
        return ret;
    }

    return 0;
}

#endif
