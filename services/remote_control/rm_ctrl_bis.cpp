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
#include "bap_service.h"
#include "rm_ctrl_bis.h"
#include "bt_drv_reg_op.h"
#include "rm_ctrl.h"

#define RM_CTRL_SERVICE_UUID        (0xFF88)
#define RM_CTRL_PAWR_SERVICE_UUID   (0xFF99)

static uint8_t adv_handle = GAP_INVALID_ADV_HANDLE;
static uint8_t pa_adv_handle = GAP_INVALID_ADV_HANDLE;
static uint8_t pawr_adv_handle = GAP_INVALID_ADV_HANDLE;
static uint8_t bap_big_id = BAP_INVALID_BIG_ID;
static uint16_t bis_iso_handle = HCI_INVALID_CONN_HANDLE;

static int big_event_callback(uintptr_t group_id, bap_event_t event, bap_event_param_t param)
{
    if (event == BAP_EVENT_BIG_OPENED)
    {
        bap_big_opened_t *big_opened = param.big_opened;
        if (!big_opened->err_code)
        {
            TRACE(0, "big_event_callback big opened: broadcaster %d big_id %d bis_count %d iso_handle %04x",
                big_opened->is_broadcaster, big_opened->big_id, big_opened->bis_count, big_opened->stream[0]->iso_handle);
            bap_big_id = big_opened->big_id;
            if (big_opened->is_broadcaster)
            {
                bap_iso_param_t iso_param = {0};
                iso_param.controller_delay_us = 0;
                iso_param.codec_cfg_len = 0;
                bap_setup_iso_tx_data_path(big_opened->stream[0]->iso_handle, &iso_param);
            }
            else
            {
                bap_iso_param_t iso_param = {0};
                iso_param.controller_delay_us = 0;
                iso_param.codec_cfg_len = 0;
                bap_setup_iso_rx_data_path(big_opened->stream[0]->iso_handle, &iso_param);
            }
        }
    }
    else if (event == BAP_EVENT_BIG_CLOSED)
    {
        TRACE(0, "big_event_callback big closed");
        bap_big_id = BAP_INVALID_BIG_ID;
    }
    else if (event == BAP_EVENT_ISO_PATH_SETUP)
    {
        bap_iso_path_setup_t *iso_setup = param.iso_path_setup;
        TRACE(0, "big_event_callback iso setup: %02x iso_handle %04x", iso_setup->error_code, iso_setup->stream->iso_handle);
        if (!iso_setup->error_code)
        {
            bis_iso_handle = iso_setup->stream->iso_handle;
        }
    }
    else if (event == BAP_EVENT_ISO_PATH_REMOVED)
    {
        TRACE(0, "big_event_callback iso removed");
        bis_iso_handle = HCI_INVALID_CONN_HANDLE;
    }
    return 0;
}

