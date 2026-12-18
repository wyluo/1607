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
#include "crypto_drv.h"
#include "hal_trace.h"
#include "hexdump.h"

#if 1
    #define PRINT(s, ...)       TRACE(0, s, ##__VA_ARGS__)
#else
    #define PRINT(s, ...)       TRACE_DUMMY(0, s, ##__VA_ARGS__)
#endif

int trng_example_entry(void)
{
    int ret;
    uint8_t buf[128] = {0};

    PRINT("TRNG read example...");
    ret = crypto_trng_read(buf, sizeof(buf));

    if (ret != 0) {
        PRINT("crypto_trng_read FAILED(0x%X)", ret);
    } else {
        PRINT("crypto_trng_read SUCCESS");
        dump_buffer(buf, sizeof(buf));
    }
    return ret;
}
