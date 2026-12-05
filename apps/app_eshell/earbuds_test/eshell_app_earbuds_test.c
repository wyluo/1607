
/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifdef IBRT_UI
#include "stdlib.h"
#include "string.h"
#include "eshell.h"
#include "app_eshell.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
#include "bta_tws_ux_api.h"
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
#include "app_headset.h"
#endif
#ifdef BLE
#include "bta_ble_api.h"
#endif
struct earbuds_cmd {
    const char *cmd;
    int (*handler) (int argc, char *argv[]);
};
static int app_earbuds_open_box(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_box_event_entry(BTA_TWS_OPEN);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    app_bta_box_event_entry(APP_HEADSET_OPEN);
#endif
    return 0;
}
static int app_earbuds_close_box(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_box_event_entry(BTA_TWS_CLOSE);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    app_bta_box_event_entry(APP_HEADSET_CLOSE);
#endif
    return 0;
}
static int app_earbuds_undock(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_box_event_entry(BTA_TWS_UNDOCK);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    app_bta_box_event_entry(APP_HEADSET_UNDOCK);
#endif
    return 0;
}
static int app_earbuds_dock(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_box_event_entry(BTA_TWS_DOCK);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    app_bta_box_event_entry(APP_HEADSET_DOCK);
#endif
    return 0;
}
static int app_earbuds_wear_up(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_box_event_entry(BTA_TWS_WEAR_UP);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    app_bta_box_event_entry(APP_HEADSET_WEAR_UP);
#endif
    return 0;
}
static int app_earbuds_wear_down(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_box_event_entry(BTA_TWS_WEAR_DOWN);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    app_bta_box_event_entry(APP_HEADSET_WEAR_DOWN);
#endif
    return 0;
}
static int app_earbuds_enter_pairing(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_enable_pairing_mode(true);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    bta_enable_pairing_mode(true);
#endif
    return 0;
}
static int app_earbuds_exit_pairing(int argc, char *argv[])
{
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    bta_tws_enable_pairing_mode(false);
#endif
#ifdef BT_SVC_FW_PRODUCT_HEADSET
    bta_enable_pairing_mode(false);
#endif
    return 0;
}
static int app_earbuds_ble_adv_en(int argc, char *argv[])
{
#ifdef BLE
    if (argc < 2) {
        eshell_putstring("usage: earbuds blealladv 1/0\r\n");
        return -1;
    }
    uint8_t enable = atoi(argv[1]);
    if (enable) {
        eshell_putstring("app_earbuds_ble_adv_en enable\r\n");
        bta_ble_force_switch_adv(BT_BLE_ADV_SWITCH_USER_BOX, true);
    } else {
        eshell_putstring("app_earbuds_ble_adv_en disable all\r\n");
        bta_ble_disconnect_all();
        bta_ble_force_switch_adv(BT_BLE_ADV_SWITCH_USER_BOX, false);
    }
#endif
    return 0;
}
static const struct earbuds_cmd earbuds_test_commands[] = {
    {"open",                    app_earbuds_open_box},
    {"close",                   app_earbuds_close_box},
    {"undock",                  app_earbuds_undock},
    {"dock",                    app_earbuds_dock},
    {"wear_up",                 app_earbuds_wear_up},
    {"wear_down",               app_earbuds_wear_down},
    {"enter_pairing",           app_earbuds_enter_pairing},
    {"exit_pairing",            app_earbuds_exit_pairing},
    {"blealladv",               app_earbuds_ble_adv_en},
};
static void earbuds_tws_test(int argc, char *argv[])
{
    eshell_putstring("enter %s cmd \r\n", __func__);
    if(argc < 2) {
        eshell_putstring("too few argument!!!\r\n");
        eshell_putstring("earbuds open/close\r\n");
        eshell_putstring("earbuds dock/undock\r\n");
        eshell_putstring("earbuds wear_up/wear_down\r\n");
        eshell_putstring("earbuds enter_pairing/exit_pairing\r\n");
        eshell_putstring("earbuds blealladv 1/0\r\n");
        return;
    }
    for (int i = 0;i < sizeof(earbuds_test_commands) / sizeof(struct earbuds_cmd); i++) {
        if (!memcmp(argv[1], earbuds_test_commands[i].cmd, strlen(earbuds_test_commands[i].cmd))) {
            eshell_putstring("enter %s cmd argc:%d\r\n", earbuds_test_commands[i].cmd, argc);
            earbuds_test_commands[i].handler(argc - 1, &argv[1]);
            break;
        }
    }
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "earbuds", "earbuds open_box/close_box", earbuds_tws_test);
#endif
