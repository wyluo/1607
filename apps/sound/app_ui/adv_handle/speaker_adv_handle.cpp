/***************************************************************************
 *
 * @copyright 2023-2030 BES.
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
 * @author bestechnic
 * @date 2023.06.15         v1.0
 *
 ****************************************************************************/
#include "speaker_adv_handle.h"
#include "app_sound_debug.h"
#include "app_speaker_api.h"
#include "app_speaker_ui.h"
#include "factory_section.h"
#include "bes_gap_api.h"

#define SPEAKER_ADV_DATA_MAX_LEN                                 (80)
#define SPEAKER_SCAN_CACHE_TABLE_SIZE                            (3)

struct speaker_adv_handle_ctrl_t {
    uint32_t product_type;
    speaker_adv_handle_factory_info_t  factory_info;
    osTimerId_t speaker_adv_timer;
    int8_t allow_min_scan_rssi;
    uint8_t ble_adv_state;
    uint8_t ble_scan_state;
    uint8_t  adv_cfg_cnt;
    uint32_t sys_boot_rtc_time;
    uint32_t native_rtc_time;
    uint8_t  rec_phd_cnt;
    uint8_t  rec_notify_cnt;
    // uint8_t  rec_share_adv_cnt;
    uint8_t speaker_adv_data_info[SPEAKER_ADV_DATA_MAX_LEN];
    speaker_tws_config_info_t tws_config;
    speaker_scan_cache_table_t ble_scan_data_cache[SPEAKER_SCAN_CACHE_TABLE_SIZE];
};

static struct speaker_adv_handle_ctrl_t speaker_adv_handle_ctrl = {0};
const static speaker_adv_head_t g_speaker_adv_head={0x06, 0x16, 0x52, 0x18, 0x00, 0x00, 0x00};

void app_speaker_ble_scan_data_report_handler(bes_ble_bdaddr_t *bleAddr,
                        int8_t rssi, uint8_t evt_type, uint8_t *adv_buf, uint8_t len);

struct speaker_adv_handle_ctrl_t *speaker_adv_handle_get_ctrl(void)
{
    return &speaker_adv_handle_ctrl;
}

uint8_t speaker_adv_handle_get_tws_config_role(void)
{
    return speaker_adv_handle_ctrl.tws_config.set_role;
}

void speaker_adv_handle_scanning_device_timer_cb(void* param)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_DISCOVERY)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_SHARE_DISCOVERY,SPEAKER_UI_RSP_TIMEOUT);
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_FORMATION,SPEAKER_UI_RSP_TIMEOUT);
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_PREHANDLE)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_PREHANDLE,SPEAKER_UI_RSP_TIMEOUT);
        if (adv_handle_ctrl->rec_phd_cnt)
        {
            app_speaker_ui_freeman_to_bis_event();
        }
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_CONNECT)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_CONNECTE_SIG,SPEAKER_UI_RSP_TIMEOUT);
    }
    else if (adv_handle_ctrl->ble_adv_state == SPEAKER_OP_NOTIFY_SHARE_MODE)
    {
        speaker_adv_handle_send_data_stop();
    }

    if (app_speaker_ctrl->hfp_pending_event)
    {
        app_speaker_ctrl->hfp_pending_event = false;
        if (app_speaker_ctrl->sm_running == false)
        {
            app_speaker_ui_execute_pending_event();
        }
    }
}

void speaker_adv_handle_record_factory_info(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_adv_handle_factory_info_t  *p_factory = &adv_handle_ctrl->factory_info;
    uint8_t *speaker_name = NULL;

    factory_section_original_btaddr_get(&p_factory->device_addr.address[0]);
    memset(&p_factory->device_name, 0, SPEAKER_NAME_MAX_LEN);
    speaker_name = factory_section_get_bt_name();
    memcpy(&p_factory->device_name[0], speaker_name, SPEAKER_NAME_MAX_LEN);
    p_factory->name_len = strlen((char *)&p_factory->device_name[0]);
}

void speaker_adv_handle_register_adv_report(void)
{
    bes_ble_gap_adv_report_callback_register(BES_BLE_SCAN_RESULT_USER_ID_0, app_speaker_ble_scan_data_report_handler);
}

void speaker_adv_handle_deregister_adv_report(void)
{
    bes_ble_gap_adv_report_callback_register(BES_BLE_SCAN_RESULT_USER_ID_0, NULL);
}

void speaker_adv_handle_reset_product_info(uint32_t product)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    if (product > SPEAKER_PRODUCT_TYPE_MAX_NUM)
    {
        product = SPEAKER_PRODUCT_TYPE_MAX_NUM;
    }
    LOG_I("speaker reset product type=%d!", product);
    adv_handle_ctrl->product_type = product;
}

void speaker_adv_handle_init(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    osTimerAttr_t timerattr;

    memset((void *)&speaker_adv_handle_ctrl, 0, sizeof(speaker_adv_handle_ctrl_t));

    adv_handle_ctrl->ble_adv_state = SPEAKER_OP_IDLE;
    adv_handle_ctrl->ble_scan_state = SPEAKER_SCAN_STATE_STOPPED;

    memset(&timerattr, 0, sizeof(timerattr));
    timerattr.name = "SPEAKER_BLE_ADV_DEVICE_TIMER";
    adv_handle_ctrl->speaker_adv_timer = osTimerNew(speaker_adv_handle_scanning_device_timer_cb, osTimerOnce, NULL, &timerattr);
    if (adv_handle_ctrl->speaker_adv_timer)
    {
        LOG_I("speaker adv handle timer creat success!");
    }
    speaker_adv_handle_deregister_adv_report();
}

void speaker_adv_handle_start_init(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    adv_handle_ctrl->ble_adv_state = SPEAKER_OP_IDLE;
    adv_handle_ctrl->ble_scan_state = SPEAKER_SCAN_STATE_STOPPED;
    adv_handle_ctrl->native_rtc_time = 0;
    adv_handle_ctrl->allow_min_scan_rssi = SPEAKER_ALLOW_MIN_SCAN_RSSI;
    adv_handle_ctrl->rec_phd_cnt = 0;
    adv_handle_ctrl->rec_notify_cnt = 0;
    // adv_handle_ctrl->rec_share_adv_cnt = 0;
    for (uint8_t i = 0; i < SPEAKER_SCAN_CACHE_TABLE_SIZE; i++)
    {
        memset((void *)&adv_handle_ctrl->ble_scan_data_cache[i], 0, sizeof(speaker_scan_cache_table_t));
    }
}

void speaker_adv_handle_updata_scan_range(int8_t rssi)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    adv_handle_ctrl->allow_min_scan_rssi = rssi;
    LOG_I("speaker updata scan range RSSImin=%d!", adv_handle_ctrl->allow_min_scan_rssi);
}

void speaker_adv_handle_stop_adv_timer(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    if (adv_handle_ctrl->speaker_adv_timer != NULL)
    {
        osTimerStop(adv_handle_ctrl->speaker_adv_timer);
    }
}

void speaker_adv_handle_start_adv_timer(uint16_t time_ms)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    if (adv_handle_ctrl->speaker_adv_timer != NULL)
    {
        osTimerStart(adv_handle_ctrl->speaker_adv_timer, time_ms);
    }
}

