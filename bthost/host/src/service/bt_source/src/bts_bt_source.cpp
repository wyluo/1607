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
 * @brief xxx.
 *
 ****************************************************************************/

/****************************** header include ********************************/
#include <stdint.h>

#include "cqueue.h"
#include "app_audio.h"
#include "bluetooth_bt_api.h"
#include "bts_bt_src_if.h"
#include "bt_source.h"
#include "bth_vendor.h"

#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

#if defined(BT_SOURCE)
/***************************** external declaration *****************************/
#define BTS_BT_SRC_TIMER_DELAY_MS      50
#define BTS_BT_SRC_TIMER_LONG_DELAY_MS 3500
#define BTS_BT_SRC_VOL_INVALID         0xFFFF;
#define BTS_BT_SRC_LINK_TIMEOUT_MS     5000
#define BTS_BT_SRC_CONN_REQ_TIMEOUT_MS 40900

#define BTS_BT_SRC_SET_BIT(data, value, bit) data = (value?(data|(1<<bit)):(data&(~(1<<bit))))
#define BTS_BT_SRC_GET_BIT(data, bit)        (data&(1<<bit))
#define BTS_BT_SRC_ADDR_EMPTY(addr) (!(addr[0] || addr[1] || addr[2] |addr[3] || addr[4] || addr[5]))

/***************************** macro defination *******************************/
#define BTS_BT_SRC_TIMER_NAME     "bts_bt_src_timer"

/*****************************  type defination ********************************/
typedef struct
{
    uint8_t   input_type;
    uint8_t   profile_map;
    uint8_t   profile_conn_map;
    char      bt_name[20];
    uint8_t   auto_switch;
    uint8_t   stream_flg;
    uint8_t   stream_flg_original;
    osTimerId timer_id;
    uint8_t   conning_dev[6];
    uint8_t   conn_dev[BT_DEVICE_NUM][6];
    uint16_t  pre_vol[BTS_BT_SRC_DIRECTION_MAX];
    bts_bt_src_stream_param_t* out_audio_param;
    bts_bt_src_stream_param_t audio_param;
    bts_bt_src_input_func_t  *input_path;
    bts_bt_src_output_func_t output_path;
    void (*event_callback)(bts_bt_src_event_t* param);
} bts_bt_src_env_t;

/*****************************  variable defination *****************************/
static bts_bt_src_env_t* bts_bt_src_env = NULL;

