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

#include <cstdio>
#include <cstring>

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_logger.h"

#include "bes_hm_adapt_if.h"

#include "app_trace_rx.h"

#include "bt_types.h"

#include "bta_ble_api.h"


#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_ADAPT_TEST"


#define INPUT_ADDRESS_FMT_STR   "%x:%x:%x:%x:%x:%x"

typedef struct
{
    const char* string;
    void (*cmd_function)(const char* p, uint32_t p_len);
} cmd_table_item_t;

static bool str2bdaddr(const char* p, uint32_t len, struct bdaddr_t *out_addr)
{
    int bytes[BT_BD_ADDR_LEN] = {0};

    if (len < 17)
    {
        HM_LOG_E("%s unexpected len %d", p ? p : "NULL", len);
        return false;
    }

    if (BT_BD_ADDR_LEN != sscanf(p, INPUT_ADDRESS_FMT_STR, bytes + 0, bytes + 1, bytes + 2, bytes + 3, bytes + 4, bytes + 5))
    {
        HM_LOG_E("%s parse fail", p);
        return false;
    }

    bt_bdaddr_t addr =
    {{
        (uint8_t)(bytes[0] & 0xff),
        (uint8_t)(bytes[1] & 0xff),
        (uint8_t)(bytes[2] & 0xff),
        (uint8_t)(bytes[3] & 0xff),
        (uint8_t)(bytes[4] & 0xff),
        (uint8_t)(bytes[5] & 0xff),
    }};

    *out_addr = addr;

    return true;
}

static void cmd_local_ble_addr_get(const char* p, uint32_t p_len)
{
    uint8_t addr[BT_BD_ADDR_LEN] = { 0 };
    hm_adapt_ble_get_local_addr(addr);
    HM_LOG_D("%s %x:%x:%x:%x:%x:%x", __func__, addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);
}

static void cmd_custom_appadv_set(const char* p, uint32_t p_len)
{
    uint8_t adv_data[256];
    hm_ble_adv_param_t param = {
        .adv_interval_ms = 30,
        .connectable = true,
        .scannable = true,
        .use_legacy_pdu = true,
        .own_addr_type = 0x00,
    };
    if (p_len < 256 - 2 - 2)
    {
        adv_data[0] = p_len + 1 + 2;
        adv_data[1] = 0xFF;
        *(uint16_t *)(adv_data + 2) = 0x02B0;
        memcpy(adv_data + 4, p, p_len);
        hm_adapt_ble_appadv_set(&param, adv_data, p_len + 2 + 2);
    }
    else
    {
        HM_LOG_E("%s not data len", __func__);
    }
}

static void cmd_custom_appadv_start(const char* p, uint32_t p_len)
{
    hm_adapt_ble_appadv_start();
}

static void cmd_custom_appadv_stop(const char* p, uint32_t p_len)
{
    hm_adapt_ble_appadv_stop();
}

static void cmd_custom_dongleadv_set(const char* p, uint32_t p_len)
{
    uint8_t adv_data[256] = { HM_DONGLE_ADV_DATA };
    hm_ble_adv_param_t param = {
        .adv_interval_ms = 30,
        .connectable = true,
        .scannable = true,
        .use_legacy_pdu = false,
        .own_addr_type = 0x00,
    };
    if (HM_DONGLE_ADV_DATA_LEN < 256)
    {
        hm_adapt_ble_dongleadv_set(&param, adv_data, HM_DONGLE_ADV_DATA_LEN);
    }
    else
    {
        HM_LOG_E("%s adv data len %d exceeds 256 bytes", __func__, HM_DONGLE_ADV_DATA_LEN);
    }
}

static void cmd_custom_dongleadv_start(const char* p, uint32_t p_len)
{
    hm_adapt_ble_dongleadv_start();
}

static void cmd_custom_dongleadv_stop(const char* p, uint32_t p_len)
{
    hm_adapt_ble_dongleadv_stop();
}

static void cmd_bluetooth_reconn_pair(const char* p, uint32_t p_len)
{
    hm_adapt_bluetooth_reconn_pair(1, 5);
}

static void cmd_bluetooth_enter_pairing(const char* p, uint32_t p_len)
{
    hm_adapt_bluetooth_entry_manual_pairing(120);
}

static void cmd_bt_reconn(const char* p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    if (str2bdaddr(p, p_len, &btAddr))
    {
        hm_adapt_bt_reconn(btAddr.address, 10);
    }
}

static void cmd_bt_disconn(const char* p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    if (str2bdaddr(p, p_len, &btAddr))
    {
        hm_adapt_bt_disconn(btAddr.address);
    }
}

static void cmd_ble_reconn(const char* p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    if (str2bdaddr(p, p_len, &btAddr))
    {
        hm_adapt_ble_reconn(btAddr.address, 10);
    }
}

