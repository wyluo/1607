/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "hal_iomux.h"
#include "hal_cmu.h"
#include "string.h"

#define ISPI_ANA_CS                     1
#define ISPI_RF_CS                      2
#define ISPI_PMU_CS                     3
#define ISPI_USB_CS                     4

#define ISPI_NORMAL_PAGE_REG            0x00

#define PMU_REG(r)                      (((r) & 0xFFF) | 0x3000)

#define ANA_REG_CHIP_ID                 PMU_REG(0x00)

#define ANA_CHIP_ID_SHIFT               (4)
#define ANA_CHIP_ID_MASK                (0xFFF << ANA_CHIP_ID_SHIFT)
#define ANA_CHIP_ID(n)                  BITFIELD_VAL(ANA_CHIP_ID, n)
#define ANA_VAL_CHIP_ID                 0x18F

// ISPI_ARBITRATOR_ENABLE should be defined when:
// 1) BT and MCU will access RF register at the same time; or
// 2) BT can access PMU/ANA, and BT will access RF register at the same time
//    when MCU is accessing PMU/ANA register

#ifdef ISPI_ARBITRATOR_ENABLE
// Min padding OSC cycles needed: BT=0 MCU=4
// When OSC=24M and SPI=6M, min padding SPI cycles is BT=0 MCU=1
#define PADDING_CYCLES                  2
#else
#define PADDING_CYCLES                  0
#endif

#define ANA_READ_CMD(r)                 (((1 << 26) | (((r) & 0x3FF) << 16)) << PADDING_CYCLES)
#define ANA_WRITE_CMD(r, v)             (((((r) & 0x3FF) << 16) | ((v) & 0xFFFF)) << PADDING_CYCLES)
#define ANA_READ_VAL(v)                 (((v) >> PADDING_CYCLES) & 0xFFFF)

#define ANA_PAGE_0                      (0xA000)
#define ANA_PAGE_1                      (0xA010)
#define ANA_PAGE_2                      (0xA020)
#define ANA_PAGE_3                      (0xA030)
#define ANA_PAGE_4                      (0xA040)
#define ANA_PAGE_5                      (0xA050)
#define ANA_PAGE_QTY                    6

#define ISPI_REG_CS(r)                  ((r) >> 12)
#define ISPI_REG_PAGE(r)                (((r) >> 10) & 0x3)
#define ISPI_REG_OFFSET(r)              ((r) & 0x3FF)

static uint8_t BOOT_BSS_LOC ana_cs;
#ifdef ISPI_CHECK_RF_ACCESS
static enum HAL_ANALOGIF_RF_ACCESS_T BOOT_BSS_LOC rf_access;
#endif
static struct HAL_SPI_CTRL_T BOOT_BSS_LOC ispi_ctrl;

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

// Max page number is 5
static const uint16_t page_val[ANA_PAGE_QTY] = { ANA_PAGE_0, ANA_PAGE_1, ANA_PAGE_2, ANA_PAGE_3, ANA_PAGE_4, ANA_PAGE_5, };

enum HAL_ANALOGIF_RF_ACCESS_T hal_analogif_rf_access_config(enum HAL_ANALOGIF_RF_ACCESS_T type)
{
    enum HAL_ANALOGIF_RF_ACCESS_T old_val = HAL_ANALOGIF_RF_ACCESS_ALL;

#ifdef ISPI_CHECK_RF_ACCESS
    old_val = rf_access;
    rf_access = type;
#endif

    return old_val;
}

__STATIC_FORCEINLINE void hal_analogif_check_rf_access(uint8_t cs, uint8_t page, uint8_t reg)
{
#ifdef ISPI_CHECK_RF_ACCESS
    if (cs == ISPI_RF_CS) {
        ASSERT(rf_access != HAL_ANALOGIF_RF_ACCESS_NONE,
            "RF-ISPI: page=%u reg=0x%X caller=%p",
            page, reg, __builtin_return_address(0));
        ASSERT(rf_access != HAL_ANALOGIF_RF_ACCESS_NO_PAGE || page == 0,
            "RF-ISPI P: page=%u reg=0x%X caller=%p",
            page, reg, __builtin_return_address(0));
    }
#endif
}

static int hal_analogif_rawread(unsigned short reg, unsigned short *val)
{
    int ret;
    unsigned int data;
    unsigned int cmd;

    data = 0;
    cmd = ANA_READ_CMD(reg);
    ret = hal_ispi_recv(&cmd, &data, 4);
    if (ret) {
        return ret;
    }
    *val = ANA_READ_VAL(data);
    return 0;
}

