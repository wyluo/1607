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

#include "app_ble.h"
#include "nvrecord_ble.h"
#include "bt_drv_interface.h"
#include "app_bt_sync.h"
#include "bluetooth_nv_mgr.h"

#if defined(IBRT)
#include "app_tws_ibrt.h"
#include "bta_tws_ux_api.h"
#include "bts_ibrt_conn.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"

#if BLE_AUDIO_ENABLED
#include "ble_aob_common.h"
#include "aob_csip_api.h"
#include "aob_bis_api.h"
#include "aob_conn_api.h"
#include "aob_service_sync.h"
#include "gaf_media_sync.h"
#endif

#if defined(BLE_USE_TWS_SYNC)

#if BLE_AUDIO_ENABLED && defined(BT_SVC_MODULE_TWS_ENABLED)
static void ble_audio_info_prepare_handler(uint8_t *buf, uint16_t *totalLen, uint16_t *len, uint16_t expectLen)
{
    NV_RECORD_BLE_AUDIO_DEV_INFO_T *info = nv_record_bleaudio_get_ptr();
    if (!info)
    {
        return;
    }

    *totalLen = *len = sizeof(NV_RECORD_BLE_AUDIO_DEV_INFO_T);
    memcpy(buf, (uint8_t *)info, *totalLen);

}

static void ble_audio_info_received_handler(uint8_t *buf, uint16_t length, bool isContinueInfo)
{
    NV_RECORD_BLE_AUDIO_DEV_INFO_T *pInfo = (NV_RECORD_BLE_AUDIO_DEV_INFO_T *)buf;
    nv_record_bleaudio_update_devinfo((uint8_t *)pInfo);
}

void ble_audio_tws_sync_init(void)
{
    DEBUG_INFO(0, "ble_audio_tws_sync_init");
    TWS_SYNC_USER_T userLeAudio =
    {
        ble_audio_info_prepare_handler,
        ble_audio_info_received_handler,
        NULL,
        NULL,
        NULL,
    };

    bts_tws_if_register_tws_sync_user(TWS_SYNC_USER_LE_AUDIO, &userLeAudio);
}

int app_ble_tws_sync_send_cmd(APP_BLE_TWS_SYNC_CMD_CODE_E code, uint8_t high_priority, uint8_t *data, uint16_t data_len)
{
    int ret = 0;
    app_tws_cmd_code_e tws_cmd;

    tws_cmd = APP_TWS_CMD_EXCH_BLE_AUDIO_INFO + (code - BLE_TWS_SYNC_EXCH_BLE_AUDIO_INFO);
    ret = tws_ctrl_send_cmd(tws_cmd, data, data_len);
    return ret;
}

int app_ble_tws_sync_send_rsp(APP_BLE_TWS_SYNC_CMD_CODE_E code, uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    int ret = 0;
    app_tws_cmd_code_e tws_cmd;

    tws_cmd = APP_TWS_CMD_EXCH_BLE_AUDIO_INFO + (code - BLE_TWS_SYNC_EXCH_BLE_AUDIO_INFO);
    ret = tws_ctrl_send_rsp(tws_cmd, rsp_seq, p_buff, length);
    return ret;
}
#endif

app_ble_tws_sync_volume_rec_callback volume_sync_receive_handler = NULL;
app_ble_tws_sync_volume_callback volume_sync_trigger_handler = NULL;
app_ble_tws_sync_volume_callback volume_sync_offset_trigger_handler = NULL;;

static void  app_ble_tws_sync_volume_handler(void)
{

    if (volume_sync_trigger_handler)
    {
        volume_sync_trigger_handler();
    }
}

static void  app_ble_tws_sync_volume_offset_handler(void)
{

    if (volume_sync_offset_trigger_handler)
    {
        volume_sync_offset_trigger_handler();
    }
}