void speaker_adv_handle_send_data_stop(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    LOG_I("%s adv_state:%d", __func__, adv_handle_ctrl->ble_adv_state);
    if (adv_handle_ctrl->ble_adv_state != SPEAKER_OP_IDLE)
    {
        adv_handle_ctrl->ble_adv_state = SPEAKER_OP_IDLE;
        bes_ble_gap_custom_adv_stop(BLE_ADV_ACTIVITY_USER_0);
        app_speaker_ble_adv_state_changed(false);
    }
}

void speaker_adv_handle_scan_device_start(bool fast)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_adv_handle_register_adv_report();
    LOG_I("%s scan_state:%d", __func__, adv_handle_ctrl->ble_scan_state);
    if (adv_handle_ctrl->ble_scan_state == SPEAKER_SCAN_STATE_STOPPED)
    {
        bes_ble_scan_param_t scan_param = {0};

        scan_param.scanFolicyType = BLE_SCAN_ALLOW_ADV_ALL;
        if (fast)
        {
            scan_param.scanWindowMs   = SPEAKER_SCAN_FAST_WINDOWN_MS;
        }
        else
        {
            scan_param.scanWindowMs   = SPEAKER_SCAN_DEFAULT_WINDOWN_MS;
        }
        scan_param.scanIntervalMs   = SPEAKER_SCAN_INTERVAL_MS;
        bes_ble_gap_start_scan(&scan_param);
        adv_handle_ctrl->ble_scan_state = SPEAKER_SCAN_STATE_STARTED;
    }
}

void speaker_adv_handle_scan_device_stop(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    LOG_I("%s scan_state:%d", __func__, adv_handle_ctrl->ble_scan_state);
    speaker_adv_handle_deregister_adv_report();
    if (adv_handle_ctrl->ble_scan_state != SPEAKER_SCAN_STATE_STOPPED)
    {
        bes_ble_gap_stop_scan();
        adv_handle_ctrl->ble_scan_state = SPEAKER_SCAN_STATE_STOPPED;
    }
}

static uint8_t speaker_adv_handle_crc8_cal(uint8_t *data, uint32_t length)
{
    uint8_t i;
    uint8_t crc = 0;        // Initial value
    while(length--)
    {
        crc ^= *data++;        // crc ^= *data; data++;
        for ( i = 0; i < 8; i++ )
        {
            if ( crc & 0x80 )
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }
    return crc;
}

static void speaker_adv_handle_discovery_data_save(int8_t rssi_value, uint8_t *adv_data, uint8_t list_id, uint8_t opcode)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_scan_cache_table_t *p_data = &adv_handle_ctrl->ble_scan_data_cache[list_id];
    uint16_t recv_len = sizeof(adv_scan_cache_info_t);
    p_data->rssi_value = rssi_value;

    if (opcode == SPEAKER_OP_SETUP_SHARE_REQ)
    {
        speaker_discover_adv_t *adv_data_req = (speaker_discover_adv_t *)adv_data;
        memcpy(&p_data->product_info, &adv_data_req->product_info, recv_len);
    }
    else if (opcode == SPEAKER_OP_SETUP_SHARE_TWS_CFM)
    {
        speaker_tws_comfirm_adv_t *adv_comfirm_data= (speaker_tws_comfirm_adv_t *)adv_data;
        memcpy(&p_data->product_info, &adv_comfirm_data->product_info, recv_len);
    }
    else if (opcode == SPEAKER_OP_SETUP_SHARE_PHD)
    {
        speaker_tws_perhandle_adv_t *adv_perhandle_data= (speaker_tws_perhandle_adv_t *)adv_data;
        memcpy(&p_data->product_info, &adv_perhandle_data->product_info, recv_len);
    }
}

static uint8_t speaker_adv_handle_scan_device_count(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    uint8_t count = 0;
    for (uint8_t i = 0; i< SPEAKER_SCAN_CACHE_TABLE_SIZE; i++)
    {
        if (adv_handle_ctrl->ble_scan_data_cache[i].is_use)
        {
            count++;
        }
    }
    return count;
}

static bool speaker_adv_handle_recv_scan_data_count(bool start_flage, uint8_t index)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_scan_cache_table_t *p_data_cache = &adv_handle_ctrl->ble_scan_data_cache[index];

    bool ret = false;
    p_data_cache->is_use = true;
    if (start_flage)
    {
        p_data_cache->scan_recv_cnt = 1;
    }
    else
    {
        p_data_cache->scan_recv_cnt += 1;
    }

    if (p_data_cache->scan_recv_cnt >= SPEAKER_SCAN_DEVICE_MAX_THRESHOLD)
    {
        p_data_cache->scan_recv_cnt = SPEAKER_SCAN_DEVICE_MAX_THRESHOLD;
        ret = true;
    }
    return ret;
}

static bool speaker_adv_handle_scan_discovery_handle(bool start_flage, uint8_t index, int8_t rssi, uint8_t *adv_data, uint8_t opcode)
{
    bool ret = false;
    if (index < SPEAKER_SCAN_CACHE_TABLE_SIZE)
    {
        speaker_adv_handle_discovery_data_save(rssi, adv_data, index, opcode);
        ret = speaker_adv_handle_recv_scan_data_count(start_flage, index);
    }
    return ret;
}

static uint8_t speaker_adv_handle_get_max_cache_index(void)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_scan_cache_table_t *p_data = &adv_handle_ctrl->ble_scan_data_cache[0];
    uint16_t max_recv_cnt = p_data->scan_recv_cnt;
    uint8_t  max_cnt_index = 0;
    for (uint8_t i = 1; i < SPEAKER_SCAN_CACHE_TABLE_SIZE; i++)
    {
        p_data = &adv_handle_ctrl->ble_scan_data_cache[i];
        if (p_data->scan_recv_cnt > max_recv_cnt)
        {
            max_cnt_index = i;
            max_recv_cnt = p_data->scan_recv_cnt;
        }
    }
    return max_cnt_index;
}

