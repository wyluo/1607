/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include "bthost_logger.h"
#ifdef BT_PBAP_SUPPORT

#include <stdio.h>
#include "cmsis_os.h"
#include "hal_uart.h"
#include "hal_timer.h"
#include "lockcqueue.h"
#include "bluetooth.h"
#include "besbt.h"
#include "cqueue.h"
#include "btapp.h"
#include "app_bt.h"
#include "apps.h"
#include "app_bt_func.h"
#include "app_pbap.h"
#include "pbap_api.h"
#include "bluetooth_bt_api.h"

static void (*g_app_bt_pbap_obex_connected_handler)(uint8_t device_t, struct btif_pbap_channel_t *pbap_ctl);
static void (*g_app_bt_pbap_vcard_listing_item_handler)(uint8_t device_t, struct btif_pbap_channel_t *pbap_ctl, const struct pbap_vcard_listing_item_t *item);
static void (*g_app_bt_pbap_vcard_entry_item_handler)(uint8_t device_t, struct btif_pbap_channel_t *pbap_ctl, const struct pbap_vcard_entry_item_t *item);

static void app_bt_pbap_callback(uint8_t device_id, struct btif_pbap_channel_t *pbap_ctl, const struct pbap_callback_parm_t *parm)
{
    DEBUG_INFO(2,"(d%x) %s event %d", device_id, __func__, parm->event);
    if (device_id == BT_DEVICE_INVALID_ID && parm->event == PBAP_CHANNEL_CLOSED)
    {
        // pbap profile is closed due to acl created fail
        DEBUG_VERBOSE(2,"%s CHANNEL_CLOSED acl created error %02x", __func__, parm->error_code);
        return;
    }

    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    struct pbap_vcard_listing_item_t listing_item = {0,};
    struct pbap_vcard_entry_item_t entry_item = {0,};
    bt_pbap_common_report_param_t report_com_params = {0,};
    bt_pbap_list_report_rsp_param_t report_list_params = {0,};
    bt_pbap_pull_report_rsp_param_t report_pull_params = {0,};

    switch (parm->event)
    {
        case PBAP_OBEX_CONNECTED:
            DEBUG_VERBOSE(2,"(d%x) %s OBEX_CONNECTED", device_id, __func__);
            if (g_app_bt_pbap_obex_connected_handler)
            {
                g_app_bt_pbap_obex_connected_handler(device_id, pbap_ctl);
            }
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_OBEX_OPENED, &report_com_params);
            break;
        case PBAP_CHANNEL_OPENED:
            DEBUG_VERBOSE(2,"(d%x) %s CHANNEL_OPENED", device_id, __func__);
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_OPENED, &report_com_params);
            break;
        case PBAP_CHANNEL_CLOSED:
            DEBUG_VERBOSE(3,"(d%x) %s CHANNEL_CLOSED %02x", device_id, __func__, parm->error_code);
            report_com_params.error_code = parm->error_code;
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_CLOSED, &report_com_params);
            break;
        case PBAP_PHONEBOOK_SIZE_RSP:
            DEBUG_VERBOSE(4, "(d%x) %s PHONEBOOK_SIZE_RSP %d error %02x", device_id, __func__, parm->phonebook_size, parm->error_code);
            report_com_params.error_code = parm->error_code;
            report_com_params.phonebook_size = parm->phonebook_size;
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_PHONEBOOK_SIZE_RSP, &report_com_params);
            break;
        case PBAP_NEW_MISSED_CALLS_RSP:
            DEBUG_VERBOSE(4, "(d%x) %s NEW_MISSED_CALLS_RSP %d error %02x", device_id, __func__, parm->new_missed_calls, parm->error_code);
            break;
        case PBAP_VCARD_LISTING_ITEM_RSP:
            DEBUG_VERBOSE(3, "(d%x) %s VCARD_LISTING_ITEM_RSP %02x", device_id, __func__, parm->error_code);
            DEBUG_VERBOSE(4, "(d%x) %s vCard handle %d %s", device_id, __func__, parm->listing_item->entry_nane_len, parm->listing_item->vcard_entry_name);
            DEBUG_VERBOSE(4, "(d%x) %s vCard name %d %s", device_id, __func__, parm->listing_item->contact_name_len, parm->listing_item->vcard_contact_name);

            listing_item.entry_nane_len = parm->listing_item->entry_nane_len;
            memcpy(listing_item.vcard_entry_name,
                        parm->listing_item->vcard_entry_name, parm->listing_item->entry_nane_len);
            listing_item.contact_name_len = parm->listing_item->contact_name_len;
            memcpy(listing_item.vcard_contact_name,
                        parm->listing_item->vcard_contact_name, parm->listing_item->contact_name_len);
            report_list_params.listing_item = &listing_item;
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_LIST_ITEM_RSP, &report_list_params);
            if (g_app_bt_pbap_vcard_listing_item_handler)
            {
                g_app_bt_pbap_vcard_listing_item_handler(device_id, pbap_ctl, parm->listing_item);
            }
            // else
            // {
            //     btif_pbap_pull_vcard_entry(curr_device->pbap_channel, parm->listing_item->vcard_entry_name, NULL);
            // }
            break;
        case PBAP_VCARD_ENTRY_ITEM_RSP:
            DEBUG_VERBOSE(3,"(d%x) %s VCARD_ENTRY_ITEM_RSP %02x", device_id, __func__, parm->error_code);
            if (parm->entry_item->formatted_name_len)
            {
                DEBUG_VERBOSE(4, "(d%x) %s FN: %d %s", device_id, __func__, parm->entry_item->formatted_name_len, parm->entry_item->formatted_name);
            }
            if (parm->entry_item->contact_name_len)
            {
                DEBUG_VERBOSE(4, "(d%x) %s N: %d %s", device_id, __func__, parm->entry_item->contact_name_len, parm->entry_item->contact_name);
            }
            if (parm->entry_item->contact_address_len)
            {
                DEBUG_VERBOSE(4, "(d%x) %s ADR: %d %s", device_id, __func__, parm->entry_item->contact_address_len, parm->entry_item->contact_addr);
            }
            if (parm->entry_item->contact_tel_len)
            {
                DEBUG_VERBOSE(4, "(d%x) %s TEL: %d %s", device_id, __func__, parm->entry_item->contact_tel_len, parm->entry_item->contact_tel);
            }
            if (parm->entry_item->contact_email_len)
            {
                DEBUG_VERBOSE(4, "(d%x) %s EMAIL: %d %s", device_id, __func__, parm->entry_item->contact_email_len, parm->entry_item->contact_email);
            }
            if (parm->entry_item->contact_x_bt_uid)
            {
                DEBUG_VERBOSE(4, "(d%x) %s X-BT-UID: %d %s", device_id, __func__, parm->entry_item->contact_x_bt_uid_len, parm->entry_item->contact_x_bt_uid);
            }
            if (g_app_bt_pbap_vcard_entry_item_handler)
            {
                g_app_bt_pbap_vcard_entry_item_handler(device_id, pbap_ctl, parm->entry_item);
            }

            entry_item.formatted_name_len = parm->entry_item->formatted_name_len;
            memcpy(entry_item.formatted_name,
                        parm->entry_item->formatted_name, parm->entry_item->formatted_name_len);
            entry_item.contact_name_len = parm->entry_item->contact_name_len;
            memcpy(entry_item.contact_name,
                        parm->entry_item->contact_name, parm->entry_item->contact_name_len);
            entry_item.contact_address_len = parm->entry_item->contact_address_len;
            memcpy(entry_item.contact_addr,
                        parm->entry_item->contact_addr, parm->entry_item->contact_address_len);
            entry_item.contact_tel_len = parm->entry_item->contact_tel_len;
            memcpy(entry_item.contact_tel,
                        parm->entry_item->contact_tel, parm->entry_item->contact_tel_len);
            entry_item.contact_email_len = parm->entry_item->contact_email_len;
            memcpy(entry_item.contact_email,
                        parm->entry_item->contact_email, parm->entry_item->contact_email_len);
            entry_item.contact_x_bt_uid_len = parm->entry_item->contact_x_bt_uid_len;
            memcpy(entry_item.contact_x_bt_uid,
                        parm->entry_item->contact_x_bt_uid, parm->entry_item->contact_x_bt_uid_len);
            entry_item.contact_date_len = parm->entry_item->contact_date_len;
            memcpy(entry_item.contact_date,
                        parm->entry_item->contact_date, parm->entry_item->contact_date_len);
            entry_item.contact_type_len = parm->entry_item->contact_type_len;
            memcpy(entry_item.contact_type,
                        parm->entry_item->contact_type, parm->entry_item->contact_type_len);
            report_pull_params.entry_item = &entry_item;
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_PULL_ITEM_RSP, &report_pull_params);
            break;
        case PBAP_SET_PHONEBOOK_DONE:
            DEBUG_VERBOSE(3, "(d%x) %s SET_PHONEBOOK_DONE %02x", device_id, __func__, parm->error_code);
            break;
        case PBAP_ABORT_CURR_OP_DONE:
            DEBUG_VERBOSE(3,"(d%x) %s ABORT_CURR_OP_DONE %02x", device_id, __func__, parm->error_code);
            break;
        case PBAP_PULL_PHONEBOOK_DONE:
            DEBUG_VERBOSE(2,"(d%x) %s PBAP_PULL_PHONEBOOK_DONE", device_id, __func__);
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_PULLING_FINISHED, &report_com_params);
            break;
        case PBAP_PULL_VCARD_LISTING_DONE:
            DEBUG_VERBOSE(2,"(d%x) %s PBAP_PULL_VCARD_LISTING_DONE", device_id, __func__);
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_LISTING_DONE, &report_com_params);
            break;
        case PBAP_PULL_VCARD_ENTRY_DONE:
            DEBUG_VERBOSE(2,"(d%x) %s PBAP_PULL_VCARD_ENTRY_DONE", device_id, __func__);
            btif_report_bt_event(&curr_device->remote, BT_EVENT_PBAP_PULLING_DONE, &report_com_params);
            break;
        default:
            DEBUG_VERBOSE(3,"(d%x) %s invalid event %d", device_id, __func__, parm->event);
            break;
    }
}

