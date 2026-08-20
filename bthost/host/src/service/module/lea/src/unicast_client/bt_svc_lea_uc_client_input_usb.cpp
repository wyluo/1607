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
#ifdef AOB_MOBILE_ENABLED

/****************************** header include ********************************/
#include <stdint.h>
#include <string.h>
#include "cmsis_os2.h"
#include "app_utils.h"

#include "usb_audio_app.h"
#include "gaf_mobile_media_stream.h"
#include "bt_svc_lea_uc_client.h"

#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"
#include "bt_service_thread.h"
#include "gaf_source_data.h"
#include "aob_mgr_gaf_evt.h"

#ifdef BT_USB_AUDIO_DUAL_MODE
/***************************** external declaration *****************************/

/***************************** macro defination *******************************/
#define BTS_BT_UC_CLI_TIMER_NAME     "bts_lea_uc_cli_usb_timer"
#define BTS_BT_UC_CLI_MUTEX_NAME     "bts_lea_uc_cli_usb_mutex"
#define BTS_BT_UC_CLI_TIMER_DELAY_MS  300
#define BTS_BT_UC_CLI_VOL_INVALID     0xFFFFFFFF;

/*****************************  type defination ********************************/
typedef enum
{
    BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO = 0,
    BTS_LEA_UC_CLI_INPUT_USB_PENDING_START,
    BTS_LEA_UC_CLI_INPUT_USB_PENDING_STOP,
} BTS_LEA_UC_CLI_INPUT_USB_PENDING_TYPE_E;

typedef struct
{
    uint8_t   mode;
    uint8_t   user_operate;
    uint8_t   stream_flg:2;
    uint8_t   stream_record_flg:2;
    uint8_t   stream_flg_pending:2;
    uint8_t   stream_flg_original:2;
    uint8_t   stream_pending;
    uint8_t   timer_started;
    osTimerId timer_id;
    osMutexId mutex_id;

    uint32_t  playback_old_vol;
    uint32_t  playback_new_vol;
    uint32_t  capture_old_vol;
    uint32_t  capture_new_vol;

    bt_svc_lea_uc_cli_audio_param_t playback_param;
    bt_svc_lea_uc_cli_audio_param_t capture_param;

    const USB_AUDIO_SOURCE_EVENT_CALLBACK_T* usb_callback;

    int (*acl_change)(bool conn);
    int (*output_state_change)(bool started);
} bts_lea_uc_cli_input_usb_env_t;
/*****************************  variable defination *****************************/
static bts_lea_uc_cli_input_usb_env_t input_usb_env = {0};

/*****************************  function declaration ****************************/
static void bts_lea_uc_cli_input_usb_playback_data_cb(uint8_t* ptrBuf, uint32_t length)
{
    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
    {
        return;
    }
    gaf_mobile_audio_data_write(ptrBuf, length);
}

static void bts_lea_uc_cli_input_usb_capture_data_cb(uint8_t* ptrBuf, uint32_t length)
{
    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
    {
        memset(ptrBuf, 0, length);
        return;
    }

    gaf_mobile_audio_data_read(ptrBuf, length);
}

static void bts_lea_uc_cli_input_usb_playback_vol_cb(uint32_t level)
{
    input_usb_env.playback_new_vol = level;
    bt_svc_base_thread_send_signal();
}

static void bts_lea_uc_cli_input_usb_capture_vol_cb(uint32_t level)
{
    input_usb_env.capture_new_vol = level;
    bt_svc_base_thread_send_signal();
}

