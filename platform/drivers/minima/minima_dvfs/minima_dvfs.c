/********************************************************************************
 *   @file   minima_dvfs.c
 *   @brief  Implementation of minima dvfs SW.
 *   @author Risto Anttila
 ********************************************************************************
 * Copyright 2021(c) Minima Processor Inc.
 *
 * All rights reserved.
 *
 *
 *******************************************************************************/
#include <stdbool.h>
#include <stdint.h>
#include "DmIP_driver.h"
#include "minima_dvfs_interface.h"
#include "voltage_step_launch.h"
#include "hal_trace.h"

/** This is for the interrupt disable/enable block.
 **/
volatile uint32_t minimaInterruptDisableCount = 0;

typedef struct MinimaDvfsState_t
{
    bool dvfsInitialized;
    bool dvfsEnabled;
    bool automaticVoltageAdjEnabled;
    MinimaDvfsOPId_t activeOperationPoint;
    MinimaDvfsOPId_t taskOP;
} MinimaDvfsState_t;

#undef START_DVFS_OPERATING_POINTS
#undef ADD_DVFS_OPERATING_POINT
#undef END_DVFS_OPERATING_POINTS
#undef DVFS_MAX_NUMBER_OF_TASKS

#ifdef DVFS_USE_TASK_IRQ_REACTION
    static MinimaDVFSTaskId_t sDvfsTaskId = (MinimaDVFSTaskId_t) 0;
#endif

static bool sLowEnergyReached = false;
static MinimaDvfsState_t sMinimaDvfsState = { false, false, false, IDLE, IDLE };

/* Definitions to be used when the minima_dvfs_conf.h is read for the 2nd time
 * This will create the profile/operation point data
 * */

#define START_DVFS_OPERATING_POINTS static MinimaDvfsFreqVoltageOP_t minimaDVFSOPs[] = {
#define ADD_DVFS_OPERATING_POINT(_OPERATION_POINT_NAME_, _FREQ_, _VOLTAGE_,_VOLTAGE_MIN_) \
    { _FREQ_, _VOLTAGE_, _VOLTAGE_MIN_, 0 },

#define END_DVFS_OPERATING_POINTS \
    };

/* include minima_dvfs_conf.h- This is the 2nd include for that file.
 * This is done on purpose. This time creates the OP table.
 * */
#include "minima_dvfs_conf.h"

#define DVFS_NUMBER_OF_OPS (sizeof(minimaDVFSOPs) / sizeof(minimaDVFSOPs[0]))

typedef struct MinimaDvfsTaskIdOP_t
{
    MinimaDvfsOPId_t operatingPoint;
    MinimaDVFSTaskId_t taskId;
} MinimaDvfsTaskIdOP_t;


int DvfsVoltageControl(MinimaDvfsAdjDirection_t direction) __attribute__((weak));
int DvfsFreqSetting(uint32_t freqToSet) __attribute__((weak));
int DvfsVoltageSetting(uint32_t voltageToSet) __attribute__((weak));
uint32_t DvfsVoltageGet() __attribute__((weak));

int DvfsVoltageSetLowLimit(uint32_t voltageToSet) __attribute__((weak));

uint32_t DvfsVoltageGetLowLimit() __attribute__((weak));

int DvfsSetVoltageControlMode(MinimaDvfsLdoControlMode_t newMode)__attribute__((weak));

MinimaDvfsLdoControlMode_t DvfsGetVoltageControlMode() __attribute__((weak));

int DvfsDisableAVS() __attribute__((weak));
int DvfsEnableAVS() __attribute__((weak));

/*
 * Dummy functions to be replaced by application
 * Start.
 */
#include <stdio.h>
int DvfsVoltageControl(MinimaDvfsAdjDirection_t direction)
{
    my_printf("function %s called direction %s", __func__, DVFS_ADJ_UP == direction ? "up" : "down");
    (void) direction;
    return (-1);
}

int DvfsFreqSetting(uint32_t freqToSet)
{
    my_printf("function %s called freq %d", __func__, freqToSet);
    (void) freqToSet;
    return (-1);
}