/*****************************  function declaration ****************************/
int bts_bt_src_event_cb(const bt_bdaddr_t *bd_addr, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    uint8_t name_len;
    uint8_t con_idx;
    uint16_t conn_hdl;
    bts_bt_src_event_t report_event = {0};

    if (!bts_bt_src_env)
    {
        LOG_W("[%s][%d]: 0x%x!", __FUNCTION__, __LINE__,event);
        return BT_SVC_ERROR_STATE;
    }

    con_idx = btif_me_get_device_id_from_addr(bd_addr);

    report_event.event_type = BTS_BT_SRC_EVENT_MAX;
    switch (event)
    {
        case BT_EVENT_ACL_OPENED:
        {
            if (!param.bt.acl_opened->error_code)
            {
                if (BTS_BT_SRC_ADDR_EMPTY(bts_bt_src_env->conn_dev[0]))
                {
                    memcpy(&bts_bt_src_env->conn_dev[0][0], bd_addr, 6);
                }
                else if (BTS_BT_SRC_ADDR_EMPTY(bts_bt_src_env->conn_dev[1]))
                {
                    memcpy(&bts_bt_src_env->conn_dev[1][0], bd_addr, 6);
                }
                btif_me_write_link_superv_timeout(param.bt.acl_opened->conn_handle,
                    BTS_BT_SRC_LINK_TIMEOUT_MS*1000/625);
            }

            memset(bts_bt_src_env->conning_dev, 0, 6);

            report_event.event_type = BTS_BT_SRC_EVENT_ACL_CONN;
            report_event.param.conn.con_idx = param.bt.acl_opened->device_id;
            report_event.param.conn.status  = param.bt.acl_opened->error_code;
            memcpy(report_event.param.conn.addr, bd_addr, 6);
        } break;
        case BT_EVENT_ACL_CLOSED:
        {
            if (!memcmp(&bts_bt_src_env->conn_dev[0][0], bd_addr, 6))
            {
                memset(&bts_bt_src_env->conn_dev[0][0], 0, 6);
            }
            else if (!memcmp(&bts_bt_src_env->conn_dev[1][0], bd_addr, 6))
            {
                memset(&bts_bt_src_env->conn_dev[1][0], 0, 6);
            }

            memset(bts_bt_src_env->conning_dev, 0, 6);

            report_event.event_type = BTS_BT_SRC_EVENT_ACL_DISCONN;
            report_event.param.conn.con_idx = param.bt.acl_closed->device_id;
            report_event.param.conn.status  = param.bt.acl_closed->disc_reason;
            memcpy(report_event.param.conn.addr, bd_addr, 6);
        } break;
        case BT_EVENT_INQUIRY_RESULT:
        {
            if (param.bt.inq_result->eir)
            {
                name_len = btif_me_get_ext_inq_data(param.bt.inq_result->eir, 0x09,
                    (uint8_t *)bts_bt_src_env->bt_name, sizeof(bts_bt_src_env->bt_name) - 1);
                if (name_len)
                {
                    bts_bt_src_env->bt_name[name_len] = 0;
                    report_event.param.scan_report.name = bts_bt_src_env->bt_name;
                }
            }

            report_event.event_type = BTS_BT_SRC_EVENT_SCAN_REPORT;
            report_event.param.scan_report.addr = param.bt.inq_result->remote.address;
            report_event.param.scan_report.rssi = param.bt.inq_result->rssi;
            report_event.param.scan_report.class_of_device = param.bt.inq_result->class_of_device;
        } break;
        case BT_EVENT_INQUIRY_COMPLETE:
        {
            if (param.bt.inq_complete->error_code)
            {
                bts_bt_src_scan_start();
            }
            else
            {
                return 0;
            }
        } break;
#if defined(BT_A2DP_SRC_ROLE)
        case BT_EVENT_A2DP_SOURCE_OPENED:
        {
            bts_bt_src_env->profile_conn_map |= BTS_BT_SRC_PRF_A2DP;
            LOG_I("[%s][%d]: %d, %d!", __FUNCTION__, __LINE__,
                bts_bt_src_env->stream_flg, bts_bt_src_env->stream_flg_original);
            if (bts_bt_src_env->stream_flg != bts_bt_src_env->stream_flg_original)
            {
                bts_bt_src_env->stream_flg = bts_bt_src_env->stream_flg_original;
                if (!osTimerIsRunning(bts_bt_src_env->timer_id))
                {
                    osTimerStart(bts_bt_src_env->timer_id, BTS_BT_SRC_TIMER_DELAY_MS);
                }
            }
        } break;
        case BT_EVENT_A2DP_SOURCE_CLOSED:
        {
            bts_bt_src_env->profile_conn_map &= ~BTS_BT_SRC_PRF_A2DP;
        } break;
        case BT_EVENT_A2DP_SOURCE_STREAM_START:
        {
            conn_hdl = btif_me_get_acl_conn_handle(bd_addr);
            bt_ven_set_music_link(conn_hdl);
            report_event.event_type = BTS_BT_SRC_EVENT_STREAM_START;
            report_event.param.stream_start.con_idx  = con_idx;
            report_event.param.stream_start.status   = BT_SVC_ERROR_NO;
            report_event.param.stream_start.out_type = BT_SVC_AUD_PATH_A2DP;
        } break;
        case BT_EVENT_A2DP_SOURCE_STREAM_SUSPEND:
        case BT_EVENT_A2DP_SOURCE_STREAM_CLOSE:
        {
            bt_ven_set_music_link(INVALID_VENDOR_BT_CONHDL);
            report_event.event_type = BTS_BT_SRC_EVENT_STREAM_STOP;
            report_event.param.stream_stop.con_idx  = con_idx;
            report_event.param.stream_stop.status   = BT_SVC_ERROR_NO;
            report_event.param.stream_stop.out_type = BT_SVC_AUD_PATH_A2DP;
            LOG_I("[%s][%d]: %d!", __FUNCTION__, __LINE__, param.av.stream_close->error_code);
            if (param.av.stream_close->error_code)
            {
                bts_bt_src_env->stream_flg = 0;
            }
        } break;
#endif /* BT_A2DP_SRC_ROLE */
#if defined(BT_HFP_AG_ROLE)
        case BT_EVENT_AG_OPENED:
        {
            bts_bt_src_env->profile_conn_map |= BTS_BT_SRC_PRF_HFP;
            LOG_I("[%s][%d]: %d, %d!", __FUNCTION__, __LINE__,
                bts_bt_src_env->stream_flg, bts_bt_src_env->stream_flg_original);
            if (bts_bt_src_env->stream_flg != bts_bt_src_env->stream_flg_original)
            {
                bts_bt_src_env->stream_flg = bts_bt_src_env->stream_flg_original;
                if (!osTimerIsRunning(bts_bt_src_env->timer_id))
                {
                    osTimerStart(bts_bt_src_env->timer_id, BTS_BT_SRC_TIMER_DELAY_MS);
                }
            }
        } break;
        case BT_EVENT_AG_CLOSED:
        {
            bts_bt_src_env->profile_conn_map &= ~BTS_BT_SRC_PRF_HFP;
        } break;
        case BT_EVENT_AG_AUDIO_OPENED:
        {
            report_event.event_type = BTS_BT_SRC_EVENT_STREAM_START;
            report_event.param.stream_start.con_idx  = con_idx;
            report_event.param.stream_start.status   = BT_SVC_ERROR_NO;
            report_event.param.stream_start.out_type = BT_SVC_AUD_PATH_SCO;
        } break;
        case BT_EVENT_AG_AUDIO_CLOSED:
        {
            report_event.event_type = BTS_BT_SRC_EVENT_STREAM_STOP;
            report_event.param.stream_stop.con_idx  = con_idx;
            report_event.param.stream_stop.status   = BT_SVC_ERROR_NO;
            report_event.param.stream_stop.out_type = BT_SVC_AUD_PATH_SCO;
            LOG_I("[%s][%d]: %d!", __FUNCTION__, __LINE__, param.ag.audio_closed->error_code);
            if (param.ag.audio_closed->error_code != 0x16)
            {
                bts_bt_src_env->stream_flg = 0;
            }
        } break;
#endif /* BT_HFP_AG_ROLE */
        default:
            return 0;
    }

    if ((report_event.event_type != BTS_BT_SRC_EVENT_MAX) &&
        bts_bt_src_env->event_callback)
    {
        bts_bt_src_env->event_callback(&report_event);
    }

    return 0;
}