static void speaker_adv_handle_check_device_status(speaker_device_status_info_t *device_status,
        speaker_scan_cache_table_t *data, bool is_local)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_wifi_device_info_t *p_wifi_device = app_speaker_get_wifi_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;

    speaker_share_bt_info_t *p_bt_info = NULL;
       
    uint8_t device_id = 0;
    bool is_sco_audio = false;
    bool is_a2dp_audio = false;
    bool is_wifi_audio = false;
    bool check_status = false;

    if (!device_status)
    {
        return;
    }

    if (is_local == false && !data)
    {
        return;
    }

    for(device_id = 0; device_id < BT_REMOTE_DEVICE_NUM; device_id++)
    {
        if (is_local)
        {
            p_remote_info = &p_bt_device->remote_info[device_id];
            if ((p_remote_info->hfp_state == SPEAKER_BT_HFP_CALLNG) &&
            (p_remote_info->sco_state  == SPEAKER_BT_SCO_CONNECTED))
            {
                check_status = true;
            }  
        }
        else
        {
            p_bt_info = &data->bt_remote_info[device_id];
            if ((p_bt_info->hfp_state == SPEAKER_BT_HFP_CALLNG) && (p_bt_info->sco_state  == SPEAKER_BT_SCO_CONNECTED))
            {
                check_status = true;
            }
        }
        if (check_status)
        {
            device_status->audio_status = SPEAKER_AUDIO_CALLING;
            device_status->audio_device_type = BT_DEVICE_TYPE;
            is_sco_audio = true;
            break;
        }
    }

    if (is_sco_audio == false)
    {
        check_status = false;
        if (is_local)
        {
            if ((p_wifi_device->profile_state == true) && (p_wifi_device->acl_state  == SPEAKER_ACL_CONNECTED))
            {
                check_status = true;
            }
        }
        else
        {
            if ((data->wifi_status.profile_state == true) && (data->wifi_status.acl_state  == SPEAKER_ACL_CONNECTED))
            {
                check_status = true;
            }
        }
        if (check_status)
        {
            device_status->audio_status = SPEAKER_AUDIO_WIFI_MUSIC;
            device_status->audio_device_type = WIFI_DEVICE_TYPE;
            is_wifi_audio = true;
        }
    }

    if ((is_sco_audio == false) && (is_wifi_audio == false))
    {
        check_status = false;
        for(device_id = 0; device_id < BT_REMOTE_DEVICE_NUM; device_id++)
        {
            if (is_local)
            {
                p_remote_info = &p_bt_device->remote_info[device_id];
                if (p_remote_info->a2dp_state == SPEAKER_BT_A2DP_STREAM_STARTED)
                {
                    check_status = true;
                }
            }
            else
            {
                p_bt_info = &data->bt_remote_info[device_id];
                if (p_bt_info->a2dp_state == SPEAKER_BT_A2DP_STREAM_STARTED)
                {
                    check_status = true;
                }
            }
            if (check_status)
            {
                device_status->audio_status = SPEAKER_AUDIO_BT_A2DP;
                device_status->audio_device_type = BT_DEVICE_TYPE;
                is_a2dp_audio = true;
                break;
            }
        }
    }
    if ((is_sco_audio == false) && (is_wifi_audio == false) && (is_a2dp_audio == false))
    {
        device_status->audio_status = SPEAKER_AUDIO_IDLE;
        device_status->audio_device_type = AUDIO_DEVICE_TYPE_UNKNOW;
    }

    device_status->bt_acl_connected_num = 0;
    for(device_id = 0; device_id < BT_REMOTE_DEVICE_NUM; device_id++)
    {
        if (is_local)
        {
            p_remote_info = &p_bt_device->remote_info[device_id];
            if ((p_remote_info->bredr_acl_state == SPEAKER_ACL_CONNECTING) ||
                        (p_remote_info->bredr_acl_state >= SPEAKER_ACL_CONNECTED))
            {
                check_status = true;
            }
        }
        else
        {
            p_bt_info = &data->bt_remote_info[device_id];
            if ((p_bt_info->acl_state == SPEAKER_ACL_CONNECTING) ||
                        (p_bt_info->acl_state >= SPEAKER_ACL_CONNECTED))
            {
                check_status = true;
            }
        }
        if (check_status)
        {
            device_status->bt_acl_connected_num++;
        }
    }

    if (is_local)
    {
        memcpy(&device_status->device_addr, &adv_handle_ctrl->factory_info.device_addr, sizeof(bt_bdaddr_t));
        device_status->wifi_acl_status = p_wifi_device->acl_state;
        device_status->rtc_time = adv_handle_ctrl->native_rtc_time;
    }
    else
    {
        memcpy(&device_status->device_addr, &data->device_addr, sizeof(bt_bdaddr_t));
        device_status->wifi_acl_status = data->wifi_status.acl_state;
        device_status->rtc_time = data->rtc_time;
    }
}

static uint8_t speaker_adv_handle_decision_local_device_role(speaker_device_status_info_t *speaker_device_status, 
        speaker_device_status_info_t *peer_status_info)
{
    uint8_t config_role = SPEAKER_ROLE_UNKNOW;
    LOG_D("device info: status=%d type=%d num=%d wifi_acl=%d rtc=%04x",
            speaker_device_status->audio_status,
            speaker_device_status->audio_device_type,
            speaker_device_status->bt_acl_connected_num,
            speaker_device_status->wifi_acl_status,
            speaker_device_status->rtc_time);

    LOG_D("peer info: status=%d type=%d num=%d wifi_acl=%d  rtc=%04x",
            peer_status_info->audio_status,
            peer_status_info->audio_device_type,
            peer_status_info->bt_acl_connected_num,
            peer_status_info->wifi_acl_status,
            peer_status_info->rtc_time);

    if ((speaker_device_status->audio_status != SPEAKER_AUDIO_IDLE) && (peer_status_info->audio_status != SPEAKER_AUDIO_IDLE))
    {
        if (speaker_device_status->audio_status > peer_status_info->audio_status)
        {
            config_role = SPEAKER_ROLE_MASTER;
        }
        else if (speaker_device_status->audio_status < peer_status_info->audio_status)
        {
            config_role = SPEAKER_ROLE_SLAVE;
        }
        else
        {
            if (speaker_device_status->bt_acl_connected_num > peer_status_info->bt_acl_connected_num)
            {
                config_role = SPEAKER_ROLE_MASTER;
            }
            else if (speaker_device_status->bt_acl_connected_num < peer_status_info->bt_acl_connected_num)
            {
                config_role = SPEAKER_ROLE_SLAVE;
            }
            else
            {
                if (speaker_device_status->wifi_acl_status > peer_status_info->wifi_acl_status)
                {
                    config_role = SPEAKER_ROLE_MASTER;
                }
                else if (speaker_device_status->wifi_acl_status < peer_status_info->wifi_acl_status)
                {
                    config_role = SPEAKER_ROLE_SLAVE;
                }
            }
        }
    }
    else if(peer_status_info->audio_status != SPEAKER_AUDIO_IDLE)
    {
        config_role = SPEAKER_ROLE_SLAVE;
    }
    else if(speaker_device_status->audio_status != SPEAKER_AUDIO_IDLE)
    {
        config_role = SPEAKER_ROLE_MASTER;
    }
    else
    {
        if (speaker_device_status->bt_acl_connected_num > peer_status_info->bt_acl_connected_num)
        {
            config_role = SPEAKER_ROLE_MASTER;
        }
        else if (speaker_device_status->bt_acl_connected_num < peer_status_info->bt_acl_connected_num)
        {
            config_role = SPEAKER_ROLE_SLAVE;
        }
        else
        {
            if (speaker_device_status->wifi_acl_status > peer_status_info->wifi_acl_status)
            {
                config_role = SPEAKER_ROLE_MASTER;
            }
            else if (speaker_device_status->wifi_acl_status < peer_status_info->wifi_acl_status)
            {
                config_role = SPEAKER_ROLE_SLAVE;
            }
        }
    }

    if (config_role == SPEAKER_ROLE_UNKNOW)
    {
        if (speaker_device_status->rtc_time > peer_status_info->rtc_time)
        {
            config_role = SPEAKER_ROLE_MASTER;
        }
        else if (speaker_device_status->rtc_time < peer_status_info->rtc_time)
        {
            config_role = SPEAKER_ROLE_SLAVE;
        }
        else
        {
            config_role = SPEAKER_ROLE_UNKNOW;
        }
    }

    if (config_role == SPEAKER_ROLE_UNKNOW)
    {
        if (memcmp((uint8_t *)&peer_status_info->device_addr, (uint8_t *)&speaker_device_status->device_addr, sizeof(bt_bdaddr_t)) > 0)
        {
            config_role = SPEAKER_ROLE_SLAVE;
        }
        else
        {
            config_role = SPEAKER_ROLE_MASTER;
        }
    }
    LOG_D("scan tws cfm: ux_role=%d", config_role);
    return config_role;
}

