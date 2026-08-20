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
#include "bthost_logger.h"

#ifdef BT_AVRCP_SUPPORT
#include <stdio.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "bluetooth_bt_api.h"
#include "bluetooth.h"
#include "cobuf.h"
#include "co_timer.h"

#include "nvrecord_bt.h"
#include "nvrecord_env.h"
#include "nvrecord_dev.h"
#include "app_a2dp.h"

#include "avrcp_api.h"
#include "btapp.h"
#include "app_bt.h"

#if defined(IBRT)
#include "bts_tws_channel.h"
#include "bts_bt_conn.h"
#include "bts_ibrt_conn.h"
#include "app_tws_profile_sync.h"
#endif

#include "audio_policy.h"
#include "hal_codec.h"
#include "audio_player_adapter.h"
#include "app_bt_stream.h"
#include "app_audio_active_device_manager.h"
#include "system_utils.h"

#include "bts_bt_api.h"

typedef enum
{
    AVRCP_ACTION_RECV_ABS_VOL,
    AVRCP_ACTION_SEND_ABS_VOL,
} avrcp_action_type_e;

typedef struct
{
    avrcp_action_type_e type;
    // Parameters structure determined by different actions
    union
    {
        // params for RECV_ABS_VOL action
        struct
        {
            uint8_t volume;
        } recv_abs_vol;
        // params for SEND_ABS_VOL action
        struct
        {
            uint8_t volume;
        } send_abs_vol;
    } params;
} avrcp_action_t;

typedef struct
{
    // RECV_ABS_VOL context
    struct
    {
        uint8_t target_vol;
        uint8_t current_vol;
        uint8_t timer;
    } recv_abs_vol;
    // SEND_ABS_VOL context
    struct
    {
        uint8_t last_sent_vol;
        uint8_t pending_vol;
        uint8_t timer;
    } send_abs_vol;
} avrcp_action_context_t;

static avrcp_action_context_t action_ctx[BT_DEVICE_NUM];
static bool avrcp_browsing_flag = false;
static bool avrcp_obex_flag = false;

void app_avrcp_reset_browsing_flag(void)
{
    avrcp_browsing_flag = false;
    avrcp_obex_flag = false;
}

static void app_avrcp_recv_abs_vol_timer_cb(void *param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    avrcp_action_context_t *ctx = NULL;

    if (curr_device == NULL)
    {
        DEBUG_ERROR(0, "%s invalid parameters", __func__);
        return;
    }

    ctx = &action_ctx[curr_device->device_id];
    ctx->recv_abs_vol.current_vol = a2dp_abs_volume_get(curr_device->device_id);
    DEBUG_INFO(0, "(d%d)%s %d %d", curr_device->device_id, __func__,
        ctx->recv_abs_vol.current_vol, ctx->recv_abs_vol.target_vol);

    if (ctx->recv_abs_vol.current_vol == ctx->recv_abs_vol.target_vol)
    {
        if (ctx->recv_abs_vol.timer)
        {
            co_timer_del(&(ctx->recv_abs_vol.timer));
            ctx->recv_abs_vol.timer = 0;
        }
        return;
    }

#ifdef VOLUME_STEP_ADJUST
    int current = ctx->recv_abs_vol.current_vol;
    int target = ctx->recv_abs_vol.target_vol;
    int step = (target > current) ? 10 : -10;

    if ((step > 0 && current + step >= target) ||
        (step < 0 && current + step <= target))
    {
        current = target;
    }
    else
    {
        current += step;
    }

    ctx->recv_abs_vol.current_vol = (uint8_t)current;
#else
    ctx->recv_abs_vol.current_vol = ctx->recv_abs_vol.target_vol;
#endif

    a2dp_volume_set(curr_device->device_id, ctx->recv_abs_vol.current_vol);

    if (ctx->recv_abs_vol.timer)
    {
        co_timer_start(&(ctx->recv_abs_vol.timer));
    }
}

static void app_avrcp_send_abs_vol_timer_cb(void *param)
{
    avrcp_action_context_t *ctx = NULL;
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;

    if (curr_device == NULL)
    {
        DEBUG_ERROR(0, "%s invalid parameters", __func__);
        return;
    }

    ctx = &action_ctx[curr_device->device_id];
    DEBUG_INFO(0, "(d%d)%s %d %d", curr_device->device_id, __func__,
        ctx->send_abs_vol.last_sent_vol, ctx->send_abs_vol.pending_vol);

    if (ctx->send_abs_vol.last_sent_vol == ctx->send_abs_vol.pending_vol)
    {
        if (ctx->send_abs_vol.timer)
        {
            co_timer_del(&(ctx->send_abs_vol.timer));
            ctx->send_abs_vol.timer = 0;
        }
        return;
    }

    btif_avrcp_ct_set_absolute_volume(curr_device->avrcp_channel, ctx->send_abs_vol.pending_vol);
    ctx->send_abs_vol.last_sent_vol = ctx->send_abs_vol.pending_vol;

    if (ctx->send_abs_vol.timer)
    {
        co_timer_start(&(ctx->send_abs_vol.timer));
    }
}

static void app_avrcp_handle_action(uint8_t device_id, const avrcp_action_t *action)
{
    avrcp_action_context_t *ctx = NULL;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (!curr_device || !action)
    {
        DEBUG_ERROR(0, "(d%d)%s invalid parameters", device_id, __func__);
        return;
    }

    DEBUG_INFO(0, "(d%d)%s type %d", device_id, __func__, action->type);
    ctx = &action_ctx[device_id];

    switch (action->type)
    {
        case AVRCP_ACTION_RECV_ABS_VOL:
        {
            ctx->recv_abs_vol.target_vol = action->params.recv_abs_vol.volume;

            if (ctx->recv_abs_vol.timer && co_timer_is_running(&(ctx->recv_abs_vol.timer)))
            {
                // Wait timeout set voluem
            }
            else
            {
                if (!ctx->recv_abs_vol.timer)
                {
                    co_timer_new(&(ctx->recv_abs_vol.timer), 200,
                        app_avrcp_recv_abs_vol_timer_cb, (void *)curr_device, 1);

                    if (!ctx->recv_abs_vol.timer)
                    {
                        DEBUG_ERROR(0, "(d%d) set_abs_vol_timer create fail!", device_id);
                    }
                }

                // Set volume directly
                app_avrcp_recv_abs_vol_timer_cb((void *)curr_device);
            }
        } break;
        case AVRCP_ACTION_SEND_ABS_VOL:
        {
            ctx->send_abs_vol.pending_vol = action->params.send_abs_vol.volume;

            /**
             * @brief If the volume difference is too large, it needs to be sent
             * immediately to achieve a smooth effect.
             */
            if (ABS(ctx->send_abs_vol.pending_vol - ctx->send_abs_vol.last_sent_vol) >= 20)
            {
                if (ctx->send_abs_vol.timer)
                {
                    co_timer_stop(&(ctx->send_abs_vol.timer));
                }

                app_avrcp_send_abs_vol_timer_cb(curr_device);
            }
            else
            {
                if (ctx->send_abs_vol.timer && co_timer_is_running(&(ctx->send_abs_vol.timer)))
                {
                    // Wait timeout send voluem
                }
                else
                {
                    if (!ctx->send_abs_vol.timer)
                    {
                        co_timer_new(&(ctx->send_abs_vol.timer), 400,
                            app_avrcp_send_abs_vol_timer_cb, (void *)curr_device, 1);

                        if (!ctx->send_abs_vol.timer)
                        {
                            DEBUG_ERROR(0, "(d%d) set_abs_vol_timer create fail!", device_id);
                        }
                    }

                    // Send volume directly, restrat timer in timer function callback
                    app_avrcp_send_abs_vol_timer_cb(curr_device);
                }
            }
        } break;
        default:
        {
            DEBUG_ERROR(0, "Invalid opcode %d", action->type);
        } break;
    }
}

