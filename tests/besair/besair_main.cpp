/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_dma.h"
#include "hal_timer.h"
#include "string.h"
#include "cmsis.h"
#include "audioflinger.h"
#include "bluetooth_bt_api.h"
#include "list.h"
#include "hwtimer_list.h"
#include "app_audio.h"
#include "app_thread.h"
#include "cmsis_nvic.h"
#include "apps.h"
#include "nvrecord_bt.h"
#include "fpga_uart_cmd_test.h"
#include "bt_drv_interface.h"
#include "app_trace_rx.h"
#include "app_bt_audio.h"
#include "audio_manager.h"
#include "mpu_cfg.h"
#ifdef __IAG_BLE_INCLUDE__
#include "bluetooth_ble_api.h"
#endif

#ifdef IBRT
#include "app_ibrt_conn_evt.h"
#endif
uint32_t a2dp_audio_init(void);
static osThreadId main_thread_tid = NULL;
void fpga_init(void);
void btdrv_function_patch_init(void);

#ifdef BES_OTA
extern "C" void bes_ota_init(void);
#endif

extern uint8_t bt_global_addr[6];
extern uint8_t ble_global_addr[6];

#ifdef FIRMWARE_REV
#define SYS_STORE_FW_VER(x) \
    if(fw_rev_##x) { \
        *fw_rev_##x = fw.softwareRevByte##x; \
    }

typedef struct
{
    uint8_t softwareRevByte0;
    uint8_t softwareRevByte1;
    uint8_t softwareRevByte2;
    uint8_t softwareRevByte3;
} FIRMWARE_REV_INFO_T;

static const FIRMWARE_REV_INFO_T fwRevInfoInFlash = {0, 0, 1, 0};

extern "C" void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1,
    uint8_t *fw_rev_2, uint8_t *fw_rev_3)
{
    FIRMWARE_REV_INFO_T fw = fwRevInfoInFlash;

    SYS_STORE_FW_VER(0);
    SYS_STORE_FW_VER(1);
    SYS_STORE_FW_VER(2);
    SYS_STORE_FW_VER(3);
}
#endif

extern "C" int system_reset(void)
{
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    osSignalSet(main_thread_tid, 0x8);
    return 0;
}

int signal_send_to_main_thread(uint32_t signals)
{
    osSignalSet(main_thread_tid, signals);
    return 0;
}

extern "C" int system_shutdown(void)
{
    TRACE(0,"system_shutdown!!");
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    osSignalSet(main_thread_tid, 0x4);
    return 0;
}

static uint8_t isBleMaster = false;
static uint8_t isUxTest = false;
uint8_t isUxMobile = false;

bool app_is_ux_test(void)
{
    return isUxTest;
}

extern "C" bool app_is_ux_mobile(void)
{
    return isUxMobile;
}

bool app_ble_is_master(void)
{
    return isBleMaster;
}

static const uint8_t g_real_bt_addr[6] =
{
#ifdef BT_SOURCE
    0x77,0x77,0x77,0x55,0x33,0x11
#else
    0xF8,0x3a,0x6b,0x25,0x11,0x11
#endif
};

int app_ibrt_fpga_test_config_load(ibrt_config_t *p_ibrt_config)
{
    if ((bt_global_addr[0] & 0x01) == 0)
    {
        p_ibrt_config->nv_role = BT_IBRT_MASTER;
    }
    else
    {
        p_ibrt_config->nv_role = BT_IBRT_SLAVE;
    }
    memcpy(&p_ibrt_config->local_addr, &g_real_bt_addr[0], 6);
    memcpy(&p_ibrt_config->peer_addr, &g_real_bt_addr[0], 6);
    return 0;
}

void app_ibrt_fpga_init(void)
{
#if defined(IBRT)
        ibrt_config_t config;
        app_tws_ibrt_init();
#if defined(IBRT_UI)
    app_ibrt_fpga_test_config_load(&config);
    app_ibrt_conn_init();
    app_tws_ibrt_start(&config,false);
    app_bta_init();
#endif

#endif
}

