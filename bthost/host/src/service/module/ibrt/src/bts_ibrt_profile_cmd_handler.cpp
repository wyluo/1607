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
#include <stdio.h>
#include <string.h>
#include "hal_timer.h"
#include "app_bt.h"
#include "app_a2dp.h"
#include "l2cap_api.h"
#include "bt_if.h"
#include "bluetooth_bt_api.h"
#include "bts_ibrt_profile_cmd_handler.h"
#include "bts_tws_ctrl_thread.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "audio_policy.h"
#include "audio_trigger_common.h"
#include "app_tws_ibrt_audio_analysis.h"
#include "besux_cfg.h"
#include "a2dp_decoder.h"
#include "app_bt_media_manager.h"
#include "bt_drv_interface.h"
#include "bts_bt_conn.h"
#include "bts_ibrt_conn.h"
#include "bts_tws_api.h"
#include "bts_core_if.h"
#include "bthost_logger.h"

/*****************************************************************************
 Prototype    : app_ibrt_sync_a2dp_status
 Description  : sync a2dp status
 Input        :
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_a2dp_status(ibrt_mobile_info_t *p_mobile_info)
{
    LOG_D("ibrt_core:%s",__func__);
    ibrt_a2dp_status_t ibrt_a2dp_status = {0};
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_mobile_info->mobile_addr);
    app_ibrt_sync_a2dp_status_set(&p_mobile_info->mobile_addr, true);
    ibrt_a2dp_status.mobile_addr = p_mobile_info->mobile_addr;
    bta_tws_ibrt_a2dp_sync_get_status(device_id, &ibrt_a2dp_status);
    bts_tws_ctrl_send_cmd(APP_TWS_CMD_A2DP_STATUS_SYNC, (uint8_t*)&ibrt_a2dp_status, sizeof(ibrt_a2dp_status_t));
}
/*****************************************************************************
 Prototype    : app_ibrt_sync_a2dp_send_status
 Description  : a2dp send status to peer headset
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_a2dp_send_status(uint8_t *p_buff, uint16_t length)
{
    POSSIBLY_UNUSED ibrt_a2dp_status_t *p_ibrt_a2dp_status = (ibrt_a2dp_status_t *)p_buff;
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_A2DP_STATUS_SYNC, p_buff, length);
    LOG_D("ibrt_core:sync a2dp send_status completed type:%d samplerate:%d stream_state:%d localVolume:%d\n", \
          p_ibrt_a2dp_status->codec.codec_type, \
          p_ibrt_a2dp_status->codec.sample_rate, \
          p_ibrt_a2dp_status->state, \
          p_ibrt_a2dp_status->localVolume);
}
/*****************************************************************************
 Prototype    : app_ibrt_sync_a2dp_send_status_handler
 Description  : sync a2dp handler
 Input        : uint8_t *p_buff
                uint32_t length
 Output       : None
 Return Value : static
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_a2dp_send_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_a2dp_status_t *p_ibrt_a2dp_status = (ibrt_a2dp_status_t *)p_buff;
    ibrt_a2dp_status_t curr_ibrt_a2dp_status = {0};
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_ibrt_a2dp_status->mobile_addr);
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_ibrt_a2dp_status->mobile_addr);
    bool a2dp_state_not_receied = false;
    if (p_mobile_info && device_id != BT_DEVICE_INVALID_ID)
    {
        p_mobile_info->a2dp_codec  = p_ibrt_a2dp_status->codec;;
        if (!p_mobile_info->p_mobile_a2dp_profile)
        {
            p_mobile_info->p_mobile_a2dp_profile = (void *)bta_a2dp_get_field(device_id, BT_A2DP_GET_STREAM_STATE);
        }
        a2dp_state_not_receied = p_mobile_info->waiting_sync_mask & BT_WAITING_SYNC_A2DP_STATE;
        if(!a2dp_state_not_receied)
        {
            bta_tws_ibrt_a2dp_sync_get_status(device_id, &curr_ibrt_a2dp_status);
            p_ibrt_a2dp_status->state = curr_ibrt_a2dp_status.state;
        }
        bta_tws_ibrt_a2dp_sync_set_status(device_id, p_ibrt_a2dp_status);
        p_mobile_info->waiting_sync_mask &= ~BT_WAITING_SYNC_A2DP_STATE;
        if (p_ibrt_a2dp_status->state == BT_A2DP_STREAM_STATE_STREAMING)
        {
            btif_a2dp_sync_avdtp_streaming_state(&p_mobile_info->mobile_addr);
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_A2DP, true);
        }

        LOG_I("ibrt_core:sync a2dp status completed type:%d samplerate:%d localVolume:%d stream_state:%d,mask:%x\n", \
              p_ibrt_a2dp_status->codec.codec_type, \
              p_ibrt_a2dp_status->codec.sample_rate, \
              p_ibrt_a2dp_status->localVolume, \
              p_ibrt_a2dp_status->state,
              p_mobile_info->waiting_sync_mask);

        curr_ibrt_a2dp_status.mobile_addr = p_ibrt_a2dp_status->mobile_addr;
        bta_tws_ibrt_a2dp_sync_get_status(device_id, &curr_ibrt_a2dp_status);
    }
    else
    {
        LOG_I("ibrt_core:sync a2dp status no mobile found");
    }
    curr_ibrt_a2dp_status.triggerStatus = app_bt_stream_trigger_stauts_get();
    bts_tws_ctrl_send_rsp((uint16_t)APP_TWS_CMD_A2DP_STATUS_SYNC, \
                      rsp_seq, \
                      (uint8_t *)&curr_ibrt_a2dp_status, \
                      sizeof(ibrt_a2dp_status_t));
}
/*****************************************************************************
 Prototype    : app_ibrt_sync_a2dp_rsp_timeout_handler
 Description  : sync a2dp rsp timeout handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_a2dp_send_status_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_a2dp_status_t *p_ibrt_a2dp_status = (ibrt_a2dp_status_t *)p_buff;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_ibrt_a2dp_status->mobile_addr);

    LOG_I("ibrt_core:%s",__func__);

    app_ibrt_sync_a2dp_status_set(&p_mobile_info->mobile_addr,false);
}
/*****************************************************************************
 Prototype    : app_ibrt_sync_a2dp_send_status_rsp_handler
 Description  : set codec type rsp handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void  app_ibrt_sync_a2dp_send_status_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_a2dp_status_t *p_rmt_ibrt_a2dp_status = (ibrt_a2dp_status_t *)p_buff;
    ibrt_a2dp_status_t ibrt_a2dp_status;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_rmt_ibrt_a2dp_status->mobile_addr);
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_rmt_ibrt_a2dp_status->mobile_addr);
    if (p_mobile_info && device_id != BT_DEVICE_INVALID_ID)
    {
        bta_tws_ibrt_a2dp_sync_get_status(device_id, &ibrt_a2dp_status);
        LOG_I("sync a2dp status rsp, state[%d/%d] codec[%d/%d] Volume[%d/%d], triStatus[%d/%d]", \
               ibrt_a2dp_status.state, p_rmt_ibrt_a2dp_status->state, \
               ibrt_a2dp_status.codec.codec_type, p_rmt_ibrt_a2dp_status->codec.codec_type, \
               ibrt_a2dp_status.localVolume, p_rmt_ibrt_a2dp_status->localVolume, \
               ibrt_a2dp_status.triggerStatus, p_rmt_ibrt_a2dp_status->triggerStatus);
        if (ibrt_a2dp_status.codec.codec_type != p_rmt_ibrt_a2dp_status->codec.codec_type \
            && app_bt_is_a2dp_connected(device_id))
        {
            // codec type maybe not enough for sync a2dp status
            // LOG_I("ibrt_a2dp_status codec_type mismatch need resync: %d",ibrt_a2dp_status.codec.codec_type);
            // app_ibrt_sync_a2dp_status(p_mobile_info);
            p_mobile_info->tx_profile_update &= ~BTIF_APP_A2DP_PROFILE_ID;
            app_ibrt_send_profile_data(p_mobile_info, BTIF_APP_A2DP_PROFILE_ID, false);
            if (app_ibrt_basic_profiles_established(p_mobile_info))
            {
                app_ibrt_conn_send_mobile_msg(&p_mobile_info->mobile_addr, EVT_MOBILE_PROFILE_CHANGED, BTIF_BEC_NO_ERROR, 0);
            }
            LOG_I("ibrt_a2dp_status codec_type mismatch need exchanged profile!: %d",ibrt_a2dp_status.codec.codec_type);
        }
        else
        {
            if (ibrt_a2dp_status.state == BT_A2DP_STREAM_STATE_STREAMING \
                && device_id == app_bt_audio_get_curr_playing_a2dp())
            {
                if ((app_bt_stream_trigger_stauts_get() != BT_STREAM_TRIGGER_STATUS_INIT) &&
                    (app_bt_stream_trigger_stauts_get() != BT_STREAM_TRIGGER_STATUS_WAIT) &&
                    ((p_rmt_ibrt_a2dp_status->triggerStatus == BT_STREAM_TRIGGER_STATUS_INIT) ||
                    (p_rmt_ibrt_a2dp_status->triggerStatus == BT_STREAM_TRIGGER_STATUS_NULL)))
                {
                    uint32_t analysis_interval = app_tws_ibrt_audio_analysis_interval_get();
                    if (analysis_interval > 3)
                    {
                        app_tws_ibrt_audio_analysis_start(analysis_interval - 3, AUDIO_ANALYSIS_CHECKER_INTERVEL_INVALID);
                    }
                    app_ibrt_cmd_need_retrigger_handler(0, NULL, 0);
                }
                bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_A2DP, true);
            }
            //DUMP8_I(p_mobile_info->mobile_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
            app_ibrt_sync_a2dp_status_set(&p_mobile_info->mobile_addr,false);
            /**
             * @weakgroup sync audio focus again
             */
            LOG_I("ibrt_core:sync a2dp status complete");
            struct BT_DEVICE_T *curr_device = NULL;
            for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
            {
                curr_device = app_bt_get_device(i);
                if (app_ibrt_sync_a2dp_status_onprocess(&curr_device->remote))
                {
                    LOG_I("ibrt_core:wait d%d sync a2dp status complete", i);
                    return;
                }
            }
            // All device sync a2dp status complete, sync audio focus again.
            app_bt_audio_handle_profile_exchanged_done();
        }
    }
    else
    {
        LOG_I("ibrt_core:sync a2dp status rsp no mobile found");
    }
}

