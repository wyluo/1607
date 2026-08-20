/***************************************************************************
 *
 * Copyright 2023-2030 BES.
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
#include "platform_bt_downlink_adapter.h"
#include "platform_bt_uplink_adapter.h"
#include "nvrecord_ble.h"
#include "earbud_ux_api.h"
#include "bta_tws_audio_api.h"
#include "bta_bt_api.h"
#include "bta_tws_ux_api.h"
#include "bta_tws_factory_api.h"

#define CUSTOM_ADAPTER_DOWNLINK_TEST(str, ...) TR_INFO(TR_MOD(BT_SVC), "[don_cat]: " str, ##__VA_ARGS__)

custom_sniff_info_t tws_sniff_info;
custom_sniff_info_t mobile_sniff_info;

/*LEA link key*/
bool platform_get_lea_linkey(custom_base_bt_std_addr_t addr, uint8_t *linkey, uint8_t len)
{
    custom_base_bt_arr_addr_t handset_addr = {0};
    custom_base_bdaddr_to_little_endian(&addr, handset_addr.address);
    return nv_record_ble_record_find_ltk((uint8_t *)handset_addr.address, linkey, 0);
}
/*Sniff Params*/
static bool vivo_set_tws_sniff_info(bt_sniff_info_t *sniff_info)
{
    CUSTOM_ADAPTER_DOWNLINK_TEST("%s init tws sniff interval:%d sniff_slots:%d timeout_slots:%d",__func__,tws_sniff_info.maxInterval,\
        tws_sniff_info.attempt,tws_sniff_info.timeout);
    sniff_info->maxInterval     = tws_sniff_info.maxInterval;
    sniff_info->minInterval     = tws_sniff_info.minInterval;
    sniff_info->attempt         = tws_sniff_info.attempt;
    sniff_info->timeout         = tws_sniff_info.timeout;
    return true;
}
static bool vivo_set_mobile_sniff_info(bt_sniff_info_t *sniff_info)
{
    CUSTOM_ADAPTER_DOWNLINK_TEST("%s init mobile sniff interval:%d sniff_slots:%d timeout_slots:%d",__func__,mobile_sniff_info.maxInterval,\
        mobile_sniff_info.attempt,mobile_sniff_info.timeout);
        sniff_info->maxInterval     = mobile_sniff_info.maxInterval;
        sniff_info->minInterval     = mobile_sniff_info.minInterval;
        sniff_info->attempt         = mobile_sniff_info.attempt;
        sniff_info->timeout         = mobile_sniff_info.timeout;
        return true;
}
void vivo_adp_bt_set_handset_sniff_para(uint32_t interval,uint32_t sniff_slots,uint32_t timeout_slots)
{
    mobile_sniff_info.maxInterval = interval;
    mobile_sniff_info.minInterval = interval;
    mobile_sniff_info.attempt = sniff_slots;
    mobile_sniff_info.timeout = timeout_slots;
    bta_register_bt_sniff_config_callback(vivo_set_mobile_sniff_info);
}
void vivo_adp_bt_set_tws_sniff_para(uint32_t interval,uint32_t sniff_slots,uint32_t timeout_slots)
{
    tws_sniff_info.maxInterval = interval;
    tws_sniff_info.minInterval = interval;
    tws_sniff_info.attempt = sniff_slots;
    tws_sniff_info.timeout = timeout_slots;
    bta_tws_register_sniff_params_callback(vivo_set_tws_sniff_info);
}
/*SPP*/
bt_status_t custom_adp_bt_spp_create_port(bt_rfcomm_channel_t local_server_channel, const bta_uuid_t *uuid, const bt_spp_callbacks_t *callbacks,
                         const char *name, uint8_t name_len, uint16_t rx_buff_size)
{
    bta_spp_init(local_server_channel, uuid, callbacks, NULL, name, name_len, rx_buff_size);
    return BT_STS_SUCCESS;
}
void custom_adp_bt_spp_request_connecte(const bt_bdaddr_t *remote, uint8_t local_server_channel, const uint8_t *uuid, uint16_t uuid_len)
{
    bta_uuid_t uuid_t = {0};
    memcpy(uuid_t.data, uuid, uuid_len);
    uuid_t.len = uuid_len;
    bta_spp_initiate_connect(remote, (bt_rfcomm_channel_t)local_server_channel, &uuid_t);
}
void custom_adp_bt_spp_request_disconnect(bt_spp_connhdl_t connhdl, uint8_t reason)
{
    bta_spp_initiate_disconnect(connhdl, reason);
}
void custom_adp_bt_spp_send_data(bt_spp_connhdl_t connhdl, const uint8_t *data, uint16_t size)
{
    bta_spp_send_data(connhdl, data, size);
}
/*HFP*/
extern call_state_tracker_t g_call_tracker;

