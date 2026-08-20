/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_codec.h"
#include "audioflinger.h"

#include "walkie_talkie_config.h"
#include "walkie_talkie.h"
#include "walkie_talkie_build_network.h"
#include "app_bt_media_manager.h"
#include "walkie_talkie_dbg.h"
#include "walkie_talkie_audio.h"
#include "walkie_talkie_utils.h"
#include "walkie_talkie_unit_test.h"
#include "walkie_talkie_full_dup_audio.h"
#include "walkie_talkie_neighbor_list.h"
#include "walkie_talkie_network_addr.h"
#include "walkie_talkie_route.h"
#include "walkie_talkie_trans_audio_buff.h"
#include "walkie_talkie_test.h"
#include "hwtimer_list.h"
#include "bt_drv_interface.h"
#include "gapm_le_msg.h"

#ifdef WT_SUB_NETWORK_ENABLE
#include "walkie_talkie_group.h"
#endif
#include "walkie_talkie_ticks.h"
#include "audio_player_adapter.h"

#define WT_GET_BIT(data, bit)              (data & (1<<bit))
#define WT_SET_BIT(data, bit)              (data |= 1<<(bit))
#define WT_CLEAN_BIT(data, bit)            (data &= (~(1<<(bit))))

// TODO_LIST:
// 1. How to stop media streaming when power off -> sync lost
static int8_t wt_siganl_strength_window_top = -75;
static int8_t wt_siganl_strength_window_bottom = -80;
static uint8_t wt_dev_active_disc_nums = 3;
static uint8_t dev_disconn_count[WALKIE_DEVICE_MAX] = {0};
static bool wt_active_link_logic = true;

// Walkie-Talkie Service

// PA ADV + PASSIVE SCAN + ACTIVE SCAN  + (9 Sync)    = 12 Activity
uint8_t wt_evt_flag[16]={0};
WT_LINK_STATUS_REPORT_HANDLER_T walkie_talkie_custom_link_status_cb = NULL;
uint8_t walkie_mute_nums[WALKIE_DEVICE_MAX] = {0};
#define WT_EVT_FLAG_SET(x) wt_evt_flag[x] = 20
#define WT_EVT_FLAG_CLR(x) (--wt_evt_flag[x])
#define WT_EVT_FLAG_RES(x) (wt_evt_flag[x])
#define BLE_ACTV_TO_DEVICE_ID(ACTV_IDX)      ((ACTV_IDX) - WALKIE_DEVICE_ID_BASE)
#define BLE_DEVICE_ID_TO_ACTV_IDX(device_id)  ((device_id) + WALKIE_DEVICE_ID_BASE)
typedef enum
{
    WT_MIC_STATE_CLOSED,
    WT_MIC_STATE_OPENED,
} WT_MIC_STATE_E;

typedef struct
{
    ///
    uint8_t work_mode;
    ///walkie_talkie mic state
    WT_MIC_STATE_E micState;
    ///
    walkie_talkie_evt_cbs wt_srv_evt_cb;
    ///playback volume
    int8_t volume;

    bool is_speaking;
    /// speaking user count
    uint8_t speaker_count;
    //
    uint16_t speaker_bit_map;
    //
    bool update_flag;
    //
    bool is_recv_audio;
    //
    uint8_t is_send_confirm;
    uint8_t self_short_addr;
    uint16_t filter_addr_list;
    list_t* resync_device_list;
    uint8_t all_status;
} WALKIE_TALKIE_CTXT_T;

static uint16_t walkie_talkie_link_map[WALKIE_DEVICE_MAX] = {0};

static WALKIE_TALKIE_CTXT_T walkie_talkie_ctx =
{
    .micState                = WT_MIC_STATE_CLOSED,
    .is_speaking             = false,
    .speaker_count           = 0,
    .speaker_bit_map         = 0,
    .update_flag             = false,
    .is_recv_audio           = false,
    .is_send_confirm         = false,
    .filter_addr_list        = 0,
    .all_status              = 0,
};

static inline uint8_t walkie_get_mute_count(uint8_t short_addr)
{
    uint8_t mute_count = walkie_mute_nums[short_addr];
    LOG_I("W-T-M:%d %d", short_addr, walkie_mute_nums[short_addr]);
    walkie_mute_nums[short_addr] = 0;
    return mute_count;
}

static uint8_t dev_add_path_count[WALKIE_DEVICE_MAX] = {0};
static walkie_talkie_add_path_t add_path_param ={
    .wt_add_path_bottom = 20,
    .wt_add_path_top = 40,
    .wt_add_path_count = 3,
};

void walkie_talkie_set_add_path_buttom(walkie_talkie_add_path_t *para)
{
    add_path_param.wt_add_path_bottom = para->wt_add_path_bottom;
    add_path_param.wt_add_path_top = para->wt_add_path_top;
    add_path_param.wt_add_path_count = para->wt_add_path_count;
    memset(dev_add_path_count, 0, WALKIE_DEVICE_MAX);
    TRACE(0,"set add path param bottom=%d top=%d count =%d",
        add_path_param.wt_add_path_bottom, add_path_param.wt_add_path_top, add_path_param.wt_add_path_count);
}

static void wt_direct_dev_link_status_update(void *para)
{
#ifdef WT_ROUTE_ENABLE
    walkie_gap_data_t *p_remote_device_data;
    if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
    {
        p_remote_device_data = (walkie_gap_data_t*)para;
        if(p_remote_device_data->audio_src_id == 0xff)
        {
            p_remote_device_data->audio_src_id = wt_white_list_get_short_addr_by_addr(p_remote_device_data->addr);
        }
        if ((p_remote_device_data->audio_src_id == walkie_talkie_ctx.self_short_addr)
           ||(p_remote_device_data->audio_src_id > WALKIE_DEVICE_MAX))
        {
            return ;
        }

        if ((p_remote_device_data->reporting_rate > add_path_param.wt_add_path_top)
          || ((p_remote_device_data->reporting_rate > add_path_param.wt_add_path_bottom)
          && (dev_add_path_count[p_remote_device_data->audio_src_id]>= add_path_param.wt_add_path_count)))
        {
            if(walkie_route_add_item_entry(p_remote_device_data->audio_src_id,\
                                            p_remote_device_data->audio_src_id,\
                                            1,\
                                            BLE_ACTV_TO_DEVICE_ID(p_remote_device_data->actv_idx),\
                                            p_remote_device_data->reporting_rate))
            {
                //walkie_talkie_ctx.update_flag = true;
                dev_add_path_count[p_remote_device_data->audio_src_id] = 0;
                walkie_route_update_route_dest(wt_network_get_status()->member_id, wt_network_get_status()->group_status);
                WT_EVT_FLAG_SET(WT_ROUTE_EVT);
            }
         }
         else if (p_remote_device_data->reporting_rate > add_path_param.wt_add_path_bottom)
         {
             dev_add_path_count[p_remote_device_data->audio_src_id] ++;
         }
         else if (p_remote_device_data->reporting_rate <= add_path_param.wt_add_path_bottom)
         {
             dev_add_path_count[p_remote_device_data->audio_src_id] = 0;
         }
    }
#endif
}

void walkie_set_siganl_strength_window_top(int8_t value)
{
    wt_siganl_strength_window_top = value;
}

void walkie_set_siganl_strength_window_bottom(int8_t value)
{
    wt_siganl_strength_window_bottom = value;
}

void walkie_set_siganl_below_count(uint8_t value)
{
    wt_dev_active_disc_nums = value;
}

void walkie_config_active_link_logic(bool is_enable)
{
    wt_active_link_logic = is_enable;
}

