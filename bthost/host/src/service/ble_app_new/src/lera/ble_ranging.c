/***************************************************************************
 *
 * Copyright (c) 2015-2024 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means: or stored in a database or retrieval system: without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright: trade secret:
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "bt_sys_config.h"

#if (BLE_RAP_CLIENT_SUPPORT || BLE_RAP_SERVER_SUPPORT)

#include "bluetooth.h"
#define LERA_LOG_MODULE "LERA"
#define LERA_LOG_LEVEL  LERA_LOG_LEVEL_INFO
#include "ble_ranging_log.h"
#include "ranging.h"
#include "ble_ranging.h"
#include "ble_device_info.h"
#include "nvrecord_extension.h"

#if BLE_RAP_CLIENT_SUPPORT
#include "ble_rapc.h"
#include "ble_ra_cal.h"
#endif

#define LERA_RAD_CACHE_CAPACITY     (10)
#define LERA_LDRC_TIMEOUT           (5)

#if (BLE_RAP_SERVER_SUPPORT)
static void lera_raps_event_handler(raps_event_t event, raps_event_param_t param);
static void lera_raps_get_filter_cfg_handle(uint16_t connhdl, rap_filter_cfg_t **pp_filter_cfg);
static void lera_raps_store_filter_cfg_handle(uint16_t connhdl, rap_filter_cfg_t *p_filter_cfg);

static void lera_raps_exception_handler(raps_exception_t exception, raps_exception_param_t param);

const raps_upper_cb_t lera_raps_callback =
{
    .event_cb      = lera_raps_event_handler,
    .exception_cb  = lera_raps_exception_handler,
};

static void lera_raps_event_handler(raps_event_t event, raps_event_param_t param)
{
    switch (event)
    {
        case RAPS_EVENT_CONNECTED:
        case RAPS_EVENT_DISCONNECTED:
            break;
        case RAPS_EVENT_GET_FILTER_CFG_FROM_NV:
        {
            raps_event_get_filter_cfg_param_t *item = param.get_filter_cfg;
            lera_raps_get_filter_cfg_handle(item->connhdl, item->pp_filter_cfg);
        }
        break;
        case RAPS_EVENT_STORE_FILTER_CFG_IN_NV:
        {
            raps_event_store_filter_cfg_param_t *item = param.store_filter_cfg;
            lera_raps_store_filter_cfg_handle(item->connhdl, item->p_filter_cfg);
        }
        break;
        default:
            break;
    }
}

static void lera_raps_get_filter_cfg_handle(uint16_t connhdl, rap_filter_cfg_t **pp_filter_cfg)
{
    uint8_t zero_addr[BLE_ADDR_SIZE] = {0};
    ble_bdaddr_t peer_addr = cs_get_peer_addr_by_connhdl(connhdl);
    if (!memcmp(peer_addr.addr, zero_addr, BLE_ADDR_SIZE))
    {
        // log error
        // the peer address should not be zero for RAP, `cause the link have to be encrypted for ranging
    }
    nv_rap_filter_cfg_t nv_filter_cfg = {0};
    bool status = nvrecord_raps_filter_cfg_get(peer_addr.addr, &nv_filter_cfg);
    if (!status)
    {
        return;
    }
    (*pp_filter_cfg) = (rap_filter_cfg_t *)CS_MALLOC(sizeof(rap_filter_cfg_t));
    memcpy((*pp_filter_cfg), (rap_filter_cfg_t *)(&nv_filter_cfg), sizeof(rap_filter_cfg_t));
}

static void lera_raps_store_filter_cfg_handle(uint16_t connhdl, rap_filter_cfg_t *p_filter_cfg)
{
    uint8_t zero_addr[BLE_ADDR_SIZE] = {0};
    ble_bdaddr_t peer_addr = cs_get_peer_addr_by_connhdl(connhdl);
    if (!memcmp(peer_addr.addr, zero_addr, BLE_ADDR_SIZE))
    {
        // log error
        // the peer address should not be zero for RAP, `cause the link have to be encrypted for ranging
    }
    nvrecord_raps_filter_cfg_set(peer_addr.addr, (nv_rap_filter_cfg_t *)p_filter_cfg);
}

static void lera_raps_exception_handler(raps_exception_t exception, raps_exception_param_t param)
{
    switch (exception)
    {
        case RAPS_EXCEPTION_OUT_OF_MEMORY:
        case RAPS_EXCEPTION_W4_ACK_OD_RAD_TIMEOUT:
            break;
        default:
            break;
    }
}
#endif  /* BLE_RAP_SERVER_SUPPORT */

#if (BLE_RAP_CLIENT_SUPPORT)
typedef enum
{
    LERA_FILTER_CFG_TYPE_COMMON,
    // TODO add more filter cfg type
} lera_rapc_filter_cfg_type_t;

typedef bool (*lera_dist_cal_func_t)(lera_local_fmt_sub_res_t *p_local_fmt_sub_res, lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res, lera_dist_info_t *p_dist_info);

typedef struct
{
    rap_filter_cfg_t     filter_cfg;
    lera_dist_cal_func_t dist_cal_func;
} lera_rapc_filter_cfg_ext_t;

typedef struct
{
    lera_rapc_filter_cfg_type_t type;
    lera_rapc_filter_cfg_ext_t  ext;
} lera_rapc_filter_cfg_ultra_t;

const lera_rapc_filter_cfg_ultra_t g_lera_rapc_filter_cfg_ultra_l[] =
{
    {
        .type = LERA_FILTER_CFG_TYPE_COMMON,
        .ext =
        {
            .filter_cfg.mask =
            {
                [CS_STEP_MODE_0] = RAP_FILTER_CFG_M0_DEFAULT_MASK,
                [CS_STEP_MODE_1] = RAP_FILTER_CFG_M1_DEFAULT_MASK,
                [CS_STEP_MODE_2] = RAP_FILTER_CFG_M2_DEFAULT_MASK,
                [CS_STEP_MODE_3] = RAP_FILTER_CFG_M3_DEFAULT_MASK,
            },
            .dist_cal_func = lera_dist_cal_func_common,
        },
    },
    // TODO add more ultra filter cfg
};

static const lera_rapc_filter_cfg_ultra_t *lera_rapc_get_filter_cfg_ultra_by_type(lera_rapc_filter_cfg_type_t type);

typedef struct
{
    uint16_t ready           : 1;
    // same as the ras ranging counter
    uint16_t ranging_counter : 12;
    uint16_t reserved        : 3;
} lera_rad_ready_info_t;

typedef struct
{
    uint8_t ldrc_tid;   // * w4 Local Rad Recv Cmpl timer
} lera_timer_t;

typedef struct
{
    struct single_link_node_t     node;
    uint16_t                      connhdl;
    /// @brief capacity of the cache queue
    uint8_t                       cache_capacity;
    /// @brief cache queue oflocal ranging data
    struct single_link_head_t     local_rad_q;
    lera_rad_ready_info_t         ready_info;
    lera_rapc_filter_cfg_ultra_t *p_filter_cfg_ultra;
} lera_conn_info_t;

