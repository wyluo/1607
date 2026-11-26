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
 * @brief dongle usb audio application (input_path = usb, standalone).
 *
 *      Standalone usb audio dongle application, no coupling with
 *      app_dongle.cpp. It opens the dongle service itself
 *      (bta_dongle_open, input = BTA_DONGLE_DATA_PATH_CUSTOM, output =
 *      BTA_DONGLE_DATA_PATH_LEA_UC), owns the scan/connect flow and bridges
 *      the usb audio into the LEA unicast streams. With the USER input path
 *      the LEA unicast client uses the pass-through "custom" input handler, so
 *      this module mirrors the stock in-service usb input behaviour
 *
 *      - usb playback/capture start/stop intents are debounced (300 ms) and
 *        applied to the LEA unicast streams per direction: stream start goes
 *        through the bta stream api (bta_dongle_stream_start), stream stop
 *        through the lea unicast client primitive
 *      - usb playback pcm is pushed to the LEA downlink queue
 *      - usb volume changes are forwarded to the connected LEA devices
 *      - the runtime usb audio format is published through
 *        bta_dongle_reconfig_param so the ASE codec configuration follows the
 *        real usb format
 *      - connect/disconnect reconciliation keeps the runtime stream state in
 *        sync with the usb host intent
 *
 ****************************************************************************/

/****************************** header include ********************************/
#include <stdint.h>
#include <string.h>

#include "cmsis_os.h"
#include "cmsis_os2.h"
#include "hal_trace.h"

#include "usb_audio_app.h"
#include "factory_section.h"

#include "bta_dongle.h"
#include "app_dongle_cust.h"

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/
// Stream existence in computed mode (DONGLE_INTERVAL_US defined): a stream exists
// only if its bitrate was passed via build script; otherwise stock both-on defaults.
#if defined(DONGLE_INTERVAL_US) && !defined(DONGLE_TX_BITRATE_KBPS) && !defined(DONGLE_RX_BITRATE_KBPS)
#error "DONGLE_INTERVAL_US defined but no DONGLE_TX/RX_BITRATE_KBPS: pass at least one bitrate (dongle_tx_bitrate/dongle_rx_bitrate) or drop dongle_interval"
#endif
#ifdef DONGLE_INTERVAL_US
#ifdef DONGLE_TX_BITRATE_KBPS
#define APP_BT_DONGLE_SOURCE            1   // dongle as source send audio to sink
#else
#define APP_BT_DONGLE_SOURCE            0   // no downlink (dongle_tx_bitrate not passed)
#endif
#ifdef DONGLE_RX_BITRATE_KBPS
#define APP_BT_DONGLE_SINK              1   // dongle as sink receiving mic audio
#else
#define APP_BT_DONGLE_SINK              0   // no uplink (dongle_rx_bitrate not passed)
#endif
#else
#define APP_BT_DONGLE_SOURCE            1
#define APP_BT_DONGLE_SINK              1
#endif

#define APP_DONGLE_CUST_DEV_NAME         "BES_DONGLE"

#define APP_DONGLE_CUST_TIMER_NAME       "app_dongle_cust_timer"
#define APP_DONGLE_CUST_MUTEX_NAME       "app_dongle_cust_mutex"
#define APP_DONGLE_CUST_TIMER_DELAY_MS   300
#define APP_DONGLE_CUST_VOL_INVALID      0xFFFFFFFF

// Stream direction bits, bit 0: downlink (usb playback -> device),
// bit 1: uplink (device mic -> usb capture)
#define APP_DONGLE_CUST_DIR_TX           0
#define APP_DONGLE_CUST_DIR_RX           1
#define APP_DONGLE_CUST_DIR_BF_TX        (1 << APP_DONGLE_CUST_DIR_TX)
#define APP_DONGLE_CUST_DIR_BF_RX        (1 << APP_DONGLE_CUST_DIR_RX)

#define APP_DONGLE_CUST_SET_BIT(data, value, bit) \
    ((data) = ((value) ? ((data) | (1 << (bit))) : ((data) & (~(1 << (bit))))))
#define APP_DONGLE_CUST_GET_BIT(data, bit) ((data) & (1 << (bit)))

/*****************************  config codec parameter ************************/
// Input path (BTA_DONGLE_DATA_PATH_CUSTOM) audio format
#define APP_DONGLE_CUST_TX_CHANNEL_NUM       2
#define APP_DONGLE_CUST_RX_CHANNEL_NUM       1
#define APP_DONGLE_CUST_TX_SAMPLE_RATE       48000
#define APP_DONGLE_CUST_RX_SAMPLE_RATE       48000
#define APP_DONGLE_CUST_TX_BITS_BYTE         2
#define APP_DONGLE_CUST_RX_BITS_BYTE         2