static void app_AVRCP_sendCustomCmdRsp(uint8_t device_id, btif_avrcp_channel_t *chnl, uint8_t isAccept, uint8_t transId)
{
    btif_avrcp_tg_accept_custom_cmd(chnl, isAccept, transId);
}

static void app_AVRCP_CustomCmd_Received(uint8_t* ptrData, uint32_t len)
{
    DEBUG_VERBOSE(1,"AVRCP Custom Command Received %d bytes data:", len);
    DUMP8_D(ptrData, len);
}

static media_info_report_t media_info_report_cb = NULL;
void app_avrcp_reg_media_info_report_callback(media_info_report_t cb)
{
    media_info_report_cb = cb;
}

static media_play_pos_report_t media_play_pos_report_cb = NULL;
void app_avrcp_reg_media_play_pos_callback(media_play_pos_report_t cb)
{
    media_play_pos_report_cb = cb;
}

#ifdef AVRCP_TRACK_CHANGED
static void avrcp_media_play_pos_report(const bt_bdaddr_t *addr, uint32_t position)
{
    if (media_play_pos_report_cb) {
        media_play_pos_report_cb(addr, position);
    }
}

static void avrcp_media_info_report(const bt_bdaddr_t *addr, const avrcp_adv_rsp_parms_t *mediaPkt)
{
    if (media_info_report_cb) {
        media_info_report_cb(addr, mediaPkt);
    }
}
#endif

bool is_bd_addr_valid(bt_bdaddr_t * addr)
{
    uint8_t addr_empty[6];
    memset(addr_empty, 0, sizeof(addr_empty));
    if (memcmp(addr,addr_empty,6)){
        return TRUE;
    }else{
        return FALSE;
   }
}

#ifndef IBRT
static void app_avrcp_reconnect_timeout_timer_handler(struct BT_DEVICE_T *curr_device)
{
    uint8_t state;

    state = btif_get_avrcp_state(curr_device->avrcp_channel);
    DEBUG_VERBOSE(4,"(d%x) %s a2dp state %d avrcp state %d", curr_device->device_id,
            __func__, curr_device->a2dp_conn_flag, state);
    if ((!app_is_disconnecting_all_bt_connections()) && curr_device->a2dp_conn_flag &&
        (state != BTIF_AVRCP_STATE_CONNECTED))
    {
        btif_remote_device_t *rdev = NULL;
        rdev = btif_a2dp_get_remote_device(curr_device->a2dp_connected_stream);
        if (curr_device->a2dp_connected_stream && rdev)
        {
            bt_bdaddr_t *bd_addr = btif_me_get_remote_device_bdaddr(rdev);
            if (is_bd_addr_valid(bd_addr)) {
                 bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
                if (bt_host_cfg->mark_some_code_for_fuzz_test)
                {
                    return;
                }
                app_bt_reconnect_avrcp_profile(bd_addr);
            } else {
                DEBUG_VERBOSE(1,"%s bd_addr is empty ",__func__);
            }
        }
    }
}

static void app_avrcp_reconnect_timeout_timer_callback(void *param)
{
    app_bt_start_custom_function_in_bt_thread((uint32_t)param ,0,
        (uint32_t)app_avrcp_reconnect_timeout_timer_handler);
}
#endif

#define MAX_AVRCP_CONNECT_TRY_TIME 3

extern void app_bt_audio_avrcp_status_quick_switch_filter_timer_callback(void const *param);
extern void app_bt_audio_avrcp_play_status_wait_timer_callback(void const *param);

static void app_avrcp_quick_switch_timer_callback(void *param)
{
    app_bt_audio_avrcp_status_quick_switch_filter_timer_callback(param);
}

static void app_avrcp_play_status_wait_timer_callback(void *param)
{
    app_bt_audio_avrcp_play_status_wait_timer_callback(param);
}

void app_avrcp_get_capabilities_start(int device_id)
{
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    DEBUG_VERBOSE(0,"::AVRCP_GET_CAPABILITY\n");

    btif_avrcp_ct_get_capabilities(curr_device->avrcp_channel, BTIF_AVRCP_CAPABILITY_EVENTS_SUPPORTED);
}

void avrcp_get_current_media_status(int device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if(curr_device->avrcp_conn_flag == 0)
        return;

    btif_avrcp_ct_get_play_status(curr_device->avrcp_channel);
}

const char* avrcp_get_track_element_name(uint32_t element_id)
{
    switch (element_id)
    {
        case BTIF_AVRCP_MEDIA_ATTR_TITLE: return "TITLE";
        case BTIF_AVRCP_MEDIA_ATTR_ARTIST: return "ARTIST";
        case BTIF_AVRCP_MEDIA_ATTR_ALBUM: return "ALBUM";
        case BTIF_AVRCP_MEDIA_ATTR_TRACK: return "TRACK";
        case BTIF_AVRCP_MEDIA_ATTR_NUM_TRACKS: return "NUM_TRACKS";
        case BTIF_AVRCP_MEDIA_ATTR_GENRE: return "GENRE";
        case BTIF_AVRCP_MEDIA_ATTR_DURATION: return "DURATION";
        case BTIF_AVRCP_MEDIA_ATTR_COVER_ART: return "Cover Art";
        default: break;
    }
    return "N/A";
}