static int rm_ctrl_adv_callback(uintptr_t adv, gap_adv_event_t event, gap_adv_callback_param_t param)
{
    if (event == GAP_ADV_EVENT_PA_ENABLED)
    {
        gap_pa_enabled_t *pa_enabled = param.pa_enabled;
        bap_big_param_t big_param = {0};
        if (pa_enabled->adv_handle == pa_adv_handle)
        {
            TRACE(0, "adv_callback pa enabled adv_handle %x", pa_enabled->adv_handle);

            big_param.bis_count = 0x01;
            big_param.phy_bits = GAP_PHY_BIT_LE_2M;
            big_param.max_sdu_size = 4;
            big_param.sdu_interval_us = 5000;
            big_param.packing = 0;
            big_param.framing = 0;
            big_param.encryption = 0;
            big_param.test_iso_interval_1_25ms = 4;
            big_param.test_max_pdu_size = 4;
            big_param.test_nse = 7;
            big_param.test_bn = 1;
            big_param.test_irc = 7;
            big_param.test_pto = 0;
            big_param.coded_rates_bf = GAP_CODED_PHY_NO_PREFER_CODING;
            bap_create_big(big_event_callback, pa_enabled->adv_handle, &big_param, true);
        }
        else if (pa_enabled->adv_handle == pawr_adv_handle)
        {
             TRACE(0, "adv_callback pawr enabled adv_handle %x", pa_enabled->adv_handle);
        }
    }
    else if (event == GAP_ADV_EVENT_PA_DISABLED)
    {
        gap_pa_disabled_t *pa_disable = param.pa_disable;

        if (pa_disable->adv_handle == pa_adv_handle)
        {
            TRACE(0, "adv_callback pa disabled adv_handle %x", pa_disable->adv_handle);
            pa_adv_handle = GAP_INVALID_ADV_HANDLE;
        }
        else if (pa_disable->adv_handle == pawr_adv_handle)
        {
            TRACE(0, "adv_callback pawr disabled adv_handle %x", pa_disable->adv_handle);
            pawr_adv_handle = GAP_INVALID_ADV_HANDLE;
        }
        gap_disable_advertising(pa_disable->adv_handle, true, GAP_ADV_DISABLE_BY_NONE);
    }
    else if (event == GAP_ADV_EVENT_PA_SUBEVENT_DATA_REQ)
    {
        TRACE(0, "adv_callback pa subevent data req");
        gap_pa_subevent_data_t data = {0};
        uint8_t subevent_data[4] = {0x11, 0x22, 0x33, 0x44};
        uint8_t num_subevents_with_data = 0x01;
        data.subevent = 0x00;
        data.response_slot_start = 0x00; // the first response slot to be used in the subevent
        data.response_slot_count = 5; // num of response slots to be used
        data.subevent_data_len = sizeof(subevent_data); // 0 to 251
        data.subevent_data = subevent_data;
        gap_set_pa_subevent_data(pawr_adv_handle, num_subevents_with_data, &data);
    }
    else if(event == GAP_ADV_EVENT_PA_RESPONSE_REPORT)
    {
       gap_pa_response_report_t *pa_response_report = param.pa_response_report;
       TRACE(0, "adv_callback rsp_slot:%x data_len:%x",pa_response_report->response_slot,pa_response_report->data_length);
       DUMP8("%02x ",pa_response_report->data,pa_response_report->data_length);
    }
    else
    {
        TRACE(0, "adv_callback event:%x",event);
    }
    return 0;
}

void rm_ctrl_bis_start_pawr(void)
{
    TRACE(1, "%s", __func__);

    if (pawr_adv_handle != GAP_INVALID_ADV_HANDLE)
    {
        TRACE(0,"%s already start pawr_adv_handle:%x", __func__, pawr_adv_handle);
        return;
    }

    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = false;
    adv.connectable = false;
    adv.scannable = false;
    adv.use_legacy_pdu = false;
    adv.include_tx_power_data = false;
    adv.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising = true;
    adv.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    adv.has_prefer_adv_tx_power = true;
    adv.adv_tx_power = 16;
    adv.secondary_adv_max_skip = 0;
    adv.primary_adv_phy = GAP_PHY_LE_1M;
    adv.primary_coded_phy_prefer = GAP_CODED_PHY_NO_PREFER_CODING;
    adv.secondary_adv_phy = GAP_PHY_LE_2M;
    adv.secondary_coded_phy_prefer = GAP_CODED_PHY_NO_PREFER_CODING;
    adv.has_custom_adv_timing = true;
    adv.start_bg_advertising = true;
    adv.adv_timing.min_adv_bg_interval_slot = 40; // 25ms
    adv.adv_timing.max_adv_bg_interval_slot = 40;

    pawr_adv_handle = gap_create_advertising_set(&adv, (gap_adv_callback_t)rm_ctrl_adv_callback);
    TRACE(0, "pawr_adv_handle = %x", pawr_adv_handle);

    uint8_t adv_data[256] = {0};
    uint8_t adv_data_len = 0;

    struct ltv_pawr_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t rm_ctrl_uuid;
    } pawr_advData;

    pawr_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    pawr_advData.rm_ctrl_uuid = RM_CTRL_PAWR_SERVICE_UUID;
    pawr_advData.len = sizeof(pawr_advData) - sizeof(pawr_advData.len);
    memcpy(&adv_data[adv_data_len], &pawr_advData, sizeof(pawr_advData));
    adv_data_len += sizeof(pawr_advData);
    gap_set_adv_data(pawr_adv_handle, adv_data, adv_data_len);

    uint16_t pawr_interval_1_25ms = 20; // 25ms
    gap_pa_subevent_param_t subevent_param = {0};
    subevent_param.num_subevents = 1;
    subevent_param.subevent_interval_1_25ms = (pawr_interval_1_25ms&0xFF); // 0x06 to 0xFF * 1.25ms (7.5ms to 318.75ms)
    subevent_param.response_slot_delay_1_25ms = 12; // 0x00 no response slots, 0xXX 0x01 to 0xFE * 1.25ms (1.25ms to 317.5ms) time between the adv packet in a subevent and the 1st response slot
    subevent_param.response_slot_spacing_0_125ms = 3; // 0x00 no response slots, 0xXX 0x02 to 0xFF * 0.125ms (0.25ms to 31.875ms) time between response slots
    subevent_param.num_response_slots = 5; // 0x00 no response slots, 0xXX 0x01 to 0xFF num of subevent response slots
    gap_set_pa_parameters(pawr_adv_handle, pawr_interval_1_25ms, false, &subevent_param);

    uint8_t pa_data[] = {'B','E','S','P','A','W','R'};
    gap_set_pa_data(pawr_adv_handle, GAP_ADV_DATA_COMPLETE, pa_data, sizeof(pa_data));

    gap_set_pa_enable(pawr_adv_handle, true, true);
    gap_enable_advertising(pawr_adv_handle, 0, 0);
}