int DvfsVoltageSetting(uint32_t voltageToSet)
{
    my_printf("function %s called voltage %d", __func__, voltageToSet);
    (void) voltageToSet;
    return (-1);
}

uint32_t DvfsVoltageGet()
{
    my_printf("function %s called", __func__);
    return (-1);
}

int DvfsVoltageSetLowLimit(uint32_t voltageToSet)
{
    my_printf("function %s called voltage %d", __func__, voltageToSet);
    (void) voltageToSet;
    return (-1);
}

uint32_t DvfsVoltageGetLowLimit()
{
    my_printf("function %s called", __func__);
    return (-1);
}

int DvfsSetVoltageControlMode(MinimaDvfsLdoControlMode_t newMode)
{
    my_printf("function %s called with mode%d", __func__, (uint32_t) newMode);
    (void) newMode;
    return (-1);
}

MinimaDvfsLdoControlMode_t DvfsGetVoltageControlMode()
{
    return (ldoSWControl);
}

int DvfsDisableAVS()
{
    my_printf("function %s called", __func__);
    return (-1);
}
int DvfsEnableAVS()
{
    my_printf("function %s called", __func__);
    return (-1);
}

/*
 * Dummy functions to be replaced by application
 * End.
 */

static MinimaDvfsOPId_t outGoingOperationPoint = DVFS_ILLEGAL_OP;

#ifndef DVFS_MAX_NUMBER_OF_TASKS
    #error "DVFS_MAX_NUMBER_OF_TASKS not defined in minima_dvfs_conf.h"
#endif

static MinimaDvfsTaskIdOP_t minimaDvfsTaskIdOP[DVFS_MAX_NUMBER_OF_TASKS];

static void setNewOpToHW(MinimaDvfsAdjDirection_t direction);

#ifdef DVFS_USE_TASK_IRQ_REACTION
    #if (DVFS_USED_OS == DVFS_FREERTOS_USED)
        static void sMinimaDvfsTask(void *p);
    #elif (DVFS_USED_OS == DVFS_CMSIS_OS_USED)
        static void sMinimaDvfsTask(void *p);
    #elif  (DVFS_USED_OS == DVFS_RTX_OS_USED)
        static __task void sMinimaDvfsTask(void);
    #endif
#endif

static void minimaAdjustLimitsLowEnergyNotReached(void);

static MinimaDvfsOPId_t sGetOPOfTask(MinimaDVFSTaskId_t taskId)
{
    MinimaDvfsOPId_t retVal = DVFS_ILLEGAL_OP;
    int i;
    for(i = 0; i < DVFS_MAX_NUMBER_OF_TASKS; i++)
    {
        if(minimaDvfsTaskIdOP[i].taskId == taskId)
        {
            retVal = (MinimaDvfsOPId_t) minimaDvfsTaskIdOP[i].operatingPoint;
            break;
        }
    }
    return (retVal);
}

static int sIsTaskAlreadyEntered(MinimaDVFSTaskId_t taskId)
{
    int retVal = -1;
    int i;
    for(i = 0; i < DVFS_MAX_NUMBER_OF_TASKS; i++)
    {
        if(minimaDvfsTaskIdOP[i].taskId == taskId)
        {
            retVal = i;
            break;
        }
    }
    return (retVal);
}

static int sGetFreeSlot(void)
{
    int retVal = -1;
    int i;
    for(i = 0; i < DVFS_MAX_NUMBER_OF_TASKS; i++)
    {
        if(minimaDvfsTaskIdOP[i].taskId == (MinimaDVFSTaskId_t) NULL)
        {
            retVal = i;
            break;
        }
    }
    return (retVal);
}

void setDvfsIdleFreq(uint32_t mhz)
{
    minimaDVFSOPs[(int)IDLE].freq = mhz;
    my_printf("%s:mhz=%d", __func__, mhz);
}

MinimaDvfsFreqVoltageOP_t *getDvfsVoltageOP(uint32_t idx)
{
    if (idx <= (int)DVFS_LAST_OP) {
        return &minimaDVFSOPs[idx];
    }
    return NULL;
}

uint32_t getDvfsVoltageOPNum(void)
{
    return DVFS_LAST_OP+1;
}