void walkie_dev_quality_strength(uint8_t dev_count, walkie_talkie_dev_quality_strength_t *param)
{
    WT_NET_MEMBER_INFO *mem_info_dev = NULL;
    for(uint8_t i = 0; i < dev_count; i++)
    {
        LOG_I("W_T_S_Q:dev:%x, link=%d, s:%d, q=%d, f:%d",
                    param[i].short_addr, param[i].link_status, param[i].strength, param[i].quality, param[i].frame_rate);
        if ((!WT_GET_BIT(walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr], param[i].short_addr))
                 && ((param[i].strength > wt_siganl_strength_window_top)))
        {
            mem_info_dev = wt_network_get_member_info_by_short_addr(param[i].short_addr);
            if(mem_info_dev && mem_info_dev->belong_same_net)
            {
                dev_disconn_count[param[i].short_addr] = 0;
                WT_SET_BIT(walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr], param[i].short_addr);
            }
        }
        else if (WT_GET_BIT(walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr], param[i].short_addr)
                 && (param[i].strength < wt_siganl_strength_window_bottom))
        {
            WT_CLEAN_BIT(walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr], param[i].short_addr);            
        }
#if WT_GAP_UNIT_TEST
        if(wt_test_net_tope(param[i].short_addr)==false)
        {
            WT_CLEAN_BIT(walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr], param[i].short_addr);
            continue;
        }
#endif
        if (WT_GET_BIT(walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr], param[i].short_addr) &&
            WT_GET_BIT(walkie_talkie_link_map[param[i].short_addr], walkie_talkie_ctx.self_short_addr))
        {
            if (param[i].link_status == WT_NOT_LINK || param[i].link_status == WT_INDIRECT_LINK)
            {
                mem_info_dev = wt_network_get_member_info_by_short_addr(param[i].short_addr);
                DUMP8("%02x ", param[i].addr, 6);
                TRACE(0,"create sync short_addr=%d", param[i].short_addr);
                walkie_per_sync_start(mem_info_dev->addr);
            }
        }
        else
        {
            if (param[i].link_status == WT_DIRECT_LINK)
            {
                dev_disconn_count[param[i].short_addr]++;
                if(dev_disconn_count[param[i].short_addr] >= wt_dev_active_disc_nums)
                {
                    TRACE(0,"sync stop my_map=%u,re_map=%u,i=%d", \
                        walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr],walkie_talkie_link_map[param[i].short_addr],param[i].short_addr);
                    DUMP8("%02x ", walkie_talkie_link_map, 10);
                    mem_info_dev = wt_network_get_member_info_by_short_addr(param[i].short_addr);
                    walkie_per_sync_stop(mem_info_dev->actv_idx);
                    dev_disconn_count[param[i].short_addr] = 0;
                }
            }
        }
    }
}

//no public
static void walkie_report_rate_handler(void *param)
{
    static uint8_t count = 0;
    static uint8_t route_count = 0;
    uint8_t store_dev_num = 0;
    uint32_t currt_time = 0;
    static uint32_t last_timer_irq = 0;
    uint32_t diff_time = 0;
    walkie_gap_device_quality_strength_t info[WALKIE_DEVICE_MAX] = {0};
    walkie_talkie_dev_quality_strength_t dev_info[WALKIE_DEVICE_MAX] = {0};

    count++;
    if(count >= WALKIE_QUALITY_STRENGTH_CAULATE_CYCLE_COUNT
        && wt_active_link_logic
        && wt_network_mode_get() != WT_NW_TYPE_PUBLIC)
    {
        route_count++;
        store_dev_num = wt_network_get_member_count();
        currt_time = btdrv_syn_get_cis_curr_time();
        if(last_timer_irq == 0)
        {
            last_timer_irq = wt_ticks_get_kick_off_ticks();
        }
        diff_time = (currt_time - last_timer_irq)/1000;
        last_timer_irq = currt_time;
        uint16_t dev_bit_map = 0;
        uint16_t exp_seq = diff_time / (walkie_get_current_per_interval()*5/4);
        uint8_t direct_dev_nums = walkie_gapm_get_device_quality_strength_info(
                                            WALKIE_GAP_ADV_RSSI_PA,
                                            exp_seq,
                                            info);
        walkie_gap_data_t quality_data = {0};
        walkie_per_sync_status_check();
        for (uint8_t i = 0; i < direct_dev_nums; i++)
        {
            quality_data.reporting_rate = info[i].quality;
            quality_data.addr = info[i].addr;
            quality_data.audio_src_id = wt_white_list_get_short_addr_by_addr(info[i].addr);
            quality_data.actv_idx = info[i].actv_idx;
            walkie_route_set_quality(quality_data.audio_src_id, quality_data.reporting_rate);
            if(info[i].update_count == WALKIE_ROUTE_UPDATE_COUNT)
            {
                wt_direct_dev_link_status_update(&quality_data);
            }
            dev_bit_map |= 1 << quality_data.audio_src_id;
            dev_info[quality_data.audio_src_id].short_addr = quality_data.audio_src_id;
            dev_info[quality_data.audio_src_id].quality = quality_data.reporting_rate;
            dev_info[quality_data.audio_src_id].strength = info[i].strength;
            dev_info[quality_data.audio_src_id].link_status = WT_DIRECT_LINK;
            dev_info[quality_data.audio_src_id].addr = quality_data.addr;
            dev_info[quality_data.audio_src_id].frame_rate = 100;
            //(walkie_get_mute_count(quality_data.audio_src_id) +  wt_auido_get_playback_num(quality_data.audio_src_id)) * 100 / exp_seq;
            if(dev_info[quality_data.audio_src_id].frame_rate > 100)
            {
                dev_info[quality_data.audio_src_id].frame_rate = 100;
            }
        }
        direct_dev_nums = walkie_gapm_get_device_quality_strength_info(WALKIE_GAP_ADV_RSSI_EA, 0, info);
        for (uint8_t i = 0; i < store_dev_num; i++)
        {
            if(dev_bit_map & (1 << i))
            {
                continue;
            }
            dev_bit_map |= 1 << i;
            dev_info[i].short_addr = i;
            dev_info[i].quality = 0;
            dev_info[i].strength = info[i].strength;
            dev_info[i].link_status = WT_NOT_LINK;
            dev_info[i].addr = info[i].addr;
            dev_info[i].frame_rate = 0;
        }
#ifdef WT_ROUTE_ENABLE
        for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
        {
            walkie_route_item_t *item = walkie_lookup_route_table(i);
            if(item == NULL || item->hop_count == 1)
            {
                continue;
            }
            dev_bit_map |= 1 << i;
            dev_info[i].short_addr = i;
            dev_info[i].quality = item->quality;
            dev_info[i].link_status = WT_INDIRECT_LINK;
            dev_info[i].addr = wt_white_list_get_addr_by_short_addr(i);
            dev_info[i].frame_rate = 0;
        }
#endif
        dev_info[walkie_talkie_ctx.self_short_addr].link_status = WT_NOT_LINK_SELF;
        if (wt_ticks_is_hwtimer_start_check())
        {
            walkie_dev_quality_strength(store_dev_num, dev_info);
            LOG_I("W-T-SVC: cur all member status %d", walkie_talkie_ctx.all_status);
        }
        if(walkie_talkie_custom_link_status_cb != NULL)
        {
            walkie_talkie_custom_link_status_cb(store_dev_num, dev_info);
        }
        count = 0;
#ifdef WT_ROUTE_ENABLE
        if(route_count == 5)
        {
            route_count = 0;
            walkie_print_route_table();
        }
#endif
    }
    if (wt_ticks_is_hwtimer_start_check())
    {
        walkie_talkie_send_data(WALKIE_GAP_DATA_DEV_INFO, NULL, 0, WT_NONE_EVT);
    }
}

