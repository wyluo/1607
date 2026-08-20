/********************************************************************************
 *   @file   minima_dvfs_interface.h
 *   @brief  Interface definitions  of minima dvfs SW.
 *   @author Risto Anttila
 ********************************************************************************
 * Copyright 2021(c) Minima Processor Inc.
 *
 * All rights reserved.
 *
 *
 *******************************************************************************/
#ifndef _MINIMA_DVFS_INTERFACE_
#define _MINIMA_DVFS_INTERFACE_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

/*
 * Success/fail values used in Minima DVFS
 * */
typedef enum MinimaDvfsResult_t
{
    DVFS_OK = 0,
    DVFS_NOK,
    DVFS_UNINITIALIZED,
    DVFS_OUT_OF_RANGE,
    DVFS_INCOMPATIBLE_SETTINGS,
    DVFS_ID_NOT_FOUND,
    DVFS_OP_NOT_FOUND,
    DVFS_TASK_NOT_FOUND,
    DVFS_NON_REQUESTED_OP_RELEASED
} MinimaDvfsResult_t;

typedef enum MinimaDvfsAdjDirection_t
{
    DVFS_NO_ADJ = 0, DVFS_ADJ_UP, DVFS_ADJ_DOWN
} MinimaDvfsAdjDirection_t;

typedef enum DvfsInterruptType_t
{
    DVFS_TBE_IRQ = (1 << 0),
    DVFS_TBE_CRIT_IRQ = (1 << 1),
    DVFS_IDLECC_IRQ = (1 << 2),
    DVFS_ALL_IRQS = (DVFS_TBE_IRQ | DVFS_TBE_CRIT_IRQ | DVFS_IDLECC_IRQ)
} DvfsInterruptType_t;

typedef enum MinimaDvfsLdoControlMode_t
{
    ldoSWControl,
    ldoHWControl
} MinimaDvfsLdoControlMode_t;

typedef struct MinimaDvfsFreqVoltageOP_t
{
    uint32_t freq;
    uint32_t voltage;
    uint32_t voltageMin;
    uint32_t reqCount;
} MinimaDvfsFreqVoltageOP_t;

/* Callback function prototypes
 * */

int DvfsVoltageControl(MinimaDvfsAdjDirection_t direction);
int DvfsFreqSetting(uint32_t freqToSet);
int DvfsVoltageSetting(uint32_t voltageToSet);
uint32_t DvfsVoltageGet();
int DvfsVoltageSetLowLimit(uint32_t voltageToSet) ;
uint32_t DvfsVoltageGetLowLimit();
int DvfsSetVoltageControlMode(MinimaDvfsLdoControlMode_t newMode);
MinimaDvfsLdoControlMode_t DvfsGetVoltageControlMode();

void initAvs(void);
void initDvfs(void);
uint32_t getCurrentOp(void);
int setCurrentOp(uint32_t op);
void clearIrqCounts(void);
int releaseOp(uint32_t op);

int DvfsDisableAVS();
int DvfsEnableAVS();

void setDvfsIdleFreq(uint32_t mhz);
MinimaDvfsFreqVoltageOP_t *getDvfsVoltageOP(uint32_t idx);
uint32_t getDvfsVoltageOPNum(void);

/* the definitions used when minima_dvfs_conf.h is included.
 * The enum creation will use these.
 * */
#define START_DVFS_OPERATING_POINTS typedef enum MinimaDvfsOPId_t {
#define ADD_DVFS_OPERATING_POINT(_OPERATION_POINT_NAME_, _FREQ_, _VOLTAGE_, __VOLTAFE_MIN__) _OPERATION_POINT_NAME_,
#define END_DVFS_OPERATING_POINTS                           \
    DVFS_ILLEGAL_OP, DVFS_LAST_OP = (DVFS_ILLEGAL_OP - 1)   \
    }                                                       \
    MinimaDvfsOPId_t;

    /* Create the enums
     * */
#include "minima_dvfs_conf.h"

#if (DVFS_USED_OS == DVFS_FREERTOS_USED)
    /* Include FreeRTOS Definitions
     */