static MinimaDvfsOPId_t sGetHighestOPWithReq()
{
    MinimaDvfsOPId_t retVal = DVFS_ILLEGAL_OP;
    int index = (int) DVFS_LAST_OP;
    while(index >= (int) IDLE)
    {
        if(0 != minimaDVFSOPs[index].reqCount)
        {
            retVal = (MinimaDvfsOPId_t) index;
            break;
        }
        index--;
    }
    return (retVal);
}

static MinimaDvfsResult_t sSetOPOfTask(MinimaDvfsOPId_t newOP,MinimaDVFSTaskId_t taskId, int index)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    minimaDvfsTaskIdOP[index].operatingPoint = newOP;
    minimaDvfsTaskIdOP[index].taskId = taskId;
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsInit(uintptr_t minimaDvfsAddr)
{
    uint32_t i;
    MinimaDvfsResult_t retVal = DVFS_OK;
    if(true == sMinimaDvfsState.dvfsInitialized)
    {
        /* already dvfsInitialized -> nothing to be done
         * */
        return (retVal);
    }
    if(0 != IDLE)
    {
        /* IDLE task must be presented as 1st */
        return (DVFS_INCOMPATIBLE_SETTINGS);
    }
    sMinimaDvfsState.dvfsInitialized = true;
    sMinimaDvfsState.taskOP = IDLE;
    /* Work as if IDLE is always active
     * */
    minimaDVFSOPs[(int) IDLE].reqCount = 0xffff0000;
    if((uintptr_t) NULL == minimaDvfsAddr)
    {
        retVal = DVFS_INCOMPATIBLE_SETTINGS;
    }
    else
    {
        DmIP_init(minimaDvfsAddr);
        DmIP_set_state(true);
    }
    for(i = 0; i < DVFS_MAX_NUMBER_OF_TASKS; i++)
    {
        minimaDvfsTaskIdOP[i].operatingPoint = IDLE;
        minimaDvfsTaskIdOP[i].taskId = (MinimaDVFSTaskId_t) NULL;
    }
#ifdef DVFS_USE_TASK_IRQ_REACTION
#if (DVFS_USED_OS == DVFS_FREERTOS_USED)
    /* task is used and the used RTOS is FreeRTOS -> create task
     * */
    xTaskCreate(sMinimaDvfsTask, "Dvfs Task", 1 * 1024, NULL, 8, &sDvfsTaskId);
#elif (DVFS_USED_OS == DVFS_CMSIS_OS_USED)
    /* task is used and the used RTOS is CMSIS Os -> create task and message queue
     * */
    {
        osThreadAttr_t threadArg = { 0 };
        threadArg.priority = osPriorityHigh; //priority;
        threadArg.name = "Dvfs Task";
        sDvfsTaskId = osThreadNew(sMinimaDvfsTask, NULL, &threadArg);
    }
#elif (DVFS_USED_OS == DVFS_RTX_OS_USED)
    /* task is used and the used RTOS is RTX -> create task
     * */
    sDvfsTaskId = os_tsk_create(sMinimaDvfsTask, 0);
#endif
#endif
    retVal = minimaDvfsEnable();
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsSetActiveOP(MinimaDvfsOPId_t newOP)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    uint32_t index = (uint32_t) newOP;
    if(DVFS_NUMBER_OF_OPS > index)
    {
        /* Is the requested OP the highest requested OP?
         * */
        MINIMA_DISABLE_INTERRUPTS();
        if(sMinimaDvfsState.activeOperationPoint <= newOP)
        {
            /* yes -> update the active OP ?
             * */
            sMinimaDvfsState.activeOperationPoint = newOP;
            setNewOpToHW(DVFS_ADJ_UP);
        }
        /* no just increment the request counter of the newOp.
         * in case IDLE no change is done.
         * */
        if(0 != index)
        {
            minimaDVFSOPs[index].reqCount++;
        }
        MINIMA_ENABLE_INTERRUPTS();
    }
    else
    {
        /* This should not be possible due to the use of enum.
         * If it happens there is an implementation bug.
         * */
        retVal = DVFS_OUT_OF_RANGE;
    }
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsReleaseOP(MinimaDvfsOPId_t operatingPointId)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    uint32_t index = (uint32_t) operatingPointId;
    if(DVFS_NUMBER_OF_OPS > index)
    {
        /* following must be run as an atomic operation
         * -> interrupt disable block needed.
         */
        MINIMA_DISABLE_INTERRUPTS();
        /* Is the requested OP the highest requested OP?
         * */
        if(sMinimaDvfsState.activeOperationPoint == operatingPointId)
        {
            /* yes -> update the active OP ?
             * decrement reqCount
             * IDLE is not decremented.
             * */
            if(1 <= minimaDVFSOPs[index].reqCount && 0 != index)
            {
                minimaDVFSOPs[index].reqCount--;
            }
            if(0 == minimaDVFSOPs[index].reqCount)
            {
                /* get the new highest OP
                 * */
                sMinimaDvfsState.activeOperationPoint = sGetHighestOPWithReq();
                setNewOpToHW(DVFS_ADJ_DOWN);
            }
        }
        else
        {
            /* decrement the request counter of the newOp
             * */
            if(0 == minimaDVFSOPs[index].reqCount)
            {
                retVal = DVFS_NON_REQUESTED_OP_RELEASED;
            }
            else
            {
                if(0 != index)
                {
                    minimaDVFSOPs[index].reqCount--;
                }
            }
        }
        MINIMA_ENABLE_INTERRUPTS();
    }
    else
    {
        /* This should not be possible due to the use enum.
         * If it happens this is an implementation bug.
         * */
        retVal = DVFS_OUT_OF_RANGE;
    }
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsSetTaskOP(MinimaDvfsOPId_t OPId,MinimaDVFSTaskId_t taskId)
{
    MinimaDvfsResult_t retVal = DVFS_OUT_OF_RANGE;
    /* Is there room in the table ?
     * */
    int i;
    /* following must be run as an atomic operation
     * -> interrupt disable block needed.
     */
    MINIMA_DISABLE_INTERRUPTS();
    i = sIsTaskAlreadyEntered(taskId);
    if(-1 == i)
    {
        i = sGetFreeSlot();
    }
    if(-1 != i)
    {
        retVal = sSetOPOfTask(OPId, taskId, i);
    }
    MINIMA_ENABLE_INTERRUPTS();
    return (retVal);
}

void minimaDvfsActivateTaskOP(MinimaDVFSTaskId_t taskId)
{
    MinimaDvfsOPId_t taskOP = sGetOPOfTask(taskId);
    if(DVFS_ILLEGAL_OP != taskOP)
    {
        /* The task was given an OP.
         * */
        MINIMA_DISABLE_INTERRUPTS();
        minimaDvfsSetActiveOP(taskOP);
        if(DVFS_ILLEGAL_OP != outGoingOperationPoint)
        {
            minimaDvfsReleaseOP(outGoingOperationPoint);
            outGoingOperationPoint = DVFS_ILLEGAL_OP;
        }
        MINIMA_ENABLE_INTERRUPTS();
    }
}

void minimaDvfsReleaseTaskOP(MinimaDVFSTaskId_t taskId)
{
    MinimaDvfsOPId_t taskOP = sGetOPOfTask(taskId);
    if(DVFS_ILLEGAL_OP != taskOP)
    {
        outGoingOperationPoint = taskOP;
    }
}

MinimaDvfsResult_t minimaDVFSUpdateOP(MinimaDvfsOPId_t opToUpdate,uint32_t newVoltage)
{
    MinimaDvfsResult_t retVal = DVFS_OUT_OF_RANGE;
    uint32_t index = (uint32_t) opToUpdate;
    if(DVFS_NUMBER_OF_OPS > index)
    {
        retVal = DVFS_OK;
        MINIMA_DISABLE_INTERRUPTS();
        minimaDVFSOPs[index].voltage = newVoltage;
        if(opToUpdate == sMinimaDvfsState.activeOperationPoint)
        {
            setNewOpToHW(DVFS_ADJ_UP);
        }
        MINIMA_DISABLE_INTERRUPTS();
    }
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsSetLimits(uint32_t te_limit, uint32_t te_cc_limit,uint32_t te_idle_limit)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    DmIP_set_TE_limit(te_limit);
    DmIP_set_CC_limit(te_cc_limit);
    DmIP_set_IDLE_limit(te_idle_limit);
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsEnableInterrupt(DvfsInterruptType_t irqToBeEnabled)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    switch(irqToBeEnabled)
    {
        /* fall through on purpose
         * as these work as a pair
         * */
        case DVFS_TBE_IRQ:
        case DVFS_TBE_CRIT_IRQ:
            DmIP_Enable_TE_Irq();
            break;
        case DVFS_IDLECC_IRQ:
            DmIP_Enable_Idle_Irq();
            break;
        case DVFS_ALL_IRQS:
            DmIP_Enable_TE_Irq();
            DmIP_Enable_Idle_Irq();
            break;
        default:
            retVal = DVFS_NOK;
    }
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsDisableInterrupt(DvfsInterruptType_t irqToBeEnabled)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    switch(irqToBeEnabled)
    {
        /* fall through on purpose
         * as these work as a pair
         * */
        case DVFS_TBE_IRQ:
        case DVFS_TBE_CRIT_IRQ:
            DmIP_Disable_TE_Irq();
            break;
        case DVFS_IDLECC_IRQ:
            DmIP_Disable_Idle_Irq();
            break;
        case DVFS_ALL_IRQS:
            DmIP_Disable_TE_Irq();
            DmIP_Disable_Idle_Irq();
            break;
        default:
            retVal = DVFS_NOK;
    }
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsEnableDirectHWVoltageAdjustment(void)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    MINIMA_DISABLE_INTERRUPTS();
    DvfsDisableAVS();
    DvfsVoltageSetting(minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltage);
    sMinimaDvfsState.automaticVoltageAdjEnabled = true;
    minimaAdjustLimitsLowEnergyNotReached();
    DvfsSetVoltageControlMode(ldoHWControl);
    DvfsEnableAVS();
    DMIP_EnableAutomaticHWAdjustment();
    MINIMA_ENABLE_INTERRUPTS();
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsDisableDirectHWVoltageAdjustment(void)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    MINIMA_DISABLE_INTERRUPTS();
    DvfsDisableAVS();
    DvfsSetVoltageControlMode(ldoSWControl);
    DMIP_DisableAutomaticHWAdjustment();
    DvfsVoltageSetting(
                    minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltage);
    sMinimaDvfsState.automaticVoltageAdjEnabled = false;
    minimaAdjustLimitsLowEnergyNotReached();
    MINIMA_ENABLE_INTERRUPTS();
    return (retVal);
}

bool minimaDvfsIsDirectHWVoltageAdjustmentOn(void)
{
    return (sMinimaDvfsState.automaticVoltageAdjEnabled);
}

MinimaDvfsResult_t minimaDvfsEnableIdleCycleDetection()
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    minimaDvfsEnableInterrupt(DVFS_IDLECC_IRQ);
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsDisableIdleCycleDetection(void)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    minimaDvfsDisableInterrupt(DVFS_IDLECC_IRQ);
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsEnable(void)
{
    MinimaDvfsResult_t retVal;
    MINIMA_DISABLE_INTERRUPTS();
    sMinimaDvfsState.dvfsEnabled = true;
    DmIP_clear_TE_event();
    DmIP_clear_idle_event();
    DmIP_set_state(sMinimaDvfsState.dvfsEnabled);
    MINIMA_ENABLE_INTERRUPTS();
    retVal = minimaDvfsEnableInterrupt(DVFS_ALL_IRQS);
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsDisable(void)
{
    MinimaDvfsResult_t retVal = minimaDvfsDisableInterrupt(DVFS_ALL_IRQS);
    MINIMA_DISABLE_INTERRUPTS();
    sMinimaDvfsState.dvfsEnabled = false;
    DmIP_set_state(sMinimaDvfsState.dvfsEnabled);
    DmIP_clear_TE_event();
    DmIP_clear_idle_event();
    MINIMA_ENABLE_INTERRUPTS();
    return (retVal);
}

MinimaDvfsResult_t minimaDvfsEnableTimeBorrow(void)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    DmIP_set_time_borrow_enable(true);
    return (retVal);
}
MinimaDvfsResult_t minimaDvfsDisableTimeBorrow(void)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    DmIP_set_time_borrow_enable(false);
    return (retVal);
}