static lera_conn_info_t *lera_get_conn_info_by_connhdl(uint16_t connhdl);
static bool lera_add_new_conn_info(lera_conn_info_t *p_conn_info);

static bool lera_ranging_counter_is_matched(uint16_t local, uint16_t peer);

static int lera_cs_event_handler(cs_event_t event, cs_event_param_t param);
static void lera_cs_connected_handle(uint16_t connhdl);
static void lera_cs_disconnected_handle(uint16_t connhdl);
static void lera_cs_recv_sub_res_handle(cs_recv_sub_res_param_t *p_param);
static lera_local_rad_t *lera_local_rad_q_get_tail(lera_conn_info_t *p_conn_info);
static bool lera_local_rad_q_add_new_rad(lera_conn_info_t *p_conn_info, lera_local_rad_t **pp_local_rad);

static bool lera_local_rad_is_intact(lera_local_rad_t *p_local_rad);
static bool lera_local_rad_set_intact(lera_local_rad_t *p_local_rad, bool intact);

static bool lera_local_rad_q_is_full(lera_conn_info_t *p_conn_info);
static lera_local_rad_t *lera_get_local_rad_to_fill(lera_conn_info_t *p_conn_info);

static void lera_free_all_local_rad(lera_conn_info_t *p_conn_info);
static void lera_free_local_rad(lera_local_rad_t *p_local_rad);
static void lera_clear_local_rad(lera_local_rad_t *p_local_rad);
static void lera_del_local_rad(lera_conn_info_t *p_conn_info, lera_local_rad_t *p_local_rad);
static bool lera_del_oldest_local_rad(lera_conn_info_t *p_conn_info);
static void lera_del_local_rad_by_ranging_counter(uint16_t connhdl, uint16_t ranging_counter);

static rap_filter_cfg_t *lera_rapc_get_filter_cfg(uint16_t connhdl);

static void lera_rapc_event_handler(rapc_event_t event, rapc_event_param_t param);
static void lera_rapc_peer_svc_disc_cmpl_handle(uint16_t connhdl, uint8_t err_code, uint32_t peer_feat);

static void lera_rapc_peer_rad_ready_handle(uint16_t connhdl, uint16_t ranging_counter);
static void lera_rapc_peer_rad_overwirtten_handle(uint16_t connhdl, uint16_t ranging_counter);
static void lera_rapc_recv_rtm_rad_handle(uint16_t connhdl, const ras_ranging_header_t *p_peer_rad_header, const ras_subevent_result_t *p_ras_res, uint16_t len);
static void lera_rapc_recv_odm_rad_handle(uint16_t connhdl, uint8_t *p_intact_rad, uint16_t rad_len);

static void lera_rapc_set_ranging_data_filter(uint16_t connhdl, uint32_t peer_feat);

static lera_local_fmt_sub_res_t *lera_gen_local_fmt_sub_res(uint16_t connhdl, uint8_t config_id, cs_subevent_result_t *p_sub_res, uint16_t length);
static lera_peer_fmt_sub_res_t *lera_gen_peer_fmt_sub_res(uint16_t connhdl, uint8_t config_id, const ras_subevent_result_t *p_sub_res, uint8_t num_antenna_paths);
static void lera_free_local_fmt_sub_res(lera_local_fmt_sub_res_t *p_local_fmt_sub_res);
static void lera_free_peer_fmt_sub_res(lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res);
static bool lera_calculate_distance(uint16_t connhdl, lera_local_fmt_sub_res_t *p_local_fmt_sub_res,
                                    lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res, lera_dist_info_t *p_dist_info);

static void lera_rapc_exception_handler(rapc_exception_t exception, rapc_exception_param_t param);

const rapc_upper_cb_t lera_rapc_callback =
{
    .event_cb = lera_rapc_event_handler,
    .exception_cb = lera_rapc_exception_handler,
};

static bt_status_t lera_register_cs_callback(cs_event_cb_t cb)
{
    return cs_register_callback(CS_EVENT_APP_CALLBACK, cb);
}

typedef void (*lera_rapc_dist_cb_t)(uint16_t connhdl, lera_dist_info_t *p_dist_info);
void lera_rapc_register_distance_callback(lera_rapc_dist_cb_t cb);
#endif  /* BLE_RAP_CLIENT_SUPPORT */

typedef struct
{
    bool                      is_initialized;
#if (BLE_RAP_CLIENT_SUPPORT)
    uint8_t                   link_capacity;
    struct single_link_head_t conn_info_l;
    lera_dist_cal_func_t      dist_cal_func;    // * default distance calculator
    lera_rapc_dist_cb_t       rapc_dist_cb;     // * distance result will be reported to this callback
#endif
} lera_mgr_t;

// TODO this can exist by default
lera_mgr_t g_lera_mgr;

static lera_mgr_t *lera_get_global_mgr()
{
    return &g_lera_mgr;
}

void lera_init(void)
{
    lera_mgr_t *p_lera_mgr = lera_get_global_mgr();

    if (p_lera_mgr->is_initialized)
    {
        return;
    }

    memset(p_lera_mgr, 0, sizeof(lera_mgr_t));

    p_lera_mgr->is_initialized = true;

    rap_init();
#if (BLE_RAP_CLIENT_SUPPORT)
    p_lera_mgr->link_capacity = BLE_CONNECTION_MAX;
    INIT_SINGLE_LINK_HEAD(&p_lera_mgr->conn_info_l);
    lera_register_cs_callback(lera_cs_event_handler);
    rap_register_client_callback(&lera_rapc_callback);
    p_lera_mgr->dist_cal_func = lera_dist_cal_func_common;
    p_lera_mgr->rapc_dist_cb = NULL;
#endif
#if (BLE_RAP_SERVER_SUPPORT)
    rap_register_server_callback(&lera_raps_callback);
#endif
    LERA_LOG_I("%s", __func__);
}

void lera_deinit(void)
{
    lera_mgr_t *p_lera_mgr = lera_get_global_mgr();
    p_lera_mgr->is_initialized = false;

#if BLE_RAP_CLIENT_SUPPORT
    struct single_link_node_t *p_curr = NULL;
    lera_conn_info_t *p_conn_info = NULL;

    while (!colist_single_link_is_list_empty(&p_lera_mgr->conn_info_l))
    {
        p_curr = colist_single_link_pop_head(&p_lera_mgr->conn_info_l);
        p_conn_info = colist_structure(p_curr, lera_conn_info_t, node);
        lera_free_all_local_rad(p_conn_info);
        CS_FREE(p_conn_info);
    }
#endif  /* BLE_RAP_CLIENT_SUPPORT */
    rap_deinit();
    LERA_LOG_I("%s", __func__);
}