static void avrcp_event_cmd(uint8_t device_id, btif_avrcp_channel_t *channel,
                                    const avrcp_callback_parms_t * parms)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    avctp_cmd_frame_t *cmd_frame;

    cmd_frame = btif_get_avrcp_cmd_frame(parms);

    if (cmd_frame == NULL)
    {
        DEBUG_VERBOSE(0, "avrcp cmd frame wrong");
        return;
    }

    DEBUG_INFO(8,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_COMMAND role%d"
            " ctype%02x subtp%02x subid%02x op%02x len%d more%d",
            device_id,
            btif_get_avrcp_channel_role(channel),
            cmd_frame->ctype,
            cmd_frame->subunitType,
            cmd_frame->subunitId,
            cmd_frame->opcode,
            cmd_frame->operandLen,
            cmd_frame->more);

    switch(cmd_frame->ctype) {
    case BTIF_AVRCP_CTYPE_STATUS:
        {
            uint32_t company_id = *(cmd_frame->operands+2)
                + ((uint32_t)(*(cmd_frame->operands+1))<<8)
                + ((uint32_t)(*(cmd_frame->operands))<<16);

            if(company_id == 0x001958)  //bt sig
            {
                avrcp_operation_t op = *(cmd_frame->operands+3);
                POSSIBLY_UNUSED uint8_t oplen =  *(cmd_frame->operands+6)+ ((uint32_t)(*(cmd_frame->operands+5))<<8);
                switch(op)
                {
                case BTIF_AVRCP_OP_GET_CAPABILITIES:
                    {
                        uint8_t event = *(cmd_frame->operands+7);
                        if(event==BTIF_AVRCP_CAPABILITY_COMPANY_ID)
                        {
                            DEBUG_INFO(1,"(d%x) ::avrcp_callback_CT receive "
                                    "get_capabilities support compay id",
                                    device_id);
                            btif_avrcp_tg_send_capability_company_id_rsp(channel, cmd_frame->transId);
                        }
                        else if(event == BTIF_AVRCP_CAPABILITY_EVENTS_SUPPORTED)
                        {
                            DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT receive get_capabilities"
                                    " support event transId:%d",
                                    device_id, cmd_frame->transId);
#ifdef __AVRCP_EVENT_COMMAND_VOLUME_SKIP__
                            btif_set_avrcp_adv_rem_event_mask(channel, 0);
#else
                            btif_set_avrcp_adv_rem_event_mask(channel,
                                BTIF_AVRCP_ENABLE_BATT_STATUS_CHANGED|BTIF_AVRCP_ENABLE_VOLUME_CHANGED);
#endif
                            btif_avrcp_tg_send_capability_rsp(channel, BTIF_AVRCP_CAPABILITY_EVENTS_SUPPORTED,
                                    btif_get_avrcp_adv_rem_event_mask(channel), cmd_frame->transId);
                        }
                        else
                        {
                            DEBUG_WARNING(1,"(d%x) ::avrcp_callback_CT receive get_capabilities error event value %d", device_id, op);
                            btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, cmd_frame->transId, BTIF_AVRCP_OP_GET_CAPABILITIES, BTIF_AVRCP_ERR_INVALID_PARM);
                        }
                    }
                    break;
                default:
                    {
                        DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT receive "
                                "AVRCP_EVENT_COMMAND unhandled op=%x,oplen=%x",
                                device_id, op,oplen);
                    }
                    break;
                }

            }
            else
            {
                DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT receive AVRCP_EVENT_COMMAND"
                        " unknown company_id=%x",
                        device_id, company_id);
            }
        }
        break;
    case BTIF_AVCTP_CTYPE_CONTROL:
        {
            if (cmd_frame->operands[3] == BTIF_AVRCP_OP_SET_ABSOLUTE_VOLUME){
                uint8_t volume = 0;
                volume = cmd_frame->operands[7] & 0x7f;
                DEBUG_INFO(4,"(d%x) ::avrcp_callback_CT receive CONTROL"
                        " set_absolute_volume %d %d%% transId:%d",
                        device_id, volume, ((int)volume)*100/128, cmd_frame->transId);

                if((cmd_frame->operandLen != 8))//it works for BQB
                {
                    DEBUG_INFO(1,"(d%x) ::avrcp_callback_CT reject invalid volume", device_id);
                    btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, cmd_frame->transId,
                        BTIF_AVRCP_OP_SET_ABSOLUTE_VOLUME,
                        BTIF_AVRCP_ERR_INVALID_PARM);
                    break;
                }
                if(cmd_frame->operands[5] != 0x00 || cmd_frame->operands[6] != 0x01)//it also works for BQB
                {
                    DEBUG_INFO(1,"(d%x) ::avrcp_callback_CT reject error length", device_id);
                    btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, cmd_frame->transId,
                        BTIF_AVRCP_OP_SET_ABSOLUTE_VOLUME,
                        BTIF_AVRCP_ERR_PARM_CONTENT_ERR);
                    break;
                }
#ifdef IBRT
                if (bts_ibrt_conn_is_ibrt_connected(&curr_device->remote) &&
                    (!bts_ibrt_conn_is_profile_exchanged(&curr_device->remote) || app_ibrt_sync_a2dp_status_onprocess(&curr_device->remote)))
                {
                    a2dp_volume_set(device_id, volume);
                }
                else
#endif
                {
                    avrcp_action_t action;
                    action.type = AVRCP_ACTION_RECV_ABS_VOL;
                    action.params.recv_abs_vol.volume = volume;
                    app_avrcp_handle_action(device_id, &action);
                }

                btif_avrcp_tg_send_absolute_volume_rsp(channel, cmd_frame->operands[7], cmd_frame->transId);
            } else if (BTIF_AVRCP_OP_CUSTOM_CMD == cmd_frame->operands[3]) {
                DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT receive CONTROL CUSTOM_CMD transId:%d",
                                                device_id, cmd_frame->transId);
                app_AVRCP_CustomCmd_Received(&cmd_frame->operands[7], cmd_frame->operandLen - 7);
                app_AVRCP_sendCustomCmdRsp(device_id, channel, true,cmd_frame->transId);
            }
        }
        break;
    case BTIF_AVCTP_CTYPE_NOTIFY:
        {
            POSSIBLY_UNUSED bt_status_t status;
            if (cmd_frame->operands[7] == BTIF_AVRCP_EID_VOLUME_CHANGED){
                DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT receive REGISTER "
                        "volume_changed_status NOTIFY transId:%d",
                         device_id, cmd_frame->transId);
                curr_device->volume_report = BTIF_AVCTP_RESPONSE_INTERIM;
                status = btif_avrcp_tg_send_volume_change_interim_rsp(channel, curr_device->a2dp_current_abs_volume);
            }
            else if (cmd_frame->operands[7] == BTIF_AVRCP_EID_BATT_STATUS_CHANGED)
            {
                DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT receive REGISTER "
                        "battery_changed_status NOTIFY transId:%d",
                         device_id, cmd_frame->transId);
                status = btif_avrcp_tg_send_battery_change_interim_rsp(channel, 0x00, cmd_frame->transId);
            }
            else if(cmd_frame->operands[7] == 0xff)//it works for BQB
            {
                status = btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, cmd_frame->transId, BTIF_AVRCP_OP_REGISTER_NOTIFY, BTIF_AVRCP_ERR_INVALID_PARM);
                DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT receive invalid op=0xff tran id:%d status:%d",
                                        device_id, cmd_frame->transId, status);
            }
        }
        break;
    default:
        break;
    }
}

