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

#include "app_pts_bthost.h"
#include "bthost_logger.h"
#include "gatt_service.h"
#include "gaf_cfg.h"
#include "mc_common.h"
#include "mcc.h"
#include "mcs.h"

#if defined(BQB_PROFILE_TEST)

#if (ACC_MCC_ENABLE)
static void pts_acc_mcc_cb_bond_data(uint8_t con_lid, uint8_t media_lid, const mcc_prf_svc_t *param)
{
    DEBUG_INFO(0, "%s media_lid %d uuid %04x shdl %04x ehdl %04x", __func__, media_lid, param->uuid,
               param->svc_range.shdl, param->svc_range.ehdl);

    mcc_character_value_read(con_lid, media_lid, MCS_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP);
    mcc_character_value_read(con_lid, media_lid, MCS_CHAR_TYPE_MEDIA_STATE);
    mcc_character_value_read(con_lid, media_lid, MCS_CHAR_TYPE_TRACK_TITLE);

    uint16_t status = BT_STS_SUCCESS;
    uint8_t char_type = MCS_CHAR_TYPE_PLAYER_NAME;

    do
    {
        // If char type is reach max
        if (char_type >= MCS_CHAR_TYPE_MAX)
        {
            return;
        }
        // May return with err: not supp or not ready, do not break and continue next
        status = mcc_character_cccd_write(con_lid, media_lid, char_type, true);
        // Increase char type if this char write cccd is failed
        char_type++;
    } while (status);
}

static void pts_acc_mcc_cb_cfg_value(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                                     bool enabled, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d char_type %d enabled %d",
               __func__, con_lid, media_lid, char_type, enabled);
}

static void pts_acc_mcc_cb_char_value(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                                      const uint8_t *data, uint16_t len, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d char_type %d err_code %d",
               __func__, con_lid, media_lid, char_type, err_code);
}

static void pts_acc_mcc_cb_included_svc_found(uint8_t con_lid, uint8_t media_lid, uint16_t uuid, uint8_t transfer_lid)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d uuid %x transfer_lid %d",
               __func__, con_lid, media_lid, uuid, transfer_lid);
}

static void pts_acc_mcc_cb_svc_discovery_cmp(uint8_t con_lid, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d err_code %x", __func__, con_lid, err_code);
}

static void pts_acc_mcc_cb_mcp_ctrl_cmp(uint8_t con_lid, uint8_t media_lid, uint8_t op_code,
                                        uint16_t err_code, uint8_t ctrl_result)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d op_code %d err_code %d ctrl_result %d",
               __func__, con_lid, media_lid, op_code, err_code, ctrl_result);
}

static void pts_acc_mcc_cb_set_cfg_cmp(uint8_t con_lid, uint8_t media_lid, uint8_t char_type,
                                       uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid = %d char_type = %d err_code %d",
               __func__, con_lid, media_lid, char_type, err_code);

    uint16_t status = BT_STS_SUCCESS;
    char_type = char_type + 1;
    do
    {
        // If char type is reach max
        if (char_type >= MCS_CHAR_TYPE_MAX)
        {
            return;
        }
        // May return with err: not supp or not ready, do not break and continue next
        status = mcc_character_cccd_write(con_lid, media_lid, char_type, true);
        // Increase char type if this char write cccd is failed
        char_type++;
    } while (status);
}

static void pts_acc_mcc_cb_set_char_val_cmp(uint8_t con_lid, uint8_t media_lid,
                                            uint8_t char_type, uint16_t err_code)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d char_type %d err_code %d",
               __func__, con_lid, media_lid, char_type, err_code);
}

static void pts_acc_mcc_cb_mcp_search_cmp(uint8_t con_lid, uint8_t media_lid, uint16_t err_code,
                                          uint8_t search_result)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d err_code %d search_result %d",
               __func__, con_lid, media_lid, err_code, search_result);
}

static void pts_acc_mcc_cb_prf_status_event(uint8_t con_lid, bool is_central, gatt_prf_status_event_e event)
{
    DEBUG_INFO(0, "%s con_lid %d is_central %d event %d", __func__, con_lid, is_central, event);
}