static uint8_t speaker_adv_hande_judge_config_by_cache(speaker_tws_config_info_t *config)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_adv_handle_factory_info_t *p_factory = &adv_handle_ctrl->factory_info;
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    POSSIBLY_UNUSED app_speaker_wifi_device_info_t *p_wifi_device = app_speaker_get_wifi_device_info();
    uint8_t sel_index = speaker_adv_handle_get_max_cache_index();
    speaker_scan_cache_table_t *peer_device = &adv_handle_ctrl->ble_scan_data_cache[sel_index];

    uint8_t i = 0;
    uint8_t config_role = SPEAKER_ROLE_UNKNOW;
    POSSIBLY_UNUSED speaker_share_bt_info_t *p_peer_info = NULL;
    POSSIBLY_UNUSED speaker_share_wifi_info_t *p_peer_wifi_info = NULL;
    POSSIBLY_UNUSED app_speaker_bt_remote_info_t *p_local_info = NULL;

    speaker_device_status_info_t local_device_status = {0};
    speaker_device_status_info_t peer_device_status = {0};

    DUMP8("%02x ", peer_device, sizeof(speaker_scan_cache_table_t));

    for (; i < BT_REMOTE_DEVICE_NUM; i++)
    {
        p_peer_info = &peer_device->bt_remote_info[i];
        LOG_D("judge peer bt info(d%d): bt acl_state=%d a2dp_state=%d hfp_state=%d sco_state=%d", i,
                p_peer_info->acl_state,
                p_peer_info->a2dp_state,
                p_peer_info->hfp_state,
                p_peer_info->sco_state);
    }

    p_peer_wifi_info = &peer_device->wifi_status;
    LOG_D("judge peer wifi info: acl_state=%d profile_state=%d",
                    p_peer_wifi_info->acl_state,
                    p_peer_wifi_info->profile_state);

    for (i = 0; i < BT_REMOTE_DEVICE_NUM; i++)
    {
        p_local_info = &p_bt_device->remote_info[i];
        LOG_D("judge local bt info(d%d): bt acl_state=%d a2dp_state=%d hfp_state=%d sco_state=%d", i,
                p_local_info->bredr_acl_state,
                p_local_info->a2dp_state,
                p_local_info->hfp_state,
                p_local_info->sco_state);
    }

    LOG_D("judge local wifi info: acl_state=%d profile_state=%d",
                    p_wifi_device->acl_state,
                    p_wifi_device->profile_state);

    speaker_adv_handle_check_device_status(&local_device_status, NULL, true);
    speaker_adv_handle_check_device_status(&peer_device_status, peer_device, false);
    config_role = speaker_adv_handle_decision_local_device_role(&local_device_status, &peer_device_status);
    adv_handle_ctrl->tws_config.set_role = config_role;

    if (config_role == SPEAKER_ROLE_MASTER)
    {
        memcpy(&config->master_addr, &p_factory->device_addr, sizeof(device_addr_t));
        memcpy(&config->slave_addr, &peer_device->device_addr, sizeof(device_addr_t));
        config->name_len = p_factory->name_len;
        memcpy(&config->device_name, &p_factory->device_name[0], SPEAKER_NAME_MAX_LEN);
    }
    else
    {
        memcpy(&config->master_addr, &peer_device->device_addr, sizeof(device_addr_t));
        memcpy(&config->slave_addr, &p_factory->device_addr, sizeof(device_addr_t));
        memcpy(&config->device_name, &p_factory->device_name, SPEAKER_NAME_MAX_LEN);
    }
    config->set_role = config_role;

    memcpy(&adv_handle_ctrl->tws_config, config, sizeof(speaker_tws_config_info_t));
    return config_role;
}

bool speaker_adv_handle_entry_bis_mode_need(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    uint8_t sel_index = 0;
    speaker_scan_cache_table_t *peer_device = NULL;
    if (((speaker_adv_handle_scan_device_count() >= TWS_SHARE_MODE_NEEDED_DEVICE_NUM) ||
        (adv_handle_ctrl->rec_notify_cnt > 0))&&
        (app_speaker_ctrl->config_share_mode_support_type != SPEAKER_SHARE_MODE_ONLY_SUPPORT_TWS))
    {
        return true;
    }
    else
    {
        sel_index = speaker_adv_handle_get_max_cache_index();
        peer_device = &adv_handle_ctrl->ble_scan_data_cache[sel_index];
        LOG_D("entry_bis_mode_need, local product_type=0x%x, peer product_type=0x%x",
            adv_handle_ctrl->product_type, peer_device->product_info.product_type);
        if ((adv_handle_ctrl->product_type != peer_device->product_info.product_type) 
                && (peer_device->product_info.product_type != 0))
        {
            return (!app_speaker_ui_request_tws_mode_ind(adv_handle_ctrl->product_type, peer_device->product_info.product_type));
        }
        else
        {
            return false;
        }
    }
}

// bool speaker_adv_handle_reset_bis_mode_need(void)
// {
//     struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
//     if (adv_handle_ctrl->rec_share_adv_cnt > 0)
//     {
//         return true;
//     }
//     else
//     {
//         return false;
//     }
// }

static void speaker_adv_handle_save_tws_config(speaker_tws_config_info_t *config)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    memcpy(&adv_handle_ctrl->tws_config, config, sizeof(speaker_tws_config_info_t));
}

static void speaker_adv_handle_get_tws_config(speaker_tws_config_info_t *config)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    memcpy(config, &adv_handle_ctrl->tws_config, sizeof(speaker_tws_config_info_t));
}

static void speaker_adv_handle_full_adv_info(speaker_product_info_t *product, bt_bdaddr_t *addr, 
    speaker_share_bt_info_t *bt_info, speaker_share_wifi_info_t *wifi_info)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_adv_handle_factory_info_t *p_factory = &adv_handle_ctrl->factory_info;
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_wifi_device_info_t *p_wifi_device = app_speaker_get_wifi_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;
    speaker_share_bt_info_t *p_bt_info = NULL;
    // fill the product info adv data
    product->product_type = adv_handle_ctrl->product_type;

    //fill the factory device addr info adv data
    memcpy(addr, &p_factory->device_addr, sizeof(device_addr_t));

    //fill the bt remote info adv data
    for(uint8_t i = 0; i < BT_REMOTE_DEVICE_NUM; i++)
    {
        p_bt_info = bt_info + i * sizeof(speaker_share_bt_info_t);
        p_remote_info = &app_speaker_ctrl->bt_device_info.remote_info[i];
        p_bt_info->acl_state = p_remote_info->bredr_acl_state;
        p_bt_info->a2dp_state = p_remote_info->a2dp_state;
        p_bt_info->hfp_state = p_remote_info->hfp_state;
        p_bt_info->sco_state = p_remote_info->sco_state;
    }

    //fill the wifi info adv data
    wifi_info->acl_state = p_wifi_device->acl_state;
    wifi_info->profile_state = p_wifi_device->profile_state;
}