WT_APP_EVENT_HANDLER_T walkie_talkie_notify_custom_cb;
//uint8_t data[WALKIE_PER_ADV_DATA_MAX % 0xFF]={0};

void wt_register_event_hanlder(WT_APP_EVENT_HANDLER_T func)
{
    walkie_talkie_notify_custom_cb = func;
}

void wt_notify_custom_event_cb(WT_APP_EVENT_E event, uint8_t* param_ptr)
{
    if (walkie_talkie_notify_custom_cb != NULL)
    {
        walkie_talkie_notify_custom_cb(event, (uint8_t *)param_ptr);
    }
}

void walkie_talkie_set_recv_audio(bool status)
{
    walkie_talkie_ctx.is_recv_audio = status;
}

static inline bool walkie_talkie_is_update_info()
{
    return walkie_talkie_ctx.update_flag;
}

static inline WT_MIC_STATE_E walkie_talkie_get_mic_state()
{
    return walkie_talkie_ctx.micState;
}

static inline WALKIE_TALKIE_CTXT_T* walkie_talkie_get_srv_ctx()
{
    return &walkie_talkie_ctx;
}

static void walkie_talkie_update_mic_state(WT_MIC_STATE_E state)
{
    WT_MIC_STATE_E mic_state = walkie_talkie_get_mic_state();
    if (state == mic_state)
    {
        LOG_I("W-T-SVC:mic state already [%d]", state);
    }
    else
    {
        LOG_I("W-T-SVC:mic state update [%d]->[%d]", mic_state, state);
        walkie_talkie_ctx.micState = state;
    }
}

static void walkie_talkie_fill_custom_data(uint8_t *send_data, uint8_t *custom_data, uint8_t custom_data_len,
                                                uint32_t network_id, uint16_t group_id)
{
    uint8_t i = 0;
    LOG_I("W-T-SVC:%s ",__FUNCTION__);

    for (; i < 4; i++)
    {
        send_data[i]=(uint8_t)(network_id & 0x000000ff);
        network_id >>= 8 ;
    }

    send_data[i++] = (group_id & 0xff00)>> 8;
    send_data[i++] = (group_id & 0xff);
    custom_data_len += 6;
    for (; i < custom_data_len; i++)
    {
        send_data[i] = custom_data[i-6];
    }
}

void walkie_set_send_confirm_info(bool status)
{
    walkie_talkie_ctx.is_send_confirm = status;
}

void walkie_talkie_set_update_info(bool status, uint8_t evt)
{
    walkie_talkie_ctx.update_flag = status;
    if(status)
    {
        WT_EVT_FLAG_SET(evt);
    }
}

void walkie_talkie_start_capture()
{
    Audio_device_t device = {0,};
    device.audio_device.device_type = AUDIO_TYPE_WALKIE_TALKIE;
    bool mic_opened = (WT_MIC_STATE_OPENED == walkie_talkie_get_mic_state());
    LOG_I("W-T-SVC:Start capture, mic state:%s", mic_opened ? "OPEN" : "CLOSE");

    if (mic_opened)
    {
        return;
    }

    if (walkie_talkie_ctx.work_mode == WALKIE_TALKIE_HALF_DUPLEX_MODE)
    {
        walkie_scan_stop();
        walkie_adv_start(NULL, 0);
    }
    else
    {
        walkie_talkie_send_data(WALKIE_GAP_DATA_START, NULL, 0, WT_NONE_EVT);
    }

    osDelay(1000);

    audio_player_start_capture(&device);

    /// update flag
    walkie_talkie_update_mic_state(WT_MIC_STATE_OPENED);
}

void walkie_talkie_stop_capture()
{
    if (WT_MIC_STATE_OPENED != walkie_talkie_get_mic_state())
    {
        return;
    }
    Audio_device_t device = {{AUDIO_TYPE_WALKIE_TALKIE, 0}, 0};
    audio_player_stop_capture(&device);
    walkie_talkie_update_mic_state(WT_MIC_STATE_CLOSED);

    if (walkie_talkie_ctx.work_mode == WALKIE_TALKIE_HALF_DUPLEX_MODE)
    {
        walkie_adv_stop();
    }
}

static void walkie_talkie_recv_data_start_cb(uint8_t playback_id)
{
    if (walkie_talkie_ctx.is_recv_audio != true)
    {
        return ;
    }
    LOG_I("W-T-SVC:d(%d) start playback.",playback_id);
    Audio_device_t device ={{AUDIO_TYPE_WALKIE_TALKIE, playback_id}, 0};

    audio_player_play(AUDIO_STREAM_W_T, &device);
    walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(AUDIO_STREAMING_START, playback_id, NULL);
}

void walkie_talkie_notify_allow_speaking_status(bool status)
{
    if (status)
    {
        walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(AUDIO_ALLOW_SPKING, 0, NULL);
    }
    else
    {
        walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(AUDIO_NOT_ALLOW_SPKING, 0, NULL);
    }
}

#ifdef WT_ROUTE_ENABLE
uint8_t src_auido_sn[WALKIE_DEVICE_MAX] = {0};
#endif
static void walkie_talkie_recv_data_cb(walkie_audio_data_t *audio_data)
{
    uint32_t curr_time;
    uint32_t local_timestamp_us;

    if (audio_data->frame_len == 0 || walkie_talkie_ctx.is_recv_audio != true)
    {
        //LOG_W("W-T-SVC:d(%d) recv data:seq = %u len = 0",device_id,seq_num);
        return;
    }

    curr_time = hal_sys_timer_get();
    local_timestamp_us = TICKS_TO_US(curr_time);

#ifdef WT_ROUTE_ENABLE
    if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
    {
        uint8_t sn_error = 0;
        if (audio_data->audio_sn!=0)
        {
            sn_error = !(src_auido_sn[audio_data->playback_id] == audio_data->audio_sn-1);
        }
        else
        {
            sn_error = (src_auido_sn[audio_data->playback_id])&&(src_auido_sn[audio_data->playback_id]!=0xFF);
        }
        if(sn_error || audio_data->playback_id == wt_white_list_get_my_short_addr())
        {
            LOG_I("W-T-DATA:recv data audio_src_id=%d sn_error=%d sn=%d,last_sn=%d,data_len%d,ts = %u",
                audio_data->playback_id,sn_error,audio_data->audio_sn,
                src_auido_sn[audio_data->playback_id],audio_data->frame_len,local_timestamp_us);
        }
        src_auido_sn[audio_data->playback_id] = audio_data->audio_sn;
    }
    else
#endif
    {
        LOG_I("W-T-DATA:d(%d) recv data:seq = %u,data_len:%d,ts = %u",
            audio_data->playback_id,audio_data->audio_sn,audio_data->frame_len,local_timestamp_us);
    }
    if (walkie_talkie_ctx.work_mode == WALKIE_TALKIE_HALF_DUPLEX_MODE)
    {
        wt_audio_stream_receive_data(audio_data);
    }
    else
    {
        if (wt_audio_get_playback_stream_handler(audio_data->playback_id) == NULL)
        {
            walkie_talkie_recv_data_start_cb(audio_data->playback_id);
        }
        wt_audio_stream_receive_data(audio_data);
    }
}

static void walkie_talkie_recv_data_stop_cb(uint8_t playback_id)
{
    Audio_device_t device;
    LOG_I("W-T-SVC:d(%d)recv stop signal",playback_id);
    if (wt_audio_get_playback_stream_handler(playback_id))
    {
        device.audio_device.device_type = AUDIO_TYPE_WALKIE_TALKIE;
        device.audio_device.device_id = playback_id;
        audio_player_playback_stop(AUDIO_STREAM_W_T, &device);
        walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(AUDIO_STREAMING_STOP, playback_id, NULL);
    }
}