static const mcc_evt_cb_t pts_mcc_evt_cb =
{
    .cb_bond_data = pts_acc_mcc_cb_bond_data,
    .cb_cfg_value = pts_acc_mcc_cb_cfg_value,
    .cb_char_value = pts_acc_mcc_cb_char_value,
    .cb_set_val_cmp = pts_acc_mcc_cb_set_char_val_cmp,
    .cb_discovery_cmp = pts_acc_mcc_cb_svc_discovery_cmp,
    .cb_inc_svc_found = pts_acc_mcc_cb_included_svc_found,
    .cb_mcp_search_cmp = pts_acc_mcc_cb_mcp_search_cmp,
    .cb_set_cfg_cmp = pts_acc_mcc_cb_set_cfg_cmp,
    .cb_mcp_ctrl_cmp =  pts_acc_mcc_cb_mcp_ctrl_cmp,
    .cb_prf_status_event = pts_acc_mcc_cb_prf_status_event,
};

static int pts_mcc_init(void)
{
    mcc_init_cfg_t init_cfg =
    {
        .cp_write_reliable = true,
        .discovery_only_find_char = 1, // APP_ACC_MCC_DISCOVERY_ONLY_FIND_CHAR,
        .discovery_multi_read_char = 0,
        .max_supp_mcs_inst = 1, // APP_ACC_MCC_MAX_SUPP_MCS_INST
    };

    uint16_t status  = mcc_init(&init_cfg, &pts_mcc_evt_cb);

    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif

#if (ARC_MCS_ENABLE)
static void pts_mcs_cb_bond_data_evt(uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                                     uint32_t cli_cfg_bf)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d char_type %d cli_cfg_bf %08x",
               __func__, con_lid, media_lid, char_type, cli_cfg_bf);
}

/// Callback function called when either Current Track Object ID or Next Track Object
static void pts_mcs_cb_set_object_id_req(uint8_t media_lid, uint8_t con_lid, uint8_t char_type,
                                         const mcs_object_id_t *p_obj_id)
{
    POSSIBLY_UNUSED uint16_t cfm_status = mcs_val_set_req_cfm(BT_STS_SUCCESS, media_lid, 0);

    DEBUG_INFO(0, "%s con_lid %d media_lid %d char_type %d cfm_status %d",
               __func__, con_lid, media_lid, char_type, cfm_status);
}

static int32_t pts_track_position = 0;
static uint8_t pts_media_state = 0;

#define PTS_MCP_MEDIA_PLAYER_PLAYING_SPEED      (1)// 1x
#define PTS_MCP_MEDIA_PLAYER_SEEKING_SPEED      (5 * PTS_MCP_MEDIA_PLAYER_PLAYING_SPEED)// 5x
#define PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS    (12000)// 120s

#define PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS     (200)// 2000ms per segment
#define PTS_MCP_MEDIA_SEEKING_INTERVAL_10MS     (PTS_MCP_MEDIA_PLAYER_SEEKING_SPEED * 100)// 5000ms
#define PTS_MCP_MEDIA_SEEKING_TIMEOUT_MS        (500)// 500ms

#define PTS_MCP_MEDIA_STARTING_OF_SEGMENT(pos)  ((pos / PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS) * PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS)

static const mcs_object_id_t pts_mcs_object_id[7] =
{
    {{0x00, 0x00, 0x00, 0x00, 0x01, 0x01}},
    {{0x00, 0x00, 0x00, 0x00, 0x01, 0x02}},
    {{0x00, 0x00, 0x00, 0x00, 0x01, 0x03}},
    {{0x00, 0x00, 0x00, 0x00, 0x01, 0x04}},
    {{0x00, 0x00, 0x00, 0x00, 0x01, 0x05}},
    {{0x00, 0x00, 0x00, 0x00, 0x01, 0x06}},
    {{0x00, 0x00, 0x00, 0x00, 0x01, 0x07}}
};