// Output path (BTA_DONGLE_DATA_PATH_LEA_UC) cis configuration
#ifdef DONGLE_INTERVAL_US
#define APP_DONGLE_CUST_UC_SDU_INTERVAL_US   DONGLE_INTERVAL_US
#else
#define APP_DONGLE_CUST_UC_SDU_INTERVAL_US   10000
#endif
#ifdef DONGLE_TX_BITRATE_KBPS
#define APP_DONGLE_CUST_UC_SDU_TX_OCTET      (DONGLE_TX_BITRATE_KBPS * DONGLE_INTERVAL_US / 8000)
#else
#define APP_DONGLE_CUST_UC_SDU_TX_OCTET      160
#endif
#ifdef DONGLE_RX_BITRATE_KBPS
#define APP_DONGLE_CUST_UC_SDU_RX_OCTET      (DONGLE_RX_BITRATE_KBPS * DONGLE_INTERVAL_US / 8000)
#else
#define APP_DONGLE_CUST_UC_SDU_RX_OCTET      120
#endif
#define APP_DONGLE_CUST_UC_NSE              3
#if (HDTP_LE_SUPPORT)
#define APP_DONGLE_CUST_UC_PHY              0x80
#elif (HDT_LE_SUPPORT)
#define APP_DONGLE_CUST_UC_PHY              0x10
#else
#define APP_DONGLE_CUST_UC_PHY              0x02
#endif
#define APP_DONGLE_CUST_UC_BN               1
#define APP_DONGLE_CUST_UC_FT               1
#define APP_DONGLE_CUST_UC_CIS_NUM          1

/*****************************  type defination ********************************/
typedef struct
{
    // Dongle service opened
    uint8_t dongle_opened;
    // Bridge registered to the usb audio source
    uint8_t opened;
    // Runtime stream directions, kept in sync with the service stream state
    uint8_t stream_flg: 2;
    // Usb host playback/capture intent
    uint8_t stream_flg_original: 2;
    // Stream directions of the operation being awaited
    uint8_t stream_flg_pending: 2;
    // Stream directions snapshot of the last applied state
    uint8_t stream_flg_record: 2;
    // Directions of the operation being awaited, 0: none
    uint8_t stream_pending;
    uint8_t timer_started;
    osTimerId timer_id;
    osMutexId mutex_id;

    uint32_t  playback_old_vol;
    uint32_t  playback_new_vol;
    uint32_t  capture_old_vol;
    uint32_t  capture_new_vol;

    // Runtime usb audio format
    struct USB_AUDIO_PARAM usb_param;
} app_dongle_cust_env_t;

/*****************************  variable defination *****************************/
static app_dongle_cust_env_t app_dongle_cust_env = {0};

/*****************************  function declaration ****************************/

// Start the requested stream directions on every connected device through the
// bta stream api
static void app_dongle_cust_stream_start(uint8_t source, uint8_t sink)
{
    const bta_dongle_info_t *info = NULL;

    if ((bta_dongle_get_info(&info) != BTA_DONGLE_ERROR_NO) || !info)
    {
        return;
    }

    for (uint8_t idx = 0; idx < BTA_DONGLE_CONN_DEV_MAX; idx++)
    {
        if (BTA_DONGLE_ADDR_EMPTY(info->conn_dev[idx]))
        {
            continue;
        }

        bta_dongle_stream_start_param_t param = {0};

        memcpy(param.addr, &info->conn_dev[idx][0], sizeof(param.addr));
        param.source = source;
        param.sink   = sink;
        param.lea_uc.cig_id = 0;
        param.lea_uc.context_type = 0;
        param.lea_uc.skip_reconfig_ase = true;
        bta_dongle_stream_start(&param);
    }
}