static void avrcp_event_adv_rsp(uint8_t device_id, btif_avrcp_channel_t *channel,
                                    const avrcp_callback_parms_t * parms)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    POSSIBLY_UNUSED avrcp_role_t role;
    btif_avrcp_operation_t op;
    bt_status_t state;
    avrcp_adv_rsp_parms_t * adv_rsp;

    role = btif_get_avrcp_channel_role(channel);
    op = btif_get_avrcp_cb_channel_advOp(parms);
    state = btif_get_avrcp_cb_channel_state(parms);

    DEBUG_INFO(4,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_ADV_RESPONSE role=%d op=%02x status=%d",
            device_id, role, op, state);

    if (state != BT_STS_SUCCESS)
        return;

    if(op == BTIF_AVRCP_OP_GET_CAPABILITIES)
    {
        avrcp_event_mask_t mask;

        adv_rsp = btif_get_avrcp_adv_rsp(parms);
        RUNTIME_ASSERT(adv_rsp != NULL, "avrdp adv rsp wrong");
        DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT get_capabilities_rsp eventmask=%x",
                                device_id, adv_rsp->capability.info.eventMask);

        btif_set_avrcp_adv_rem_event_mask(channel, adv_rsp->capability.info.eventMask);
        mask = btif_get_avrcp_adv_rem_event_mask(channel);
        if(mask & BTIF_AVRCP_ENABLE_PLAY_STATUS_CHANGED)
        {
            DEBUG_INFO(1,"(d%x) ::avrcp_callback_CT get_capabilities_rsp support"
                    " PLAY_STATUS_CHANGED", device_id);
            btif_avrcp_ct_register_media_status_notification(channel, 0);
            curr_device->avrcp_remote_support_playback_status_change_event = true;
        }
        if(mask & BTIF_AVRCP_ENABLE_PLAY_POS_CHANGED)
        {
#ifdef AVRCP_TRACK_CHANGED
            DEBUG_INFO(1,"(d%x) ::avrcp_callback_CT get_capabilities_rsp support PLAY_POS_CHANGED", device_id);
            btif_avrcp_ct_register_play_pos_notification(channel, 1);
#endif
        }
#ifdef AVRCP_TRACK_CHANGED
        if (mask & BTIF_AVRCP_ENABLE_TRACK_CHANGED)
        {
            DEBUG_INFO(1,"(d%x) ::avrcp_callback_CT get_capabilities_rsp support TRACK_CHANGED", device_id);
            btif_avrcp_ct_register_track_change_notification(channel, 0);
        }
#endif
        if (mask & BTIF_AVRCP_ENABLE_ADDRESSED_PLAYER_CHANGED)
        {
            DEBUG_INFO(1,"(d%x) ::avrcp_callback_CT get_capabilities_rsp support PLAYER_CHANGED", device_id);
            btif_avrcp_ct_register_addressed_player_change_notification(channel, 0);
        }
    }
    else if(op == BTIF_AVRCP_OP_REGISTER_NOTIFY)
    {
        avrcp_adv_notify_parms_t *notify;
        notify = btif_get_avrcp_adv_notify(parms);
        RUNTIME_ASSERT(notify != NULL, "avrdp notify wrong");

        const bts_bt_sink_cb_t *p_sink_cbs = app_bt_get_bt_sink_callback();

        if (p_sink_cbs != NULL && p_sink_cbs->avrcp_notify_resp_callback != NULL)
        {
            p_sink_cbs->avrcp_notify_resp_callback(notify->event);
        }

        if(notify->event == BTIF_AVRCP_EID_MEDIA_STATUS_CHANGED)
        {
            DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT NOTIFY RSP playback_changed_status =%x",
                                                    device_id, notify->p.mediaStatus);

            bt_audio_event_handler(device_id, APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_NOTIFY_RSP,
                                                    notify->p.mediaStatus);
            // keep this line after bt_audio_event_handler
            curr_device->avrcp_playback_status = notify->p.mediaStatus;
            curr_device->a2dp_play_pause_flag =
                    (curr_device->avrcp_playback_status == 0x01) ? 1 : 0;
#ifdef AVRCP_TRACK_CHANGED
            btif_avrcp_ct_get_media_Info(channel, BTIF_AVRCP_ENABLE_MEDIA_ATTR_TITLE | BTIF_AVRCP_ENABLE_MEDIA_ATTR_ARTIST | BTIF_AVRCP_ENABLE_MEDIA_ATTR_DURATION);
#endif
        }
        else if(notify->event == BTIF_AVRCP_EID_PLAY_POS_CHANGED)
        {
            DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT NOTIFY RSP playpos_changed_status =%x",
                                                device_id, notify->p.position);
#ifdef AVRCP_TRACK_CHANGED
            avrcp_media_play_pos_report(&curr_device->remote, notify->p.position);
#endif
        }
#ifdef AVRCP_TRACK_CHANGED
        else if(notify->event == BTIF_AVRCP_EID_TRACK_CHANGED)
        {
            DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT NOTIFY RSP "
                    "track_changed_status msU32=%x, lsU32=%x",
                    device_id, notify->p.track.msU32, notify->p.track.lsU32);
            curr_device->track_changed = BTIF_AVCTP_RESPONSE_INTERIM;
            if (btif_avrcp_obex_channel_is_connected(&curr_device->remote))
            {
                btif_avrcp_ct_get_media_Info(channel,
                     BTIF_AVRCP_ENABLE_MEDIA_ATTR_TITLE
                     | BTIF_AVRCP_ENABLE_MEDIA_ATTR_ARTIST
                     | BTIF_AVRCP_ENABLE_MEDIA_ATTR_DURATION
                     | BTIF_AVRCP_ENABLE_MEDIA_ATTR_COVER_ART);
            }
            else
            {
                btif_avrcp_ct_get_media_Info(channel,
                     BTIF_AVRCP_ENABLE_MEDIA_ATTR_TITLE
                     | BTIF_AVRCP_ENABLE_MEDIA_ATTR_ARTIST
                     | BTIF_AVRCP_ENABLE_MEDIA_ATTR_DURATION);
            }
        }
#endif
        else if(notify->event == BTIF_AVRCP_EID_ADDRESSED_PLAYER_CHANGED)
        {
            DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT NOTIFY RSP player_changed  playerid =%d uidCounter =%d",
                                    device_id, notify->p.addrPlayer.playerId,
                                    notify->p.addrPlayer.uidCounter);
            bt_avrcp_adv_notify_parms_t param;
            param.p.addrPlayer.playerId = notify->p.addrPlayer.playerId;
            param.p.addrPlayer.uidCounter = notify->p.addrPlayer.uidCounter;
            btif_report_bt_event(&curr_device->remote, BT_EVENT_AVRCP_ADDRESSED_PLAYER_CHANGED, &param);
        }
    }
    else if(op == BTIF_AVRCP_OP_GET_PLAY_STATUS)
    {
        adv_play_status_t * play_status;

        play_status = btif_get_avrcp_adv_rsp_play_status(parms);
        DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT get_play_status_rsp playback_changed_status =%d",
                        device_id, play_status->mediaStatus);
        curr_device->avrcp_playback_status = play_status->mediaStatus;
        curr_device->a2dp_play_pause_flag =
                    (curr_device->avrcp_playback_status == 0x01) ? 1 : 0;
    }
#ifdef AVRCP_TRACK_CHANGED
    else if (op == BTIF_AVRCP_OP_GET_MEDIA_INFO)
    {
        uint8_t num_of_elements = 0;
        adv_rsp = btif_get_avrcp_adv_rsp(parms);
        RUNTIME_ASSERT(adv_rsp != NULL, "avrdp adv rsp wrong");

        num_of_elements = adv_rsp->element.numIds;

        DEBUG_INFO(2, "(d%x) ::avrcp_callback_CT get_media_info_rsp track_changed_status num=%d", device_id, num_of_elements);

        for (int i = 0; i < num_of_elements && i < BTIF_AVRCP_NUM_MEDIA_ATTRIBUTES; i++)
        {
            if (adv_rsp->element.txt[i].length > 0)
            {
                /**
                 * KuGou Music APP support send lyrics in TITLE attribute
                 */
                DEBUG_INFO(4, "::avrcp_callback_CT [%d] %s attrId=%d length=%d: %.*s", i,
                    avrcp_get_track_element_name(adv_rsp->element.txt[i].attrId),
                    (int)adv_rsp->element.txt[i].attrId,
                    adv_rsp->element.txt[i].length,
                    adv_rsp->element.txt[i].length, adv_rsp->element.txt[i].string);
                if (adv_rsp->element.txt[i].attrId == BTIF_AVRCP_MEDIA_ATTR_COVER_ART)
                {
                    btif_avrcp_record_cover_art_handle(device_id, adv_rsp->element.txt[i].string, adv_rsp->element.txt[i].length);
                    btif_avrcp_send_obex_get_link_thumbnail_by_art_handle(&curr_device->remote, adv_rsp->element.txt[i].string);
                }
            }
        }
        avrcp_media_info_report(&curr_device->remote, adv_rsp);
    }