void app_ibrt_sync_avrcp_status(ibrt_mobile_info_t *p_mobile_info)
{
    LOG_I("ibrt_core:%s",__func__);
    ibrt_avrcp_status_t ibrt_avrcp_status = {0};
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_mobile_info->mobile_addr);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    ibrt_avrcp_status.mobile_addr = p_mobile_info->mobile_addr;
    ibrt_avrcp_status.volume_report = curr_device->volume_report;
    ibrt_avrcp_status.abs_volume = a2dp_abs_volume_get((enum BT_DEVICE_ID_T)device_id);
    ibrt_avrcp_status.avrcp_play_status = app_bt_get_device(device_id)->avrcp_playback_status;
    LOG_I("ibrt_core:%s volume :0x%d avrcp_play_status:%d",__func__, ibrt_avrcp_status.abs_volume, ibrt_avrcp_status.avrcp_play_status);
    bts_tws_ctrl_send_cmd(APP_TWS_CMD_AVRCP_STATUS_SYNC, (uint8_t*)&ibrt_avrcp_status, sizeof(ibrt_avrcp_status));
}

void app_ibrt_sync_avrcp_send_status(uint8_t *p_buff, uint16_t length)
{
    POSSIBLY_UNUSED ibrt_avrcp_status_t *ibrt_avrcp_status = (ibrt_avrcp_status_t *)p_buff;
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_AVRCP_STATUS_SYNC, p_buff, length);
    LOG_I("ibrt_core:sync avrcp send_status volume 0x%d %d", ibrt_avrcp_status->abs_volume, ibrt_avrcp_status->avrcp_play_status);
}