static void walkie_talkie_handle_sync_estb_event(uint8_t device_id,uint8_t *addr)
{
    uint8_t nebor_count = 0;

    // Update parmater
    //walkie_talkie_update_nebor_sync_status(device_id,DEVICE_PA_SYNCHRONIZED);
    WT_NEIGHBOR_T neighbor = {0,};
    memcpy(neighbor.address,addr,6);
    neighbor.actv_idx = BLE_DEVICE_ID_TO_ACTV_IDX(device_id);
    neighbor.device_id = device_id;
    neighbor.sync_status = DEVICE_PA_SYNCHRONIZED;
    walkie_talkie_add_dev_into_nebor_list(&neighbor);

    nebor_count = walkie_talkie_nebor_list_size();
    LOG_I("W-T-SVC:already have %d device synchronized",nebor_count);

    walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(PA_SYNC_ESTB,device_id,addr);
}

static void walkie_talkie_handle_sync_loss_event(uint8_t device_id,uint8_t *addr)
{
    walkie_talkie_remove_neighbor_from_list(device_id);

    if ((wt_network_get_status()->network_status == WALKIE_TALKIE_NET_ACTIVE))
    {
        walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(PA_SYNC_LOSS,device_id,addr);
    }
}

static bool walkie_talkie_search_dev(uint8_t *data, uint8_t data_len, uint8_t *addr)
{
    uint8_t remote_short_addr = 0xFF;
    bool res = false;
    if(addr == NULL)
    {
        LOG_D("W-T-SVC: addr is null");
        return false;
    }

    if (WT_NW_TYPE_PUBLIC != wt_network_mode_get())
    {
        remote_short_addr = wt_white_list_get_short_addr_by_addr(addr);
    }
    res = wt_network_verify(data);

    if(res && (remote_short_addr==0xff || walkie_talkie_get_mic_state() == WT_MIC_STATE_CLOSED || wt_active_link_logic == false))
    {
#if WT_GAP_UNIT_TEST
        if(wt_test_net_tope(remote_short_addr) == false)
        {
            return false;
        }
#endif
        WT_NEIGHBOR_T neibor = {0};
        memcpy(neibor.address, addr, 6);
        if(walkie_talkie_nebor_list_contains_device(&neibor) == false)
        {
            walkie_per_sync_start(addr);
        }
    }
    if(remote_short_addr < WALKIE_DEVICE_MAX)
    {
        wt_network_mark_member_belong_same_network(remote_short_addr, res);
    }
    return res;
}

static bool walkie_talkie_process_speaker_map(uint8_t *data)
{
#ifdef WT_ROUTE_ENABLE
    if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
    {
        uint16_t bit_map = (data[1] <<8) | data[2];
        uint16_t temp_map = walkie_talkie_ctx.speaker_bit_map;
        uint8_t my_addr = walkie_talkie_ctx.self_short_addr;
        uint8_t remote_short_addr = data[0];
        uint16_t res_map = walkie_route_get_next_all_dest(remote_short_addr);
        if(res_map == 0)
        {
            return false;
        }
        for (uint8_t i = 0; i < WALKIE_DEVICE_MAX; i++)
        {
            if((res_map & (1<<i)) && i!=my_addr)
            {
                if(bit_map & (1<<i))
                {
                    temp_map |= 1 << i;
                }
                else
                {
                    temp_map &= ~(1 << i);
                }
            }
        }
        if(temp_map != walkie_talkie_ctx.speaker_bit_map)
        {
            uint8_t count = 0;
            walkie_talkie_ctx.update_flag = true;
            walkie_talkie_ctx.speaker_bit_map = temp_map;
            while(temp_map)
            {
                temp_map &= temp_map - 1;
                count ++;
            }
            walkie_talkie_ctx.speaker_count = count;
            LOG_I("W-T-SVC: s_nums:%d l_m:%04x l_s:%d r_addr:%d res_map:%04x remote_map:%04x ",
                    count, walkie_talkie_ctx.speaker_bit_map, walkie_talkie_ctx.is_speaking ,remote_short_addr, res_map, bit_map);
            return false;
        }
    }
#endif
    return false;
}

uint8_t walkie_talkie_get_neighbor_count()
{
    return walkie_talkie_get_nebor_count();
}

uint8_t walkie_talkie_curr_speaking_user_count()
{
    return walkie_talkie_ctx.speaker_count;
}

void wakie_talkie_set_speaking_status(bool status)
{
    if(status != walkie_talkie_ctx.is_speaking)
    {
        walkie_talkie_ctx.is_speaking = status;
        if(status)
        {
            walkie_talkie_ctx.speaker_bit_map |= 1 << wt_white_list_get_my_short_addr();
            walkie_talkie_ctx.speaker_count++;
        }
        else
        {
            walkie_talkie_ctx.speaker_bit_map &= ~(1 << wt_white_list_get_my_short_addr());
            walkie_talkie_ctx.speaker_count--;
        }
        walkie_talkie_ctx.update_flag = true;
        //WT_EVT_FLAG_SET(WT_SPEAKER_BIT_MAP_EVT);
        LOG_I("W-T-SVC: my speaker %d, bit:%04x", status, walkie_talkie_ctx.speaker_bit_map);
    }
}

bool walkie_talkie_get_speaking_status()
{
    return walkie_talkie_ctx.is_speaking;
}

void walkie_talkie_set_link_map_all()
{
     uint8_t short_addr = wt_white_list_get_my_short_addr();
     uint8_t mem_num = wt_network_get_member_count();
     for (uint8_t i = 0; i < mem_num; i++)
     {
        if(i != short_addr)
        {
            walkie_talkie_link_map[short_addr] |= (1 << i);
        }
     }
}

static void walkie_talkie_send_find_dev_info(uint8_t *p_data, uint16_t data_len, uint8_t evt)
{
    uint8_t offset = 0;
    WT_NETWORK_INFO *info = wt_network_get_status();
    uint32_t network_id = info->network_id;
    uint8_t data[200]={0};
    uint8_t ctrl = wt_white_list_get_ctrl_header();
    walkie_talkie_ctx.update_flag = false;
    data[offset++] = 6;
    data[offset++] = WT_CONTROL_HEADER_EVT;
    for (uint8_t i = 0; i < 4; i++)
    {
        data[offset++]=(uint8_t)(network_id & 0x000000ff);
        network_id >>= 8 ;
    }
    data[offset++] = ctrl;
    if(ctrl & WT_CTRL_PUBLIC_BIT)
    {
        data[offset++] = info->product_id_len;
        for (uint8_t i = 0; i < info->product_id_len; i++)
        {
            data[offset++] = info->product_id[i++];
        }
    }
    if(info->network_status == WALKIE_TALKIE_NET_ACTIVE)
    {
        if(walkie_talkie_ctx.is_send_confirm && ((ctrl & WT_CTRL_PUBLIC_BIT) == 0))
        {
            data[offset] = wt_white_list_get_event_data(WT_CONFIRM_EVT, &data[offset + 2], NULL, NULL) + 1;
            data[offset+1] = WT_CONFIRM_EVT;
            offset += (data[offset] + 1);
        }

#ifdef WT_SUB_NETWORK_ENABLE
        WT_GROUP_VER_INFO *g_info = wt_group_get_ver_info();
        if(ctrl & WT_CTRL_GROUP_BIT)
        {
            data[offset++] = 7;
            data[offset++] = WT_GROUP_MEMBER_EVT;
            data[offset++] = (g_info->customer_config_ver >> 8);
            data[offset++] = (g_info->customer_config_ver & 0xff);
            data[offset++] = (g_info->wt_inline_ver >> 8);
            data[offset++] = (g_info->wt_inline_ver & 0xff);
            data[offset++] = (g_info->leader_member_id >> 8);
            data[offset++] = (g_info->leader_member_id & 0xff);
            //WT_EVT_FLAG_CLR(WT_GROUP_MEMBER_EVT);
        }
#endif
        if(ctrl != WT_CTRL_PUBLIC_BIT)
        {
            data[offset++] = 3;
            data[offset++] = WT_CAN_DIRECTLY_DEV;
            data[offset++] = walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr] & 0x00FF;
            data[offset++] = (walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr]>>8) & 0x00FF;

            //data[offset++] = 4;
            //data[offset++] = WT_SPEAKER_BIT_MAP_EVT;
            //data[offset++] = walkie_talkie_ctx.self_short_addr;
            //data[offset++] = walkie_talkie_ctx.speaker_bit_map >> 8;
            //data[offset++] = (uint8_t)walkie_talkie_ctx.speaker_bit_map;

#ifdef CHIP_BEST1502X
            data[offset++] = 3;
            data[offset++] = WT_CHANGE_ALL_EVT;
            if(WT_EVT_FLAG_RES(WT_CHANGE_ALL_EVT))
            {
                data[offset++] = 1;
                WT_EVT_FLAG_CLR(WT_CHANGE_ALL_EVT);
            }
            else
            {
                data[offset++] = 0;
            }
            data[offset++] = walkie_talkie_ctx.all_status;//all member status: 0 open, other close
#endif
        }
