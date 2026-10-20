/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifdef WIFI_ENABLE
#include "bwifi_interface.h"
#endif
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
// #include "app_custom_api.h"
#include "app_tws_ibrt.h"
#include "bta_tws_ux_api.h"
#ifdef BLE
#include "bta_ble_api.h"
#endif

struct earbuds_cmd {
    const char *cmd;
    int (*handler) (int argc, char *argv[]);
};

static int app_earbuds_open_box(int argc, char *argv[])
{
    bta_tws_box_event_entry(BTA_TWS_OPEN);
    bta_tws_box_event_entry(BTA_TWS_UNDOCK);
    return 0;
}

static int app_earbuds_close_box(int argc, char *argv[])
{
    bta_tws_box_event_entry(BTA_TWS_DOCK);
    bta_tws_box_event_entry(BTA_TWS_CLOSE);
    return 0;
}

static int app_earbuds_open_box_event_test(int argc, char *argv[])
{
    bta_tws_box_event_entry(BTA_TWS_OPEN);
    return 0;
}

static int app_earbuds_close_box_event_test(int argc, char *argv[])
{
    bta_tws_box_event_entry(BTA_TWS_CLOSE);
    return 0;
}

static int app_earbuds_fetch_out_box_event_test(int argc, char *argv[])
{
    bta_tws_box_event_entry(BTA_TWS_UNDOCK);
    return 0;
}

static int app_earbuds_put_in_box_event_test(int argc, char *argv[])
{
    bta_tws_box_event_entry(BTA_TWS_DOCK);
    return 0;
}

static int app_earbuds_bt_en(int argc, char *argv[])
{
    uint8_t enable = atoi(argv[1]);
    if (enable) {
        eshell_putstring("app_ui_bt_open");
        bta_tws_box_event_entry(BTA_TWS_OPEN);
    } else {
        eshell_putstring("app_ui_bt_close");
        bta_tws_box_event_entry(BTA_TWS_CLOSE);
    }
    return 0;
}

#ifdef BLE
static int app_earbuds_ble_adv_en(int argc, char *argv[])
{
    uint8_t enable = atoi(argv[1]);
    if (enable) {
        eshell_putstring("app_earbuds_ble_adv_en enable");
        bta_ble_force_switch_adv(BT_BLE_ADV_SWITCH_USER_BOX, true);
    } else {
        eshell_putstring("app_earbuds_ble_adv_en disable all");
        bta_ble_disconnect_all();
        bta_ble_force_switch_adv(BT_BLE_ADV_SWITCH_USER_BOX, false);
    }
    return 0;
}
#endif

static const struct earbuds_cmd earbuds_test_commands[] = {
    {"open_box",                app_earbuds_open_box},
    {"close_box",               app_earbuds_close_box},
    {"open_box_event_test",     app_earbuds_open_box_event_test},
    {"close_box_event_tes",     app_earbuds_close_box_event_test},
    {"fetch_out_box_event_test",app_earbuds_fetch_out_box_event_test},
    {"put_in_box_event_test",   app_earbuds_put_in_box_event_test},
    {"bt_en",                   app_earbuds_bt_en},
#ifdef BLE
    {"blealladv",               app_earbuds_ble_adv_en},
#endif
};

static void earbuds_tws_test(int argc, char *argv[])
{
    eshell_putstring("enter %s cmd \r\n", __func__);
    if(argc < 2) {
        eshell_putstring("too few argument!!!\r\n");
        eshell_putstring("earbuds open_box/close_box\r\n");
        eshell_putstring("earbuds bt_en 1/0\r\n");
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
