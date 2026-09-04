/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "string.h"
#include "cmsis_os.h"
#include "bt_service.h"
#include "bt_service_buf.h"
#include "bthost_logger.h"
#include "bt_service_thread.h"
#include "bt_svc_lea_uc_client_api.h"
#include "bt_svc_lea_bc_source_api.h"
#include "bta_dongle.h"

#include "factory_section.h"
#include "bts_bt_src_if.h"
#include "usb_audio_app.h"

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/
#define BTS_DONGLE_TIMER_NAME     "bts_dongle_timer"
#define BTS_DONGLE_TIMER_DELAY_MS 2000

#define BTA_DONGLE_ADDR_EMPTY(addr) (!(addr[0] || addr[1] || addr[2] |addr[3] || addr[4] || addr[5]))
#define BTA_DONGLE_CHECK_SIZE_TYPE(dataType, nBytes) typedef POSSIBLY_UNUSED char bta_dongle_##dataType[(sizeof(dataType) == (nBytes)) ? 1 : -1]

/*****************************  type defination ********************************/
typedef struct
{
    bta_dongle_info_t        info;
    osTimerId               timer_id;
} bta_dongle_env_t;

/*****************************  variable defination *****************************/
static bta_dongle_env_t* bta_dongle_env = NULL;

/*****************************  function declaration ****************************/

WEAK int bts_lea_uc_cli_open(bt_svc_lea_uc_cli_param_t* param)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

WEAK int bts_lea_uc_cli_reconfig(bt_svc_lea_uc_cli_input_param_t *audio_in, bt_svc_lea_uc_cli_output_param_t *cis_out)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

WEAK int bts_lea_uc_cli_release_all_stream(void)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

WEAK int bts_lea_uc_cli_discovery(const uint8_t *ble_addr)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

WEAK int bt_svc_lea_bc_src_open(bt_svc_lea_bc_src_param_t *param_info)
{
    return BT_SVC_ERROR_UNSUPPORT;
}

static uint8_t bta_dongle_get_audio_path(uint8_t data_path)
{
    uint8_t audio_path = BT_SVC_AUD_PATH_UNKONW;

    switch (data_path)
    {
        case BTA_DONGLE_DATA_PATH_LINEIN:
            audio_path = BT_SVC_AUD_PATH_LINEIN;
            break;
        case BTA_DONGLE_DATA_PATH_I2S:
            audio_path = BT_SVC_AUD_PATH_I2S;
            break;
        case BTA_DONGLE_DATA_PATH_AMIC:
            audio_path = BT_SVC_AUD_PATH_AMIC;
            break;
        case BTA_DONGLE_DATA_PATH_DMIC:
            audio_path = BT_SVC_AUD_PATH_DMIC;
            break;
        case BTA_DONGLE_DATA_PATH_USB:
            audio_path = BT_SVC_AUD_PATH_USB;
            break;
        case BTA_DONGLE_DATA_PATH_WIFI:
            audio_path = BT_SVC_AUD_PATH_WIFI;
            break;
        case BTA_DONGLE_DATA_PATH_A2DP:
            audio_path = BT_SVC_AUD_PATH_A2DP;
            break;
        case BTA_DONGLE_DATA_PATH_SCO:
            audio_path = BT_SVC_AUD_PATH_SCO;
            break;
        case BTA_DONGLE_DATA_PATH_LEA_UC:
            audio_path = BT_SVC_AUD_PATH_LEA_UC;
            break;
        case BTA_DONGLE_DATA_PATH_LEA_BC:
            audio_path = BT_SVC_AUD_PATH_LEA_BC;
            break;
        case BTA_DONGLE_DATA_PATH_SMF:
            audio_path = BT_SVC_AUD_PATH_SMF;
            break;
        case BTA_DONGLE_DATA_PATH_SPDIF:
            audio_path = BT_SVC_AUD_PATH_SPDIF;
            break;
        case BTA_DONGLE_DATA_PATH_USER:
            audio_path = BT_SVC_AUD_PATH_USER;
            break;
        default:
            break;
    }

    return audio_path;
}

void bta_dongle_event_report(bta_dongle_event_t* event)
{
    if(bta_dongle_env && (bta_dongle_env->info.open_param.event_cb))
    {
        bta_dongle_env->info.open_param.event_cb(event);
    }
}

void bta_dongle_acl_change(bool connected, uint8_t* addr)
{
    if (connected)
    {
        for (int idx=0; idx < BTA_DONGLE_CONN_DEV_MAX; idx++)
        {
            if (BTA_DONGLE_ADDR_EMPTY(bta_dongle_env->info.conn_dev[idx]))
            {
                memcpy(&bta_dongle_env->info.conn_dev[idx][0], addr, 6);
                bta_dongle_env->info.conn_dev_count++;
                break;
            }
        }
    }
    else
    {
        if (!bta_dongle_env->info.conn_dev_count)
        {
            return;
        }

        for (int idx=0; idx < BTA_DONGLE_CONN_DEV_MAX; idx++)
        {
            if (!memcmp(&bta_dongle_env->info.conn_dev[idx][0], addr, 6))
            {
                memset(&bta_dongle_env->info.conn_dev[idx][0], 0, 6);
                bta_dongle_env->info.conn_dev_count--;
                break;
            }
        }
    }
}

