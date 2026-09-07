/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "hal_trace.h"
#include "hal_timer.h"

#include "NatureDSP_Signal_vector.h"

static void test_vec_add16x16(void)
{
    int16_t x[7];
    int16_t y[7];
    int16_t z[7] = {0};

    for (int i = 0; i < 7; i++) {
        x[i] = 16380 + i;
        y[i] = 16380 + i;
    }

    vec_add16x16(z, x, y, 7);

    TRACE(3, "[%s] result:", __func__);
    for (int i = 0; i < 7; i++) {
        TRACE(3, "z[%d] = %d\n", i, z[i]);
    }
}

static void test_vec_max16x16(void)
{
    int16_t x[7];

    for (int i = 0; i < 7; i++) {
        x[i] = i + 200;
    }

    int16_t max_out = vec_max16x16(x, 7);

    TRACE(3, "[%s] result: %d", __func__, max_out);
}

static void test_vec_power16x16(void)
{
    int16_t x[7];

    for (int i = 0; i < 7; i++) {
        x[i] = i + 200;
    }

    int64_t pow_sum = vec_power16x16(x, 0, 7);

    TRACE(3, "[%s] result: %d", __func__, (int)pow_sum);
}

void test_hifi_dsplib(void)
{
    TRACE(3, "===== %s START =====", __func__);
    test_vec_add16x16();
    test_vec_max16x16();
    test_vec_power16x16();
    TRACE(3, "===== %s END =====", __func__);
}