void app_ibrt_sync_avrcp_send_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_avrcp_status_t *p_ibrt_avrcp_status = (ibrt_avrcp_status_t *)p_buff;
    ibrt_avrcp_status_t curr_ibrt_avrcp_status = {0};
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_ibrt_avrcp_status->mobile_addr);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_ibrt_avrcp_status->mobile_addr);
    bool volume_not_received = p_mobile_info->waiting_sync_mask & BT_WAITING_SYNC_AVRCP_VOLUME;
    bool play_status_not_reveived = p_mobile_info->waiting_sync_mask & BT_WAITING_SYNC_AVRCP_PLAY_STATUS;
    bool report_not_received = p_mobile_info->waiting_sync_mask & BT_WAITING_SYNC_AVRCP_VOLUME;

    if (curr_device == NULL || curr_device->avrcp_conn_flag == false)
    {
        LOG_I("%s error device %p avrcp_on %d", __func__, curr_device, curr_device ? curr_device->avrcp_conn_flag : 0);
        return;
    }
    if (play_status_not_reveived && curr_device->avrcp_playback_status != p_ibrt_avrcp_status->avrcp_play_status)
    {
        LOG_I("%s avrcp_report remote 0x%x local 0x%x", __func__, p_ibrt_avrcp_status->avrcp_play_status, curr_device->avrcp_playback_status);
        curr_device->avrcp_playback_status = p_ibrt_avrcp_status->avrcp_play_status;
        app_bt_audio_event_handler(device_id, APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_MOCK, curr_device->avrcp_playback_status);
    }
    if(report_not_received)
    {
        curr_device->volume_report = p_ibrt_avrcp_status->volume_report;
    }
    if(volume_not_received)
    {
        audio_player_restore_volume((uint8_t *)&curr_device->remote);
        a2dp_volume_set(device_id, p_ibrt_avrcp_status->abs_volume);
    }
    curr_ibrt_avrcp_status.mobile_addr = p_ibrt_avrcp_status->mobile_addr;
    curr_ibrt_avrcp_status.abs_volume = a2dp_abs_volume_get((enum BT_DEVICE_ID_T)device_id);
    curr_ibrt_avrcp_status.volume_report = curr_device->volume_report;
    curr_ibrt_avrcp_status.avrcp_play_status = app_bt_get_device(device_id)->avrcp_playback_status;
    p_mobile_info->waiting_sync_mask &= ~(BT_WAITING_SYNC_AVRCP_VOLUME|BT_WAITING_SYNC_AVRCP_PLAY_STATUS|BT_WAITING_SYNC_AVRCP_REPORT);
    LOG_I("%s volume:%d,volume_report remote 0x%x,mask:%x", __func__, curr_ibrt_avrcp_status.abs_volume,
           curr_ibrt_avrcp_status.volume_report, p_mobile_info->waiting_sync_mask);
    bts_tws_ctrl_send_rsp((uint16_t)APP_TWS_CMD_AVRCP_STATUS_SYNC, \
                      rsp_seq, \
                      (uint8_t *)&curr_ibrt_avrcp_status, \
                      sizeof(ibrt_avrcp_status_t));
}