void bta_dongle_classic_event_cb_handler(uint8_t* param, int len)
{
    bta_dongle_event_t event_report = {0};
    bts_bt_src_event_t* event = (bts_bt_src_event_t*)param;

    if (!bta_dongle_env)
    {
        return;
    }

    switch (event->event_type)
    {
        case BTS_BT_SRC_EVENT_ACL_CONN:
        {
            if (event->param.conn.status == BTA_DONGLE_ERROR_NO)
            {
                bta_dongle_acl_change(true, event->param.conn.addr);
            }

            event_report.event = BTA_DONGLE_EVENT_DEV_CONN;
            event_report.param.dev_conn.con_idx = event->param.conn.con_idx;
            event_report.param.dev_conn.status = event->param.conn.status;
            memcpy(event_report.param.dev_conn.addr, event->param.conn.addr, 6);
        } break;
        case BTS_BT_SRC_EVENT_ACL_DISCONN:
        {
            bta_dongle_acl_change(false, event->param.disconn.addr);

            if (event->param.disconn.status == 0x02)
            {
                event_report.event = BTA_DONGLE_EVENT_DEV_CONN_CANCEL;
                event_report.param.dev_conn_cancel.status = BTA_DONGLE_ERROR_NO;
            }
            else
            {
                event_report.event = BTA_DONGLE_EVENT_DEV_DISCONN;
                event_report.param.dev_disconn.con_idx = event->param.disconn.con_idx;
                event_report.param.dev_disconn.status = event->param.disconn.status;
                memcpy(event_report.param.dev_disconn.addr, event->param.disconn.addr, 6);
            }
        } break;
        case BTS_BT_SRC_EVENT_STREAM_START:
        {
            event_report.event = BTA_DONGLE_EVENT_STREAM_START;
            event_report.param.stream_start.con_idx  = event->param.stream_start.con_idx;
            event_report.param.stream_start.status   = event->param.stream_start.status;
            event_report.param.stream_start.out_type = event->param.stream_start.out_type;
        } break;
        case BTS_BT_SRC_EVENT_STREAM_STOP:
        {
            event_report.event = BTA_DONGLE_EVENT_STREAM_STOP;
            event_report.param.stream_stop.con_idx  = event->param.stream_stop.con_idx;
            event_report.param.stream_stop.status   = event->param.stream_stop.status;
            event_report.param.stream_stop.out_type = event->param.stream_stop.out_type;
        } break;
        default:
            break;
    }

    bta_dongle_event_report(&event_report);
}

void bta_dongle_classic_event_cb(bts_bt_src_event_t* event)
{
    bta_dongle_event_t event_report = {0};

    if (event->event_type == BTS_BT_SRC_EVENT_SCAN_REPORT)
    {
        event_report.event = BTA_DONGLE_EVENT_SCAN_REPORT;
        event_report.param.scan_report.addr= event->param.scan_report.addr;
        event_report.param.scan_report.name= event->param.scan_report.name;
        event_report.param.scan_report.rssi= event->param.scan_report.rssi;
        event_report.param.scan_report.class_of_device= event->param.scan_report.class_of_device;
        bta_dongle_event_report(&event_report);
    }
    else
    {
        bt_svc_base_thread_run_func(bta_dongle_classic_event_cb_handler,
            (uint8_t*)event, sizeof(bts_bt_src_event_t));
    }
}

int bta_dongle_a2dp_open(bta_dongle_open_t *param)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bts_bt_src_open_t a2dp_src_param = {0};

    a2dp_src_param.input_type      = param->input_type;
    a2dp_src_param.profile_map    |= BTS_BT_SRC_PRF_A2DP;
    a2dp_src_param.profile_map    |= BTS_BT_SRC_PRF_AVRCP;
    a2dp_src_param.profile_map    |= BTS_BT_SRC_PRF_HFP;
    a2dp_src_param.auto_switch     = param->output_param.a2dp.auto_switch;
    a2dp_src_param.event_callback = bta_dongle_classic_event_cb;


    if (param->input_type == BTA_DONGLE_DATA_PATH_LINEIN ||
        param->input_type == BTA_DONGLE_DATA_PATH_I2S ||
        param->input_type == BTA_DONGLE_DATA_PATH_AMIC ||
        param->input_type == BTA_DONGLE_DATA_PATH_DMIC)
    {
        a2dp_src_param.input_param.playback.sample_rate = param->input_param.af.playback_sample_rate;
        a2dp_src_param.input_param.playback.ch_num = param->input_param.af.playback_ch_num;
        a2dp_src_param.input_param.playback.bits_byte = param->input_param.af.playback_bits_byte;
        if (param->input_param.af.playback_duration_ms)
        {
            a2dp_src_param.input_param.playback.frame_size = param->input_param.af.playback_sample_rate *
                param->input_param.af.playback_ch_num *
                param->input_param.af.playback_bits_byte * param->input_param.af.playback_duration_ms/1000;
        }

        a2dp_src_param.input_param.capture.sample_rate = param->input_param.af.capture_sample_rate;
        a2dp_src_param.input_param.capture.ch_num = param->input_param.af.capture_ch_num;
        a2dp_src_param.input_param.capture.bits_byte = param->input_param.af.capture_bits_byte;
        if (param->input_param.af.capture_duration_ms)
        {
            a2dp_src_param.input_param.capture.frame_size = param->input_param.af.capture_sample_rate *
                param->input_param.af.capture_ch_num *
                param->input_param.af.capture_bits_byte * param->input_param.af.capture_duration_ms/1000;
        }
    }

    ret = bts_bt_src_open(&a2dp_src_param);
    if (ret != BTA_DONGLE_ERROR_NO)
    {
        return ret;
    }

    return ret;
}

