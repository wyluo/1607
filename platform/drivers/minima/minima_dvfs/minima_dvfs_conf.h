/********************************************************************************
*   @file   minima_dvfs_conf.h
*   @brief  Configuration of Minima DVFS SW.
*   @author Risto Anttila
********************************************************************************
* Copyright 2021(c) Minima processor.
*
* All rights reserved.
*
*******************************************************************************/
/**
 * This definitions in this file should be set according to the SW environmnet.
 *
 * */

#ifdef __cplusplus
extern "C" {
#endif

#ifndef my_printf
#define my_printf(str, ...)         TRACE(1, str, ##__VA_ARGS__)
#endif

//#define ENABLE_MINIMA_DEBUG
/**
 * This file is read by the dvfs_interface.h file
 * This file shall be available to both Minima DVFS SW complilation and to
 * the files where Minima DVFS API is used.
 * This File is included in Minima DVFS 2 times -> no include guards here
 * */


/** Supported RTOSses
 */
#ifndef DVFS_BAREMETAL_USED
#define DVFS_BAREMETAL_USED (0)
#endif

#ifndef DVFS_FREERTOS_USED
#define DVFS_FREERTOS_USED (DVFS_BAREMETAL+1)
#endif

#ifndef DVFS_CMSIS_OS_USED
#define DVFS_CMSIS_OS_USED (DVFS_BAREMETAL+2)
#endif

#ifndef DVFS_RTX_OS_USED
#define DVFS_RTX_OS_USED (DVFS_BAREMETAL+3)
#endif

/** Select RTOS
 */
#ifndef DVFS_USED_OS
#ifdef RTOS
#ifdef KERNEL_RTX5
#define DVFS_USED_OS (DVFS_CMSIS_OS_USED)
#elif defined(KERNEL_RTX)
#define DVFS_USED_OS (DVFS_RTX_USED)
#elif defined(KERNEL_FREERTOS)
#define DVFS_USED_OS (DVFS_FREERTOS_USED)
#else
#error "Unsupported kernel"
#endif
#else
#define DVFS_USED_OS DVFS_BAREMETAL_USED
#endif
#endif

#ifdef __arm__
/* uint32_t minimaInterruptDisableCount is minima_dvfs.c file as follows
 * volatile uint32_t minimaInterruptDisableCount = 0;
 * */
extern volatile uint32_t minimaInterruptDisableCount;
/* replace these with disable/enable interrupt functions used in your system
 * */
#define MINIMA_DISABLE_INTERRUPTS() do { asm("CPSID i\n\t"); minimaInterruptDisableCount++; }while(0)
#define MINIMA_ENABLE_INTERRUPTS()  do { minimaInterruptDisableCount--; if(0 == minimaInterruptDisableCount) {asm("CPSIE i\n\t");}}while(0)

#elif defined _WIN32
/* work station simulation/test codes
 * */
#define MINIMA_DISABLE_INTERRUPTS
#define MINIMA_ENABLE_INTERRUPTS
#else
#error "interrupt disable/enable define needed for this architecture."
#define MINIMA_DISABLE_INTERRUPTS
#define MINIMA_ENABLE_INTERRUPTS
#endif

#ifndef DISABLE_INTERRUPTS_BLOCK
#define DISABLE_INTERRUPTS_BLOCK( block) MINIMA_DISABLE_INTERRUPTS;\
    { \
        block \
    }\
    MINIMA_ENABLE_INTERRUPTS
#endif

#if defined(MINIMA_TEST)
#include "inc/minima_test_dvfs_conf.h"
#elif defined(SENSOR_HUB_MINIMA)
#include "inc/sensor_hub_minima_dvfs_conf.h"
#else
#error "undefined minima dvfs op table"
#endif

#ifndef DEFAULT_TE_IRQ_LIMIT_CYCLES
#define DEFAULT_TE_IRQ_LIMIT_CYCLES (5)
#endif

#ifndef MS_TO_WAIT_PRIOR_TO_V_DOWN
#define MS_TO_WAIT_PRIOR_TO_V_DOWN  (5)
#endif

#ifndef MS_TO_WAIT_IN_LOW_ENERGY
#define MS_TO_WAIT_IN_LOW_ENERGY    (20)
#endif

#ifndef DEFAULT_CC_LIMIT
#define DEFAULT_CC_LIMIT            (1000) // Clean Cycle limit
#endif

#ifndef DEFAULT_RR
#define DEFAULT_RR                  (1)
#endif


#ifndef DEFAULT_IR
#define DEFAULT_IR                  (0)
#endif

/* Define if task is to be used when reacting to DMIP DISABLE_INTERRUPTS_BLOCK
 * bare metal systems this is not possible -> a compilation error is issued.
 * */
//#define DVFS_USE_TASK_IRQ_REACTION (1)

#if (DVFS_USED_OS == DVFS_BAREMETAL)
#ifdef DVFS_USE_TASK_IRQ_REACTION
#error "No Tasks in bare metal system and IRQ reaction task defined to be be used"
#endif
#endif

/* The steps below are HW dependent.
 * Set the to step (in mV) the voltage is increased or decreased on control callbacks
 * Set DVFS_VOLTAGE_LIMIT_COEFF so that SW will not decrease the voltage too low.
 */
#ifndef DVFS_VOLTAGE_STEP
#define DVFS_VOLTAGE_STEP           (3)
#endif

#ifndef AVS_VOLTAGE_STEP_FACTOR
#define AVS_VOLTAGE_STEP_FACTOR     (1)
#endif

#ifndef DVFS_VOLTAGE_LIMIT_HIGH
#define DVFS_VOLTAGE_LIMIT_HIGH     (800)
#endif

#ifndef DVFS_RTX_MESSAGE_SLOTS
#define DVFS_RTX_MESSAGE_SLOTS      (4)
#endif

/* Set the max number of tasks in the system
 * */
#ifndef DVFS_MAX_NUMBER_OF_TASKS
#define DVFS_MAX_NUMBER_OF_TASKS    (15)
#endif

#ifdef __cplusplus
}
#endif
