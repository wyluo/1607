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

#ifdef BIS_SELFSCAN_ENABLED

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_logger.h"
#include "bes_hm_adapt_utils.h"

#include "bes_hm_adapt_if.h"

#include "app_bis_selfscan.h"

#include <cstring>


#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_BC"


extern void app_bis_selfscan_dp_rx_data_handler(const uint8_t *rx_data, uint16_t data_len);


#define CODEC_ID_LENGTH     (5)
#define CODEC_FORMAT_mSBC   (0x05)
#define CODEC_FORMAT_LC3    (0x06)


#define CODEC_SPEC_CONFIG_TYPE_SAMPLE_FREQUENCY             (0x01)
#define CODEC_SPEC_CONFIG_TYPE_FRAME_DURATION               (0x02)
#define CODEC_SPEC_CONFIG_TYPE_AUDIO_CHANNEL_ALLOCATION     (0x03)
#define CODEC_SPEC_CONFIG_TYPE_OCTETS_PER_CODEC_FRAME       (0x04)
#define CODEC_SPEC_CONFIG_TYPE_CODEC_FRAME_BLOCKS_PER_SDU   (0x05)

typedef struct {
    union {
        uint8_t mask;
        struct {
            uint8_t sample_frequency : 1;
            uint8_t frame_duration : 1;
            uint8_t audio_channel_allocation : 1;
            uint8_t octets_per_codec_frame : 1;
            uint8_t codec_frame_blocks_per_sdu : 1;
        };
    } types;
    uint8_t sample_frequency;
    uint8_t frame_duration;
    uint32_t audio_channel_allocation;
    uint16_t octets_per_codec_frame;
    uint8_t codec_frame_blocks_per_sdu;
} hm_adapt_codec_spec_cfgs_t;

static hm_adapt_codec_spec_cfgs_t parse_codec_spec_cfgs(uint8_t *p_data, uint16_t data_len)
{
    hm_adapt_codec_spec_cfgs_t result = { 0 };
    uint8_t type = 0;

    BUF_INIT(p_data);

    while (BUF_GET_OFFSET() < data_len) {
        BUF_ADD_OFFSET(1); // * skip length field
        BUF_LDR_VAL8(type);
        switch (type) {
        case CODEC_SPEC_CONFIG_TYPE_SAMPLE_FREQUENCY:
        {
            result.types.sample_frequency = true;
            BUF_LDR_VAL8(result.sample_frequency);
        }   break;
        case CODEC_SPEC_CONFIG_TYPE_FRAME_DURATION:
        {
            result.types.frame_duration = true;
            BUF_LDR_VAL8(result.frame_duration);
        }   break;
        case CODEC_SPEC_CONFIG_TYPE_AUDIO_CHANNEL_ALLOCATION:
        {
            result.types.audio_channel_allocation = true;
            BUF_LDR_VAL32(result.audio_channel_allocation);
        }   break;
        case CODEC_SPEC_CONFIG_TYPE_OCTETS_PER_CODEC_FRAME:
        {
            result.types.octets_per_codec_frame = true;
            BUF_LDR_VAL16(result.octets_per_codec_frame);
        }   break;
        case CODEC_SPEC_CONFIG_TYPE_CODEC_FRAME_BLOCKS_PER_SDU:
        {
            result.types.codec_frame_blocks_per_sdu = true;
            BUF_LDR_VAL8(result.codec_frame_blocks_per_sdu);
        }   break;
        default:
        {
            HM_LOG_E("%s invalid type %d", __func__, type);
        }   break;
        }
    }

    HM_LOG_I(
        "%s {types:0x%02x,sample_freq:%d,frame_duration:%d,audio_chan_alloc:%d,octets_per_frame:%d,blocks_per_sdu:%d}", __func__,
        result.types.mask, result.sample_frequency, result.frame_duration, result.audio_channel_allocation,
        result.octets_per_codec_frame, result.codec_frame_blocks_per_sdu
    );

    return result;
}