static void cmd_ble_disconn(const char* p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    if (str2bdaddr(p, p_len, &btAddr))
    {
        hm_adapt_ble_disconn(btAddr.address);
    }
}

static void cmd_bt_music_play(const char* p, uint32_t p_len)
{
    hm_adapt_bt_music_play();
}

static void cmd_bt_music_pause(const char* p, uint32_t p_len)
{
    hm_adapt_bt_music_pause();
}

static void cmd_bt_music_forward(const char* p, uint32_t p_len)
{
    hm_adapt_bt_music_forward();
}

static void cmd_bt_music_backward(const char* p, uint32_t p_len)
{
    hm_adapt_bt_music_backward();
}

static void cmd_bt_music_next_track(const char *p, uint32_t p_len)
{
    hm_adapt_bt_next_track();
}

static void cmd_bt_music_prev_track(const char *p, uint32_t p_len)
{
    hm_adapt_bt_prev_track();
}

static void cmd_bt_vol_up(const char* p, uint32_t p_len)
{
    hm_adapt_bt_volume_up();
}

static void cmd_bt_vol_down(const char* p, uint32_t p_len)
{
    hm_adapt_bt_volume_down();
}

static void cmd_lea_music_play(const char* p, uint32_t p_len)
{
    hm_adapt_lea_music_play();
}

static void cmd_lea_music_pause(const char* p, uint32_t p_len)
{
    hm_adapt_lea_music_pause();
}

static void cmd_lea_music_forward(const char* p, uint32_t p_len)
{
    hm_adapt_lea_music_forward();
}

static void cmd_lea_music_backward(const char* p, uint32_t p_len)
{
    hm_adapt_lea_music_backward();
}

static void cmd_lea_music_next_track(const char* p, uint32_t p_len)
{
    hm_adapt_lea_next_track();
}

static void cmd_lea_music_prev_track(const char* p, uint32_t p_len)
{
    hm_adapt_lea_prev_track();
}

static void cmd_lea_vol_up(const char* p, uint32_t p_len)
{
    hm_adapt_lea_volume_up();
}

static void cmd_lea_vol_down(const char* p, uint32_t p_len)
{
    hm_adapt_lea_volume_down();
}

static void cmd_hls_gdcp_setup(const char* p, uint32_t p_len)
{
    hm_adapt_ble_app_register_service();
}

extern "C" uint8_t bts_ble_get_conidx_by_addr(const ble_bdaddr_t *peer_addr);
static void cmd_hls_gdcp_send_notification(hm_gatt_char_e chara, const char* p, uint32_t p_len)
{
    ble_bdaddr_t bleAddr;
    bleAddr.addr_type = 0;
    if (str2bdaddr(p, p_len, (bt_bdaddr_t *)&bleAddr.addr))
    {
        uint8_t conidx = bts_ble_get_conidx_by_addr(&bleAddr);
        uint16_t connhdl = bta_ble_get_conhdl_by_conidx(conidx);
        uint8_t dummy_data[20] = {
            0xFF, 0xFE, 0xFD, 0xFC, 0xFB, 0xFA, 0xF9, 0xF8, 0xF7, 0xF6,
            0xF5, 0xF4, 0xF3, 0xF2, 0xF1, 0xF0, 0xEF, 0xEE, 0xED, 0xEC,
        };
        hm_adapt_gatt_send_notification(connhdl, chara, dummy_data, sizeof(dummy_data));
    }
}

static void cmd_hls_gdcp_send_rx_ntf(const char* p, uint32_t p_len)
{
    cmd_hls_gdcp_send_notification(HM_GATT_CHAR_RX, p, p_len);
}

static void cmd_hls_gdcp_send_aux_ntf(const char* p, uint32_t p_len)
{
    cmd_hls_gdcp_send_notification(HM_GATT_CHAR_AUXILIARY, p, p_len);
}

static void cmd_hls_gdcp_send_uplink_ntf(const char* p, uint32_t p_len)
{
    cmd_hls_gdcp_send_notification(HM_GATT_CHAR_UPLINK, p, p_len);
}

static void cmd_hls_gdcp_send_downlink_ntf(const char* p, uint32_t p_len)
{
    cmd_hls_gdcp_send_notification(HM_GATT_CHAR_DOWNLINK, p, p_len);
}