static void bts_lea_uc_cli_input_usb_vol_process(void)
{
    while (input_usb_env.playback_new_vol != input_usb_env.playback_old_vol)
    {
        input_usb_env.playback_old_vol = input_usb_env.playback_new_vol;

        bt_svc_lea_uc_cli_stream_vol_set(BTS_LEA_UC_DIRECTION_TX, input_usb_env.playback_old_vol);

        LOG_I("[%s][%d]: playback old=%d, new=%d", __FUNCTION__, __LINE__, input_usb_env.playback_old_vol, input_usb_env.playback_new_vol);
    }

    while (input_usb_env.capture_new_vol != input_usb_env.capture_old_vol)
    {
        input_usb_env.capture_old_vol = input_usb_env.capture_new_vol;

        bt_svc_lea_uc_cli_stream_vol_set(BTS_LEA_UC_DIRECTION_RX, input_usb_env.capture_old_vol);

        LOG_I("[%s][%d]: capture old=%d, new=%d", __FUNCTION__, __LINE__, input_usb_env.capture_old_vol, input_usb_env.capture_new_vol);
    }
}

static void bts_lea_uc_cli_input_usb_inte_stream_timer(void *argument)
{
    int ret;
    bts_lea_uc_cli_input_usb_env_t* env = (bts_lea_uc_cli_input_usb_env_t*)argument;
    bt_svc_lea_uc_cli_stream_start_t start_param = {0};

    LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__, env->stream_flg, env->stream_record_flg);

    if (env->stream_flg == env->stream_record_flg)
    {
        return;
    }

    if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
    {
        start_param.playback = &env->playback_param;
    }

    if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
    {
        start_param.capture = &env->capture_param;
    }

    if (input_usb_env.stream_flg)
    {
        ret = bt_svc_lea_uc_cli_stream_start(input_usb_env.stream_flg, &start_param);
        if (ret == BT_SVC_ERROR_NO)
        {
            input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_START;
            input_usb_env.stream_flg_pending = input_usb_env.stream_flg;
        }
        else
        {
            input_usb_env.stream_flg = 0;
        }
    }
}