int bta_dongle_sco_open(bta_dongle_open_t *param)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bts_bt_src_open_t sco_src_param = {0};

    sco_src_param.input_type      = param->input_type;
    sco_src_param.profile_map    |= BTS_BT_SRC_PRF_HFP;
    sco_src_param.event_callback = bta_dongle_classic_event_cb;

    ret = bts_bt_src_open(&sco_src_param);
    if (ret != BTA_DONGLE_ERROR_NO)
    {
        return ret;
    }

    return ret;
}

void bta_dongle_lea_uc_event_cb_handler(uint8_t* param, int len)
{
    bta_dongle_event_t event_report = {0};
    bt_svc_lea_uc_cli_event_t* event = (bt_svc_lea_uc_cli_event_t*)param;

    if (!bta_dongle_env)
    {
        return;
    }

    switch (event->event_type)
    {
        case BTS_LEA_UC_CLI_EVENT_ACL_CONN:
        {
            if (event->param.conn.status == BTA_DONGLE_ERROR_NO)
            {
                bta_dongle_acl_change(true, event->param.conn.addr);
            }

            event_report.event = BTA_DONGLE_EVENT_DEV_CONN;
            event_report.param.dev_conn.con_idx = event->param.conn.con_idx;
            event_report.param.dev_conn.status  = event->param.conn.status;
            memcpy(event_report.param.dev_conn.addr, event->param.conn.addr, 6);
        } break;
        case BTS_LEA_UC_CLI_EVENT_ACL_DISCONN:
        {
            bta_dongle_acl_change(false, event->param.conn.addr);

            if (event->param.disconn.status == 0x02)
            {
                event_report.event = BTA_DONGLE_EVENT_DEV_CONN_CANCEL;
                event_report.param.dev_conn_cancel.status = BTA_DONGLE_ERROR_NO;
            }
            else
            {
                event_report.event = BTA_DONGLE_EVENT_DEV_DISCONN;
                event_report.param.dev_disconn.con_idx = event->param.disconn.con_idx;
                event_report.param.dev_disconn.status = event->param.disconn.status;
                memcpy(event_report.param.dev_disconn.addr, event->param.conn.addr, 6);
            }
        } break;
        case BTS_LEA_UC_CLI_EVENT_STREAM_START:
        {
            event_report.event = BTA_DONGLE_EVENT_STREAM_START;
            event_report.param.stream_start.con_idx = event->param.stream_start.con_idx;
            event_report.param.stream_start.status = BTA_DONGLE_ERROR_NO;
            event_report.param.stream_start.out_type = BT_SVC_AUD_PATH_LEA_UC;
        } break;
        case BTS_LEA_UC_CLI_EVENT_STREAM_STOP:
        {
            event_report.event = BTA_DONGLE_EVENT_STREAM_STOP;
            event_report.param.stream_stop.con_idx = event->param.stream_stop.con_idx;
            event_report.param.stream_stop.status = BTA_DONGLE_ERROR_NO;
            event_report.param.stream_stop.out_type = BT_SVC_AUD_PATH_LEA_UC;
        } break;
        case BTS_LEA_UC_CLI_EVENT_CAPA_REPORT:
        {
            event_report.event = BTA_DONGLE_EVENT_LEA_UC_EVENT;
            event_report.param.lea_uc_evt.con_idx = event->param.capa_report.con_idx;
            event_report.param.lea_uc_evt.event = BTA_DONGLE_LEA_UC_EVT_CAPA_RECORD;
            event_report.param.lea_uc_evt.capa_record.pac_lid = event->param.capa_report.pac_lid;
            event_report.param.lea_uc_evt.capa_record.direction = event->param.capa_report.direction;
            event_report.param.lea_uc_evt.capa_record.total_num = event->param.capa_report.total_num;
            memcpy(event_report.param.lea_uc_evt.capa_record.codec_id,
                   event->param.capa_report.codec_id, 5);
            memcpy(&event_report.param.lea_uc_evt.capa_record.basic,
                   &event->param.capa_report.basic, sizeof(event->param.capa_report.basic));
            event_report.param.lea_uc_evt.capa_record.preferred_contexts = event->param.capa_report.preferred_contexts;
        } break;
        case BTS_LEA_UC_CLI_EVENT_AVA_CONTEXT:
        {
            event_report.event = BTA_DONGLE_EVENT_LEA_UC_EVENT;
            event_report.param.lea_uc_evt.con_idx = event->param.ava_context.con_idx;
            event_report.param.lea_uc_evt.event = BTA_DONGLE_LEA_UC_EVT_AVA_CONTEXT;
            event_report.param.lea_uc_evt.ava_context.sink_context = event->param.ava_context.sink_context;
            event_report.param.lea_uc_evt.ava_context.src_context = event->param.ava_context.src_context;
        } break;
        case BTS_LEA_UC_CLI_EVENT_SUPP_CONTEXT:
        {
            event_report.event = BTA_DONGLE_EVENT_LEA_UC_EVENT;
            event_report.param.lea_uc_evt.con_idx = event->param.supp_context.con_idx;
            event_report.param.lea_uc_evt.event = BTA_DONGLE_LEA_UC_EVT_SUPP_CONTEXT;
            event_report.param.lea_uc_evt.supp_context.sink_context = event->param.supp_context.sink_context;
            event_report.param.lea_uc_evt.supp_context.src_context = event->param.supp_context.src_context;
        } break;
        case BTS_LEA_UC_CLI_EVENT_AUD_LOCATION:
        {
            event_report.event = BTA_DONGLE_EVENT_LEA_UC_EVENT;
            event_report.param.lea_uc_evt.con_idx = event->param.aud_location.con_idx;
            event_report.param.lea_uc_evt.event = BTA_DONGLE_LEA_UC_EVT_AUD_LOCATION;
            event_report.param.lea_uc_evt.aud_location.direction = event->param.aud_location.direction;
            event_report.param.lea_uc_evt.aud_location.aud_location_bf = event->param.aud_location.aud_location_bf;
        } break;
        case BTS_LEA_UC_CLI_EVENT_ASE_STATE:
        {
            event_report.event = BTA_DONGLE_EVENT_LEA_UC_EVENT;
            event_report.param.lea_uc_evt.con_idx = event->param.ase_state.con_idx;
            event_report.param.lea_uc_evt.event = BTA_DONGLE_LEA_UC_EVT_ASE_STATE;
            event_report.param.lea_uc_evt.ase_state.ase_id = event->param.ase_state.ase_id;
            event_report.param.lea_uc_evt.ase_state.direction = event->param.ase_state.direction;
            event_report.param.lea_uc_evt.ase_state.ase_state = event->param.ase_state.ase_state;
        } break;
        case BTS_LEA_UC_CLI_EVENT_CIS_QUALITY:
        {
            event_report.event = BTA_DONGLE_EVENT_LEA_UC_EVENT;
            event_report.param.lea_uc_evt.con_idx = event->param.cis_quality.con_idx;
            event_report.param.lea_uc_evt.event = BTA_DONGLE_LEA_UC_EVT_CIS_QUALITY;
            event_report.param.lea_uc_evt.cis_quality.status = event->param.cis_quality.status;
            event_report.param.lea_uc_evt.cis_quality.cis_hdl = event->param.cis_quality.cis_hdl;
            event_report.param.lea_uc_evt.cis_quality.ase_id_sink = event->param.cis_quality.ase_id_sink;
            event_report.param.lea_uc_evt.cis_quality.ase_id_src = event->param.cis_quality.ase_id_src;
            event_report.param.lea_uc_evt.cis_quality.quality =
                                    *(bta_dongle_lea_iso_quality_t *)&(event->param.cis_quality.quality);
        } break;
        default:
            break;
    }

    bta_dongle_event_report(&event_report);
}