static void app_stack_fpga_ready_cb(void)
{
    TRACE(0,"stack fpga init done");
#ifdef __IAG_BLE_INCLUDE__

    ble_audio_core_init(NV_APP_EARBUDS_MONO);

    bes_ble_gap_stub_user_init();
    if (!app_is_ux_test())
    {
        bes_ble_gap_start_connectable_adv();
    }
    else
    {
        if (!app_is_ux_mobile())
        {
            #if BLE_AUDIO_ENABLED
            if (app_ble_is_master())
            {
                app_gaf_earbuds_init(APP_GAF_MASTER_LOCATION_SIDE);
            }
            else
            {
                app_gaf_earbuds_init(APP_GAF_SLAVE_LOCATION_SIDE);
            }
            #endif
        }
        else
        {
            bes_ble_scan_param_t scan_param = {0};

            scan_param.scanFolicyType = BLE_DEFAULT_SCAN_POLICY;
            scan_param.scanWindowMs   = 10;
            scan_param.scanIntervalMs = 50;

            #if BLE_AUDIO_ENABLED
            app_gaf_mobile_init();
            #endif

            bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_FPGA, false);
            bes_ble_gap_start_scan(&scan_param);
        }
    }
#endif
}

void app_wait_stack_fpga_ready(void)
{
    uint32_t stime, etime;
    stime = hal_sys_timer_get();
    osSignalWait(0x3, 8000);
    etime = hal_sys_timer_get();
    TRACE(1,"app_wait_stack_fpga_ready: wait:%d ms", TICKS_TO_MS(etime - stime));
    app_stack_fpga_ready_cb();
}

void app_wait_fpga_init(void)
{
    osEvent evt;
    uint32_t stime, etime;
    stime = hal_sys_timer_get();
    evt = osSignalWait(0x0, osWaitForever);
    etime = hal_sys_timer_get();
    TRACE(1,"app_wait_fpga_init: wait:%d ms", TICKS_TO_MS(etime - stime));

    if(evt.status == osEventSignal)
    {
        switch(evt.value.signals)
        {
            case FPGA_TEST_MSG_INIT_AS_MASTER:
                TRACE(0,"fpga_init_success: as Master");
                isBleMaster = true;
                break;
            case FPGA_TEST_MSG_INIT_AS_SLAVE:
                TRACE(0,"fpga_init_success: as Slave");
                isBleMaster = false;
                bt_global_addr[0] = bt_global_addr[0] -1;
                ble_global_addr[0] = ble_global_addr[0] -1;
                break;
            case FPGA_UX_TEST_MSG_INIT_AS_MASTER:
                TRACE(0,"fpga_ux_init_success: as Master");
                isBleMaster = true;
                isUxTest = true;
                break;
            case FPGA_UX_TEST_MSG_INIT_AS_SLAVE:
                TRACE(0,"fpga_uxinit_success: as Slave");
                isBleMaster = false;
                isUxTest = true;
                bt_global_addr[0] = bt_global_addr[0] -1;
                ble_global_addr[0] = ble_global_addr[0] -1;
                break;
            case FPGA_UX_TEST_MSG_INIT_AS_MOBILE:
                TRACE(0,"fpga_uxinit_success: as Mobile");
                isUxMobile = true;
                isUxTest = true;
                for (uint8_t i=0; i<6; i++)
                {
                    //bt_addr[i] = bt_addr[i] -1;
                    ble_global_addr[i] = ble_global_addr[i] -1;
                }
                break;
            case FPGA_TEST_MSG_INIT_AS_FREEMAN:
                TRACE(0,"fpga_init_success: as Freeman");
                break;
            case FPGA_TEST_MSG_INIT_AS_IBRT_FREEMAN:
                TRACE(0,"fpga_init_success: as Ibrt Freeman");
                break;
            default:
                break;
        }
    }
}