static void bts_lea_uc_cli_input_usb_inte_playback_start_cb(void)
{
    int ret;
    uint8_t stop_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);

    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 1, BTS_LEA_UC_DIRECTION_TX);

    if (!input_usb_env.user_operate)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }


    if (input_usb_env.stream_pending)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 1, BTS_LEA_UC_DIRECTION_TX);
        goto FUNC_RETURN;
    }

    if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
    {
        LOG_I("[%s][%d]: alread start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    if (!input_usb_env.stream_flg)
    {
        input_usb_env.stream_record_flg = input_usb_env.stream_flg;
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_TX);
        osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    }
    else
    {
        stop_flg = input_usb_env.stream_flg;
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_TX);
        if (!osTimerIsRunning(input_usb_env.timer_id))
        {
            ret = bt_svc_lea_uc_cli_stream_stop(stop_flg);
            if (ret != BT_SVC_ERROR_NO)
            {
                goto FUNC_RETURN;
            }
            input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_STOP;
            input_usb_env.stream_flg_pending = input_usb_env.stream_flg;
            input_usb_env.stream_flg = 0;
        }
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static void bts_lea_uc_cli_input_usb_inte_playback_stop_cb(void)
{
    int ret;
    uint8_t stop_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);

    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 0, BTS_LEA_UC_DIRECTION_TX);

    if (!input_usb_env.user_operate)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }

    if (input_usb_env.stream_pending)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 0, BTS_LEA_UC_DIRECTION_TX);
        goto FUNC_RETURN;
    }

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
    {
        LOG_I("[%s][%d]: not start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    stop_flg = input_usb_env.stream_flg;
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 0, BTS_LEA_UC_DIRECTION_TX);

    if (osTimerIsRunning(input_usb_env.timer_id))
    {
        LOG_I("[%s][%d]: stream not started", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    ret = bt_svc_lea_uc_cli_stream_stop(stop_flg);
    if (ret == BT_SVC_ERROR_NO)
    {
        input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_STOP;
        input_usb_env.stream_flg_pending = input_usb_env.stream_flg;
        input_usb_env.stream_flg = 0;
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static void bts_lea_uc_cli_input_usb_inte_capture_start_cb(void)
{
    int ret;
    uint8_t stop_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);

    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 1, BTS_LEA_UC_DIRECTION_RX);

    if (!input_usb_env.user_operate)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }

    if (input_usb_env.stream_pending)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 1, BTS_LEA_UC_DIRECTION_RX);
        goto FUNC_RETURN;
    }

    if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
    {
        LOG_I("[%s][%d]: alread start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    if (!input_usb_env.stream_flg)
    {
        input_usb_env.stream_record_flg = input_usb_env.stream_flg;
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_RX);
        osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    }
    else
    {
        stop_flg = input_usb_env.stream_flg;
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_RX);
        if (!osTimerIsRunning(input_usb_env.timer_id))
        {
            ret = bt_svc_lea_uc_cli_stream_stop(stop_flg);
            if (ret != BT_SVC_ERROR_NO)
            {
                goto FUNC_RETURN;
            }
            input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_STOP;
            input_usb_env.stream_flg_pending = input_usb_env.stream_flg;
            input_usb_env.stream_flg = 0;
        }
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static void bts_lea_uc_cli_input_usb_inte_capture_stop_cb(void)
{
    int ret;
    uint8_t stop_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);

    if (!input_usb_env.user_operate)
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }

    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 0, BTS_LEA_UC_DIRECTION_RX);

    if (input_usb_env.stream_pending)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 0, BTS_LEA_UC_DIRECTION_RX);
        goto FUNC_RETURN;
    }

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
    {
        LOG_I("[%s][%d]: not start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    stop_flg = input_usb_env.stream_flg;
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 0, BTS_LEA_UC_DIRECTION_RX);
    if (osTimerIsRunning(input_usb_env.timer_id))
    {
        LOG_I("[%s][%d]: stream not started", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    ret = bt_svc_lea_uc_cli_stream_stop(stop_flg);
    if (ret == BT_SVC_ERROR_NO)
    {
        input_usb_env.stream_flg_pending = input_usb_env.stream_flg;
        input_usb_env.stream_flg = 0;
        input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_STOP;
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static int bts_lea_uc_cli_input_usb_inte_output_state(bool started)
{
    int ret;

    LOG_I("[%s][%d]: %d, %d, %d", __FUNCTION__, __LINE__,
        input_usb_env.stream_pending,
        input_usb_env.stream_flg,
        input_usb_env.stream_flg_pending);

    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    if (!input_usb_env.stream_pending)
    {
        if (!started)
        {
            input_usb_env.stream_flg = 0;
        }
        goto FUNC_RETURN;
    }
    input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO;

    if (input_usb_env.stream_flg == input_usb_env.stream_flg_pending)
    {
        goto FUNC_RETURN;
    }

    if (started)
    {
        ret = bt_svc_lea_uc_cli_stream_stop(input_usb_env.stream_flg);
        if (ret != BT_SVC_ERROR_NO)
        {
            goto FUNC_RETURN;
        }
        input_usb_env.stream_flg = 0;
        input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_STOP;
    }
    else
    {
        if (!input_usb_env.stream_flg_pending)
        {
            goto FUNC_RETURN;
        }

        input_usb_env.stream_record_flg = input_usb_env.stream_flg;
        input_usb_env.stream_flg = input_usb_env.stream_flg_pending;
        osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);

    return BT_SVC_ERROR_NO;
}

static int bts_lea_uc_cli_input_usb_inte_acl_state(bool conn)
{
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    if (conn)
    {
        if (input_usb_env.stream_flg != input_usb_env.stream_flg_original)
        {
            LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__,
                input_usb_env.stream_flg, input_usb_env.stream_flg_original);
            input_usb_env.stream_flg = input_usb_env.stream_flg_original;
            bts_lea_uc_cli_input_usb_inte_stream_timer(&input_usb_env);
        }
    }
    osMutexRelease(input_usb_env.mutex_id);

    return BT_SVC_ERROR_NO;
}

static const USB_AUDIO_SOURCE_EVENT_CALLBACK_T bts_lea_uc_cli_input_usb_cb_list_inte =
{
    .data_recv_cb           = bts_lea_uc_cli_input_usb_playback_data_cb,
    .data_send_cb           = bts_lea_uc_cli_input_usb_capture_data_cb,
    .playback_start_cb      = bts_lea_uc_cli_input_usb_inte_playback_start_cb,
    .playback_stop_cb       = bts_lea_uc_cli_input_usb_inte_playback_stop_cb,
    .capture_start_cb       = bts_lea_uc_cli_input_usb_inte_capture_start_cb,
    .capture_stop_cb        = bts_lea_uc_cli_input_usb_inte_capture_stop_cb,
    .playback_vol_change_cb = bts_lea_uc_cli_input_usb_playback_vol_cb,
    .capture_vol_change_cb  = bts_lea_uc_cli_input_usb_capture_vol_cb,
};

static void bts_lea_uc_cli_input_usb_normal_stream_timer(void *argument)
{
    int ret = BT_SVC_ERROR_UNKNOW;
    uint8_t change_flg = 0;
    uint8_t pending_type = 0;
    uint8_t set_stream_flg = 0;
    bts_lea_uc_cli_input_usb_env_t* env = (bts_lea_uc_cli_input_usb_env_t*)argument;
    bt_svc_lea_uc_cli_stream_start_t start_param = {0};

    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__, env->stream_flg, env->stream_record_flg);
    if (env->stream_flg == env->stream_record_flg)
    {
        goto FUNC_RETURN;
    }
    change_flg = env->stream_flg ^ env->stream_record_flg;

    if (BTS_BT_UC_CLI_GET_BIT(change_flg, BTS_LEA_UC_DIRECTION_TX))
    {
        set_stream_flg = 0;
        BTS_BT_UC_CLI_SET_BIT(pending_type, 1, BTS_LEA_UC_DIRECTION_TX);
        BTS_BT_UC_CLI_SET_BIT(set_stream_flg, 1, BTS_LEA_UC_DIRECTION_TX);
        if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
        {
            start_param.playback = &env->playback_param;
            ret = bt_svc_lea_uc_cli_stream_start(set_stream_flg, &start_param);
        }
        else
        {
            ret = bt_svc_lea_uc_cli_stream_stop(set_stream_flg);
        }
    }

    if (BTS_BT_UC_CLI_GET_BIT(change_flg, BTS_LEA_UC_DIRECTION_RX))
    {
        set_stream_flg = 0;
        BTS_BT_UC_CLI_SET_BIT(pending_type, 1, BTS_LEA_UC_DIRECTION_RX);
        BTS_BT_UC_CLI_SET_BIT(set_stream_flg, 1, BTS_LEA_UC_DIRECTION_RX);
        if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
        {
            start_param.capture = &env->capture_param;
            ret = bt_svc_lea_uc_cli_stream_start(set_stream_flg, &start_param);
        }
        else
        {
            ret = bt_svc_lea_uc_cli_stream_stop(set_stream_flg);
        }
    }

    if (ret == BT_SVC_ERROR_NO)
    {
        input_usb_env.stream_pending = pending_type;
        input_usb_env.stream_flg_pending = input_usb_env.stream_flg;
    }
    else if(ret == BT_SVC_ERROR_ALREADY)
    {
        input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO;
    }
    else
    {
        input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO;
        input_usb_env.stream_flg = env->stream_record_flg;
    }

FUNC_RETURN:
    input_usb_env.timer_started = 0;
    osMutexRelease(input_usb_env.mutex_id);
}

static void bts_lea_uc_cli_input_usb_playback_start_cb(void)
{
    uint8_t temp_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);

    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 1, BTS_LEA_UC_DIRECTION_TX);

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_TX))
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }

    if (input_usb_env.stream_pending != BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 1, BTS_LEA_UC_DIRECTION_TX);
        goto FUNC_RETURN;
    }

    if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
    {
        LOG_I("[%s][%d]: alread start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    temp_flg = input_usb_env.stream_flg;
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_TX);
    if (!input_usb_env.timer_started)
    {
        input_usb_env.stream_record_flg = temp_flg;
        input_usb_env.timer_started = 1;
        osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static void bts_lea_uc_cli_input_usb_playback_stop_cb(void)
{
    uint8_t temp_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);

    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 0, BTS_LEA_UC_DIRECTION_TX);

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_TX))
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }

    if (input_usb_env.stream_pending != BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 0, BTS_LEA_UC_DIRECTION_TX);
        goto FUNC_RETURN;
    }

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
    {
        LOG_I("[%s][%d]: not start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    temp_flg = input_usb_env.stream_flg;
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 0, BTS_LEA_UC_DIRECTION_TX);
    if (input_usb_env.timer_started)
    {
        LOG_I("[%s][%d]: stream not started", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    if (!input_usb_env.timer_started)
    {
        input_usb_env.stream_record_flg = temp_flg;
        input_usb_env.timer_started = 1;
        osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static void bts_lea_uc_cli_input_usb_capture_start_cb(void)
{
    uint8_t temp_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);

    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 1, BTS_LEA_UC_DIRECTION_RX);

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_RX))
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }

    if (input_usb_env.stream_pending != BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 1, BTS_LEA_UC_DIRECTION_RX);
        goto FUNC_RETURN;
    }

    if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
    {
        LOG_I("[%s][%d]: alread start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    temp_flg = input_usb_env.stream_flg;
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_RX);
    if (!input_usb_env.timer_started)
    {
        input_usb_env.stream_record_flg = temp_flg;
        input_usb_env.timer_started = 1;
        osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static void bts_lea_uc_cli_input_usb_capture_stop_cb(void)
{
    uint8_t temp_flg;

    LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.stream_flg);
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_original, 0, BTS_LEA_UC_DIRECTION_RX);

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_RX))
    {
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, input_usb_env.user_operate);
        goto FUNC_RETURN;
    }

    if (input_usb_env.stream_pending != BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO)
    {
        LOG_I("[%s][%d]: pending", __FUNCTION__, __LINE__);
        BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg_pending, 0, BTS_LEA_UC_DIRECTION_RX);
        goto FUNC_RETURN;
    }

    if (!BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
    {
        LOG_I("[%s][%d]: not start", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    temp_flg = input_usb_env.stream_flg;
    BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 0, BTS_LEA_UC_DIRECTION_RX);
    if (input_usb_env.timer_started)
    {
        LOG_I("[%s][%d]: stream not started", __FUNCTION__, __LINE__);
        goto FUNC_RETURN;
    }

    if (!input_usb_env.timer_started)
    {
        input_usb_env.stream_record_flg = temp_flg;
        input_usb_env.timer_started = 1;
        osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    }

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);
}