void speaker_adv_handle_ble_adv_start(SPEAKER_ADV_TYPE_E adv_type)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_adv_handle_factory_info_t *p_factory = &adv_handle_ctrl->factory_info;
    speaker_tws_info_t *p_share_adv = NULL;
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    bes_ble_gap_cus_adv_param_t param;
    memset(&param, 0, sizeof(bes_ble_gap_cus_adv_param_t));
    memset(&adv_handle_ctrl->speaker_adv_data_info, 0, SPEAKER_ADV_DATA_MAX_LEN);
    param.actv_user = BLE_ADV_ACTIVITY_USER_0;
    param.is_custom_adv_flags = true;
    param.type = BLE_ADV_PUBLIC_STATIC;
    param.local_addr = &p_factory->device_addr.address[0];
    param.peer_addr = NULL;
    param.adv_interval = SPEAKER_BLE_ADV_INTERVAL_DISCOVERY_TWS;
    param.adv_type = ADV_TYPE_NON_CONN_NON_SCAN;
    param.adv_mode = ADV_MODE_EXTENDED;
    param.tx_power_dbm = SPEAKER_BLE_ADV_TX_POWER;
    LOG_D("speaker_adv_handle_ble_adv_start type=%d",adv_type);

    if (adv_handle_ctrl->ble_adv_state == SPEAKER_OP_IDLE)
    {
        app_speaker_ble_adv_state_changed(true);
    }

    memcpy(&adv_handle_ctrl->speaker_adv_data_info[0], &g_speaker_adv_head, sizeof(speaker_adv_head_t));
    uint8_t *adv_data_len = &adv_handle_ctrl->speaker_adv_data_info[7];
    uint8_t *adv_data_type = &adv_handle_ctrl->speaker_adv_data_info[8];
    uint8_t *adv_data = &adv_handle_ctrl->speaker_adv_data_info[9];
    switch (adv_type)
    {
        case SPEAKER_DISCOVERY_ADV:
        {
            *adv_data_len = sizeof(speaker_discover_adv_t) + 1;
            *adv_data_type = ADV_DATA_MANUFACTURER_TYPE_ID;
            speaker_discover_adv_t *speaker_discover_adv_ind = (speaker_discover_adv_t *)adv_data;
            p_share_adv = &speaker_discover_adv_ind->share_info;
            p_share_adv->operation = SPEAKER_OP_SETUP_SHARE_REQ;
            p_share_adv->speaker_role = SPEAKER_ROLE_UNKNOW;

            speaker_adv_handle_full_adv_info(&speaker_discover_adv_ind->product_info, &speaker_discover_adv_ind->local_addr, 
                &speaker_discover_adv_ind->bt_remote_info[0], &speaker_discover_adv_ind->wifi_status);

            //system boot relative rtc time
            uint32_t relative_rtc_time = TICKS_TO_MS(hal_sys_timer_get());
            speaker_discover_adv_ind->rtc_time = relative_rtc_time - app_speaker_ctrl->sys_boot_rtc_time;
            adv_handle_ctrl->native_rtc_time = speaker_discover_adv_ind->rtc_time;

            //crc check
            speaker_discover_adv_ind->crc_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_discover_adv_t)-1);
            DUMP8("%02x ", adv_data_len, sizeof(speaker_discover_adv_t) + 2);
            adv_handle_ctrl->ble_adv_state = SPEAKER_OP_SETUP_SHARE_REQ;
        }
            break;
        case SPEAKER_FORMATION_ADV:
            {
                *adv_data_len = sizeof(speaker_tws_comfirm_adv_t) + 1;
                *adv_data_type = ADV_DATA_MANUFACTURER_TYPE_ID;
                speaker_tws_comfirm_adv_t *ble_adv_data = (speaker_tws_comfirm_adv_t *)adv_data;

                p_share_adv = &ble_adv_data->share_info;
                p_share_adv->operation = SPEAKER_OP_SETUP_SHARE_TWS_CFM;
                p_share_adv->share_mode = SPEAKER_SHARE_TWS_MODE;
                p_share_adv->speaker_role = speaker_adv_hande_judge_config_by_cache(&ble_adv_data->tws_config);

                speaker_adv_handle_full_adv_info(&ble_adv_data->product_info, &ble_adv_data->local_addr, 
                    &ble_adv_data->bt_remote_info[0], &ble_adv_data->wifi_status);

                ble_adv_data->rtc_time = adv_handle_ctrl->native_rtc_time;

                speaker_adv_handle_save_tws_config(&ble_adv_data->tws_config);
                ble_adv_data->crc_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_tws_comfirm_adv_t)-1);
                DUMP8("%02x ", adv_data_len, sizeof(speaker_tws_comfirm_adv_t) + 2);
                adv_handle_ctrl->ble_adv_state = SPEAKER_OP_SETUP_SHARE_TWS_CFM;
            }
            break;
        case SPEAKER_PERHANDLE_ADV:
        {
            *adv_data_len = sizeof(speaker_tws_perhandle_adv_t) + 1;
            *adv_data_type = ADV_DATA_MANUFACTURER_TYPE_ID;
            speaker_tws_perhandle_adv_t *ble_adv_data = (speaker_tws_perhandle_adv_t *)adv_data;
            // fill the share info adv data
            p_share_adv = &ble_adv_data->share_info;
            p_share_adv->operation = SPEAKER_OP_SETUP_SHARE_PHD;
            p_share_adv->share_mode = SPEAKER_SHARE_TWS_MODE;
            p_share_adv->speaker_role = adv_handle_ctrl->tws_config.set_role;

            speaker_adv_handle_full_adv_info(&ble_adv_data->product_info, &ble_adv_data->local_addr, 
                &ble_adv_data->bt_remote_info[0], &ble_adv_data->wifi_status);

            ble_adv_data->rtc_time = adv_handle_ctrl->native_rtc_time;

            //fill the tws cfg info adv data
            speaker_adv_handle_get_tws_config(&ble_adv_data->tws_config);

            ble_adv_data->crc_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_tws_perhandle_adv_t)-1);

            DUMP8("%02x ", adv_data_len, sizeof(speaker_tws_perhandle_adv_t) + 2);
            adv_handle_ctrl->ble_adv_state = SPEAKER_OP_SETUP_SHARE_PHD;
        }
            break;
        case SPEAKER_NOTIFY_MODE_ADV:
        {
            *adv_data_len  = sizeof(speaker_discover_adv_t) + 1;
            *adv_data_type = ADV_DATA_MANUFACTURER_TYPE_ID;
            speaker_discover_adv_t *ble_adv_data = (speaker_discover_adv_t *)adv_data;
            p_share_adv = &ble_adv_data->share_info;
            p_share_adv->operation = SPEAKER_OP_NOTIFY_SHARE_MODE;
            p_share_adv->speaker_role = SPEAKER_ROLE_UNKNOW;
            speaker_adv_handle_full_adv_info(&ble_adv_data->product_info, &ble_adv_data->local_addr, 
                &ble_adv_data->bt_remote_info[0], &ble_adv_data->wifi_status);

            // system boot relative rtc time
            uint32_t relative_rtc_time = TICKS_TO_MS(hal_sys_timer_get());
            ble_adv_data->rtc_time = relative_rtc_time - app_speaker_ctrl->sys_boot_rtc_time;
            adv_handle_ctrl->native_rtc_time = ble_adv_data->rtc_time;

            // crc check
            ble_adv_data->crc_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_discover_adv_t) - 1);
            DUMP8("%02x ", adv_data_len, sizeof(speaker_discover_adv_t) + 2);
            adv_handle_ctrl->ble_adv_state = SPEAKER_OP_NOTIFY_SHARE_MODE;
        }
            break;
        default:
            return;
    }

    param.adv_data = (uint8_t *)adv_handle_ctrl->speaker_adv_data_info;
    param.adv_data_size = *adv_data_len + 8;

    bes_ble_gap_custom_adv_write_data(&param);
    bes_ble_gap_custom_adv_start(BLE_ADV_ACTIVITY_USER_0);
}