bool minimaDvfsIsTimeBorrowEnabled(void)
{
    return (DmIP_is_time_borrow_enabled());
}

MinimaDvfsResult_t minimaDvfsEnableMonitoringWindowExt(void)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    DmIP_set_monitoring_window_extension_enabled(true);
    return (retVal);
}
MinimaDvfsResult_t minimaDvfsDisableMonitoringWindowExt(void)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    DmIP_set_monitoring_window_extension_enabled(false);
    return (retVal);
}

bool minimaDvfsIsMonitoringWindowExtEnabled(void)
{
    return (DmIP_is_monitoring_window_extension_enabled());
}

MinimaDvfsResult_t minimaDvfsSetDutyCycleExtenderWidthInRegEndPoint(uint32_t windowSize)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    if(0 != DmIP_set_duty_cycle_extender_width_in_reg_end_point(windowSize))
    {
        retVal = DVFS_OUT_OF_RANGE;
    }
    return (retVal);
}

uint32_t minimaDvfsGetDutyCycleExtenderWidthInRegEndPoint(void)
{
    return (DmIP_get_duty_cycle_extender_width_in_reg_end_point());
}

MinimaDvfsResult_t minimaDvfsSetDutyCycleExtenderWidthRegRegEndPoint(uint32_t windowSize)
{
    MinimaDvfsResult_t retVal = DVFS_OK;
    if(0 != DmIP_set_duty_cycle_extender_width_reg_reg_end_point(windowSize))
    {
        retVal = DVFS_OUT_OF_RANGE;
    }
    return (retVal);
}