static int bts_lea_uc_cli_input_usb_normal_output_state(bool started)
{
    LOG_I("[%s][%d]: %d, %d, %d, %d", __FUNCTION__, __LINE__,
        started,
        input_usb_env.stream_pending,
        input_usb_env.stream_flg,
        input_usb_env.stream_flg_pending);

    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    input_usb_env.stream_pending = BTS_LEA_UC_CLI_INPUT_USB_PENDING_NO;

    if (input_usb_env.stream_flg == input_usb_env.stream_flg_pending)
    {
        goto FUNC_RETURN;
    }

    LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__,
        input_usb_env.stream_flg, input_usb_env.stream_flg_pending);
    input_usb_env.stream_record_flg = input_usb_env.stream_flg;
    input_usb_env.stream_flg = input_usb_env.stream_flg_pending;
    osTimerStart(input_usb_env.timer_id, BTS_BT_UC_CLI_TIMER_DELAY_MS);
    input_usb_env.timer_started = 1;

FUNC_RETURN:
    osMutexRelease(input_usb_env.mutex_id);

    return BT_SVC_ERROR_NO;
}

static int bts_lea_uc_cli_input_usb_normal_acl_state(bool conn)
{
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    if (conn)
    {
        if (input_usb_env.stream_flg != input_usb_env.stream_flg_original)
        {
            LOG_I("[%s][%d]: %d, %d", __FUNCTION__, __LINE__,
                input_usb_env.stream_flg, input_usb_env.stream_flg_original);
            input_usb_env.stream_record_flg = input_usb_env.stream_flg;
            input_usb_env.stream_flg = input_usb_env.stream_flg_original;
            bts_lea_uc_cli_input_usb_normal_stream_timer(&input_usb_env);
        }
    }
    osMutexRelease(input_usb_env.mutex_id);

    return BT_SVC_ERROR_NO;
}