void app_ibrt_sync_avrcp_send_status_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_avrcp_status_t *p_ibrt_avrcp_status = (ibrt_avrcp_status_t *)p_buff;
    POSSIBLY_UNUSED uint8_t device_id = btif_me_get_device_id_from_addr(&p_ibrt_avrcp_status->mobile_addr);

    LOG_I("ibrt_core:%s d(%d)",__func__, device_id);

    return;
}

void  app_ibrt_sync_avrcp_send_status_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_avrcp_status_t *p_rmt_ibrt_avrcp_status = (ibrt_avrcp_status_t *)p_buff;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_rmt_ibrt_avrcp_status->mobile_addr);
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_rmt_ibrt_avrcp_status->mobile_addr);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (p_mobile_info && device_id != BT_DEVICE_INVALID_ID && curr_device != NULL)
    {
        LOG_I("sync avrcp status rsp, status[%d/%d],report:[0x%x/0x%x],volume[%d/%d]", \
               curr_device->avrcp_playback_status, p_rmt_ibrt_avrcp_status->avrcp_play_status, \
               curr_device->volume_report, p_rmt_ibrt_avrcp_status->volume_report, \
               curr_device->a2dp_current_abs_volume, p_rmt_ibrt_avrcp_status->abs_volume);
    }
    else
    {
        LOG_I("ibrt_core:sync avrcp status rsp no mobile found");
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_sync_hfp_send_status
 Description  : ibrt set hfp volume cmd to peer headset
 Input        : uint8_t hfp_volume
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_hfp_send_status(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_HFP_STATUS_SYNC, p_buff, length);
    LOG_D("ibrt_core:hfp_status_sync volume:%d\n", p_buff[1]);
}