#ifdef WT_ROUTE_ENABLE
        if(ctrl & WT_CTRL_ROUTE_BIT)
        {
            uint8_t route_len_index = offset;
            data[offset++] = 0; // route table len, use get_table() fill.
            data[offset++] = WT_ROUTE_EVT;
            walkie_route_get_table(&data[offset], &data[route_len_index]);
            offset += data[route_len_index];
            data[route_len_index] += 1;
            //WT_EVT_FLAG_CLR(WT_ROUTE_EVT);
        }
#endif
    }

    if(data_len != 0 && p_data != NULL)
    {
        data[offset++] = data_len + 1;
        data[offset++] = evt;

        if(data_len > (WALKIE_PER_ADV_DATA_MAX % 0xFF) - offset)
        {
            LOG_W("W-T-SVC: data_len exceed WALKIE_PER_ADV_DATA_MAX");
            offset -= 2;
        }
        else
        {
            memcpy(data + offset, p_data, data_len);
        }
    }
    if(walkie_get_adv_status())
    {
        walkie_send_data(WALKIE_GAP_DATA_DEV_INFO, data, data_len + offset);
    }
    else
    {
        walkie_adv_start(data, data_len + offset);
    }
}

void walkie_talkie_send_data(WALKIE_DATA_TYPE_E packet_type, uint8_t *p_data, uint16_t data_len, uint8_t evt)
{
    if(packet_type == WALKIE_GAP_DATA_DEV_INFO)
    {
        walkie_talkie_send_find_dev_info(p_data, data_len, evt);
    }
    else
    {
        walkie_send_data(packet_type, p_data, data_len);
    }
}

static void walkie_talkie_find_dev_event(uint8_t evt, uint8_t *data, uint8_t data_len, walkie_gap_data_t* info, bool *flag)
{
    uint8_t short_addr = 0;
    switch (evt)
    {
        case WT_CONTROL_HEADER_EVT:
            *flag=walkie_talkie_search_dev(data, data_len, info->addr);//任何设备的消息都要处理
            break;
        case WT_GROUP_MEMBER_EVT:
#ifdef WT_SUB_NETWORK_ENABLE
            if(*flag && wt_group_process(evt, data, data_len, info->addr))
            {
                walkie_talkie_ctx.update_flag = true;
                //WT_EVT_FLAG_SET(WT_GROUP_MEMBER_EVT);
            }
#endif
            break;
        case WT_SPEAKER_BIT_MAP_EVT:
            if(*flag && walkie_talkie_process_speaker_map(data))
            {
                walkie_talkie_ctx.update_flag = true;
                //WT_EVT_FLAG_SET(WT_SPEAKER_BIT_MAP_EVT);
            }
            break;
        case WT_CAN_DIRECTLY_DEV:
            short_addr = wt_white_list_get_short_addr_by_addr(info->addr);
            walkie_talkie_link_map[short_addr] = 0;
            walkie_talkie_link_map[short_addr] = data[1];
            walkie_talkie_link_map[short_addr] = (walkie_talkie_link_map[short_addr]<<8) + data[0];
            break;
        case WT_BUILD_EVT:
        case WT_KEY_BUILD_EVT:
        case WT_CONFIRM_EVT:
            wt_build_process(evt, data, data_len, info->addr);//任何设备都要处理
            break;
        case WT_CUSTOM_DATA_EA_EVT:
            {
                WT_NOTIFY_CUSTOM_DATA custom_data;
                custom_data.custom_data_network_id = (data[0]) | (((uint32_t)data[1])<<8) | \
                                    (((uint32_t)data[2])<<16)  | (((uint32_t)data[3])<<24);
                custom_data.custom_data_group_id = data[4] <<8 | data[5];
                custom_data.custom_data_len = data_len-6;
                if (custom_data.custom_data_len != 0)
                {
                    custom_data.custom_data = &data[6];
                }
                else
                {
                    custom_data.custom_data = NULL;
                }

                wt_notify_custom_event_cb(WT_CUSTOM_DATA, (uint8_t *)&data);//任何设备都要处理
            }
            break;
        case WT_CHANGE_ALL_EVT:
            {
                if(*flag == false || WT_EVT_FLAG_RES(WT_CHANGE_ALL_EVT))
                {
                    break;
                }
                if(data[0])
                {
                    if(data[1] != walkie_talkie_ctx.all_status)
                    {
                        walkie_change_all_status(data[1]);
                    }
                }
                else
                {
                    if(data[1]==0 && walkie_talkie_ctx.all_status==1)
                    {
                        wt_network_resume(0xffff);
                        walkie_talkie_ctx.all_status = 0;
                        WT_EVT_FLAG_SET(WT_CHANGE_ALL_EVT);
                    }
                }
            }
            break;
#ifdef WT_ROUTE_ENABLE
        case WT_ROUTE_EVT://同id处理 header相同 本地状态激活
        {
            if(*flag && walkie_route_add_route_table_info(data, data_len, BLE_ACTV_TO_DEVICE_ID(info->actv_idx)))
            {
                //walkie_talkie_ctx.update_flag = true;
                walkie_route_update_route_dest(wt_network_get_status()->member_id, wt_network_get_status()->group_status);
                WT_EVT_FLAG_SET(WT_ROUTE_EVT);
            }
        }
            break;
#endif
        default:
            break;
    }
}

