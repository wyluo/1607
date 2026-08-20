/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#define MODULE NAPP
#include "bthost_logger.h"

#ifdef NEARLINK_HOST_SUPPORT
#include "near_app.h"
#include "bt_drv_interface.h"

void near_app_parse_data_type_item(near_dt_parsed_t *parsed, const near_dt_head_t *p)
{
#if 0
    uint8_t data_type = p->data_type;
    uint8_t data_len = p->data_len;
    const uint8_t *data = (uint8_t *)(p + 1);
    if (ad_type == GAP_DT_FLAGS)
    {
        uint8_t flags_type = *data;
        parsed->flags.le_limited_discoverable_mode = (flags_type & GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE) ? 1 : 0;
        parsed->flags.le_general_discoverable_mode = (flags_type & GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE) ? 1 : 0;
        parsed->flags.simu_bredr_support = (flags_type & GAP_FLAGS_BR_EDR_NOT_SUPPORT) ? 0 : 1;
    }
    else if (ad_type == GAP_DT_SRVC_UUID_16_INCP_LIST || ad_type == GAP_DT_SRVC_UUID_16_CMPL_LIST)
    {
        parsed->flags.srvc_16_uuid_cmpl = (ad_type == GAP_DT_SRVC_UUID_16_CMPL_LIST) ? 1 : 0;
        if (data && len)
        {
            parsed->num_srvc_16_uuids = len / sizeof(uint16_t);
            parsed->srvc_16_uuid_le = (uint16_t *)data;
        }
    }
    else if (ad_type == GAP_DT_SRVC_UUID_128_INCP_LIST || ad_type == GAP_DT_SRVC_UUID_128_CMPL_LIST)
    {
        parsed->flags.srvc_128_uuid_cmpl = (ad_type == GAP_DT_SRVC_UUID_128_CMPL_LIST) ? 1 : 0;
        if (data && len)
        {
            parsed->num_srvc_128_uuids = len / sizeof(gap_uuid_128_t);
            parsed->srvc_128_uuid = (gap_uuid_128_t *)data;
        }
    }
    else if (ad_type == GAP_DT_SHORT_LOCAL_NAME || ad_type == GAP_DT_COMPLETE_LOCAL_NAME)
    {
        parsed->flags.device_name_cmpl = (ad_type == GAP_DT_COMPLETE_LOCAL_NAME) ? 1 : 0;
        if (data && len)
        {
            parsed->device_name_len = len;
            parsed->device_name = data;
        }
    }
    else if (ad_type == GAP_DT_TX_POWER_LEVEL)
    {
        uint8_t tx_power = *data;
        if (tx_power != GAP_UNKNOWN_TX_POWER)
        {
            parsed->flags.has_tx_power_level = 1;
            parsed->tx_power_level = (int8_t)tx_power;
        }
    }
    else if (ad_type == GAP_DT_SM_OOB_FLAGS)
    {
        uint8_t oob_flags = *data;
        parsed->smp_oob_flags.has_oob_flags = 1;
        parsed->smp_oob_flags.oob_data_present = (oob_flags & 0x01) ? 1 : 0;
        parsed->smp_oob_flags.le_host_support = (oob_flags & 0x02) ? 1: 0;
        parsed->smp_oob_flags.is_random_address = (oob_flags & 0x08) ? 1 : 0;
    }
    else if (ad_type == GAP_DT_SM_TK_VALUE)
    {
        parsed->smp_tk = data;
    }
    else if (ad_type == GAP_DT_PERIPERAL_CONN_INTERVAL)
    {
        gap_conn_interval_t *p = (gap_conn_interval_t *)data;
        parsed->flags.has_periph_prefer_conn_interval = 1;
        parsed->periph_prefer_conn_interval.conn_interval_min_1_25ms = co_uint16_le_to_host(p->conn_interval_min_1_25ms);
        parsed->periph_prefer_conn_interval.conn_interval_max_1_25ms = co_uint16_le_to_host(p->conn_interval_max_1_25ms);
    }
    else if (ad_type == GAP_DT_SERVICE_DATA_16BIT_UUID)
    {
        gap_dt_srvc_16_data_t *p = (gap_dt_srvc_16_data_t *)data;
        uint16_t uuid = co_uint16_le_to_host(p->srvc_uuid);
        if (uuid == GATT_UUID_ASC_SERVICE)
        {
            parsed->ascs_srvc_data = p->data;
        }
        else if (uuid == GATT_UUID_BCA_SERVICE)
        {
            parsed->broadcast_id = p->data;
        }
        else if (uuid == GATT_UUID_BAA_SERVICE)
        {
            parsed->base_info.base = p->data;
            parsed->base_info.length = len - sizeof(uuid);
        }
        else if (uuid == GATT_UUID_PBA_SERVICE)
        {
            parsed->pba_info.pba = p->data;
            parsed->base_info.length = len - sizeof(uuid);
        }
    }
    else if (ad_type == GAP_DT_PUBLIC_TARGET_ADDRESS)
    {
        parsed->num_public_target_addr = len / sizeof(bt_bdaddr_t);
        parsed->public_target_addr = (bt_bdaddr_t *)data;
    }
    else if (ad_type == GAP_DT_RANDOM_TARGET_ADDRESS)
    {
        parsed->num_random_target_addr = len / sizeof(bt_bdaddr_t);
        parsed->random_target_addr = (bt_bdaddr_t *)data;
    }
    else if (ad_type == GAP_DT_APPEARANCE)
    {
        parsed->device_apperance = CO_COMBINE_UINT16_LE(data);
    }
    else if (ad_type == GAP_DT_ADV_INTERVAL || ad_type == GAP_DT_ADV_INTERVAL_LONG)
    {
        if (ad_type == GAP_DT_ADV_INTERVAL)
        {
            parsed->adv_interval_slots = CO_COMBINE_UINT16_LE(data);
        }
        else
        {
            if (len == 3)
            {
                parsed->adv_interval_slots = CO_COMBINE_UINT16_LE(data);
                parsed->adv_interval_slots |= (data[2] << 16);
            }
            else if (len == sizeof(uint32_t))
            {
                parsed->adv_interval_slots = CO_COMBINE_UINT32_LE(data);
            }
        }
    }
    else if (ad_type == GAP_DT_LE_DEVICE_ADDRESS)
    {
        parsed->le_bdaddr = (bt_bdaddr_t *)data;
        parsed->le_addr_type = (data[6] & 0x01) ? BT_ADDR_TYPE_RANDOM : BT_ADDR_TYPE_PUBLIC;
    }
    else if (ad_type == GAP_DT_LE_ROLE)
    {
        parsed->flags.has_le_role = 1;
        parsed->le_role = *data;
    }
    else if (ad_type == GAP_DT_LE_SUPPORTED_FEATURES)
    {
        if (len >= sizeof(uint32_t))
        {
            parsed->flags.has_le_features = 1;
            parsed->le_features = CO_COMBINE_UINT32_LE(data);
            parsed->high_le_features = 0;
            if (len >= sizeof(uint32_t) + 1)
            {
                parsed->high_le_features |= data[4];
            }
            if (len >= sizeof(uint32_t) + 2)
            {
                parsed->high_le_features |= (data[5] << 8);
            }
            if (len >= sizeof(uint32_t) + 3)
            {
                parsed->high_le_features |= (data[6] << 16);
            }
            if (len >= sizeof(uint32_t) + 4)
            {
                parsed->high_le_features |= (data[7] << 24);
            }
        }
    }
    else if (ad_type == GAP_DT_CHAN_MAP_UPDATE_IND)
    {
        parsed->chm_indication = data;
    }
    else if (ad_type == GAP_DT_BIG_INFO)
    {
        parsed->big_info_data_len = len;
        parsed->big_info = data;
    }
    else if (ad_type == GAP_DT_BROADCAST_CODE)
    {
        parsed->broadcast_code = data;
    }
    else if (ad_type == GAP_DT_RESOLVABLE_SET_ID)
    {
        parsed->rsi = data;
    }
    else if (ad_type == GAP_DT_BROADCAST_NAME)
    {
        parsed->broadcast_name.length = len;
        parsed->broadcast_name.bc_name = data;
    }
    else if (ad_type == GAP_DT_MANUFACTURER_DATA)
    {
        parsed->flags.has_manufacturer_data = 1;
        parsed->manufacturer_company_id = CO_COMBINE_UINT16_LE(data);
        parsed->manufacturer_data = data + sizeof(uint16_t);
    }
#endif
}

