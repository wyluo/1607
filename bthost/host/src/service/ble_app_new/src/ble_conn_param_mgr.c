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

#include "bthost_logger.h"
#include "app_ble.h"
#include "gap_service.h"

/* ---------- Configuration ---------- */
#ifndef MAX_CONN_NUM
#define MAX_CONN_NUM                (BLE_CONNECTION_MAX)
#endif

#define ACTIVE_UPDATE_MAX_RETRY     3       /* N */
#define PEER_REJECT_MAX             3       /* M */

#define ACTIVE_RETRY_DELAY_MS       (30*1000)  /* when retry limit reached, delay next round */
#define PEER_ACCEPT_DELAY_MS        (20*1000)  /* after forced accept, delay before active attempt */
#define DFAULT_SUPERV_TIMEOUT_10MS  (500)

/* ---------- Control block per connection ---------- */
typedef struct
{
    bool used;
    uint16_t conn_handle;

    uint16_t prefer_min_1_25ms;
    uint16_t prefer_max_1_25ms;
    uint16_t peripheral_latency;
    uint16_t superv_timeout_10ms;

    /* Active update state */
    uint8_t active_retry_count;
    osTimerId_t active_timer;   /* used to delay next round after reaching retry ceiling */

    /* Peer-request handling */
    uint8_t peer_reject_count;
    osTimerId_t peer_timer;     /* after forced accept, start this timer to schedule active try */

} cp_ctrl_t;

typedef struct
{
    BLE_CONN_PARAM_MODE_E mode;
    bool enable;
} cp_updata_conn_param_t;

static cp_ctrl_t g_cp_table[MAX_CONN_NUM];

// bit mask of the existing conn param modes
static uint32_t existingBleConnParamModes[BLE_CONNECTION_MAX] = {0};

// interval in the unit of 1.25ms
static const BLE_CONN_PARAM_CONFIG_T ble_conn_param_config[BLE_CONN_PARAM_MODE_NUM] =
{
    // default value: for the case of BLE just connected and the BT idle state
    {BLE_CONN_PARAM_MODE_DEFAULT, BLE_CONN_PARAM_PRIORITY_NORMAL, 36, 36, 0},

    {BLE_CONN_PARAM_MODE_AI_STREAM_ON, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL1, 16, 16, 0},

    {BLE_CONN_PARAM_MODE_A2DP_ON, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL0, 48, 48, 0},

    {BLE_CONN_PARAM_MODE_HFP_ON, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL2, 48, 48, 0},

    {BLE_CONN_PARAM_MODE_OTA, BLE_CONN_PARAM_PRIORITY_HIGH, 12, 12, 0},

    {BLE_CONN_PARAM_MODE_OTA_SLOWER, BLE_CONN_PARAM_PRIORITY_HIGH, 20, 20, 0},

    {BLE_CONN_PARAM_MODE_SNOOP_EXCHANGE, BLE_CONN_PARAM_PRIORITY_HIGH, 8, 24, 0},

    // BAP Spec Table 8.3
    // To avoid the service discovery and encryption setup taking too long,
    // the Central should use the short connection intervals defined below
    {BLE_CONN_PARAM_MODE_SVC_DISC, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL2, 8, 24, 0},

    // BAP Spec Table 8.4
    {BLE_CONN_PARAM_MODE_ISO_DATA, BLE_CONN_PARAM_PRIORITY_HIGH, 48, 48, 0},

    {BLE_CONN_PARAM_MODE_IDLE, BLE_CONN_PARAM_PRIORITY_NORMAL, 400, 400, 0},
    // TODO: add mode cases if needed
};

/* ---------- Internal helpers ---------- */

static bool validate_interval_range(uint16_t min_interval, uint16_t max_interval)
{
    /* BLE spec requires: 6 <= min_interval <= max_interval <= 3200 (1.25ms units) */
    if (min_interval < 6 || min_interval > 3200)
    {
        return false;
    }
    if (max_interval < 6 || max_interval > 3200)
    {
        return false;
    }
    if (min_interval > max_interval)
    {
        return false;
    }
    return true;
}