static void walkie_talkie_gap_event_cb(WALKIE_BLE_GAP_EVENT_E event, void *para)
{
    walkie_gap_data_t* p_remote_device_data = NULL;
    uint8_t device_id;
    uint8_t *addr = NULL;
    uint8_t addr_id = 0xff;

    switch (event)
    {
    case WALKIE_GAP_INIT_DONE:
    {
        uint16_t res=*((uint16_t*)para);
        LOG_I("W-T-SVC: Gap init done 0x%x", res);

        if(res == 0 && wt_network_get_status()->network_status == WALKIE_TALKIE_BUILDING)
        {
            walkie_talkie_ctx.self_short_addr = wt_white_list_get_my_short_addr();
            walkie_talkie_set_link_map_all();
            wt_network_get_status()->network_status = WALKIE_TALKIE_NET_ACTIVE;
            walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(WHITE_COMPLETE,0,NULL);
            walkie_talkie_ctx.filter_addr_list = 0;
            wt_ticks_kick_off();
#ifdef CHIP_BEST1502X
            walkie_talkie_set_recv_audio(true);
            walkie_talkie_ctx.all_status = 0;
#endif
        }
        wt_white_list_notify_complete(res);
    }
        break;
    case WALKIE_GAP_FIND_DEV:
    {
        p_remote_device_data = (walkie_gap_data_t*)para;
        bool process_flag = false;
        for (uint8_t i = 0; i < p_remote_device_data->data_len; )
        {
            uint8_t evt_len = p_remote_device_data->data[i++] - 1;
            uint8_t evt_type = p_remote_device_data->data[i++];
            uint8_t *evt_data = NULL;
            if(evt_len != 0)
            {
                evt_data = &p_remote_device_data->data[i];
            }
            i += evt_len;
            walkie_talkie_find_dev_event(evt_type, evt_data, evt_len, p_remote_device_data, &process_flag);
        }
    }
    break;
    case WALKIE_GAP_PER_ACTV_CREATE:
        p_remote_device_data = (walkie_gap_data_t *)para;
        device_id = BLE_ACTV_TO_DEVICE_ID(p_remote_device_data->actv_idx);
        LOG_I("W-T-SVC:start create actv_id %d", p_remote_device_data->actv_idx);
        break;
    case WALKIE_GAP_PER_SYNC_EST:
    {
        device_id = BLE_ACTV_TO_DEVICE_ID(*(uint8_t *)para);
        addr =  ((struct gapm_sync_established_ind *)para)->addr.addr;
        addr_id = wt_white_list_get_short_addr_by_addr(addr);
        LOG_I("W-T-SVC:d(%d) PA sync establishment %d",device_id, addr_id);
        walkie_talkie_handle_sync_estb_event(device_id,addr);
        wt_network_set_member_actv_idx(addr_id, BLE_DEVICE_ID_TO_ACTV_IDX(device_id));
#ifdef WT_ROUTE_ENABLE
        if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
        {
            if(walkie_lookup_route_table(addr_id)==NULL && walkie_route_add_item_entry(addr_id, addr_id, 1, device_id, 0))
            {
                //walkie_talkie_ctx.update_flag = true;
                walkie_route_update_route_dest(wt_network_get_status()->member_id, wt_network_get_status()->group_status);
                WT_EVT_FLAG_SET(WT_ROUTE_EVT);
            }
        }
#endif
    }
    break;
    case WALKIE_GAP_PER_SYNC_STOPED:
    {
        device_id = BLE_ACTV_TO_DEVICE_ID(*(uint8_t *)para);
#ifdef WT_ROUTE_ENABLE
        if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
        {
            addr_id = wt_white_list_get_short_addr_by_addr(walkie_talkie_get_device_addr_by_id(device_id));
            if(addr_id >= WALKIE_DEVICE_MAX)
            {
                return ;
            }
            uint16_t res_map = walkie_route_get_next_all_dest(addr_id);
            for(uint8_t i=0 ; i< WALKIE_DEVICE_MAX; i++)
            {
                if(res_map & (1<<i))
                {
                    walkie_talkie_ctx.speaker_bit_map &= ~(1 << i);
                }
            }
            walkie_route_del_item_entry(addr_id);
            dev_add_path_count[addr_id] = 0;
        }
        else
#endif
        {
            addr_id = device_id;
        }
        LOG_I("W-T-SVC:pa sync stop device_id %d %d", device_id, addr_id);
        if(addr_id < WALKIE_DEVICE_MAX)
        {
            wt_network_mark_member_belong_same_network(addr_id, false);
        }
        if (walkie_talkie_remove_neighbor_from_list(device_id)
            && wt_audio_get_playback_stream_handler(addr_id))
        {
            walkie_talkie_recv_data_stop_cb(addr_id);
        }
    }
    break;
    case WALKIE_GAP_PER_SYNC_LOST:
    {
        device_id = BLE_ACTV_TO_DEVICE_ID(*(uint8_t *)para);
        if (walkie_talkie_is_device_nebor_synced(device_id,DEVICE_PA_SYNCHRONIZED))
        {
            uint8_t addr_id = 0xff;
            addr = walkie_talkie_get_device_addr_by_id(device_id);
            addr_id = wt_white_list_get_short_addr_by_addr(addr);
            LOG_I("W-T-SVC:d(%d) PA sync loss type = %d,short addr = %d, speaker_map:%04x",
                                    device_id,event,addr_id, walkie_talkie_ctx.speaker_bit_map);
            walkie_talkie_handle_sync_loss_event(device_id,addr);
            if(addr_id < WALKIE_DEVICE_MAX)
            {
                wt_network_mark_member_belong_same_network(addr_id, false);
                WT_CLEAN_BIT(walkie_talkie_link_map[walkie_talkie_ctx.self_short_addr], addr_id);
            }
#ifdef WT_ROUTE_ENABLE
            if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
            {
                uint16_t res_map = walkie_route_get_next_all_dest(addr_id);
                for(uint8_t i=0 ; i< WALKIE_DEVICE_MAX; i++)
                {
                    if(res_map & (1<<i))
                    {
                        walkie_talkie_ctx.speaker_bit_map &= ~(1 << i);
                    }
                }
                if(walkie_route_del_item_entry(addr_id) > 0)
                {
                    if (wt_audio_get_playback_stream_handler(addr_id))
                    {
                        walkie_talkie_recv_data_stop_cb(addr_id);
                    }
                    walkie_route_update_route_dest(wt_network_get_status()->member_id, wt_network_get_status()->group_status);
                    //walkie_talkie_ctx.update_flag = true;
                    WT_EVT_FLAG_SET(WT_ROUTE_EVT);
                    dev_add_path_count[addr_id] = 0;
                }
            }
            else
#endif
            {
                if (wt_audio_get_playback_stream_handler(addr_id))
                {
                    walkie_talkie_recv_data_stop_cb(device_id);
                }
            }
        }
        walkie_talkie_update_nebor_sync_status(device_id,DEVICE_IS_IDLE);
    }
    break;
    case WALKIE_GAP_START_DATA:
    {
        walkie_gap_data_t *gap_audio_data = (walkie_gap_data_t *)para;
        uint8_t playback_id;
#ifdef WT_ROUTE_ENABLE
        if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
        {

            playback_id = wt_white_list_get_short_addr_by_addr(gap_audio_data->addr);
        }
        else
#endif
        {
            playback_id = BLE_ACTV_TO_DEVICE_ID(gap_audio_data->actv_idx);
        }
        LOG_I("W-T-SVC: start playback data %x", playback_id);
        walkie_talkie_recv_data_start_cb(playback_id);
    }
    break;
    case WALKIE_GAP_AUDIO_DATA:
    {
        walkie_gap_data_t *gap_recv_audio_data = (walkie_gap_data_t *)para;
        device_id = BLE_ACTV_TO_DEVICE_ID(gap_recv_audio_data->actv_idx);
        walkie_audio_data_t audio_data = {0};
        audio_data.audio_sn    = gap_recv_audio_data->pacet_num;
        audio_data.frame_len   = gap_recv_audio_data->data_len;
        audio_data.data        = gap_recv_audio_data->data;
        audio_data.first_frame_rt = gap_recv_audio_data->first_frame_rt;
#ifdef WT_ROUTE_ENABLE
        if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
        {
            audio_data.res         = gap_recv_audio_data->res;
            audio_data.route_dest  = gap_recv_audio_data->route_dest;
            audio_data.group_id    = gap_recv_audio_data->group_id;
            audio_data.ctrl_header = gap_recv_audio_data->ctrl_header;
            audio_data.hop         = gap_recv_audio_data->hop;
            audio_data.playback_id = gap_recv_audio_data->audio_src_id;
            /*
            if((walkie_talkie_ctx.filter_addr_list & (1 << audio_data.playback_id)))
            {
                wt_auido_inc_playback_num(audio_data.playback_id);
                return ;
            }*/
        }
        else
#endif
        {
            audio_data.playback_id = device_id;
        }
        walkie_talkie_recv_data_cb(&audio_data);
    }
    break;
    case WALKIE_GAP_END_DATA:
    {
        walkie_gap_data_t *gap_audio_data = (walkie_gap_data_t *)para;
        uint8_t playback_id;
#ifdef WT_ROUTE_ENABLE
        if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
        {
            playback_id = wt_white_list_get_short_addr_by_addr(gap_audio_data->addr);
        }
        else
#endif
        {
            playback_id = BLE_ACTV_TO_DEVICE_ID(gap_audio_data->actv_idx);
        }
        LOG_I("W-T-SVC:d(%d) stop playback",playback_id);
        walkie_talkie_recv_data_stop_cb(playback_id);
    }
    break;
    case WALKIE_GAP_MUTE_DATA:
    {
        walkie_gap_data_t *gap_audio_data = (walkie_gap_data_t *)para;
        uint8_t addr_id = gap_audio_data->data[0];
        walkie_mute_nums[addr_id]++;
    }
    break;
    case WALKIE_GAP_CUSTOM_DATA:
    {
        p_remote_device_data = (walkie_gap_data_t*)para;
        WT_NOTIFY_CUSTOM_DATA data;
        data.custom_data_network_id = (p_remote_device_data->data[0]) | (((uint32_t)p_remote_device_data->data[1])<<8) | \
                            (((uint32_t)p_remote_device_data->data[2])<<16)  | (((uint32_t)p_remote_device_data->data[3])<<24);
        data.custom_data_group_id = p_remote_device_data->data[4] <<8 | p_remote_device_data->data[5];
        data.custom_data_len = p_remote_device_data->data_len - 6;
        if (data.custom_data_len != 0)
        {
            data.custom_data = &p_remote_device_data->data[6];
        }
        else
        {
            data.custom_data = NULL;
        }

        wt_notify_custom_event_cb(WT_CUSTOM_DATA, (uint8_t *)&data);
    }
    break;
    case WALKIE_GAP_STOP_ALL_SYNC:
    {
        uint8_t res = *((uint8_t*)para);
        walkie_talkie_ctx.speaker_bit_map = 0;
        walkie_talkie_ctx.speaker_count = 0;
        walkie_talkie_ctx.is_speaking = false;
        memset(wt_evt_flag, 0, sizeof(wt_evt_flag));
        memset(walkie_talkie_link_map, 0, sizeof(uint16_t) * WALKIE_DEVICE_MAX);
        //wt_audio_close_all_playback();
        //wt_audio_playback_irq_close();
#ifdef WT_ROUTE_ENABLE
        walkie_route_clear_table();
#endif
        walkie_talkie_ctx.filter_addr_list = 0;

        if(!res)
        {
            // after disable adv in quit,exchange to adv idx for build net
            walkie_gap_adaptive_param_t param = {0};
            param.actv_idx = 3;
            walkie_select_optimal_adv_activity(&param);
            walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(NET_QUIT, 0xff, NULL);
        }
        wt_network_quit_complete(res);
    }
    break;
    case  WALKIE_GAP_WAIT_WRITE_WL:
    {
        wt_white_list_write_controller();
    }
    break;
    case WALKIE_CONFLICT_EVENT:
    {
        if(wt_network_get_status()->network_status != WALKIE_TALKIE_NET_ACTIVE)
        {
            TRACE(0,"W-T-SVC: The current state does not need to handle conflicts");
            return ;
        }
        walkie_talkie_conflict_t *p_conflict_param = (walkie_talkie_conflict_t *)para;
        device_id = BLE_ACTV_TO_DEVICE_ID(p_conflict_param->actv_idx);
        addr = walkie_talkie_get_device_addr_by_id(device_id);
        const uint8_t *my_addr = walkie_get_local_ble_addr();
        if(addr == NULL)
        {
            return ;
        }
        if (((memcmp(my_addr, addr, 6) > 0) && (p_conflict_param->conflict_event_count == 2)) ||
            (p_conflict_param->conflict_event_count == 6))
        {
            wt_ticks_set_hwtimer_start_check(false);
            walkie_set_adv_restart_flag(true);
            walkie_adv_stop();
            LOG_I("W-T-SVC:d(%d) per adv conflict processs",device_id);
        }
        LOG_I("W-T-SVC:d(%d) per adv conflict ",device_id);
    }
    break;
    default:
        break;
    };
}