/// Callback function called when a Client device request a control on a Media
static void pts_mcs_cb_ctrl_req(uint8_t media_lid, uint8_t con_lid, uint8_t opcode, int32_t val)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d opcode %d val (if exists) %d",
               __func__, con_lid, media_lid, opcode, val);

    switch (opcode)
    {
        case MCS_OPCODE_PLAY:
        {
            // Confirm play
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_PLAY, pts_track_position, 0);
            pts_media_state = 1; // AOB_MEDIA_PLAYING
        }
        break;
        case MCS_OPCODE_PAUSE:
        {
            // Confirm pause
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_PAUSE, pts_track_position, 0);
            pts_media_state = 2; // AOB_MEDIA_PAUSED
        }
        break;
        case MCS_OPCODE_STOP:
        {
            // Confirm stop
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_STOP, 0, 0);
            // Update track position
            pts_track_position = 0;
            pts_media_state = 2; // AOB_MEDIA_PAUSED
        }
        break;
        case MCS_OPCODE_FAST_RW:
        {
            // Confirm seeking
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_SEEK, 0, (0 - 5));

            pts_media_state = 3; // AOB_MEDIA_SEEKING

            // Update track position
            pts_track_position -= PTS_MCP_MEDIA_SEEKING_INTERVAL_10MS;

            if (pts_track_position < 0)
            {
                pts_track_position = PTS_MCP_MEDIA_STARTING_OF_SEGMENT(0);
            }
        }
        break;
        case MCS_OPCODE_FAST_FW:
        {
            // Confirm seeking
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_SEEK, 0, 5);

            pts_media_state = 3; // AOB_MEDIA_SEEKING

            // Update track position
            pts_track_position += PTS_MCP_MEDIA_SEEKING_INTERVAL_10MS;

            if (pts_track_position > PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS)
            {
                pts_track_position = PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS;
            }
        }
        break;
        case MCS_OPCODE_MOVE_RELATIVE:
        {
            if (pts_track_position + val >= PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS)
            {
                pts_track_position = PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS;
            }
            else if (pts_track_position + val <= PTS_MCP_MEDIA_STARTING_OF_SEGMENT(0))
            {
                pts_track_position =  PTS_MCP_MEDIA_STARTING_OF_SEGMENT(0);
            }
            else
            {
                pts_track_position += val;
            }
            // Confirm move relative
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_NO_ACTION, pts_track_position, 0);
        }
        break;
        case MCS_OPCODE_GOTO_SEG:
        {
            int32_t track_pos = 0;

            if (val != 0)
            {
                track_pos = val < 0 ?
                            PTS_MCP_MEDIA_STARTING_OF_SEGMENT(PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS - PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS) +
                            (val + 1) * PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS
                            : PTS_MCP_MEDIA_STARTING_OF_SEGMENT(0) +
                            (val - 1) * PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS;

                if (track_pos < 0)
                {
                    track_pos = 0;
                }
                else if (track_pos > PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS)
                {
                    track_pos = PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS;
                }

                pts_track_position = track_pos;
            }
            else
            {
                track_pos = pts_track_position;
            }
            // Confirm Segement
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_NO_ACTION, track_pos, 0);
        }
        break;
        case MCS_OPCODE_PREV_SEG:
        {
            if (pts_track_position - PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS <= 0)
            {
                // Starting of first segment
                pts_track_position =  PTS_MCP_MEDIA_STARTING_OF_SEGMENT(0);
            }
            else
            {
                // Starting of previous segment
                pts_track_position = PTS_MCP_MEDIA_STARTING_OF_SEGMENT(pts_track_position)
                                     - PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS;
            }
            // Confirm Segement
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_NO_ACTION, pts_track_position, 0);
        }
        break;
        case MCS_OPCODE_NEXT_SEG:
        {
            if (pts_track_position + PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS >= PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS)
            {
                // Ending of last segment
                pts_track_position = PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS;
            }
            else
            {
                // Starting of next segment
                pts_track_position = PTS_MCP_MEDIA_STARTING_OF_SEGMENT(pts_track_position)
                                     + PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS;
            }
            // Confirm Segement
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_NO_ACTION, pts_track_position, 0);
        }
        break;
        case MCS_OPCODE_FIRST_SEG:
        {
            // Starting of first segment
            pts_track_position =  PTS_MCP_MEDIA_STARTING_OF_SEGMENT(0);
            // Confirm seeking
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_NO_ACTION, PTS_MCP_MEDIA_STARTING_OF_SEGMENT(pts_track_position), 0);
        }
        break;
        case MCS_OPCODE_LAST_SEG:
        {
            // Starting of last segment
            pts_track_position = PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS - PTS_MCP_MEDIA_PLAYBACK_SEGMENT_10MS;
            // Confirm seeking
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_NO_ACTION, PTS_MCP_MEDIA_STARTING_OF_SEGMENT(pts_track_position), 0);
        }
        break;
        case MCS_OPCODE_PREV_TRACK:
        case MCS_OPCODE_NEXT_TRACK:
        case MCS_OPCODE_FIRST_TRACK:
        case MCS_OPCODE_LAST_TRACK:
        case MCS_OPCODE_GOTO_TRACK:
        case MCS_OPCODE_PREV_GROUP:
        case MCS_OPCODE_NEXT_GROUP:
        case MCS_OPCODE_FIRST_GROUP:
        case MCS_OPCODE_LAST_GROUP:
        case MCS_OPCODE_GOTO_GROUP:
        {
            pts_track_position = PTS_MCP_MEDIA_STARTING_OF_SEGMENT(0);
            // Confirm change track
            mcs_control_req_cfm(BT_STS_SUCCESS, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS,
                                MCS_ACTION_CHANGE_TRACK, 0, 0);
            // Check value
            if (((opcode == MCS_OPCODE_GOTO_TRACK) || (opcode == MCS_OPCODE_GOTO_GROUP)) && val == 0)
            {
                LOG_D("Reset Track Position to zero but do not change track");
            }
            else
            {
                // Change track info
                uint8_t *title = (uint8_t *)"TEST_TITLE_NAME";
                uint8_t title_len = sizeof("TEST_TITLE_NAME");
                mcs_track_change_update(media_lid, PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS,
                                        &pts_mcs_object_id[1],
                                        &pts_mcs_object_id[2],
                                        &pts_mcs_object_id[3],
                                        &pts_mcs_object_id[4],
                                        &pts_mcs_object_id[5],
                                        title_len, title);
            }
            // Check continue to play
            if (pts_media_state == 1)
            {
                mcs_media_action(media_lid, MCS_ACTION_PLAY, pts_track_position, PTS_MCP_MEDIA_PLAYER_SEEKING_SPEED);
            }
        }
        break;
        default:
        {
            // Confirm invalid
            mcs_control_req_cfm(BT_STS_FAILED, media_lid, MCS_MEDIA_CP_RESULT_SUCCESS, MCS_ACTION_NO_ACTION, 0, 0);
        }
        break;
    }
}

