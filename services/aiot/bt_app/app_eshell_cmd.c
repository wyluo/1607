#include <stdio.h>
#include <stdarg.h>
#include "plat_types.h"
#include "string.h"
#include "stdlib.h"
#include "hal_trace.h"
#include "app_bt.h"
#include "bta_tws_ux_api.h"
#ifdef  BT_SVC_FW_PRODUCT_HEADSET
#include "app_headset.h"
#endif

#ifdef UTILS_ESHELL_EN
#ifndef BLE_ONLY_ENABLED
#include "eshell.h"
static void bt_accessmode_set_cmd(int argc, char *argv[])
{
    uint8_t bt_mode;
    bt_mode = atoi(argv[1]);
    eshell_putstring("%s bt_mode:%d", __func__, bt_mode);
#if defined(IBRT) && defined(IBRT_UI)
    if(bt_mode > 0){
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
        bta_tws_box_event_entry(BTA_TWS_OPEN);
#endif
#ifdef  BT_SVC_FW_PRODUCT_HEADSET
        app_bta_box_event_entry(APP_HEADSET_OPEN);
#endif
    }
#endif
    app_bt_set_access_mode(bt_mode);
    if (bt_mode > 2) {
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
        bta_tws_enable_pairing_mode(true);
#endif
#ifdef  BT_SVC_FW_PRODUCT_HEADSET
        bta_enable_pairing_mode(true);
#endif
    }
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "bt_accessmode_set", "set bt accessmode", bt_accessmode_set_cmd);
#endif
#endif
