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
#include "bta_avrcp.h"

#include "bts_avrcp_api.h"

#include "btapp.h"


void bta_avrcp_register_callbacks(bt_avrcp_callback_user_t user, bt_avrcp_callbacks_t *callbacks)
{
    bts_avrcp_register_callbacks(user, callbacks);
}

int bta_avrcp_connect(const bt_bdaddr_t *addr)
{
    return bts_avrcp_connect(addr);
}

int bta_avrcp_disconnect(const bt_bdaddr_t *addr)
{
    return bts_avrcp_disconnect(addr);
}

bool bta_avrcp_is_connected(const bt_bdaddr_t *addr)
{
    return bts_avrcp_is_connected(addr);
}

bta_profile_status_t bta_get_avrcp_state(const bt_bdaddr_t *addr, bta_avrcp_state_t *avrcp_state)
{
    if (NULL == avrcp_state)
    {
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
    uint8_t device_id = btif_me_get_device_id_from_addr(addr);
    if (0xff != device_id)
    {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
        if (BTIF_AVRCP_STATE_DISCONNECTED != curr_device->avrcp_conn_flag)
        {
            if (avrcp_state != NULL)
            {
                if (curr_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_PLAYING)
                {
                    *avrcp_state = BTA_AVRCP_PLAYING;
                }
                else if (curr_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_PAUSED)
                {
                    *avrcp_state = BTA_AVRCP_PAUSED;
                }
                else
                {
                    *avrcp_state = BTA_AVRCP_CONNECTED;
                }
            }
        }
        else
        {
            *avrcp_state = BTA_AVRCP_DISCONNECTED;
        }
    }
    else
    {
        *avrcp_state = BTA_AVRCP_DISCONNECTED;
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
    return BTA_PROFILE_STATUS_SUCCESS;
}

int bta_avrcp_send_play(const bt_bdaddr_t *addr)
{
    return bts_avrcp_ct_send_play(addr);
}

int bta_avrcp_send_pause(const bt_bdaddr_t *addr)
{
    return bts_avrcp_ct_send_pause(addr);
}

int bta_avrcp_send_forward(const bt_bdaddr_t *addr)
{
    return bts_avrcp_ct_send_forward(addr);
}

int bta_avrcp_send_backward(const bt_bdaddr_t *addr)
{
    return bts_avrcp_ct_send_backward(addr);
}

int bta_avrcp_send_volume_up(const bt_bdaddr_t *addr)
{
    return bts_avrcp_ct_send_volume_up(addr);
}

int bta_avrcp_send_volume_down(const bt_bdaddr_t *addr)
{
    return bts_avrcp_ct_send_volume_down(addr);
}

int bta_avrcp_send_fast_forward(const bt_bdaddr_t *addr, bool press)
{
    return bts_avrcp_ct_send_fast_forward(addr, press);
}

int bta_avrcp_send_rewind(const bt_bdaddr_t *addr, bool press)
{
    return bts_avrcp_ct_send_rewind(addr, press);
}

int bta_avrcp_send_set_abs_volume(const bt_bdaddr_t *addr, uint8_t volume)
{
    return bts_avrcp_ct_set_absolute_volume(addr, volume);
}

int bta_avrcp_ct_register_notification(const bt_bdaddr_t *addr, bt_avrcp_event_id_t event_id, uint32_t interval)
{
    return bts_avrcp_ct_register_notification(addr, event_id, interval);
}

void bta_avrcp_init(const bt_avrcp_init_params_t *params)
{
    bts_avrcp_init(params);
}