// Stop the requested stream directions on every connected device through the
// bta stream api. direction is a bit field, bit 0: source (downlink),
// bit 1: sink (uplink)
static void app_dongle_cust_stream_stop(uint8_t direction)
{
    const bta_dongle_info_t *info = NULL;

    if ((bta_dongle_get_info(&info) != BTA_DONGLE_ERROR_NO) || !info)
    {
        return;
    }

    for (uint8_t idx = 0; idx < BTA_DONGLE_CONN_DEV_MAX; idx++)
    {
        if (BTA_DONGLE_ADDR_EMPTY(info->conn_dev[idx]))
        {
            continue;
        }

        bta_dongle_stream_stop_param_t param = {0};

        memcpy(param.addr, &info->conn_dev[idx][0], sizeof(param.addr));
        param.lea_uc.source = APP_DONGLE_CUST_GET_BIT(direction, APP_DONGLE_CUST_DIR_TX) ? 1 : 0;
        param.lea_uc.sink   = APP_DONGLE_CUST_GET_BIT(direction, APP_DONGLE_CUST_DIR_RX) ? 1 : 0;
        bta_dongle_stream_stop(&param);
    }
}

// Mask the usb host intent with the compiled-in stream directions
static uint8_t app_dongle_cust_want_flg_get(uint8_t original)
{
    uint8_t want = original;

    if (!APP_BT_DONGLE_SOURCE)
    {
        want &= (uint8_t)(~APP_DONGLE_CUST_DIR_BF_TX);
    }
    if (!APP_BT_DONGLE_SINK)
    {
        want &= (uint8_t)(~APP_DONGLE_CUST_DIR_BF_RX);
    }

    return (uint8_t)(want & 0x3);
}

// Usb host playback pcm -> LEA downlink (CIS source) queue
static void app_dongle_cust_playback_data_cb(uint8_t *ptrBuf, uint32_t length)
{
    if (!APP_DONGLE_CUST_GET_BIT(app_dongle_cust_env.stream_flg, APP_DONGLE_CUST_DIR_TX))
    {
        return;
    }
    TRACE(0, "%s need impl tx pcm encode -> frame send", __func__);
}

// LEA uplink (CIS sink) queue -> usb host capture pcm
static void app_dongle_cust_capture_data_cb(uint8_t *ptrBuf, uint32_t length)
{
    if (!APP_DONGLE_CUST_GET_BIT(app_dongle_cust_env.stream_flg, APP_DONGLE_CUST_DIR_RX))
    {
        memset(ptrBuf, 0, length);
        return;
    }
    TRACE(0, "%s need impl rx frame decode -> pcm feed", __func__);
}

// Forwards the usb volume to the connected LEA unicast devices
static void app_dongle_cust_vol_process(void)
{
    while (app_dongle_cust_env.playback_new_vol != app_dongle_cust_env.playback_old_vol)
    {
        app_dongle_cust_env.playback_old_vol = app_dongle_cust_env.playback_new_vol;
        bta_dongle_lea_uc_stream_vol_set(NULL, true, app_dongle_cust_env.playback_old_vol);
        TRACE(0, "[%s][%d]: playback vol=%d", __func__, __LINE__,
              app_dongle_cust_env.playback_old_vol);
    }

    while (app_dongle_cust_env.capture_new_vol != app_dongle_cust_env.capture_old_vol)
    {
        app_dongle_cust_env.capture_old_vol = app_dongle_cust_env.capture_new_vol;
        bta_dongle_lea_uc_stream_vol_set(NULL, false, app_dongle_cust_env.capture_old_vol);
        TRACE(0, "[%s][%d]: capture vol=%d", __func__, __LINE__,
              app_dongle_cust_env.capture_old_vol);
    }
}

static void app_dongle_cust_playback_vol_cb(uint32_t level)
{
    app_dongle_cust_env.playback_new_vol = level;
    /// TODO:need dulp filter
    app_dongle_cust_vol_process();
}

static void app_dongle_cust_capture_vol_cb(uint32_t level)
{
    app_dongle_cust_env.capture_new_vol = level;
    /// TODO:need dulp filter
    app_dongle_cust_vol_process();
}

