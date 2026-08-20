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
#include "bta_a2dp_sink.h"

#include "bts_a2dp_api.h"
#include "app_a2dp.h"

// TODO
#include "bts_bt_if.h"


void bta_a2dp_register_callbacks(bt_a2dp_sink_callback_user_t user, bt_a2dp_sink_callbacks_t *callbacks)
{
    bts_a2dp_sink_register_callbacks(user, callbacks);
}

void bta_a2dp_register_req_delay_rsp_callback(bt_a2dp_cmd_req_delay_rsp_cb req_delay_cb)
{
    bts_a2dp_register_req_delay_rsp_callback(req_delay_cb);
}

int bta_a2dp_connect(const bt_bdaddr_t *addr)
{
    return bts_a2dp_sink_connect(addr);
}

int bta_a2dp_disconnect(const bt_bdaddr_t *addr)
{
    return bts_a2dp_sink_disconnect(addr);
}

bool bta_a2dp_is_connected(const bt_bdaddr_t *addr)
{
    return bts_a2dp_sink_is_connected(addr);
}

bool bta_a2dp_is_initiator(const bt_bdaddr_t *addr)
{
    return bts_a2dp_sink_is_initiator(addr);
}

bool bta_a2dp_is_streaming(const bt_bdaddr_t *addr)
{
    return bts_a2dp_sink_is_streaming(addr);
}

uint8_t bta_a2dp_get_lhdc_llc_config(void)
{
#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON)
    return a2dp_lhdc_config_llc_get();
#else
    return 0;
#endif
}

bool bta_a2dp_lhdc_get_ext_flags(uint32_t flags)
{
#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON)
    return a2dp_lhdc_get_ext_flags(flags);
#else
    return false;
#endif
}

int bta_a2dp_set_delay(const bt_bdaddr_t *addr, uint16_t delay_ms)
{
    return bts_a2dp_sink_delay_report(addr, delay_ms);
}

int bta_a2dp_foreward_streaming_set_delay(uint16_t delay_ms)
{
    bts_bt_if_a2dp_foreward_streaming_set_delay(delay_ms);

    return 0;
}

bta_profile_status_t bta_get_a2dp_state(const bt_bdaddr_t *addr, bta_a2dp_state_t *a2dp_state)
{
    uint8_t device_id = btif_me_get_device_id_from_addr(addr);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (0xff != device_id)
    {
        if (a2dp_state == NULL)
        {
            return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
        }
        if (curr_device->acl_is_connected)
        {
            if (btif_a2dp_get_stream_state(curr_device->btif_a2dp_stream->a2dp_stream) > BT_A2DP_STREAM_STATE_IDLE)
            {
                *a2dp_state = (bta_a2dp_state_t)btif_a2dp_get_stream_state(curr_device->btif_a2dp_stream->a2dp_stream);
            }
            else
            {
                *a2dp_state = BTA_A2DP_IDLE;
            }
        }
        else
        {
            *a2dp_state = BTA_A2DP_IDLE;
        }
    }
    else
    {
        *a2dp_state = BTA_A2DP_IDLE;
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
    return BTA_PROFILE_STATUS_SUCCESS;
}

uint8_t bta_a2dp_accept_unknown_cmd(const bt_bdaddr_t *bd_addr, const bt_a2dp_unknown_cmd_t *cmd, bool accept)
{
    return bts_a2dp_sink_accept_unknown_cmd(bd_addr, cmd, accept);
}

int bta_a2dp_codec_init(bt_a2dp_codec_type_t codec_type, uint8_t sep_priority, uint8_t *elements, uint8_t len)
{
    return bts_a2dp_codec_init(codec_type, sep_priority, elements, len);
}

int bta_a2dp_update_quick_switch_state(const bt_bdaddr_t *addr, bool quick_switch_enable)
{
    uint8_t device_id = btif_me_get_device_id_from_addr(addr);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (!curr_device)
    {
        return -1;
    }

    curr_device->quick_switch_enable = quick_switch_enable;
    return 0;
}

int bta_a2dp_get_local_sep_info(uint8_t index, bt_a2dp_local_sep_info_t *sep_info)
{
    return bts_a2dp_get_local_sep_info(index, sep_info);
}

int bta_a2dp_get_config_codec_info(const bt_bdaddr_t *addr, bt_a2dp_codec_info_t *codec_info)
{
    return bts_a2dp_get_config_codec_info(addr, codec_info);
}
