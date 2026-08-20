/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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

// MEMSC_GLB use AON cmu MEMSC for spilock in chip
#define MEMSC_GLB_ID                    HAL_MEMSC_AON_ID_2
// MEMSC_SUB use subsys cmu MEMSC for spilock in subsys
#define MEMSC_SUB_ID                    HAL_MEMSC_ID_2

#define ISPI_ITNPMU_CS                  0
#define ISPI_RF_CS                      2
#define ISPI_EXTPMU_CS                  4
#define ISPI_EXTANA_CS                  5

#define ISPI_NORMAL_PAGE_REG            0x00

#define ANA_REG_CHIP_ID                 ITNPMU_REG(0x00)
#define EXTPMU_REG_CHIP_ID              EXTPMU_REG(0x00)

#define ANA_CHIP_ID_SHIFT               (4)
#define ANA_CHIP_ID_MASK                (0xFFF << ANA_CHIP_ID_SHIFT)
#define ANA_CHIP_ID(n)                  BITFIELD_VAL(ANA_CHIP_ID, n)
#define ANA_VAL_CHIP_ID                 0xC0D

#define EXTPMU_CHIP_ID_SHIFT            (4)
#define EXTPMU_CHIP_ID_MASK             (0xFFF << EXTPMU_CHIP_ID_SHIFT)
#define EXTPMU_CHIP_ID(n)               BITFIELD_VAL(EXTPMU_CHIP_ID, n)
#define EXTPMU_VAL_CHIP_ID              0x18F

// ISPI_ARBITRATOR_ENABLE should be defined when:
// 1) BT and MCU will access RF register at the same time; or
// 2) BT can access PMU/ANA
//    when MCU is accessing PMU/ANA register

#ifdef ISPI_ARBITRATOR_ENABLE
// Min padding OSC cycles needed: BT=0 MCU=6
// When OSC=24M and SPI=6M, min padding SPI cycles is BT=0 MCU=2
#define PADDING_CYCLES                  2
#else
#define PADDING_CYCLES                  0
#endif

#define ANA_READ_CMD(r)                 (((1 << 26) | (((r) & 0x3FF) << 16)) << PADDING_CYCLES)
#define ANA_WRITE_CMD(r, v)             (((((r) & 0x3FF) << 16) | ((v) & 0xFFFF)) << PADDING_CYCLES)
#define ANA_READ_VAL(v)                 (((v) >> PADDING_CYCLES) & 0xFFFF)

// No padding for EXTPMU interface
#define EXTPMU_READ_CMD(r)              ((1 << 24) | (((r) & 0xFF) << 16))
#define EXTPMU_WRITE_CMD(r, v)          ((((r) & 0xFF) << 16) | ((v) & 0xFFFF))
#define EXTPMU_READ_VAL(v)              ((v) & 0xFFFF)

#define ANA_PAGE_0                      (0xA000)
#define ANA_PAGE_1                      (0xA010)
#define ANA_PAGE_2                      (0xA020)
#define ANA_PAGE_3                      (0xA030)
#define ANA_PAGE_QTY                    4

#define ISPI_REG_CS(r)                  ((r) >> 12)
#define ISPI_REG_PAGE(r)                (((r) >> 10) & 0x3)
#define ISPI_REG_OFFSET(r)              ((r) & 0x3FF)

#define ISPI_EXTPMU_REG_PAGE(r)         (((r) >> 8) & 0xF)
#define ISPI_EXTPMU_REG_OFFSET(r)       ((r) & 0xFF)

static uint8_t BOOT_BSS_LOC POSSIBLY_UNUSED ana_cs;
#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) || defined(ISPI_ACCESS_IN_SAME_SUBSYS)
static struct HAL_SPI_CTRL_T BOOT_BSS_LOC ext_pmu_ctrl;
#endif
#ifdef ISPI_CHECK_RF_ACCESS
static enum HAL_ANALOGIF_RF_ACCESS_T BOOT_BSS_LOC rf_access;
#endif

static bool BOOT_BSS_LOC extpmu_spi_10bit;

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

// Max page number is 3
static const uint16_t page_val[ANA_PAGE_QTY] = { ANA_PAGE_0, ANA_PAGE_1, ANA_PAGE_2, ANA_PAGE_3, };

enum HAL_ANALOGIF_RF_ACCESS_T hal_analogif_rf_access_config(enum HAL_ANALOGIF_RF_ACCESS_T type)
{
    enum HAL_ANALOGIF_RF_ACCESS_T old_val = HAL_ANALOGIF_RF_ACCESS_ALL;
    return old_val;
}

static int hal_analogif_rawread(uint8_t cs, unsigned short reg, unsigned short *val)
{
    int ret;
    unsigned int data;
    unsigned int read_val;
    unsigned int cmd;

    data = 0;

#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) || defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    if ((cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) && !extpmu_spi_10bit) {
        cmd = EXTPMU_READ_CMD(reg);
        ret = hal_ispi_recv_ex(&ext_pmu_ctrl, &cmd, &data, 4);
        read_val = EXTPMU_READ_VAL(data);
    } else