static bool speaker_adv_handle_discovery_ind(int8_t rssi_value, uint8_t *adv_data, uint8_t data_len, uint8_t opcode)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_scan_cache_table_t *p_data_cache = NULL;
    bt_bdaddr_t *device_addr = NULL;
    uint8_t crc_value_origin = 0;
    uint8_t crc_value_check = 0;
    uint8_t index = 0;

    if (opcode == SPEAKER_OP_SETUP_SHARE_REQ)
    {
        speaker_discover_adv_t *speaker_discover_ind = (speaker_discover_adv_t*)adv_data;
        device_addr = &speaker_discover_ind->local_addr;
        crc_value_origin = speaker_discover_ind->crc_check;
        crc_value_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_discover_adv_t)-1);
    }
    else if (opcode == SPEAKER_OP_SETUP_SHARE_TWS_CFM)
    {
        speaker_tws_comfirm_adv_t *speaker_comfirm_ind = (speaker_tws_comfirm_adv_t*)adv_data;
        device_addr = &speaker_comfirm_ind->local_addr;
        crc_value_origin = speaker_comfirm_ind->crc_check;
        crc_value_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_tws_comfirm_adv_t)-1);
    }
    else if (opcode == SPEAKER_OP_SETUP_SHARE_PHD)
    {
        speaker_tws_perhandle_adv_t *speaker_perhandle_ind = (speaker_tws_perhandle_adv_t *)adv_data;
        device_addr = &speaker_perhandle_ind->local_addr;
        crc_value_origin = speaker_perhandle_ind->crc_check;
        crc_value_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_tws_perhandle_adv_t)-1);
    }
    else
    {
        LOG_D("discovery handle opcode error!");
        return false;
    }

    if (crc_value_origin != crc_value_check)
    {
        LOG_D("discovery handle crc check fail!");
        return false;
    }

    for (index = 0; index < SPEAKER_SCAN_CACHE_TABLE_SIZE; index++)
    {
        p_data_cache = &adv_handle_ctrl->ble_scan_data_cache[index];
        if (memcmp(&p_data_cache->device_addr, device_addr, sizeof(device_addr_t)) == 0)
        {
            LOG_D("cache discovery adv condition 1");
            return speaker_adv_handle_scan_discovery_handle(false, index, rssi_value, adv_data, opcode);
        }
    }

    for (index = 0; index < SPEAKER_SCAN_CACHE_TABLE_SIZE; index++)
    {
        p_data_cache = &adv_handle_ctrl->ble_scan_data_cache[index];
        if (!p_data_cache->is_use)
        {
            LOG_D("cache discovery adv condition 2");
            return speaker_adv_handle_scan_discovery_handle(true, index, rssi_value, adv_data, opcode);
        }
    }

    for (index = 0; index < SPEAKER_SCAN_CACHE_TABLE_SIZE; index++)
    {
        p_data_cache = &adv_handle_ctrl->ble_scan_data_cache[index];
        int8_t min_rssi = p_data_cache->rssi_value;
        if (rssi_value >= min_rssi)
        {
            LOG_D("cache discovery adv condition 3");
            return speaker_adv_handle_scan_discovery_handle(true, index, rssi_value, adv_data, opcode);
        }
    }
    return false;
}

static void speaker_adv_discovery_report_handler(int8_t rssi, uint8_t *info, uint8_t len, uint8_t opcode)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    uint8_t ret = speaker_adv_handle_discovery_ind(rssi, info, len, opcode);
    if (!ret)
    {
        return;
    }
    if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_DISCOVERY)
    {
        if ((opcode == SPEAKER_OP_SETUP_SHARE_PHD) && (app_speaker_ctrl->active_event == SPEAKER_UI_FREEMAN2SHARE_EVENT))
        {
            app_speaker_ui_freeman_to_bis_event();
            app_speaker_ui_event_handler(SPEAKER_ACTION_SHARE_DISCOVERY,SPEAKER_UI_STATUS_ERROR);
            return;
        }
        speaker_adv_handle_stop_adv_timer();
        app_speaker_ui_event_handler(SPEAKER_ACTION_SHARE_DISCOVERY, SPEAKER_UI_NO_ERROR);
    }
    else
    {
        if (speaker_adv_handle_entry_bis_mode_need())
        {
            /**
             * SPEAKER_UI_FREEMAN2SHARE_EVENT will enter bis mode in freeman_to_share_sm_end.
             * SPEAKER_UI_FREEMAN2TWS_EVENT and SPEAKER_UI_BIS2TWS_EVENT can't enter bis mode,
             * will run continue, handle in tws_comfirm_mismatch
             */
            if (app_speaker_ctrl->active_event == SPEAKER_UI_FREEMAN2TWS_EVENT ||
                app_speaker_ctrl->active_event == SPEAKER_UI_BIS2TWS_EVENT)
            {
                LOG_D("only enter tws mode, continue!");
                return;
            }

            if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION)
            {
                app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_FORMATION, SPEAKER_UI_STATUS_ERROR);
            }
            else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_PREHANDLE)
            {
                app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_PREHANDLE, SPEAKER_UI_STATUS_ERROR);
            }
        }
    }
}