static void walkie_talkie_net_event_cb(WT_BUILD_NET_EVENT evt, void *data)
{
    switch (evt)
    {
        case WT_CB_QUIT_START:
        {
            wt_ticks_stop();
            walkie_ble_gap_del_link(WALKIE_GAP_DEL_ALL_LINK);
        }
        break;
        case WT_CB_BUILD_START:
        {
            walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(NET_BUILDING, 0xff, NULL);
        }
        break;
        case WT_CB_CONFIRM_START:
        {
            wt_white_list_write_controller();
        }
        break;
        case WT_CB_PUBLIC_END:
        break;
        case WT_CB_PUBLIC_START:
        {
#ifdef CHIP_BEST1502X
            walkie_talkie_set_recv_audio(true);
            walkie_talkie_ctx.all_status = 0;
#endif
            walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(WHITE_COMPLETE, 0xff, NULL);
            wt_ticks_kick_off();
        }
        break;
        default:
        break;
    }
}

void walkie_talkie_start_recv_data()
{
    walkie_scan_start();
}

void walkie_talkie_stop_recv_data()
{
    walkie_scan_stop();
}

void wakie_talke_register_event_call_back(walkie_talkie_evt_cbs cbs)
{
    walkie_talkie_get_srv_ctx()->wt_srv_evt_cb = cbs;
}

void walkie_talkie_srv_init(const walkie_bdaddr_t* filter_addr_list,uint8_t list_size,uint8_t work_mode, const char* product_id)
{
    LOG_I("%s",__func__);

    walkie_talkie_ctx.work_mode = work_mode;
    if (WALKIE_TALKIE_HALF_DUPLEX_MODE == work_mode)
    {
        wt_audio_stream_init();
        walkie_ble_gap_init(WALKIE_GAP_EXT_ADV, walkie_talkie_gap_event_cb);
    }
    else
    {
        walkie_talkie_create_nebor_list();
        wt_white_list_init(product_id);
        wt_audio_stream_init();
        walkie_ble_gap_init(WALKIE_GAP_PER_ADV, walkie_talkie_gap_event_cb);
    }
    //walkie_add_device_to_list(filter_addr_list,list_size);
    wt_ticks_init();
    wt_ticks_register_handler(1, walkie_report_rate_handler);

    wt_register_net_cb(walkie_talkie_net_event_cb);
    walkie_talkie_ctx.volume = hal_codec_get_default_dac_volume_index();
    audio_player_set_volume(walkie_talkie_ctx.volume);
}