// Debounce timer: applies the stream direction changes, mirrors
// bts_lea_uc_cli_input_usb_normal_stream_timer(). Stream start is posted per
// connected device through the bta api, stream stop through the lea unicast
// client primitive. The result is reported asynchronously through
// BTA_DONGLE_EVENT_STREAM_START/STOP.
static void app_dongle_cust_stream_timer(void *argument)
{
    app_dongle_cust_env_t *env = (app_dongle_cust_env_t *)argument;
    const bta_dongle_info_t *info = NULL;
    uint8_t change_flg;
    uint8_t pending_bf = 0;

    if (env->opened == false)
    {
        return;
    }

    osMutexAcquire(env->mutex_id, osWaitForever);
    TRACE(0, "[%s][%d]: flg=%d, record=%d", __func__, __LINE__,
          env->stream_flg, env->stream_flg_record);

    if ((bta_dongle_get_info(&info) != BTA_DONGLE_ERROR_NO) || !info ||
            !info->conn_dev_count)
    {
        // No connected device, nothing to apply
        goto FUNC_RETURN;
    }

    change_flg = env->stream_flg ^ env->stream_flg_record;

    if (APP_DONGLE_CUST_GET_BIT(change_flg, APP_DONGLE_CUST_DIR_TX))
    {
        if (APP_DONGLE_CUST_GET_BIT(env->stream_flg, APP_DONGLE_CUST_DIR_TX))
        {
            app_dongle_cust_stream_start(APP_DONGLE_CUST_DIR_BF_TX, 0);
        }
        else
        {
            app_dongle_cust_stream_stop(APP_DONGLE_CUST_DIR_BF_TX);
        }
        pending_bf |= APP_DONGLE_CUST_DIR_BF_TX;
    }

    if (APP_DONGLE_CUST_GET_BIT(change_flg, APP_DONGLE_CUST_DIR_RX))
    {
        if (APP_DONGLE_CUST_GET_BIT(env->stream_flg, APP_DONGLE_CUST_DIR_RX))
        {
            app_dongle_cust_stream_start(0, APP_DONGLE_CUST_DIR_BF_RX);
        }
        else
        {
            app_dongle_cust_stream_stop(APP_DONGLE_CUST_DIR_BF_RX);
        }
        pending_bf |= APP_DONGLE_CUST_DIR_BF_RX;
    }

    env->stream_pending = pending_bf;
    env->stream_flg_pending = env->stream_flg;

FUNC_RETURN:
    env->stream_flg_record = env->stream_flg;
    env->timer_started = 0;
    osMutexRelease(env->mutex_id);
}

static void app_dongle_cust_playback_start_cb(void)
{
    uint8_t temp_flg;
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    TRACE(0, "[%s][%d]: flg=%d", __func__, __LINE__, env->stream_flg);
    osMutexAcquire(env->mutex_id, osWaitForever);

    APP_DONGLE_CUST_SET_BIT(env->stream_flg_original, 1, APP_DONGLE_CUST_DIR_TX);

    if (env->stream_pending)
    {
        APP_DONGLE_CUST_SET_BIT(env->stream_flg_pending, 1, APP_DONGLE_CUST_DIR_TX);
        goto FUNC_RETURN;
    }

    if (APP_DONGLE_CUST_GET_BIT(env->stream_flg, APP_DONGLE_CUST_DIR_TX))
    {
        goto FUNC_RETURN;
    }

    temp_flg = env->stream_flg;
    APP_DONGLE_CUST_SET_BIT(env->stream_flg, 1, APP_DONGLE_CUST_DIR_TX);
    if (!env->timer_started)
    {
        env->stream_flg_record = temp_flg;
        env->timer_started = 1;
        osTimerStart(env->timer_id, APP_DONGLE_CUST_TIMER_DELAY_MS);
    }

FUNC_RETURN:
    osMutexRelease(env->mutex_id);
}

static void app_dongle_cust_playback_stop_cb(void)
{
    uint8_t temp_flg;
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    TRACE(0, "[%s][%d]: flg=%d", __func__, __LINE__, env->stream_flg);
    osMutexAcquire(env->mutex_id, osWaitForever);

    APP_DONGLE_CUST_SET_BIT(env->stream_flg_original, 0, APP_DONGLE_CUST_DIR_TX);

    if (env->stream_pending)
    {
        APP_DONGLE_CUST_SET_BIT(env->stream_flg_pending, 0, APP_DONGLE_CUST_DIR_TX);
        goto FUNC_RETURN;
    }

    if (!APP_DONGLE_CUST_GET_BIT(env->stream_flg, APP_DONGLE_CUST_DIR_TX))
    {
        goto FUNC_RETURN;
    }

    temp_flg = env->stream_flg;
    APP_DONGLE_CUST_SET_BIT(env->stream_flg, 0, APP_DONGLE_CUST_DIR_TX);
    if (env->timer_started)
    {
        // A direction change is already being debounced, the running timer
        // picks this change up when it fires
        goto FUNC_RETURN;
    }

    env->stream_flg_record = temp_flg;
    env->timer_started = 1;
    osTimerStart(env->timer_id, APP_DONGLE_CUST_TIMER_DELAY_MS);

FUNC_RETURN:
    osMutexRelease(env->mutex_id);
}