static const USB_AUDIO_SOURCE_EVENT_CALLBACK_T bts_lea_uc_cli_input_usb_cb_list_normal =
{
    .data_recv_cb           = bts_lea_uc_cli_input_usb_playback_data_cb,
    .data_send_cb           = bts_lea_uc_cli_input_usb_capture_data_cb,
    .playback_start_cb      = bts_lea_uc_cli_input_usb_playback_start_cb,
    .playback_stop_cb       = bts_lea_uc_cli_input_usb_playback_stop_cb,
    .capture_start_cb       = bts_lea_uc_cli_input_usb_capture_start_cb,
    .capture_stop_cb        = bts_lea_uc_cli_input_usb_capture_stop_cb,
    .playback_vol_change_cb = bts_lea_uc_cli_input_usb_playback_vol_cb,
    .capture_vol_change_cb  = bts_lea_uc_cli_input_usb_capture_vol_cb,
};

static int bts_lea_uc_cli_input_usb_ctrl(uint8_t cmd_type)
{
    uint8_t stream_flg_original = 0;

    LOG_W("[%s][%d]: %d!", __FUNCTION__, __LINE__, cmd_type);
    stream_flg_original = input_usb_env.stream_flg_original;
    switch (cmd_type)
    {
        case AOB_MGR_MC_OP_PLAY:
        {
            if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg_original, BTS_LEA_UC_DIRECTION_TX) &&
                !BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
            {
                input_usb_env.usb_callback->playback_start_cb();
            }

            if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg_original, BTS_LEA_UC_DIRECTION_RX) &&
                !BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
            {
                input_usb_env.usb_callback->capture_start_cb();
            }
        } break;
        case AOB_MGR_MC_OP_PAUSE:
        case AOB_MGR_MC_OP_STOP:
        {
            if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_TX))
            {
                input_usb_env.usb_callback->playback_stop_cb();
            }

            if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg, BTS_LEA_UC_DIRECTION_RX))
            {
                input_usb_env.usb_callback->capture_stop_cb();
            }
        } break;
        default:
            break;
    }
    input_usb_env.stream_flg_original = stream_flg_original;

    return true;
}