#if (BLE_RAP_CLIENT_SUPPORT)
static void lera_free_all_local_rad(lera_conn_info_t *p_conn_info)
{
    if (p_conn_info == NULL)
    {
        LERA_LOG_E("no conn info");
        return;
    }

    struct single_link_node_t *p_curr = NULL;
    lera_local_rad_t *p_local_rad = NULL;

    while (!colist_single_link_is_list_empty(&p_conn_info->local_rad_q))
    {
        p_curr = colist_single_link_pop_head(&p_conn_info->local_rad_q);
        p_local_rad = colist_structure(p_curr, lera_local_rad_t, node);
        lera_free_local_rad(p_local_rad);
    }
}

static lera_conn_info_t *lera_get_conn_info_by_connhdl(uint16_t connhdl)
{
    lera_mgr_t *p_lera_mgr = lera_get_global_mgr();

    if (p_lera_mgr == NULL)
    {
        return NULL;
    }

    struct single_link_node_t *p_curr = NULL;
    lera_conn_info_t *p_conn_info = NULL;

    colist_single_link_iterate(p_curr, &p_lera_mgr->conn_info_l)
    {
        p_conn_info = colist_structure(p_curr, lera_conn_info_t, node);
        if (p_conn_info->connhdl == connhdl)
        {
            return p_conn_info;
        }
    }

    return NULL;
}

static bool lera_add_new_conn_info(lera_conn_info_t *p_conn_info)
{
    lera_mgr_t *p_lera_mgr = lera_get_global_mgr();

    ASSERT(p_lera_mgr != NULL, "%s: no lera mgr", __func__);

    if (colist_single_link_is_node_on_list(&p_lera_mgr->conn_info_l, &p_conn_info->node))
    {
        LERA_LOG_W("%s: lera conn info alintact exists", __func__);
        return false;
    }

    colist_single_link_push_tail(&p_conn_info->node, &p_lera_mgr->conn_info_l);

    return true;
}

static bool lera_del_conn_info(lera_conn_info_t *p_conn_info)
{
    lera_mgr_t *p_lera_mgr = lera_get_global_mgr();

    ASSERT(p_lera_mgr != NULL, "%s: no lera mgr", __func__);

    colist_single_link_delete_entry(&p_lera_mgr->conn_info_l, &p_conn_info->node);
    lera_free_all_local_rad(p_conn_info);
    CS_FREE(p_conn_info);

    return true;
}

static int lera_cs_event_handler(cs_event_t event, cs_event_param_t param)
{
    LERA_LOG_I("%s: event=%d", __func__, event - BT_EVENT_CS_EVENT_START);
    switch (event)
    {
        case CS_EVENT_CONN_CONNECTED:
        {
            cs_event_connected_param_t *item = param.connected;
            uint16_t connhdl = item->connhdl;
            // * alloc the lera conn info
            lera_cs_connected_handle(connhdl);
            rapc_discover_peer_ranging_service(item->connhdl);
            // * here can choose to set parameters and start procedure to range
        }
        break;
        case CS_EVENT_CONN_DISCONNECTED:
        {
            cs_event_disconnected_param_t *item = param.disconnected;
            // * free the lera conn info
            lera_cs_disconnected_handle(item->connhdl);
        }
        break;
        case CS_EVENT_COMMAND_STATUS:
        case CS_EVENT_COMMAND_CMPL:
        {
            // * If error happen, error code will be reported here, error handle can be done
        }
        break;
        case CS_EVENT_RECV_SUBEVENT_RESULT:
        {
            // * here the local subevent results are received, it need to be cached by the ranging app,
            // *    and can be used with peer ranging data obtained by the ranging profile to calculte the distance
            lera_cs_recv_sub_res_handle(param.recv_sub_res);
        }
        break;
        default:
            break;
    }

    return true;
}

static void lera_cs_connected_handle(uint16_t connhdl)
{
    lera_conn_info_t *p_conn_info = (lera_conn_info_t *)CS_MALLOC(sizeof(lera_conn_info_t));

    if (p_conn_info == NULL)
    {
        LERA_LOG_I("%s: lera conn info alloc failed", __func__);
        return;
    }

    p_conn_info->connhdl = connhdl;
    p_conn_info->cache_capacity = LERA_RAD_CACHE_CAPACITY;
    INIT_SINGLE_LINK_HEAD(&p_conn_info->local_rad_q);
    p_conn_info->p_filter_cfg_ultra = NULL;

    lera_add_new_conn_info(p_conn_info);

    LERA_LOG_I("%s: lera conn %x04x connected", __func__, connhdl);
}

static void lera_cs_disconnected_handle(uint16_t connhdl)
{
    lera_conn_info_t *p_conn_info = lera_get_conn_info_by_connhdl(connhdl);

    if (p_conn_info == NULL)
    {
        LERA_LOG_E("%s: lera no conn info", __func__);
        return;
    }

    lera_del_conn_info(p_conn_info);

    LERA_LOG_I("%s: lera conn 0x%04x disconnected", __func__, connhdl);
}

static void lera_out_of_memory_handle(uint16_t connhdl)
{
    LERA_LOG_E("%s: connhdl=0x%04x", __func__, connhdl);
    // TODO
}

static void lera_free_local_sub_res(lera_local_sub_res_t *p_local_sub_res)
{
    CS_SAFE_FREE(p_local_sub_res->p_sub_res);
    CS_SAFE_FREE(p_local_sub_res);
}