bool app_bt_pbap_is_connected(struct btif_pbap_channel_t *pbap_chan)
{
    return btif_pbap_is_connected(pbap_chan);
}

void app_bt_connect_pbap_profile(bt_bdaddr_t *bdaddr)
{
    static bt_bdaddr_t remote;

    remote = *bdaddr;

    DEBUG_VERBOSE(7, "%s address %02x:%02x:%02x:%02x:%02x:%02x", __func__,
        remote.address[0], remote.address[1], remote.address[2],
        remote.address[3], remote.address[4], remote.address[5]);

    app_bt_start_custom_function_in_bt_thread((uint32_t)&remote, (uint32_t)NULL, (uint32_t)btif_pbap_connect);
}

void app_bt_disconnect_pbap_profile(struct btif_pbap_channel_t *pbap_chan)
{
    DEBUG_VERBOSE(1, "%s channel %p", __func__, pbap_chan);

    app_bt_start_custom_function_in_bt_thread((uint32_t)pbap_chan, (uint32_t)NULL, (uint32_t)btif_pbap_disconnect);
}

void app_bt_pbap_send_obex_disconnect_req(struct btif_pbap_channel_t *pbap_chan)
{
    DEBUG_VERBOSE(1, "%s channel %p", __func__, pbap_chan);

    app_bt_start_custom_function_in_bt_thread((uint32_t)pbap_chan, (uint32_t)NULL, (uint32_t)btif_pbap_send_obex_disconnect_req);
}