void bta_dongle_lea_uc_event_cb(bt_svc_lea_uc_cli_event_t* event)
{
    bta_dongle_event_t event_report = {0};

    if (event->event_type == BTS_LEA_UC_CLI_EVENT_SCAN_REPORT)
    {
        event_report.event = BTA_DONGLE_EVENT_SCAN_REPORT;
        event_report.param.scan_report.addr      = event->param.scan_report.addr;
        event_report.param.scan_report.addr_type = event->param.scan_report.addr_type;
        event_report.param.scan_report.name      = event->param.scan_report.name;
        event_report.param.scan_report.rssi      = event->param.scan_report.rssi;
        event_report.param.scan_report.data_len  = event->param.scan_report.data_len;
        event_report.param.scan_report.data      = event->param.scan_report.data;
        bta_dongle_event_report(&event_report);
    }
    else
    {
        bt_svc_base_thread_run_func(bta_dongle_lea_uc_event_cb_handler,
            (uint8_t*)event, sizeof(bt_svc_lea_uc_cli_event_t));
    }
}

int bta_dongle_lea_uc_open(bta_dongle_open_t *param)
{
    bt_svc_lea_uc_cli_param_t lea_uc_param = {0};

    lea_uc_param.manual_discovery = param->conn_prf_manual;
    lea_uc_param.input_type       = param->input_type;
    lea_uc_param.play_mode        = BT_SVC_LEA_UC_CLI_PLAY_ONE_CIS;

    if (lea_uc_param.input_type == BT_SVC_AUD_PATH_USB)
    {
        lea_uc_param.input_param.tx_rx_integrated = param->input_param.usb.tx_rx_integrated;
    }
    else
    {
        lea_uc_param.input_param.playback.sample_rate = param->input_param.af.playback_sample_rate;
        lea_uc_param.input_param.playback.ch_num = param->input_param.af.playback_ch_num;
        lea_uc_param.input_param.playback.bits_byte = param->input_param.af.playback_bits_byte;
        if (param->input_param.af.playback_duration_ms)
        {
            lea_uc_param.input_param.playback.frame_size = param->input_param.af.playback_sample_rate *
                param->input_param.af.playback_ch_num *
                param->input_param.af.playback_bits_byte * param->input_param.af.playback_duration_ms/1000;
        }

        lea_uc_param.input_param.capture.sample_rate = param->input_param.af.capture_sample_rate;
        lea_uc_param.input_param.capture.ch_num = param->input_param.af.capture_ch_num;
        lea_uc_param.input_param.capture.bits_byte = param->input_param.af.capture_bits_byte;
        if (param->input_param.af.capture_duration_ms)
        {
            lea_uc_param.input_param.capture.frame_size = param->input_param.af.capture_sample_rate *
                param->input_param.af.capture_ch_num *
                param->input_param.af.capture_bits_byte * param->input_param.af.capture_duration_ms/1000;
        }
    }

    BTA_DONGLE_CHECK_SIZE_TYPE(bta_dongle_path_lea_uc_t, sizeof(lea_uc_param.output_param));

    memcpy(&lea_uc_param.output_param, &param->output_param.lea_uc, sizeof(lea_uc_param.output_param));
    lea_uc_param.event_callback   = bta_dongle_lea_uc_event_cb;
    return bts_lea_uc_cli_open(&lea_uc_param);
}

