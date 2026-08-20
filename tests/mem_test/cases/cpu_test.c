/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "mem_test.h"

inline int smmul (const int a, const int b)
{
    uint32_t result ;
    __asm__ ("smmul %0, %1, %2"
            : "=r" (result)
            : "r" (a), "r" (b)) ;
    return result ;
}

inline int64_t smull ( int a,  int b)
{
  union llreg_u{
    uint32_t w32[2];
    int64_t w64;
  } llr;

    __asm__ ("smull %0, %1, %2, %3"
            :  "=r" (llr.w32[0]), "=r" (llr.w32[1])
            : "r" (a), "r" (b)) ;
    return llr.w64 ;
}

inline int64_t smullx ( int a,  int b)
{
    int sa = a<0, sb = b<0;

    uint32_t ua = sa? -a : a;
    uint32_t ub = sb? -b : b;
    uint64_t acc = 0;
    for (int i=0; i<32; i++) {
        acc += (ua & (1 << i))? (uint64_t)ub << i: 0;
    }

    return ((sa ^ sb)? -acc: acc);
}

inline int smmulx (const int a, const int b)
{
    return smullx(a,b) >> 32;
}

#if 0
int test_smmul_1(void)
{
    int error = 0;
    uint32_t i, j;
    uint32_t x,y;

    TRACE(1,"%s", __func__);
    for(i=0; i<32; i++) {
        for(j=0; j<32; j++) {
            int a = 1<<i;
            int b = 1<<j;
            if ((x = smmulx(a,b)) != (y = smmul(a, b))) {
                TRACE(4,"1<<%d (*>>32) 1<<%d = 0x%08x/0x%08x\n", i,j, y, x);
                error = 1;
                return error;
            }
        }
    }
    return 0;
}
#endif

int test_smmul_2(void)
{
    int error = 0;
    uint32_t i, j;
    int64_t x,y;

    TRACE(1,"%s", __func__);
    for(i=0; i<32; i++) {
        for(j=0; j<32; j++) {
            int a = (uint32_t)0xaaaaaaaa>>i;
            int b = (uint32_t)0xaaaaaaaa>>j;
            if ((x = smullx(a,b)) != (y = smull(a, b))) {
                TRACE(4,"1<<%d (*>>32) 1<<%d (high 32bit) = 0x%x/0x%x\n", i,j, (uint32_t)(y>>32), (uint32_t)(x>>32));
                TRACE(4,"1<<%d (*>>32) 1<<%d (low 32bit) = 0x%x/0x%x\n", i,j, (uint32_t)(y&0xffffffff), (uint32_t)(x&0xffffffff));
                error = 1;
                return error;
            }
        }
    }
    return 0;
}

#ifdef CPU_MP_TEST
int cpu_max_pwr_test(void *arguments)
{
    int err = 0;
    uint32_t cpuid = get_cpu_id();
    uint32_t i;
    uint32_t times;

    times = (uint32_t)arguments;
    TRACE(0, "[%s]: times=%d", __func__, times);

    if (cpuid == 0) {
        for (i = 0; i < times; i++) {
            err = cpu_m55_max_pwr_test();
            if (err) {
                break;
            }
            TRACE(2, "[%s]: round [%d/%d]", __func__, i, times);
        }
    } else {
        for (i = 0; i < times; i++) {
            err = cpu_m33_max_pwr_test();
            if (err) {
                break;
            }
            TRACE(2, "[%s]: round [%d/%d]", __func__, i, times);
        }
    }
    return err;
}

MTEST_CASE_DEF(cpu_mp_test_inst,
    "CPU_MAX_PWR_TEST",
    MTEST_MODULE_CPU,
    MTEST_CASE_CPU_MAX_PWR,
    MTEST_ERRCODE_CPU,
    cpu_max_pwr_test,
    NULL,
    5);
#endif

int cpu_test(void *arguments)
{
#define TRY_TIMES 2
    int err = 0, i;

    TRACE(1, "%s: start", __func__);

    for (i = 0; i < TRY_TIMES; i++) {
        TRACE(2,"seq=%d", i);
        err = test_smmul_2();
        if (err) {
            break;
        }
    }
    return err;
}

MTEST_CASE_DEF(cpu_test_inst,
    "CPU_TEST",
    MTEST_MODULE_CPU,
    MTEST_CASE_CPU,
    MTEST_ERRCODE_CPU,
    cpu_test,
    NULL,
    NULL);