custom_base_bt_hfp_call_state_e vivo_adp_bt_hfp_get_call_status(const bt_bdaddr_t *remote)
{
    if (!remote)
    {
        CUSTOM_ADAPTER_DOWNLINK_TEST("erro invalid addr");
    }

    int curr_call_state = CUSTOM_BT_HFP_STATE_CALL_NONE;
    bt_hfp_call_state_t call_state = bta_hf_get_ciev_call_state(remote);
    bt_hfp_callsetup_state_t callsetup_state = bta_hf_get_ciev_callsetup_state(remote);
    bt_hfp_callheld_state_t callheld_state = bta_hf_get_ciev_callheld_state(remote);

    if (call_state == BT_HFP_CALL_PRESENT)
    {
        curr_call_state = CUSTOM_BT_HFP_STATE_CALL_ACTIVE;

        if (callheld_state == BT_HFP_CALLHELD_HOLD_AND_ACTIVE)
        {
            curr_call_state |= CUSTOM_BT_HFP_STATE_CALL_HELD;
        }

        if (callsetup_state == BT_HFP_CALLSETUP_INCOMING)
        {
            curr_call_state |= CUSTOM_BT_HFP_CALL_INCOMING;
        }

        if (callsetup_state == BT_HFP_CALLSETUP_OUTGOING ||
            callsetup_state == BT_HFP_CALLSETUP_ALERTING)
        {
            curr_call_state |= CUSTOM_BT_HFP_STATE_CALL_OUTGOING;
        }
    }
    else
    {
        if (callsetup_state == BT_HFP_CALLSETUP_INCOMING)
        {
            curr_call_state |= CUSTOM_BT_HFP_CALL_INCOMING;
        }

        if (callsetup_state == BT_HFP_CALLSETUP_OUTGOING ||
            callsetup_state == BT_HFP_CALLSETUP_ALERTING)
        {
            curr_call_state |= CUSTOM_BT_HFP_STATE_CALL_OUTGOING;
        }

        if (callheld_state == BT_HFP_CALLHELD_HOLD)
        {
            curr_call_state |= CUSTOM_BT_HFP_STATE_CALL_HELD;
        }
    }

    if (curr_call_state == CUSTOM_BT_HFP_STATE_CALL_NONE)
    {
        curr_call_state = CUSTOM_BT_HFP_STATE_CALL_HANGUP;
    }
    CUSTOM_ADAPTER_DOWNLINK_TEST("%s curr_call_state:%d",__func__,curr_call_state);
    return (custom_base_bt_hfp_call_state_e)curr_call_state;
}

/*MHDT*/
#if mHDT_SUPPORT
bool vivo_adp_bt_mhdt_is_conneted(const bt_bdaddr_t * addr)  //需要新开api
{
    btif_remote_device_t * remote_device =  app_bt_get_remote_dev_by_address(addr);
    return btif_me_mhdt_connected(remote_device);
}
void  vivo_adp_bt_get_bitrate(const bt_bdaddr_t *remote, uint8 *tx_data_rate, uint8 *rx_data_rate)//需要新开api
{
    btif_remote_device_t * remote_device =  app_bt_get_remote_dev_by_address(remote);
    btif_me_mhdt_get_bt_data_rate(remote_device,tx_data_rate,rx_data_rate);
}
#endif

static vivo_base_audio_codec_type_e vivo_adp_codec_type_convert(uint8_t input_codec)
{
    vivo_base_audio_codec_type_e output_codec = VIVO_BASE_AUDIO_CODEC_TYPE_UNKNOW;
    switch (input_codec)
    {
        case BT_A2DP_CODEC_TYPE_SBC:
        {
            output_codec = VIVO_BASE_AUDIO_CODEC_TYPE_SBC;
            break;
        }
        case BT_A2DP_CODEC_TYPE_MPEG2_4_AAC:
        {
            output_codec = VIVO_BASE_AUDIO_CODEC_TYPE_AAC;
            break;
        }
        case BT_A2DP_CODEC_TYPE_LDAC:
        {
            output_codec = VIVO_BASE_AUDIO_CODEC_TYPE_LDAC;
            break;
        }
        default:
            output_codec = VIVO_BASE_AUDIO_CODEC_TYPE_UNKNOW;
            break;
    }
    return output_codec;
}

vivo_base_audio_codec_type_e vivo_adp_bt_get_codec_type(const bt_bdaddr_t *remote)
{
    uint8_t device_id = bes_bt_me_get_device_id_from_address(remote);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);
#if mHDT_SUPPORT
    btif_remote_device_t * remote_device =  app_bt_get_remote_dev_by_address(remote);
    if (btif_me_mhdt_connected(remote_device))
    {
        return VIVO_BASE_AUDIO_CODEC_TYPE_LHDC;
    }
    else
#endif
    {
        return vivo_adp_codec_type_convert(curr_device->codec_type);
    }
    
}
bt_status_t vivo_continue_page_in_factory_mode(const bt_bdaddr_t *remote)
{
    return bta_tws_factory_page_with_page_timeout(remote, 0x2000, 0); // 0x2000slot = 8192slot = 5.12s
}

bt_status_t vivo_cancel_continue_page_in_factory_mode(const bt_bdaddr_t *remote)
{
    return bta_tws_factory_cancel_page(remote);
}