uint32_t minimaDvfsGetDutyCycleExtenderWidthRegRegEndPoint(void)
{
    return (DmIP_get_duty_cycle_extender_width_reg_reg_end_point());
}

#define MINIMA_CALC_CYCLES(_freq_, _ms_delay_) ( _freq_ * 1000 * _ms_delay_)

static void minimaCalculateLimits(uint32_t freq, uint32_t delayInMs, uint32_t *pCcLimit, uint32_t *pIdleLimit)
{
    uint32_t cycles = MINIMA_CALC_CYCLES(freq, delayInMs);
    uint32_t newIdleLimit = cycles / (*pCcLimit);
    uint32_t remainder = (cycles % (*pCcLimit));
    *pIdleLimit = newIdleLimit + (remainder == 0 ? 0 : 1);
    return;
}

static void minimaAdjustLimitsLowEnergyReached(void)
{
    uint32_t ccLimit = DEFAULT_CC_LIMIT;
    uint32_t idleLimit = DmIP_get_IDLE_limit();
    uint32_t msToWait = MS_TO_WAIT_IN_LOW_ENERGY * (sMinimaDvfsState.automaticVoltageAdjEnabled ? 1 : 1);
    minimaCalculateLimits(minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].freq, msToWait, &ccLimit, &idleLimit);
    DmIP_set_IDLE_limit(idleLimit);
    DmIP_set_CC_limit(ccLimit);
    DmIP_set_TE_limit(DEFAULT_TE_IRQ_LIMIT_CYCLES);
    sLowEnergyReached = true;
}