static void lera_cs_recv_sub_res_handle(cs_recv_sub_res_param_t *p_param)
{
    uint16_t connhdl = p_param->connhdl;
    uint16_t length = p_param->length;
    cs_subevent_result_t *p_sub_res = p_param->p_sub_res;
    lera_conn_info_t *p_conn_info = NULL;
    lera_local_rad_t *p_local_rad = NULL;
    lera_local_sub_res_t *p_local_sub_res = NULL;
    rap_filter_cfg_t *p_filter_cfg = NULL;
    cs_subevent_result_t *p_fd_res = NULL;
    uint16_t fd_len = 0;

    if (p_sub_res == NULL || length == 0)
    {
        LERA_LOG_E("p_sub_res=%p, length=%d", p_sub_res, length);
        return;
    }

    p_conn_info = lera_get_conn_info_by_connhdl(connhdl);
    if (p_conn_info == NULL)
    {
        LERA_LOG_E("%s: lera no conn info", __func__);
        return;
    }

    p_local_sub_res = (lera_local_sub_res_t *)CS_MALLOC(sizeof(lera_local_sub_res_t));
    if (p_local_sub_res == NULL)
    {
        lera_out_of_memory_handle(connhdl);
        return;
    }
    p_local_sub_res->p_sub_res = NULL;

    p_local_rad = lera_get_local_rad_to_fill(p_conn_info);
    if (p_local_rad == NULL)
    {
        LERA_LOG_E("try improving cache capacity");
        goto failed;
    }

    if (colist_single_link_is_list_empty(&p_local_rad->sub_res_q))
    {
        p_local_rad->rad_header.config_id = p_param->config_id;
        p_local_rad->rad_header.ranging_counter = p_sub_res->sub_header.proc_counter;
        LERA_LOG_I("gen local ranging header");
    }
    else if (p_local_rad->rad_header.ranging_counter != p_sub_res->sub_header.proc_counter)
    {
        // deal with exception
        LERA_LOG_E("conn(%d), rad(%d), proc(%d)", connhdl,
                p_local_rad->rad_header.ranging_counter, p_sub_res->sub_header.proc_counter);
        goto failed;
    }

    p_filter_cfg = lera_rapc_get_filter_cfg(connhdl);
    if (p_filter_cfg != NULL)
    {
        rap_exec_local_rad_filter(p_param, p_filter_cfg, &p_fd_res, &fd_len);
    }
    else
    {
        p_fd_res = (cs_subevent_result_t *)CS_MALLOC(length);
        if (p_fd_res == NULL)
        {
            lera_out_of_memory_handle(connhdl);
            goto failed;
        }
        memcpy(p_fd_res, p_sub_res, length);
        fd_len = length;
    }

    p_local_sub_res->p_sub_res = p_fd_res;
    p_local_sub_res->length = fd_len;

    if (p_sub_res->sub_header.proc_done_status == CS_PROC_DONE_ALL)
    {
        lera_local_rad_set_intact(p_local_rad, true);
    }
    else if (p_sub_res->sub_header.proc_done_status == CS_PROC_DONE_ABORT
        || p_sub_res->sub_header.subevent_done_status == CS_SUBEVENT_DONE_ABORT)
    {
        LERA_LOG_I("%s: abort, reason=0x%02x", __func__, p_sub_res->sub_header.abort_reason);
        lera_del_local_rad_by_ranging_counter(connhdl, p_local_rad->rad_header.ranging_counter);
        goto failed;
    }

    colist_single_link_push_tail(&p_local_sub_res->node, &p_local_rad->sub_res_q);

    LERA_LOG_I("p_local_sub_res=%p, len=%d, fd_len=%d, ranging_counter=%d",
        p_local_sub_res, length, fd_len, p_sub_res->sub_header.proc_counter);

    return;

failed:
    lera_free_local_sub_res(p_local_sub_res);
}

static lera_local_rad_t *lera_local_rad_q_get_tail(lera_conn_info_t *p_conn_info)
{
    if (p_conn_info == NULL)
    {
        return NULL;
    }

    if (colist_single_link_is_list_empty(&p_conn_info->local_rad_q))
    {
        return NULL;
    }

    return colist_structure(p_conn_info->local_rad_q.tail, lera_local_rad_t, node);
}

static bool lera_local_rad_is_intact(lera_local_rad_t *p_local_rad)
{
    if (p_local_rad == NULL)
    {
        return true;
    }

    return p_local_rad->intact;
}

static bool lera_local_rad_set_intact(lera_local_rad_t *p_local_rad, bool intact)
{
    if (p_local_rad == NULL)
    {
        return false;
    }

    LERA_LOG_I("local rad(%d) recv cmpl", p_local_rad->rad_header.ranging_counter);
    p_local_rad->intact = intact;
    return true;
}

static bool lera_local_rad_q_is_full(lera_conn_info_t *p_conn_info)
{
    if (p_conn_info == NULL)
    {
        return true;
    }

    return p_conn_info->local_rad_q.size >= p_conn_info->cache_capacity;
}

static lera_local_rad_t *lera_get_local_rad_to_fill(lera_conn_info_t *p_conn_info)
{
    lera_local_rad_t *p_local_rad = lera_local_rad_q_get_tail(p_conn_info);

    if (!lera_local_rad_is_intact(p_local_rad))
    {
        return p_local_rad;
    }

    if (lera_local_rad_q_is_full(p_conn_info))
    {
        if (!lera_del_oldest_local_rad(p_conn_info))
        {
            // * this should not happen, adjust the configuration
            LERA_LOG_E("cannot cache new data");
            return NULL;
        }
    }

    if (!lera_local_rad_q_add_new_rad(p_conn_info, &p_local_rad))
    {
        LERA_LOG_E("new local rad cannot be added");
        return NULL;
    }

    return p_local_rad;
}

static bool lera_local_rad_q_add_new_rad(lera_conn_info_t *p_conn_info, lera_local_rad_t **pp_local_rad)
{
    lera_local_rad_t *p_local_rad = NULL;

    if (p_conn_info == NULL || pp_local_rad == NULL)
    {
        return false;
    }

    p_local_rad = (lera_local_rad_t *)CS_MALLOC(sizeof(lera_local_rad_t));

    if (p_local_rad == NULL)
    {
        lera_out_of_memory_handle(p_conn_info->connhdl);
        return false;
    }

    *pp_local_rad = p_local_rad;
    colist_single_link_push_tail(&p_local_rad->node, &p_conn_info->local_rad_q);
    p_local_rad->intact = false;
    memset(&p_local_rad->rad_header, 0, sizeof(ras_ranging_header_t));
    INIT_SINGLE_LINK_HEAD(&p_local_rad->sub_res_q);

    LERA_LOG_I("add new rad");

    return true;
}

static lera_local_rad_t *lera_get_local_rad_by_ranging_counter(lera_conn_info_t *p_conn_info, uint16_t ranging_counter)
{
    struct single_link_node_t *p_curr = NULL;
    lera_local_rad_t *p_local_rad = NULL;

    colist_single_link_iterate(p_curr, &p_conn_info->local_rad_q)
    {
        p_local_rad = colist_structure(p_curr, lera_local_rad_t, node);
        if (lera_ranging_counter_is_matched(p_local_rad->rad_header.ranging_counter, ranging_counter))
        {
            return p_local_rad;
        }
    }

    return NULL;
}

static lera_local_rad_t *lera_get_oldest_local_rad(lera_conn_info_t *p_conn_info)
{
    struct single_link_node_t *p_curr = NULL;

    if (p_conn_info == NULL)
    {
        return NULL;
    }

    p_curr = colist_single_link_get_head(&p_conn_info->local_rad_q);

    if (p_curr)
    {
        return colist_structure(p_curr, lera_local_rad_t, node);
    }

    return NULL;
}

static bool lera_del_oldest_local_rad(lera_conn_info_t *p_conn_info)
{
    lera_local_rad_t *p_local_rad = lera_get_oldest_local_rad(p_conn_info);

    if (p_local_rad == NULL)
    {
        LERA_LOG_E("conn(%d), no local rad cannot be deleted", p_conn_info->connhdl);
        return false;
    }

    lera_del_local_rad(p_conn_info, p_local_rad);

    return true;
}