static uint8_t* bts_bt_src_get_paly_dev(bts_bt_src_env_t* env)
{
    uint8_t* play_dev_addr = NULL;

    if (!BTS_BT_SRC_ADDR_EMPTY(env->conn_dev[0]))
    {
        play_dev_addr = &env->conn_dev[0][0];
    }
    else if (!BTS_BT_SRC_ADDR_EMPTY(env->conn_dev[1]))
    {
        play_dev_addr = &env->conn_dev[1][0];
    }

    if (!play_dev_addr)
    {
        LOG_I("[%s][%d]: not conn dev", __FUNCTION__, __LINE__);
    }

    return play_dev_addr;
}

static void bts_bt_src_path_stream_start_timer(void *argument)
{
    uint8_t* play_dev_addr = NULL;
    bts_bt_src_env_t* env = (bts_bt_src_env_t*)argument;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, env->stream_flg);
    play_dev_addr = bts_bt_src_get_paly_dev(env);
    if (!play_dev_addr)
    {
        return;
    }

    if (BTS_BT_SRC_GET_BIT(env->stream_flg, BTS_BT_SRC_DIRECTION_RX))
    {
        env->output_path.close();
        bts_bt_src_ag_func_get(&env->output_path);
        env->output_path.open();
        env->output_path.stream_start(play_dev_addr, env->out_audio_param);
    }
    else if(BTS_BT_SRC_GET_BIT(env->stream_flg, BTS_BT_SRC_DIRECTION_TX))
    {
        env->output_path.close();
        bts_bt_src_a2dp_func_get(&env->output_path);
        env->output_path.open();
        env->output_path.stream_start(play_dev_addr, env->out_audio_param);
    }
    else
    {
        LOG_E("[%s][%d]:", __FUNCTION__, __LINE__);
    }
}