void rm_ctrl_bis_stop_pawr(void)
{
    TRACE(1, "%s", __func__);

    if (pawr_adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        TRACE(1, "%s: pawr_adv_handle is invalid", __func__);
        return;
    }

    gap_set_pa_enable(pawr_adv_handle, false, false);
    gap_disable_advertising(pawr_adv_handle, true, GAP_ADV_DISABLE_BY_NONE);
    pawr_adv_handle = GAP_INVALID_ADV_HANDLE;
}

void rm_ctrl_bis_start_pa(void)
{
    TRACE(1, "%s", __func__);

    if (bap_big_id != BAP_INVALID_BIG_ID)
    {
        TRACE(0, "%s: BIG already exist", __func__);
        return;
    }

    if (pa_adv_handle != GAP_INVALID_ADV_HANDLE)
    {
        TRACE(0, "%s: pa already exist", __func__);
        return;
    }

    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = false;
    adv.connectable = false;
    adv.scannable = false;
    adv.use_legacy_pdu = false;
    adv.include_tx_power_data = false;
    adv.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising = true;
    adv.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    adv.has_prefer_adv_tx_power = true;
    adv.adv_tx_power = 16;
    adv.secondary_adv_max_skip = 0;
    adv.primary_adv_phy = GAP_PHY_LE_1M;
    adv.primary_coded_phy_prefer = GAP_CODED_PHY_NO_PREFER_CODING;
    adv.secondary_adv_phy = GAP_PHY_LE_2M;
    adv.secondary_coded_phy_prefer = GAP_CODED_PHY_NO_PREFER_CODING;
    adv.has_custom_adv_timing = true;
    adv.start_bg_advertising = true;
    adv.adv_timing.min_adv_bg_interval_slot = 160; // 100ms
    adv.adv_timing.max_adv_bg_interval_slot = 160;

    pa_adv_handle = gap_create_advertising_set(&adv, (gap_adv_callback_t)rm_ctrl_adv_callback);
    TRACE(0, "pa_adv_handle = %x", pa_adv_handle);

    uint8_t adv_data[256] = {0};
    uint8_t adv_data_len = 0;

    struct ltv_rm_ctrl_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t rm_ctrl_uuid;
    } rm_ctrl_advData;

    rm_ctrl_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    rm_ctrl_advData.rm_ctrl_uuid = RM_CTRL_SERVICE_UUID;
    rm_ctrl_advData.len = sizeof(rm_ctrl_advData) - sizeof(rm_ctrl_advData.len);
    memcpy(&adv_data[adv_data_len], &rm_ctrl_advData, sizeof(rm_ctrl_advData));
    adv_data_len += sizeof(rm_ctrl_advData);
    gap_set_adv_data(pa_adv_handle, adv_data, adv_data_len);

    uint16_t pa_interval_1_25ms = 80; // 100ms
    gap_set_pa_parameters(pa_adv_handle, pa_interval_1_25ms, false, NULL);

    uint8_t pa_data[] = {'B','E','S','P','A'};
    gap_set_pa_data(pa_adv_handle, GAP_ADV_DATA_COMPLETE, pa_data, sizeof(pa_data));

    gap_set_pa_enable(pa_adv_handle, true, true);
    gap_enable_advertising(pa_adv_handle, 0, 0);
}

