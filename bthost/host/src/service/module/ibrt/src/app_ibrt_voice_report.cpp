/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "cmsis_os.h"
#include <string.h>
#include "bluetooth_bt_api.h"
#include "me_api.h"
#include "audioflinger.h"
#include "app_bt_stream.h"
#include "app_media_player.h"
#include "app_bt_media_manager.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "bthost_logger.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_ibrt_voice_report.h"
#include "app_bt.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_bt_if.h"
#include "bts_core_if.h"
#include "besux_cfg.h"
#include "bts_bt_api.h"
#ifdef TWS_PROMPT_SYNC
#include "audio_prompt_sbc.h"
#endif
#include "app_audio.h"
#include "app_bt_sync.h"

#if defined(IBRT)
extern uint8_t g_findme_fadein_vol;

#define APP_PLAY_AUDIO_SYNC_DELAY_US         (420*1000)
#define APP_PLAY_AUDIO_SYNC_SHORT_DELAY_US   (200*1000)
#define APP_PLAY_AUDIO_SYNC_LONG_DELAY_US    (600*1000)

#if BLE_AUDIO_ENABLED
/*
 * The establishment and disconnection of CIS on both sides are not simultaneous.
 * In this case, the receiving TWS data time will be increased.Give more delay
 * time to solve this issue.
*/
#define APP_PLAY_LE_AUDIO_RINGTONE_DELAY_US  (400*1000)
#endif

#define APP_PLAY_AUDIO_SYNC_TRIGGER_TIMEROUT (APP_PLAY_AUDIO_SYNC_DELAY_US/1000*2)
#define SLOT_SIZE 625

static uint32_t app_ibrt_voice_tg_tick = 0;
static uint32_t app_ibrt_voice_trigger_enable = 0;

static uint32_t g_prompt_se_join_add_trigger_ms = 0;
static voice_report_se_join_handler_t voice_report_se_join_handler = NULL;
static voice_report_set_tick_offset_handler_t voice_report_set_tick_offset_handler = NULL;

static void (*voice_report_slave_request_start_handler)(void) = NULL;

static void app_ibrt_voice_report_trigger_timeout_cb(void const *n);
osTimerDef(APP_IBRT_VOICE_REPORT_TRIGGER_TIMEOUT, app_ibrt_voice_report_trigger_timeout_cb);
osTimerId app_ibrt_voice_report_trigger_timeout_id = NULL;

extern AUD_ID_ENUM retrigger_prompt_id;

app_ibrt_voice_resport_trigger_device_t trigger_device = {
    .device = AUD_STREAM_USE_INT_CODEC,
    .trigger_channel = 0,
};

#ifndef PLAYBACK_USE_I2S
#define AF_CODEC_SYNC_CONFIG(stream, type, enable) \
    af_codec_sync_device_config(trigger_device.device, stream, type, enable)
#endif

#define AF_CODEC_SET_BT_SYNC_SOURCE(stream, src) \
    af_codec_set_device_bt_sync_source(trigger_device.device, stream, src)

#define VOICE_REPORT_TRIGGER_CHANNEL (trigger_device.trigger_channel)

static void app_ibrt_voice_report_trigger_timeout_cb(void const *n)
{
    LOG_I("[%s]-->APP_BT_SETTING_CLOSE", __func__);
    bt_drv_i2v_enable_sleep_for_bt_access();
    app_play_audio_stop();
}

static int app_ibrt_voice_report_trigger_checker_init(void)
{
    if (app_ibrt_voice_report_trigger_timeout_id == NULL){
        app_ibrt_voice_report_trigger_timeout_id = osTimerCreate(osTimer(APP_IBRT_VOICE_REPORT_TRIGGER_TIMEOUT), osTimerOnce, NULL);
    }
    return 0;
}

static int app_ibrt_voice_report_trigger_checker_start(void)
{
    app_ibrt_voice_trigger_enable = true;
    osTimerStart(app_ibrt_voice_report_trigger_timeout_id,
        APP_PLAY_AUDIO_SYNC_TRIGGER_TIMEROUT + g_prompt_se_join_add_trigger_ms);
    return 0;
}

