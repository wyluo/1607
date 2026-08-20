/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include "cmsis.h"
#include "plat_types.h"
#include "cmsis_os.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "bthci_io.h"
#include "bthci_usb_io.h"
#include "bthci_debug.h"
#include "errno.h"
#include "pmu.h"
#include "usb_wifi_conn.h"

osSemaphoreDef(usb_tx_wait_sema);
osSemaphoreId usb_tx_wait_sema_id;

static uint8_t usbbt_rx_buf[1024];

bool bthci_usb_send_compl_handler(const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state)
{
    if (usb_tx_wait_sema_id) {
        // BT_HCI_TRACE(1, "usb: tx:%d done", length);
        osSemaphoreRelease(usb_tx_wait_sema_id);
    }

    return true;
}

bool bthci_usb_recv_compl_handler(const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state)
{
    bthci_save_data_to_btc_queue((uint8_t *)data, length);
    hal_usb_recv_epn(EP3BULK_OUT, usbbt_rx_buf, sizeof(usbbt_rx_buf));
    return true;
}

bool bthci_setcfg_handler(uint8_t configuration)
{
    return true;
}

int bthci_usb_io_init(void)
{
    if (!usb_tx_wait_sema_id) {
        usb_tx_wait_sema_id = osSemaphoreCreate(osSemaphore(usb_tx_wait_sema), 0);
        if (usb_tx_wait_sema_id == NULL) {
            TRACE(0, "create usb_tx_wait_sema_id fail\n");
            return -1;
        }
    }

    while (osSemaphoreGetCount(usb_tx_wait_sema_id)) {
        osStatus_t status = osSemaphoreAcquire(usb_tx_wait_sema_id, 100);
        if (status != osOK) {
            TRACE(0, "reset hci_usb_tx_sema fail,%d", status);
            break;
        }
    }

    return 0;
}

int bthci_usb_io_close(void)
{
    /* force release sema to avoid hci_usb_tx block the bthci_usb_io_close()*/
    osSemaphoreRelease(usb_tx_wait_sema_id);
    TRACE(1, "release hci_usb_tx_sema");

    return 0;
}

int bthci_usb_rx_start(void)
{
    return hal_usb_recv_epn(EP3BULK_OUT, usbbt_rx_buf, sizeof(usbbt_rx_buf));
}

int hci_usb_send_to_host(unsigned char *buf, uint16_t len)
{
    int ret;
    int retry_num = 20;

retry_send:
    ret = hal_usb_send_epn(EP3BULK_IN, buf, len, ZLP_AUTO);
    if (!ret) {
        ret = osSemaphoreWait(usb_tx_wait_sema_id, 3000);
        if(ret == 0){
            TRACE(0, "usb tx timeout");
            hal_usb_stop_ep(EP_IN, EP3BULK_IN);
        }
    } else {
        hal_usb_stop_ep(EP_IN, EP3BULK_IN);
        osDelay(10);
        // TRACE(0, "usb tx retry:%d %d", retry_num, ret);
        if (retry_num-- > 0) {
            goto retry_send;
        }
    }

    return ret;
}

void bthci_usb_register_io(void)
{
    bthci_io_t t_io = {0};

    t_io.io_init = bthci_usb_io_init;
    t_io.io_close = bthci_usb_io_close;
    t_io.rx_from_host = NULL;
    t_io.send_to_host = hci_usb_send_to_host;
    hci_register_io(&t_io);
}