void rm_ctrl_bis_stop_pa(void)
{
    TRACE(1, "%s", __func__);

    if (pa_adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        TRACE(1, "%s: pa_adv_handle is invalid", __func__);
        return;
    }

    gap_set_pa_enable(pa_adv_handle, false, false);
    gap_disable_advertising(pa_adv_handle, true, GAP_ADV_DISABLE_BY_NONE);
    pa_adv_handle = GAP_INVALID_ADV_HANDLE;
}

void rm_ctrl_bis_start_adv(void)
{
    if (adv_handle != GAP_INVALID_ADV_HANDLE)
    {
        TRACE(1, "%s: already start, adv_handle %04x", __func__, adv_handle);
        return;
    }

    uint8_t adv_data[256] = {0};
    uint8_t adv_data_len = 0;

    adv_data[0] = BES_GAPM_ADV_AD_TYPE_FLAGS_INFO_LENGTH;
    adv_data[1] = BES_GAP_AD_TYPE_FLAGS;
    adv_data[2] = BES_GAP_LE_GEN_DISCOVERABLE_FLG_BIT | BES_GAP_BR_EDR_NOT_SUPPORTED_BIT;
    adv_data_len = 3;

    // Local Name
    const char *local_name = bt_get_ble_local_name();
    if (local_name != NULL)
    {
        uint32_t name_len = strlen(local_name);
        uint32_t avail = (sizeof(adv_data) > (uint32_t)adv_data_len + 2) ?
                         (sizeof(adv_data) - (uint32_t)adv_data_len - 2) : 0;
        if (name_len > avail)
        {
            TRACE(3, "[%s] local name truncated %u -> %u", __func__, name_len, avail);
            name_len = avail;
        }
        if (name_len > 0)
        {
            adv_data[adv_data_len] = (uint8_t)(name_len + sizeof(uint8_t));
            adv_data_len++;
            adv_data[adv_data_len] = BES_GAP_AD_TYPE_COMPLETE_NAME;
            adv_data_len++;
            memcpy(&adv_data[adv_data_len], local_name, name_len);
            adv_data_len += name_len;
        }
    }

    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = false;
    adv.connectable = true;
    adv.scannable = true;
    adv.use_legacy_pdu = false;
    adv.include_tx_power_data = false;
    adv.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising = true;
    adv.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    adv.has_prefer_adv_tx_power = true;
    adv.adv_tx_power = 16;
    adv.secondary_adv_max_skip = 0;
    adv.primary_adv_phy = GAP_PHY_LE_1M;
    adv.primary_coded_phy_prefer = GAP_CODED_PHY_NO_PREFER_CODING;
    adv.secondary_adv_phy = GAP_PHY_LE_2M;
    adv.secondary_coded_phy_prefer = GAP_CODED_PHY_NO_PREFER_CODING;
    adv.has_custom_adv_timing = true;
    adv.start_bg_advertising = true;
    adv.adv_timing.min_adv_bg_interval_slot = 40; // 25ms
    adv.adv_timing.max_adv_bg_interval_slot = 40;

    adv_handle = gap_create_advertising_set(&adv, (gap_adv_callback_t)rm_ctrl_adv_callback);
    gap_set_adv_data(adv_handle, adv_data, adv_data_len);
    gap_enable_advertising(adv_handle, 0, 0);
}

void rm_ctrl_bis_stop_adv(void)
{
    TRACE(0, "%s", __func__);

    if (adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        TRACE(0, "%s: adv_handle is invalid", __func__);
        return;
    }

    gap_disable_advertising(adv_handle, true, GAP_ADV_DISABLE_BY_NONE);
    adv_handle = GAP_INVALID_ADV_HANDLE;
}

