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
#if (BLE_AUDIO_ENABLED)
#include "platform_lea_adapter.h"
#include "platform_le_adapter.h"
#include "platform_bt_types.h"
#include "bta_ble_api.h"
#include "hal_trace.h"
#include "cmsis_os.h"
#include "string.h"

ada_lea_env_t ada_lea_env = {0};
/* ENVIRONMENT */
/* INTERNAL CALLBACKS */
static custom_base_bt_std_addr_t ada_lea_get_bdaddr_by_conidx(uint8_t conidx)
{
    ble_bdaddr_t addr_le = {{0}};
    custom_base_bt_std_addr_t hanset_addr = {0};
    bta_ble_get_addr_by_conidx(conidx, &addr_le);
    custom_base_little_endian_to_bdaddr(&hanset_addr,addr_le.addr);
    return hanset_addr;
}
static void ada_lea_ase_state_status_ind(uint8_t con_lid, uint8_t ase_lid, bt_lea_ascs_ase_state_t state)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    switch (state)
    {
        case BT_LEA_ASCS_ASE_STATE_CODEC_CONFIGURED:
        {
            if (ada_lea_env.ada_evt_cb.lea_bap_ase_codec_configure_report != NULL)
            {
                ada_lea_env.ada_evt_cb.lea_bap_ase_codec_configure_report(addr, CUSTOM_GATT_ASCS_ASE_RESULT_SUCCESS);
            }
        }
        break;
        case BT_LEA_ASCS_ASE_STATE_QOS_CONFIGURED:
        {
            if (ada_lea_env.ada_evt_cb.lea_bap_ase_qos_configure_report != NULL)
            {
                ada_lea_env.ada_evt_cb.lea_bap_ase_qos_configure_report(addr, CUSTOM_GATT_ASCS_ASE_RESULT_SUCCESS);
            }
        }
        break;
        case BT_LEA_ASCS_ASE_STATE_ENABLING:
        {
            if (ada_lea_env.ada_evt_cb.lea_bap_ase_enable_report != NULL)
            {
                ada_lea_env.ada_evt_cb.lea_bap_ase_enable_report(addr, CUSTOM_GATT_ASCS_ASE_RESULT_SUCCESS, (custom_base_bt_bap_audio_context_e)bta_lea_get_curr_context_bf_by_ase_lid(ase_lid));
            }
        }
        break;
        case BT_LEA_ASCS_ASE_STATE_DISABLING:
        {
            if (ada_lea_env.ada_evt_cb.lea_bap_ase_disable_report != NULL)
            {
                ada_lea_env.ada_evt_cb.lea_bap_ase_disable_report(addr, CUSTOM_GATT_ASCS_ASE_RESULT_SUCCESS);
            }
        }
        break;
        default:
        {
            break;
        }
    }
}
static void ada_lea_media_state_changed_ind(uint8_t con_lid, bt_lea_mcp_playback_state_t media_state)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    if (ada_lea_env.ada_evt_cb.lea_mcp_media_state_change_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_mcp_media_state_change_report(addr, (custom_base_bt_media_state_e)media_state);
    }
}
static void ada_lea_cis_established_ind(const bt_lea_cis_info_t *ascs_cis_established)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(ascs_cis_established->con_lid);
    custom_base_bt_bap_cis_established_pram_report_t cis_estb_report =
    {
        .maxPduMtoS = ascs_cis_established->cis_config.max_pdu_m2s,
        .maxPduStoM = ascs_cis_established->cis_config.max_pdu_s2m,
        .isoInterval = (uint16_t)(ascs_cis_established->cig_config.iso_intv_frames * (1.25)),
        .nse = ascs_cis_established->cis_config.nse,
        .bnMtoS = ascs_cis_established->cis_config.bn_m2s,
        .bnStoM = ascs_cis_established->cis_config.bn_s2m,
        .ftMtoS = ascs_cis_established->cis_config.ft_m2s,
        .ftStoM = ascs_cis_established->cis_config.ft_s2m,
    };
    if (ada_lea_env.ada_evt_cb.lea_iso_cis_established_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_iso_cis_established_report(addr, &cis_estb_report);
    }
}
static void ada_lea_cis_disconnected_ind(uint8_t con_lid, uint8_t cig_id, uint8_t cis_id, uint8_t reason)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    if (ada_lea_env.ada_evt_cb.lea_iso_cis_disconnected_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_iso_cis_disconnected_report(addr, reason);
    }
}
static void ada_lea_mcp_set_cfg_cmp_ind(uint8_t con_lid, uint8_t media_lid, uint8_t char_type, uint8_t err_code)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    custom_base_bt_characteristic_uuid_e uuid;
    if (char_type == ADA_GAF_MC_CHAR_TYPE_MEDIA_CP)
    {
        uuid = CUSTOM_CHAR_MEDIA_CONTROL_POINT;
    }
    else if (char_type == ADA_GAF_MC_CHAR_TYPE_MEDIA_STATE)
    {
        uuid = CUSTOM_CHAR_MEDIA_STATE;
    }
    else
    {
        return;
    }
    if (ada_lea_env.ada_evt_cb.lea_mcp_start_char_reg_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_mcp_start_char_reg_report(addr, uuid);
    }
    if (ada_lea_env.ada_evt_cb.lea_mcp_char_reg_result_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_mcp_char_reg_result_report(addr, uuid, err_code);
    }
}
static void ada_lea_vcp_vcs_cccd_written_ind(uint8_t con_lid, uint8_t char_type)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    custom_base_bt_characteristic_uuid_e uuid;
    if (char_type == ADA_VC_CHAR_TYPE_STATE)
    {
        uuid = CUSTOM_CHAR_VOLUME_STATE;
    }
    else if (char_type == ADA_VC_CHAR_TYPE_FLAGS)
    {
        uuid = CUSTOM_CHAR_VOLUME_FLAGS;
    }
    else
    {
        return;
    }
    if (ada_lea_env.ada_evt_cb.lea_vcp_vcs_char_reg_by_phone_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_vcp_vcs_char_reg_by_phone_report(addr, uuid, CUSTOM_GATT_SERVER_OPCODE_SUCCESS);
    }
}
static void ada_lea_vcp_vcs_vol_changed_ind(uint8_t con_lid, uint8_t volume, uint8_t mute)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    if (ada_lea_env.ada_evt_cb.lea_vcp_vcs_vol_set_by_phone_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_vcp_vcs_vol_set_by_phone_report(addr, volume);
    }
}
static void ada_lea_tmap_role_value_ind(uint8_t con_lid, uint8_t err_code, uint16_t role_bf)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    if (ada_lea_env.ada_evt_cb.lea_tmap_role_read_result_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_tmap_role_read_result_report(addr, err_code, role_bf);
    }
}
static void ada_lea_pacs_reg_ntf_by_phone_ind(uint8_t con_lid)
{
    custom_base_bt_std_addr_t addr = ada_lea_get_bdaddr_by_conidx(con_lid);
    if (ada_lea_env.ada_evt_cb.lea_bap_sink_pac_reg_ntf_by_phone_report != NULL)
    {
        ada_lea_env.ada_evt_cb.lea_bap_sink_pac_reg_ntf_by_phone_report(addr, CUSTOM_CHAR_SINK_PAC, CUSTOM_GATT_SERVER_OPCODE_SUCCESS);
    }
}
static void ada_lea_mob_conn_state_ind(uint8_t con_lid, const bt_lea_conn_state_t *p_conn_state)
{
    if (p_conn_state->acl_state == BT_LEA_ACL_DISCONNECTED)
    {
    }
    else if (p_conn_state->acl_state == BT_LEA_ACL_CONNECTED)
    {
    }
}