static int hal_analogif_rawwrite(unsigned short reg, unsigned short val)
{
    int ret;
    unsigned int cmd;

    cmd = ANA_WRITE_CMD(reg, val);
    ret = hal_ispi_send(&cmd, 4);
    if (ret) {
        return ret;
    }
    return 0;
}

static uint8_t hal_analogif_page_switch(uint8_t cs, uint8_t page)
{
    uint8_t page_reg = ISPI_NORMAL_PAGE_REG;

    hal_analogif_rawwrite(page_reg, page_val[page]);

    return page_reg;
}

static void hal_analogif_page_restore(uint8_t page_reg)
{
    hal_analogif_rawwrite(page_reg, page_val[0]);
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
    page = ISPI_REG_PAGE(reg);
    reg = ISPI_REG_OFFSET(reg);

    hal_analogif_check_rf_access(cs, page, reg);

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

#ifdef APB_RF_ACCESS
    if (cs == ISPI_RF_CS && hal_cmu_rf_apb_access_enabled()) {
        hal_analogif_reg_apb_read(reg, val, page);
        return 0;
    }
#endif

    if (hal_cmu_ispi_mux_is_ext_selected()) {
        if (val) {
            *val = 0;
        }
        return 0;
    }

    lock = int_lock();
    if (cs != ana_cs) {
        hal_ispi_activate_cs(cs);
        ana_cs = cs;
    }
    if (cs == ISPI_RF_CS && page > 0) {
        page_reg = hal_analogif_page_switch(cs, page);
    }
    ret = hal_analogif_rawread(reg, val);
    if (cs == ISPI_RF_CS && page > 0) {
        hal_analogif_page_restore(page_reg);
    }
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
    page = ISPI_REG_PAGE(reg);
    reg = ISPI_REG_OFFSET(reg);

    hal_analogif_check_rf_access(cs, page, reg);

    if (page >= ANA_PAGE_QTY) {
        return -1;
    }

#ifdef APB_RF_ACCESS
    if (cs == ISPI_RF_CS && hal_cmu_rf_apb_access_enabled()) {
        hal_analogif_reg_apb_write(reg, val, page);
        return 0;
    }
#endif

    if (hal_cmu_ispi_mux_is_ext_selected()) {
        return 0;
    }

    lock = int_lock();
    if(cs == ISPI_RF_CS && page > 0){
        hal_iomux_ispi_access_disable(HAL_IOMUX_ISPI_BT_RF);
    }
    if (cs != ana_cs) {
        hal_ispi_activate_cs(cs);
        ana_cs = cs;
    }
    if (cs == ISPI_RF_CS && page > 0) {
        page_reg = hal_analogif_page_switch(cs, page);
    }
    ret = hal_analogif_rawwrite(reg, val);
    if (cs == ISPI_RF_CS && page > 0) {
        hal_analogif_page_restore(page_reg);
    }
    if(cs == ISPI_RF_CS && page > 0){
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_BT_RF);
    }
    int_unlock(lock);

    return ret;
}

int BOOT_TEXT_FLASH_LOC hal_analogif_open(void)
{
    int ret;
    struct HAL_SPI_CFG_T cfg;

    if (!hal_cmu_ispi_mux_is_ext_selected()) {
        hal_cmu_ispi_access_init();

        memcpy(&cfg, &spi_cfg, sizeof(cfg));

        hal_spi_init_ctrl(&cfg, &ispi_ctrl);

        ret = hal_ispi_open(&cfg);
        if (ret) {
            return ret;
        }

        // Switch to page0
        // The values of the pmu registers 0x100 and 0x00 are not equal
        ana_cs = ISPI_PMU_CS;
        hal_ispi_activate_cs(ana_cs);
        hal_analogif_page_restore(ISPI_NORMAL_PAGE_REG);

        unsigned short chip_id;

        ret = hal_analogif_reg_read(ANA_REG_CHIP_ID, &chip_id);
        if (ret) {
            return ret;
        }

        if (GET_BITFIELD(chip_id, ANA_CHIP_ID) != ANA_VAL_CHIP_ID) {
            return -1;
        }
    }

#ifdef APB_RF_ACCESS
    hal_cmu_rf_access_set_apb_mode();
#endif

    return 0;
}

#endif