void rm_ctrl_bis_send_data(void)
{
    uint8_t data[RM_CTRL_DATA_LEN] = {0};
    memcpy(data, BIS_CTRL_DATA, sizeof(data));
    uint8_t payload_len = sizeof(data);

    if (payload_len > RM_CTRL_DATA_LEN)
    {
        payload_len = RM_CTRL_DATA_LEN;
    }

    struct iso_packet_t
    {
        struct hci_iso_timestamp_header_t header;
        uint8_t payload_data[RM_CTRL_DATA_LEN];
    } iso_packet;


    uint16_t iso_conn_handle = (bis_iso_handle & HCI_CONN_HANDLE_MASK) | HCI_ISO_PB_COMPLETE_SDU |
                               HCI_ISO_TS_FLAG_SET;
    uint16_t iso_data_load_length = HCI_ISO_SDU_MAX_HEADER_LEN + payload_len;  // length 0~13 rfu 14~15
    uint16_t iso_sdu_length = (payload_len & HCI_ISO_SDU_LEN_MASK) | HCI_ISO_PS_GOOD_DATA;

    if (bis_iso_handle == HCI_INVALID_CONN_HANDLE)
    {
        TRACE(0, "%s invalid conhdl", __func__);
        return;
    }

    if (payload_len == 0 || payload_len > HCI_ISO_SDU_LEN_MASK ||
            iso_data_load_length > HCI_ISO_PYL_LEN_MASK)
    {
        TRACE(0, "%s invalid payloadlen %d", __func__, payload_len);
        return;
    }

    iso_packet.header.iso_hci_type = HCI_DATA_TYPE_ISO;
    iso_packet.header.iso_conn_handle = co_host_to_uint16_le(iso_conn_handle);
    iso_packet.header.iso_data_load_length = co_host_to_uint16_le(iso_data_load_length);
    iso_packet.header.iso_sdu_timestamp = 0;
    iso_packet.header.iso_sdu_sequence_num = 0;
    iso_packet.header.iso_sdu_length = co_host_to_uint16_le(iso_sdu_length);
    memcpy(iso_packet.payload_data, data, payload_len);

    rm_ctrl_send_data((uint8_t*)&iso_packet, sizeof(struct hci_iso_timestamp_header_t) + payload_len);
}

static uint8_t broadcast_code[16] = {0};
static bool pa_sync_established = false;
static uint16_t pa_sync_hdl = GAP_INVALID_SYNC_HANDLE;
static bool create_big_sync_pending = false;