static int bts_lea_uc_cli_input_usb_output_state(bool started)
{
    return input_usb_env.output_state_change(started);
}

static int bts_lea_uc_cli_input_usb_acl_state(bool conn)
{
    return input_usb_env.acl_change(conn);
}

int bts_lea_uc_cli_input_usb_stream_param_get(bt_svc_lea_uc_cli_audio_param_t** playback,
    bt_svc_lea_uc_cli_audio_param_t** capture)
{
    if (playback)
    {
        *playback = &input_usb_env.playback_param;
    }
    if (capture)
    {
        *capture  = &input_usb_env.capture_param;
    }

    return BT_SVC_ERROR_NO;
}

static int bts_lea_uc_cli_input_usb_stream(uint8_t operate_bf, bool source, bool sink)
{
    bool operate;

    LOG_I("[%s][%d]: %d, %d, %d, %d, %d", __FUNCTION__, __LINE__, operate_bf, source, sink, input_usb_env.user_operate, input_usb_env.stream_flg);
    operate = BTS_BT_UC_CLI_GET_BIT(operate_bf, BTS_LEA_UC_CLI_OPERATE_STATE_BIT);

    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);

    input_usb_env.stream_record_flg = input_usb_env.stream_flg;
    if (operate)
    {
        if (source && !BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_TX))
        {
            BTS_BT_UC_CLI_SET_BIT(input_usb_env.user_operate, 1, BTS_LEA_UC_DIRECTION_TX);
            if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg_original, BTS_LEA_UC_DIRECTION_TX) ||
                BTS_BT_UC_CLI_GET_BIT(operate_bf, BTS_LEA_UC_CLI_OPERATE_FORCE_BIT))
            {
                BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_TX);
            }
        }

        if (sink && !BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_RX))
        {
            BTS_BT_UC_CLI_SET_BIT(input_usb_env.user_operate, 1, BTS_LEA_UC_DIRECTION_RX);
            if (BTS_BT_UC_CLI_GET_BIT(input_usb_env.stream_flg_original, BTS_LEA_UC_DIRECTION_RX) ||
                BTS_BT_UC_CLI_GET_BIT(operate_bf, BTS_LEA_UC_CLI_OPERATE_FORCE_BIT))
            {
                BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 1, BTS_LEA_UC_DIRECTION_RX);
            }
        }
    }
    else
    {
        if (source && BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_TX))
        {
            BTS_BT_UC_CLI_SET_BIT(input_usb_env.user_operate, 0, BTS_LEA_UC_DIRECTION_TX);
            BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 0, BTS_LEA_UC_DIRECTION_TX);
        }

        if (sink && BTS_BT_UC_CLI_GET_BIT(input_usb_env.user_operate, BTS_LEA_UC_DIRECTION_RX))
        {
            BTS_BT_UC_CLI_SET_BIT(input_usb_env.user_operate, 0, BTS_LEA_UC_DIRECTION_RX);
            BTS_BT_UC_CLI_SET_BIT(input_usb_env.stream_flg, 0, BTS_LEA_UC_DIRECTION_RX);
        }
    }

    bts_lea_uc_cli_input_usb_normal_stream_timer(&input_usb_env);
    osMutexRelease(input_usb_env.mutex_id);

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_input_usb_open(uint8_t input_type, uint8_t mode)
{
    osTimerAttr_t timer_attr = {0};
    osMutexAttr_t mutex_attr = {0};
    struct USB_AUDIO_PARAM audio_param = {0};

    timer_attr.name = BTS_BT_UC_CLI_TIMER_NAME;
    if (mode == BTS_LEA_UC_INPUT_MODE_TXRX_INTE)
    {
        input_usb_env.timer_id = osTimerNew(bts_lea_uc_cli_input_usb_inte_stream_timer,
        osTimerOnce, &input_usb_env, &timer_attr);
    }
    else
    {
        input_usb_env.timer_id = osTimerNew(bts_lea_uc_cli_input_usb_normal_stream_timer,
        osTimerOnce, &input_usb_env, &timer_attr);
    }
    if (!input_usb_env.timer_id)
    {
        LOG_E("creat timer fail!!!");
    }

    mutex_attr.name = BTS_BT_UC_CLI_MUTEX_NAME;
    mutex_attr.attr_bits = osMutexRecursive;
    input_usb_env.mutex_id = osMutexNew(&mutex_attr);
    if (!input_usb_env.mutex_id)
    {
        LOG_E("creat mutex fail!!!");
    }

    input_usb_env.playback_old_vol = BTS_BT_UC_CLI_VOL_INVALID;
    input_usb_env.playback_new_vol = BTS_BT_UC_CLI_VOL_INVALID;
    input_usb_env.capture_old_vol = BTS_BT_UC_CLI_VOL_INVALID;
    input_usb_env.capture_new_vol = BTS_BT_UC_CLI_VOL_INVALID;
    bt_svc_base_thread_add_task(bts_lea_uc_cli_input_usb_vol_process);

    usb_audio_get_param(&audio_param);
    input_usb_env.playback_param.sample_rate = audio_param.playback_sample_rate;
    input_usb_env.playback_param.ch_num      = audio_param.playback_ch_num;
    input_usb_env.playback_param.bits_byte   = audio_param.playback_bits_byte;
    input_usb_env.playback_param.frame_size  = audio_param.playback_frame_size;
    input_usb_env.capture_param.sample_rate  = audio_param.capture_sample_rate;
    input_usb_env.capture_param.ch_num       = audio_param.capture_ch_num;
    input_usb_env.capture_param.bits_byte    = audio_param.capture_bits_byte;
    input_usb_env.capture_param.frame_size   = audio_param.capture_frame_size;

    input_usb_env.user_operate = 0;
    usb_audio_app(false);
    if (mode == BTS_LEA_UC_INPUT_MODE_NORMAL)
    {
        input_usb_env.acl_change = bts_lea_uc_cli_input_usb_normal_acl_state;
        input_usb_env.output_state_change = bts_lea_uc_cli_input_usb_normal_output_state;
        input_usb_env.usb_callback = &bts_lea_uc_cli_input_usb_cb_list_normal;
        usb_audio_source_config_init(&bts_lea_uc_cli_input_usb_cb_list_normal);
    }
    else if (mode == BTS_LEA_UC_INPUT_MODE_TXRX_INTE)
    {
        input_usb_env.acl_change = bts_lea_uc_cli_input_usb_inte_acl_state;
        input_usb_env.output_state_change = bts_lea_uc_cli_input_usb_inte_output_state;
        input_usb_env.usb_callback = &bts_lea_uc_cli_input_usb_cb_list_inte;
        usb_audio_source_config_init(&bts_lea_uc_cli_input_usb_cb_list_inte);
    }
    else
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    usb_audio_app(true);
    input_usb_env.mode = mode;

    return BT_SVC_ERROR_NO;
}