static void lera_clear_local_rad(lera_local_rad_t *p_local_rad)
{
    struct single_link_node_t *p_curr = NULL;
    lera_local_sub_res_t *p_local_sub_res = NULL;

    if (p_local_rad == NULL)
    {
        LERA_LOG_W("wish to clear an unexisted rad buffer");
        return;
    }

    while (!colist_single_link_is_list_empty(&p_local_rad->sub_res_q))
    {
        p_curr = colist_single_link_pop_head(&p_local_rad->sub_res_q);
        p_local_sub_res = colist_structure(p_curr, lera_local_sub_res_t, node);
        lera_free_local_sub_res(p_local_sub_res);
    }
}

static void lera_free_local_rad(lera_local_rad_t *p_local_rad)
{
    lera_clear_local_rad(p_local_rad);
    CS_FREE(p_local_rad);
}

static void lera_del_local_rad(lera_conn_info_t *p_conn_info, lera_local_rad_t *p_local_rad)
{
    ASSERT(p_conn_info != NULL, "%s: [%d] invalid parameter", __func__, __LINE__);
    ASSERT(p_local_rad != NULL, "%s: [%d] invalid parameter", __func__, __LINE__);
    colist_single_link_delete_entry(&p_conn_info->local_rad_q, &p_local_rad->node);
    lera_free_local_rad(p_local_rad);
    LERA_LOG_D("del local ranging data");
}

void lera_rapc_register_distance_callback(lera_rapc_dist_cb_t cb)
{
    lera_mgr_t *p_lera_mgr = lera_get_global_mgr();
    p_lera_mgr->rapc_dist_cb = cb;
    LERA_LOG_I("register rapc_dist_cb:%p", cb);
}

/**
 * @brief get the rap filter cfg from the global config according to cfg type
 *
 * @param type rap filter cfg type
 * \note do not use `g_lera_rapc_filter_cfg_ultra_l` outside directly
 */
static POSSIBLY_UNUSED const lera_rapc_filter_cfg_ultra_t *lera_rapc_get_filter_cfg_ultra_by_type(lera_rapc_filter_cfg_type_t type)
{
    for (int i = 0; i < ARRAY_SIZE(g_lera_rapc_filter_cfg_ultra_l); i++)
    {
        if (type == g_lera_rapc_filter_cfg_ultra_l[i].type)
        {
            return &g_lera_rapc_filter_cfg_ultra_l[i];
        }
    }
    return NULL;
}

static POSSIBLY_UNUSED const lera_rapc_filter_cfg_ultra_t *lera_rapc_get_filter_cfg_ultra_by_cfg(rap_filter_cfg_t *p_cfg)
{
    for (int i = 0; i < ARRAY_SIZE(g_lera_rapc_filter_cfg_ultra_l); i++)
    {
        if (!memcmp(&g_lera_rapc_filter_cfg_ultra_l[i].ext.filter_cfg, p_cfg, sizeof(rap_filter_cfg_t)))
        {
            return &g_lera_rapc_filter_cfg_ultra_l[i];
        }
    }
    return NULL;
}

static rap_filter_cfg_t *lera_rapc_get_filter_cfg(uint16_t connhdl)
{
    return rapc_get_filter_cfg(connhdl);
}

static void lera_rapc_event_handler(rapc_event_t event, rapc_event_param_t param)
{
    LERA_LOG_I("rapc_event=%d", event);

    switch (event)
    {
        case RAPC_EVENT_CONN_OPENED:
        {
            rapc_event_conn_opened_param_t *item = param.opened;
            rapc_config_preset_rad_mode(item->connhdl, RAP_RAD_MODE_ON_DEMAND);
            // rapc_discover_peer_ranging_service(item->connhdl);
        }
        break;
        case RAPC_EVENT_CONN_CLOSED:
        break;
        case RAPC_EVENT_SERVICE_DISCOVERY_CMPL:
        {
            rapc_event_svc_disc_cmpl_param_t *item = param.svc_disc_cmpl;
            lera_rapc_peer_svc_disc_cmpl_handle(item->connhdl, item->err_code, item->peer_feat);
        }
        break;
        case RAPC_EVENT_RECV_REAL_TIME_RANGING_DATA:
        {
            rapc_event_recv_rtm_rad_param_t *item = param.recv_rtm_rad;
            lera_rapc_recv_rtm_rad_handle(item->connhdl, item->p_rad_header, item->p_ras_res, item->len);
        }
        break;
        case RAPC_EVENT_SERVER_ON_DEMAND_RANGING_DATA_READY:
        {
            rapc_event_rad_ready_param_t *item = param.rad_ready;
            lera_rapc_peer_rad_ready_handle(item->connhdl, item->ranging_counter);
        }
        break;
        case RAPC_EVENT_SERVER_ON_DEMAND_RANGING_DATA_OVERWRITTEN:
        {
            rapc_event_rad_overwritten_param_t *item = param.rad_overwritten;
            lera_rapc_peer_rad_overwirtten_handle(item->connhdl, item->ranging_counter);
        }
        break;
        case RAPC_EVENT_RECV_ON_DEMAND_RANGING_DATA:
        {
            rapc_event_recv_odm_rad_param_t *item = param.recv_odm_rad;
            lera_rapc_recv_odm_rad_handle(item->connhdl, item->p_intact_rad, item->rad_len);
        }
        break;
        default:
        break;
    }
}

static void lera_rapc_peer_svc_disc_cmpl_handle(uint16_t connhdl, uint8_t err_code, uint32_t peer_feat)
{
    if (err_code != BT_STS_SUCCESS)
    {
        LERA_LOG_E("%s: connhdl=0x%04x, err=0x%02x, feat=0x%08x", __func__, connhdl, err_code, peer_feat);
        // custom operation
        return;
    }
    // * 1. filter cfg is configured
    // * 2. remote support set filter
    // TODO optional, this should be done at rap layer
    // lera_rapc_set_ranging_data_filter(connhdl, peer_feat);
}

static void lera_rapc_peer_rad_ready_handle(uint16_t connhdl, uint16_t ranging_counter)
{
    lera_conn_info_t *p_conn_info = lera_get_conn_info_by_connhdl(connhdl);
    lera_local_rad_t *p_local_rad = lera_get_local_rad_by_ranging_counter(p_conn_info, ranging_counter);

    if (p_local_rad == NULL)
    {
        LERA_LOG_W("conn(%d): rad(%d) ready, but no local cache", connhdl, ranging_counter);
        return;
    }

    p_conn_info->ready_info.ready = true;
    p_conn_info->ready_info.ranging_counter = ranging_counter;

    rapc_get_on_demand_ranging_data(connhdl, ranging_counter);
}

static bool lera_ranging_counter_is_matched(uint16_t local, uint16_t peer)
{
    return (local % RAS_RANGING_COUNTER_MOD) == (peer % RAS_RANGING_COUNTER_MOD);
}