static bool pawr_sync_established = false;
static uint16_t pawr_sync_hdl = GAP_INVALID_SYNC_HANDLE;
static int rm_ctrl_pa_sync_callback(uintptr_t scan, gap_pa_sync_event_t event, gap_pa_sync_callback_param_t param)
{
    gap_dt_parsed_t parsed_adv = {0};

    if (event == GAP_PA_SYNC_EVENT_SYNC_ESTABLISHED)
    {
        POSSIBLY_UNUSED const gap_pa_sync_establish_t *pa_sync = param.pa_sync_estb;
        TRACE(0, "pa_sync_callback pa established: %02x sync_handle %04x service_data %04x num_subevents %d",
            pa_sync->error_code, pa_sync->pa_sync_hdl, pa_sync->service_data, pa_sync->num_subevents);

        if(pa_sync->error_code == BT_STS_SUCCESS)
        {
            if (pa_sync->num_subevents == 0)
            {
                pa_sync_established = true;
                pa_sync_hdl = pa_sync->pa_sync_hdl;
                create_big_sync_pending = false;
            }
            else
            {
                pawr_sync_established = true;
                pawr_sync_hdl = pa_sync->pa_sync_hdl;

                if (pa_sync_hdl != GAP_INVALID_SYNC_HANDLE)
                {
                    gap_disable_scanning();
                }

                bool enable = 0x01;
                bool filter_duplicated = 0x01;
                uint8_t subevent = 0x00;
                gap_set_pa_sync_subevent(pawr_sync_hdl, false, 1, &subevent);
                gap_set_pa_receive_enable(pawr_sync_hdl, enable, filter_duplicated);
            }
        }
        else
        {
            rm_ctrl_start_sync();
        }
    }
    else if (event == GAP_PA_SYNC_EVENT_SYNC_TERMINATED)
    {
        POSSIBLY_UNUSED const gap_pa_sync_terminated_t *pa_term = param.pa_sync_term;
        TRACE(0, "pa_sync_callback pa terminated sync handle %04x", pa_term->pa_sync_hdl);
        if (pa_term->pa_sync_hdl == pa_sync_hdl)
        {
            pa_sync_hdl = GAP_INVALID_SYNC_HANDLE;
            pa_sync_established = false;
        }
        else if (pa_term->pa_sync_hdl == pawr_sync_hdl)
        {
            pawr_sync_hdl = GAP_INVALID_SYNC_HANDLE;
            pawr_sync_established = false;
        }
        else
        {
            TRACE(0, "pa_sync_callback pa terminated unknown sync handle %04x", pa_term->pa_sync_hdl);
        }
    }
    else if (event == GAP_PA_SYNC_EVENT_PA_REPORT)
    {
        const gap_adv_report_t *pa_report = param.per_adv_report;
        gap_dt_parse_ltv_data_types(pa_report->data, pa_report->data_length, &parsed_adv);
        TRACE(0, "pa_sync_callback pa report: sync_handle %04x adv_sid %d peer addr %d %04x bc %d %p",
            pa_report->sync_handle, pa_report->adv_set_id, pa_report->peer_type,
            CO_COMBINE_UINT16_BE(pa_report->peer_addr.address), parsed_adv.big_info_data_len, parsed_adv.broadcast_code);
        if (parsed_adv.broadcast_code)
        {
            memcpy(broadcast_code, parsed_adv.broadcast_code, sizeof(broadcast_code));
        }

        if (pa_report->sync_handle == pawr_sync_hdl)
        {
            gap_pa_response_data_t pa_rsp_data;

            uint8_t rsp_data[4]={0xAA,0xBB,0xCC,0xDD};

            pa_rsp_data.response_data_len = sizeof(rsp_data);
            pa_rsp_data.response_data = rsp_data;
            pa_rsp_data.response_slot = 0;
            pa_rsp_data.response_subevent = HCI_LE_PA_REPORT_DATA_COMPLETE;

            TRACE(0, "pa_sync_callback set rsp data");

            gap_set_pa_response_data(pa_report->sync_handle, pa_report->pa_event_counter, pa_report->subevent, &pa_rsp_data);
        }
    }
    else if (event == GAP_PA_SYNC_EVENT_BIG_INFO_REPORT)
    {
        const gap_big_info_adv_report_t *big_info = param.big_info_report;
        TRACE(0, "pa_sync_callback big info: sync_handle %04x num_bis %d nse %d bn %d iso_interval %d*1.25ms encrypted %d",
            big_info->sync_handle, big_info->num_bis, big_info->nse, big_info->bn, big_info->iso_interval, big_info->encrypted);
        if (big_info->num_bis && !create_big_sync_pending)
        {
            if (pawr_sync_hdl != GAP_INVALID_SYNC_HANDLE)
            {
                gap_disable_scanning();
            }

            bap_big_sync_param_t big_param = {0};
            big_param.bis_count = 0x01; // 0x01 to 0x1F, total number of BISes to synchronize
            big_param.bis_index[0] = 0x01; // 0x01 to 0x1F, index of a BIS in the BIG
            big_param.big_sync_timeout = 0x4000; // 0x0A to 0x4000, per 10ms, 100ms to 163.84s, sync timeout for the BIG
            big_param.encryption = big_info->encrypted; // 0x00 unencrypted, 0x01 encrypted
            big_param.mse = 0x00; // 0x00 controler can schedule reception of any num of se up to NSE, 0x01 to 0x1F max num of se should be used
            if (big_info->encrypted)
            {
                memcpy(big_param.broadcast_code, broadcast_code, 16); // used for deriving the session key for decrypting payloads of BISes in the BIG
            }
            create_big_sync_pending = true;
            bap_create_big_sync(big_event_callback, big_info->sync_handle, &big_param);
        }
    }
    return 0;
}