static int bts_lea_uc_cli_input_usb_close()
{
    osMutexAcquire(input_usb_env.mutex_id , osWaitForever);
    usb_audio_source_config_init(NULL);

    if (input_usb_env.timer_id)
    {
        osTimerDelete(input_usb_env.timer_id);
        input_usb_env.timer_id = NULL;
    }

    bt_svc_base_thread_delete_task(bts_lea_uc_cli_input_usb_vol_process);
    osMutexRelease(input_usb_env.mutex_id);
    if (input_usb_env.mutex_id)
    {
        osMutexDelete(input_usb_env.mutex_id);
        input_usb_env.mutex_id = NULL;
    }

    memset(&input_usb_env, 0, sizeof(input_usb_env));

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_input_usb_func_get(bt_svc_lea_uc_cli_input_func_t * func)
{
    if (!func)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    func->open        = bts_lea_uc_cli_input_usb_open;
    func->close       = bts_lea_uc_cli_input_usb_close;
    func->conn_change = bts_lea_uc_cli_input_usb_acl_state,
    func->stream_set  = bts_lea_uc_cli_input_usb_stream;
    func->stream_output_change = bts_lea_uc_cli_input_usb_output_state;
    func->stream_ctrl          = bts_lea_uc_cli_input_usb_ctrl;
    func->stream_param_get     = bts_lea_uc_cli_input_usb_stream_param_get;

    return BT_SVC_ERROR_NO;
}
#else
int bts_lea_uc_cli_input_usb_func_get(bt_svc_lea_uc_cli_input_func_t * func)
{
    func = NULL;
    return BT_SVC_ERROR_UNSUPPORT;
}
#endif
#endif //AOB_MOBILE_ENABLED