void walkie_talkie_srv_deinit()
{
    WT_NEIGHBOR_T neigh_list[WALKIE_DEVICE_MAX];
    uint8_t nebor_cnt = 0;

    wt_network_get_status()->network_status = WALKIE_TALKIE_NET_NONE;
    walkie_talkie_stop_capture();
    walkie_scan_stop();
    walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(NET_QUIT, 0, NULL);
    walkie_talkie_get_nebor_list((uint8_t *)&neigh_list,&nebor_cnt);

    wt_ticks_deinit();

    for (uint8_t i = 0; i < nebor_cnt; i++)
    {
        uint8_t actv_idx = BLE_DEVICE_ID_TO_ACTV_IDX(neigh_list[i].device_id);
        if ((neigh_list[i].sync_status == DEVICE_BIS_SYNCHRONIZED)||(neigh_list[i].sync_status == DEVICE_BIS_SYNCHRONIZING))
        {
            walkie_per_sync_stop(actv_idx);
        }
        else if ((neigh_list[i].sync_status == DEVICE_PA_SYNCHRONIZED)||(neigh_list[i].sync_status == DEVICE_PA_SYNCHRONIZING))
        {
            walkie_per_sync_stop(actv_idx);
        }
        LOG_I("W-T-SVC:d(%d) srv_deinit status = %d",neigh_list[i].device_id,neigh_list[i].sync_status);
    }

    walkie_adv_stop();

    osDelay(100);
    wt_audio_stream_deinit();
    walkie_ble_gap_deinit();
    walkie_clear_device_list();
    walkie_neigh_clear_list();
    wt_white_list_deinit();
#ifdef WT_ROUTE_ENABLE
    walkie_route_table_reset();
    walkie_trans_free_resource();
#endif
    walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(WT_SRV_DESTORY_CMP, 0, NULL);
}

void walkie_talkie_srv_reinit()
{
    wt_network_get_status()->network_status = WALKIE_TALKIE_NET_ACTIVE;
    walkie_talkie_get_srv_ctx()->wt_srv_evt_cb(NET_COMPLETE, 0, NULL);
}

void walkie_talkie_volume_set(int8 vol)
{
    struct AF_STREAM_CONFIG_T *stream_cfg = NULL;
    uint32 ret = af_stream_get_cfg(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg, false);
    if (ret == 0 && stream_cfg)
    {
        stream_cfg->vol = vol;
        af_stream_setup(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, stream_cfg);
    }
}

uint8_t walkie_talkie_volume_get(void)
{
    return walkie_talkie_ctx.volume;
}

void walkie_talkie_volume_up(void)
{
    walkie_talkie_ctx.volume++;
    if (walkie_talkie_ctx.volume > TGT_VOLUME_LEVEL_MAX)
    {
        walkie_talkie_ctx.volume = TGT_VOLUME_LEVEL_MAX;
    }

    LOG_I("W-T-SVC: volume up %d",walkie_talkie_ctx.volume);
    walkie_talkie_volume_set(walkie_talkie_ctx.volume);
}

void walkie_talkie_volume_down(void)
{
    walkie_talkie_ctx.volume--;
    if (walkie_talkie_ctx.volume < TGT_VOLUME_LEVEL_MUTE)
    {
        walkie_talkie_ctx.volume = TGT_VOLUME_LEVEL_MUTE;
    }

    LOG_I("W-T-SVC: volume down %d",walkie_talkie_ctx.volume);
    walkie_talkie_volume_set(walkie_talkie_ctx.volume);
}

uint8_t walkie_fill_audio_header( uint8_t *buff, uint8_t *p_data, uint16_t *data_len,
    uint8_t src_addr, uint8_t* dst_addr, uint8_t dst_len, uint8_t first_frame_ft)
{
    uint16_t group_id = 0;
    uint8_t count = 0;
    uint8_t ctrl = wt_white_list_get_ctrl_header();
    uint8_t route_len_index = 0xff;
    uint8_t ret = 0;
    if(wt_network_get_status()->group_status == false)
    {
        ctrl &= ~WT_CTRL_GROUP_BIT;
    }
    ctrl |= first_frame_ft << 4;
    buff[count++] = ctrl;
    if (ctrl & WT_CTRL_GROUP_BIT)
    {
        if (wt_network_get_status()->group_status == true)
        {
            group_id = wt_network_get_status()->group_id;
        }
        buff[count++] = (uint8_t)(group_id >> 8);
        buff[count++] = (uint8_t)(group_id & 0xff);
#if (WALKIE_CTRL_DEBUG_ENABLE)
        LOG_D("W-T-GAP: send group id: %x",group_id);
#endif
    }
    if (ctrl & WT_CTRL_ROUTE_BIT)
    {
        buff[count]=walkie_route_get_path_by_address(buff + count + 1, 0, src_addr, dst_addr, dst_len, true);
        route_len_index = count;
        if (buff[count] == 1)
        {
            LOG_D("W-T-G:fill_audio_header,src addr %d fail find route fail ", src_addr);
            DUMP8("%d ", dst_addr, dst_len);
        }
        else
        {
#if (WALKIE_ROUTE_DEBUG_ENABLE)
            LOG_D("W-T-GAP: send local data route");
            DUMP8("0x%02x ", buff+count+1, buff[count]);
            DUMP8("0x%02x ", dst_addr, dst_len);
#endif
        }
        count += buff[count] + 1;
    }

    if (route_len_index == 0xff || \
           ((route_len_index != 0xff) && (buff[route_len_index] >1)))
    {
        buff[count++] = *data_len;
        memcpy(buff + count, p_data, *data_len);
        *data_len += count;
        ret = 1;
    }
    else
    {
        *data_len = 0;
    }
    return ret;
}

void walkie_set_filter_list(uint8_t short_addr, bool flag)
{
    if(flag)
    {
        walkie_talkie_ctx.filter_addr_list |= 1 << short_addr;
    }
    else
    {
        walkie_talkie_ctx.filter_addr_list &= ~(1 << short_addr);
    }
}

int8_t wt_EA_send_customer_data( uint32_t network_id, uint16_t group_id, uint8_t *data, uint8_t data_len )
{
    uint8_t send_data[210];
    LOG_I("W-T-SVC:%s ",__FUNCTION__);

    walkie_talkie_fill_custom_data(send_data, data, data_len, network_id, group_id);
    walkie_talkie_send_data(WALKIE_GAP_DATA_DEV_INFO, send_data, data_len+6, WT_CUSTOM_DATA_EA_EVT);
    return 0;
}

int8_t wt_PA_send_customer_data( uint32_t network_id, uint16_t group_id, uint8_t *data, uint8_t data_len)
{
    uint8_t send_data[210];
    LOG_I("W-T-SVC:%s ",__FUNCTION__);

    walkie_talkie_fill_custom_data(send_data, data, data_len, network_id, group_id);
    walkie_talkie_send_data(WALKIE_GAP_DATA_DEV_INFO, send_data, data_len+6, WT_NONE_EVT);
    return 0;
}

void wt_register_link_status_report_hanlder(WT_LINK_STATUS_REPORT_HANDLER_T func)
{
    walkie_talkie_custom_link_status_cb = func;
}

void walkie_start_adaptive_audio_parameter(int bitrate, int duration, uint8_t burst_num, uint8_t flush_timeout)
{
    wt_audio_reset_parameter(bitrate, duration, burst_num, flush_timeout);
}

void walkie_start_adaptive_ble_parameter(const walkie_gap_adaptive_param_t *param)
{
    walkie_select_optimal_adv_activity(param);
}

uint8_t walkie_change_all_status(uint8_t status)
{
    if(WT_EVT_FLAG_RES(WT_CHANGE_ALL_EVT))
    {
        LOG_I("W-T-SVC: cur unallowed use allCMD %d", status);
        return 1;
    }
    LOG_I("W-T-SVC: cur using allCMD %d", status);
    if(status == 0)
    {
        wt_network_resume(0xffff);
        walkie_talkie_ctx.all_status = status;
        WT_EVT_FLAG_SET(WT_CHANGE_ALL_EVT);
    }
    else
    {
        wt_network_pause(0xffff);
        walkie_talkie_ctx.all_status = status;
        WT_EVT_FLAG_SET(WT_CHANGE_ALL_EVT);
    }
    return 0;
}

uint8_t walkie_get_all_status(void)
{
    return walkie_talkie_ctx.all_status;
}