void app_bt_pbap_send_abort_req(struct btif_pbap_channel_t *pbap_chan)
{
    DEBUG_VERBOSE(1, "%s channel %p", __func__, pbap_chan);

    app_bt_start_custom_function_in_bt_thread((uint32_t)pbap_chan, (uint32_t)NULL, (uint32_t)btif_pbap_send_abort_req);
}

static struct btif_pbap_channel_t *app_bt_pbap_get_channel(uint8_t device_id)
{
    g_app_bt_pbap_obex_connected_handler = NULL;
    g_app_bt_pbap_vcard_listing_item_handler = NULL;
    g_app_bt_pbap_vcard_entry_item_handler = NULL;
    struct btif_pbap_channel_t *pbap_channel = btif_get_pbap_channel(device_id);
    return pbap_channel;
}

void app_bt_pbap_get_phonebook_size(struct btif_pbap_channel_t *pbap_chan, const char* phonebook_object_path_name)
{
    struct pbap_pull_phonebook_parameters param = {0};
    param.dont_use_default_max_list_count = true;
    param.max_list_count = 0;
    DEBUG_VERBOSE(2, "%s %s", __func__, phonebook_object_path_name);
    btif_pbap_pull_phonebook(pbap_chan, phonebook_object_path_name, &param);
}