static void lera_rapc_peer_rad_overwirtten_handle(uint16_t connhdl, uint16_t ranging_counter)
{
    lera_conn_info_t *p_conn_info = lera_get_conn_info_by_connhdl(connhdl);
    lera_local_rad_t *p_local_rad = lera_get_local_rad_by_ranging_counter(p_conn_info, ranging_counter);

    if (p_local_rad == NULL)
    {
        LERA_LOG_W("conn(%d): rad(%d) overwritten, but no local cache", connhdl, ranging_counter);
        return;
    }

    lera_del_local_rad(p_conn_info, p_local_rad);
}

static void lera_report_dist_info(uint16_t connhdl, lera_dist_info_t *p_dist_info)
{
    lera_mgr_t *p_lera_mgr = lera_get_global_mgr();

    ASSERT(p_lera_mgr != NULL, "%s: no lera mgr", __func__);

    if (p_lera_mgr->rapc_dist_cb)
    {
        p_lera_mgr->rapc_dist_cb(connhdl, p_dist_info);
    }
}

static void lera_rapc_recv_rtm_rad_handle(uint16_t connhdl, const ras_ranging_header_t *p_peer_rad_header, const ras_subevent_result_t *p_ras_res, uint16_t len)
{
    lera_conn_info_t *p_conn_info = lera_get_conn_info_by_connhdl(connhdl);
    lera_local_rad_t *p_local_rad = NULL;
    struct single_link_node_t *p_curr = NULL;
    lera_local_sub_res_t *p_local_sub_res = NULL;
    lera_local_fmt_sub_res_t *p_local_fmt_sub_res = NULL;
    lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res = NULL;
    lera_dist_info_t dist_info = {0};

    if (p_conn_info == NULL)
    {
        LERA_LOG_E("no conn info");
        return;
    }

    p_local_rad = lera_get_local_rad_by_ranging_counter(p_conn_info, p_peer_rad_header->ranging_counter);

    if (p_local_rad == NULL)
    {
        LERA_LOG_W("conn(%d), rc(%d), recv peer rad, but no local cache", connhdl, p_peer_rad_header->ranging_counter);
        return;
    }

    if (p_local_rad->rad_header.config_id != p_peer_rad_header->config_id)
    {
        LERA_LOG_E("conn(%d), rad(%d), config_id(%d/%d)", connhdl, p_peer_rad_header->ranging_counter,
            p_local_rad->rad_header.config_id, p_peer_rad_header->config_id);
        // * deal with error
        return;
    }

    p_curr = colist_single_link_pop_head(&p_local_rad->sub_res_q);
    if (p_curr == NULL)
    {
        LERA_LOG_E("local rad has been run out, why unepected extra data is received?");
        return;
    }
    p_local_sub_res = colist_structure(p_curr, lera_local_sub_res_t, node);
    p_local_fmt_sub_res = lera_gen_local_fmt_sub_res(connhdl, p_local_rad->rad_header.config_id,
                                p_local_sub_res->p_sub_res, p_local_sub_res->length);
    p_peer_fmt_sub_res = lera_gen_peer_fmt_sub_res(connhdl, p_peer_rad_header->config_id, p_ras_res,
                                p_local_sub_res->p_sub_res->sub_header.num_antenna_paths);

    lera_calculate_distance(connhdl, p_local_fmt_sub_res, p_peer_fmt_sub_res, &dist_info);
    lera_report_dist_info(connhdl, &dist_info);

    lera_free_peer_fmt_sub_res(p_peer_fmt_sub_res);
    lera_free_local_fmt_sub_res(p_local_fmt_sub_res);
    lera_free_local_sub_res(p_local_sub_res);
}

static void lera_rapc_recv_odm_rad_handle(uint16_t connhdl, uint8_t *p_intact_rad, uint16_t rad_len)
{
    lera_conn_info_t *p_conn_info = lera_get_conn_info_by_connhdl(connhdl);
    ras_ranging_header_t *p_peer_rad_header = NULL;
    lera_local_rad_t *p_local_rad = NULL;
    struct single_link_node_t *p_curr = NULL;
    lera_local_sub_res_t *p_local_sub_res = NULL;

    uint8_t *p_data = p_intact_rad;
    lera_local_fmt_sub_res_t *p_local_fmt_sub_res = NULL;
    lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res = NULL;
    lera_dist_info_t dist_info = {0};

    if (p_conn_info == NULL)
    {
        LERA_LOG_E("no conn info");
        return;
    }

    // * parse the RAS ranging data header
    p_peer_rad_header = (ras_ranging_header_t *)(p_data);
    p_data += sizeof(ras_ranging_header_t);

    p_local_rad = lera_get_local_rad_by_ranging_counter(p_conn_info, p_peer_rad_header->ranging_counter);

    if (p_local_rad == NULL)
    {
        LERA_LOG_W("conn(%d), rc(%d), recv peer rad, but no local cache", connhdl, p_peer_rad_header->ranging_counter);
        return;
    }

    if (p_local_rad->rad_header.config_id != p_peer_rad_header->config_id)
    {
        LERA_LOG_E("conn(%d), rad(%d), config_id(%d/%d)", connhdl, p_peer_rad_header->ranging_counter,
            p_local_rad->rad_header.config_id, p_peer_rad_header->config_id);
        // * deal with error
        return;
    }

    colist_single_link_iterate(p_curr, &p_local_rad->sub_res_q)
    {
        p_local_sub_res = colist_structure(p_curr, lera_local_sub_res_t, node);
        p_local_fmt_sub_res = lera_gen_local_fmt_sub_res(connhdl, p_local_rad->rad_header.config_id,
                                p_local_sub_res->p_sub_res, p_local_sub_res->length);
        p_peer_fmt_sub_res = lera_gen_peer_fmt_sub_res(connhdl, p_peer_rad_header->config_id, (ras_subevent_result_t *)p_data,
                                p_local_sub_res->p_sub_res->sub_header.num_antenna_paths);

        lera_calculate_distance(connhdl, p_local_fmt_sub_res, p_peer_fmt_sub_res, &dist_info);

        lera_report_dist_info(connhdl, &dist_info);

        if (p_peer_fmt_sub_res)
        {
            p_data += p_peer_fmt_sub_res->length;
        }

        lera_free_local_fmt_sub_res(p_local_fmt_sub_res);
        lera_free_peer_fmt_sub_res(p_peer_fmt_sub_res);
    }

    lera_del_local_rad(p_conn_info, p_local_rad);
}

static POSSIBLY_UNUSED void lera_rapc_set_ranging_data_filter(uint16_t connhdl, uint32_t peer_feat)
{
    const lera_rapc_filter_cfg_ultra_t *p_filter_cfg_ultra = lera_rapc_get_filter_cfg_ultra_by_type(LERA_FILTER_CFG_TYPE_COMMON);

    if (p_filter_cfg_ultra == NULL || rapc_peer_supp_set_filter(connhdl))
    {
        return;
    }

    LERA_LOG_D("%s", __func__);
    for (uint8_t mode = CS_STEP_MODE_0; mode <= CS_STEP_MODE_3; mode++)
    {
        rapc_set_ranging_data_filter(connhdl, mode, p_filter_cfg_ultra->ext.filter_cfg.mask[mode]);
    }
}