#endif
}

static void avrcp_event_adv_notify(uint8_t device_id, btif_avrcp_channel_t *channel,
                                    const avrcp_callback_parms_t * parms)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    avrcp_adv_notify_parms_t *notify;

    notify = btif_get_avrcp_adv_notify(parms);
    RUNTIME_ASSERT(notify != NULL, "avrdp notify wrong");

    if(notify->event == BTIF_AVRCP_EID_VOLUME_CHANGED)
    {
        DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT NOTIFY volume_changed_status =%x",
                                    device_id, notify->p.volume);
        btif_avrcp_ct_register_volume_change_notification(channel, 0);
    }
    else if(notify->event == BTIF_AVRCP_EID_MEDIA_STATUS_CHANGED)
    {
        DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT NOTIFY playback_changed_status =%x",
                                    device_id, notify->p.mediaStatus);
        curr_device->avrcp_playback_status = notify->p.mediaStatus;
        curr_device->a2dp_play_pause_flag = (curr_device->avrcp_playback_status == 0x01) ? 1 : 0;

        btif_avrcp_ct_register_media_status_notification(channel, 0);
        bt_audio_event_handler(device_id, APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_CHANGED,
                                    curr_device->avrcp_playback_status);
        bt_avrcp_play_status_change_t param;
        param.event = BT_AVRCP_PLAY_STATUS_CHANGED;
        param.device_id = device_id;
        param.interim = 0;
        param.play_status = (bt_avrcp_play_status_t)curr_device->avrcp_playback_status;
        btif_report_bt_event(&curr_device->remote, BT_EVENT_AVRCP_PLAY_STATUS_CHANGE, &param);
    }
    else if(notify->event == BTIF_AVRCP_EID_PLAY_POS_CHANGED)
    {
        DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT NOTIFY playpos_changed_status =%x",
                                    device_id, notify->p.position);
        btif_avrcp_ct_register_play_pos_notification(channel, 1);
    }
#ifdef AVRCP_TRACK_CHANGED
    else if(notify->event == BTIF_AVRCP_EID_TRACK_CHANGED)
    {
        DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT NOTIFY track_changed_status "
                "msU32=%x, lsU32=%x", device_id,
                notify->p.track.msU32, notify->p.track.lsU32);
        btif_avrcp_ct_register_track_change_notification(channel, 0);
    }
#endif
    else if(notify->event == BTIF_AVRCP_EID_ADDRESSED_PLAYER_CHANGED)
    {
        DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT NOTIFY player_changed  player_id =%d uidCounter =%d",
                                    device_id, notify->p.addrPlayer.playerId,
                                    notify->p.addrPlayer.uidCounter);

        bt_avrcp_adv_notify_parms_t param;
        param.p.addrPlayer.playerId = notify->p.addrPlayer.playerId;
        param.p.addrPlayer.uidCounter = notify->p.addrPlayer.uidCounter;
        btif_report_bt_event(&curr_device->remote, BT_EVENT_AVRCP_ADDRESSED_PLAYER_CHANGED, &param);
        btif_avrcp_ct_register_addressed_player_change_notification(channel, 0);
    }

    return;
}

void avrcp_callback_CT(uint8_t device_id, btif_avrcp_channel_t* btif_avrcp,
                                        const avrcp_callback_parms_t* parms)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    btif_avrcp_channel_t *channel = NULL;
    btif_avctp_event_t event = btif_avrcp_get_callback_event(parms);
    uint8_t init_local_volume = 0;
    uint8_t init_abs_volume = 0;

    if (device_id == BT_DEVICE_INVALID_ID && event == BTIF_AVRCP_EVENT_DISCONNECT)
    {
        // avrcp profile is closed due to acl created fail
        DEBUG_VERBOSE(1,"::AVRCP_EVENT_DISCONNECT acl created error=%x", btif_get_avrcp_cb_channel_error_code(parms));
        return;
    }

    channel = curr_device->avrcp_channel;

    DEBUG_INFO(5,"(d%x) ::%s channel %p event %d%s", device_id,
                __func__, btif_avrcp, event, btif_avrcp_event_str(event));
    RUNTIME_ASSERT(device_id < BT_DEVICE_NUM && curr_device->avrcp_channel == btif_avrcp,
                                    "avrcp device channel must match");

    switch(event)
    {
        case BTIF_AVRCP_EVENT_CONNECT_IND:
#if defined(_AUTO_TEST_)
            AUTO_TEST_SEND("Connect ok.");
#endif
            DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_CONNECT_IND %d",
                                    device_id, event);
            osTimerStop(curr_device->bt_policy.avrcp_auto_connect_timer);
            break;
        case BTIF_AVRCP_EVENT_CONNECT:
            app_bt_profile_connect_manager_avrcp(device_id, BTIF_AVRCP_EVENT_CONNECT);
#if defined(_AUTO_TEST_)
            AUTO_TEST_SEND("Connect ok.");
#endif

            app_bt_rs_profile_protect_ind(device_id, APP_IBRT_AVRCP_PROFILE_ID, false, true);
            app_bt_rs_profile_protect_ind(device_id, APP_IBRT_AVRCP_PROFILE_ID, false, false);

            curr_device->avrcp_conn_flag = 1;
            curr_device->bt_policy.waiting_pause_suspend = false;
            curr_device->avrcp_remote_support_playback_status_change_event = false;
            curr_device->mock_avrcp_after_force_disc = false;
            curr_device->ibrt_slave_force_disc_avrcp = false;

            app_bt_query_hfp_sdp_when_mobile_reconnect(device_id);

            app_avrcp_get_capabilities_start(device_id);

            curr_device->a2dp_default_abs_volume = app_bt_manager.config.a2dp_default_abs_volume;

            init_abs_volume = a2dp_abs_volume_get(device_id);

            init_local_volume = a2dp_volume_local_get(device_id);

            DEBUG_AUTO_LOG(3, "(d%x) initial volume %d %d", device_id, init_local_volume, init_abs_volume);

            if (init_local_volume == 0)
            {
                init_abs_volume = a2dp_convert_local_vol_to_bt_vol(init_local_volume);
                curr_device->a2dp_initial_volume = init_abs_volume;
                app_bt_a2dp_current_abs_volume_just_set(device_id, init_abs_volume);
            }

            curr_device->avrcp_playback_status = 0;

#ifdef RESUME_MUSIC_AFTER_CRASH_REBOOT
            app_bt_resume_music_after_crash_reboot(device_id);
