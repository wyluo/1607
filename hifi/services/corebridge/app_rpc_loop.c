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
#include "plat_types.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"
#include "app_rpc.h"
#include "app_rpc_loop.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif

#define APP_RPC_DEMO_ENABLE 0

#if APP_RPC_DEMO_ENABLE
void app_rpc_demo_send_cmd(void)
{
    TRACE(0, "dsp alive, send cmd to bth!");
    char *str = "Hello! this is dsp2bth demo no rsp cmd!";
    app_rpc_send_cmd(APP_RPC_CORE_BTH_DSP, BTH_DSP_TASK_CMD_DEMO_REQ_NO_RSP,(uint8_t*)str, strlen(str) + 1);
}
#endif

#ifdef HEARING_AID_DSP_ACCEL
extern void ha_open(void);
#endif

#ifndef RTOS
void app_rpc_event_loop(void)
{
#ifdef HEARING_AID_DSP_ACCEL
    ha_open();
#endif

    for(;;) {
        if (!rpc_bth_dsp_event_arrived()) {
            /* TRACE(0, "wait for cmd"); */
            __asm__ volatile ("waiti 0");
            continue;
        }
        rpc_bth_dsp_event_run();
#if APP_RPC_DEMO_ENABLE
        static int cnt = 0;
        if (!(++cnt % 6)) {
            app_rpc_demo_send_cmd();
        }
#endif

#ifndef RTOS
#ifdef HEARING_AID_DSP_ACCEL
        extern void ha_thread(void const *argument);
        ha_thread(NULL);
#endif
#endif
    }
}
#else

#ifdef BTH_AS_MAIN_MCU
extern void bth_dsp_tx_thread_run(void const *);
extern void bth_dsp_rx_thread_run(void const *);
/* The rx loop only keeps a 512 byte receive buffer on its stack, so 8 KB and
   4 KB are enough here and leave DTCM for the audio buffers. */
osThreadDef(bth_dsp_rx_thread_run, osPriorityHigh, 1,
    (1024 * 8), "RX");

osThreadDef(bth_dsp_tx_thread_run, osPriorityHigh, 1,
    (1024 * 4), "TX");
void app_rpc_event_thread_init(void)
{
    osThreadCreate(osThread(bth_dsp_rx_thread_run), NULL);
    osThreadCreate(osThread(bth_dsp_tx_thread_run), NULL);
}
#else

extern void m55_dsp_tx_thread_run(void const *);
extern void m55_dsp_rx_thread_run(void const *);
osThreadDef(m55_dsp_rx_thread_run, osPriorityHigh, 1,
    (1024 * 15), "M55_DSP_RX");

osThreadDef(m55_dsp_tx_thread_run, osPriorityHigh, 1,
    (1024*6), "M55_DSP_TX");

void app_rpc_event_thread_init(void)
{   
    osThreadCreate(osThread(m55_dsp_rx_thread_run), NULL);
    osThreadCreate(osThread(m55_dsp_tx_thread_run), NULL);
}
#endif
#endif