static uint8_t lera_get_spec_step_data_len(uint16_t connhdl, uint8_t step_mode, cs_step_spec_type_t step_type, uint8_t num_antenna_paths)
{
    rap_filter_cfg_t *p_filter_cfg = lera_rapc_get_filter_cfg(connhdl);
    return rap_get_step_data_len_by_step_type(step_mode, step_type, num_antenna_paths, p_filter_cfg);;
}

static lera_local_fmt_sub_res_t *lera_gen_local_fmt_sub_res(uint16_t connhdl, uint8_t config_id, cs_subevent_result_t *p_sub_res, uint16_t length)
{
    lera_local_fmt_sub_res_t *p_local_fmt_sub_res = (lera_local_fmt_sub_res_t *)CS_MALLOC(sizeof(lera_local_fmt_sub_res_t));
    uint8_t num_step_reported = p_sub_res->sub_header.num_steps_reported;
    uint8_t num_antenna_paths = p_sub_res->sub_header.num_antenna_paths;
    uint8_t *p_data = (uint8_t *)p_sub_res;
    uint16_t offset = sizeof(cs_subevent_result_t);

    if (p_local_fmt_sub_res == NULL)
    {
        LERA_LOG_E("%s: alloc failed", __func__);
        return NULL;
    }

    memset(p_local_fmt_sub_res, 0, sizeof(lera_peer_fmt_sub_res_t));
    INIT_SINGLE_LINK_HEAD(&p_local_fmt_sub_res->fmt_step_l);
    p_local_fmt_sub_res->p_header = &p_sub_res->sub_header;

    LERA_LOG_D("%s: num_step_reported=%d, num_antenna_paths=%d", __func__, p_sub_res->sub_header.num_steps_reported, p_sub_res->sub_header.num_antenna_paths);

    for (int i = 0; i < num_step_reported; i++)
    {
        lera_local_fmt_step_t *p_local_fmt_step = (lera_local_fmt_step_t *)CS_MALLOC(sizeof(lera_local_fmt_step_t));
        cs_step_params_t *p_step_params = (cs_step_params_t *)(p_data + offset);
        uint8_t step_mode = p_step_params->step_mode;
        cs_step_spec_type_t step_type = cs_config_get_local_step_type(connhdl, config_id, step_mode);
        uint8_t step_data_len = lera_get_spec_step_data_len(connhdl, step_mode, step_type, num_antenna_paths);

        if (p_local_fmt_step == NULL)
        {
            LERA_LOG_E("local_fmt_step alloc failed");
            // deal with out of memory
            goto failed;
        }

        if (step_data_len == 0)
        {
            LERA_LOG_E("%s: why step data len is 0 ?", __func__);
            // deal with exception
            CS_FREE(p_local_fmt_step);
            goto failed;
        }

        LERA_LOG_D("common, actual step data len: %d", p_step_params->step_data_len);

        if (step_mode >= CS_STEP_MODE_TYPE_NUM)
        {
            LERA_LOG_E("%s: unexpected mode type %d", __func__, step_mode);
            CS_FREE(p_local_fmt_step);
            goto failed;
        }
        else
        {
            p_local_fmt_sub_res->mode_counter[step_mode] += 1;
        }

        p_local_fmt_step->step_channel = p_step_params->step_channel;
        p_local_fmt_step->fmt_step_data.step_type = step_type;
        p_local_fmt_step->fmt_step_data.step_mode = step_mode;
        p_local_fmt_step->fmt_step_data.p_step_data = p_step_params->step_data;
        offset += (offsetof(cs_step_params_t, step_data) + p_step_params->step_data_len);

        colist_single_link_push_tail(&p_local_fmt_step->node, &p_local_fmt_sub_res->fmt_step_l);
    }

    LERA_LOG_D("%s: offset=%d, length=%d", __func__, offset, length);
    LERA_LOG_I("%s: m0(%d), m1(%d), m2(%d), m3(%d)", __func__,
            p_local_fmt_sub_res->mode_counter[CS_STEP_MODE_0],
            p_local_fmt_sub_res->mode_counter[CS_STEP_MODE_1],
            p_local_fmt_sub_res->mode_counter[CS_STEP_MODE_2],
            p_local_fmt_sub_res->mode_counter[CS_STEP_MODE_3]);

    return p_local_fmt_sub_res;

failed:
    lera_free_local_fmt_sub_res(p_local_fmt_sub_res);
    return NULL;
}

static lera_peer_fmt_sub_res_t *lera_gen_peer_fmt_sub_res(uint16_t connhdl, uint8_t config_id, const ras_subevent_result_t *p_sub_res, uint8_t num_antenna_paths)
{
    lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res = (lera_peer_fmt_sub_res_t *)CS_MALLOC(sizeof(lera_peer_fmt_sub_res_t));
    uint8_t num_steps_reported = p_sub_res->sub_header.num_steps_reported;
    uint8_t *p_data = (uint8_t *)p_sub_res;
    uint16_t offset = offsetof(ras_subevent_result_t, step_params);

    if (p_peer_fmt_sub_res == NULL)
    {
        LERA_LOG_E("%s: alloc failed", __func__);
        return NULL;
    }

    memset(p_peer_fmt_sub_res, 0, sizeof(lera_peer_fmt_sub_res_t));
    INIT_SINGLE_LINK_HEAD(&p_peer_fmt_sub_res->fmt_step_l);
    // * parse the peer RAS subevent result header
    p_peer_fmt_sub_res->p_header = &p_sub_res->sub_header;

    LERA_LOG_D("%s: num_step_reported=%d, num_antenna_paths=%d", __func__, p_sub_res->sub_header.num_steps_reported, num_antenna_paths);

    for (int i = 0; i < num_steps_reported; i++)
    {
        ras_step_params_t *p_sub_params = (ras_step_params_t *)(p_data + offset);
        uint8_t step_mode = p_sub_params->step_mode;
        cs_step_spec_type_t step_type = cs_config_get_remote_step_type(connhdl, config_id, step_mode);
        lera_peer_fmt_step_t *p_peer_fmt_step = (lera_peer_fmt_step_t *)CS_MALLOC(sizeof(lera_peer_fmt_step_t));
        uint8_t step_data_len = lera_get_spec_step_data_len(connhdl, step_mode, step_type, num_antenna_paths);

        if (p_peer_fmt_step == NULL)
        {
            LERA_LOG_E("%s: alloc failed", __func__);
            // log error alloc failed, out of memory
            goto failed;
        }

        if (step_data_len == 0)
        {
            LERA_LOG_E("%s: why step data len is 0 ?", __func__);
            // deal with exception
            goto failed;
        }

        if (step_mode >= CS_STEP_MODE_TYPE_NUM)
        {
            LERA_LOG_E("%s: unexpected mode type %d", __func__, step_mode);
            goto failed;
        }
        else
        {
            p_peer_fmt_sub_res->mode_counter[step_mode] += 1;
        }

        p_peer_fmt_step->fmt_step_data.step_type = step_type;
        p_peer_fmt_step->fmt_step_data.step_mode = step_mode;
        p_peer_fmt_step->fmt_step_data.p_step_data = p_sub_params->step_data;
        offset += (offsetof(ras_step_params_t, step_data) + step_data_len);
        LERA_LOG_D("%s: offset=%d", __func__, offset);

        colist_single_link_push_tail(&p_peer_fmt_step->node, &p_peer_fmt_sub_res->fmt_step_l);
    }

    TRACE(0, "sub_res:");
    DUMP8("%02x ", p_sub_res, offset);
    p_peer_fmt_sub_res->length = offset;

    LERA_LOG_I("%s: m0(%d), m1(%d), m2(%d), m3(%d)", __func__,
            p_peer_fmt_sub_res->mode_counter[CS_STEP_MODE_0],
            p_peer_fmt_sub_res->mode_counter[CS_STEP_MODE_1],
            p_peer_fmt_sub_res->mode_counter[CS_STEP_MODE_2],
            p_peer_fmt_sub_res->mode_counter[CS_STEP_MODE_3]);

    return p_peer_fmt_sub_res;

failed:
    lera_free_peer_fmt_sub_res(p_peer_fmt_sub_res);
    return NULL;
}