static void minimaCheckLowEnergyReachedDueToMinVoltage(void)
{
    if((DvfsVoltageGet() - DVFS_VOLTAGE_STEP) <= minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltageMin)
    {
        minimaAdjustLimitsLowEnergyReached();
    }
}

static void minimaAdjustLimitsLowEnergyNotReached(void)
{
    uint32_t ccLimit = DEFAULT_CC_LIMIT;
    uint32_t idleLimit = DmIP_get_IDLE_limit();
    uint32_t msToWait = MS_TO_WAIT_PRIOR_TO_V_DOWN * (sMinimaDvfsState.automaticVoltageAdjEnabled ? 1 : 1);
    minimaCalculateLimits(minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].freq, msToWait, &ccLimit, &idleLimit);
    DmIP_set_IDLE_limit(idleLimit);
    DmIP_set_CC_limit(ccLimit);
    DmIP_set_TE_limit(DEFAULT_TE_IRQ_LIMIT_CYCLES);
    sLowEnergyReached = false;
}

static void setNewOpToHW(MinimaDvfsAdjDirection_t direction)
{
    if(DVFS_ADJ_UP == direction)
    {
        DvfsVoltageSetLowLimit(minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltageMin);
        minimaAdjustLimitsLowEnergyNotReached();
        DvfsVoltageSetting(minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltage);
        DvfsFreqSetting((minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].freq) * 1000);
    }
    else if(DVFS_ADJ_DOWN == direction)
    {
        DvfsFreqSetting((minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].freq) * 1000);
        DvfsVoltageSetLowLimit(minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltageMin);
        DvfsVoltageSetting(minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltage);
        minimaAdjustLimitsLowEnergyNotReached();
    }
    VoltageStepLaunch();
}