static void ble_update_interval(uint16_t conn_handle, uint16_t interval_min,
                                uint16_t interval_max, uint16_t latency, uint16_t supervision_to)
{
    gap_update_params_t params = {0};

    /* Validate parameters before use */
    if (!validate_interval_range(interval_min, interval_max))
    {
        DEBUG_INFO(0, "[CON PARAM][%d] Invalid interval range [%d, %d]", conn_handle, interval_min, interval_max);
        return;
    }

    params.conn_interval_min_1_25ms = interval_min;
    params.conn_interval_max_1_25ms = interval_max;
    params.max_peripheral_latency = latency;
    params.superv_timeout_10ms = supervision_to;
    gap_update_le_conn_parameters(conn_handle, &params);
}

static uint16_t ble_get_curr_interval(uint16_t conn_handle)
{
    return app_ble_get_connection_interval_1_25_ms(app_ble_get_conidx_from_conhdl(conn_handle));
}

/* find control block by conn_handle */
static cp_ctrl_t *cp_find(uint16_t conn_handle)
{
    for (int i = 0; i < MAX_CONN_NUM; ++i)
    {
        if (g_cp_table[i].used && g_cp_table[i].conn_handle == conn_handle)
        {
            return &g_cp_table[i];
        }
    }
    return NULL;
}

/* free a control block */
static void cp_free(cp_ctrl_t *cb)
{
    if (!cb)
    {
        return;
    }
    if (cb->active_timer)
    {
        osTimerStop(cb->active_timer);
        /* osTimerDelete() not standardized everywhere; leaving timer as is is ok */
    }
    if (cb->peer_timer)
    {
        osTimerStop(cb->peer_timer);
    }
    memset(cb, 0, sizeof(cp_ctrl_t));
}

/* check interval in preferred range (inclusive) */
static inline bool cp_interval_in_range(cp_ctrl_t *cb, uint16_t interval_1_25ms)
{
    if (!cb)
    {
        return true;
    }
    if (cb->prefer_min_1_25ms == 0 || cb->prefer_max_1_25ms == 0)
    {
        return true;    /* not configured => accept all */
    }
    return (interval_1_25ms >= cb->prefer_min_1_25ms) && (interval_1_25ms <= cb->prefer_max_1_25ms);
}

/* ---------- Timer callbacks ----------
 * Because some CMSIS-RTOS2 implementations require the callback at creation,
 * we define static callbacks and use the cb pointer passed as argument.
 */

/* forward declare */
static void cp_active_timer_cb(void *argument);
static void cp_peer_timer_cb(void *argument);

/* ---------- Core logic: active update attempt ---------- */

/* internal: do actual update via your ble_update_interval() */
static void cp_do_active_update(cp_ctrl_t *cb)
{
    if (!cb)
    {
        return;
    }

    /* check current interval again before update */
    uint16_t cur = ble_get_curr_interval(cb->conn_handle);
    DEBUG_INFO(0, "[CON PARAM][%d] cp_do_active_update check current interval=%d", cb->conn_handle, cur);

    if (cp_interval_in_range(cb, cur))
    {
        /* already ok, reset counter */
        cb->active_retry_count = 0;
        DEBUG_INFO(0, "[CON PARAM][%d] already within preferred range", cb->conn_handle);
        return;
    }

    if (cb->active_retry_count >= ACTIVE_UPDATE_MAX_RETRY)
    {
        /* reached limit: schedule next round after ACTIVE_RETRY_DELAY_MS */
        DEBUG_INFO(0, "[CON PARAM][%d] active retry reached limit (%d), will delay %d ms",
                   cb->conn_handle, cb->active_retry_count, ACTIVE_RETRY_DELAY_MS);
        osTimerStart(cb->active_timer, ACTIVE_RETRY_DELAY_MS);
        return;
    }

    /* attempt an update */
    cb->active_retry_count++;
    DEBUG_INFO(0, "[CON PARAM][%d] Attempting active update try %d: prefer [%d, %d]",
               cb->conn_handle, cb->active_retry_count,
               cb->prefer_min_1_25ms, cb->prefer_max_1_25ms);

    /* latency and supervision timeout are configurable; using defaults here */
    ble_update_interval(cb->conn_handle,
                        cb->prefer_min_1_25ms,
                        cb->prefer_max_1_25ms,
                        cb->peripheral_latency,
                        cb->superv_timeout_10ms);
}