#endif
            curr_device->avrcp_connect_try_times = 0;
#ifndef IBRT
#ifdef BT_A2DP_SUPPORT
            osTimerStop(curr_device->bt_policy.avrcp_reconnect_timer);
#endif
#endif
            bt_audio_event_handler(device_id, APP_BT_AUDIO_EVENT_AVRCP_CONNECTED, 0);
            break;
        case BTIF_AVRCP_EVENT_CONNECT_MOCK:
            curr_device->bt_policy.waiting_pause_suspend = false;
            curr_device->avrcp_conn_flag = 1;
            bt_audio_event_handler(device_id, APP_BT_AUDIO_EVENT_AVRCP_CONNECTED, 0);
            break;
        case BTIF_AVRCP_EVENT_PLAYBACK_STATUS_CHANGE_EVENT_SUPPORT:
            break;
        case BTIF_AVRCP_EVENT_PLAYBACK_STATUS_CHANGED:
            bt_audio_event_handler(device_id,APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_CHANGED_MOCK,0);
            break;
        case BTIF_AVRCP_EVENT_CT_SDP_INFO:
            /* avrcp_state IBRT_CONN_AVRCP_REMOTE_CT_0104 */
            break;
        case BTIF_AVRCP_EVENT_DISCONNECT:
        {
            app_bt_profile_connect_manager_avrcp(device_id, BTIF_AVRCP_EVENT_DISCONNECT);
            app_bt_rs_profile_protect_ind(device_id, APP_IBRT_AVRCP_PROFILE_ID, false, true);
            app_bt_rs_profile_protect_ind(device_id, APP_IBRT_AVRCP_PROFILE_ID, false, false);

            curr_device->avrcp_conn_flag = 0;
            app_avrcp_reset_browsing_flag();
            curr_device->a2dp_need_resume_flag = 0;
            DEBUG_AUTO_LOG(1,"(d%x) ::AVRCP_EVENT_DISCONNECT", device_id);

            curr_device->avrcp_playback_status = 0;
            curr_device->volume_report = 0;
            curr_device->bt_policy.waiting_pause_suspend = false;
#ifdef AVRCP_TRACK_CHANGED
            curr_device->track_changed = 0;
#endif

#ifndef IBRT
#ifdef BT_A2DP_SUPPORT
            curr_device->avrcp_connect_try_times = 0;
            osTimerStop(curr_device->bt_policy.avrcp_reconnect_timer);
            bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
            if (bt_host_cfg->mark_some_code_for_fuzz_test)
            {
                break;
            }

            if(!app_is_disconnecting_all_bt_connections())
            {
                curr_device->avrcp_connect_try_times++;
                if (curr_device->avrcp_connect_try_times < MAX_AVRCP_CONNECT_TRY_TIME)
                {
                    osTimerStart(curr_device->bt_policy.avrcp_reconnect_timer, 3000);
                }
            }
#endif
#endif
        } break;
        case BTIF_AVRCP_EVENT_RESPONSE:
            {
                btif_avrcp_operation_t op;
                adv_play_status_t * play_status;

                op = btif_get_avrcp_cb_channel_advOp(parms);
                play_status = btif_get_avrcp_adv_rsp_play_status(parms);

                DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_RESPONSE "
                        "op=0x%x[0x30=GET_PLAY_STATUS],status=%x %x",
                        device_id, op, btif_get_avrcp_cb_channel_state(parms),
                        play_status->mediaStatus);

                if(op == BTIF_AVRCP_OP_GET_PLAY_STATUS)
                {
                    curr_device->avrcp_playback_status = play_status->mediaStatus;
                    curr_device->a2dp_play_pause_flag =
                                    (curr_device->avrcp_playback_status == 0x01) ? 1 : 0;
                }
            }

            break;
         /*For Sony Compability Consideration*/
        case BTIF_AVRCP_EVENT_PANEL_PRESS:
            {
                avrcp_panel_cnf_t * cnf = btif_get_avrcp_panel_cnf(parms);
                bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

                RUNTIME_ASSERT(cnf != NULL, "avrcp panel cnf wrong");
                DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_PANEL_PRESS %02x %02x",
                        device_id, cnf->operation, btif_get_avrcp_panel_ind(parms)->operation);
                if (bt_host_cfg->mark_some_code_for_fuzz_test)
                {
                    break; // dont set volume duplicated for fuzz test to avoid mailbox overflow
                }
                switch(cnf->operation)
                {
                    case BTIF_AVRCP_POP_VOLUME_UP:
                        audio_player_volume_up();
                        break;
                    case BTIF_AVRCP_POP_VOLUME_DOWN:
                        audio_player_volume_down();
                        break;
                    default :
                        break;
                    }
            }
            break;
        case BTIF_AVRCP_EVENT_PANEL_HOLD:
            DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_PANEL_HOLD %02x %02x",
                            device_id, btif_get_avrcp_panel_cnf (parms)->operation,
                            btif_get_avrcp_panel_ind(parms)->operation);
            break;
        case BTIF_AVRCP_EVENT_PANEL_RELEASE:
            DEBUG_INFO(3,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_PANEL_RELEASE %02x %02x",
                            device_id, btif_get_avrcp_panel_cnf (parms)->operation,
                            btif_get_avrcp_panel_ind(parms)->operation);
            break;
         /*For Sony Compability Consideration End*/
        case BTIF_AVRCP_EVENT_PANEL_CNF:
            {
                avrcp_panel_cnf_t * cnf;

                cnf = btif_get_avrcp_panel_cnf(parms);
                RUNTIME_ASSERT(cnf != NULL, "avrcp panel cnf wrong");
                DEBUG_INFO(4,"(d%x) ::AVRCP_EVENT_PANEL_CNF %02x %02x %02x",
                        device_id, cnf->operation, cnf->press, cnf->response);
            }
            break;
        case BTIF_AVRCP_EVENT_ADV_TX_DONE://20
            DEBUG_INFO(4,"(d%x) ::AVRCP_EVENT_ADV_TX_DONE op:%02x err_code:%d state:%d",
                                device_id, btif_get_avrcp_cb_txPdu_Op(parms),
                                btif_get_avrcp_cb_channel_error_code(parms),
                                btif_get_avrcp_cb_channel_state(parms));
            break;
        case BTIF_AVRCP_EVENT_ADV_RESPONSE://18
            avrcp_event_adv_rsp(device_id, channel, parms);
            break;
        case BTIF_AVRCP_EVENT_COMMAND:
            avrcp_event_cmd(device_id, channel, parms);
            break;
        case BTIF_AVRCP_EVENT_ADV_NOTIFY://17
            avrcp_event_adv_notify(device_id, channel, parms);
            break;
        case BTIF_AVRCP_EVENT_ADV_CMD_TIMEOUT:
            DEBUG_INFO(2,"(d%x) ::avrcp_callback_CT AVRCP_EVENT_ADV_CMD_TIMEOUT role=%d",
                                device_id, btif_get_avrcp_channel_role(channel));
            break;

        case BTIF_AVRCP_EVENT_BROWSE_RESPONSE:
            break;

        case BTIF_AVRCP_EVENT_BROWSE_CMD:
            break;

        case BTIF_AVRCP_OBEX_EVENT_OPEN:
            break;

        case BTIF_AVRCP_OBEX_EVENT_CHANNEL_CONNECTED:
            break;

        case BTIF_AVRCP_OBEX_EVENT_DISCONNECT:
            break;

        case BTIF_AVRCP_OBEX_GET_RSP:
            break;

        case BTIF_AVRCP_BROWSING_EVENT_CONNECT:
            break;
        case BTIF_AVRCP_BROWSING_EVENT_DISCONNECT:
            break;
    }

    if ((curr_device->avrcp_conn_flag) && btif_avrcp_is_profile_initiator(&curr_device->remote))
    {
        if (!avrcp_browsing_flag)
        {
            avrcp_browsing_flag = true;
            btif_avrcp_connect_browsing_channel(&curr_device->remote);
        }
        if (!avrcp_obex_flag)
        {
            avrcp_obex_flag = true;
            btif_avrcp_connect_obex_channel(&curr_device->remote);
        }
    }

    app_bt_notify_profile_evt_callback(device_id, BTIF_APP_AVRCP_PROFILE_ID,
                                (void *)btif_avrcp, (void *)parms,&curr_device->remote);