static bool convert_selfscan_result_to_group_info(const struct app_bis_src_scan_result *p_result, hm_auracast_group_info_t *p_group_info)
{
    if (p_result == NULL || p_group_info == NULL) return false;

    memcpy(p_group_info->address, p_result->src_addr.addr, sizeof(p_result->src_addr.addr));
    p_group_info->address_type = p_result->src_addr.addr_type;
    p_group_info->encrypted = p_result->encrypted;
    p_group_info->standard_quality = p_result->pba_feature & HM_BIT_MASK(1);
    p_group_info->high_quality = p_result->pba_feature & HM_BIT_MASK(2);
    p_group_info->name_len = p_result->broadcast_name_len;
    memcpy(p_group_info->name, p_result->broadcast_name, p_result->broadcast_name_len);

    return true;
}

static uint8_t convert_selfscan_codec_to_lib_codec(uint8_t codec[5]) {
    switch (codec[0]) {
        case CODEC_FORMAT_mSBC: return HM_CODEC_TYPE_mSBC;
        case CODEC_FORMAT_LC3:  return HM_CODEC_TYPE_LC3;
        default:                return HM_CODEC_TYPE_UNKNOWN;
    }
}

static void hm_adapt_bc_scan_state_cb(bool started)
{
    if (started)
    {
        HM_ADAPT_SEND_MESSAGE_0(HM_LIB_MSG_AURACAST_ENTRY_SCAN);
    }
    else
    {
        // * no actual error code will be reported from the lower layer
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_AURACAST_EXIT_SCAN, 0);
    }
}

static void hm_adapt_scan_result_cb(uint8_t src_lid, const struct app_bis_src_scan_result *p_result)
{
    hm_auracast_group_info_t *p_group_info = (hm_auracast_group_info_t *)hm_adapt_malloc(sizeof(hm_auracast_group_info_t));

    if (p_group_info == NULL) {
        HM_LOG_E("group info malloc fail {src_lid:%d}", src_lid);
        return;
    }

    convert_selfscan_result_to_group_info(p_result, p_group_info);

    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_AURACAST_GROUP_INFO_UPDATE, (uint32_t)p_group_info);
}

static void hm_adapt_bc_sync_state_cb(const ble_bdaddr_t *p_src_addr, uint8_t adv_sid, uint16_t sync_hdl,
                                       enum selfscan_sync_state sync_state, uint16_t error)
{
    uint8_t src_lid = app_bis_selfscan_get_src_lid_by_addr_info(p_src_addr, adv_sid);

    if (src_lid == APP_BIS_SELFSCAN_INVALID_SRC_LID)
    {
        HM_LOG_I("%s scan result cache removed", __func__);
        return;
    }

    switch (sync_state)
    {
    case APP_BIS_SELFSCAN_SYNC_RUNNING:
    {
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_AURACAST_ENTRY_SYNC, src_lid);
    }
    break;
    case APP_BIS_SELFSCAN_SYNC_SUCCESS:
    case APP_BIS_SELFSCAN_SYNC_FAILED:
    {
        hm_auracast_group_info_t *p_group_info = NULL;
        struct app_bis_src_scan_result *p_result = app_bis_selfscan_get_scan_result_by_addr_info(p_src_addr, adv_sid);
        if (p_result) {
            p_group_info = (hm_auracast_group_info_t *)hm_adapt_malloc(sizeof(hm_auracast_group_info_t));
            convert_selfscan_result_to_group_info(p_result, p_group_info);
        }
        HM_ADAPT_SEND_MESSAGE_3(HM_LIB_MSG_AURACAST_EXIT_SYNC, error, (uint32_t)p_group_info, src_lid);
    }
    break;
    }
}

