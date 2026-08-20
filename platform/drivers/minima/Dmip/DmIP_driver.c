/********************************************************************************
 *   @file   DmIP_driver.c
 *   @brief  Implementation of DMIP Driver.
 *   @author Mika Heikkinen, Risto Anttila
 ********************************************************************************
 * Copyright 2021(c) Minima processor.
 *
 * All rights reserved.
 *
 *
 *******************************************************************************/
#include "DmIP_defines.h"
#include "DmIP_driver.h"
#include "best1501_sens.h"
#include "minima_dvfs_interface.h"
#include "voltage_step_launch.h"
#include "hal_trace.h"

#ifndef NULL
    #define NULL ((void*)0)
#endif
static uint32_t sNumberOfTEIrqs = 0;
static uint32_t sNumberOfCritIrqs = 0;
static uint32_t sNumberOfIDLEIrqs = 0;
static uint32_t sNumberOfAllIrqs = 0;
uint32_t irqTime = 0;
uint32_t irqCycles = 0;

#define get_timer()   *((volatile uint32_t*)0xE0001004)               // Get value from CYCCNT register

static bool sAutomaticHWAdjustmentEnabled = false;
static DMIP_REG *DMIP_reg = NULL;
#define DMIP_REG_ADDR_CHK(_RET_) if(NULL == DMIP_reg) return (_RET_)
#define DMIP_REG_ADDR_CHK_VOID() if(NULL == DMIP_reg) return
#define VSL_CALL() do {VoltageStepLaunch();}while(0)

#define TEP0_IRQn TEP_IRQn
#define TEP1_IRQn TEP_IRQn
#define TEP2_IRQn TEP_IRQn

/* The following functions need to be implemented elsewhere.
 *
 */

void DmipSetHWAvsDecrementEnable(int on) __attribute__((weak));
int DmipGetHWAvsDecrementState() __attribute__((weak));

/*
 * included because of the weak implementation prints
 * */
#include <stdio.h>

void DmipSetHWAvsDecrementEnable(int on)
{
    my_printf("function %s called", __func__);
    (void) on;
}

int DmipGetHWAvsDecrementState_()
{
    my_printf("function %s called", __func__);
    return (0);
}

/* this is implemented in minima_dvfs.c
 *
 */
void DmipIrqNotify(DmipInterruptNotify_t driverIrqType) __attribute__((weak));
void DmipIrqNotify(DmipInterruptNotify_t driverIrqType)
{
    my_printf("function %s called", __func__);
    (void) driverIrqType;
}
/*
 * End of the "weak" functions.
 */

void DmIP_init(uintptr_t baseAddress)
{
    DMIP_CONFIG_U regVal;
    DMIP_reg = (DMIP_REG *) baseAddress;
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_TE_LIMIT = 0xFFFFFFFF;
    DMIP_reg->DMIP_CC_LIMIT = 0xFFFFFFFF;
    DMIP_reg->DMIP_IDLE_LIMIT = 0xFFFFFFFF;
    regVal.raw = 0x00000000;
    regVal.bf.MW_EXT = 1;
    regVal.bf.TB_ENABLE = 0;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
    regVal.bf.DMIP_ENABLE = 1;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
    NVIC_SetVector(TEP_IRQn, (uint32_t)minima_tep_interrupt_handler);
    VSL_CALL();
}

void DmIP_clear_TE_event()
{
    DMIP_CONFIG_U regVal;
    DMIP_REG_ADDR_CHK_VOID();
    regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
    regVal.bf.DMIP_TE_CNT_CLR = 1lu;
    regVal.bf.DMIP_TE_IRQ_CLR = 1lu;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
}

void DmIP_clear_idle_event()
{
    DMIP_CONFIG_U regVal;
    DMIP_REG_ADDR_CHK_VOID();;
    regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
    regVal.bf.DMIP_CC_CNT_CLR = 1lu;
    regVal.bf.DMIP_IDLE_CNT_CLR = 1lu;
    regVal.bf.DMIP_IDLE_IRQ_CLR = 1lu;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
}

void DmIP_mask_idle_irq()
{
    DMIP_CONFIG_U regVal;
    regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
    regVal.bf.DMIP_IDLE_IRQ_MASK = 1;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
}

void DmIP_unmask_idle_irq()
{
    DMIP_CONFIG_U regVal;
    regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
    regVal.bf.DMIP_IDLE_IRQ_MASK = 0;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
}

void DmIP_set_state(const bool enable)
{
    DMIP_REG_ADDR_CHK_VOID();
    if(true == enable)
    {
        DmIP_clear_idle_event();
        DmIP_clear_TE_event();
    }
    DMIP_reg->DMIP_CONFIG.bf.DMIP_ENABLE = (int) enable;
}

bool DmIP_get_state()
{
    DMIP_REG_ADDR_CHK(false);
    return ((1 == DMIP_reg->DMIP_CONFIG.bf.DMIP_ENABLE) ? true : false);
}

void DmIP_set_TE_limit(const uint32_t limitValue)
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_TE_LIMIT = limitValue;
}

void DmIP_set_CC_limit(const uint32_t limitValue)
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CC_LIMIT = limitValue;
}