void bes_btirq_handler(void)
{
#if defined(CHIP_BEST1501SIMU) || defined(CHIP_BEST1600SIMU)
    *(volatile uint32_t *)0xD0220C08 |= (1<<12);
   *(volatile uint32_t *)0xd0220050 = 1;
   *(volatile uint32_t *)0xd0220050 = 0;
#endif
}

void bes_btirq_en(void)
{
#if defined(CHIP_BEST1501SIMU) || defined(CHIP_BEST1600SIMU)
    NVIC_SetVector(BTTIME_IRQn, (uint32_t)bes_btirq_handler);
    NVIC_SetPriority(BTTIME_IRQn, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(BTTIME_IRQn);
    NVIC_EnableIRQ(BTTIME_IRQn);
#endif
}

int main(void)
{
    hwtimer_init();
    hal_sys_timer_open();
    hal_audma_open();
    hal_gpdma_open();
#if (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#else
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#endif

#ifdef TRACE_LVL_DEBUG
    hal_trace_set_log_level(LOG_LEVEL_DEBUG);
#endif
    TRACE(0,"\n [BES FPGA WAIT CMD]");
    TRACE(0,"\n IBRT=1:[FPGA,fpga_master],[FPGA,fpga_slave] or [FPGA,fpga_ibrt_freeman]");
    TRACE(0,"\n IBRT=1:ibrt_test:pairing_mode,ibrt_test:freeman_mode");
    TRACE(0,"\n IBRT=0:[FPGA,fpga_freeman]");
#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_open();
#endif
    fpga_uart_cmd_init();
    main_thread_tid = osThreadGetId();
    TRACE(1,"main_thread_tid=%x", (uint32_t)main_thread_tid);
    app_wait_fpga_init();

    nv_record_init();
    fpga_init();
    list_init();
    app_audio_mempool_init();
#if (A2DP_DECODER_VER < 2)
    a2dp_audio_init();
#endif
    bt_host_init(app_notify_stack_ready);
    app_wait_stack_fpga_ready();
    app_os_init();

    //btdrv_function_patch_init();

    app_ibrt_fpga_init();

#ifdef BES_OTA
    bes_ota_init();
#endif

    af_open();
    app_audio_open();
    app_audio_manager_open();
    amgr_init(); // no adm_list
    mpu_cfg();

#if BLE_AUDIO_ENABLED
    if (!app_is_ux_mobile())
    {
        aob_earphone_info_init();
    }
#endif

#ifndef IBRT
    app_bt_set_access_mode(BTIF_BAM_GENERAL_ACCESSIBLE);
    btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY,
                                            BTIF_BT_DEFAULT_INQ_SCAN_INTERVAL,
                                            BTIF_BT_DEFAULT_INQ_SCAN_WINDOW);
    btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY,
                                            BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL,
                                            BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW);
#endif
//    bes_btirq_en();
    while (1)
    {
            osEvent evt;
            osSignalClear (main_thread_tid, 0x0f);
            //wait any signal
            evt = osSignalWait(0x0, osWaitForever);
    }
    return 0;
}


extern "C" void mem_reset(void)
{
    uint32_t ram_check;
    uint32_t ram_start = RAM_BASE;
    uint32_t ram_size = RAM_SIZE;
//    uint32_t ram_check=ram_start;
    for(uint32_t i=0;i<ram_size/4;i++)
    {
        ram_check = ram_start+i*4;
        *(uint32_t *)ram_check = i;

    }
}


//check all the ram data
extern "C" void mem_check(void)
{
    uint32_t ram_check;
    uint32_t ram_start = RAM_BASE;
    uint32_t ram_size = RAM_SIZE;

    for(uint32_t i=0;i<ram_size/4;i++)
    {
        ram_check = ram_start+i*4;
        if(*(uint32_t *)ram_check != i)
        {
            while(1);
        }
    }

}
