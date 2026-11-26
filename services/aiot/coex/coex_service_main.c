/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#if defined(WIFI_BT_COEX_SERVICE)

#include "coex_service_main.h"
#include "hal_trace.h"

static uint8_t coex_service_user_bitmap = 0;

void coex_service_init(uint8_t user)
{
    // Initialized once, effective on first call.
    if (coex_service_user_bitmap == 0) {
        app_wifi_bt_ts_thread_init();
        app_wifi_bt_ts_init();
        app_wifi_status_init();
#ifdef WIFI_MODEM_COEX_ENABLE
        app_mdm_status_init();
#endif
        TRACE(0, "coex service initialized!! user=%x", user);
    }
    if (user == COEX_SRV_USER_WIFI) {
        if (coex_service_user_bitmap & BIT(COEX_SRV_USER_BT)) {
#if (WIFI_STACK_VER==2)
            /* When Wi-Fi is off, if BT has posted event to app_wifi_bt_ts_thread for
             * configuring coex parameters, then we should do this configuration right
             * here after Wi-Fi initialized.
            */
            app_bt_coex_param_reconfig();
#endif
        }
    }
    coex_service_user_bitmap |= BIT(user);
}

void coex_service_deinit(uint8_t user)
{
    coex_service_user_bitmap &= ~BIT(user);

    TRACE(0, "coex service deinit!! user=%x bitmap=%x", user, coex_service_user_bitmap);
    if (coex_service_user_bitmap == 0) {
#ifdef WIFI_MODEM_COEX_ENABLE
        app_mdm_status_deinit();
#endif
        app_wifi_status_deinit();
        app_wifi_bt_ts_deinit();
    }
}

uint8_t coex_service_user_bitmap_get(void)
{
    return coex_service_user_bitmap;
}

bool coex_service_is_init(void)
{
    return !!(coex_service_user_bitmap);
}
#endif /* WIFI_BT_COEX_SERVICE */
