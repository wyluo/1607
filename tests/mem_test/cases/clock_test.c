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
#ifdef CLOCK_TEST
#include <string.h>
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_sysfreq.h"
#include "bt_drv.h"
#include "mem_test.h"

#define LOOP_TIME           30

typedef struct {
    bool zero;
    uint16_t want_cal_val;
} pll_cal_t;

static pll_cal_t bb_cal_val[16];
static uint8_t index_min = 0xFF;
static uint8_t index_max = 0;
static uint8_t want_index = 0;
static uint8_t first_index_min = 0;

static void btdrv_bbpll_init_test(void)
{
    uint16_t val;

    TRACE(0,"%s: start", __func__);

    btdrv_read_rf_reg(0x38F, &val);
    val = val | 0x8000;
    btdrv_write_rf_reg(0x38F, val);

    btdrv_write_rf_reg(0x38F, 0x0066);
    btdrv_write_rf_reg(0x2a8, 0x0490);

    //btdrv_write_rf_reg(0x2b4, 0x1000);
    btdrv_write_rf_reg(0x2b4, 0x2000);
    btdrv_write_rf_reg(0x2b0, 0x9908);//ba08

    btdrv_write_rf_reg(0x2b1, 0x8777);//aa77
    btdrv_write_rf_reg(0x2a9, 0x3000);//0x2800
    btdrv_write_rf_reg(0x2a7, 0x0191);//0x01a1

    TRACE(0,"%s: done", __func__);
}

static bool pll_clock_calib(void)
{
    uint16_t val = 0x0;
    uint16_t cal_val = 0x0;
    uint8_t bit0_val = 0;
    uint8_t zero_count = 0;
    uint16_t want_cal_val = 0;
    uint16_t last_zero_count = LOOP_TIME;
    uint16_t reg_3a2_val = 0;
    bool success = false;

    TRACE(0,"%s: start", __func__);

    btdrv_read_rf_reg(0x2a8, &val);

    for(cal_val = 0;cal_val <= 0xF;cal_val++)
    {
        val = val & 0xFFF0;

        val = val|(0x000F & cal_val);

        btdrv_write_rf_reg(0x2a8, val);

        hal_sys_timer_delay(US_TO_TICKS(20));
        zero_count = 0;
        bit0_val = 0;

        for(int i=0;i<LOOP_TIME;i++)
        {
            hal_sys_timer_delay(US_TO_TICKS(1));
            btdrv_read_rf_reg(0x3A2, &reg_3a2_val);
            bit0_val = reg_3a2_val & 0x01;
            if(bit0_val == 0)
            {
                zero_count +=1;
            }
        }
        TRACE(1,"zero_count %d",zero_count);

        if(zero_count == 0)
        {
            bb_cal_val[cal_val].zero = true;
        }
        else
        {
            bb_cal_val[cal_val].zero = false;
        }

        bb_cal_val[cal_val].want_cal_val = cal_val;

        if(zero_count < last_zero_count)
        {
            last_zero_count = zero_count;
            want_cal_val = cal_val;
        }
    }

    for(uint8_t i=0; i<=0xF;i++)
    {
        if(bb_cal_val[i].zero == true)
        {

            if(index_min == 0xFF)
            {
                first_index_min = i;
            }

            index_min = i;

            for(uint8_t j=i+1;j<=0xF;j++)
            {
                if(bb_cal_val[j].zero == false)
                {
                    index_max = j - 1;

                    if((index_max - index_min) > 2)
                    {
                        want_index = (index_max + index_min)/2;
                    }
                    else
                    {
                        want_index = index_min;
                    }
                    break;
                }

            }

            if(want_index > index_min)
            {
                TRACE(3,"want_index %d index_max %d index_min %d",want_index,index_max,index_min);

                break;
            }

        }
    }

    if (index_min == 0xFF)
    {
        TRACE(1, "BBPLL CALIB FAILURE ###");
        success = false;
        goto _exit;
    }
    if(index_min == want_index)
    {
        want_index = first_index_min;
    }
    want_cal_val = bb_cal_val[want_index].want_cal_val;
    val = val & 0xFFF0;
    val = val|(0xF & want_cal_val);
    btdrv_write_rf_reg(0x2a8, val);
    TRACE(1,"write RF reg[0x2a8]=0x%x, index=%d", val, want_index);
    TRACE(1, "BBPLL CALIB SUCCESS !!!");
    success = true;

_exit:
    return success;
}

int  hal_cmu_audio_select_pll(enum HAL_CMU_PLL_T pll);

static volatile bool calib_done = false;

int bbpll_calib_test(void *arguments)
{
    bool success = false;

    if (calib_done) {
        return;
    }
    TRACE(0, "%s", __func__);

    btdrv_bbpll_init_test();

    hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_AUD);
    hal_cmu_audio_select_pll(HAL_CMU_PLL_BB);

    success = pll_clock_calib();
    if (!success) {
        TRACE(2,"%s: test fail ###, want_index=%d, index_min=%d", __func__, want_index, index_min);
    }
    calib_done = true;
    err = (success == true) ? 0 : 1;
    return err;
}

MTEST_CASE_DEF(bbpll_calib_test_inst,
    "BBPLL_CALIB_TEST",
    MTEST_MODULE_BBPLL_CALIB,
    MTEST_CASE_BBPLL_CALIB,
    MTEST_ERRCODE_BBPLL_CALIB,
    bbpll_calib_test,
    NULL,
    NULL);


#endif