static void app_dongle_cust_capture_start_cb(void)
{
    uint8_t temp_flg;
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    TRACE(0, "[%s][%d]: flg=%d", __func__, __LINE__, env->stream_flg);
    osMutexAcquire(env->mutex_id, osWaitForever);

    APP_DONGLE_CUST_SET_BIT(env->stream_flg_original, 1, APP_DONGLE_CUST_DIR_RX);

    if (env->stream_pending)
    {
        APP_DONGLE_CUST_SET_BIT(env->stream_flg_pending, 1, APP_DONGLE_CUST_DIR_RX);
        goto FUNC_RETURN;
    }

    if (APP_DONGLE_CUST_GET_BIT(env->stream_flg, APP_DONGLE_CUST_DIR_RX))
    {
        goto FUNC_RETURN;
    }

    temp_flg = env->stream_flg;
    APP_DONGLE_CUST_SET_BIT(env->stream_flg, 1, APP_DONGLE_CUST_DIR_RX);
    if (!env->timer_started)
    {
        env->stream_flg_record = temp_flg;
        env->timer_started = 1;
        osTimerStart(env->timer_id, APP_DONGLE_CUST_TIMER_DELAY_MS);
    }

FUNC_RETURN:
    osMutexRelease(env->mutex_id);
}

static void app_dongle_cust_capture_stop_cb(void)
{
    uint8_t temp_flg;
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    TRACE(0, "[%s][%d]: flg=%d", __func__, __LINE__, env->stream_flg);
    osMutexAcquire(env->mutex_id, osWaitForever);

    APP_DONGLE_CUST_SET_BIT(env->stream_flg_original, 0, APP_DONGLE_CUST_DIR_RX);

    if (env->stream_pending)
    {
        APP_DONGLE_CUST_SET_BIT(env->stream_flg_pending, 0, APP_DONGLE_CUST_DIR_RX);
        goto FUNC_RETURN;
    }

    if (!APP_DONGLE_CUST_GET_BIT(env->stream_flg, APP_DONGLE_CUST_DIR_RX))
    {
        goto FUNC_RETURN;
    }

    temp_flg = env->stream_flg;
    APP_DONGLE_CUST_SET_BIT(env->stream_flg, 0, APP_DONGLE_CUST_DIR_RX);
    if (env->timer_started)
    {
        goto FUNC_RETURN;
    }

    env->stream_flg_record = temp_flg;
    env->timer_started = 1;
    osTimerStart(env->timer_id, APP_DONGLE_CUST_TIMER_DELAY_MS);

FUNC_RETURN:
    osMutexRelease(env->mutex_id);
}

// Stream settle notification reported by BTA_DONGLE_EVENT_STREAM_START/STOP,
// resolves the awaited operation, mirrors
// bts_lea_uc_cli_input_usb_normal_output_state()
static void app_dongle_cust_output_state(bool started, int status)
{
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    TRACE(0, "[%s][%d]: started=%d, status=%d, pending=%d, flg=%d, pending_flg=%d",
          __func__, __LINE__, started, status, env->stream_pending,
          env->stream_flg, env->stream_flg_pending);
    if (!env->opened)
    {
        return;
    }

    osMutexAcquire(env->mutex_id, osWaitForever);
    if (env->stream_pending)
    {
        env->stream_pending = 0;

        if (env->stream_flg != env->stream_flg_pending)
        {
            env->stream_flg_record = env->stream_flg;
            env->stream_flg = env->stream_flg_pending;
            env->timer_started = 1;
            osTimerStart(env->timer_id, APP_DONGLE_CUST_TIMER_DELAY_MS);
        }
    }

    if (!env->timer_started)
    {
        // Absorb any unrequested stream transition so the bookkeeping stays
        // consistent
        env->stream_flg_record = env->stream_flg;
        env->stream_flg_pending = env->stream_flg;
    }

    osMutexRelease(env->mutex_id);
}

// Connect/disconnect reconciliation, mirrors
// bts_lea_uc_cli_input_usb_normal_acl_state()
static void app_dongle_cust_acl_state(bool conn)
{
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    if (!env->opened)
    {
        return;
    }

    osMutexAcquire(env->mutex_id, osWaitForever);
    if (conn)
    {
        uint8_t want = app_dongle_cust_want_flg_get(env->stream_flg_original);

        // Adopt the usb host intent (masked with the compiled-in directions)
        // and apply it after the debounce
        if (env->stream_flg != want)
        {
            env->stream_flg_record = env->stream_flg;
            env->stream_flg = want;
            env->stream_flg_pending = want;
            env->stream_pending = 0;
            env->timer_started = 1;
            osTimerStart(env->timer_id, APP_DONGLE_CUST_TIMER_DELAY_MS);
        }
    }
    else
    {
        // Reset the runtime state, keep the usb host intent so the next
        // connect can restore the streams
        if (env->timer_started)
        {
            osTimerStop(env->timer_id);
        }
        env->timer_started = 0;
        env->stream_flg = 0;
        env->stream_flg_record = 0;
        env->stream_flg_pending = 0;
        env->stream_pending = 0;
    }
    osMutexRelease(env->mutex_id);
}

