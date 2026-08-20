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
#if defined(UTILS_ESHELL_EN) && defined(SDMMC_ENABLE)
#include <string.h>
#include "eshell.h"
#include "stdlib.h"
#include "hal_dma.h"
#include "hal_gpio.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_sdmmc.h"
#include "app_eshell.h"
#include "hal_sysfreq.h"
#include "hal_location.h"

static uint8_t error_flag = 0;
static volatile uint8_t sdmmc_txrx_done = 0;
#define SDEMMC_ID        HAL_SDMMC_ID_0
#define BUF_SIZE         512
static uint32_t txbuf[BUF_SIZE / 4];
static uint32_t rxbuf[BUF_SIZE / 4];
static struct HAL_SDMMC_CARD_INFO_T card_info;

POSSIBLY_UNUSED static void hal_sdmmc_host_error(enum HAL_SDMMC_HOST_ERR error)
{
    error_flag = 1;
    eshell_putstring("******sdmmc host error:%d \r\n", error);
}

static void hal_sdmmc_txrx_done(void)
{
    sdmmc_txrx_done = 1;
}

POSSIBLY_UNUSED static struct HAL_SDMMC_CB_T sdemmc_callback = {
    NULL,//emmc is useless
    hal_sdmmc_host_error,
    hal_sdmmc_txrx_done,
};

static void unitest_sdmmc_usage(void)
{
    eshell_putstring("Usage: \r\n");
    eshell_putstring("utest_sdmmc init speed_hz / utest_sdmmc wr.\r\n");
}

static void sdemmc_test_init(uint32_t speed_hz)
{
    POSSIBLY_UNUSED enum HAL_SDMMC_ERR ret;
    uint32_t sector_size = 0;
    uint32_t sector_count = 0;

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    eshell_putstring("CPU frequency changed to: %uM", hal_sys_timer_calc_cpu_freq(5, 0) / 1000000);
    POSSIBLY_UNUSED struct HAL_SDMMC_CONFIG_T emmc_cfg;

    //power on function
#define USER_GPIO1    HAL_GPIO_PIN_P9_2
#define USER_GPIO2    HAL_GPIO_PIN_P9_4
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_gpio[] = {
        {USER_GPIO1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {USER_GPIO2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux_gpio, ARRAY_SIZE(pinmux_gpio));
    hal_gpio_pin_set_dir(USER_GPIO1, HAL_GPIO_DIR_OUT, 1);//output high
    hal_gpio_pin_set_dir(USER_GPIO2, HAL_GPIO_DIR_OUT, 1);//output high

    memset(&emmc_cfg, 0, sizeof(struct HAL_SDMMC_CONFIG_T));
    emmc_cfg.yield = false;
    emmc_cfg.ddr_mode = false;
    emmc_cfg.volt_switch = false;
    emmc_cfg.bus_speed = speed_hz * 1000 * 1000;
    emmc_cfg.bus_width = HAL_SDMMC_BUS_WIDTH_4;
    emmc_cfg.device_type = HAL_SDMMC_DEVICE_TYPE_EMMC;
    emmc_cfg.callback = &sdemmc_callback;

    ret = hal_sdmmc_open(SDEMMC_ID, &emmc_cfg);

    eshell_putstring("-------sdmmc clk final speed:%d \r\n", hal_sdmmc_get_bus_speed(SDEMMC_ID));
    if (!ret) {
        hal_sdmmc_info(SDEMMC_ID, &sector_count, &sector_size);
        hal_sdmmc_dump(SDEMMC_ID);
    }

    //card info read
    hal_sdmmc_get_card_info(SDEMMC_ID, &card_info);
    hal_sdmmc_dump_card_info(&card_info);

}

static void rand_generator(uint32_t *dest, uint32_t size)
{
    while (size--) {
        *dest++ = (uint32_t)((rand() % RAND_MAX) / (double)RAND_MAX * 0xFFFFFFFF);
    }
}

static void emmc_read_write_test(uint32_t sector_size)
{
    int ret;
    uint32_t card_offset = 0;
    POSSIBLY_UNUSED uint32_t time_start, time[5];
    POSSIBLY_UNUSED uint8_t sleep_status;

    rand_generator((uint32_t *)txbuf, BUF_SIZE / sizeof(uint32_t));

    eshell_putstring(" writing card \r\n");

    //single write test
    time_start = hal_fast_sys_timer_get();
    sdmmc_txrx_done = 0;

    hal_sdmmc_write_blocks(SDEMMC_ID, card_offset, BUF_SIZE / sector_size, (uint8_t *)txbuf);
    if (error_flag) {
        goto error;
    }
    while (!sdmmc_txrx_done);
    time[0] = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - time_start);
    eshell_putstring("------write done \r\n");

    eshell_putstring(" reading card \r\n");
    //single read test
    time_start = hal_fast_sys_timer_get();
    sdmmc_txrx_done = 0;
    hal_sdmmc_read_blocks(SDEMMC_ID, card_offset, BUF_SIZE / sector_size, (uint8_t *)rxbuf);
    if (error_flag) {
        goto error;
    }
    while (!sdmmc_txrx_done);
    time[2] = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - time_start);
    eshell_putstring("------read done \r\n");
    //compare data
    eshell_putstring(" checking card data \r\n");
    ret = memcmp((uint32_t *)txbuf, (uint32_t *)rxbuf, BUF_SIZE / sector_size);
        if (ret) {
            eshell_putstring("check data failed, ret=%d, line=%d \r\n", ret, __LINE__);
            eshell_putstring("halt for check card data error \r\n");
            while (1);
        }

error:
    if (error_flag) {
        error_flag = 0;
        eshell_putstring("EMMC WRITE/READ ERROR \r\n");
    } else {
        eshell_putstring("==========read and write success========== \r\n");
    }

}

static void utest_sdmmc(int argc, char *argv[])
{

    if (strncmp(argv[1], "init", 4) == 0) {
        eshell_putstring("Start sdemmc init test \r\n");
        uint32_t speed_hz;

        if (argc != 3) {
            goto usage;
        }

        speed_hz = atoi(argv[2]);
        sdemmc_test_init(speed_hz * 1000 * 1000);
        return;
    }

    if (strncmp(argv[1], "wr", 2) == 0) {
        eshell_putstring("Start sdemmc init test \r\n");

        if (argc != 2) {
            goto usage;
        }

        emmc_read_write_test(512);
        return;
    }

usage:
    unitest_sdmmc_usage();

    return;
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_UNIT_TEST, "utest_sdmmc", "usage: utest_sdmmc help", utest_sdmmc);

#endif