/* public: manually trigger an active retry attempt (force) */
void ble_cp_trigger_retry(uint16_t conn_handle)
{
    cp_ctrl_t *cb = cp_find(conn_handle);
    if (!cb)
    {
        DEBUG_INFO(0, "[CON PARAM][%d] trigger_retry: no control block", conn_handle);
        return;
    }
    DEBUG_INFO(0, "[CON PARAM][%d] External trigger retry", conn_handle);
    cp_do_active_update(cb);
}

/* ---------- Timer callback implementations ---------- */

/* active timer fired: reset retry count and try again */
static void cp_active_timer_cb(void *argument)
{
    cp_ctrl_t *cb = (cp_ctrl_t *)argument;
    if (!cb || !cb->used)
    {
        return;
    }

    DEBUG_INFO(0, "[CON PARAM][%d] active_timer fired, reset retry_count and try", cb->conn_handle);
    cb->active_retry_count = 0;
    cp_do_active_update(cb);
}

/* peer timer fired: after forced-accept we attempt active update */
static void cp_peer_timer_cb(void *argument)
{
    cp_ctrl_t *cb = (cp_ctrl_t *)argument;
    if (!cb || !cb->used)
    {
        return;
    }

    DEBUG_INFO(0, "[CON PARAM][%d] peer_timer fired, attempt active update", cb->conn_handle);
    cb->active_retry_count = 0;
    cp_do_active_update(cb);
}

void ble_cp_dump_all(void)
{
    for (int i = 0; i < MAX_CONN_NUM; ++i)
    {
        if (g_cp_table[i].used)
        {
            DEBUG_INFO(0, "[CON PARAM] slot %d: conn=%d prefer=[%d,%d] active_retry=%d peer_reject=%d",
                       i,
                       g_cp_table[i].conn_handle,
                       g_cp_table[i].prefer_min_1_25ms,
                       g_cp_table[i].prefer_max_1_25ms,
                       g_cp_table[i].active_retry_count,
                       g_cp_table[i].peer_reject_count);
        }
    }
}

/* ---------- Update by conn mode selected ---------- */

static bool app_ble_update_conn_foreach(gap_conn_item_t *conn, void *priv)
{
    cp_updata_conn_param_t *p = (cp_updata_conn_param_t *)priv;
    // Only update le acl
    if (conn->conn_type == HCI_CONN_TYPE_LE_ACL)
    {
        app_ble_update_conn_param_mode_of_specific_connection(conn->con_idx, p->mode, p->enable);
    }
    return gap_continue_loop;
}

void app_ble_update_conn_param_mode(BLE_CONN_PARAM_MODE_E mode, bool enable)
{
    cp_updata_conn_param_t param = {0};
    param.mode = mode;
    param.enable = enable;
    gap_conn_foreach(app_ble_update_conn_foreach, &param);
}