#endif
    {
        cmd = ANA_READ_CMD(reg);
        ret = hal_ispi_recv(&cmd, &data, 4);
        read_val = ANA_READ_VAL(data);
    }
    if (ret) {
        return ret;
    }
    *val = read_val;
    return 0;
}

static int hal_analogif_rawwrite(uint8_t cs, unsigned short reg, unsigned short val)
{
    int ret;
    unsigned int cmd;

#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) || defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    if ((cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) && !extpmu_spi_10bit) {
        cmd = EXTPMU_WRITE_CMD(reg, val);
        ret = hal_ispi_send_ex(&ext_pmu_ctrl, &cmd, 4);
    } else
#endif
    {
        cmd = ANA_WRITE_CMD(reg, val);
        ret = hal_ispi_send(&cmd, 4);
    }
    if (ret) {
        return ret;
    }
    return 0;
}

static uint8_t hal_analogif_page_switch(uint8_t cs, uint8_t page)
{
    uint8_t page_reg = 0;

    page_reg = ISPI_NORMAL_PAGE_REG;
    hal_analogif_rawwrite(cs, page_reg, page_val[page]);

    return page_reg;
}

static void hal_analogif_page_restore(uint8_t cs, uint8_t page_reg)
{
    hal_analogif_rawwrite(cs, page_reg, page_val[0]);
}

#ifdef APB_RF_ACCESS
static int hal_analogif_reg_apb_read(uint16_t reg, uint16_t *val, uint8_t page)
{
    uint32_t addr = RF_APB_READ_BASE + (page * 0x10000) + ((reg & 0x3FF) * 4);

    *val = (uint16_t)(*(volatile uint32_t *)addr & 0xFFFF);

    return 0;
}

static int hal_analogif_reg_apb_write(uint16_t reg, uint16_t val, uint8_t page)
{
    uint32_t addr = RF_APB_WIRTE_BASE + (page * 0x10000) + ((reg & 0x3FF) * 4);

    *(volatile uint32_t *)addr = (uint32_t)val;

    return 0;
}
#endif

int hal_analogif_reg_read(unsigned short reg, unsigned short *val)
{
    int ret;
    uint32_t lock;
    uint8_t cs;
    uint8_t page;
    uint8_t page_reg = 0;

    cs = ISPI_REG_CS(reg);
    if ((cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) && !extpmu_spi_10bit) {
        page = ISPI_EXTPMU_REG_PAGE(reg);
        reg = ISPI_EXTPMU_REG_OFFSET(reg);
    } else {
        page = ISPI_REG_PAGE(reg);
        reg = ISPI_REG_OFFSET(reg);
    }

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

#ifdef APB_RF_ACCESS
    if (cs == ISPI_RF_CS && hal_cmu_rf_apb_access_enabled()) {
        hal_analogif_reg_apb_read(reg, val, page);
        return 0;
    }
#endif

    lock = int_lock();
#if defined (ISPI_RF_ACCESS_IN_DIFF_SUBSYS)
    if (cs == ISPI_RF_CS) {
        while (hal_memsc_aon_lock(MEMSC_GLB_ID) == 0);
    }
#endif
#if defined (ISPI_ACCESS_IN_SAME_SUBSYS)
    while (hal_memsc_lock(MEMSC_SUB_ID) == 0);
#endif

#if defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    if (!extpmu_spi_10bit) {
        if (cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) {
            hal_ispi_enable_ctrl(&ext_pmu_ctrl);
        } else {
            hal_ispi_restore_ctrl();
        }
    }
#elif !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU))
    if (!extpmu_spi_10bit) {
        if (cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) {
            if (!(ana_cs == ISPI_EXTPMU_CS || ana_cs == ISPI_EXTANA_CS)) {
                hal_ispi_enable_ctrl(&ext_pmu_ctrl);
                ana_cs = ISPI_EXTPMU_CS;
            }
        } else if (ana_cs == ISPI_EXTPMU_CS || ana_cs == ISPI_EXTANA_CS) {
            hal_ispi_restore_ctrl();
        }
    }
#endif

#if defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    hal_ispi_activate_cs(cs);
#else
    if (cs != ana_cs) {
        hal_ispi_activate_cs(cs);
        ana_cs = cs;
    }
#endif
    if (page) {
        page_reg = hal_analogif_page_switch(cs, page);
    }
    ret = hal_analogif_rawread(cs, reg, val);
    if (page) {
        hal_analogif_page_restore(cs, page_reg);
    }

#if defined (ISPI_ACCESS_IN_SAME_SUBSYS)
    hal_memsc_unlock(MEMSC_SUB_ID);
#endif
#if defined (ISPI_RF_ACCESS_IN_DIFF_SUBSYS)
    if (cs == ISPI_RF_CS) {
        hal_memsc_aon_unlock(MEMSC_GLB_ID);
    }
#endif

    int_unlock(lock);

    return ret;
}