void minimaDvfsTaskSwitchedInCallback(void *pTaskContext, int data)
{
    MinimaDVFSTaskId_t taskId = (MinimaDVFSTaskId_t) pTaskContext;
    (void) data;
    minimaDvfsActivateTaskOP(taskId);
}

void minimaDvfsTaskSwitchedOutCallback(void *pTaskContext, int data)
{
    MinimaDVFSTaskId_t taskId = (MinimaDVFSTaskId_t) pTaskContext;
    (void) data;
    minimaDvfsReleaseTaskOP(taskId);
}

static void sMinimaDvfsOPAdj(DmipInterruptNotify_t interruptType)
{
    MinimaDvfsAdjDirection_t adjDirection = DVFS_NO_ADJ;
    if(false == sMinimaDvfsState.automaticVoltageAdjEnabled)
    {
        switch(interruptType)
        {
            /* fall through on purpose
             * as these work as a pair
             * */
            case DMIP_TBE_IRQ:
            case DMIP_TBE_CRIT_IRQ:
            {
                if((DvfsVoltageGet() + DVFS_VOLTAGE_STEP) < DVFS_VOLTAGE_LIMIT_HIGH)
                {
                    /* Limit not reached
                     * The upper limit is common for all OPs
                     * */
                    adjDirection = DVFS_ADJ_UP;
                    DvfsVoltageControl(adjDirection);
                }
                break;
            }
            case DMIP_IDLECC_IRQ:
            {
                if((DvfsVoltageGet() - DVFS_VOLTAGE_STEP)  > minimaDVFSOPs[sMinimaDvfsState.activeOperationPoint].voltageMin)
                {
                    /* Limit not reached
                     * The lower limit is OP specific.
                     * */
                    adjDirection = DVFS_ADJ_DOWN;
                    DvfsVoltageControl(adjDirection);
                }
                break;
            }
            default:
                /* should not happen due to enum usage
                 * */
                ;
        }
    }
}

/* this function is called by the DMIP driver
 * when IRQ is received
 */
void DmipIrqNotify(DmipInterruptNotify_t driverIrqType)
{
#ifdef DVFS_USE_TASK_IRsLowEnergyReachedQ_REACTION
    if(0 != sDvfsTaskId)
    {
#if (DVFS_USED_OS == DVFS_FREERTOS_USED)
        xTaskNotify(sDvfsTaskId, (uint32_t) driverIrqType, eSetValueWithOverwrite);
#elif (DVFS_USED_OS == DVFS_CMSIS_OS_USED)
        osThreadFlagsSet(sDvfsTaskId, (uint16_t) driverIrqType);
#elif (DVFS_USED_OS == DVFS_RTX_OS_USED)
        os_evt_set((uint16_t) driverIrqType, sDvfsTaskId);
#endif
    }
    if(false == sLowEnergyReached)
    {
        if(DMIP_IDLECC_IRQ != driverIrqType)
        {
            minimaAdjustLimitsLowEnergyReached();
        }
        else
        {
            minimaCheckLowEnergyReachedDueToMinVoltage();
        }
    }
#else
    /* DVFS_USE_TASK_IRQ_REACTION is not defined
     * This is either a selection or no RTOS is used
     */
    if(false == sLowEnergyReached)
    {
        if(DMIP_IDLECC_IRQ != driverIrqType)
        {
            minimaAdjustLimitsLowEnergyReached();
        }
        else
        {
            minimaCheckLowEnergyReachedDueToMinVoltage();
        }
    }
    sMinimaDvfsOPAdj(driverIrqType);
#endif
}