/*****************************************************************************
 Prototype    : app_ibrt_sync_hfp_status
 Description  : sync hfp status
 Input        :
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_hfp_status_v2(ibrt_mobile_info_t *p_mobile_info, uint8_t sync_ctx)
{
    LOG_D("ibrt_core:%s",__func__);
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }

    if (p_mobile_info)
    {
        ibrt_hfp_status_t ibrt_hfp_status;
        uint8_t device_id = btif_me_get_device_id_from_addr(&p_mobile_info->mobile_addr);
        btservice_sync_get_hfp_status(device_id, &ibrt_hfp_status);
        ibrt_hfp_status.sync_ctx = sync_ctx;
        ibrt_hfp_status.mobile_addr = p_mobile_info->mobile_addr;
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_HFP_STATUS_SYNC, \
                          (uint8_t*)&ibrt_hfp_status, \
                          sizeof(ibrt_hfp_status_t));
    }
    else
    {
        LOG_D("ibrt_core:sync hfp status no mobile found");
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_sync_hfp_send_status_handler
 Description  : set hfp volume handler
 Input        : uint8_t *p_buff
                uint32_t length
 Output       : None
 Return Value : static
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_hfp_send_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }
    ibrt_hfp_status_t curr_ibrt_hfp_status = {0};
    ibrt_hfp_status_t *p_rmt_ibrt_hfp_status = (ibrt_hfp_status_t *)p_buff;
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_rmt_ibrt_hfp_status->mobile_addr);
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_rmt_ibrt_hfp_status->mobile_addr);
    bool volume_not_received = false;
    bool codec_not_received = false;
    if (p_mobile_info)
    {
        volume_not_received = p_mobile_info->waiting_sync_mask & BT_WAITING_SYNC_HFP_VOLUME;
        codec_not_received = p_mobile_info->waiting_sync_mask & BT_WAITING_SYNC_HFP_CODEC;
        btservice_sync_get_hfp_status(device_id, &curr_ibrt_hfp_status);
        LOG_I("ibrt_core0:waiting_sync_mask:%x",p_mobile_info->waiting_sync_mask);
        if(!volume_not_received)
        {
            p_rmt_ibrt_hfp_status->localVolume = curr_ibrt_hfp_status.localVolume;
        }
        if(!codec_not_received)
        {
            p_rmt_ibrt_hfp_status->codec_type = curr_ibrt_hfp_status.codec_type;
        }
        if (bts_bt_sink_conn_get_ibrt_role(&p_rmt_ibrt_hfp_status->mobile_addr) == BT_IBRT_SLAVE)
        {
            p_mobile_info->is_waiting_for_hfp_status_from_master = false;
            LOG_I("ibrt_core:%s localVolume %d", __func__, p_rmt_ibrt_hfp_status->localVolume);
            btservice_sync_set_hfp_status(btif_me_get_device_id_from_addr(&p_rmt_ibrt_hfp_status->mobile_addr),p_rmt_ibrt_hfp_status);
            p_mobile_info->waiting_sync_mask &= ~(BT_WAITING_SYNC_HFP_VOLUME | BT_WAITING_SYNC_HFP_CODEC);
            LOG_I("ibrt_core:waiting_sync_mask:%x",p_mobile_info->waiting_sync_mask);
        }
        btservice_sync_get_hfp_status(device_id, &curr_ibrt_hfp_status);
        curr_ibrt_hfp_status.mobile_addr = p_rmt_ibrt_hfp_status->mobile_addr;
      	curr_ibrt_hfp_status.sync_ctx = HFP_SYNC_CTX_PROFILE_TXDONE;
        tws_ctrl_send_rsp(APP_TWS_CMD_HFP_STATUS_SYNC, rsp_seq, (uint8_t *)&curr_ibrt_hfp_status, sizeof(ibrt_hfp_status_t));
    }
    else
    {
        LOG_I("ibrt_core:sync hfp status no rsp mobile found");
    }
}

#ifdef BT_HFP_SUPPORT
/*****************************************************************************
 Prototype    : app_ibrt_sync_hfp_send_status_rsp_timeout_handler
 Description  : set hfp volume rsp timeout handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_hfp_send_status_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("ibrt_core:%s",__func__);
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }
    hfp_ibrt_sync_status_sent_callback();
}

/*****************************************************************************
 Prototype    : app_ibrt_sync_hfp_send_status_rsp_handler
 Description  : set hfp volume rsp handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_hfp_send_status_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_hfp_status_t *p_rmt_ibrt_hfp_status = (ibrt_hfp_status_t *)p_buff;
    ibrt_hfp_status_t ibrt_hfp_status = {0};
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_rmt_ibrt_hfp_status->mobile_addr);
    bool need_resync = false;
    if (device_id == BT_DEVICE_INVALID_ID || device_id >= BT_DEVICE_NUM)
    {
        LOG_I("acl is not exist,after recv hfp_sync_status");
        return;
    }

    hfp_ibrt_sync_get_status(device_id, &ibrt_hfp_status);

    LOG_I("ibrt_core:%s,volume[%d/%d],codec[%d,%d]", __func__, \
           ibrt_hfp_status.localVolume, p_rmt_ibrt_hfp_status->localVolume, \
           ibrt_hfp_status.codec_type, p_rmt_ibrt_hfp_status->codec_type);
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_rmt_ibrt_hfp_status->mobile_addr);
    if (p_mobile_info)
    {
        btservice_sync_get_hfp_status(device_id, &ibrt_hfp_status);

        if (ibrt_hfp_status.audio_state != p_rmt_ibrt_hfp_status->audio_state)
        {
            LOG_I("ibrt_hfp_status audio_state mismatch need resync");
            need_resync = true;
        }
        else if (ibrt_hfp_status.call_state != p_rmt_ibrt_hfp_status->call_state)
        {
            LOG_I("ibrt_hfp_status call_state mismatch need resync: %d",ibrt_hfp_status.call_state);
            need_resync = true;
        }
        else if (ibrt_hfp_status.callsetup_state != p_rmt_ibrt_hfp_status->callsetup_state)
        {
            LOG_I("ibrt_hfp_status callsetup_state mismatch need resync: %d",ibrt_hfp_status.callsetup_state);
            need_resync = true;
        }
        else if (ibrt_hfp_status.callhold_state != p_rmt_ibrt_hfp_status->callhold_state)
        {
            LOG_I("ibrt_hfp_status callhold_state mismatch need resync: %d",ibrt_hfp_status.callhold_state);
            need_resync = true;
        }
        else if (ibrt_hfp_status.localVolume != p_rmt_ibrt_hfp_status->localVolume)
        {
            LOG_I("ibrt_hfp_status volume mismatch need resync:%d",ibrt_hfp_status.localVolume);
            need_resync = true;
        }
        else
        {
            hfp_ibrt_sync_status_sent_callback();
        }

        if (need_resync)
        {
            app_ibrt_sync_hfp_status_v2(p_mobile_info, HFP_SYNC_CTX_PROFILE_TXDONE);
        }
    }
    else
    {
        LOG_I("ibrt_core:sync hfp status rsp no mobile found");
    }
}
#endif

/*****************************************************************************
 Prototype    : app_ibrt_data_exchange_done_handler
 Description  : profile data exchange rsp handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_data_exchange_done(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_PROFILE_DATA_EXCHANGE_DONE, p_buff, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_data_exchange_done_handler
 Description  : profile data exchange rsp handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_data_exchange_done_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    bt_bdaddr_t bdaddr;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    uint64_t peer_rx_profile_update = 0;

    memcpy((void *)&bdaddr,(void*)p_buff,sizeof(bt_bdaddr_t));
    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&bdaddr);

    if(p_mobile_info != NULL && p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE)
    {
        //when profile data exchange OK, resume mobile link tx silence
        //bt_drv_acl_tx_silence(p_mobile_info->mobile_conhandle, TX_SILENCE_OFF);
        memcpy(&peer_rx_profile_update, p_buff + sizeof(bt_bdaddr_t) + 1, sizeof(peer_rx_profile_update));
        if (p_buff[sizeof(bt_bdaddr_t)] == 0)
        {
            LOG_I("PROF:sync failed,try again %d", bdaddr.address[0]);
            p_mobile_info->tx_profile_update &= (~peer_rx_profile_update);
            app_ibrt_send_profile_data(p_mobile_info, peer_rx_profile_update, false);
            return;
        }
        p_mobile_info->rx_profile_update |= peer_rx_profile_update;
        LOG_I("PROF: exh profile done,tx_profile=0x%08x_%08x,rx_profile=0x%08x_%08x",
                (uint32_t)(p_mobile_info->tx_profile_update>>32), (uint32_t)(p_mobile_info->tx_profile_update&0xFFFFFFFF),
                (uint32_t)(p_mobile_info->rx_profile_update>>32), (uint32_t)(p_mobile_info->rx_profile_update&0xFFFFFFFF));

        app_ibrt_sync_profile_init_status(p_mobile_info, peer_rx_profile_update);

        if(peer_rx_profile_update & BTIF_APP_A2DP_PROFILE_ID)
        {
            p_mobile_info->a2dp_profile_exchanged = true;
        }
        if(peer_rx_profile_update & BTIF_APP_AVRCP_PROFILE_ID)
        {
            p_mobile_info->avrcp_profile_exchanged = true;
        }
        if(peer_rx_profile_update & BTIF_APP_HFP_PROFILE_ID)
        {
            p_mobile_info->hfp_profile_exchanged = true;
        }
        if ((p_mobile_info->tx_profile_update == p_mobile_info->rx_profile_update) && \
            ((p_mobile_info->tx_profile_update & p_mobile_info->basic_profiles) == p_mobile_info->basic_profiles) && \
            (p_mobile_info->tx_profile_update == p_mobile_info->mobile_constate) && \
            (bts_bt_sink_conn_profile_connecting(p_mobile_info) == false))
        {
            osTimerStop(p_mobile_info->wait_profile_ready_timer_id);
            app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr, EVT_DATA_EXCHANGE_COMPLETED, IBRT_UI_NO_ERROR, 0);
        }
        //if the exchanged profile include the spp profile, sync the rx tx credit
        //case: between the process of exchange profile, the earbuds received the spp data lead to
        //the difference of the txrx_credit between master and slave
        if(peer_rx_profile_update & BTIF_APP_SPP_MASK)
        {
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_TXRX_CREDIT, (uint8_t *)&bdaddr, sizeof(bt_bdaddr_t));
        }
    }
    else
    {
        LOG_I("no found mobile info,addr:");
        DUMP8_I(bdaddr.address, BT_ADDR_OUTPUT_PRINT_NUM);
    }
}


#define PROFILE_DATA_MIN_SIZE (10)

void app_tws_profile_data_sync(uint8_t *p_buff, uint16_t input_length)
{
    uint8_t send_data_buf[APP_TWS_IBRT_MAX_DATA_SIZE];
    uint32_t length = 0;
    uint8_t profile_flag = p_buff[6];
    uint64_t profile_id = 0;
    bt_bdaddr_t mobile_addr;

    memcpy(mobile_addr.address,p_buff,sizeof(bt_bdaddr_t));
    LOG_I("profile_data_sync addr:%02x:%02x:*:*:*:%02x",
        mobile_addr.address[0], mobile_addr.address[1], mobile_addr.address[5]);
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&mobile_addr);

    if (p_mobile_info == NULL) {
        LOG_D("%s: no mobile info", __func__);
        return;
    }

    profile_id = app_tws_profile_mapping_data_fragment(profile_flag);

    if (!(p_mobile_info->mobile_constate & profile_id))
    {
        LOG_I("error,mapping 0x%08x_%08x,profile 0x%08x_%08x disconnected",
                (uint32_t)(p_mobile_info->mobile_constate>>32), (uint32_t)(p_mobile_info->mobile_constate&0xFFFFFFFF),
                (uint32_t)(profile_id>>32), (uint32_t)(profile_id&0xFFFFFFFF));
        if(p_buff[7] == BT_RPOFILE_FINAL_FLAG)
        {
            send_data_buf[0] = p_buff[6];
            send_data_buf[1] = p_buff[7];
            memcpy(&send_data_buf[2],p_buff,sizeof(bt_bdaddr_t));
            send_data_buf[BTIF_BD_ADDR_SIZE+2] = IBRT_UI_STATUS_ERROR;
            length = BTIF_BD_ADDR_SIZE + 3;
            app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_PROFILE_DATA_EXCHANGE, send_data_buf, length);
        }

        if (p_mobile_info->tx_profile_update & profile_id)
        {
            p_mobile_info->tx_profile_update &= (~profile_id);
        }
        app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr, EVT_DATA_EXCHANGE_COMPLETED, IBRT_UI_STATUS_ERROR, 0);
        return;
    }

    //save profile flag and final flag
    send_data_buf[0] = p_buff[6];
    send_data_buf[1] = p_buff[7];
    length += 2;

    length += app_tws_profile_data_tx(p_mobile_info,profile_flag, &send_data_buf[length],sizeof(send_data_buf) - length);

    if (length == 2) {
        LOG_I("%s profile data not valid, skip", __func__);
        return;
    }

    if(p_buff[7] == BT_RPOFILE_FINAL_FLAG)
    {
        length += app_tws_profile_data_master_sync_nvrecord(p_mobile_info, &send_data_buf[length], sizeof(send_data_buf) - length);
    }

    if (length < PROFILE_DATA_MIN_SIZE)
    {
        if (send_data_buf[1] != BT_RPOFILE_FINAL_FLAG)
        {
            LOG_I("%s profile data too short %d, not final flag", __func__, length);
            return;
        }
        else
        {
            send_data_buf[0] = 0x00;
            LOG_I("%s profile data too short %d", __func__, length);
        }
    }

    RUNTIME_ASSERT(length <= sizeof(send_data_buf), "send_data_buf tx=%d",length);
    //DUMP8_I(send_data_buf,length>20?20:length);
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_PROFILE_DATA_EXCHANGE, send_data_buf, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_profile_data_exchange_handler
 Description  : handle profile data exchange function
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_profile_data_exchange_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    bt_bdaddr_t bdaddr;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    uint8_t exchange_done_res[15] = {0};
    bool final_profile = (p_buff[1] == BT_RPOFILE_FINAL_FLAG);
    bool ibrt_connected = false;

    //save bd adress of mobile
    memcpy(&bdaddr.address[0],p_buff+2,BTIF_BD_ADDR_SIZE);
    LOG_I("ibrt_core:slave receive addr: %02x:%02x:*:*:*:%02x", \
            bdaddr.address[0], bdaddr.address[1], bdaddr.address[5]);

    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&bdaddr);
    if (p_mobile_info == NULL)
    {
        /*
         * Receive exchange profile callback before than ibrt snooped msg
        */
        LOG_I("ibrt_core:receive profile %d before snooped connected", p_buff[0]);
        uint64_t rx_profile = app_tws_profile_mapping_data_fragment(p_buff[0]);
        memcpy((uint8_t *)&exchange_done_res[0], (uint8_t *)&bdaddr, BD_ADDR_LEN);
        exchange_done_res[BD_ADDR_LEN] = 0;
        memcpy(&exchange_done_res[BD_ADDR_LEN+1], (uint8_t *)&rx_profile, sizeof(uint64_t));
        tws_ctrl_send_cmd(APP_TWS_CMD_PROFILE_DATA_EXCHANGE_DONE, (uint8_t *)&exchange_done_res[0], sizeof(exchange_done_res));
        return;
    }
    if(length == (BTIF_BD_ADDR_SIZE + 3) && final_profile && p_buff[BTIF_BD_ADDR_SIZE+2] == IBRT_UI_STATUS_ERROR)
    {
        LOG_I("Final profile sync failed,profile_flag:%x", p_buff[0]);
        return;
    }

    if (final_profile)
    {
        length -= app_tws_profile_data_slave_save_nvrecord(p_buff, length);
    }
    bes_bt_osapi_lock_stack();
    bool is_new_prof = app_tws_profile_data_save_temporarily(p_mobile_info, p_buff, length);
    bes_bt_osapi_unlock_stack();
    ibrt_connected = (p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE);
    LOG_I("ibrt_core:rx com = %d,%d,%d", final_profile, ibrt_connected, is_new_prof);

    if (ibrt_connected)
    {
        if (is_new_prof)
        {
            for (int i = 0; i < BT_DEVICE_NUM; i += 1) // boost frequency if any device in music streaming
            {
                if (bt_media_is_media_active_by_device(BT_STREAM_MUSIC, i))
                {
                    if (!a2dp_audio_sysfreq_boost_running())
                    {
                        a2dp_audio_sysfreq_boost_start(50);
                    }
                }
            }

            if (p_mobile_info->p_mobile_remote_dev == NULL)
            {
                p_mobile_info->p_mobile_remote_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->ibrt_conhandle);
                RUNTIME_ASSERT(p_mobile_info->p_mobile_remote_dev != NULL,"ibrt slave restore fail");
            }

            bes_bt_osapi_lock_stack();
            app_tws_profile_rx_parse(p_mobile_info);
            bes_bt_osapi_unlock_stack();

            app_tws_profile_resume_a2dp_hfp(p_mobile_info);
        }

        memcpy((uint8_t *)&exchange_done_res[0], (uint8_t *)&bdaddr, BD_ADDR_LEN);
        exchange_done_res[BD_ADDR_LEN] = 1;
        memcpy(&exchange_done_res[BD_ADDR_LEN+1], (uint8_t *)&(p_mobile_info->rx_profile_update), sizeof(p_mobile_info->rx_profile_update));
        tws_ctrl_send_cmd(APP_TWS_CMD_PROFILE_DATA_EXCHANGE_DONE, (uint8_t *)&exchange_done_res[0], sizeof(exchange_done_res));
        if (p_mobile_info->rx_profile_update & BTIF_APP_A2DP_PROFILE_ID)
        {
            p_mobile_info->a2dp_profile_exchanged = true;
        }
        if (p_mobile_info->rx_profile_update & BTIF_APP_AVRCP_PROFILE_ID)
        {
            p_mobile_info->avrcp_profile_exchanged = true;
        }
        if (p_mobile_info->rx_profile_update & BTIF_APP_HFP_PROFILE_ID)
        {
            p_mobile_info->hfp_profile_exchanged = true;
        }
        //free exchange rx profile data
        app_tws_profile_data_rx_buf_free(p_mobile_info);
        app_tws_profile_data_rx_buf_init(p_mobile_info);
        p_mobile_info->tx_profile_update |= p_mobile_info->rx_profile_update;
        p_mobile_info->rx_profile_update = 0;

        if (final_profile)
        {
            bts_ibrt_conn_set_exchange_profile_complete(&p_mobile_info->mobile_addr);

            ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
            if(p_ibrt_ctrl->custom_config.lowlayer_monitor_enable)
            {
                btif_me_set_link_lowlayer_monitor(bes_bt_get_remote_dev_by_handle(p_mobile_info->ibrt_conhandle), \
                                                FLAG_START_DATA, \
                                                p_ibrt_ctrl->custom_config.llmonitor_report_format, \
                                                p_ibrt_ctrl->custom_config.llmonitor_report_count, \
                                                0);
            }

            app_tws_set_ibrt_slave_sniff_timer_info(p_mobile_info);
            app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr,EVT_DATA_EXCHANGE_COMPLETED, IBRT_UI_NO_ERROR, 0);
        }
    }

    LOG_I("ibrt_core:profile exchaned 1=%d", p_mobile_info->profile_exchanged);
}

/*****************************************************************************
 Prototype    : app_ibrt_profile_data_req_handler
 Description  : app ibrt profile data request handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/1
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_profile_data_req_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    bt_bdaddr_t *p_mobile_addr = (bt_bdaddr_t*)p_buff;

    if (bts_bt_sink_conn_get_ibrt_role(p_mobile_addr) == BT_IBRT_MASTER)
    {
        ibrt_mobile_info_t* mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
        app_ibrt_send_profile_data(mobile_info, mobile_info->mobile_constate, true);
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_send_profile_data_req
 Description  : app ibrt send profile data request
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/1
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_send_profile_data_req(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_PROFILE_DATA_REQ, NULL, 0);
}