void app_ble_update_conn_param_mode_of_specific_connection(uint8_t con_idx, BLE_CONN_PARAM_MODE_E mode, bool enable)
{
    const BLE_CONN_PARAM_CONFIG_T *pConfig = &ble_conn_param_config[mode];
    uint8_t conidx = gap_zero_based_conidx(con_idx);
    uint32_t index = 0;

    if (conidx > BLE_CONNECTION_MAX)
    {
        DEBUG_ERROR(0, "Invalid conn %d", conidx);
        return;
    }

    DEBUG_INFO(0, "Update conn param %d bf %d mode %d en %d", conidx, existingBleConnParamModes[conidx], mode, enable);

    if (enable)
    {
        if (existingBleConnParamModes[conidx] & (1 << mode))
        {
            // already existing, directly return
            return;
        }
        else
        {
            // update the bit-mask
            existingBleConnParamModes[conidx] |= (1 << mode);
            // not existing yet, need to go throuth the existing params to see whether
            // we need to update the param
            for (index = 0; index < ARRAY_SIZE(ble_conn_param_config); index++)
            {
                if (((uint32_t)1 << ble_conn_param_config[index].ble_conn_param_mode) &
                        existingBleConnParamModes[conidx])
                {
                    if (ble_conn_param_config[index].priority > pConfig->priority)
                    {
                        // one of the exiting param has higher priority than this one,
                        // so do nothing but update the bit-mask
                        return;
                    }
                }
            }
            // no higher priority conn param existing, so we need to apply this one
        }
    }
    else
    {
        // doesn't exist, directly return
        if (!(existingBleConnParamModes[conidx] & (1 << mode)))
        {
            return;
        }
        else
        {
            uint8_t priorityDisabled = pConfig->priority;
            // update the bit-mask
            existingBleConnParamModes[conidx] &= (~(1 << mode));

            if (0 == existingBleConnParamModes[conidx])
            {
                // restore to the default CI
                pConfig = &ble_conn_param_config[0];
                goto label_update;
            }

            pConfig = NULL;
            // existing, need to apply for the highest priority conn param
            for (index = 0; index < ARRAY_SIZE(ble_conn_param_config); index++)
            {
                if (((uint32_t)1 << (uint8_t)ble_conn_param_config[index].ble_conn_param_mode) &
                        existingBleConnParamModes[conidx])
                {
                    if (NULL != pConfig)
                    {
                        if (ble_conn_param_config[index].priority > pConfig->priority)
                        {
                            pConfig = &ble_conn_param_config[index];
                        }
                    }
                    else
                    {
                        pConfig = &ble_conn_param_config[index];
                    }
                }
            }

            if (pConfig && priorityDisabled < pConfig->priority)
            {
                // The priority of the disabled mode is less than that of the existing one,
                // indicating that it is already latest
                return;
            }
        }
    }

label_update:

    ble_con_param_set_prefer_range(app_ble_get_conhdl_from_conidx(conidx), pConfig->conn_interval_min,
                                   pConfig->conn_interval_max, DFAULT_SUPERV_TIMEOUT_10MS, pConfig->conn_slave_latency_cnt);
}

static void app_ble_reset_conn_param_mode(uint8_t con_idx)
{
    uint8_t conidx = gap_zero_based_conidx(con_idx);
    existingBleConnParamModes[conidx] = 0;
}

static void app_ble_conn_param_upd_req_pre_handler(uint8_t conidx, uint32_t peer_min_1_25ms)
{

}

/* ---------- Public API: set preferred range ---------- */

/* initialize cp table and create proper timers (call once at startup) */
void ble_con_param_mgr_init(void)
{
    memset(g_cp_table, 0, sizeof(g_cp_table));

    /* create timers for each slot with proper callbacks and argument */
    for (int i = 0; i < MAX_CONN_NUM; ++i)
    {
        /* Create active_timer */
        g_cp_table[i].active_timer = osTimerNew((osTimerFunc_t)cp_active_timer_cb, osTimerOnce, &g_cp_table[i], NULL);
        g_cp_table[i].peer_timer   = osTimerNew((osTimerFunc_t)cp_peer_timer_cb,   osTimerOnce, &g_cp_table[i], NULL);
        /* We will mark used when an allocation is needed */
        osTimerStop(g_cp_table[i].active_timer);
        osTimerStop(g_cp_table[i].peer_timer);
    }
}