int bta_dongle_lea_uc_reconfig(bta_dongle_path_param_u *input, bta_dongle_path_param_u *output)
{
    bt_svc_lea_uc_cli_input_param_t audio_in = {0};
    bt_svc_lea_uc_cli_output_param_t cis_out = {0};

    if (input != NULL)
    {
        audio_in.playback.sample_rate = input->af.playback_sample_rate;
        audio_in.playback.ch_num = input->af.playback_ch_num;
        audio_in.playback.bits_byte = input->af.playback_bits_byte;

        if (input->af.playback_duration_ms)
        {
            audio_in.playback.frame_size =
                input->af.playback_sample_rate * input->af.playback_duration_ms *
                input->af.playback_ch_num * input->af.playback_bits_byte / 1000;
        }

        audio_in.capture.sample_rate = input->af.capture_sample_rate;
        audio_in.capture.ch_num = input->af.capture_ch_num;
        audio_in.capture.bits_byte = input->af.capture_bits_byte;
        if (input->af.capture_duration_ms)
        {
            audio_in.capture.frame_size =
                input->af.capture_sample_rate * input->af.capture_duration_ms *
                input->af.capture_ch_num * input->af.capture_bits_byte / 1000;
        }
    }

    if (output != NULL)
    {
        BTA_DONGLE_CHECK_SIZE_TYPE(bta_dongle_path_lea_uc_t, sizeof(bt_svc_lea_uc_cli_output_param_t ));

        memcpy(&cis_out, &output->lea_uc, sizeof(cis_out));
    }

    return bts_lea_uc_cli_reconfig(&audio_in, &cis_out);
}

void bta_dongle_lea_bc_event_cb_handler(uint8_t* param, int len)
{
    bta_dongle_event_t event_report = {0};
    bt_svc_lea_bc_src_event_t* event = (bt_svc_lea_bc_src_event_t*)param;

    if (!bta_dongle_env)
    {
        return;
    }

    switch (event->event_type)
    {
        case BT_SVC_LEA_BC_SRC_EVENT_STREAM_START:
        {
            event_report.event = BTA_DONGLE_EVENT_STREAM_START;
            event_report.param.stream_start.con_idx = BTA_DONGLE_IDX_INVALID;
            event_report.param.stream_start.status  = BTA_DONGLE_ERROR_NO;
            event_report.param.stream_start.out_type = BT_SVC_AUD_PATH_LEA_BC;
        } break;
        case BT_SVC_LEA_BC_SRC_EVENT_STREAM_STOP:
        {
            event_report.event = BTA_DONGLE_EVENT_STREAM_STOP;
            event_report.param.stream_stop.con_idx  = BTA_DONGLE_IDX_INVALID;
            event_report.param.stream_stop.status   = BTA_DONGLE_ERROR_NO;
            event_report.param.stream_stop.out_type = BT_SVC_AUD_PATH_LEA_BC;
        } break;
        default:
        {
            LOG_E("unsupport event_type=%d", event->event_type);
        }
    }

    bta_dongle_event_report(&event_report);
}

void bta_dongle_lea_bc_event_cb(bt_svc_lea_bc_src_event_t* event)
{
    bt_svc_base_thread_run_func(bta_dongle_lea_bc_event_cb_handler,
        (uint8_t*)event, sizeof(bt_svc_lea_bc_src_event_t));
}