/// Callback function called when a Search request has been received from Client device
static void pts_mcs_cb_search_req(uint8_t media_lid, uint8_t con_lid, uint8_t param_len,
                                  const uint8_t *p_param)
{
    POSSIBLY_UNUSED uint16_t cfm_status = mcs_search_req_cfm(BT_STS_SUCCESS, media_lid, (mcs_object_id_t *)p_param);

    DEBUG_INFO(0, "%s con_lid %d media_lid %d cfm_status %d", __func__, con_lid, media_lid, cfm_status);
}

/// Callback function called when a Client device request to set value for either
static void pts_mcs_cb_set_req(uint8_t media_lid, uint8_t con_lid, uint8_t char_type, uint32_t val)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d char_type %d set_val %d",
               __func__, con_lid, media_lid, char_type, val);

    if (char_type == MCS_CHAR_TYPE_TRACK_POSITION)
    {
        int32_t track_pos = val;

        track_pos = track_pos > 0 ? pts_track_position + track_pos :
                    PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS + track_pos;

        if (track_pos > PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS)
        {
            track_pos = PTS_MCP_MEDIA_DEFAULT_TRACK_DUR_10MS;
        }
        else if (track_pos < 0)
        {
            track_pos = 0;
        }

        pts_track_position = track_pos;

        val = track_pos;
    }
    uint16_t status = mcs_val_set_req_cfm(BT_STS_SUCCESS, media_lid, val);
    DEBUG_INFO(0, "%s status %d media_state %d track_pos %d", __func__, status, pts_media_state, val);
}

/// Callback function called when a Client device request to set value for either
static void pts_mcs_cb_get_req(uint8_t media_lid, uint8_t con_lid, uint8_t char_type, uint16_t offset)
{
    DEBUG_INFO(0, "%s con_lid %d media_lid %d char_type %d offset %d",
               __func__, con_lid, media_lid, char_type, offset);

    uint16_t val_len = 0;
    const char *p_val_buf = NULL;

    if (MCS_CHAR_TYPE_PLAYER_NAME == char_type)
    {
        val_len = sizeof("MCS_PLAYER");
        p_val_buf = "MCS_PLAYER";
    }
    else if (MCS_CHAR_TYPE_PLAYER_ICON_URL == char_type)
    {
        val_len = sizeof("www.bluetooth.com");
        p_val_buf = "www.bluetooth.com";
    }
    else if (MCS_CHAR_TYPE_TRACK_TITLE == char_type)
    {
        val_len = sizeof("TEST_TITLE_NAME");
        p_val_buf = "TEST_TITLE_NAME";
    }
    else if (MCS_CHAR_TYPE_TRACK_POSITION == char_type)
    {
        val_len = sizeof(int32_t);
        p_val_buf = (char *)&pts_track_position;
    }
    else
    {
        return;
    }

    uint16_t status = mcs_val_get_req_cfm(BT_STS_SUCCESS, con_lid, media_lid,
                                          (uint8_t *)(p_val_buf + offset), (val_len - offset));
    if (status != 0)
    {
        DEBUG_INFO(0, "%s mcs_val_get_req_cfm failed %d", __func__, status);
    }
}