static bool speaker_adv_handle_tws_comfirm_mismatch(speaker_tws_config_info_t *config)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_tws_config_info_t *local_config = &adv_handle_ctrl->tws_config;

    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;

    speaker_adv_handle_factory_info_t *p_factory = &adv_handle_ctrl->factory_info;
    bool ret = true;

    if (!config)
    {
        return true;
    }

    bt_bdaddr_t *peer_addr_in_peer_config = (config->set_role == SPEAKER_ROLE_MASTER ?
                                             &config->master_addr : &config->slave_addr);
    bt_bdaddr_t *peer_addr_in_local_config = (local_config->set_role == SPEAKER_ROLE_MASTER ?
                                              &local_config->slave_addr : &local_config->master_addr);
    LOG_D("handle_tws_comfirm_mismatch");
    DUMP8("%02x ", peer_addr_in_peer_config, sizeof(bt_bdaddr_t));
    DUMP8("%02x ", peer_addr_in_local_config, sizeof(bt_bdaddr_t));

    /**
     * If the two received adv come from different devices, directly mismatch
     */
    if (memcmp((uint8_t *)peer_addr_in_local_config, (uint8_t *)peer_addr_in_peer_config, sizeof(bt_bdaddr_t)))
    {
        return true;
    }

    if (config->set_role == SPEAKER_ROLE_MASTER)
    {
        if (memcmp((uint8_t *)&p_factory->device_addr, (uint8_t *)&config->slave_addr, sizeof(bt_bdaddr_t)) == 0)
        {
            ret = false;
        }
    }
    else
    {
        if (memcmp((uint8_t *)&p_factory->device_addr, (uint8_t *)&config->master_addr, sizeof(bt_bdaddr_t)) == 0)
        {
            ret = false;
        }       
    }

    /**
     * tws comfirm mismatch, will re-execute the current event
     */
    if (ret)
    {
        if (app_speaker_ctrl->active_event == SPEAKER_UI_FREEMAN2TWS_EVENT ||
            app_speaker_ctrl->active_event == SPEAKER_UI_BIS2TWS_EVENT)
        {
            LOG_D("re-execute the current event %d", app_speaker_ctrl->active_event);
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN2TWS_MODE;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_DISCOVERY;
            speaker_adv_handle_start_init();
            speaker_adv_handle_start_adv_timer(10000);
            speaker_adv_handle_ble_adv_start(SPEAKER_DISCOVERY_ADV);
            speaker_adv_handle_scan_device_start(true);
        }
    }

    return ret;
}

static void speaker_adv_handle_set_tws_info(SoundTWSRole role, uint8_t name_len, uint8_t *name, bt_bdaddr_t *addr)
{
    SoundTWSInfo info;
    memset(&info, 0, sizeof(SoundTWSInfo));
    if (!name || !addr)
    {
        return;
    }
    info.role = role;
    info.side = (SoundTWSSide)role;
    info.nameLen = name_len;
    memcpy(&info.nameStr, name, info.nameLen);
    memcpy(&info.btaddr, addr, sizeof(bt_bdaddr_t));
    soundEnterTws(&info);
}

static bool speaker_adv_handle_scan_tws_perhandle_ind(uint8_t *adv_data, uint8_t data_len)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_tws_perhandle_adv_t *speaker_tws_perhandle = (speaker_tws_perhandle_adv_t*)adv_data;
    uint8_t crc_value_origin = speaker_tws_perhandle->crc_check;
    uint8_t crc_value_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_tws_perhandle_adv_t)-1);
    bool ret = false;

    if (crc_value_origin != crc_value_check)
    {
        return false;
    }

    if (adv_handle_ctrl->tws_config.set_role == SPEAKER_ROLE_MASTER)
    {
        if (memcmp(&speaker_tws_perhandle->tws_config.master_addr, &adv_handle_ctrl->factory_info.device_addr, sizeof(bt_bdaddr_t)) == 0)
        {
            ret = true;
        }       
    }
    else if (adv_handle_ctrl->tws_config.set_role == SPEAKER_ROLE_SLAVE)
    {
        if (memcmp(&speaker_tws_perhandle->tws_config.slave_addr, &adv_handle_ctrl->factory_info.device_addr, sizeof(bt_bdaddr_t)) == 0)
        {
            ret = true;
        } 
    }
    LOG_D("tws perhandle ind ret=%d", ret);
    return ret;
}

bool app_speaker_scan_formation_handle(speaker_tws_config_info_t *config)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_adv_handle_factory_info_t *p_factory = &adv_handle_ctrl->factory_info;
    bool ret = true;

    if (!config)
    {
        return ret;
    }

    if ((memcmp(&p_factory->device_addr, &config->master_addr, sizeof(device_addr_t)) == 0) ||
        (memcmp(&p_factory->device_addr, &config->slave_addr, sizeof(device_addr_t)) == 0))
    {
        ret = false;
    }
    return ret;
}

static void speaker_adv_handle_phd_cfm_handle(speaker_tws_config_info_t *config)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();


    if (++adv_handle_ctrl->adv_cfg_cnt >= SPEAKER_SCAN_DEVICE_MAX_THRESHOLD)
    {
        speaker_adv_handle_factory_info_t  *factory_info = &adv_handle_ctrl->factory_info;
        speaker_tws_config_info_t *local_tws_config = &adv_handle_ctrl->tws_config;
        if (config->set_role == SPEAKER_ROLE_MASTER)
        {
            local_tws_config->name_len = config->name_len;
            memcpy(&local_tws_config->device_name[0], &config->device_name[0], config->name_len);
            speaker_adv_handle_set_tws_info(RoleSlave, local_tws_config->name_len,
                &local_tws_config->device_name[0], &local_tws_config->master_addr);
        }
        else
        {
            speaker_adv_handle_set_tws_info(RoleMaster, factory_info->name_len,
                &factory_info->device_name[0], &factory_info->device_addr);
        }
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_FORMATION, SPEAKER_UI_NO_ERROR);
    }
}

void speaker_adv_handle_notify_nearby_devices(uint8_t mode, bool is_scan, bool need_start_timer)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    if ((mode == SPEAKER_BT_TWS_MODE) && is_scan)
    {
        app_speaker_ui_tws_to_bis_event();
    }
    if (adv_handle_ctrl->ble_adv_state != SPEAKER_OP_NOTIFY_SHARE_MODE)
    {
        LOG_D("start notify adv ind timer status=%d!", need_start_timer);
        if (need_start_timer)
        {
            speaker_adv_handle_start_adv_timer(SPEAKER_NOTIFY_ADV_TIME_MS);
        }
        speaker_adv_handle_ble_adv_start(SPEAKER_NOTIFY_MODE_ADV);
    }
}