int bta_dongle_lea_bc_open(bta_dongle_open_t *param)
{
    int ret;
    bt_svc_lea_bc_src_param_t lea_uc_param = {0};

    lea_uc_param.input_type        = param->input_type;
    lea_uc_param.input_mode        = BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO;
    lea_uc_param.encrypt_enable    = param->output_param.lea_bc.enc;
    lea_uc_param.sync_volume       = param->output_param.lea_bc.sync_volume;
    lea_uc_param.adv_mfrs_data_len = param->output_param.lea_bc.privat_data_len;
    lea_uc_param.adv_mfrs_data     = param->output_param.lea_bc.privat_data;
    lea_uc_param.company_id        = param->output_param.lea_bc.company_id;
    lea_uc_param.event_callback    = bta_dongle_lea_bc_event_cb;

    if (lea_uc_param.encrypt_enable)
    {
        memcpy(lea_uc_param.encrypt_key, param->output_param.lea_bc.enc_key, 16);
    }

    if (!param->dev_name)
    {
        param->dev_name = (char*)factory_section_get_ble_name();
        if (!param->dev_name)
        {
            LOG_E("[%s][%d]:", __FUNCTION__, __LINE__);
            return BTA_DONGLE_ERROR_PARAM_INVALID;
        }
    }
    lea_uc_param.bcast_name = param->dev_name;

    if (!param->output_param.lea_bc.dev_id)
    {
        LOG_E("[%s][%d]:", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_PARAM_INVALID;
    }
    memcpy(lea_uc_param.broadcast_id, &param->output_param.lea_bc.dev_id, 3);

    ret = bt_svc_lea_bc_src_open(&lea_uc_param);
    if (ret != BTA_DONGLE_ERROR_NO)
    {
        return ret;
    }

    return BTA_DONGLE_ERROR_NO;
}

static int bta_dongle_param_check(bta_dongle_open_t *param)
{
    if ((param->input_type == BT_SVC_AUD_PATH_UNKONW) ||
        (param->output_type == BT_SVC_AUD_PATH_UNKONW))
    {
        LOG_E("Invalid path input_type = %d, output_type = %d",
            param->input_type, param->output_type);
        return BTA_DONGLE_ERROR_PARAM_INVALID;
    }

    return BTA_DONGLE_ERROR_NO;
}

static void bta_dongle_stream_start_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_NO;
    uint8_t directiom = 0;
    bta_dongle_event_t event_report = {0};
    bta_dongle_stream_start_param_t* start_param = (bta_dongle_stream_start_param_t*)param;

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            directiom |= start_param->source? BTS_BT_SRC_DIRECTION_TX : 0;
            directiom |= start_param->sink? BTS_BT_SRC_DIRECTION_RX : 0;
            ret= bts_bt_src_stream(true, directiom);
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            bts_lea_uc_cli_stream_start_t uc_param = {0};

            if(bta_dongle_env->info.open_param.input_type != BT_SVC_AUD_PATH_USB)
            {
                start_param->force = 1;
            }
            uc_param.source = start_param->source;
            uc_param.force   = start_param->force;
            uc_param.sink   = start_param->sink;
            uc_param.cig_id = start_param->cig_id;
            memcpy(uc_param.addr, start_param->addr, sizeof(uc_param.addr));

            ret = bts_lea_uc_cli_stream(true, &uc_param);
        } break;
        case BT_SVC_AUD_PATH_LEA_BC:
        {
            ret = bt_svc_lea_bc_src_stream(true);
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
            ret = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret == BTA_DONGLE_ERROR_NO)
    {
        return;
    }

    event_report.event = BTA_DONGLE_EVENT_STREAM_START;
    event_report.param.stream_start.status = ret;
    event_report.param.stream_start.out_type = bta_dongle_env->info.open_param.output_type;
    bta_dongle_event_report(&event_report);
}

static void bta_dongle_stream_stop_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bta_dongle_event_t event_report = {0};

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            ret= bts_bt_src_stream(false, BTS_BT_SRC_DIRECTION_TX_RX);
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            bta_dongle_stream_stop_param_t* stop_param = (bta_dongle_stream_stop_param_t*)param;
            bts_lea_uc_cli_stream_start_t uc_param = {0};

            memcpy(uc_param.addr, stop_param->addr, sizeof(uc_param.addr));
            ret = bts_lea_uc_cli_stream(false, &uc_param);
        } break;
        case BT_SVC_AUD_PATH_LEA_BC:
        {
            ret = bt_svc_lea_bc_src_stream(false);
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
            ret = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret == BTA_DONGLE_ERROR_NO)
    {
        return;
    }

    event_report.event = BTA_DONGLE_EVENT_STREAM_START;
    event_report.param.stream_start.status = ret;
    event_report.param.stream_start.out_type = bta_dongle_env->info.open_param.output_type;
    bta_dongle_event_report(&event_report);
}

static void bta_dongle_disconn_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_UNSUPPORT;
    bta_dongle_event_t event_report = {0};

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            ret = bts_bt_src_disconn(param);
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            ret = bts_lea_uc_cli_disconn(param);
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
            ret = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret != BTA_DONGLE_ERROR_NO)
    {
        event_report.event = BTA_DONGLE_EVENT_DEV_CONN;
        event_report.param.dev_disconn.status = ret;
        bta_dongle_event_report(&event_report);
    }
}

static void bta_dongle_conn_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_UNSUPPORT;
    bta_dongle_event_t event_report = {0};
    bta_dongle_conn_dev_param_t* conn_param = (bta_dongle_conn_dev_param_t*)param;

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            ret = bts_bt_src_conn(conn_param->addr, conn_param->timeout_ms);
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            ret = bts_lea_uc_cli_conn(conn_param->addr, conn_param->addr_type, conn_param->timeout_ms);
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
            ret = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret != BTA_DONGLE_ERROR_NO)
    {
        event_report.event = BTA_DONGLE_EVENT_DEV_DISCONN;
        event_report.param.dev_conn.status = ret;
        bta_dongle_event_report(&event_report);
    }
}

static void bta_dongle_conn_cancel_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_UNKNOW;
    bta_dongle_event_t event_report = {0};

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            ret = bts_bt_src_conn_cancel();
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            ret = bts_lea_uc_cli_conn_cancel();
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
             event_report.param.stop_scan.status = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret != BT_SVC_ERROR_NO)
    {
        event_report.event = BTA_DONGLE_EVENT_DEV_CONN_CANCEL;
        event_report.param.dev_conn_cancel.status = ret;
        bta_dongle_event_report(&event_report);
    }
}

static void bta_dongle_scan_stop_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_UNKNOW;
    bta_dongle_event_t event_report = {0};

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            ret = bts_bt_src_scan_stop();
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            ret = bts_lea_uc_cli_scan_stop();
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
             event_report.param.stop_scan.status = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret != BTA_DONGLE_ERROR_NO)
    {
        event_report.param.stop_scan.status = ret;
        bta_dongle_env->info.scan_started = 0;
    }

    event_report.event = BTA_DONGLE_EVENT_STOP_SCAN;
    bta_dongle_event_report(&event_report);
}


