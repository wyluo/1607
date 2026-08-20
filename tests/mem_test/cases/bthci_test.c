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
#ifdef BTHCI_TEST
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "mem_test.h"

#ifdef BTH_BT_TEST
extern int bth_test(void);
#else
#include "bt_drv.h"
#include "bt_drv_interface.h"

#define RESPONSE_TIMEOUT_MS    1000

static const uint8_t sendbuf1[12] = {0x01, 0x81, 0xfc, 0x08, 0xbf, 0xee, 0xcd, 0xfa, 0xdb, 0xbd, 0x7b, 0x87};
static const uint8_t sendbuf2[4] = {0x01,0x03,0x0c,0x00};

void btdrv_poweron(uint8_t en);
int bthci_test_response = 0;

int bt_hci_cmd_test(void)
{
    int err = 0;
    uint32_t time = 0;

    TRACE(0,"========> BTHCI TEST START");

    btdrv_poweron(BT_POWERON);
    TRACE(0, "========> BT POWER ON DONE");
    btdrv_hciopen();
    TRACE(0, "========> HCI OPEN DONE");

    bthci_test_response = 0;
    TRACE(0, "========> SEND DATA1 ...");
    btdrv_SendData(sendbuf1,sizeof(sendbuf1));
    time = flash_hal_sys_timer_get();

    TRACE(0, "========> WAITING RSP1 ...");
    while(1){
        if((TICKS_TO_MS(flash_hal_sys_timer_get() - time)) > RESPONSE_TIMEOUT_MS){
            err = 1;
            TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
            goto exit;
        }

        if(bthci_test_response == 1){
            err = 0;
            TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
            break;
        }
        flash_hal_sys_timer_delay(MS_TO_TICKS(2));
    }
    TRACE(0, "========> RSP1 DONE");

    TRACE(0, "========> SEND DATA2 ...");
    bthci_test_response = 0;
    btdrv_SendData(sendbuf2,sizeof(sendbuf2));
    time = flash_hal_sys_timer_get();

    TRACE(0, "========> WAITING RSP2 ...");
    while(1){
        if((TICKS_TO_MS(flash_hal_sys_timer_get() - time)) > RESPONSE_TIMEOUT_MS){
            err = 1;
            TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
            goto exit;
        }

        if(bthci_test_response == 1){
            err = 0;
            TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
            break;
        }
        flash_hal_sys_timer_delay(MS_TO_TICKS(2));
    }
    TRACE(0, "========> RSP2 DONE");
exit:
    return err;
}
#endif

int bthci_test(void *arguments)
{
    int err = 0;

#ifdef BTH_BT_TEST
    err = bth_test();
#else
    err = bt_hci_cmd_test();
#endif

    return err;
}

MTEST_CASE_DEF(bthci_test_inst,
    "BTHCI_TEST",
    MTEST_MODULE_BTHCI,
    MTEST_CASE_BTHCI,
    MTEST_ERRCODE_BTHCI,
    bthci_test,
    NULL,
    NULL);

#endif