static void cmd_load_bt_pairing_list(const char* p, uint32_t p_len)
{
    hm_bt_paired_list_t list = { 0 };
    hm_adapt_bt_pair_load_list(&list);
    HM_LOG_D("[BT] pair_l record count is %d", list.count);
    for (int i = 0; i < list.count; i++)
    {
        HM_LOG_D(
            "[BT] pair_l[%d] {addr:%02x%02x%02x%02x%02x%02x,a2dp_vol:%d,hfp_vol:%d,name:%s}", i,
            list.devices[i].addr[0], list.devices[i].addr[1], list.devices[i].addr[2],
            list.devices[i].addr[3], list.devices[i].addr[4], list.devices[i].addr[5],
            list.devices[i].a2dp_vol, list.devices[i].hfp_vol, list.devices[i].name
        );
        DUMP8("0x%02x ", list.devices[i].link_key, HM_BT_LINK_KEY_SIZE);
    }
}

static void cmd_load_ble_pairing_list(const char* p, uint32_t p_len)
{
    hm_ble_paired_list_t list = { 0 };
    hm_adapt_ble_pair_load_list(&list);
    HM_LOG_D("[LE] pair_l record count is %d", list.count);
    for (int i = 0; i < list.count; i++)
    {
        HM_LOG_D(
            "[LE] pair_l[%d] {addr:%02x%02x%02x%02x%02x%02x,addr_type:%d,name:%s}", i,
            list.devices[i].addr[0], list.devices[i].addr[1], list.devices[i].addr[2],
            list.devices[i].addr[3], list.devices[i].addr[4], list.devices[i].addr[5],
            list.devices[i].addr_type, list.devices[i].name
        );
        DUMP8("0x%02x ", list.devices[i].ltk, HM_BLE_LTK_SIZE);
    }
}

static void cmd_selfscan_start_scan(const char* p, uint32_t p_len)
{
    hm_adapt_auracast_start_scan(0);
}

static void cmd_selfscan_stop_scan(const char* p, uint32_t p_len)
{
    hm_adapt_auracast_stop_scan();
}

extern void app_bis_selfscan_dp_rx_data_handler(const uint8_t *rx_data, uint16_t data_len);

static void cmd_selfscan_start_sync(const char* p, uint32_t p_len)
{
    const uint16_t fmt_addr_str_len = strlen(INPUT_ADDRESS_FMT_STR);
    const uint32_t min_len = fmt_addr_str_len + sizeof(uint8_t) * 2;
    const uint32_t max_len = fmt_addr_str_len + sizeof(uint8_t) * 3 + HM_BC_CODE_LEN;

    if (p_len > max_len || p_len < min_len)
    {
        HM_LOG_E("%s unexpected len %d, expect %d <= len <= %d", __func__, p_len, min_len, max_len);
        return;
    }

    uint32_t offset = 0;

    ble_bdaddr_t bleAddr;
    if (!str2bdaddr(p, p_len, (bt_bdaddr_t *)bleAddr.addr))
    {
        HM_LOG_E("%s args parse failed, expected e.g. bb:9a:78:56:23:12,0,sssg", p);
        return;
    }

    offset += fmt_addr_str_len;
    offset += 1; // sizeof(',')

    bleAddr.addr_type = p[offset] - '0';
    offset += 1; // skip addr type
    HM_LOG_I(
        "%s select group %02x%02x%02x%02x%02x%02x, type %d", __func__,
        bleAddr.addr[0], bleAddr.addr[1], bleAddr.addr[2], bleAddr.addr[3], bleAddr.addr[4], bleAddr.addr[5],
        bleAddr.addr_type
    );
    if (bleAddr.addr_type < 0 || bleAddr.addr_type > 9)
    {
        HM_LOG_E("%s invalid address type %d, expected 0-9", __func__, bleAddr.addr_type);
        return;
    }
    offset += 1; // sizeof(',')

    // Parse the bcast_code as a string
    uint8_t bcast_code_len = p_len - offset;
    if (bcast_code_len > HM_BC_CODE_LEN)
    {
        HM_LOG_E("%s bcast_code length %d exceeds maximum length %d", __func__, bcast_code_len, HM_BC_CODE_LEN);
        return;
    }

    char bcast_code[HM_BC_CODE_LEN + 1]; // +1 for null terminator
    strncpy(bcast_code, p + offset, bcast_code_len);
    bcast_code[bcast_code_len] = '\0'; // Ensure null termination

    HM_LOG_I("%s bcast_code: %s", __func__, bcast_code);

    hm_adapt_auracast_select_group(bleAddr.addr, bleAddr.addr_type, (uint8_t *)bcast_code, bcast_code_len);
}

static void cmd_selfscan_stop_sync(const char* p, uint32_t p_len)
{
    hm_adapt_auracast_unselect_group();
}

static void cmd_factory_reset(const char *p, uint32_t p_len)
{
    hm_adapt_bluetooth_factory_reset();
}