static void bta_dongle_scan_start_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_UNKNOW;
    bta_dongle_event_t event_report = {0};

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            ret= bts_bt_src_scan_start();
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            ret = bts_lea_uc_cli_scan_start();
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
            ret = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret != BTA_DONGLE_ERROR_NO)
    {
        event_report.param.start_scan.status = ret;
        bta_dongle_env->info.scan_started = 1;
    }

    event_report.event = BTA_DONGLE_EVENT_START_SCAN;
    bta_dongle_event_report(&event_report);
}

static void bta_dongle_close_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_UNKNOW;
    bta_dongle_event_t event_report = {0};

    if (!bta_dongle_env)
    {
        LOG_E("bta_dongle not open");
        event_report.param.close.status = BTA_DONGLE_ERROR_STATE;
        goto RETURN_RESULT;
    }

    if (bta_dongle_env->info.scan_started)
    {
        bta_dongle_scan_stop_handler(NULL, 0);
    }

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        case BT_SVC_AUD_PATH_SCO:
        {
            ret= bts_bt_src_close();
        } break;
#ifdef AOB_MOBILE_ENABLED
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            ret = bts_lea_uc_cli_close();
        } break;
        case BT_SVC_AUD_PATH_LEA_BC:
        {
            ret = bt_svc_lea_bc_src_close();
        } break;
#endif
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
            ret = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (bta_dongle_env->timer_id)
    {
        osTimerDelete(bta_dongle_env->timer_id);
        bta_dongle_env->timer_id = NULL;
    }

    if (ret != BTA_DONGLE_ERROR_NO)
    {
        event_report.param.close.status = ret;
        goto RETURN_RESULT;
    }

    event_report.event = BTA_DONGLE_EVENT_CLOSE;
    bta_dongle_event_report(&event_report);

    bt_svc_base_buf_free(bta_dongle_env);
    bta_dongle_env = NULL;

    return;

RETURN_RESULT:
    event_report.event = BTA_DONGLE_EVENT_CLOSE;
    bta_dongle_event_report(&event_report);
}


static void bta_dongle_open_handler(uint8_t* param, int len)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bta_dongle_open_t *open_param = (bta_dongle_open_t *)param;
    bta_dongle_event_t event_report = {0};

    event_report.event = BTA_DONGLE_EVENT_OPEN;
    event_report.param.open.status = BTA_DONGLE_ERROR_NO;
    if (bta_dongle_env)
    {
        LOG_E("[%s][%d]: opened!", __FUNCTION__, __LINE__);
        event_report.param.open.status = BTA_DONGLE_ERROR_STATE;
        goto RETURN_RESULT;
    }

    bta_dongle_env = (bta_dongle_env_t*)bt_svc_base_buf_malloc(sizeof(bta_dongle_env_t));
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]:malloc fail", __FUNCTION__, __LINE__);
        event_report.param.open.status = BTA_DONGLE_ERROR_INS_RESOURCES;
        goto RETURN_RESULT;
    }
    memset(bta_dongle_env, 0, sizeof(bta_dongle_env_t));

    bta_dongle_env->info.open_param = *open_param;
    bta_dongle_env->info.open_param.input_type =
        bta_dongle_get_audio_path(bta_dongle_env->info.open_param.input_type);
    bta_dongle_env->info.open_param.output_type =
        bta_dongle_get_audio_path(bta_dongle_env->info.open_param.output_type);

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
        {
            ret = bta_dongle_a2dp_open(&bta_dongle_env->info.open_param);
        } break;
        case BT_SVC_AUD_PATH_SCO:
        {
            ret = bta_dongle_sco_open(&bta_dongle_env->info.open_param);
        } break;
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            ret = bta_dongle_lea_uc_open(&bta_dongle_env->info.open_param);
        } break;
        case BT_SVC_AUD_PATH_LEA_BC:
        {
            ret = bta_dongle_lea_bc_open(&bta_dongle_env->info.open_param);
        } break;
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
            ret = BTA_DONGLE_ERROR_UNSUPPORT;
        }
    }

    if (ret != BTA_DONGLE_ERROR_NO)
    {
        event_report.param.open.status = ret;
        goto RETURN_RESULT;
    }

    if (open_param->dev_name)
    {
        factory_section_set_bt_name(open_param->dev_name,
            strlen(open_param->dev_name)+1);
        factory_section_set_ble_name(open_param->dev_name,
            strlen(open_param->dev_name)+1);
    }

RETURN_RESULT:
    bta_dongle_event_report(&event_report);
    if (bta_dongle_env && (event_report.param.open.status != BTA_DONGLE_ERROR_NO))
    {
        bt_svc_base_buf_free(bta_dongle_env);
        bta_dongle_env = NULL;
    }
}

static void bta_dongle_reconfig_handler(uint8_t* param, int len)
{
    if (bta_dongle_env == NULL)
    {
        LOG_E("[%s][%d]: not opened!", __FUNCTION__, __LINE__);
        return;
    }

    if (param == NULL)
    {
        LOG_E("[%s][%d]: invalid param NULL!", __FUNCTION__, __LINE__);
        return;
    }

    bta_dongle_reconfig_t *recfg_param = (bta_dongle_reconfig_t*)param;
    bta_dongle_path_param_u *input = &(recfg_param->input_param);
    bta_dongle_path_param_u *output = &(recfg_param->output_param);

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            bta_dongle_lea_uc_reconfig(input, output);
        } break;
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
        }
        break;
    }
}