void DmIP_set_IDLE_limit(const uint32_t limitValue)
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_IDLE_LIMIT = limitValue;
}

uint32_t DmIP_get_TE_count()
{
    DMIP_REG_ADDR_CHK(-1);
    return (DMIP_reg->DMIP_TE_CNT);
}

uint32_t DmIP_get_CC_count()
{
    DMIP_REG_ADDR_CHK(-1);
    return (DMIP_reg->DMIP_CC_CNT);
}

uint32_t DmIP_get_IDLE_count()
{
    DMIP_REG_ADDR_CHK(-1);
    return (DMIP_reg->DMIP_IDLE_CNT);
}

uint32_t DmIP_get_TE_limit()
{
    DMIP_REG_ADDR_CHK(-1);
    return (DMIP_reg->DMIP_TE_LIMIT);
}

uint32_t DmIP_get_CC_limit()
{
    DMIP_REG_ADDR_CHK(-1);
    return (DMIP_reg->DMIP_CC_LIMIT);
}

uint32_t DmIP_get_IDLE_limit()
{
    DMIP_REG_ADDR_CHK(-1);
    return (DMIP_reg->DMIP_IDLE_LIMIT);
}

void minima_TepInt0()
{
#ifdef ENABLE_MINIMA_DEBUG
    irqTime = get_timer();
#endif
    DmIP_clear_TE_event();
    DmipIrqNotify(DMIP_TBE_IRQ);
    CLEAR_PENDING_IRQ_IN_INTERRUPT_CONTROLLER(TEP0_IRQn);
#ifdef ENABLE_MINIMA_DEBUG
    sNumberOfTEIrqs++;
    irqTime = get_timer() - irqTime;
#endif
}

void minima_TepInt1()
{
#ifdef ENABLE_MINIMA_DEBUG
    irqTime = get_timer();
#endif
    DmIP_clear_TE_event();
    DmipIrqNotify(DMIP_TBE_CRIT_IRQ);
    CLEAR_PENDING_IRQ_IN_INTERRUPT_CONTROLLER(TEP1_IRQn);
#ifdef ENABLE_MINIMA_DEBUG
    sNumberOfCritIrqs++;
    irqTime = get_timer() - irqTime;
#endif
}

void minima_TepInt2()
{
#ifdef ENABLE_MINIMA_DEBUG
    irqTime = get_timer();
#endif
    DmIP_clear_idle_event();
    VSL_CALL();
    DmipIrqNotify(DMIP_IDLECC_IRQ);
    CLEAR_PENDING_IRQ_IN_INTERRUPT_CONTROLLER(TEP2_IRQn);
#ifdef ENABLE_MINIMA_DEBUG
    sNumberOfIDLEIrqs++;
    irqTime = get_timer() - irqTime;
#endif
}

void minima_tep_interrupt_handler()
{
    DMIP_CONFIG_U configReg;
#ifdef ENABLE_MINIMA_DEBUG
    uint32_t irqCyclesStart = get_timer();
#endif
    NVIC_DisableIRQ(TEP_IRQn);
    configReg.raw = DMIP_reg->DMIP_CONFIG.raw;
    if(configReg.bf.DMIP_TE_IRQ_RAW)
    {
        minima_TepInt0();
    }
    if(configReg.bf.TE_CRIT_IRQ_RAW)
    {
        minima_TepInt1();
    }
    if(configReg.bf.DMIP_IDLE_IRQ_RAW)
    {
        minima_TepInt2();
    }
#ifdef ENABLE_MINIMA_DEBUG
    sNumberOfAllIrqs++;
    irqCyclesStart = get_timer() - irqCyclesStart;
    irqCycles = irqCycles + irqCyclesStart;
#endif
    NVIC_EnableIRQ(TEP_IRQn);
}

void DmIP_Enable_TE_Irq()
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CONFIG.bf.DMIP_TE_IRQ_MASK = 0;
}

void DmIP_Disable_TE_Irq()
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CONFIG.bf.DMIP_TE_IRQ_MASK = 1;
}

bool DmIP_Is_TE_Irq_Enabled()
{
    DMIP_REG_ADDR_CHK(false);
    return (0 == DMIP_reg->DMIP_CONFIG.bf.DMIP_TE_IRQ_MASK ? true : false);
}

bool DmIP_Is_Critical_Irq_Enabled()
{
    /* critical is always enabled when TE Irq is enabled */
    return (DmIP_Is_TE_Irq_Enabled());
}

bool DmIP_Is_Idle_Irq_Enabled()
{
    DMIP_REG_ADDR_CHK(false);
    return (0 == DMIP_reg->DMIP_CONFIG.bf.DMIP_IDLE_IRQ_MASK ? true : false);
}

void DmIP_Enable_Idle_Irq()
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CONFIG.bf.DMIP_IDLE_IRQ_MASK = 0;
}

void DmIP_Disable_Idle_Irq()
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CONFIG.bf.DMIP_IDLE_IRQ_MASK = 1;
}

void DMIP_EnableAutomaticHWAdjustment()
{
    sAutomaticHWAdjustmentEnabled = true;
    DmipSetHWAvsDecrementEnable(1);
}

