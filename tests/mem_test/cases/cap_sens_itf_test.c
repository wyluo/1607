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
#if defined(CAP_SENS_ITF_TEST)
#include "cmsis.h"
#include CHIP_SPECIFIC_HDR(reg_aoniomux)
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#include "pmu.h"
#include "hal_timer.h"
#include "plat_types.h"
#include "hal_spi.h"
#include "hal_timer.h"
#include "hal_psc.h"
#include "mem_test.h"

#define CAPSENSOR_SPI_PAGE_REG                  0x00

#ifdef CAPSENSOR_SPI_ARBITRATOR_ENABLE
#define PADDING_CYCLES                          2
#else
#define PADDING_CYCLES                          0
#endif

#define CAPSENSOR_READ_CMD(r)                   (((1 << 24) | (((r) & 0xFF) << 16)) << PADDING_CYCLES)
#define CAPSENSOR_WRITE_CMD(r, v)               (((((r) & 0xFF) << 16) | ((v) & 0xFFFF)) << PADDING_CYCLES)
#define CAPSENSOR_READ_VAL(v)                   (((v) >> PADDING_CYCLES) & 0xFFFF)

#define CAPSENSOR_PAGE_0                        (0xA000)
#define CAPSENSOR_PAGE_1                        (0xA010)
#define CAPSENSOR_PAGE_2                        (0xA020)
#define CAPSENSOR_PAGE_3                        (0xA030)
#define CAPSENSOR_PAGE_4                        (0xA040)
#define CAPSENSOR_PAGE_QTY                      5

#define CAPSENSOR_SPI_REG_PAGE(r)               (((r) >> 8) & 0xF)
#define CAPSENSOR_SPI_REG_OFFSET(r)             ((r) & 0xFF)

#define CAPSENSORIF_CHECK_REG_ADDR              0x0B
#define CAPSENSORIF_CHECK_REG_DEFAULT_VAL       0x0F0F

#if 1
#ifdef SPI_VOLTAGE_VMEM
#define SPI_VOLTAGE_SEL                         HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SPI_VOLTAGE_SEL                         HAL_IOMUX_PIN_VOLTAGE_VIO
#endif
#endif

static const struct HAL_SPI_CFG_T spi_cfg = {
    .clk_delay_half = false,
    .clk_polarity = false,
    .slave = false,
    .dma_rx = false,
    .dma_tx = false,
    .rx_sep_line = true,
    .cs = 0,
    .rate = 12000000 / 2,
    .tx_bits = 25 + PADDING_CYCLES,
    .rx_bits = 25 + PADDING_CYCLES,
    .rx_frame_bits = 0,
};

void hal_iomux_set_sens_spi(void);

// Max page number is 4
static const uint16_t page_val[CAPSENSOR_PAGE_QTY] = { CAPSENSOR_PAGE_0, CAPSENSOR_PAGE_1, \
    CAPSENSOR_PAGE_2, CAPSENSOR_PAGE_3, CAPSENSOR_PAGE_4, };

static int capsensor_itf_test_rawread(unsigned short reg, unsigned short *val)
{
    int ret;
    unsigned int data;
    unsigned int cmd;

    data = 0;
    cmd = CAPSENSOR_READ_CMD(reg);
    ret = hal_spilcd_recv(&cmd, &data, 4);

    if (ret) {
        return ret;
    }
    *val = CAPSENSOR_READ_VAL(data);
    return 0;
}

static int capsensor_itf_test_rawwrite(unsigned short reg, unsigned short val)
{
    int ret;
    unsigned int cmd;

    cmd = CAPSENSOR_WRITE_CMD(reg, val);
    ret = hal_spilcd_send(&cmd, 4);

    if (ret) {
        return ret;
    }
    return 0;
}