static void cmd_custom_bluetooth_set_mode(const char* p, uint32_t p_len)
{
    if (p == NULL) {
        HM_LOG_I("null cmd");
        return;
    }

    uint8_t mode = *(uint8_t *)p - '0'; 
    hm_adapt_bluetooth_set_mode((hm_bluetooth_mode_e)mode);
}

static const cmd_table_item_t cmd_table[] =
{
    { "local_ble_addr_get", cmd_local_ble_addr_get },

    { "custom_appadv_set", cmd_custom_appadv_set },
    { "custom_appadv_start", cmd_custom_appadv_start },
    { "custom_appadv_stop", cmd_custom_appadv_stop },

    { "custom_dongleadv_set", cmd_custom_dongleadv_set },
    { "custom_dongleadv_start", cmd_custom_dongleadv_start },
    { "custom_dongleadv_stop", cmd_custom_dongleadv_stop },

    { "reconn_pair", cmd_bluetooth_reconn_pair },
    { "enter_pairing", cmd_bluetooth_enter_pairing },

    { "bt_reconn",  cmd_bt_reconn},
    { "bt_disconn",  cmd_bt_disconn},

    { "lea_reconn", cmd_ble_reconn },
    { "lea_disconn", cmd_ble_disconn },

    { "bt_music_play", cmd_bt_music_play },
    { "bt_music_pause", cmd_bt_music_pause },
    { "bt_music_forward", cmd_bt_music_forward },
    { "bt_music_backward", cmd_bt_music_backward },
    { "bt_music_next_track", cmd_bt_music_next_track },
    { "bt_music_prev_track", cmd_bt_music_prev_track },
    { "bt_vol_up", cmd_bt_vol_up },
    { "bt_vol_down", cmd_bt_vol_down },

    { "lea_music_play", cmd_lea_music_play },
    { "lea_music_pause", cmd_lea_music_pause },
    { "lea_music_forward", cmd_lea_music_forward },
    { "lea_music_backward", cmd_lea_music_backward },
    { "lea_music_next_track", cmd_lea_music_next_track },
    { "lea_music_prev_track", cmd_lea_music_prev_track },
    { "lea_vol_up", cmd_lea_vol_up },
    { "lea_vol_down", cmd_lea_vol_down },

    { "hls_gdcp_setup", cmd_hls_gdcp_setup },
    { "hls_gdcp_send_rx_ntf", cmd_hls_gdcp_send_rx_ntf },
    { "hls_gdcp_send_aux_ntf", cmd_hls_gdcp_send_aux_ntf },
    { "hls_gdcp_send_uplink_ntf", cmd_hls_gdcp_send_uplink_ntf },
    { "hls_gdcp_send_downlink_ntf", cmd_hls_gdcp_send_downlink_ntf },

    { "load_bt_pairing_list", cmd_load_bt_pairing_list },
    { "load_ble_pairing_list", cmd_load_ble_pairing_list },

    { "selfscan_start_scan", cmd_selfscan_start_scan }, /** hm_adapt:selfscan_start_scan */
    { "selfscan_stop_scan", cmd_selfscan_stop_scan }, /** hm_adapt:selfscan_stop_scan */
    { "selfscan_start_sync", cmd_selfscan_start_sync }, /** e.g. hm_adapt:selfscan_start_sync|bb:9a:78:56:23:12,0,sssg . (addr=0x123456789abb,addr_type=0,bc_code="sssg") */
    { "selfscan_stop_sync", cmd_selfscan_stop_sync }, /** hm_adapt:selfscan_stop_sync */

    { "bluetooth_set_mode", cmd_custom_bluetooth_set_mode}, /** hm_adapt:bluetooth_set_mode|0  hm_adapt:bluetooth_set_mode|1 **/
    { "factory_reset", cmd_factory_reset },
};

static unsigned int cmd_callback(unsigned char *buf, unsigned int len)
{
    TRACE(0, "hm_adapt: %s", buf);

    constexpr uint8_t ITEM_NUM = sizeof(cmd_table) / sizeof(cmd_table_item_t);
    int index = 0;

    for (; index < ITEM_NUM; ++index)
    {
        if ((strncmp((char*)buf, cmd_table[index].string, strlen(cmd_table[index].string)) == 0) ||
             strstr(cmd_table[index].string, (char*)buf))
        {
            unsigned int p_len = 0;
            char *p = strstr((char*)buf, "|");
            if(p != NULL)
            {
                ++p;
                p_len = len - (p - (char *)buf);
            }

            cmd_table[index].cmd_function(p, p_len);
            break;
        }
    }

    if (ITEM_NUM == index)
    {
        TRACE(0, "headset: %s not found", __func__);
    }

    return 0;
}

int hm_adapt_test_init()
{
    app_trace_rx_register("hm_adapt", cmd_callback);
    return 0;
}

#endif