#include "FreeRTOS.h"
#include "task.h"
#elif (DVFS_USED_OS == DVFS_CMSIS_OS_USED)
#include "cmsis_os2.h"
#elif (DVFS_USED_OS == DVFS_RTX_OS_USED)
#include "rtx.h"
#endif

#if (DVFS_USED_OS == DVFS_FREERTOS_USED)
    typedef TaskHandle_t MinimaDVFSTaskId_t;
#elif (DVFS_USED_OS == DVFS_CMSIS_OS_USED)
    typedef    osThreadId_t MinimaDVFSTaskId_t;
#elif (DVFS_USED_OS == DVFS_RTX_OS_USED)
    typedef OS_TID MinimaDVFSTaskId_t;
#else
    typedef void *MinimaDVFSTaskId_t;
#endif

    /* Minima dvfs SW interface
     * */
    MinimaDvfsResult_t minimaDvfsInit(uintptr_t minimaDvfsAddr);

    MinimaDvfsResult_t minimaDvfsSetActiveOP(MinimaDvfsOPId_t operatingPointId);

    MinimaDvfsResult_t minimaDvfsReleaseOP(MinimaDvfsOPId_t operatingPointId);

    MinimaDvfsOPId_t minimaDvfsGetActiveOP();

    MinimaDvfsResult_t minimaDvfsSetTaskOP(MinimaDvfsOPId_t operatingPointId, MinimaDVFSTaskId_t taskId);

    void minimaDvfsActivateTaskOP(MinimaDVFSTaskId_t taskId);

    void minimaDvfsReleaseTaskOP(MinimaDVFSTaskId_t taskId);

    MinimaDvfsResult_t minimaDvfsUpdateOP(MinimaDvfsOPId_t opToUpdate, uint32_t newVoltage);

    MinimaDvfsResult_t minimaDvfsSetLimits(uint32_t te_limit, uint32_t te_cc_limit, uint32_t te_idle_limit);

    MinimaDvfsResult_t minimaDvfsEnableInterrupt(DvfsInterruptType_t irqToBeEnabled);

    MinimaDvfsResult_t minimaDvfsDisableInterrupt(DvfsInterruptType_t irqToBeEnabled);

    MinimaDvfsResult_t minimaDvfsEnableDirectHWVoltageAdjustment();
    MinimaDvfsResult_t minimaDvfsDisableDirectHWVoltageAdjustment();

    bool minimaDvfsIsDirectHWVoltageAdjustmentOn();

    MinimaDvfsResult_t minimaDvfsEnableIdleCycleDetection();
    MinimaDvfsResult_t minimaDvfsDisableIdleCycleDetection();
    bool minimaIsIdleCycleDetectionEnabled();

    MinimaDvfsResult_t minimaDvfsEnable();
    MinimaDvfsResult_t minimaDvfsDisable();
    bool minimaDvfsIsDvfsEnabled();

    MinimaDvfsResult_t minimaDvfsEnableMonitoringWindowExt();
    MinimaDvfsResult_t minimaDvfsDisableMonitoringWindowExt();
    bool minimaDvfsIsMonitoringWindowExtEnabled();

    MinimaDvfsResult_t minimaDvfsSetDutyCycleExtenderWidthInRegEndPoint(uint32_t windowSize);
    uint32_t minimaDvfsGetDutyCycleExtenderWidthInRegEndPoint(void);

    MinimaDvfsResult_t minimaDvfsSetDutyCycleExtenderWidthRegRegEndPoint(uint32_t windowSize);
    uint32_t minimaDvfsGetDutyCycleExtenderWidthRegRegEndPoint(void);

    /* ENABLE_MINIMA_DEBUG functions
     * */
#ifdef ENABLE_MINIMA_DEBUG
    uint32_t getOPReqCount(MinimaDvfsOPId_t OPId);
    MinimaDvfsOPId_t getTaskOPId(MinimaDVFSTaskId_t taskId);
    uint32_t minimaDvfsGetFrequencyOfOP(MinimaDvfsOPId_t OPId);
    bool minimaDvfsGetLowEnergyReached();
#endif

#ifdef __cplusplus
}
#endif

#endif /*_MINIMA_DVFS_INTERFACE_ */