static uint8_t capsensor_itf_test_page_switch(uint8_t cs, uint8_t page)
{
    uint8_t page_reg = 0;

    page_reg = CAPSENSOR_SPI_PAGE_REG;
    capsensor_itf_test_rawwrite(page_reg, page_val[page]);

    return page_reg;
}

static void capsensor_itf_test_page_restore(uint8_t page_reg)
{
    capsensor_itf_test_rawwrite(page_reg, page_val[0]);
}

static int capsensor_itf_test_reg_read(unsigned short reg, unsigned short *val)
{
    int ret;
    uint32_t lock;
    uint8_t cs = 0;
    uint8_t page;
    uint8_t page_reg = 0;

    page = CAPSENSOR_SPI_REG_PAGE(reg);
    reg = CAPSENSOR_SPI_REG_OFFSET(reg);

    if (page >= CAPSENSOR_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();
    if (page) {
        page_reg = capsensor_itf_test_page_switch(cs, page);
    }
    ret = capsensor_itf_test_rawread(reg, val);
    if (page) {
        capsensor_itf_test_page_restore(page_reg);
    }
    int_unlock(lock);

    return ret;
}

POSSIBLY_UNUSED
static int capsensor_itf_test_reg_write(unsigned short reg, unsigned short val)
{
    int ret;
    uint32_t lock;
    uint8_t page;
    uint8_t page_reg = 0;
    uint8_t cs = 0;

    page = CAPSENSOR_SPI_REG_PAGE(reg);
    reg = CAPSENSOR_SPI_REG_OFFSET(reg);

    if (page >= CAPSENSOR_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();
    if (page) {
        page_reg = capsensor_itf_test_page_switch(cs, page);
    }
    ret = capsensor_itf_test_rawwrite(reg, val);
    if (page) {
        capsensor_itf_test_page_restore(page_reg);
    }
    int_unlock(lock);

    return ret;
}

static int capsensor_itf_test_open(void)
{
    int ret;
    uint8_t cs = 0;
    uint16_t val = 0;
    enum PMU_CHIP_TYPE_T pmu_type;

    pmu_type = pmu_get_chip_type();
    if (pmu_type != PMU_CHIP_TYPE_1805) {
        TRACE(1, "pmu_type=%d, NOT 1805 PMU, exit capsensor test", pmu_type);
        return 0;
    }

    hal_psc_sens_sys_enable();

    hal_cmu_sens_clock_enable();
    hal_cmu_sens_reset_clear();
    hal_sys_timer_delay(MS_TO_TICKS(10));

    hal_iomux_set_sens_spi();
    ret = hal_spilcd_open(&spi_cfg);
    if (ret) {
        TRACE(1, "%s: spilcd_open failed, ret=%d", __func__, ret);
        return ret;
    }
    hal_spilcd_activate_cs(cs);

    capsensor_itf_test_reg_read(CAPSENSORIF_CHECK_REG_ADDR, &val);
    if (val != CAPSENSORIF_CHECK_REG_DEFAULT_VAL) {
        TRACE(1, "%s: reg read failed, val=0x%x, should be %x",
            __func__, val, CAPSENSORIF_CHECK_REG_DEFAULT_VAL);
        return 1;
    }
    TRACE(1, "%s: success", __func__);
    return 0;
}

int cap_sens_itf_test(void *arguments)
{
    int err = 0;
    uint32_t time;

    TRACE(1, "%s: start", __func__);

    time = hal_sys_timer_get();

    err = capsensor_itf_test_open();

    TRACE(3, "CAPSENSOR ITF TEST total time=%d us", TICKS_TO_US(hal_sys_timer_get() - time));
	return err;
}

MTEST_CASE_DEF(cap_sens_test_inst,
    "CAP_SENS_ITF_TEST",
    MTEST_MODULE_CAP_ITF,
    MTEST_CASE_CAP_ITF,
    MTEST_ERRCODE_CAP_SENS,
    cap_sens_itf_test,
    NULL,
    NULL);

#endif