static int app_ibrt_voice_report_trigger_checker_stop(void)
{
    app_ibrt_voice_trigger_enable = false;
    osTimerStop(app_ibrt_voice_report_trigger_timeout_id);
    return 0;
}

int app_ibrt_voice_report_trigger_checker(void)
{
    if (!bts_tws_if_get_init_done_state())
    {
        LOG_D("[%s] ibrt not init done.", __func__);
        return 0;
    }

    if (app_ibrt_voice_trigger_enable)
    {
        LOG_I("[%s] trigger ok", __func__);
        app_ibrt_voice_trigger_enable = false;
        bt_drv_i2v_enable_sleep_for_bt_access();
        osTimerStop(app_ibrt_voice_report_trigger_timeout_id);
    }
    return 0;
}

static uint32_t latestConfiguredTrggerTicks = 0;
static void app_ibrt_voice_report_set_trigger_time(uint32_t tg_tick)
{
    if (tg_tick){
        bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
        btif_connection_role_t connection_role =  bts_tws_if_get_tws_link_bt_role();
        btdrv_syn_clr_trigger(VOICE_REPORT_TRIGGER_CHANNEL);
        btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
        if (connection_role == BTIF_BCR_MASTER){
            bt_syn_set_tg_ticks(tg_tick, p_tws_ctrl->tws_conhandle, BT_TRIG_MASTER_ROLE,VOICE_REPORT_TRIGGER_CHANNEL,false);
        }else if (connection_role == BTIF_BCR_SLAVE){
            bt_syn_set_tg_ticks(tg_tick, p_tws_ctrl->tws_conhandle, BT_TRIG_SLAVE_ROLE,VOICE_REPORT_TRIGGER_CHANNEL,false);
        }
        app_ibrt_voice_report_trigger_checker_start();
        LOG_I("[%s] set trigger tg_tick:%08x", __func__, tg_tick);
    }else{
        btdrv_syn_clr_trigger(VOICE_REPORT_TRIGGER_CHANNEL);
        bt_syn_cancel_tg_ticks(VOICE_REPORT_TRIGGER_CHANNEL);
        app_ibrt_voice_report_trigger_checker_stop();
        LOG_I("[%s] trigger clear", __func__);
    }

    latestConfiguredTrggerTicks = tg_tick;
}

void app_ibrt_voice_report_register_se_join_callback(voice_report_se_join_handler_t handler)
{
    LOG_D("Prompt support SE join");
    voice_report_se_join_handler = handler;
}

void app_ibrt_voice_report_register_slave_request_start_callback(void (*handler)(void))
{
    voice_report_slave_request_start_handler = handler;
}

void app_ibrt_voice_report_register_set_tick_offset_callback(voice_report_set_tick_offset_handler_t handler)
{
    voice_report_set_tick_offset_handler = handler;
    LOG_I("ui register voice report set tick offsets callback");
}