static void hm_adapt_bc_base_info_cb(const ble_bdaddr_t *p_src_addr, uint8_t adv_sid, uint16_t sync_hdl, const uint8_t *p_base_data, uint16_t data_len)
{
    hm_auracast_pa_base_update_t *p_pa_base = NULL;
    static uint8_t *p_base_org = NULL;
    static uint16_t org_base_len = 0;

    uint8_t num_bis = 0;
    uint8_t codec_id[CODEC_ID_LENGTH] = { 0 };
    uint8_t subgrp_codec_spec_cfg_len = 0;
    uint8_t *p_subgrp_codec_spec_cfg = NULL;
    uint8_t metadata_len = 0;
    uint8_t bis_codec_spec_cfg_len = 0;

    HM_LOG_I("%s {sync_hdl:%d,len:%d}", __func__, sync_hdl, data_len);

    if (p_base_org) {
        if (org_base_len == data_len && !memcmp(p_base_org, p_base_data, data_len)) {
            return;
        } else {
            hm_adapt_free(p_base_org);
        }
    }

    p_base_org = (uint8_t *)hm_adapt_malloc(data_len);
    if (p_base_org == NULL) {
        HM_LOG_E("pa base org malloc fail {sync_hdl:%d}", sync_hdl);
        hm_adapt_free(p_pa_base);
        return;
    }
    memcpy(p_base_org, p_base_data, data_len);
    org_base_len = data_len;

    p_pa_base = (hm_auracast_pa_base_update_t *)hm_adapt_zalloc(sizeof(hm_auracast_pa_base_update_t));
    if (p_pa_base == NULL) {
        HM_LOG_E("pa base info malloc fail {sync_hdl:%d}", sync_hdl);
        return;
    }

    memcpy(p_pa_base->address, p_src_addr->addr, sizeof(p_src_addr->addr));
    p_pa_base->address_type = p_src_addr->addr_type;

    DUMP8("%02x ", p_base_org, data_len);

    BUF_INIT(p_base_org);

    BUF_ADD_OFFSET(1); // * skip length field
    BUF_ADD_OFFSET(1); // * skip type field
    BUF_ADD_OFFSET(2); // * skip UUID
    BUF_ADD_OFFSET(3); // * skip Presentation_Delay

    BUF_LDR_VAL8(p_pa_base->subgroup_count);

    for (int i = 0; i < p_pa_base->subgroup_count; i++) {
        p_pa_base->subgroups[i].subgroup_idx = i;
        BUF_LDR_VAL8(num_bis);
        BUF_LDR_VAR(codec_id, CODEC_ID_LENGTH);
        p_pa_base->subgroups[i].codec = convert_selfscan_codec_to_lib_codec(codec_id);
        BUF_LDR_VAL8(subgrp_codec_spec_cfg_len);
        if (subgrp_codec_spec_cfg_len) {
            p_subgrp_codec_spec_cfg = BUF_GET_CURR();
            hm_adapt_codec_spec_cfgs_t parsed = parse_codec_spec_cfgs(p_subgrp_codec_spec_cfg, subgrp_codec_spec_cfg_len);
            p_pa_base->subgroups[i].sample_rate = (hm_sample_frequency_type_t)parsed.sample_frequency;
            BUF_ADD_OFFSET(subgrp_codec_spec_cfg_len); // * skip codec_spec_cfg
        }
        BUF_LDR_VAL8(metadata_len);
        if (metadata_len) {
            BUF_ADD_OFFSET(metadata_len);
        }
        for (int k = 0; k < num_bis; k++) {
            BUF_ADD_OFFSET(1); // * skip bis_index
            BUF_LDR_VAL8(bis_codec_spec_cfg_len);
            if (bis_codec_spec_cfg_len) {
                BUF_ADD_OFFSET(bis_codec_spec_cfg_len);
            }
        }
    }

    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_AURACAST_PA_BASE_UPDATE, (uint32_t)p_pa_base);
}

static void hm_adapt_bc_bcast_code_req_cb(uint8_t src_lid)
{

}