APP_BT_SYNC_COMMAND_TO_ADD(APP_BT_SYNC_OP_VOLUME, app_ble_tws_sync_volume_handler, NULL);
APP_BT_SYNC_COMMAND_TO_ADD(APP_BT_SYNC_OP_VOLUME_OFFSET, app_ble_tws_sync_volume_offset_handler, NULL);

app_ble_tws_switch_focus_recv_callback switch_focus_recv_handler = NULL;
app_ble_tws_switch_focus_trigger_cb switch_focus_trigger_handler = NULL;
static void app_ble_tws_sync_switch_focus_handler(void)
{
    if (switch_focus_trigger_handler)
    {
        switch_focus_trigger_handler();
    }
}

void app_ble_tws_sync_info_report(uint32_t opCode, uint8_t *buf, uint8_t len)
{
    switch (opCode)
    {
        case APP_BT_SYNC_OP_RETRIGGER:
            break;
        case APP_BT_SYNC_OP_VOLUME:
            if (volume_sync_receive_handler)
            {
                volume_sync_receive_handler(buf, len);
            }
            break;
        case APP_BT_SYNC_OP_VOLUME_OFFSET:
            break;
        case APP_BT_SYNC_OP_SWITCH:
            //if data need,restore data and when time arived use it.
            if (switch_focus_recv_handler)
            {
                switch_focus_recv_handler(buf, len);
            }
            break;
        default:
            break;
    }
}

APP_BT_SYNC_COMMAND_TO_ADD(APP_BT_SYNC_OP_SWITCH, app_ble_tws_sync_switch_focus_handler, NULL);
void app_ble_sync_focus_switch_register(app_ble_tws_switch_focus_recv_callback recv_cb,
                                        app_ble_tws_switch_focus_trigger_cb trigger_cb)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    switch_focus_recv_handler = recv_cb;
    switch_focus_trigger_handler = trigger_cb;
    app_bt_sync_register_report_info_callback(app_ble_tws_sync_info_report);
#endif
}

bool app_ble_sync_switch_focus_info(uint8_t *data, uint8_t data_len)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    return app_bt_sync_enable(APP_BT_SYNC_OP_SWITCH, data_len, data, false);
#else
    return false;
#endif
}

bool app_ble_tws_sync_volume_register(app_ble_tws_sync_volume_rec_callback receive_cb,
                                      app_ble_tws_sync_volume_callback trigger_cb,
                                      app_ble_tws_sync_volume_callback offset_trigger_cb)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    volume_sync_receive_handler        = receive_cb;
    volume_sync_trigger_handler        = trigger_cb;
    volume_sync_offset_trigger_handler = offset_trigger_cb;
    app_bt_sync_register_report_info_callback(app_ble_tws_sync_info_report);
#endif
    return 1;
}

bool app_ble_tws_sync_volume(uint8_t *data, uint8_t data_len)
{
    return app_bt_sync_enable(APP_BT_SYNC_OP_VOLUME, data_len, data, false);
}
#else

void ble_audio_tws_sync_init(void)
{

}

bool app_ble_tws_sync_volume_register(app_ble_tws_sync_volume_rec_callback receive_cb,
                                      app_ble_tws_sync_volume_callback trigger_cb,
                                      app_ble_tws_sync_volume_callback offset_trigger_cb)
{
    return 0;
}

bool app_ble_tws_sync_volume(uint8_t *data, uint8_t data_len)
{
    return 0;
}

int app_ble_tws_sync_send_cmd(APP_BLE_TWS_SYNC_CMD_CODE_E code, uint8_t high_priority, uint8_t *data, uint16_t data_len)
{
    return -1;
}

int app_ble_tws_sync_send_rsp(APP_BLE_TWS_SYNC_CMD_CODE_E code, uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    return -1;
}

int app_ble_tws_sync_send_cmd_via_ble_register(app_ble_tws_cmd_send_via_ble_t cb)
{
    return -1;
}

#endif
#endif /* IBRT */