/// Callback function called to inform upper layer that a media action is complete
static void pts_mcs_cb_media_action_cmp(uint8_t media_lid, uint8_t action, uint16_t status)
{
    DEBUG_INFO(0, "%s media_lid %d action %d status %d", __func__, media_lid, action, status);
}

static const mcs_evt_cb_t pts_mcs_evt_cb =
{
    .cb_bond_data = pts_mcs_cb_bond_data_evt,
    .cb_control_req = pts_mcs_cb_ctrl_req,
    .cb_search_req = pts_mcs_cb_search_req,
    .cb_set_object_id_req = pts_mcs_cb_set_object_id_req,
    .cb_set_req = pts_mcs_cb_set_req,
    .cb_get_req = pts_mcs_cb_get_req,
    .cb_action_cmp = pts_mcs_cb_media_action_cmp,
};

static int pts_mcs_init(void)
{
    mcs_inst_cfg_t gmcs_inst_cfg =
    {
        .pref_mtu = GAF_PREFERRED_MTU,
        .ccid = 2, // APP_GAF_ACC_GMCS_CCID
        .opcodes_supp_bf = MCS_MEDIA_CP_OPCODES_SUPP_MASK,
        .playing_order_supp_bf = MCS_PLAY_ORDER_SUPP_MASK,
        /// TODO: get from app_acc ots
        .transfer_lid = 0,
    };

    mcs_init_cfg_t mcs_init_cfg =
    {
        .nb_mcs_inst_supp = 1, // APP_ACC_DFT_MCS_NUM
        .p_gmcs_inst_cfg = &gmcs_inst_cfg,
    };

    uint16_t status = mcs_init(&mcs_init_cfg, &pts_mcs_evt_cb);

    // Add tbs instant
    if (status == BT_STS_SUCCESS)
    {
        gmcs_inst_cfg.ccid = 3; // APP_GAF_ACC_MCS_CCID

        status = mcs_add_mcs_instant(&gmcs_inst_cfg, NULL);
    }

    DEBUG_INFO(0, "%s status %d", __func__, status);

    return status;
}
#endif // ARC_MCS_ENABLE

void pts_mcp_service_init(void)
{
#if (ACC_MCC_ENABLE)
    pts_mcc_init();
#endif // ACC_MCC_ENABLE

#if (ARC_MCS_ENABLE)
    pts_mcs_init();
#endif // ARC_MCS_ENABLE
}

POSSIBLY_UNUSED static void pts_str_to_hex(const char *pSrc, uint8_t *pDst, int len)
{
    uint8_t shift_H = 0;
    uint8_t shift_L = 0;
    memset(&pDst[0], 0, len);

    for (uint8_t i = 0; i < len; i++)
    {
        if (pSrc[i * 2] <= '9')
        {
            shift_H = 0 - '0';
        }
        else if (pSrc[i * 2] <= 'F')
        {
            shift_H = 0 - 'A' + 0x0A;
        }
        else
        {
            shift_H = 0 - 'a' + 0x0A;
        }

        if (pSrc[i * 2 + 1] <= '9')
        {
            shift_L = 0 - '0';
        }
        else if (pSrc[i * 2 + 1] <= 'F')
        {
            shift_L = 0 - 'A' + 0x0A;
        }
        else
        {
            shift_L = 0 - 'a' + 0x0A;
        }

        pDst[i] = (((pSrc[i * 2 ] + shift_H) << 4) & 0xF0) + ((pSrc[i * 2 + 1] + shift_L) & 0xF);
    }
}

#if (ACC_MCC_ENABLE)
static void pts_mcc_service_discovery_fulls(const char *param, uint32_t param_len)
{
    uint8_t param_hex[1] = {0}; // con_lid
    pts_str_to_hex(param, param_hex, sizeof(param_hex));
    mcc_service_discovery_full(param_hex[0]);
}