static void app_ibrt_lea_event_callback_test(const bt_lea_evt_packet_t *evt_pkt)
{
    bt_lea_evt_header_t *evt_header = (bt_lea_evt_header_t *)evt_pkt;

    TRACE(0, "[%s] event: %d", __func__, evt_header->type);

    switch (evt_header->type)
    {
        case BT_LEA_EVT_VOL_CHANGED:
        {
            ada_lea_vcp_vcs_vol_changed_ind(evt_pkt->lea_vol_changed.con_lid, evt_pkt->lea_vol_changed.volume, evt_pkt->lea_vol_changed.mute);
            break;
        }
        case BT_LEA_EVT_VCP_VCS_CCCD_WRITTEN_IND:
        {
            ada_lea_vcp_vcs_cccd_written_ind(evt_pkt->lea_vcp_vcs_cccd_written_ind.con_lid, evt_pkt->lea_vcp_vcs_cccd_written_ind.char_type);
            break;
        }
        case BT_LEA_EVT_STREAM_STATUS_CHANGED:
        {
            ada_lea_ase_state_status_ind(evt_pkt->lea_stream_state.con_lid, evt_pkt->lea_stream_state.ase_lid, evt_pkt->lea_stream_state.curr_state);
            break;
        }
        case BT_LEA_EVT_MCP_MCC_CHAR_VALUE:
        {
            if (evt_pkt->lea_mcp_mcc_char_value.char_type != 12)
            {
                break;
            }

            bt_lea_mcp_playback_state_t state = (bt_lea_mcp_playback_state_t)(evt_pkt->lea_mcp_mcc_char_value.val_len ? *evt_pkt->lea_mcp_mcc_char_value.val : 0);
    
            ada_lea_media_state_changed_ind(evt_pkt->lea_mcp_mcc_char_value.con_lid, state);
            break;
        }
        case BT_LEA_EVT_PACS_CCCD_WRITTEN_IND:
        {
            ada_lea_pacs_reg_ntf_by_phone_ind(evt_pkt->lea_pacs_cccd_written_ind.con_lid);
            break;
        }
        case BT_LEA_EVT_CIS_ESTABLISHED_IND:
        {
            ada_lea_cis_established_ind(evt_pkt->lea_cis_established_ind.p_cis_estb);
            break;
        }
        case BT_LEA_EVT_CIS_DISCONNECTED_IND:
        {
            ada_lea_cis_disconnected_ind(evt_pkt->lea_cis_disconnected_ind.con_lid,
                evt_pkt->lea_cis_disconnected_ind.cig_id,
                evt_pkt->lea_cis_disconnected_ind.cis_id,
                evt_pkt->lea_cis_disconnected_ind.reason);
            break;
        }
        case BT_LEA_EVT_MCP_MCC_SET_CFG_CMP_IND:
        {
            ada_lea_mcp_set_cfg_cmp_ind(evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.con_lid, 
                evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.media_lid,
                evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.char_type, 
                evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.err_code);
            break;
        }
        case BT_LEA_EVT_TMAP_READ_ROLE_CMP_IND:
        {
            ada_lea_tmap_role_value_ind(evt_pkt->lea_tmap_read_role_cmp_ind.con_lid,
                evt_pkt->lea_tmap_read_role_cmp_ind.err_code,
                evt_pkt->lea_tmap_read_role_cmp_ind.role_bf);
            break;
        }
        case BT_LEA_EVT_MOB_CONNECTION_STATE:
        {
            ada_lea_mob_conn_state_ind(evt_pkt->lea_mob_connection_state.conidx,
                &(evt_pkt->lea_mob_connection_state.state));
            break;
        }
        default:
        {
            // DEBUG_WARNING(0, "%s invalid evt!", __func__);
        } break;
    }
}