static void lera_free_local_fmt_sub_res(lera_local_fmt_sub_res_t *p_local_fmt_sub_res)
{
    struct single_link_node_t *p_curr = NULL;
    lera_local_fmt_step_t *p_local_fmt_step = NULL;

    if (p_local_fmt_sub_res == NULL)
    {
        return;
    }

    while (!colist_single_link_is_list_empty(&p_local_fmt_sub_res->fmt_step_l))
    {
        p_curr = colist_single_link_pop_head(&p_local_fmt_sub_res->fmt_step_l);
        p_local_fmt_step = colist_structure(p_curr, lera_local_fmt_step_t, node);
        CS_FREE(p_local_fmt_step);
    }

    CS_FREE(p_local_fmt_sub_res);
}

static void lera_free_peer_fmt_sub_res(lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res)
{
    struct single_link_node_t *p_curr = NULL;
    lera_peer_fmt_step_t *p_peer_fmt_step = NULL;

    if (p_peer_fmt_sub_res == NULL)
    {
        return;
    }

    while (!colist_single_link_is_list_empty(&p_peer_fmt_sub_res->fmt_step_l))
    {
        p_curr = colist_single_link_pop_head(&p_peer_fmt_sub_res->fmt_step_l);
        p_peer_fmt_step = colist_structure(p_curr, lera_peer_fmt_step_t, node);
        CS_FREE(p_peer_fmt_step);
    }

    CS_FREE(p_peer_fmt_sub_res);
}

/**
 * @brief calculate the distance of one subevent result
 *
 * @param connhdl connection handle
 * @param p_local_fmt_sub_res local formated subevent result
 * @param p_peer_fmt_sub_res peer formated subevent result
 * @param p_dist distance pointer
 * @return true - distance calculate successfully
 * @return false - distance calculate failed
 */
static bool lera_calculate_distance(uint16_t connhdl, lera_local_fmt_sub_res_t *p_local_fmt_sub_res,
                                    lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res, lera_dist_info_t *p_dist_info)
{
    if (p_local_fmt_sub_res == NULL || p_peer_fmt_sub_res == NULL)
    {
        LERA_LOG_E("%s: unexpected, local %p, peer %p", __func__, p_local_fmt_sub_res, p_peer_fmt_sub_res);
        return false;
    }

    if (p_local_fmt_sub_res->fmt_step_l.size != p_peer_fmt_sub_res->fmt_step_l.size)
    {
        // TODO further process can be done, `cause this may be caused by the other subevent result is aborted
        TRACE(0, "%s: unmatched step amount!", __func__);
        return false;
    }

    lera_conn_info_t *p_conn_info = lera_get_conn_info_by_connhdl(connhdl);
    ASSERT(p_conn_info != NULL, "%s: no lera info, connhdl=0x%4x", __func__, connhdl);
    // ASSERT(p_conn_info->p_filter_cfg_ultra != NULL, "%s: no filter cfg ultra, connhdl=0x%4x", __func__, connhdl);

    if (p_conn_info->p_filter_cfg_ultra && p_conn_info->p_filter_cfg_ultra->ext.dist_cal_func)
    {
        return p_conn_info->p_filter_cfg_ultra->ext.dist_cal_func(p_local_fmt_sub_res, p_peer_fmt_sub_res, p_dist_info);
    }
    else
    {
        LERA_LOG_D("%s: common cal func", __func__);
        return lera_dist_cal_func_common(p_local_fmt_sub_res, p_peer_fmt_sub_res, p_dist_info);
    }

    return false;
}

static void lera_rapc_exception_handler(rapc_exception_t exception, rapc_exception_param_t param)
{
    switch (exception)
    {
        case RAPC_EXCEPTION_ATTR_DISC_FAILED:
        case RAPC_EXCEPTION_TIMER_TIMEOUT:
        {
            // ? nothing to do now
        }
        break;
        case RAPC_EXCEPTION_CP_RSP_ERROR:
        case RAPC_EXCEPTION_CONNECTION_LOSS:
        case RAPC_EXCEPTION_RAS_DISCOVERY_IS_DOING:
        case RAPC_EXCEPTION_RAS_INVALID_CCCD_PROP:
        case RAPC_EXCEPTION_OUT_OF_MEMORY:
            break;
        case RAPC_EXCEPTION_CANNOT_RETRIEVE_LOST_SEGS:
        {
            rapc_exception_cannot_rtrv_lost_segs_param_t *item = param.cannot_rtrv_lost_segs;
            lera_del_local_rad_by_ranging_counter(item->connhdl, item->ranging_counter);
        }
        break;
        default:
            break;
    }
}

static void lera_del_local_rad_by_ranging_counter(uint16_t connhdl, uint16_t ranging_counter)
{
    lera_conn_info_t *p_conn_info = lera_get_conn_info_by_connhdl(connhdl);
    lera_local_rad_t *p_local_rad = lera_get_local_rad_by_ranging_counter(p_conn_info, ranging_counter);

    if (p_local_rad == NULL)
    {
        LERA_LOG_E("conn(%d) no rad(%d)", connhdl, ranging_counter);
        return;
    }

    lera_del_local_rad(p_conn_info, p_local_rad);
}
#endif  /* BLE_RAP_CLIENT_SUPPORT */

#endif  /* BLE_RAP_CLIENT_SUPPORT || BLE_RAP_SERVER_SUPPORT */
