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
#ifdef CRYPTO_TEST

#include <string.h>
#include "crypto_drv.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_location.h"
#ifdef RTOS
    #include "cmsis_os.h"
#endif

#ifdef DEFAULT_BSS_IN_PSRAM
    #define HEAP_BUF_LOC        SYNC_FLAGS_PSRAM_LOC
#else
    #define HEAP_BUF_LOC        SYNC_FLAGS_LOC
#endif

#if 1
    #define PRINT(s, ...)       TRACE(0, s, ##__VA_ARGS__)
#else
    #define PRINT(s, ...)       TRACE_DUMMY(0, s, ##__VA_ARGS__)
#endif

#define BUF_SIZE (8 * 1024)
HEAP_BUF_LOC static uint8_t __attribute__((aligned(32))) alloc_buf[BUF_SIZE];

extern int aes_example_entry(void);
extern int hash_example_entry(void);
extern int trng_example_entry(void);
extern int ccm_example_entry(void);
extern int gcm_example_entry(void);

void crypto_test(void)
{
    int ret;
    struct crypto_driver_cfg_t cfg;

    PRINT("------ Enter %s ------", __func__);
    PRINT("CPU freq: %u", hal_sys_timer_calc_cpu_freq(5, 0));
    PRINT("  ");

    memset(&cfg, 0, sizeof(cfg));
    cfg.heap_len = BUF_SIZE;
    cfg.heap_addr = (uintptr_t)alloc_buf;
    ret = crypto_driver_init(&cfg);
    if (ret < 0) {
        PRINT("crypto init fail");
        return;
    }

    PRINT("  ");
    PRINT("===========aes test start===========");
    aes_example_entry();
    PRINT("============aes test end============");

    PRINT("  ");
    PRINT("===========hash test start===========");
    hash_example_entry();
    PRINT("============hash test end============");

    PRINT("  ");
    PRINT("===========trng test start===========");
    trng_example_entry();
    PRINT("============trng test end============");

    PRINT("  ");
    PRINT("===========ccm test start===========");
    ccm_example_entry();
    PRINT("============ccm test end============");

    PRINT("  ");
    PRINT("===========gcm test start===========");
    gcm_example_entry();
    PRINT("============gcm test end============");

    crypto_driver_deinit();
    PRINT("------ Exit %s -------", __func__);
}

#endif