static const USB_AUDIO_SOURCE_EVENT_CALLBACK_T app_dongle_cust_cb_list =
{
    .data_recv_cb           = app_dongle_cust_playback_data_cb,
    .data_send_cb           = app_dongle_cust_capture_data_cb,
    .playback_start_cb      = app_dongle_cust_playback_start_cb,
    .playback_stop_cb       = app_dongle_cust_playback_stop_cb,
    .capture_start_cb       = app_dongle_cust_capture_start_cb,
    .capture_stop_cb        = app_dongle_cust_capture_stop_cb,
    .playback_vol_change_cb = app_dongle_cust_playback_vol_cb,
    .capture_vol_change_cb  = app_dongle_cust_capture_vol_cb,
};

// Register the usb audio input bridge to the usb audio source
static int app_dongle_cust_bridge_start(void)
{
    osTimerAttr_t timer_attr = {0};
    osMutexAttr_t mutex_attr = {0};
    const bta_dongle_info_t *info = NULL;
    bta_dongle_reconfig_t recfg = {0};
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    if (env->opened)
    {
        return BTA_DONGLE_ERROR_ALREADY;
    }

    if ((bta_dongle_get_info(&info) != BTA_DONGLE_ERROR_NO) || !info ||
            (info->open_param.output_type != BTA_DONGLE_DATA_PATH_LEA_UC) ||
            (info->open_param.input_type != BTA_DONGLE_DATA_PATH_CUSTOM))
    {
        return BTA_DONGLE_ERROR_STATE;
    }

    timer_attr.name = APP_DONGLE_CUST_TIMER_NAME;
    env->timer_id = osTimerNew(app_dongle_cust_stream_timer, osTimerOnce, env, &timer_attr);
    if (!env->timer_id)
    {
        TRACE(0, "[%s][%d]: create timer fail", __func__, __LINE__);
        return BTA_DONGLE_ERROR_INS_RESOURCES;
    }

    mutex_attr.name = APP_DONGLE_CUST_MUTEX_NAME;
    mutex_attr.attr_bits = osMutexRecursive;
    env->mutex_id = osMutexNew(&mutex_attr);
    if (!env->mutex_id)
    {
        TRACE(0, "[%s][%d]: create mutex fail", __func__, __LINE__);
        osTimerDelete(env->timer_id);
        env->timer_id = NULL;
        return BTA_DONGLE_ERROR_INS_RESOURCES;
    }

    env->playback_old_vol = APP_DONGLE_CUST_VOL_INVALID;
    env->playback_new_vol = APP_DONGLE_CUST_VOL_INVALID;
    env->capture_old_vol = APP_DONGLE_CUST_VOL_INVALID;
    env->capture_new_vol = APP_DONGLE_CUST_VOL_INVALID;

    // Track the runtime usb audio format and publish it through the bta
    // reconfig so the service ASE codec configuration follows the real usb
    // format. The current cis configuration is passed through unchanged.
    usb_audio_get_param(&env->usb_param);
    recfg.input_param.af.playback_sample_rate = env->usb_param.playback_sample_rate;
    recfg.input_param.af.playback_ch_num      = env->usb_param.playback_ch_num;
    recfg.input_param.af.playback_bits_byte   = env->usb_param.playback_bits_byte;
    recfg.input_param.af.playback_duration_ms = APP_DONGLE_CUST_UC_SDU_INTERVAL_US / 1000;
    recfg.input_param.af.capture_sample_rate  = env->usb_param.capture_sample_rate;
    recfg.input_param.af.capture_ch_num       = env->usb_param.capture_ch_num;
    recfg.input_param.af.capture_bits_byte    = env->usb_param.capture_bits_byte;
    recfg.input_param.af.capture_duration_ms  = APP_DONGLE_CUST_UC_SDU_INTERVAL_US / 1000;
    recfg.output_param.lea_uc = info->open_param.output_param.lea_uc;
    bta_dongle_reconfig_param(&recfg);

    // Restart the usb audio source so a host stream already in progress is
    // re-reported through the callbacks
    usb_audio_app(false);
    usb_audio_source_config_init(&app_dongle_cust_cb_list);
    usb_audio_app(true);

    env->opened = 1;
    TRACE(0, "[%s][%d]: usb input bridge opened", __func__, __LINE__);

    return BTA_DONGLE_ERROR_NO;
}

