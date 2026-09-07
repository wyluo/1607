/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <nuttx/config.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "fcntl.h"
#include "strings.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include <time.h>
#include "hal_sleep.h"
#include "me_api.h"

int nuttx_set_epta_params(int32_t wifi_duration, int32_t bt_duration)
{
#ifdef __WIFI_APP_SUPPORT__
    return netdev_set_epta_params(wifi_duration*1000,bt_duration*1000,0);
#else
    return 0;
#endif
}

void nuttx_set_epta_test_flag(int32_t wifi_duration, int32_t bt_duration, bool flag)
{
#ifdef __WIFI_APP_SUPPORT__
    return wsm_epta_test_set(wifi_duration*1000,bt_duration*1000,flag);
#else
    return;
#endif
}

void nuttx_set_state_notify(int32_t coex_bt_state)
{
#ifdef __WIFI_APP_SUPPORT__
    coex_bt_state_notify(coex_bt_state);
    return;
#else
    return;
#endif
}

void nuttx_set_force_switch(void)
{
#ifdef __WIFI_APP_SUPPORT__
    //set wifi/bt time slot force to switch
    fprintf(stderr, "[wsm_oper] default 0x%x.\n",*(volatile uint32_t *)(0x82c01000));
    *(volatile uint32_t *)(0x82c01000) = 0x106b;
    fprintf(stderr, "[wsm_oper] write 0x%x.\n",*(volatile uint32_t *)(0x82c01000));

    return;
#else
    return;
#endif
}