int hal_analogif_reg_write(unsigned short reg, unsigned short val)
{
    int ret;
    uint32_t lock;
    uint8_t cs;
    uint8_t page;
    uint8_t page_reg = 0;

    cs = ISPI_REG_CS(reg);
    if ((cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) && !extpmu_spi_10bit) {
        page = ISPI_EXTPMU_REG_PAGE(reg);
        reg = ISPI_EXTPMU_REG_OFFSET(reg);
    } else {
        page = ISPI_REG_PAGE(reg);
        reg = ISPI_REG_OFFSET(reg);
    }

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

#ifdef APB_RF_ACCESS
    if (cs == ISPI_RF_CS && hal_cmu_rf_apb_access_enabled()) {
        hal_analogif_reg_apb_write(reg, val, page);
        return 0;
    }
#endif

    lock = int_lock();
#if defined (ISPI_RF_ACCESS_IN_DIFF_SUBSYS)
    if (cs == ISPI_RF_CS) {
        while (hal_memsc_aon_lock(MEMSC_GLB_ID) == 0);
    }
#endif
#if defined (ISPI_ACCESS_IN_SAME_SUBSYS)
    while (hal_memsc_lock(MEMSC_SUB_ID) == 0);
#endif

#if defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    if (!extpmu_spi_10bit) {
        if (cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) {
            hal_ispi_enable_ctrl(&ext_pmu_ctrl);
        } else {
            hal_ispi_restore_ctrl();
        }
    }
#elif !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU))
    if (!extpmu_spi_10bit) {
        if (cs == ISPI_EXTPMU_CS || cs == ISPI_EXTANA_CS) {
            if (!(ana_cs == ISPI_EXTPMU_CS || ana_cs == ISPI_EXTANA_CS)) {
                hal_ispi_enable_ctrl(&ext_pmu_ctrl);
                ana_cs = ISPI_EXTPMU_CS;
            }
        } else if (ana_cs == ISPI_EXTPMU_CS || ana_cs == ISPI_EXTANA_CS) {
            hal_ispi_restore_ctrl();
        }
    }
#endif

#if defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    hal_ispi_activate_cs(cs);
#else
    if (cs != ana_cs) {
        hal_ispi_activate_cs(cs);
        ana_cs = cs;
    }
#endif
    if (page) {
        page_reg = hal_analogif_page_switch(cs, page);
    }
    ret = hal_analogif_rawwrite(cs, reg, val);
    if (page) {
        hal_analogif_page_restore(cs, page_reg);
    }

#if defined (ISPI_ACCESS_IN_SAME_SUBSYS)
    hal_memsc_unlock(MEMSC_SUB_ID);
#endif
#if defined (ISPI_RF_ACCESS_IN_DIFF_SUBSYS)
    if (cs == ISPI_RF_CS) {
        hal_memsc_aon_unlock(MEMSC_GLB_ID);
    }
#endif
    int_unlock(lock);

    return ret;
}

int BOOT_TEXT_FLASH_LOC hal_analogif_open(void)
{
    int ret;
    struct HAL_SPI_CFG_T cfg;

    memcpy(&cfg, &spi_cfg, sizeof(cfg));

#if defined(ISPI_ACCESS_IN_SAME_SUBSYS) && defined(CHIP_ROLE_CP)
    while (hal_memsc_lock(MEMSC_SUB_ID) == 0);
#endif
    ret = hal_ispi_open(&cfg);
#if defined(ISPI_ACCESS_IN_SAME_SUBSYS) && defined(CHIP_ROLE_CP)
    hal_memsc_unlock(MEMSC_SUB_ID);
#endif
    if (ret) {
        return ret;
    }

#if !defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    ana_cs = ISPI_ITNPMU_CS;
    hal_ispi_activate_cs(ana_cs);
#endif

#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) && !defined(CHIP_ROLE_CP)
    unsigned short chip_id;

    ret = hal_analogif_reg_read(ANA_REG_CHIP_ID, &chip_id);
    if (ret) {
        return ret;
    }

    if (GET_BITFIELD(chip_id, ANA_CHIP_ID) != ANA_VAL_CHIP_ID) {
        return -1;
    }

    ana_cs = ISPI_EXTPMU_CS;
    hal_ispi_activate_cs(ana_cs);

    extpmu_spi_10bit = true;

    ret = hal_analogif_reg_read(EXTPMU_REG_CHIP_ID, &chip_id);
    if (ret) {
        return ret;
    }

    chip_id = GET_BITFIELD(chip_id, EXTPMU_CHIP_ID);

    if (chip_id != EXTPMU_VAL_CHIP_ID) {
        extpmu_spi_10bit = false;
    }

    ana_cs = ISPI_ITNPMU_CS;
    hal_ispi_activate_cs(ana_cs);
#endif

#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) || defined(ISPI_ACCESS_IN_SAME_SUBSYS)
    if (!extpmu_spi_10bit) {
        cfg.cs = ISPI_EXTPMU_CS;
        cfg.tx_bits = 25;
        cfg.rx_bits = 25;
        hal_spi_init_ctrl(&cfg, &ext_pmu_ctrl);
    }
#endif

    return 0;
}

#endif