static int rm_ctrl_scan_callback(uintptr_t scan, gap_scan_event_t event, gap_scan_callback_param_t param)
{
    gap_dt_parsed_t parsed_adv = {0};

    if (event == GAP_SCAN_EVENT_ADV_REPORT)
    {
        const gap_adv_report_t *adv_report = param.adv_report;
        // DUMP8("%02x ", adv_report->peer_addr.address, 6);
        if (adv_report->data_length)
        {
            // TRACE(1, "adv_report->data_length: %d", adv_report->data_length);
            // DUMP8("%02x ", adv_report->data, adv_report->data_length);

            BLE_ADV_DATA_T *particle;
            uint16_t servicesUuid = RM_CTRL_SERVICE_UUID;
            uint16_t pawrUuid = RM_CTRL_PAWR_SERVICE_UUID;

            for (uint32_t offset = 0; offset < adv_report->data_length;)
            {
                particle = (BLE_ADV_DATA_T *)(adv_report->data + offset);

                if (BLE_ADV_TYPE_SERVICE_16_BIT_DATA == particle->type)
                {
                    bool isBisPa = (particle->value[0] | (particle->value[1] << 8)) == servicesUuid;
                    bool isPawr = (particle->value[0] | (particle->value[1] << 8)) == pawrUuid;

                    if ((isBisPa && !pa_sync_established) || (isPawr && !pawr_sync_established))
                    {
                        TRACE(0, "found tareget device! uuid:%04x", particle->value[0] | (particle->value[1] << 8));

                        gap_dt_parse_ltv_data_types(adv_report->data, adv_report->data_length, &parsed_adv);

                        TRACE(0, "scan_callback adv report: adv_sid %d peer addr %d %04x bc %d %p", adv_report->adv_set_id, adv_report->peer_type,
                            CO_COMBINE_UINT16_BE(adv_report->peer_addr.address), parsed_adv.big_info_data_len, parsed_adv.broadcast_code);

                        gap_pa_sync_param_t sync_param;
                        sync_param.options = HCI_LE_PA_DUPLICATE_FILTER_INITIAL_ENABLE;
                        sync_param.adv_set_id = adv_report->adv_set_id;
                        sync_param.adv_addr_type = adv_report->peer_type;
                        sync_param.adv_addr = adv_report->peer_addr;
                        sync_param.skip = 0x0000;
                        sync_param.sync_timeout_10ms = 0x4000;
                        sync_param.sync_cte_type = 0x00;
                        if (parsed_adv.broadcast_code)
                        {
                            memcpy(broadcast_code, parsed_adv.broadcast_code, sizeof(broadcast_code));
                        }
                        gap_pa_create_sync(&sync_param, rm_ctrl_pa_sync_callback);
                        break;
                    }
                }
                offset += (ADV_PARTICLE_HEADER_LEN + particle->length);
            }
        }
    }

    return 0;
}

void rm_ctrl_start_sync(void)
{
    TRACE(1,"%s", __func__);

    if (pa_sync_hdl != GAP_INVALID_SYNC_HANDLE && pawr_sync_hdl != GAP_INVALID_SYNC_HANDLE)
    {
        TRACE(0,"%s already synced pa_sync_hdl:%04x, pawr_sync_hdl:%04x",__func__,pa_sync_hdl, pawr_sync_hdl);
        return;
    }

    gap_disable_scanning();

    gap_scan_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_SCAN_FILTER_POLICY_EXT_UNFILTERED;
    params.active_scan = false;
    params.filter_duplicated = true;
    params.slow_scan = false;
    params.continue_scanning = false;
    params.has_custom_scan_timing = false;
    params.dont_auto_start = false;
    params.duration_10ms = 1000;

    gap_start_scanning(&params, (gap_scan_callback_t)rm_ctrl_scan_callback);
}

void rm_ctrl_stop_sync_pawr(void)
{
    TRACE(1,"%s", __func__);

    gap_disable_scanning();

    if (pawr_sync_hdl == GAP_INVALID_SYNC_HANDLE)
    {
        TRACE(0, "%s: pawr_sync_hdl is invalid", __func__);
        return;
    }

    gap_pa_terminate_sync(pawr_sync_hdl);
    pawr_sync_hdl = GAP_INVALID_SYNC_HANDLE;
}

void rm_ctrl_stop_sync_pa(void)
{
    TRACE(1,"%s", __func__);

    gap_disable_scanning();

    if (pa_sync_hdl == GAP_INVALID_SYNC_HANDLE)
    {
        TRACE(0, "%s: pa_sync_hdl is invalid", __func__);
        return;
    }

    gap_pa_terminate_sync(pa_sync_hdl);
    pa_sync_hdl = GAP_INVALID_SYNC_HANDLE;
}

static void bt_sync_irq_handler(enum HAL_CMU_BT_TRIGGER_SRC_T src)
{
    btdrv_syn_clr_trigger((uint8_t)src);
    hal_cmu_bt_trigger_disable(src);
}

void rm_ctrl_bis_recv_data_callback(void)
{
    uint32_t bis_anchor_time = btdrv_reg_op_big_anchor_timestamp(bis_iso_handle);
    btdrv_syn_clr_trigger(HAL_CMU_BT_TRIGGER_SRC_0);
    btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
    bt_syn_ble_set_tg_ticks(bis_anchor_time, HAL_CMU_BT_TRIGGER_SRC_0);

    hal_cmu_bt_trigger_set_handler(HAL_CMU_BT_TRIGGER_SRC_0, bt_sync_irq_handler);
    hal_cmu_bt_trigger_enable(HAL_CMU_BT_TRIGGER_SRC_0);
}
