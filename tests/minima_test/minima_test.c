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
 *  2021-01-26     tanwenchen    New document.
 *  2021-02-19     tanwenchen    Some functions moved to other files
 *  2021-03-04     tanwenchen    Optimized the code and added other 3 frequency tests
 ****************************************************************************/
#if defined(CHIP_SUBSYS_SENS) && defined(MINIMA_TEST)
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include CHIP_SPECIFIC_HDR(plat_addr_map)
#include "minima_avs.h"
#include "minima_dvfs_interface.h"
#include "DmIP_driver.h"
#include "initClockTop.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "minima_test.h"

#define ENABLE_SWITCH_OPS

uint32_t testGetFreq(void)
{
    enum HAL_CMU_FREQ_T freq = hal_sysfreq_get();

    uint32_t freqValue;
    switch (freq) {
        case HAL_CMU_FREQ_32K:
            freqValue = 32;
            break;
        case HAL_CMU_FREQ_6P5M:
            freqValue = 6000;
            break;
        case HAL_CMU_FREQ_13M:
            freqValue = 12000;
            break;
        case HAL_CMU_FREQ_26M:
            freqValue = 24000;
            break;
        case HAL_CMU_FREQ_52M:
            freqValue = 48000;
            break;
        case HAL_CMU_FREQ_78M:
            freqValue = 72000;
            break;
        case HAL_CMU_FREQ_104M:
            freqValue = 96000;
            break;
        case HAL_CMU_FREQ_208M:
            freqValue = 192000;
            break;
        default:
            freqValue = -1;
    }
    return (freqValue);
}

typedef struct demoData_t {
    uint32_t freq;
    uint32_t voltage;
    uint32_t outputVoltage;
    uint32_t teIrqs;
    uint32_t critIrqs;
    uint32_t idleIrqs;
    uint32_t op;
}demoData_t;

void minima_test(void)
{
    demoData_t demoData;
#ifdef ENABLE_SWITCH_OPS
    uint32_t new_time=0;//ticks
    uint32_t last_time=0;//ticks
    uint32_t delta_time_s=0;//s
    uint32_t current_op=0;
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_6P5M);//set to idle freq
    initAvs();
    initDvfs();

    config_Clocktop(MINIMA_BYPASS,MINIMA_180DEG,MINIMA_FCLK_ENABLE);
    TRACE(1,"CPU freq: %uM", hal_sys_timer_calc_cpu_freq(5, 0) / 1000000);

#ifdef ENABLE_SWITCH_OPS
    last_time = hal_sys_timer_get();
#endif
    while(1)
    {
#ifdef ENABLE_SWITCH_OPS
        new_time = hal_sys_timer_get();
        if(TICKS_TO_MS(new_time - last_time) >= 500) {  //500ms
            last_time=new_time;
            delta_time_s++;
        }

        if(delta_time_s == 10*2) {
            TRACE(0,"------------clk6p5m");
            current_op = getCurrentOp();
            setCurrentOp(clk6p5m);
            releaseOp(current_op);
            clearIrqCounts();
        }
        else if(delta_time_s == 20*2) {
            TRACE(0,"------------clk13m");
            current_op = getCurrentOp();
            setCurrentOp(clk13m);
            releaseOp(current_op);
            clearIrqCounts();
        }
        else if(delta_time_s == 30*2) {
            TRACE(0,"------------clk26m");
            current_op = getCurrentOp();
            setCurrentOp(clk26m);
            releaseOp(current_op);
            clearIrqCounts();
        }
        else if(delta_time_s == 40*2) {
            TRACE(0,"------------clk52m");
            current_op = getCurrentOp();
            setCurrentOp(clk52m);
            releaseOp(current_op);
            clearIrqCounts();
        }
        else if(delta_time_s == 50*2) {
            TRACE(0,"------------clk78m");
            current_op = getCurrentOp();
            setCurrentOp(clk78m);
            releaseOp(current_op);
            clearIrqCounts();
        }
        else if(delta_time_s == 60*2) {
            TRACE(0,"------------clk104m");
            current_op = getCurrentOp();
            setCurrentOp(clk104m);
            releaseOp(current_op);
            clearIrqCounts();
        }
        else if(delta_time_s >= 70*2) {
            TRACE(0,"------------IDLE");
            current_op = getCurrentOp();
            delta_time_s = 0;
            setCurrentOp(IDLE);
            releaseOp(current_op);
            clearIrqCounts();
        }
#endif
        demoData.idleIrqs = DmIP_get_IDLE_irq_count();
        demoData.teIrqs = DmIP_get_TE_irq_count();
        demoData.critIrqs =  DmIP_get_CRIT_irq_count();
        demoData.freq = testGetFreq();
        demoData.voltage = minimaAvsGetSWVoltage();
        demoData.outputVoltage = minimaAvsGetVoltageOutputToLdo();
        demoData.op = getCurrentOp();
        TRACE(TR_ATTR_NO_LF,"Freq = %d SW_voltage = %d output_voltage = %d TE_irqs = %d Crit_irqs = %d Idle_irqs = %d ",
              demoData.freq, demoData.voltage, demoData.outputVoltage, demoData.teIrqs, demoData.critIrqs, demoData.idleIrqs);
        TRACE(TR_ATTR_NO_TS|TR_ATTR_NO_ID,"op = %d", demoData.op);
        hal_sys_timer_delay(MS_TO_TICKS(500));
    }
}
#endif

