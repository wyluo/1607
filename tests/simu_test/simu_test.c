/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include <stdio.h>

#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "simu_test.h"
#include "hal_trace.h"

int simu_semihost_test(void)
{
    FILE *fp;
    char line[100] = "i am file from arm\n";

    puts("hi, i am semihost\n");
    //create a file
    fp = fopen("log.txt", "w+");
    TRACE(0, "HI, I'm hal_trace %p", fp);
    if(fp == NULL)
        return 0;
    fprintf(fp, "%s", line);
    fclose(fp);

    return 0;
}

#ifdef RTOS
static osThreadId_t tid_phaseA;                /* Thread id of thread: phase_a      */
static osThreadId_t tid_phaseB;                /* Thread id of thread: phase_b      */
static osThreadId_t tid_phaseC;                /* Thread id of thread: phase_c      */
static osThreadId_t tid_phaseD;                /* Thread id of thread: phase_d      */
static osThreadId_t tid_clock;                 /* Thread id of thread: clock        */

static struct phases_t {
    int_fast8_t phaseA;
    int_fast8_t phaseB;
    int_fast8_t phaseC;
    int_fast8_t phaseD;
} g_phases;

/*----------------------------------------------------------------------------
 *      Switch LED on
 *---------------------------------------------------------------------------*/
void switch_on (unsigned char led)
{
  printf("LED On:  #%d\n\r", led);
}

/*----------------------------------------------------------------------------
 *      Switch LED off
 *---------------------------------------------------------------------------*/
void switch_off (unsigned char led)
{
  printf("LED Off: #%d\n\r", led);
}


/*----------------------------------------------------------------------------
 *      Function 'signal_func' called from multiple threads
 *---------------------------------------------------------------------------*/
void signal_func (osThreadId_t tid)
{
    osThreadFlagsSet(tid_clock, 0x0100);      /* set signal to clock thread    */
    osDelay(500);                             /* delay 500ms                   */
    osThreadFlagsSet(tid_clock, 0x0100);      /* set signal to clock thread    */
    osDelay(500);                             /* delay 500ms                   */
    osThreadFlagsSet(tid, 0x0001);            /* set signal to thread 'thread' */
    osDelay(500);                             /* delay 500ms                   */
}

/*----------------------------------------------------------------------------
 *      Thread 1 'phaseA': Phase A output
 *---------------------------------------------------------------------------*/
void phaseA (void *argument)
{
    for (;;) {
        osThreadFlagsWait(0x0001, osFlagsWaitAny ,osWaitForever);    /* wait for an event flag 0x0001 */
        switch_on(0);
        g_phases.phaseA = 1;
        signal_func(tid_phaseB);                                     /* call common signal function   */
        g_phases.phaseA = 0;
        switch_off(0);
    }
}

/*----------------------------------------------------------------------------
 *      Thread 2 'phaseB': Phase B output
 *---------------------------------------------------------------------------*/
void phaseB (void *argument)
{
    for (;;) {
        osThreadFlagsWait(0x0001, osFlagsWaitAny, osWaitForever);    /* wait for an event flag 0x0001 */
        switch_on(1);
        g_phases.phaseB = 1;
        signal_func(tid_phaseC);                /* call common signal function   */
        g_phases.phaseB = 0;
        switch_off(1);
    }
}

/*----------------------------------------------------------------------------
 *      Thread 3 'phaseC': Phase C output
 *---------------------------------------------------------------------------*/
void phaseC (void *argument)
{
    for (;;) {
        osThreadFlagsWait(0x0001, osFlagsWaitAny, osWaitForever);    /* wait for an event flag 0x0001 */
        switch_on(2);
        g_phases.phaseC = 1;
        signal_func(tid_phaseD);                /* call common signal function   */
        g_phases.phaseC = 0;
        switch_off(2);
    }
}

/*----------------------------------------------------------------------------
 *      Thread 4 'phaseD': Phase D output
 *---------------------------------------------------------------------------*/
void phaseD (void *argument)
{
    for (;;) {
        osThreadFlagsWait(0x0001, osFlagsWaitAny, osWaitForever);
        switch_on(3);
        g_phases.phaseD = 1;
        signal_func(tid_phaseA);                /* call common signal function   */
        g_phases.phaseD = 0;
        switch_off(3);
    }
}

/*----------------------------------------------------------------------------
 *      Thread 5 'clock': Signal Clock
 *---------------------------------------------------------------------------*/
void clock (void *argument)
{
    for (;;) {
        osThreadFlagsWait(0x0100, osFlagsWaitAny, osWaitForever);
        /* delay  80ms */
        osDelay(80);
    }
}

int simu_os_test(void)
{
    tid_phaseA = osThreadNew(phaseA, NULL, NULL);
    tid_phaseB = osThreadNew(phaseB, NULL, NULL);
    tid_phaseC = osThreadNew(phaseC, NULL, NULL);
    tid_phaseD = osThreadNew(phaseD, NULL, NULL);
    tid_clock  = osThreadNew(clock,  NULL, NULL);

    osThreadFlagsSet(tid_phaseA, 0x0001);     /* set signal to phaseA thread   */

    return 0;
}
#endif