static void pts_mcp_mcc_control(const char *param, uint32_t param_len)
{
    uint8_t param_hex[6] = {0};
    /*
     * param_hex[0] media_lid
     * param_hex[1] opcode AOB_MGR_MC_OPCODE_E
     * param_hex[2,5] val
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint32_t param_val;
    memcpy(&param_val, &param_hex[2], sizeof(uint32_t));

    uint16_t status = mcc_mcp_control(0, param_hex[0], param_hex[1], param_val);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}

static void pts_mcp_mcc_set_val(const char *param, uint32_t param_len)
{
    uint8_t param_hex[6] = {0};
    /*
     * param_hex[0] media_lid
     * param_hex[1] char_type
     * param_hex[2,5] val
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = mcc_character_val_write(0, param_hex[0], param_hex[1], &param_hex[2], 4);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}

static void pts_mcp_mcc_set_obj_id(const char *param, uint32_t param_len)
{
    uint8_t param_hex[8] = {0};
    /*
     * param_hex[0] media_lid
     * param_hex[1] char_type
     * param_hex[2,5] val
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = mcc_character_val_write(0, param_hex[0], param_hex[1], &param_hex[2], sizeof(mcs_object_id_t));
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}

static void pts_mcp_mcc_search_item(const char *param, uint32_t param_len)
{
    uint8_t param_hex[20] = {0};
    /*
     * param_hex[0] media_lid
     * param_hex[1] serach_op_len
     * param_hex[2...] p_search_op
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = mcc_mcp_search_items(0, param_hex[0], (mcc_mcp_search_op_t *)&param_hex[2], param_hex[1]);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}
#endif

#if (ARC_MCS_ENABLE)
static void pts_mcp_mcs_set_player_name(const char *param, uint32_t param_len)
{
    uint8_t param_hex[50] = {0};
    /*
     * param_hex[0] media_lid
     * param_hex[1] name_len
     * param_hex[2...] name
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = mcs_set_character_val(param_hex[0], MCS_CHAR_TYPE_PLAYER_NAME, &param_hex[2], param_hex[1]);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}
static void pts_mcp_mcs_set_curr_track_info(const char *param, uint32_t param_len)
{
    uint8_t param_hex[50] = {0};
    /*
     * param_hex[0] media_lid
     * param_hex[1] title_len
     * param_hex[2...] title
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    uint16_t status = mcs_track_change_update(param_hex[0], 12000,
                                              &pts_mcs_object_id[1],
                                              &pts_mcs_object_id[2],
                                              &pts_mcs_object_id[3],
                                              &pts_mcs_object_id[4],
                                              &pts_mcs_object_id[5],
                                              param_hex[1], &param_hex[2]);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}

static void pts_mcp_mcs_media_action(const char *param, uint32_t param_len)
{
    uint8_t param_hex[8] = {0};
    /*
     * param_hex[0] media_lid
     * param_hex[1] action
     * param_hex[2,5] track_pos
     * param_hex[6] seeking_speed
     */
    pts_str_to_hex(param, param_hex, sizeof(param_hex));

    memcpy(&pts_track_position, &param_hex[2], sizeof(int32_t));

    uint16_t status = mcs_media_action(param_hex[0], param_hex[1], pts_track_position, *(int8_t *)&param_hex[6]);
    if (status != 0)
    {
        DEBUG_INFO(0, "%s status %d", __func__, status);
    }
}
#endif

static const app_bt_host_cmd_table_t g_mcp_pts_cmd_table[] =
{
#if (ACC_MCC_ENABLE)
    {"mcc_service_disc",            pts_mcc_service_discovery_fulls},
    {"mcp_mcc_control",             pts_mcp_mcc_control},
    {"mcp_mcc_set_val",             pts_mcp_mcc_set_val},
    {"mcp_mcc_set_obj_id",          pts_mcp_mcc_set_obj_id},
    {"mcp_mcc_search",              pts_mcp_mcc_search_item},
#endif // ACC_MCC_ENABLE

#if (ARC_MCS_ENABLE)
    {"mcp_set_player_name",         pts_mcp_mcs_set_player_name},
    {"mcp_set_track_info",          pts_mcp_mcs_set_curr_track_info},
    {"mcp_media_action",            pts_mcp_mcs_media_action},
#endif // ARC_MCS_ENABLE
};

#endif /* BQB_PROFILE_TEST */

void app_pts_ble_mcp_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_mcp_pts_cmd_table) / sizeof(g_mcp_pts_cmd_table[0]),
        g_mcp_pts_cmd_table);
#endif
}