/* FUNCTIONS */
void ada_lea_adapter_init(void)
{
    if (ada_lea_env.initilized == true)
    {
        return;
    }

    ada_lea_env.initilized = true;
    bta_lea_register_event_callback(app_ibrt_lea_event_callback_test);
    bta_ble_deregister_adv(BT_BLE_GAP_ADV_USER_BLE_AUDIO);
}
void ada_lea_adapter_deinit(void)
{
    if (ada_lea_env.initilized == false)
    {
        return;
    }
    memset(&ada_lea_env, 0, sizeof(ada_lea_env));
}
uint8_t ada_bt_lea_get_conidx_by_addr(custom_base_bt_std_addr_t addr)
{
    uint8_t conidx = BT_INVALID_DEVICE_ID;
    custom_bt_arry_addr_type_t handset_addr = {{0}};
    custom_base_bdaddr_to_little_endian(&addr,handset_addr.addr);

    ble_bdaddr_t addr_le = {{0}};

    for (conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
    {
        bta_ble_get_addr_by_conidx(conidx, &addr_le);

        if (memcmp(&addr_le, &handset_addr, sizeof(addr_le)) == 0)
        {
            return conidx;
        }
    }

    return BT_INVALID_DEVICE_ID;
}
void ada_bt_lea_micp_mics_mute_mic(bool mute)
{
    bta_lea_micp_set_mute(mute);
}
void ada_bt_lea_demo(void)
{
    ada_lea_adapter_init();
    ada_lea_adapter_deinit();
}
#endif /* BLE_AUDIO_ENABLED */