#if defined(IBRT)
    if (event == BTIF_AVRCP_EVENT_CONNECT_MOCK)
    {
        bt_avrcp_opened_t param;
        param.error_code = 0;
        param.device_id = device_id;
        btif_report_bt_event(&curr_device->remote, BT_EVENT_AVRCP_OPENED, &param);
    }
    if(event == BTIF_AVRCP_EVENT_PLAYBACK_STATUS_CHANGED)
    {
        bt_avrcp_play_status_change_t param;
        param.event = BT_AVRCP_PLAY_STATUS_CHANGED;
        param.device_id = device_id;
        param.interim = 0;
        param.play_status = (bt_avrcp_play_status_t)curr_device->avrcp_playback_status;
        btif_report_bt_event(&curr_device->remote, BT_EVENT_AVRCP_PLAY_STATUS_CHANGE, &param);
    }
#endif
}

void btapp_send_pause_key(int stream_id)
{
    DEBUG_VERBOSE(1,"btapp_send_pause_key id = %x",stream_id);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(stream_id);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel,BTIF_AVRCP_POP_PAUSE,TRUE);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel,BTIF_AVRCP_POP_PAUSE,FALSE);
}

void btapp_a2dp_suspend_music(int stream_id)
{
    DEBUG_VERBOSE(1,"btapp_a2dp_suspend_music id = %x",stream_id);
    btapp_send_pause_key(stream_id);
}

int app_avrcp_force_disconnect(uint8_t device_id,uint8_t reason)
{
    struct BT_DEVICE_T* dev = NULL;

    dev = app_bt_get_device(device_id);
    if (!dev)
    {
        return BT_STS_INVALID_PARM;
    }

    dev->ibrt_slave_force_disc_avrcp = true;
    return btif_avrcp_force_disconnect_avrcp_profile(device_id, reason);
}

#ifdef __TENCENT_VOICE__
avrcp_media_status_t    media_status = 0xff;
uint8_t avrcp_get_media_status(void)
{
    uint8_t device_id = app_bt_audio_get_curr_a2dp_device();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(app_bt_audio_judge_is_pc_by_device_id(device_id))
    {
        DEBUG_VERBOSE(1,"current device is pc");
        if(!curr_device->a2dp_streamming)
        {
            return BTIF_AVRCP_MEDIA_PAUSED;
        }
        else
        {
            if(a2dp_audio_is_mute_frame(device_id))
            {
                return BTIF_AVRCP_MEDIA_PAUSED;
            }
            return BTIF_AVRCP_MEDIA_PLAYING;
        }
    }
    else
    {
        return curr_device->avrcp_playback_status;
    }
    DEBUG_VERBOSE(2,"%s %d",__func__, media_status);
}
 uint8_t avrcp_ctrl_music_flag;
void avrcp_set_media_status(uint8_t status)
{
    DEBUG_VERBOSE(2,"%s %d",__func__, status);
    if ((status == 1 && avrcp_ctrl_music_flag == 2) || (status == 2 && avrcp_ctrl_music_flag == 1))
        avrcp_ctrl_music_flag = 0;

    media_status = status;
}
#endif

void bes_bt_avrcp_ct_callback(uint8_t device_id, btif_avrcp_channel_t* btif_avrcp, const avrcp_callback_parms_t* parms)
    __attribute__((alias("avrcp_callback_CT")));

#endif

#if defined(BT_AVRCP_SUPPORT) || defined(BT_A2DP_SUPPORT)

void a2dp_volume_local_set(int id, uint8_t vol)
{
    nvrec_btdevicerecord *record = NULL;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(id);

    if (curr_device && curr_device->acl_is_connected)
    {
        if (!nv_record_btdevicerecord_find(&curr_device->remote, &record) && record->device_vol.a2dp_vol != vol)
        {
            nv_record_btdevicerecord_set_a2dp_vol(record, vol);
#ifndef FPGA
            nv_record_touch_cause_flush();
#endif
        }
    }
}

void a2dp_abs_volume_set(int id, uint8_t vol)
{
    nvrec_btdevicerecord *record = NULL;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(id);

    if (curr_device && curr_device->acl_is_connected)
    {
        if (!nv_record_btdevicerecord_find(&curr_device->remote, &record) && record->device_plf.a2dp_abs_vol != vol)
        {
            nv_record_btdevicerecord_set_a2dp_abs_vol(record, vol);
#ifndef FPGA
            nv_record_touch_cause_flush();
#endif
        }
    }
}

uint8_t a2dp_abs_volume_get(int id)
{
    uint8_t local_abs_vol = app_bt_manager.config.a2dp_default_abs_volume;
    nvrec_btdevicerecord *record = NULL;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(id);

    if (curr_device && !nv_record_btdevicerecord_find(&curr_device->remote, &record))
    {
        local_abs_vol = record->device_plf.a2dp_abs_vol;
        DEBUG_VERBOSE(3,"(d%x)%s,abs vol %d",id,__func__,local_abs_vol);
    }
    else
    {
        DEBUG_VERBOSE(2,"(d%x)%s,not find remDev",id,__func__);
    }

    return local_abs_vol;
}

uint8_t a2dp_convert_bt_vol_to_local_vol(uint8_t btVol)
{
    uint8_t min_vol = bts_bt_get_min_dac_volume_level();
    uint8_t max_vol = bts_bt_get_max_dac_volume_level();
    return app_bth_unsigned_range_value_map(btVol, 0, MAX_A2DP_VOL, min_vol, max_vol);
}

void a2dp_update_local_volume(int id, uint8_t localVol)
{
    a2dp_volume_local_set(id, localVol);

    if (app_audio_adm_music_stream_is_active(id, AUDIO_TYPE_BT))
    {
        audio_player_set_volume(localVol);
    }
}

void a2dp_volume_set(int id, uint8_t bt_volume)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(id);
    uint8_t local_vol = 0;

    bt_volume = bt_volume > 127 ? 127 : bt_volume;

    local_vol = a2dp_convert_bt_vol_to_local_vol(bt_volume);

    if (curr_device)
    {
        DEBUG_AUTO_LOG(4, "(d%x) %s a2dp_vol bt %d local %d", id, __func__, bt_volume, local_vol);

        curr_device->a2dp_current_abs_volume = bt_volume;

        a2dp_abs_volume_set(id, bt_volume);

        a2dp_update_local_volume(id, local_vol);
    }
}