void DMIP_DisableAutomaticHWAdjustment()
{
    DmipSetHWAvsDecrementEnable(0);
    sAutomaticHWAdjustmentEnabled = false;
}

void DmIP_clear_TE_count(void)
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CONFIG.bf.DMIP_TE_CNT_CLR = 1;
}

void DmIP_clear_CC_count(void)
{
    DMIP_reg->DMIP_CONFIG.bf.DMIP_CC_CNT_CLR = 1;
}

void DmIP_clear_IDLE_count(void)
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CONFIG.bf.DMIP_IDLE_CNT_CLR = 1;
}

int DmIP_set_time_borrow_enable(bool enable)
{
    int retValue = 0;
    DMIP_CONFIG_U regVal;
    MINIMA_DISABLE_INTERRUPTS();
    regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
    regVal.bf.TB_ENABLE = true == enable ? 1 : 0;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
    MINIMA_ENABLE_INTERRUPTS();
    return (retValue);
}

bool DmIP_is_time_borrow_enabled(void)
{
    bool retVal = (1 == DMIP_reg->DMIP_CONFIG.bf.TB_ENABLE ? 1 : 0);
    return (retVal);
}

int DmIP_set_monitoring_window_extension_enabled(bool enable)
{
    int retValue = 0;
    DMIP_CONFIG_U regVal;
    DMIP_REG_ADDR_CHK(-1);
    MINIMA_DISABLE_INTERRUPTS();
    regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
    regVal.bf.MW_EXT = true == enable ? 1 : 0;
    DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
    MINIMA_ENABLE_INTERRUPTS();
    return (retValue);
}

bool DmIP_is_monitoring_window_extension_enabled(void)
{
    DMIP_REG_ADDR_CHK(false);
    bool retVal = (1 == DMIP_reg->DMIP_CONFIG.bf.MW_EXT ? 1 : 0);
    return (retVal);
}

int DmIP_set_duty_cycle_extender_width_in_reg_end_point(uint32_t windowSize)
{
    int retValue = -1;
    DMIP_REG_ADDR_CHK(-1);
    if(DMIP_WINDOW_SIZE_MAX >= windowSize)
    {
        DMIP_CONFIG_U regVal;
        MINIMA_DISABLE_INTERRUPTS();
        regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
        regVal.bf.CFG_DCEXT_IR_SEL = windowSize;
        DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
        MINIMA_ENABLE_INTERRUPTS();
        retValue = 0;
    }
    return (retValue);
}

uint32_t DmIP_get_duty_cycle_extender_width_in_reg_end_point(void)
{
    uint32_t windowSize;
    DMIP_REG_ADDR_CHK(-1);
    windowSize = DMIP_reg->DMIP_CONFIG.bf.CFG_DCEXT_IR_SEL;
    return (windowSize);
}

int DmIP_set_duty_cycle_extender_width_reg_reg_end_point(uint32_t windowSize)
{
    int retValue = -1;
    DMIP_REG_ADDR_CHK(-1);
    if(DMIP_WINDOW_SIZE_MAX >= windowSize)
    {
        DMIP_CONFIG_U regVal;
        MINIMA_DISABLE_INTERRUPTS();
        regVal.raw = DMIP_reg->DMIP_CONFIG.raw;
        regVal.bf.CFG_DCEXT_RR_SEL = windowSize;
        DMIP_reg->DMIP_CONFIG.raw = regVal.raw;
        MINIMA_ENABLE_INTERRUPTS();
        retValue = 0;
    }
    return (retValue);
}

uint32_t DmIP_get_duty_cycle_extender_width_reg_reg_end_point(void)
{
    uint32_t windowSize;
    DMIP_REG_ADDR_CHK(-1);
    windowSize = DMIP_reg->DMIP_CONFIG.bf.CFG_DCEXT_RR_SEL;
    return (windowSize);
}

//#ifdef ENABLE_MINIMA_DEBUG
uint32_t DmIP_get_TE_irq_count()
{
    return (sNumberOfTEIrqs);
}

uint32_t DmIP_get_CRIT_irq_count()
{
    return (sNumberOfCritIrqs);
}

uint32_t DmIP_get_IDLE_irq_count()
{
    return (sNumberOfIDLEIrqs);
}

uint32_t DmIP_get_combined_irq_count()
{
    return(sNumberOfAllIrqs);
}

void DmIP_reset_TE_irq_count()
{
    sNumberOfTEIrqs = 0;
}

void DmIP_reset_CRIT_irq_count()
{
    sNumberOfCritIrqs = 0;
}

void DmIP_reset_IDLE_irq_count()
{
    sNumberOfIDLEIrqs = 0;
}

void DmIP_set_config(uint32_t value)
{
    DMIP_REG_ADDR_CHK_VOID();
    DMIP_reg->DMIP_CONFIG.raw = value;
}

uint32_t DmIP_get_config(void)
{
    DMIP_REG_ADDR_CHK(-1);
    return(DMIP_reg->DMIP_CONFIG.raw);
}

//#endif //#ifdef ENABLE_MINIMA_DEBUG
