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
#ifdef CUSTOMER_ADAPTER_HM_SUPPORT

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_logger.h"

#include "plat_types.h"

extern void hm_adapt_heap_init(void);
extern int hm_adapt_usb_setup(void);
extern int hm_adapt_bt_setup(void);
extern int hm_adapt_le_setup(void);
extern int hm_adapt_bc_setup(void);
extern int hm_adapt_ui_setup(void);
extern void bta_ui_a2dp_player_load_mtu(void);

#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_CO"

extern int hm_adapt_test_init(void);

#define HM_ADAPT_GEN_MSG_MAP_ITEM(type)     { .id = HM_LIB_MSG_##type, .str = #type }

struct hm_adapt_msg_map
{
    uint16_t id;
    const char* str;
} g_hm_adapt_msg_map[] =
{
    HM_ADAPT_GEN_MSG_MAP_ITEM(SYS_PROBE_DONE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(SYS_STARTUP_DONE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(SYS_HEARTBEAT_1S),

    HM_ADAPT_GEN_MSG_MAP_ITEM(BATTERY_CHARGER_IN_OUT),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BATTERY_CHARGER_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BATTERY_PERCENT_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BATTERY_REPORT_ALARM),

    HM_ADAPT_GEN_MSG_MAP_ITEM(WEAR_STATE_UPDATE),

    HM_ADAPT_GEN_MSG_MAP_ITEM(KEY_EVENT),
    HM_ADAPT_GEN_MSG_MAP_ITEM(KEY_FUNC),

    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_ENABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_DISABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_ENTRY_PAIRING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_EXIT_PAIRING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_ENTRY_RECONNECTING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_EXIT_RECONNECTING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_MODE_CHANGED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_NEW_DEVICE_PAIRED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_ACL_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_MEDIA_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_MEDIA_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_MEDIA_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CALL_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CALL_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CALL_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CALL_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CONTROL_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CONTROL_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CONTROL_VOLUME_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BT_CONTROL_PLAYBACK_STATE_UPDATE),

    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_ENABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_DISABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_ENTRY_PAIRING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_EXIT_PAIRING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_ENTRY_RECONNECTING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_EXIT_RECONNECTING),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_MEDIA_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_MEDIA_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_MEDIA_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_CALL_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_CALL_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_CALL_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_CONTROL_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_CONTROL_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(LEA_CONTROL_VOLUME_UPDATE),

    HM_ADAPT_GEN_MSG_MAP_ITEM(APP_DATA_RX),
    HM_ADAPT_GEN_MSG_MAP_ITEM(APP_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(APP_DISCONNECTED),

    HM_ADAPT_GEN_MSG_MAP_ITEM(APP_DATAPATH_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(APP_DATAPATH_DISCONNECTED),

    HM_ADAPT_GEN_MSG_MAP_ITEM(DONGLE_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(DONGLE_DISCONNECTED),

    HM_ADAPT_GEN_MSG_MAP_ITEM(BLE_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BLE_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BLE_MTU_EXCHANGE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BLE_PAIRING_DONE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BLE_ENCRYPT),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BLE_CONN_PARAM_UPDATED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(BLE_GATT_CCCD_CHANGED),

    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_ENABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_DISABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_ENTRY_SCAN),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_EXIT_SCAN),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_ENTRY_SYNC),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_EXIT_SYNC),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_STREAM_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_GROUP_INFO_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(AURACAST_PA_BASE_UPDATE),

    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_ENABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_DISABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_PLUGGED_IN),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_PLUGGED_OUT),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_MEDIA_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_MEDIA_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_MEDIA_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_CALL_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_CALL_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_CALL_STATE_UPDATE),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_CONTROL_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_CONTROL_DISCONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(USB_CONTROL_VOLUME_UPDATE),

    HM_ADAPT_GEN_MSG_MAP_ITEM(GEMINI_ENABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(GEMINI_DISABLED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(GEMINI_CONNECTED),
    HM_ADAPT_GEN_MSG_MAP_ITEM(GEMINI_DISCONNECTED),

    HM_ADAPT_GEN_MSG_MAP_ITEM(BUTT),
};

static const char* hm_adapt_get_msg_str(uint32_t msg_id)
{
    msg_id &= 0x0000FFFF;

    for (uint32_t i = 0; i < ARRAY_SIZE(g_hm_adapt_msg_map); i++)
    {
        if (g_hm_adapt_msg_map[i].id == msg_id)
        {
            return g_hm_adapt_msg_map[i].str;
        }
    }

    return "UNKNOWN";
}

WEAK int32_t hm_adapt_send_message(uint32_t id,
                                   uint32_t param0,
                                   uint32_t param1,
                                   uint32_t param2,
                                   uint32_t param3)
{

    switch (id)
    {
    case HM_LIB_MSG_AURACAST_EXIT_SYNC:
    {
        hm_adapt_free((void *)param1);
    }   break;
    case HM_LIB_MSG_AURACAST_STREAM_STATE_UPDATE:
    {
        hm_adapt_free((void *)param0);
    }   break;
    case HM_LIB_MSG_AURACAST_GROUP_INFO_UPDATE:
    {
        hm_adapt_free((void *)param0);
    }   break;
    case HM_LIB_MSG_AURACAST_PA_BASE_UPDATE:
    {
        hm_adapt_free((void *)param0);
    }   break;
    default:
    {
    }   break;
    }

    return 0;
}

int32_t hm_adapt_send_sdk_message_to_lib(uint32_t id,
                                         uint32_t param0,
                                         uint32_t param1,
                                         uint32_t param2,
                                         uint32_t param3)
{
    HM_LOG_I("(HM MSG 0x%04x)[%s] (0x%x,0x%x,0x%x,0x%x)", *(((uint16_t *)&id)), hm_adapt_get_msg_str(id), param0, param1, param2, param3);

    return hm_adapt_send_message(id, param0, param1, param2, param3);
}

int hm_adapt_customer_init(void)
{
    return 0;
}

int hm_adapt_customer_setup(void)
{
    return 0;
}

int hm_adapt_customer_deinit(void)
{
    return 0;
}

int hm_adapt_internal_init(void)
{
    hm_adapt_heap_init();
    hm_adapt_usb_setup();
    bta_ui_a2dp_player_load_mtu();
    hm_adapt_bt_setup();
    hm_adapt_le_setup();
    hm_adapt_bc_setup();
    hm_adapt_ui_setup();

#if defined(CUSTOMER_HM_ADAPTER_TEST)
    hm_adapt_test_init();
#endif

    return 0;
}

#endif // CUSTOMER_ADAPTER_HM_SUPPORT