static void speaker_adv_handle_share_notify_ind(uint8_t *adv_data, uint8_t data_len)
{
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_adv_handle_factory_info_t *p_factory = &adv_handle_ctrl->factory_info;
    speaker_tws_config_info_t *local_tws_config = &adv_handle_ctrl->tws_config;
    speaker_discover_adv_t *speaker_discover_ind = (speaker_discover_adv_t*)adv_data;
    uint8_t crc_value_origin = speaker_discover_ind->crc_check;
    uint8_t crc_value_check = speaker_adv_handle_crc8_cal(adv_data, sizeof(speaker_discover_adv_t)-1);
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (crc_value_origin != crc_value_check)
    {
        LOG_D("share_notify handle crc check fail!");
        return;
    }

    if (app_speaker_ctrl->active_event == SPEAKER_UI_FREEMAN2TWS_EVENT)
    {
        LOG_D("only enter tws mode,ignore notify adv!");
        return;
    }

    if ((memcmp(&p_factory->device_addr, &speaker_discover_ind->local_addr, sizeof(bt_bdaddr_t)) == 0) ||
        (memcmp(&local_tws_config->master_addr, &speaker_discover_ind->local_addr, sizeof(bt_bdaddr_t)) == 0))
    {
        LOG_D("is peer tws notify adv,ignore it!");
        return;
    }

    adv_handle_ctrl->rec_notify_cnt++;

    LOG_D("share notify ind, super_state=%d, active_event=%d!", app_speaker_ctrl->super_state, app_speaker_ctrl->active_event);
    if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_DISCOVERY)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_SHARE_DISCOVERY,SPEAKER_UI_STATUS_ERROR);
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_FORMATION,SPEAKER_UI_STATUS_ERROR);
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_PREHANDLE)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_PREHANDLE,SPEAKER_UI_STATUS_ERROR);
    }
    else
    {
        app_speaker_ui_tws_to_bis_event();
        app_speaker_ui_freeman_to_bis_event();
    }
}

void app_speaker_ble_scan_data_report_handler(bes_ble_bdaddr_t *bleAddr, 
                        int8_t rssi, uint8_t evt_type, uint8_t *adv_buf, uint8_t len)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    struct speaker_adv_handle_ctrl_t *adv_handle_ctrl = speaker_adv_handle_get_ctrl();
    speaker_tws_config_info_t *p_tws_config = NULL;
    uint8_t adv_offset = 0;
    uint8_t *adv_data = NULL;
    bool check_flag = false;

    if (!adv_buf)
    {
        return;
    }

    while(len >= 9)
    {
        adv_data = adv_buf + adv_offset;
        if (memcmp(adv_data, (uint8_t *)&g_speaker_adv_head, sizeof(speaker_adv_head_t)) == 0)
        {
            check_flag = true;
            break;
        }
        else
        {
            adv_offset++;
            len--;
        }
    }

    if (check_flag == false)
    {
        return;
    }
    uint8_t *ptr_section_data = adv_buf + adv_offset + sizeof(speaker_adv_head_t);
    uint8_t adv_len = ptr_section_data[0];
    uint8_t adv_type = ptr_section_data[1];

    if (adv_type != ADV_DATA_MANUFACTURER_TYPE_ID)
    {
        return;
    }

    if (rssi < adv_handle_ctrl->allow_min_scan_rssi)
    {
        return;
    }

    speaker_tws_info_t *cmd_operation = (speaker_tws_info_t*)ptr_section_data + 2;
    LOG_D("scan handler opcode=%d super_state=%d rssi=%d",
            cmd_operation->operation, app_speaker_ctrl->super_state, rssi);
    switch (cmd_operation->operation)
    {
        case SPEAKER_OP_IDLE:
            break;
        case SPEAKER_OP_SETUP_SHARE_REQ:
        {
            if (adv_len != sizeof(speaker_discover_adv_t) + 1)
            {
                break;
            }

            speaker_adv_discovery_report_handler(rssi, (uint8_t *)cmd_operation, len, SPEAKER_OP_SETUP_SHARE_REQ);

            app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
            LOG_D("scan handler SETUP_SHARE_REQ current mode=%d", p_bt_device->mode_type);
            if (((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) || \
                (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)) && \
                (app_speaker_ctrl->active_event != SPEAKER_UI_FREEMAN2SHARE_EVENT) && \
                (app_speaker_ctrl->active_event != SPEAKER_UI_FREEMAN2TWS_EVENT))
            {
                speaker_adv_handle_notify_nearby_devices(p_bt_device->mode_type, true, true);
            }
        }
            break;
        case SPEAKER_OP_SETUP_SHARE_TWS_CFM:
        {
            if (adv_len != sizeof(speaker_tws_comfirm_adv_t) + 1)
            {
                break;
            }
            speaker_adv_discovery_report_handler(rssi, (uint8_t *)cmd_operation, len, SPEAKER_OP_SETUP_SHARE_TWS_CFM);
            if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_DISCOVERY)
            {
                break;
            }
            speaker_tws_comfirm_adv_t *adv_data_cfm = (speaker_tws_comfirm_adv_t*)cmd_operation;
            p_tws_config = &adv_data_cfm->tws_config;
            if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION)
            {
                DUMP8("%02x ", p_tws_config, sizeof(speaker_tws_config_info_t));
                if (speaker_adv_handle_tws_comfirm_mismatch(p_tws_config))
                {
                    LOG_D("comfirm mismatch return");
                    break;
                }
                if (speaker_adv_handle_get_tws_config_role() == p_tws_config->set_role)
                {
                    speaker_adv_handle_ble_adv_start(SPEAKER_PERHANDLE_ADV);
                    LOG_D("Negotiate roles again, return");
                    break;
                }
                speaker_adv_handle_phd_cfm_handle(&adv_data_cfm->tws_config);
            }
        }
            break;
        case SPEAKER_OP_SETUP_SHARE_BIS_CFM:
            break;
        case SPEAKER_OP_SETUP_SHARE_PHD:
            if (adv_len != sizeof(speaker_tws_perhandle_adv_t) + 1)
            {
                break;
            }
            adv_handle_ctrl->rec_phd_cnt++;
            speaker_adv_discovery_report_handler(rssi, (uint8_t *)cmd_operation, len, SPEAKER_OP_SETUP_SHARE_PHD);
            if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_DISCOVERY)
            {
                break;
            }
            else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION)
            {
                speaker_tws_perhandle_adv_t *speaker_tws_perhandle = (speaker_tws_perhandle_adv_t*)cmd_operation;
                p_tws_config = &speaker_tws_perhandle->tws_config;
                DUMP8("%02x ", p_tws_config, sizeof(speaker_tws_config_info_t));
                if (speaker_adv_handle_tws_comfirm_mismatch(p_tws_config))
                {
                    LOG_D("comfirm mismatch return");
                    break;
                }
                if (speaker_adv_handle_get_tws_config_role() == p_tws_config->set_role)
                {
                    speaker_adv_handle_ble_adv_start(SPEAKER_PERHANDLE_ADV);
                    LOG_D("Negotiate roles again, return");
                    break;
                }
                speaker_adv_handle_phd_cfm_handle(&speaker_tws_perhandle->tws_config);
                break;
            }
            else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_PREHANDLE)
            {
                if (speaker_adv_handle_scan_tws_perhandle_ind((uint8_t *)cmd_operation, len))
                {
                    speaker_adv_handle_stop_adv_timer();
                    app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_PREHANDLE, SPEAKER_UI_NO_ERROR);
                }
            }
            break;
        case SPEAKER_OP_NOTIFY_SHARE_MODE:
            speaker_adv_handle_share_notify_ind((uint8_t *)cmd_operation, len);
            break;
        case SPEAKER_OP_EXIT_SHARE_REQ:
            break;
        case SPEAKER_OP_EXIT_SHARE_CFM:
            break;

        default:
            break;
    }
}