static void app_dongle_cust_bridge_stop(void)
{
    app_dongle_cust_env_t *env = &app_dongle_cust_env;

    if (!env->opened)
    {
        return;
    }
    env->opened = 0;

    TRACE(0, "[%s][%d]: usb input bridge close", __func__, __LINE__);
    osMutexAcquire(env->mutex_id, osWaitForever);
    usb_audio_source_config_init(NULL);

    if (env->timer_id)
    {
        osTimerStop(env->timer_id);
        osTimerDelete(env->timer_id);
        env->timer_id = NULL;
    }

    osMutexRelease(env->mutex_id);

    if (env->mutex_id)
    {
        osMutexDelete(env->mutex_id);
        env->mutex_id = NULL;
    }

    memset(env, 0, sizeof(app_dongle_cust_env_t));
}

// Keep scanning while there is room for one more connected device
static void app_dongle_cust_pairing_check(void)
{
    const bta_dongle_info_t *info = NULL;

    if ((bta_dongle_get_info(&info) != BTA_DONGLE_ERROR_NO) || !info)
    {
        return;
    }

    if (info->conn_dev_count < BTA_DONGLE_CONN_DEV_MAX)
    {
        bta_dongle_scan_start();
    }
}

// Dongle service event callback
static void app_dongle_cust_event_cb(bta_dongle_event_t *event)
{
    switch (event->event)
    {
        case BTA_DONGLE_EVENT_OPEN:
        {
            TRACE(0, "[%s][%d]: dongle_open: %d", __func__, __LINE__,
                  event->param.open.status);
            if (event->param.open.status == BTA_DONGLE_ERROR_NO)
            {
                app_dongle_cust_env.dongle_opened = 1;
                app_dongle_cust_bridge_start();
                bta_dongle_scan_start();
            }
        }
        break;
        case BTA_DONGLE_EVENT_CLOSE:
        {
            TRACE(0, "[%s][%d]: dongle_close: %d", __func__, __LINE__,
                  event->param.close.status);
            app_dongle_cust_bridge_stop();
            app_dongle_cust_env.dongle_opened = 0;
        }
        break;
        case BTA_DONGLE_EVENT_SCAN_REPORT:
        {
            uint8_t *local_name = factory_section_get_ble_name();

            TRACE(0, "[%s][%d]: scan_report: name=%s, rssi=%d", __func__, __LINE__,
                  event->param.scan_report.name ? event->param.scan_report.name : "dev no name",
                  event->param.scan_report.rssi);

            if ((!local_name) || (!event->param.scan_report.name))
            {
                break;
            }

            if (!strcmp((char *)local_name, event->param.scan_report.name))
            {
                bta_dongle_scan_stop();
                bta_dongle_conn_dev_param_t conn_param = {0};

                memcpy(conn_param.addr, event->param.scan_report.addr,
                       sizeof(conn_param.addr));
                bta_dongle_conn_dev(&conn_param);
            }
        }
        break;
        case BTA_DONGLE_EVENT_DEV_CONN:
        {
            TRACE(0, "[%s][%d]: dongle_conn: %d", __func__, __LINE__,
                  event->param.dev_conn.status);
            DUMP8("%02x ", event->param.dev_conn.addr, 6);
            app_dongle_cust_acl_state(true);
            app_dongle_cust_pairing_check();
        }
        break;
        case BTA_DONGLE_EVENT_DEV_DISCONN:
        {
            bta_dongle_stream_stop_param_t stream_stop_param = {0};

            TRACE(0, "[%s][%d]: dongle_disconn: %d", __func__, __LINE__,
                  event->param.dev_disconn.status);
            DUMP8("%02x ", event->param.dev_disconn.addr, 6);
            memcpy(stream_stop_param.addr, event->param.dev_disconn.addr, 6);
            stream_stop_param.lea_uc.sink = true;
            stream_stop_param.lea_uc.source = true;
            bta_dongle_stream_stop(&stream_stop_param);
            app_dongle_cust_acl_state(false);
            app_dongle_cust_pairing_check();
        }
        break;
        case BTA_DONGLE_EVENT_STREAM_START:
        {
            TRACE(0, "[%s][%d]: dongle_stream_start", __func__, __LINE__);
            app_dongle_cust_output_state(true, event->param.stream_start.status);
        }
        break;
        case BTA_DONGLE_EVENT_STREAM_STOP:
        {
            TRACE(0, "[%s][%d]: dongle_stream_stop", __func__, __LINE__);
            app_dongle_cust_output_state(false, event->param.stream_stop.status);
        }
        break;
        default:
            break;
    }
}

