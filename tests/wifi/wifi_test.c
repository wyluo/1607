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

#include "stdio.h"
#include "stdlib.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "bwifi_interface.h"
#include "net_memory.h"
#include "net_main.h"
#include "hal_trace.h"
#include "hal_location.h"
#include "hal_uart.h"
#include "hal_bootmode.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#if defined(CHIP_BEST1700) || defined(CHIP_BEST2007) || defined(CHIP_BEST2007H)
#include "hal_rmt_ipc.h"
#endif
#if defined(UTILS_ESHELL_EN)
#include "eshell.h"
#endif
#ifdef USB_CDC
#include "usbcdc_serial.h"
#endif

#define ESHELL_UART_ID HAL_UART_ID_1

#if !(defined(__WIFI_RF_TEST_ONLY__)|| defined(FHOST_SDIO_DEVICE) || defined(BEST2002_BOOT_FOR_DPD))
#define WIFI_TEST_MAIN
#endif

#if (NET_HEAP_SIZE > 0)
POSSIBLY_UNUSED static SRAM_BSS_LOC uint32_t g_heap[NET_HEAP_SIZE/4];
#endif

extern void sdio_device_test(void);
extern void usb_wifi_test(void);
extern void pcie_wifi_test(void);
extern void ibus_wifi_test(void);

#ifdef USB_CDC_TEST
extern void usb_cdc_serial_init( void );
#endif

extern void pciephy_close(void);

#ifdef IPERF_TEST
#include "iperf.h"
static char * iperf_param[] = {"iperf", "-c192.168.0.1", "-t30", "-i1", "-p6001"};

void iperf_test(void)
{
    iperf_main(sizeof(iperf_param)/sizeof(char*), iperf_param);
}
#endif

#if defined(CHIP_BEST1700) || defined(CHIP_BEST2007) || defined(CHIP_BEST2007H)
static char handshake_msg[2][32] = {"hello wifi from id0", "hello wifi from id1"};
static unsigned int rx_handler_id0(const void *data, unsigned int len)
{
    TRACE(0, "%s len:%d data:%s", __func__, len, (char *)data);
    return len;
}

static void tx_handler_id0(const void *data, unsigned int len)
{
    TRACE(0, "%s, len:%d data:%s", __func__, len, (char *)data);
    return;
}

static unsigned int rx_handler_id1(const void *data, unsigned int len)
{
    TRACE(0, "%s len:%d data:%s", __func__, len, (char *)data);
    return len;
}

static void tx_handler_id1(const void *data, unsigned int len)
{
    TRACE(0, "%s, len:%d data:%s", __func__, len, (char *)data);
    return;
}

int sys2wifi_ipc_test(int id)
{
    int ret = 0;
    HAL_RMT_IPC_EP_T ep;
    /* init sys2wifi ipc */
    if (id == HAL_RMT_IPC_CHAN_0) {
        ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_WIFI_C0, id, rx_handler_id0, tx_handler_id0, false, &ep);
    } else if (id == HAL_RMT_IPC_CHAN_1) {
        ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_WIFI_C0, id, rx_handler_id1, tx_handler_id1, false, &ep);
    }
    if (ret) {
        ret = hal_rmt_ipc_get_ep(HAL_RMT_IPC_CORE_WIFI_C0, id, &ep);
    }
    TRACE(0, "hal_rmt_ipc_open id=%d ret=%d\n", id, ret);
    ret = hal_rmt_ipc_start_recv(ep);
    TRACE(0, "hal_rmt_ipc_start_recv %d\n", ret);
    ret = hal_rmt_ipc_send(ep, handshake_msg[id], (sizeof(handshake_msg[id]) - 1));
    TRACE(0, "hal_rmt_ipc_send %s\n", (char *)handshake_msg[id]);
    return ret;
}
#endif

void wifi_test_main(void)
{
#if defined(CHIP_BEST2005) && !defined(USB_CDC_TEST)
    pciephy_close();
#endif

#ifndef UTILS_ESHELL_EN
    int ret;
#ifdef __AP_MODE__
    ret = bwifi_set_softap_config("softap_test", 1, 0, 0, BWIFI_SECURITY_NONE, NULL);
    if (ret) {
        TRACE(0, "softap config fail, ret:%d\n", ret);
        return;
    }
    ret = bwifi_softap_start();
    if (ret) {
        TRACE(0, "softap start fail, ret:%d\n", ret);
        return;
    }
    TRACE(0, "softap start succeed\n");
#ifdef IPERF_TEST
    iperf_test();
#endif
#else
    while (1) {
        ret = bwifi_connect_to_ssid("CMW-AP", "12345678", 0, 0, NULL);
        //ret = bwifi_connect_to_ssid("CMW-AP-1", NULL, 0, 0, NULL);
        //ret = bwifi_connect_to_ssid("CMW-AP_5G", NULL, 0, 0, NULL);
        if (ret) {
            TRACE(0, "connect fail, ret:%d\n", ret);
            osDelay(1000);
            continue;
        } else {
            TRACE(0, "connect success\n");
#if defined(CHIP_BEST1700) || defined(CHIP_BEST2007) || defined(CHIP_BEST2007H)
            sys2wifi_ipc_test(HAL_RMT_IPC_CHAN_0);
            osDelay(20);
            sys2wifi_ipc_test(HAL_RMT_IPC_CHAN_1);
#endif
#ifdef IPERF_TEST
            iperf_test();
#endif
#ifdef EPTA_TEST
            int wifi_duration = 50; //ms
            int bt_duration = 50; //ms
            int hw_epta = 1;
            TRACE(0, "set epta wifi=%d bt=%d hw=%d\n", wifi_duration, bt_duration, hw_epta);
            bwifi_set_epta_param(wifi_duration, bt_duration, hw_epta);
#endif
            break;
        }
    }
#endif//#ifdef __AP_MODE__
#endif//#ifndef UTILS_ESHELL_EN
}

#ifdef UART_DDEMO_TEST
extern void msg_uart_init(void);
#endif

void wifi_test(void)
{
#ifdef UTILS_ESHELL_EN
    eshell_open((ESHELL_UART_ID), true);
#endif

#ifdef USB_CDC_TEST
    usb_cdc_serial_init();
#endif

#ifdef UART_DDEMO_TEST
    msg_uart_init();
#endif

    net_system_init();
#if defined(WIFI_TEST_MAIN) && !defined(WIFI_CONN)
    wifi_test_main();
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);

    while (1) {
        TRACE(0, "wifi_test idle");
        osDelay(10000);
    }
    return;
}
