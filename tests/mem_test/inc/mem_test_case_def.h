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
#ifndef __MEM_TEST_CASE_DEF_H__
#define __MEM_TEST_CASE_DEF_H__

#ifdef __cplusplus
extern "C" {
#endif

/* test module */
enum MTEST_MODULE_T {
    MTEST_MODULE_CPU         = 0,
    MTEST_MODULE_SRAM        = 1,
    MTEST_MODULE_NORFLASH    = 2,
    MTEST_MODULE_BTHCI       = 3,
    MTEST_MODULE_GPADC       = 4,
    MTEST_MODULE_BBPLL_CALIB = 5,
    MTEST_MODULE_SLEEP       = 6,
    MTEST_MODULE_CP          = 7,
    MTEST_MODULE_SPI         = 8,
    MTEST_MODULE_PSRAM       = 9,
    MTEST_MODULE_CODEC       = 10,
    MTEST_MODULE_BT          = 11,
    MTEST_MODULE_GRAPHIC     = 12,
    MTEST_MODULE_SINGLE_UART = 13,
    MTEST_MODULE_SENS        = 14,
    MTEST_MODULE_BTH         = 15,
    MTEST_MODULE_DSP         = 16,
    MTEST_MODULE_DMA         = 17,
    MTEST_MODULE_PMU         = 18,
    MTEST_MODULE_CAP_ITF     = 19,
    MTEST_MODULE_AUDIO       = 20,

    /*TODO: Add new module here */

    MTEST_MODULE_QTY,
};

/* test case */
enum MTEST_CASE_T {
    MTEST_CASE_CPU              = 0,
    MTEST_CASE_SRAM_DATA_BUS    = 1,
    MTEST_CASE_SRAM_ADDR_BUS    = 2,
    MTEST_CASE_SRAM_RW32        = 3,
    MTEST_CASE_SRAM_RW16        = 4,
    MTEST_CASE_SRAM_RW8         = 5,
    MTEST_CASE_SRAM_BIT_SCAN    = 6,
    MTEST_CASE_NORFLASH_CID     = 7,
    MTEST_CASE_NORFLASH_CE_RD   = 8,
    MTEST_CASE_NORFLASH_SCRATCH = 9,
    MTEST_CASE_NORFLASH_WRITE   = 10,
    MTEST_CASE_BTHCI            = 11,
    MTEST_CASE_GPADC            = 12,
    MTEST_CASE_BBPLL_CALIB      = 13,
    MTEST_CASE_SLEEP            = 14,
    MTEST_CASE_CP_MEM_DATA_BUS  = 15,
    MTEST_CASE_CP_MEM_ADDR_BUS  = 16,
    MTEST_CASE_CP_MEM_RW32      = 17,
    MTEST_CASE_CP_MEM_RW16      = 18,
    MTEST_CASE_CP_MEM_RW8       = 19,
    MTEST_CASE_CP_CPU           = 20,
    MTEST_CASE_CP_IRQ           = 21,
    MTEST_CASE_CP_TICK          = 22,
    MTEST_CASE_CP_SLEEP         = 23,
    MTEST_CASE_SPI_IRQ          = 24,
    MTEST_CASE_PSRAM_RW32       = 25,
    MTEST_CASE_PSRAM_RW16       = 26,
    MTEST_CASE_PSRAM_RW8        = 27,
    MTEST_CASE_CODEC_DAC_DC     = 28,
    MTEST_CASE_BT_IQ_CALI       = 29,
    MTEST_CASE_GRAPHIC_DSI      = 30,
    MTEST_CASE_UART_TRANS       = 31,

    MTEST_CASE_SENS_SRAM            = 32,
    MTEST_CASE_BTH_SRAM             = 33,
    MTEST_CASE_DSP_SRAM             = 34,
    MTEST_CASE_PMU_ITF              = 35,
    MTEST_CASE_DMA_XFER             = 36,
    MTEST_CASE_CPU_MAX_PWR          = 37,
    MTEST_CASE_NORFLASH_RAND_ACCESS = 38,
    MTEST_CASE_PMU_WDT              = 39,
    MTEST_CASE_CAP_ITF              = 40,
    MTEST_CASE_AUDIO                = 41,
    MTEST_CASE_PSRAM_WINDOW         = 42,

    /*TODO: Add new case here */

    MTEST_CASE_QTY,
};

/* error code value */
enum MTEST_ERRCODE_T {
    MTEST_ERRCODE_CPU          = 0xDEADCC55,
    MTEST_ERRCODE_CP           = 0xDEAD8855,
    MTEST_ERRCODE_UART         = 0xDEADAA55,
    MTEST_ERRCODE_NF           = 0xDEADFF55,
    MTEST_ERRCODE_BTHCI        = 0xDEADBB55,
    MTEST_ERRCODE_GPADC        = 0xDEADDD55,
    MTEST_ERRCODE_BBPLL_CALIB  = 0xDEADEE55,
    MTEST_ERRCODE_SPI          = 0xDEAD7755,
    MTEST_ERRCODE_PSRAM        = 0xDEAD6655,
    MTEST_ERRCODE_CODEC        = 0xDEAD9955,
    MTEST_ERRCODE_GRAPHIC      = 0xDEAD4455,
    MTEST_ERRCODE_SINGLE       = 0xDEAD3355,
    MTEST_ERRCODE_MULTI        = 0xDEAD3344,
    MTEST_ERRCODE_DMA          = 0xDEAD3322,
    MTEST_ERRCODE_WDT          = 0xDEAD2233,
    MTEST_ERRCODE_CAP_SENS     = 0xDEAD3311,
    MTEST_ERRCODE_SRAM         = 0xDEAD3300,
    MTEST_ERRCODE_AUDIO        = 0xDEAD3301,

    /*TODO: Add new error code here */
};

/* clock loop mode */
enum MEM_TEST_CLK_LOOP_MODE_T {
    MEM_TEST_CLK_LOOP_OSC_X4_X2 = 1,
    MEM_TEST_CLK_LOOP_OSC_X4_X2_X1 = 2,
    MEM_TEST_CLK_LOOP_OSC_X4_X2_X1_PLL208 = 3,
    MEM_TEST_CLK_LOOP_OSC_X4_X2_PLL208 = 4,
    MEM_TEST_CLK_LOOP_OSC_X4_PLL208 = 5,
    MEM_TEST_CLK_LOOP_OSC_X4_X2_PLL208_DSIPLL = 6,
};

#ifdef __cplusplus
}
#endif

#endif