static void bta_dongle_disconnect_stream_handler(uint8_t* param, int len)
{
    if (bta_dongle_env == NULL)
    {
        LOG_E("[%s][%d]: not opened!", __FUNCTION__, __LINE__);
        return;
    }

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            bts_lea_uc_cli_release_all_stream();
        } break;
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
        }
        break;
    }
}

static void bta_dongle_manual_conn_prf_handler(uint8_t* param, int len)
{
    const uint8_t *addr = (uint8_t *)param;

    if (bta_dongle_env == NULL)
    {
        LOG_E("[%s][%d]: not opened!", __FUNCTION__, __LINE__);
        return;
    }

    switch (bta_dongle_env->info.open_param.output_type)
    {
        case BT_SVC_AUD_PATH_LEA_UC:
        {
            bts_lea_uc_cli_discovery(addr);
        } break;
        default:
        {
            LOG_E("unsupport output_type=%d", bta_dongle_env->info.open_param.output_type);
        }
        break;
    }
}

int bta_dongle_get_info(const bta_dongle_info_t** info)
{
    if (!info)
    {
        return BTA_DONGLE_ERROR_PARAM_INVALID;
    }

    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    *info = &bta_dongle_env->info;

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_stream_start(bta_dongle_stream_start_param_t *param)
{
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    bt_svc_base_thread_run_func(bta_dongle_stream_start_handler,
        (uint8_t*)param, param? sizeof(bta_dongle_stream_start_param_t) : 0);

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_stream_stop(bta_dongle_stream_stop_param_t *param)
{
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    bt_svc_base_thread_run_func(bta_dongle_stream_stop_handler,
        (uint8_t*)param, param? sizeof(bta_dongle_stream_stop_param_t) : 0);

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_conn_dev(bta_dongle_conn_dev_param_t* param)
{
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    if (!param)
    {
        return BTA_DONGLE_ERROR_PARAM_INVALID;
    }

    if (BTA_DONGLE_ADDR_EMPTY(param->addr))
    {
        return BTA_DONGLE_ERROR_PARAM_INVALID;
    }

    bt_svc_base_thread_run_func(bta_dongle_conn_handler, (uint8_t*)param, sizeof(bta_dongle_conn_dev_param_t));

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_conn_dev_cancel(void)
{
    bt_svc_base_thread_run_func(bta_dongle_conn_cancel_handler, NULL, 0);
    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_disconn_dev(uint8_t* addr)
{
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    if (!addr)
    {
        return BTA_DONGLE_ERROR_PARAM_INVALID;
    }

    if (BTA_DONGLE_ADDR_EMPTY(addr))
    {
        return BTA_DONGLE_ERROR_PARAM_INVALID;
    }

    bt_svc_base_thread_run_func(bta_dongle_disconn_handler, addr, 6);

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_scan_start()
{
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    bt_svc_base_thread_run_func(bta_dongle_scan_start_handler, NULL, 0);

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_scan_stop()
{
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    bt_svc_base_thread_run_func(bta_dongle_scan_stop_handler, NULL, 0);

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_close()
{
    if (!bta_dongle_env)
    {
        LOG_E("[%s][%d]: not open!", __FUNCTION__, __LINE__);
        return BTA_DONGLE_ERROR_STATE;
    }

    bt_svc_base_thread_run_func(bta_dongle_close_handler, NULL, 0);

    return BTA_DONGLE_ERROR_NO;
}

int bta_dongle_open(bta_dongle_open_t *param)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bool thread_ret;

    ret = bta_dongle_param_check(param);
    if (ret != BTA_DONGLE_ERROR_NO)
    {
        LOG_E("[%s][%d]: opened!", __FUNCTION__, __LINE__);
        return ret;
    }

    if (bta_dongle_env)
    {
        return BTA_DONGLE_ERROR_STATE;
    }

    thread_ret = bt_svc_base_thread_run_func(bta_dongle_open_handler,
        (uint8_t*)param, sizeof(bta_dongle_open_t));
    if (!thread_ret)
    {
        ret = BTA_DONGLE_ERROR_UNKNOW;
    }

    return ret;
}

int bta_dongle_reconfig_param(bta_dongle_reconfig_t *param)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bool thread_ret;

    if (bta_dongle_env == NULL)
    {
        return BTA_DONGLE_ERROR_STATE;
    }

    thread_ret = bt_svc_base_thread_run_func(bta_dongle_reconfig_handler,
        (uint8_t*)param, sizeof(bta_dongle_reconfig_t));
    if (!thread_ret)
    {
        ret = BTA_DONGLE_ERROR_UNKNOW;
    }

    return ret;
}

int bta_dongle_manual_conn_profile(const uint8_t *addr)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bool thread_ret;

    if (bta_dongle_env == NULL)
    {
        return BTA_DONGLE_ERROR_STATE;
    }

    thread_ret = bt_svc_base_thread_run_func(bta_dongle_manual_conn_prf_handler,
                                             (uint8_t *)addr, 6);
    if (!thread_ret)
    {
        ret = BTA_DONGLE_ERROR_UNKNOW;
    }

    return ret;
}

int bta_dongle_disconnect_stream(void)
{
    int ret = BTA_DONGLE_ERROR_NO;
    bool thread_ret;

    if (bta_dongle_env == NULL)
    {
        return BTA_DONGLE_ERROR_STATE;
    }

    thread_ret = bt_svc_base_thread_run_func(bta_dongle_disconnect_stream_handler,
                                             NULL, 0);
    if (!thread_ret)
    {
        ret = BTA_DONGLE_ERROR_UNKNOW;
    }

    return ret;
}