// Prepare the bta open parameter for input_path = usb
static void app_dongle_cust_open_param_prepare(bta_dongle_open_t *open_param)
{
    // Input path: BTA_DONGLE_DATA_PATH_CUSTOM audio format
    open_param->input_param.af.playback_sample_rate  = APP_DONGLE_CUST_TX_SAMPLE_RATE;
    open_param->input_param.af.playback_ch_num       = APP_DONGLE_CUST_TX_CHANNEL_NUM;
    open_param->input_param.af.playback_bits_byte    = APP_DONGLE_CUST_TX_BITS_BYTE;
    open_param->input_param.af.playback_duration_ms  = APP_DONGLE_CUST_UC_SDU_INTERVAL_US / 1000;
    open_param->input_param.af.capture_sample_rate   = APP_DONGLE_CUST_RX_SAMPLE_RATE;
    open_param->input_param.af.capture_ch_num        = APP_DONGLE_CUST_RX_CHANNEL_NUM;
    open_param->input_param.af.capture_bits_byte     = APP_DONGLE_CUST_RX_BITS_BYTE;
    open_param->input_param.af.capture_duration_ms   = APP_DONGLE_CUST_UC_SDU_INTERVAL_US / 1000;

    // Output path: BTA_DONGLE_DATA_PATH_LEA_UC cis configuration, lc3 codec
    open_param->output_param.lea_uc.codec_id[0]      = 0x06;
    open_param->output_param.lea_uc.cig_count        = 1;
    open_param->output_param.lea_uc.cig_param[0].sdu_interval_us = APP_DONGLE_CUST_UC_SDU_INTERVAL_US;
    open_param->output_param.lea_uc.cig_param[0].iso_interval_us = APP_DONGLE_CUST_UC_SDU_INTERVAL_US;
    open_param->output_param.lea_uc.cig_param[0].ft  = APP_DONGLE_CUST_UC_FT;
    open_param->output_param.lea_uc.cig_param[0].cis_count = APP_DONGLE_CUST_UC_CIS_NUM;
    open_param->output_param.lea_uc.cig_param[0].cis_param[0].nse = APP_DONGLE_CUST_UC_NSE;
    open_param->output_param.lea_uc.cig_param[0].cis_param[0].phy = APP_DONGLE_CUST_UC_PHY;
    open_param->output_param.lea_uc.cig_param[0].cis_param[0].bn  = APP_DONGLE_CUST_UC_BN;
    open_param->output_param.lea_uc.cig_param[0].cis_param[0].sdu_max_tx = APP_DONGLE_CUST_UC_SDU_TX_OCTET;
    open_param->output_param.lea_uc.cig_param[0].cis_param[0].sdu_max_rx = APP_DONGLE_CUST_UC_SDU_RX_OCTET;
    open_param->output_param.lea_uc.cig_param[0].cis_param[0].pdu_max_tx = APP_DONGLE_CUST_UC_SDU_TX_OCTET;
    open_param->output_param.lea_uc.cig_param[0].cis_param[0].pdu_max_rx = APP_DONGLE_CUST_UC_SDU_RX_OCTET;
}

void app_dongle_cust_init(void)
{
    int ret;
    bta_dongle_open_t open_param = {0};

    open_param.input_type  = BTA_DONGLE_DATA_PATH_CUSTOM;
    open_param.output_type = BTA_DONGLE_DATA_PATH_LEA_UC;
    open_param.dev_name    = APP_DONGLE_CUST_DEV_NAME;
    open_param.event_cb    = app_dongle_cust_event_cb;

    app_dongle_cust_open_param_prepare(&open_param);

    ret = bta_dongle_open(&open_param);
    if (ret != BTA_DONGLE_ERROR_NO)
    {
        TRACE(0, "[%s][%d]: bta_dongle_open fail, ret=%d!", __func__, __LINE__, ret);
    }
}

void app_dongle_cust_deinit(void)
{
    if (app_dongle_cust_env.dongle_opened)
    {
        bta_dongle_close();
    }
    app_dongle_cust_bridge_stop();
}