/*
 * Configure preferred interval range for a connection.
 * If cb not exist, allocate it.
 * Immediately check current interval and attempt active update if needed.
 */
void ble_con_param_set_prefer_range(uint16_t conn_handle, uint16_t prefer_min_1_25ms,
                                    uint16_t prefer_max_1_25ms, uint16_t superv_timeout_10ms, uint16_t peripheral_latency_cnt)
{
    if (app_ble_get_conidx_from_conhdl(conn_handle) == GAP_INVALID_CONIDX)
    {
        DEBUG_INFO(0, "[CON PARAM][%d] set_prefer_range failed: no conn", conn_handle);
        return;
    }

    cp_ctrl_t *cb = cp_find(conn_handle);
    if (!cb)
    {
        /* allocate an unused slot */
        for (int i = 0; i < MAX_CONN_NUM; ++i)
        {
            if (!g_cp_table[i].used)
            {
                cb = &g_cp_table[i];
                cb->used = true;
                cb->conn_handle = conn_handle;
                /* timers already created in ble_cp_init; their argument points to this table entry */
                break;
            }
        }
        if (!cb)
        {
            DEBUG_INFO(0, "[CON PARAM][%d] set_prefer_range failed: no free slot", conn_handle);
            return;
        }
    }

    cb->prefer_min_1_25ms = prefer_min_1_25ms;
    cb->prefer_max_1_25ms = prefer_max_1_25ms;
    cb->peripheral_latency = peripheral_latency_cnt;
    cb->superv_timeout_10ms = superv_timeout_10ms;
    cb->active_retry_count = 0;
    cb->peer_reject_count = 0;

    /* stop any running timers */
    if (cb->active_timer)
    {
        osTimerStop(cb->active_timer);
    }
    if (cb->peer_timer)
    {
        osTimerStop(cb->peer_timer);
    }

    DEBUG_INFO(0, "[CON PARAM][%d] set prefer range [%d, %d] latecny:%d ",
               conn_handle, prefer_min_1_25ms, prefer_max_1_25ms, peripheral_latency_cnt);

    /* immediate check */
    uint16_t cur = ble_get_curr_interval(conn_handle);
    DEBUG_INFO(0, "[CON PARAM][%d] current interval=%d", conn_handle, cur);
    if (!cp_interval_in_range(cb, cur))
    {
        DEBUG_INFO(0, "[CON PARAM][%d] not in range: start active update", conn_handle);
        cp_do_active_update(cb);
    }
    else
    {
        DEBUG_INFO(0, "[CON PARAM][%d] already in range: no action", conn_handle);
    }
}

/*
 * Called by the SDK when a peer requests a connection parameter update.
 * Return true to accept, false to reject.
 *
 * If too many rejects happen (>= PEER_REJECT_MAX), function will accept and start a delay timer
 * that will later attempt an active update.
 */