#ifdef DVFS_USE_TASK_IRQ_REACTION
#if (DVFS_USED_OS == DVFS_FREERTOS_USED)
static void sMinimaDvfsTask(void *p)
{
    (void) p;
#elif (DVFS_USED_OS == DVFS_CMSIS_OS_USED)
static void sMinimaDvfsTask(void *p)
{
    (void) p;
#elif (DVFS_USED_OS == DVFS_RTX_OS_USED)
static __task void sMinimaDvfsTask(void)
{
#endif
    while(1)
    {
#if (DVFS_USED_OS == DVFS_FREERTOS_USED)
        DmipInterruptNotify_t interruptType = (DmipInterruptNotify_t) ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
#elif (DVFS_USED_OS == DVFS_CMSIS_OS_USED)
        DmipInterruptNotify_t interruptType =
                        (DmipInterruptNotify_t) osThreadFlagsWait(0xffff,
                                osFlagsWaitAny, osWaitForever);
#elif (DVFS_USED_OS == DVFS_RTX_OS_USED)
        DmipInterruptNotify_t interruptType = 0;
        uint16_t waitFlags = (uint16_t) DMIP_TBE_IRQ | (uint16_t) DMIP_TBE_CRIT_IRQ | (uint16_t)DMIP_IDLECC_IRQ;
        OS_RESULT os_result = os_evt_wait_or(waitFlags, 0xffff);    /* wait forever */
        if(OS_R_TMO != os_result)
        {
            /* time out should not happen since we are waiting for events with 0xffff
             * */
            uint16_t readflags = os_evt_get();
            if(readflags & (uint16_t) DMIP_TBE_IRQ | readflags & (uint16_t) DMIP_TBE_CRIT_IRQ)
            {
                interruptType = DMIP_TBE_IRQ; /* handling for TBE and critical TBE is the same */
            }
            else if(readflags & (uint16_t) DMIP_IDLECC_IRQ)
            {
                interruptType = DMIP_IDLECC_IRQ;
            }
        }
        if(0 != interruptType)
#endif
        sMinimaDvfsOPAdj(interruptType);
    }
}
#endif
MinimaDvfsOPId_t minimaDvfsGetActiveOP(void)
{
    return (sMinimaDvfsState.activeOperationPoint);
}
#ifdef ENABLE_MINIMA_DEBUG
/* ENABLE_MINIMA_DEBUG functions
 * */
uint32_t getOPReqCount(MinimaDvfsOPId_t OPId)
{
    uint32_t retVal = -1;
    if(DVFS_ILLEGAL_OP > OPId)
    {
        retVal = minimaDVFSOPs[(uint32_t) OPId].reqCount;
    }
    return (retVal);
}

MinimaDvfsOPId_t getTaskOPId(MinimaDVFSTaskId_t taskId)
{
    MinimaDvfsOPId_t OPId = DVFS_ILLEGAL_OP;
    int i = sIsTaskAlreadyEntered(taskId);
    if(-1 != i)
    {
        OPId = minimaDvfsTaskIdOP[i].operatingPoint;
    }
    return (OPId);
}

uint32_t minimaDvfsGetFrequencyOfOP(MinimaDvfsOPId_t OPId)
{
    uint32_t retVal = -1;
    uint32_t index = OPId;
    if(DVFS_NUMBER_OF_OPS > index)
    {
        retVal = minimaDVFSOPs[index].freq;
    }
    return (retVal);
}

bool minimaDvfsGetLowEnergyReached(void)
{
    return(sLowEnergyReached);
}
#endif