void app_bt_pbap_pull_single_phonebook(struct btif_pbap_channel_t *pbap_chan, const char* phonebook_object_path_name, uint16_t pb_index)
{
    struct pbap_pull_phonebook_parameters param = {0};
    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    param.list_start_offset = pb_index;
    DEBUG_VERBOSE(3, "%s %s pb_index %d", __func__, phonebook_object_path_name, pb_index);
    btif_pbap_pull_phonebook(pbap_chan, phonebook_object_path_name, &param);
}

bool app_bt_pbap_list_search_single_vcard_by_telephone(struct btif_pbap_channel_t *pbap_chan, const char* search_tel, const char* phonebook_child_path_name, uint16_t pb_index)
{
    bool ret = false;
    struct pbap_pull_vcard_listing_parameters param = {0};
    param.dont_use_default_max_list_count = true;
    param.max_list_count = 1;
    param.use_search_property_to_filter_vcard = true;
    param.search_property = PBAP_SEARCH_PROPERTY_NUMBER;
    param.search_text = search_tel; // set search telephone number

    DEBUG_INFO(0, "%s phone_num %s %d", __func__, search_tel, strlen(search_tel));
    DEBUG_VERBOSE(3, "%s %s pb_index %d", __func__, phonebook_child_path_name, pb_index);

    btif_pbap_set_phonebook_to_root(pbap_chan);
    btif_pbap_set_phonebook_to_child(pbap_chan, phonebook_child_path_name);
    ret = btif_pbap_pull_vcard_listing(pbap_chan, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, &param);
    btif_pbap_set_phonebook_to_child(pbap_chan, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);

    return ret;
}

void app_bt_pbap_client_test(void)
{
    if (bt_defer_curr_func_0(app_bt_pbap_client_test))
    {
        return;
    }

    struct btif_pbap_channel_t *pbap_channel = app_bt_pbap_get_channel(BT_DEVICE_ID_1);

    if (!btif_pbap_is_connected(pbap_channel))
    {
        DEBUG_VERBOSE(1, "%s pbap is not connected", __func__);
        return;
    }

    DEBUG_VERBOSE(1, "%s", __func__);

    btif_pbap_set_phonebook_to_root(pbap_channel);

    btif_pbap_pull_phonebook(pbap_channel, PBAP_MAIN_PHONEBOOK_OBJECT_PATH_NAME, NULL);

    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_TELECOM_FOLDER_NAME);

    btif_pbap_pull_vcard_listing(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, NULL);

    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);
}

void app_bt_pbap_init(void)
{
    struct BT_DEVICE_T *curr_device = NULL;
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    if (bt_host_cfg->bt_sink_enable)
    {
        btif_pbap_init(app_bt_pbap_callback);

        for (int i = 0; i < BT_DEVICE_NUM; i += 1)
        {
            curr_device = app_bt_get_device(i);
            curr_device->pbap_channel = btif_get_pbap_channel(i);
        }
    }
}

#endif /* BT_PBAP_SUPPORT */
