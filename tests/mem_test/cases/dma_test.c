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
#include "hal_timer.h"
#include "mem_test.h"

int mem_test_entry_dma(uint32_t times, bool start);

int dma_test(void *arguments)
{
    int err = 0;
    uint32_t time;

    TRACE(1, "%s: start", __func__);

    time = flash_hal_sys_timer_get();
    err = mem_test_entry_dma(1, true);
    TRACE(1,"cost %5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));

	return err;
}

MTEST_CASE_DEF(dma_test_inst,
    "DMA_TEST",
    MTEST_MODULE_DMA,
    MTEST_CASE_DMA_XFER,
    MTEST_ERRCODE_DMA,
    dma_test,
    NULL,
    NULL);