void near_app_parse_data_types(near_scan_result_t *result)
{
    const uint8_t *report_data = result->data;
    const uint8_t *data_end = report_data + result->data_length;
    const near_dt_head_t *p = (near_dt_head_t *)report_data;
    near_dt_parsed_t *parsed = &result->parsed;

    while ((uint8_t *)p < data_end)
    {
        near_app_parse_data_type_item(parsed, p);
        p = (near_dt_head_t *)(((uint8_t *)p) + sizeof(near_dt_head_t) + p->data_len);
    }
}

static void near_app_stack_ready(void)
{
    CO_LOG_INFO_S_0(NEAR_STS_APP_READY, NRDY);
}

static int near_app_recv_stack_global_event(uintptr_t priv, near_global_event_t event, near_global_event_param_t param)
{
    switch (event)
    {
        case NEAR_GLOBAL_EVENT_STACK_READY:
        {
            near_app_stack_ready();
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

static near_external_callback_t g_near_external_callback = {
    .parse_near_data_types = NULL,
    .get_near_desc_opflag = NULL,
};

void near_app_init(void)
{
    near_stack_config_t stack_config = {NULL};
    const bt_bdaddr_t *local_sle_addr = (bt_bdaddr_t *)bt_get_ble_local_address();

    CO_LOG_INFO_S_1(NEAR_STS_APP_INIT, NINT, CO_COMBINE_UINT32_BE(local_sle_addr->address));

    stack_config.local_sle_address = local_sle_addr;
    stack_config.local_device_name = (char *)bt_get_ble_local_name();
    stack_config.local_appearance = NEAR_DEVICE_APPEARANCE_EARBUDS;
    stack_config.global_callback = near_app_recv_stack_global_event;
    stack_config.near_external_callback = &g_near_external_callback;

    near_stack_init(&stack_config);

#ifdef NEAR_DIP_SUPPORT
    near_dip_init();
#endif

#ifdef NEAR_BATT_SUPPORT
    near_batt_init();
#endif

#ifdef NEAR_SPP_SUPPORT
    near_spp_init();
#endif

#ifdef NEAR_HID_DEVICE_SUPPORT
    near_hid_device_init();
#endif

#ifdef NEAR_HID_HOST_SUPPORT
    near_hid_host_init();
#endif

#ifdef APP_TRACE_RX_ENABLE
    near_test_init();
#endif
}

#endif /* NEARLINK_HOST_SUPPORT */