int bts_bt_src_open(bts_bt_src_open_t* param)
{
    uint32_t masks;
    osTimerAttr_t timer_attr = {0};

    if (bts_bt_src_env)
    {
        LOG_W("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    bts_bt_src_env = (bts_bt_src_env_t*)bt_svc_base_buf_malloc(sizeof(bts_bt_src_env_t));
    if (!bts_bt_src_env)
    {
        LOG_E("[%s][%d]:malloc fail", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_INS_RESOURCES;
    }

    switch (param->input_type)
    {
        case BT_SVC_AUD_PATH_LINEIN:
        case BT_SVC_AUD_PATH_I2S:
        case BT_SVC_AUD_PATH_AMIC:
        case BT_SVC_AUD_PATH_DMIC:
        {
            bts_bt_src_env->out_audio_param = NULL;
            bts_bt_src_input_af_get(&bts_bt_src_env->input_path);
        } break;
        case BT_SVC_AUD_PATH_USB:
        {
            bts_bt_src_env->out_audio_param = &bts_bt_src_env->audio_param;
            bts_bt_src_input_usb_get(&bts_bt_src_env->input_path);
        } break;
        default:
        {
            LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, param->input_type);
            return BT_SVC_ERROR_UNSUPPORT;
        }
    }

    if (param->profile_map & BTS_BT_SRC_PRF_A2DP)
    {
        bts_bt_src_a2dp_func_get(&bts_bt_src_env->output_path);
    }
    else if (param->profile_map & BTS_BT_SRC_PRF_HFP)
    {
        bts_bt_src_ag_func_get(&bts_bt_src_env->output_path);
    }
    else
    {
        LOG_E("[%s][%d]: profile=0x%x", __FUNCTION__, __LINE__, param->profile_map);
        return BT_SVC_ERROR_UNSUPPORT;
    }

    masks = BT_EVENT_MASK_LINK_GROUP|BT_EVENT_MASK_HFP_AG_GROUP|BT_EVENT_MASK_A2DP_SRC_GROUP;
    bt_add_event_callback(bts_bt_src_event_cb, masks);

    timer_attr.name = BTS_BT_SRC_TIMER_NAME;
    bts_bt_src_env->timer_id = osTimerNew(bts_bt_src_path_stream_start_timer,
        osTimerOnce, bts_bt_src_env, &timer_attr);
    if (!bts_bt_src_env->timer_id)
    {
        LOG_E("creat timer fail!!!");
    }

    for (int i=0; i<BTS_BT_SRC_DIRECTION_MAX; i++)
    {
        bts_bt_src_env->pre_vol[i] = BTS_BT_SRC_VOL_INVALID;
    }

    bts_bt_src_env->output_path.open();
    bts_bt_src_env->input_path->open(param->input_type);

    bts_bt_src_env->audio_param.playback_sample_rate = param->input_param.playback.sample_rate;
    bts_bt_src_env->audio_param.playback_ch_num = param->input_param.playback.ch_num;
    bts_bt_src_env->audio_param.playback_bits_byte = param->input_param.playback.bits_byte;
    bts_bt_src_env->audio_param.playback_frame_size = param->input_param.playback.frame_size;
    bts_bt_src_env->audio_param.capture_sample_rate = param->input_param.capture.sample_rate;
    bts_bt_src_env->audio_param.capture_ch_num = param->input_param.capture.ch_num;
    bts_bt_src_env->audio_param.capture_bits_byte = param->input_param.capture.bits_byte;
    bts_bt_src_env->audio_param.capture_frame_size = param->input_param.capture.frame_size;

    bts_bt_src_env->auto_switch       = param->auto_switch;
    bts_bt_src_env->input_type        = param->input_type;
    bts_bt_src_env->profile_map       = param->profile_map;
    bts_bt_src_env->event_callback    = param->event_callback;

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_close(void)
{
    if (!bts_bt_src_env)
    {
        LOG_W("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    // Stop stream
    bts_bt_src_stream(false, BTS_BT_SRC_DIRECTION_TX_RX);

    if (bts_bt_src_env->timer_id)
    {
        osTimerDelete(bts_bt_src_env->timer_id);
        memset(&bts_bt_src_env->timer_id, 0, sizeof(bts_bt_src_env->timer_id));
    }

    bts_bt_src_env->input_path->close();
    bts_bt_src_env->output_path.close();

    bes_bt_app_stop_inquiry();
    app_bt_source_disconnect_mobile_connections();

    bt_svc_base_buf_free(bts_bt_src_env);
    bts_bt_src_env = NULL;

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_scan_start(void)
{
    if (!bts_bt_src_env)
    {
        LOG_W("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    bes_bt_me_start_inquiry(BTIF_BT_IAC_GIAC, 0x30, 0);

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_scan_stop(void)
{
    if (!bts_bt_src_env)
    {
        LOG_W("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    bes_bt_app_stop_inquiry();

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_conn(uint8_t* addr, uint32_t timeout_ms)
{
    if (!bts_bt_src_env)
    {
        LOG_W("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    if (!BTS_BT_SRC_ADDR_EMPTY(bts_bt_src_env->conning_dev))
    {
        return BT_SVC_ERROR_BUSY;
    }

    if (timeout_ms)
    {
        timeout_ms = (timeout_ms > BTS_BT_SRC_CONN_REQ_TIMEOUT_MS)? BTS_BT_SRC_CONN_REQ_TIMEOUT_MS : timeout_ms;
        btif_me_write_page_timeout(timeout_ms*8/5);
    }
    app_bt_source_set_connectable_state(false);

    if (bts_bt_src_env->profile_map & BTS_BT_SRC_PRF_A2DP)
    {
        bt_source_reconnect_a2dp_profile((bt_bdaddr_t*)addr);
    }
    if (bts_bt_src_env->profile_map & BTS_BT_SRC_PRF_AVRCP)
    {
        bt_source_reconnect_avrcp_profile((bt_bdaddr_t*)addr);
    }
    if (bts_bt_src_env->profile_map & BTS_BT_SRC_PRF_HFP)
    {
        bt_source_reconnect_hfp_profile((bt_bdaddr_t*)addr);
    }

    memcpy(bts_bt_src_env->conning_dev, addr, 6);

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_conn_cancel(void)
{
    if (BTS_BT_SRC_ADDR_EMPTY(bts_bt_src_env->conning_dev))
    {
        return BT_SVC_ERROR_OPER_PRO;
    }
    btif_me_set_creating_source_link((bt_bdaddr_t *)bts_bt_src_env->conning_dev, 0);
    btif_hci_cancel_create_connection((bt_bdaddr_t *)bts_bt_src_env->conning_dev);

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_disconn(uint8_t* addr)
{
    if (!bts_bt_src_env)
    {
        LOG_W("[%s][%d]:!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    app_bt_source_disconnect_mobile_connections();

    return BT_SVC_ERROR_NO;
}

int bts_bt_src_stream(bool operate, uint8_t directiom)
{
    uint8_t ret = BT_SVC_ERROR_NO;

    if (!bts_bt_src_env)
    {
        LOG_W("[%s][%d]:!", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    if (bts_bt_src_env->input_path->stream_set)
    {
        ret = bts_bt_src_env->input_path->stream_set(operate, directiom);
    }
    else
    {
        ret = BT_SVC_ERROR_UNSUPPORT;
    }

    return ret;
}

int bts_bt_src_event_report(bts_bt_src_event_t* event)
{
    if (bts_bt_src_env->event_callback)
    {
        bts_bt_src_env->event_callback(event);
    }
    return BT_SVC_ERROR_NO;
}

int bts_bt_src_stream_start(uint8_t direction, bts_bt_src_stream_param_t* param)
{
    uint8_t* play_dev_addr = NULL;
    uint32_t timeout_ms = 0;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, direction);
    BTS_BT_SRC_SET_BIT(bts_bt_src_env->stream_flg_original, 1, direction);

    if (param)
    {
        memcpy(&bts_bt_src_env->audio_param, param, sizeof(bts_bt_src_env->audio_param));
    }

    if (bts_bt_src_env->input_type == BT_SVC_AUD_PATH_USB)
    {
        timeout_ms = BTS_BT_SRC_TIMER_LONG_DELAY_MS;
    }
    else
    {
        timeout_ms = BTS_BT_SRC_TIMER_DELAY_MS;
    }

    play_dev_addr = bts_bt_src_get_paly_dev(bts_bt_src_env);
    if (!play_dev_addr)
    {
        return BT_SVC_ERROR_OPER_PRO;
    }

    if ((bts_bt_src_env->auto_switch) &&
        (bts_bt_src_env->profile_conn_map & BTS_BT_SRC_PRF_A2DP) &&
        (bts_bt_src_env->profile_conn_map & BTS_BT_SRC_PRF_HFP))
    {
        if (!bts_bt_src_env->stream_flg)
        {
            osTimerStart(bts_bt_src_env->timer_id, timeout_ms);
        }
        else
        {
            if ((direction == BTS_BT_SRC_DIRECTION_RX) && !osTimerIsRunning(bts_bt_src_env->timer_id))
            {
                bts_bt_src_env->output_path.stream_stop();
                BTS_BT_SRC_SET_BIT(bts_bt_src_env->stream_flg, 1, BTS_BT_SRC_DIRECTION_TX);
                osTimerStart(bts_bt_src_env->timer_id, timeout_ms);
            }
        }
        BTS_BT_SRC_SET_BIT(bts_bt_src_env->stream_flg, 1, direction);
        return BT_SVC_ERROR_NO;
    }
    else
    {
        LOG_I("[%s][%d]: 0x%x,0x%x", __FUNCTION__, __LINE__,
            bts_bt_src_env->auto_switch, bts_bt_src_env->profile_conn_map);
        if ((!bts_bt_src_env->stream_flg) && bts_bt_src_env->output_path.stream_start)
        {
            BTS_BT_SRC_SET_BIT(bts_bt_src_env->stream_flg, 1, direction);
            if (!osTimerIsRunning(bts_bt_src_env->timer_id))
            {
                osTimerStart(bts_bt_src_env->timer_id, timeout_ms);
            }
        }
    }

    return BT_SVC_ERROR_UNKNOW;
}

int bts_bt_src_stream_stop(uint8_t direction)
{
    uint8_t temp_stream_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, direction);
    BTS_BT_SRC_SET_BIT(bts_bt_src_env->stream_flg_original, 0, direction);

    temp_stream_flg = bts_bt_src_env->stream_flg;
    BTS_BT_SRC_SET_BIT(bts_bt_src_env->stream_flg, 0, direction);
    if ((bts_bt_src_env->auto_switch) &&
        (bts_bt_src_env->profile_conn_map & BTS_BT_SRC_PRF_A2DP) &&
        (bts_bt_src_env->profile_conn_map & BTS_BT_SRC_PRF_HFP))
    {
        if (osTimerIsRunning(bts_bt_src_env->timer_id))
        {
            LOG_I("[%s][%d]: stream not started", __FUNCTION__, __LINE__);
            return BT_SVC_ERROR_NO;
        }

        if (bts_bt_src_env->output_path.stream_stop)
        {
            bts_bt_src_env->output_path.stream_stop();
        }

        if (direction == BTS_BT_SRC_DIRECTION_RX)
        {
            osTimerStart(bts_bt_src_env->timer_id, BTS_BT_SRC_TIMER_DELAY_MS);
        }

        return BT_SVC_ERROR_NO;
    }
    else
    {
        if ((!bts_bt_src_env->stream_flg) && temp_stream_flg
            && bts_bt_src_env->output_path.stream_stop)
        {
            return bts_bt_src_env->output_path.stream_stop();
        }
    }

    return BT_SVC_ERROR_UNKNOW;
}

int bts_bt_src_data_send(uint8_t* data, uint32_t data_len)
{
    if (bts_bt_src_env->output_path.data_send)
    {
        return bts_bt_src_env->output_path.data_send(data, data_len);
    }

    return BT_SVC_ERROR_UNKNOW;
}

int bts_bt_src_data_get(uint8_t* data, uint32_t data_len)
{
    if (bts_bt_src_env->output_path.data_get)
    {
        return bts_bt_src_env->output_path.data_get(data, data_len);
    }

    return BT_SVC_ERROR_UNKNOW;
}

int bts_bt_src_vol_set(uint8_t direction, int level)
{
    LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__, direction, level);
    if (bts_bt_src_env->pre_vol[direction] == level)
    {
        return BT_SVC_ERROR_NO;
    }

    if (bts_bt_src_env->output_path.stream_vol_set)
    {
        bts_bt_src_env->pre_vol[direction] = level;
        return bts_bt_src_env->output_path.stream_vol_set(direction, level);
    }

    return BT_SVC_ERROR_UNKNOW;
}

#else
int bts_bt_src_open(bts_bt_src_open_t* param)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

int bts_bt_src_close(void)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

int bts_bt_src_scan_start(void)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

int bts_bt_src_scan_stop(void)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

int bts_bt_src_conn(uint8_t* addr)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

int bts_bt_src_conn_cancel(void)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

int bts_bt_src_disconn(uint8_t* addr)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

int bts_bt_src_stream(bool operate, uint8_t directiom)
{
    return BT_SVC_ERROR_UNSUPPORT;
}
#endif //BT_SOURCE