bool ble_con_param_mgr_on_peer_upd_req(uint16_t conn_handle, uint8_t conidx, uint16_t peer_min_1_25ms, uint16_t peer_max_1_25ms)
{
    app_ble_conn_param_upd_req_pre_handler(conidx, peer_min_1_25ms);

    cp_ctrl_t *cb = cp_find(conn_handle);

    /* if not managed yet, allocate control block */
    if (!cb)
    {
        /* allocate */
        for (int i = 0; i < MAX_CONN_NUM; ++i)
        {
            if (!g_cp_table[i].used)
            {
                cb = &g_cp_table[i];
                cb->used = true;
                cb->conn_handle = conn_handle;
                break;
            }
        }
        /* If still no slot, safest thing is accept */
        if (!cb)
        {
            DEBUG_INFO(0, "[CON PARAM][%d] peer_req: no slot, accept by default", conn_handle);
            return true;
        }
    }

    DEBUG_INFO(0, "[CON PARAM][%d] peer_req: peer_range=[%d, %d], prefer=[%d, %d]",
               conn_handle, peer_min_1_25ms, peer_max_1_25ms,
               cb->prefer_min_1_25ms, cb->prefer_max_1_25ms);

    /* If prefer not configured, accept automatically */
    if (cb->prefer_min_1_25ms == 0 || cb->prefer_max_1_25ms == 0)
    {
        DEBUG_INFO(0, "[CON PARAM][%d] prefer not configured -> accept", conn_handle);
        cb->peer_reject_count = 0;
        return true;
    }

    /* If peer range overlaps our prefer range -> accept */
    bool overlap = !(peer_max_1_25ms < cb->prefer_min_1_25ms || peer_min_1_25ms > cb->prefer_max_1_25ms);
    if (overlap)
    {
        DEBUG_INFO(0, "[CON PARAM][%d] peer range overlap -> accept", conn_handle);
        cb->peer_reject_count = 0;
        return true;
    }

    /* peer request out of our prefer range, decide reject or accept after thresholds */
    if (cb->peer_reject_count < PEER_REJECT_MAX)
    {
        cb->peer_reject_count++;
        DEBUG_INFO(0, "[CON PARAM][%d] peer_req rejected (%d/%d)", conn_handle, cb->peer_reject_count, PEER_REJECT_MAX);
        return false;
    }

    /* reach threshold: accept and schedule an active update attempt after delay */
    DEBUG_INFO(0, "[CON PARAM][%d] peer reject threshold reached -> accept and start peer_timer %d ms",
               conn_handle, PEER_ACCEPT_DELAY_MS);

    cb->peer_reject_count = 0;
    if (cb->peer_timer)
    {
        osTimerStart(cb->peer_timer, PEER_ACCEPT_DELAY_MS);
    }
    return true;
}

/*
 * Call this when connection parameter update complete event arrives.
 * status == 0 : success; non-zero : failed/rejected
 */
void ble_con_param_mgr_on_upd_complete(uint16_t conn_handle, int status)
{
    cp_ctrl_t *cb = cp_find(conn_handle);
    if (!cb)
    {
        DEBUG_INFO(0, "[CON PARAM][%d] update_complete: no cb", conn_handle);
        return;
    }

    if (status == 0)
    {
        /* success: check current interval and reset retry if within range */
        uint16_t cur = ble_get_curr_interval(conn_handle);
        DEBUG_INFO(0, "[CON PARAM][%d] update_complete success current_interval=%d", conn_handle, cur);

        if (cp_interval_in_range(cb, cur))
        {
            cb->active_retry_count = 0;
            DEBUG_INFO(0, "[CON PARAM][%d] now within prefer range, reset retry", conn_handle);
        }
        else
        {
            /* still not in range: try again (but obey retry counter) */
            DEBUG_INFO(0, "[CON PARAM][%d] still not in range after success -> attempt again", conn_handle);
            cp_do_active_update(cb);
        }
    }
    else
    {
        /* failed or rejected: attempt retry (this will schedule delay if retry ceiling reached) */
        DEBUG_INFO(0, "[CON PARAM][%d] upd complete failed status=%d -> attempt retry", conn_handle, status);
        cp_do_active_update(cb);
    }
}

void ble_con_param_mgr_on_disconnected(uint16_t conn_handle, uint8_t conidx)
{
    cp_ctrl_t *cb = cp_find(conn_handle);
    if (!cb)
    {
        DEBUG_INFO(0, "[CON PARAM][%d] clear: not found", conn_handle);
        return;
    }

    DEBUG_INFO(0, "[CON PARAM][%d] disconnected cleanup", conn_handle);
    cp_free(cb);

    app_ble_reset_conn_param_mode(conidx);
}