static void hm_adapt_bc_stream_state_cb(const ble_bdaddr_t *p_src_addr, uint8_t adv_sid, uint16_t sync_hdl, bool started)
{
    hm_auracast_group_info_t *p_group_info = NULL;
    struct app_bis_src_scan_result *p_result = app_bis_selfscan_get_scan_result_by_addr_info(p_src_addr, adv_sid);
    if (p_result) {
        p_group_info = (hm_auracast_group_info_t *)hm_adapt_malloc(sizeof(hm_auracast_group_info_t));
        convert_selfscan_result_to_group_info(p_result, p_group_info);
    }
    HM_ADAPT_SEND_MESSAGE_2(HM_LIB_MSG_AURACAST_STREAM_STATE_UPDATE, (uint32_t)p_group_info, started ? HM_LIB_AURACAST_STREAM_STATE_START : HM_LIB_AURACAST_STREAM_STATE_STOP);
}

static void hm_adapter_selfscan_handler(uint8_t *p_data, uint16_t len)
{
    app_bis_selfscan_dp_rx_data_handler(p_data, len);
}

uint8_t hm_adapt_auracast_start_scan(uint8_t scan_window)
{
    uint8_t start_scan [ ] = { APP_BIS_SELFSCAN_OP_SCAN_COMMAND, APP_BIS_SELFSCAN_SCAN_START, scan_window };
    hm_adapter_selfscan_handler(start_scan, sizeof(start_scan));
    return 0;
}

uint8_t hm_adapt_auracast_stop_scan(void)
{
    uint8_t stop_scan [ ] = { APP_BIS_SELFSCAN_OP_SCAN_COMMAND, APP_BIS_SELFSCAN_SCAN_STOP };
    hm_adapter_selfscan_handler(stop_scan, sizeof(stop_scan));
    return 0;
}

uint8_t hm_adapt_auracast_select_group(const uint8_t *addr, uint8_t addr_type, const uint8_t *broadcast_code, uint16_t code_len)
{
    if (code_len > HM_BC_CODE_LEN)
    {
        HM_LOG_E("%s unexpected code_len %d, code_len <= %d", __func__, code_len, HM_BC_CODE_LEN);
        return 0xFF;
    }

    uint8_t bcast_code[HM_BC_CODE_LEN] = { 0 };
    uint8_t start_sync[2 + HM_BC_CODE_LEN] = { APP_BIS_SELFSCAN_OP_SRC_SELECT_CMD };
    ble_bdaddr_t bleAddr = { 0 };

    memcpy(bleAddr.addr, addr, 6);
    bleAddr.addr_type = addr_type;

    start_sync[1] = app_bis_selfscan_get_src_lid_by_addr_info(&bleAddr, 0xFF);
    if (code_len > 0)
    {
        memcpy(bcast_code, broadcast_code, code_len);
        memcpy(start_sync + 2, bcast_code, HM_BC_CODE_LEN);
    }

    hm_adapter_selfscan_handler(start_sync, sizeof(start_sync));
    return 0;
}

uint8_t hm_adapt_auracast_unselect_group(void)
{
    uint8_t stop_sync [ ] = { APP_BIS_SELFSCAN_OP_STOP_SYNC };
    hm_adapter_selfscan_handler(stop_sync, sizeof(stop_sync));
    return 0;
}

#endif // BIS_SELFSCAN_ENABLED

int hm_adapt_bc_setup(void)
{
#ifdef BIS_SELFSCAN_ENABLED
    const app_bis_selfscan_evt_cb_t bis_selfscan_callbacks = {
        .cb_scan_state = hm_adapt_bc_scan_state_cb,
        .cb_scan_result = hm_adapt_scan_result_cb,
        .cb_sync_state = hm_adapt_bc_sync_state_cb,
        .cb_base_info = hm_adapt_bc_base_info_cb,
        .cb_bcast_code_req = hm_adapt_bc_bcast_code_req_cb,
        .cb_stream_state = hm_adapt_bc_stream_state_cb,
    };
    app_bis_selfscan_register_evt_cb(&bis_selfscan_callbacks);
#endif // BIS_SELFSCAN_ENABLED
    return 0;
}

#endif // CUSTOMER_ADAPTER_HM_SUPPORT