void a2dp_volume_set_local_vol(int id, uint8_t local_vol)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(id);
    uint8_t bt_volume = a2dp_convert_local_vol_to_bt_vol(local_vol);

    if (curr_device)
    {
        DEBUG_AUTO_LOG(4, "(d%x) %s a2dp_vol bt %d local %d", id, __func__, bt_volume, local_vol);

        curr_device->a2dp_current_abs_volume = bt_volume;

        a2dp_abs_volume_set(id, bt_volume);

        a2dp_update_local_volume(id, local_vol);
    }
}

static void app_bt_a2dp_send_volume_change_handler(int device_id)
{
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (!curr_device ||
        (bts_tws_channel_is_connected() &&
        (BT_IBRT_SLAVE == bts_bt_sink_conn_get_ibrt_role(&curr_device->remote))))
#else
    if (!curr_device)
#endif
    {
        return;
    }

    DEBUG_VERBOSE(4, "(d%x) %s volume_report %02x vol %d", device_id, __func__, curr_device->volume_report, curr_device->a2dp_current_abs_volume);

    if (curr_device->volume_report == BTIF_AVCTP_RESPONSE_INTERIM)
    {
        bt_status_t ret = btif_avrcp_tg_send_volume_change_actual_rsp(curr_device->avrcp_channel,
            curr_device->a2dp_current_abs_volume);
        if (BT_STS_FAILED != ret)
        {
            curr_device->volume_report = BTIF_AVCTP_RESPONSE_CHANGED;
        }
        else
        {
            DEBUG_VERBOSE(1, "set abs vol failed.");
        }
    }
}

bool app_bt_a2dp_send_volume_change(int device_id)
{
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (!curr_device)
    {
        return false;
    }

    app_bt_start_custom_function_in_bt_thread((uint32_t)device_id,
            0, (uint32_t)app_bt_a2dp_send_volume_change_handler);

    bt_avrcp_volume_change_t param;
    param.event = (bt_avrcp_status_change_event_t)BT_AVRCP_VOLUME_CHANGED;
    param.volume = curr_device->a2dp_current_abs_volume;
    param.is_set_abs_vol = false;
    param.interim = 0;
    btif_report_bt_event(&curr_device->remote, BT_EVENT_AVRCP_VOLUME_CHANGE, &param);
    return true;
}

bool app_bt_a2dp_report_current_volume(int device_id)
{
#if defined(BT_A2DP_SUPPORT)
    btif_remote_device_t *remDev = NULL;
    btif_link_mode_t mode = BTIF_BLM_SNIFF_MODE;
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (!curr_device)
    {
        return false;
    }

    remDev = btif_a2dp_get_remote_device(curr_device->a2dp_connected_stream);

    if (remDev)
    {
        mode = btif_me_get_current_mode(remDev);
    }
    else
    {
        mode = BTIF_BLM_SNIFF_MODE;
    }

    uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
    if (mode != BTIF_BLM_ACTIVE_MODE || device_id != curr_playing_a2dp)
    {
        BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();
        device_id = active_device->device_id;
    }
#ifdef ONLY_REPORT_VOLUME_WHEN_STREAMING
    if (device_id == curr_playing_a2dp)
    {
        return app_bt_a2dp_send_volume_change(device_id);
    }
    return false;
#else
    BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();
    if(active_device && active_device->device_id == device_id
        && curr_device->avrcp_conn_flag)
    {
        return app_bt_a2dp_send_volume_change(active_device->device_id);
    }
    return false;
#endif
#else
    return false;
#endif
}

void btapp_a2dp_report_speak_gain(void)
{
    for (int i = 0; i < BT_DEVICE_NUM; i++)
    {
        app_bt_a2dp_report_current_volume(i);
    }
}

uint8_t a2dp_volume_local_get(int id)
{
    uint8_t localVol = hal_codec_get_default_dac_volume_index();
    nvrec_btdevicerecord *record = NULL;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(id);

    if (curr_device && !nv_record_btdevicerecord_find(&curr_device->remote, &record))
    {
        localVol = record->device_vol.a2dp_vol;
        DEBUG_AUTO_LOG(3,"(d%x)%s,vol %d",id,__func__,localVol);
    }
    else
    {
        DEBUG_AUTO_LOG(2,"(d%x)%s,not find remDev",id,__func__);
    }

    return localVol;
}

uint8_t a2dp_volume_get(int id)
{
    uint8_t localVol = a2dp_volume_local_get(id);

    return a2dp_convert_local_vol_to_bt_vol(localVol);
}

void app_avrcp_send_set_absolute_volume(uint8_t device_id, uint8_t volume)
{
    avrcp_action_t action;
    action.type = AVRCP_ACTION_SEND_ABS_VOL;
    action.params.send_abs_vol.volume = volume;
    bt_exec_async_2(false, app_avrcp_handle_action, bt_fixed_param(device_id), bt_alloc_param(&action));
}

void app_avrcp_init(void)
{
#ifndef IBRT
    osTimerAttr_t timerattr;
    memset(&timerattr, 0, sizeof(timerattr));
    timerattr.name = "APP_AVRCP_RECONNECT_TIMER";
#endif
    osTimerAttr_t timerattra;
    memset(&timerattra, 0, sizeof(osTimerAttr_t));
    timerattra.name = "APP_AVRCP_QUICK_SWITCH_FILTER_TIMER";
    osTimerAttr_t timerattrb;
    memset(&timerattrb, 0, sizeof(osTimerAttr_t));
    timerattrb.name = "APP_AVRCP_PLAY_STATUS_WAIT_TIMER";

    for(int i =0; i< BT_DEVICE_NUM; i++ )
    {
        struct BT_DEVICE_T* curr_device = app_bt_get_device(i);
#ifndef IBRT
        curr_device->bt_policy.avrcp_reconnect_timer = osTimerNew(app_avrcp_reconnect_timeout_timer_callback, osTimerOnce, curr_device, &timerattr);
        if (curr_device->bt_policy.avrcp_reconnect_timer == NULL)
        {
            DEBUG_VERBOSE(0, "avrcp reconnect timer %d create fail!", i);
        }
#endif
        curr_device->bt_policy.avrcp_pause_play_quick_switch_filter_timer =
            osTimerNew(app_avrcp_quick_switch_timer_callback, osTimerOnce, curr_device, &timerattra);
        curr_device->bt_policy.avrcp_play_status_wait_timer =
            osTimerNew(app_avrcp_play_status_wait_timer_callback, osTimerOnce, curr_device, &timerattrb);
        if (curr_device->bt_policy.avrcp_pause_play_quick_switch_filter_timer == NULL)
        {
            DEBUG_VERBOSE(0, "avrcp pause play quick switch filter timer %d create fail!", i);
        }

        if (curr_device->bt_policy.avrcp_play_status_wait_timer == NULL)
        {
            DEBUG_VERBOSE(0, "avrcp play status wait timer %d create fail!", i);
        }
    }
}
#endif