int app_ibrt_voice_report_trigger_init(uint32_t aud_id, uint32_t aud_pram, app_ibrt_voice_resport_trigger_device_t *device)
{
    int ret = 0;
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if (!bts_tws_if_get_init_done_state()){
        LOG_D("ibrt not init done.");
        return ret;
    }

    trigger_device.device = device->device;
    trigger_device.trigger_channel = device->trigger_channel;

    app_ibrt_voice_report_trigger_checker_init();
    if (bts_tws_if_is_tws_link_connected()){
        bt_role_t report_role = bts_bt_get_report_bt_role();
        uint32_t curr_ticks = 0;
        uint32_t tg_tick = 0;
        uint32_t tick_offset = 0;

        app_ibrt_voice_report_trigger_deinit();

        curr_ticks = bt_syn_get_curr_ticks(p_tws_ctrl->tws_conhandle);

        if (report_role == BT_ROLE_CENTRAL) {
            app_ibrt_voice_report_info_t voice_report_info;
            //wake up btcore to protect software trigger procedure
            bt_drv_i2v_disable_sleep_for_bt_access();

            do{
                if (voice_report_set_tick_offset_handler != NULL)
                {
                    tick_offset = voice_report_set_tick_offset_handler(aud_id);
                }
                else
                {
#if BLE_AUDIO_ENABLED
                    if (aud_id == AUD_ID_LE_AUD_INCOMING_CALL)
                    {
                        tick_offset = APP_PLAY_LE_AUDIO_RINGTONE_DELAY_US;
                        break;
                    }
#endif
                    {
                        tick_offset = APP_PLAY_AUDIO_SYNC_DELAY_US;
                    }
                }

                if(p_tws_ctrl->acl_interval > IBRT_UI_DEFAULT_POLL_INTERVAL)
                {
                    LOG_I("[TRIG][INIT] add extra delay for tws interval\n");
                    tick_offset += p_tws_ctrl->acl_interval * SLOT_SIZE * 3;
                }
            }while(0);

            tg_tick = curr_ticks + US_TO_BTCLKS(tick_offset);
#ifdef PLAYBACK_USE_I2S
            af_i2s_sync_config(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, false);
            af_i2s_sync_config(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, true);
#else
            AF_CODEC_SYNC_CONFIG(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
            AF_CODEC_SYNC_CONFIG(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
#endif
            AF_CODEC_SET_BT_SYNC_SOURCE(AUD_STREAM_PLAYBACK, VOICE_REPORT_TRIGGER_CHANNEL);
            app_ibrt_voice_report_set_trigger_time(0);
            app_ibrt_voice_report_set_trigger_time(tg_tick);
            voice_report_info.aud_id = aud_id;
            voice_report_info.aud_pram = aud_pram;
            voice_report_info.tg_tick = tg_tick;

            if (btservice_cfg.ux_interaction_support)
            {
                voice_report_info.vol = g_findme_fadein_vol;
            }
            if (p_tws_ctrl->tws_mode == IBRT_SNIFF_MODE)
            {
                LOG_I("ibrt_core:force exit_sniff_with_tws\n");
                bts_tws_if_tws_link_exit_sniff_mode();
            }
            tws_ctrl_send_cmd(APP_TWS_CMD_VOICE_REPORT_START, (uint8_t *)&voice_report_info, sizeof(app_ibrt_voice_report_info_t));
            LOG_I("[%s] MASTER aud_id:%d trigger [%08x]-->[%08x]",
                __func__, aud_id, bt_syn_get_curr_ticks(p_tws_ctrl->tws_conhandle), tg_tick);
        } else if (report_role == BT_ROLE_PERIPHERAL) {
            tg_tick = app_ibrt_voice_tg_tick;

            /* If trigger time is possible timeout, app can try to lost some prompt pcm to play */
            if (voice_report_se_join_handler != NULL) {
                g_prompt_se_join_add_trigger_ms = voice_report_se_join_handler(curr_ticks, tg_tick);
                tg_tick += US_TO_BTCLKS(g_prompt_se_join_add_trigger_ms * 1000);
                LOG_I("SE add trigger time: %dms, %d --> %d", g_prompt_se_join_add_trigger_ms, app_ibrt_voice_tg_tick, tg_tick);
            } else {
                g_prompt_se_join_add_trigger_ms = 0;
            }

            if (curr_ticks < tg_tick && tg_tick != 0)
            {
#ifdef PLAYBACK_USE_I2S
                af_i2s_sync_config(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, false);
                af_i2s_sync_config(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, true);
#else
                AF_CODEC_SYNC_CONFIG(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
                AF_CODEC_SYNC_CONFIG(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
#endif
                AF_CODEC_SET_BT_SYNC_SOURCE(AUD_STREAM_PLAYBACK, VOICE_REPORT_TRIGGER_CHANNEL);
                app_ibrt_voice_report_set_trigger_time(0);
                app_ibrt_voice_report_set_trigger_time(tg_tick);
            }
            app_ibrt_voice_tg_tick = 0;
            if (tg_tick <= curr_ticks)
            {
                if (btservice_cfg.ux_prompt_self_mgr_support == false) {
                    app_audio_sendrequest(APP_PLAY_BACK_AUDIO, APP_BT_SETTING_CLOSE, 0);
                } else {
                    app_audio_sendrequest(APP_PLAY_BACK_AUDIO, APP_BT_SETTING_STOP_PROMPT, 0);
                }
                LOG_I("Prompt TRIGGER ERROR !!!");
                app_stop_both_prompt_playing();
                ret = -1;
            }

            LOG_I("[%s] SLAVE aud_id:%d trigger [%08x]-->[%08x]", __func__, aud_id, bt_syn_get_curr_ticks(p_tws_ctrl->tws_conhandle), tg_tick);
        }
    }
    else
    {
        LOG_D("tws not connected.");
    }

    return ret;
}

int app_ibrt_voice_report_trigger_deinit(void)
{
    if (!bts_tws_if_get_init_done_state()){
        return 0;
    }
    if (latestConfiguredTrggerTicks)
    {
#ifdef PLAYBACK_USE_I2S
        af_i2s_sync_config(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, false);
#else
        AF_CODEC_SYNC_CONFIG(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
#endif
        app_ibrt_voice_report_set_trigger_time(0);
    }
    else
    {
        LOG_D("Prompt trigger time was not set-up, so no need to clear it.");
    }

    return 0;
}

int app_ibrt_if_voice_report_filter(bt_role_t report_role, uint32_t aud_id)
{
    int nRet = 0;

    switch (aud_id){
        case AUD_ID_BT_PAIRING_SUC:
            nRet = 1;
            break;
        default:
            break;
    }

    if (report_role == BT_ROLE_PERIPHERAL)
    {
        switch (aud_id){
            case AUD_ID_BT_CALL_INCOMING_CALL:
            case AUD_ID_BT_CALL_INCOMING_NUMBER:
            case AUD_ID_BT_CALL_OVER:
            case AUD_ID_BT_CALL_ANSWER:
            case AUD_ID_BT_CONNECTED:
            case AUD_ID_BT_CALL_HUNG_UP:
            case AUD_ID_BT_CALL_REFUSE:
                nRet = 1;
                break;
            default:
                break;
        }
    }

    return nRet;
}

int app_ibrt_if_voice_report_local_only(uint32_t aud_id)
{
    int nRet = 0;

    switch (aud_id){
        default:
            break;
    }

    return nRet;
}

int app_ibrt_if_voice_report_force_audio_retrigger_hander(uint8_t device_id, uint32_t msg_id, uint16_t stream_type, uint32_t aud_id)
{
    if (msg_id != APP_BT_STREAM_MANAGER_STOP)
    {
        return 0;
    }
    if (stream_type != BT_STREAM_MEDIA)
    {
        return 0;
    }
    if (aud_id != (uint32_t)retrigger_prompt_id)
    {
        return 0;
    }
    LOG_I("[%s]", __func__);
    if (btservice_cfg.ux_prompt_self_mgr_support == false) {
        btservice_trigger_media_play((AUD_ID_ENUM)aud_id, device_id, PROMOT_ID_BIT_MASK_CHNLSEl_ALL);
    }
    else
    {
        btservice_bt_sync_enable(APP_BT_SYNC_OP_RETRIGGER, 0, NULL, APP_BT_SYNC_POLICY_MULTIPLEX);
    }
    return 0;
}

static int app_ibrt_if_voice_report_init(uint32_t aud_id, uint16_t aud_pram, uint8_t init_play, uint8_t device_id)
{
    if (btservice_cfg.ux_media_player_support == false)
    {
        return 0;
    }
    btservice_media_PlayAudio_standalone((AUD_ID_ENUM)aud_id, device_id);
    return 0;
}

int app_ibrt_if_voice_report_trig_retrigger(void)
{
    return app_ibrt_if_voice_report_handler(retrigger_prompt_id, PROMOT_ID_BIT_MASK_CHNLSEl_ALL, 0);
}

int app_ibrt_if_voice_report_handler(uint32_t aud_id, uint16_t aud_pram, uint8_t device_id)
{
    return app_ibrt_if_voice_report_init(aud_id, aud_pram, true, device_id);
}

void app_ibrt_send_voice_report_request_req(uint8_t *p_buff, uint16_t length)
{
    bt_role_t report_role =  bts_bt_get_report_bt_role();

    if (report_role == BT_ROLE_PERIPHERAL)
    {
        app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_VOICE_REPORT_REQUEST, p_buff, length);
    }
}

void app_ibrt_voice_report_request_req_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    bt_role_t report_role =  bts_bt_get_report_bt_role();

    if (report_role == BT_ROLE_CENTRAL)
    {
        app_ibrt_voice_report_request_t *voice_report_request = (app_ibrt_voice_report_request_t *)p_buff;
        app_ibrt_if_voice_report_init(voice_report_request->aud_id, voice_report_request->aud_pram, false, 0);
    }
    else
    {
        LOG_I("%s role is :%d", __func__, report_role);
    }
}

void app_ibrt_send_voice_report_start_req(uint8_t *p_buff, uint16_t length)
{
    bt_role_t report_role =  bts_bt_get_report_bt_role();

    if (report_role == BT_ROLE_CENTRAL)
    {
        app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_VOICE_REPORT_START, p_buff, length);
    }
    else
    {
        LOG_I("%s role is :%d", __func__, report_role);
    }
}

void app_ibrt_voice_report_request_start_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    if (btservice_cfg.ux_media_player_support == false)
    {
        return;
    }
    bt_role_t report_role =  bts_bt_get_report_bt_role();

    if (report_role == BT_ROLE_PERIPHERAL)
    {
        if (voice_report_slave_request_start_handler)
        {
            voice_report_slave_request_start_handler();
        }
        app_ibrt_voice_report_info_t *voice_report_info = (app_ibrt_voice_report_info_t *)p_buff;
        app_ibrt_voice_tg_tick = voice_report_info->tg_tick;

        if (btservice_cfg.ux_interaction_support)
        {
            g_findme_fadein_vol = voice_report_info->vol;
        }
        //wake up btcore to protect software trigger procedure
        bt_drv_i2v_disable_sleep_for_bt_access();
#ifdef MEDIA_PLAYER_SUPPORT
        if(voice_report_info->aud_id == AUD_ID_BT_CALL_INCOMING_CALL)
        {
            media_playAudio_set_continous_prompt_env((AUD_ID_ENUM)voice_report_info->aud_id);
        }
#endif
        if (voice_report_info->aud_id == (uint32_t)retrigger_prompt_id)
        {
            btservice_to_audio_manager_sendrequest_need_callback(APP_BT_STREAM_MANAGER_STOP,
                                    BT_STREAM_MEDIA,
                                    BT_DEVICE_ID_1,
                                    0,
                                    ( uint32_t )app_ibrt_if_voice_report_force_audio_retrigger_hander,
                                    retrigger_prompt_id);
        }
        else
        {
            LOG_I("%s aud id:%d", __func__,voice_report_info->aud_id);
            btservice_trigger_media_play((AUD_ID_ENUM)voice_report_info->aud_id, 0, voice_report_info->aud_pram);
        }
    }
    else
    {
        LOG_I("%s role is :%d", __func__, report_role);
    }
}

bool app_ibrt_voice_report_is_me(uint32_t voice_chnlsel)
{
    bool is_me = true;
    uint32_t audio_chnl_sel = bts_bt_if_get_audio_chnl_sel();
    switch ((bt_audio_channel_select_t)audio_chnl_sel)
    {
        case BT_AUDIO_CHANNEL_SELECT_LCHNL:
            if (IS_PROMPT_CHNLSEl_RCHNL(voice_chnlsel)){
                is_me = false;
            }
            break;
        case BT_AUDIO_CHANNEL_SELECT_RCHNL:
            if (IS_PROMPT_CHNLSEl_LCHNL(voice_chnlsel)){
                is_me = false;
            }
            break;
        default:
            break;
    }
    return is_me;
}

void app_ibrt_if_register_retrigger_prompt_id(uint16_t prompt_id)
{
    retrigger_prompt_id = (AUD_ID_ENUM)prompt_id;
}

#endif
