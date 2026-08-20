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
#include <stddef.h>

#include "bta_spp.h"

#include "bts_spp_api.h"


int bta_spp_init(bt_rfcomm_channel_t local_server_channel, const bta_uuid_t *uuid, const bt_spp_callbacks_t *callbacks,
                 const bt_spp_language_base_params_t *lang, const char *name, uint8_t name_len, uint16_t rx_buff_size)
{
    int status = 0;
    uint8_t spp_uuid[] = {0x01, 0x11};

    if (uuid == NULL || callbacks == NULL)
    {
        return -1;
    }

    bts_spp_service_class_params_t service_class;
    service_class.uuid = uuid->data;
    service_class.uuid_len = uuid->len;

    bts_spp_protocol_desc_params_t protocol_desc;
    protocol_desc.rfcomm_channel = (uint8_t)local_server_channel;

    bts_spp_profile_desc_params_t profile_desc;
    profile_desc.uuid = spp_uuid;
    profile_desc.uuid_len = sizeof(spp_uuid);
    profile_desc.version_number = 0x0102;

    bts_spp_service_name_params_t service_name;
    service_name.name = name;
    service_name.name_len = name_len;

    bts_spp_language_base_params_t language_base = { 0 };
    bts_spp_sdp_params_t sdp_params = {0};
    sdp_params.service_class = &service_class;
    sdp_params.protocol_desc = &protocol_desc;
    sdp_params.profile_desc = &profile_desc;
    sdp_params.service_name = &service_name;
    if (lang)
    {
        language_base.base_attribute_id = lang->base_attribute_id;
        language_base.character_encoding = lang->character_encoding;
        language_base.language = lang->language;

        sdp_params.language_base = &language_base;
    }

    status = bts_spp_init(local_server_channel, rx_buff_size, &sdp_params, callbacks);

    if (status == 0)
    {
        status = bts_spp_server_start(local_server_channel, true);
    }

    return status;
}

int bta_spp_deinit(bt_rfcomm_channel_t local_server_channel)
{
    return bts_spp_deinit(local_server_channel);
}

int bta_spp_control_credit_by_self(bt_rfcomm_channel_t local_server_channel, bool enable)
{
    return bts_spp_control_credit_by_self(local_server_channel, enable);
}

int bta_spp_initiate_connect(const bt_bdaddr_t *addr, bt_rfcomm_channel_t local_server_channel, const bta_uuid_t *uuid)
{
    return bts_spp_connect_by_uuid(addr, local_server_channel, uuid->data, uuid->len);
}

int bta_spp_initiate_disconnect(bt_spp_connhdl_t connhdl, uint8_t reason)
{
    return bts_spp_disconnect(connhdl, reason);
}

bool bta_spp_send_data(bt_spp_connhdl_t connhdl, const uint8_t *data, uint16_t size)
{
    return (bts_spp_send_data(connhdl, data, size) == BTS_ST_SUCCESS) ? true : false;
}

uint16_t bta_spp_get_free_send_buf_size(bt_spp_connhdl_t connhdl)
{
    return bts_spp_get_free_send_buf_size(connhdl);
}

bool bta_spp_send_credit(bt_spp_connhdl_t connhdl, uint8_t credits)
{
    return (bts_spp_send_credit(connhdl, credits) == BTS_ST_SUCCESS) ? true : false;
}
