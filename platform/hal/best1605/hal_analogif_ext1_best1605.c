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

#ifndef EXT_PMU_SPI1_ID
#define EXT_PMU_SPI1_ID                 HAL_SPI_ID_0
#endif

#define ISPI_EXTPWM_CS                  1
#define ISPI_EXTCC_CS                   2

#define ISPI_NORMAL_PAGE_REG            0x00

#define PADDING_CYCLES                  0

#define ANA_READ_CMD(r)                 (((1 << 26) | (((r) & 0x3FF) << 16)) << PADDING_CYCLES)
#define ANA_WRITE_CMD(r, v)             (((((r) & 0x3FF) << 16) | ((v) & 0xFFFF)) << PADDING_CYCLES)
#define ANA_READ_VAL(v)                 (((v) >> PADDING_CYCLES) & 0xFFFF)

#define ANA_PAGE_0                      (0xA000)
#define ANA_PAGE_QTY                    1

#define ISPI_REG_CS(r)                  ((r) >> 12)
#define ISPI_REG_PAGE(r)                (((r) >> 10) & 0x3)
#define ISPI_REG_OFFSET(r)              ((r) & 0x3FF)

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
static const uint16_t page_val[ANA_PAGE_QTY] = { ANA_PAGE_0, };

static int hal_analogif_ext1_rawread(unsigned short reg, unsigned short *val)
{
    int ret;
    unsigned int data;
    unsigned int read_val;
    unsigned int cmd;

    data = 0;

    cmd = ANA_READ_CMD(reg);
    ret = hal_user_spi_recv(EXT_PMU_SPI1_ID, &cmd, &data, 4);
    read_val = ANA_READ_VAL(data);

    if (ret) {
        return ret;
    }
    *val = read_val;
    return 0;
}

static int hal_analogif_ext1_rawwrite(unsigned short reg, unsigned short val)
{
    int ret;
    unsigned int cmd;

    cmd = ANA_WRITE_CMD(reg, val);
    ret = hal_user_spi_send(EXT_PMU_SPI1_ID, &cmd, 4);
    if (ret) {
        return ret;
    }
    return 0;
}

static uint8_t hal_analogif_ext1_page_switch(uint8_t cs, uint8_t page)
{
    uint8_t page_reg = 0;

    page_reg = ISPI_NORMAL_PAGE_REG;
    hal_analogif_ext1_rawwrite(page_reg, page_val[page]);

    return page_reg;
}

static void hal_analogif_ext1_page_restore(uint8_t page_reg)
{
    hal_analogif_ext1_rawwrite(page_reg, page_val[0]);
}

int hal_analogif_ext1_reg_read(unsigned short reg, unsigned short *val)
{
    int ret;
    uint32_t lock;
    uint8_t cs;
    uint8_t page;
    uint8_t page_reg = 0;

    cs = ISPI_REG_CS(reg);
    page = ISPI_REG_PAGE(reg);
    reg = ISPI_REG_OFFSET(reg);

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();
    if (cs != ana_cs) {
        hal_user_spi_activate_cs(EXT_PMU_SPI1_ID, cs);
        ana_cs = cs;
    }
    if (page) {
        page_reg = hal_analogif_ext1_page_switch(cs, page);
    }
    ret = hal_analogif_ext1_rawread(reg, val);
    if (page) {
        hal_analogif_ext1_page_restore(page_reg);
    }
    int_unlock(lock);

    return ret;
}

int hal_analogif_ext1_reg_write(unsigned short reg, unsigned short val)
{
    int ret;
    uint32_t lock;
    uint8_t cs = 0;
    uint8_t page;
    uint8_t page_reg = 0;

    cs = ISPI_REG_CS(reg);
    page = ISPI_REG_PAGE(reg);
    reg = ISPI_REG_OFFSET(reg);

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();
    if (cs != ana_cs) {
        hal_user_spi_activate_cs(EXT_PMU_SPI1_ID, cs);
        ana_cs = cs;
    }
    if (page) {
        page_reg = hal_analogif_ext1_page_switch(cs, page);
    }
    ret = hal_analogif_ext1_rawwrite(reg, val);
    if (page) {
        hal_analogif_ext1_page_restore(page_reg);
    }
    int_unlock(lock);

    return ret;
}

int hal_analogif_ext1_open(void)
{
    int ret;
    struct HAL_SPI_CFG_T cfg;

    hal_iomux_set_analogif_ext1_spi();

    memcpy(&cfg, &spi_cfg, sizeof(cfg));

    cfg.cs = ISPI_EXTPWM_CS;
    ret = hal_user_spi_open(EXT_PMU_SPI1_ID, &cfg);
    if (ret) {
        return ret;
    }
    ana_cs = cfg.cs;

    cfg.cs = ISPI_EXTCC_CS;
    ret = hal_user_spi_open(EXT_PMU_SPI1_ID, &cfg);
    if (ret) {
        return ret;
    }
    ana_cs = cfg.cs;

    return 0;
}

#endif
