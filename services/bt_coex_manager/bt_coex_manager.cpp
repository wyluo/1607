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
 ****************************************************************************/

/*---------------------------------------------------------------------------
                           GENERAL INCLUDES
---------------------------------------------------------------------------*/
#include <string.h>
#include "cmsis_os.h"
#include "hci_service.h"
#include "bt_drv_interface.h"
#include "app_bt.h"
#include "audio_policy.h"
#include "bts_core_if.h"
#include "a2dp_decoder.h"
#include "bt_coex_manager.h"
#include "bluetooth_bt_api.h"
#if defined(BT_SOURCE)
#include "bt_source.h"
#endif
#include CHIP_SPECIFIC_HDR(coex_cfg)

/*---------------------------------------------------------------------------
                               MACROS
---------------------------------------------------------------------------*/
#define COEX_MGR_MAX_TDD                                            (75)
#define COEX_MGR_MIN_TDD                                            (10)
#define COEX_MGR_DEFAULT_TDD                                        (50)
#define COEX_MGR_TDD_A2DP_WM                                        (60)
#define COEX_MGR_INVALID_TDD                                        (0)
#define COEX_MGR_LINK_SUPERV_MIN_THD                                (100)
#define COEX_MGR_LINK_SUPERV_DEFAULT_THD                            (120)

/*
 * COEX_MGR_SHARED_CTRL_CONFIG: Chip capability flag.
 * 1 - Controller has a shared config slot. Only one link's config is
 *     active at a time. Track which link is active and skip redundant
 *     HCI commands. Disable uses HCI_LINK_INDEX_INVALID as con_hdl.
 *     superv invalid value is 0xFF.
 * 0 - Each link is independent. Enable/disable each link directly.
 *     con_hdl field stores actual connection handle. superv invalid is 0.
 * Add new chips to the condition below as needed.
 */
#if defined(CHIP_BEST1607)
#define COEX_MGR_SHARED_CTRL_CONFIG                                 (1)
#else
#define COEX_MGR_SHARED_CTRL_CONFIG                                 (0)
#endif

#if COEX_MGR_SHARED_CTRL_CONFIG
#define COEX_MGR_LINK_SUPERV_INVALID_THD                            (0xFF)
#else
#define COEX_MGR_LINK_SUPERV_INVALID_THD                            (0)
#endif
/* @MAX_NB_ACTIVE_ACL */
/* Maximum number of active ACL links */
#define COEX_MGR_MAX_NB_ACTIVE_ACL                                  (5)
#define COEX_CFG_SET_STREAM_INFO_CMD_OPCODE                         (0xFDFE)

/*
 * Ensure BT_DEVICE_NUM does not exceed COEX_MGR_MAX_NB_ACTIVE_ACL.
 * btdrv_conhdl_to_linkid() returns values < COEX_MGR_MAX_NB_ACTIVE_ACL,
 * and bt_coex_link_info[] is indexed by link id within that range.
 */
STATIC_ASSERT(BT_DEVICE_NUM <= COEX_MGR_MAX_NB_ACTIVE_ACL,
    "BT_DEVICE_NUM exceeds COEX_MGR_MAX_NB_ACTIVE_ACL");

/*---------------------------------------------------------------------------
                           PRIVATE TYPE DEFINITION
---------------------------------------------------------------------------*/
typedef enum
{
    /* Automatic switching */
    COEX_SCO_SWITCH_AUTO = 0,
    /* The antenna covers the upper half */
    COEX_SCO_SWITCH_UPPER,
    /* The antenna covers the lower half */
    COEX_SCO_SWITCH_LOWER,
} bt_coex_mgr_sco_switch_method_e;

typedef struct
{
    /* Total length of the configuration structure (in bytes) */
    uint8_t total_len;
    /* Length of the parameter block (in bytes) */
    uint8_t param_len;
    /* Type of parameters being configured */
    uint8_t param_type;
    /* Connection handle for the music stream */
    uint16_t con_hdl;
    /* Link supervision time (in ms) */
    uint8_t superv_thd;
    /* Expected Time Division Duplex (in milliseconds) */
    uint8_t tdd_ms;
    /* Configration field (@BT_COEX_CFG_ENABLE_FIELD_E) */
    uint8_t enable_bf;
} __attribute__((packed)) bt_coex_mgr_cfg_link_info_t;

typedef struct
{
    /* Total length of the structure (in bytes) */
    uint8_t total_len;
    /* Length of the parameter block (in bytes) */
    uint8_t param_len;
    /* Type of parameters being configured */
    uint8_t param_type;
    /* Time interval between switches (in Tesco units) */
    uint8_t switch_interval;
    /* Duration of each switch (in Tesco units) */
    uint8_t switch_duration;
    /* Method used for switching */
    uint8_t switch_method;
    /* Number of retransmissions allowed (includes reserved slots and re-Tx slots) */
    uint8_t retx_nb;
} __attribute__((packed)) bt_coex_mgr_cfg_call_info_t;

typedef struct
{
    uint8_t policy_bf;
    uint8_t tdd;
    uint8_t superv_thd;
} bt_coex_mgr_link_params_t;

typedef struct
{
    bool dirty;
    uint16_t con_hdl;
    bt_coex_mgr_link_params_t force_params;
    bt_coex_mgr_link_params_t normal_params;
} bt_coex_mgr_link_info_t;

#if COEX_MGR_SHARED_CTRL_CONFIG
typedef struct
{
    uint8_t idx;
    uint16_t hdl;
    bt_coex_mgr_link_params_t *params;
} bt_coex_mgr_enabled_link_t;
#endif

/* total_len excludes the total_len field itself */
#define COEX_MGR_LINK_INFO_TOTAL_LEN   (sizeof(bt_coex_mgr_cfg_link_info_t) - 1)
/* param_len excludes total_len and param_len fields */
#define COEX_MGR_LINK_INFO_PARAM_LEN   (sizeof(bt_coex_mgr_cfg_link_info_t) - 2)

/* total_len excludes the total_len field itself */
#define COEX_MGR_CALL_INFO_TOTAL_LEN   (sizeof(bt_coex_mgr_cfg_call_info_t) - 1)
/* param_len excludes total_len and param_len fields */
#define COEX_MGR_CALL_INFO_PARAM_LEN   (sizeof(bt_coex_mgr_cfg_call_info_t) - 2)

/*---------------------------------------------------------------------------
                            INTERNAL VARIABLES
---------------------------------------------------------------------------*/
static bt_coex_mgr_link_info_t bt_coex_link_info[COEX_MGR_MAX_NB_ACTIVE_ACL];

#if COEX_MGR_SHARED_CTRL_CONFIG
/*
 * Track which link's config is currently active in controller.
 * Value < COEX_MGR_MAX_NB_ACTIVE_ACL means valid link index,
 * COEX_MGR_MAX_NB_ACTIVE_ACL means no active link in controller.
 */
static uint8_t s_active_ctrl_link_idx = COEX_MGR_MAX_NB_ACTIVE_ACL;
#endif /*COEX_MGR_SHARED_CTRL_CONFIG*/

static const osMutexAttr_t bt_coex_mutex_attr =
{
    "bt_coex",
    osMutexPrioInherit,
    NULL,
    0
};
static osMutexId_t s_bt_coex_mutex = NULL;

/*---------------------------------------------------------------------------
                            INTERNAL PROCEDURES
---------------------------------------------------------------------------*/
/*
 * Return the enabled params channel (force takes precedence over normal).
 * Returns NULL if neither channel is enabled.
 */
static __inline bt_coex_mgr_link_params_t *bt_coex_mgr_pick_active(
    bt_coex_mgr_link_info_t *p_info)
{
    bt_coex_mgr_link_params_t *candidates[] = { &p_info->force_params, &p_info->normal_params };
    for (uint32_t c = 0; c < ARRAY_SIZE(candidates); c++)
    {
        if (candidates[c]->policy_bf & COEX_CFG_ENABLE_BIT)
        {
            return candidates[c];
        }
    }
    return NULL;
}

/*
 * Resolve link supervision threshold between two channels.
 * Multiple streams may request different thresholds on the same link;
 * pick the larger (more tolerant) value to avoid premature disconnects.
 */
static __inline uint8_t bt_coex_mgr_resolve_link_superv(uint8_t a, uint8_t b)
{
    if (a == COEX_MGR_LINK_SUPERV_INVALID_THD && b == COEX_MGR_LINK_SUPERV_INVALID_THD)
    {
        return COEX_MGR_LINK_SUPERV_INVALID_THD;
    }

    if (a == COEX_MGR_LINK_SUPERV_INVALID_THD)
    {
        return b;
    }

    if (b == COEX_MGR_LINK_SUPERV_INVALID_THD)
    {
        return a;
    }

    return (a > b) ? a : b;
}

/*
 * Resolve TDD between two channels. When multiple streams coexist on the
 * same link, pick the larger valid value to grant more bandwidth.
 */
static __inline uint8_t bt_coex_mgr_resolve_tdd(uint8_t a, uint8_t b)
{
    bool a_valid = (a != COEX_MGR_INVALID_TDD && a <= COEX_MGR_MAX_TDD);
    bool b_valid = (b != COEX_MGR_INVALID_TDD && b <= COEX_MGR_MAX_TDD);

    /* Case 1: Both values are valid - return the larger one */
    if (a_valid && b_valid)
    {
        return (a > b) ? a : b;
    }

    /* Case 2: Only a is valid */
    if (a_valid)
    {
        return a;
    }

    /* Case 3: Only b is valid */
    if (b_valid)
    {
        return b;
    }

    /* Case 4: Both invalid - return INVALID */
    return COEX_MGR_INVALID_TDD;
}

static void bt_coex_mgr_sink_audio_event_handler(bt_bdaddr_t* addr,
    enum app_bt_audio_event_t event, uint32_t data)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr((const bt_bdaddr_t *)addr);
    if (!curr_device)
    {
        return;
    }

    switch (event)
    {
        case APP_BT_AUDIO_EVENT_A2DP_STREAM_MOCK_START:
        case APP_BT_AUDIO_EVENT_A2DP_STREAM_START:
        {
            uint8_t policy = COEX_CFG_ENABLE_BIT;
            bt_coex_mgr_set_link_info(policy, curr_device->acl_conn_hdl,
                COEX_MGR_LINK_SUPERV_DEFAULT_THD, false, COEX_MGR_TDD_A2DP_WM);
        } break;
        case APP_BT_AUDIO_EVENT_A2DP_STREAM_CLOSE:
        case APP_BT_AUDIO_EVENT_A2DP_STREAM_SUSPEND:
        {
            bt_coex_mgr_set_link_info(0, curr_device->acl_conn_hdl,
                COEX_MGR_LINK_SUPERV_INVALID_THD, false, COEX_MGR_TDD_A2DP_WM);
        } break;
        default:
        {
        } break;
    }
}

static void bt_coex_mgr_global_event_handler(const btif_event_t *event)
{
    btif_event_type_t etype = btif_me_get_callback_event_type(event);

    switch (etype)
    {
        case BTIF_BTEVENT_LINK_DISCONNECT:
        {
            uint16_t conn_hdl = btif_me_get_callback_event_handle(event);
#ifdef BT_SVC_MODULE_TWS_ENABLED
            uint8_t *p_addr = app_bt_get_addr_byhandle(conn_hdl);
            if (p_addr && (MOBILE_LINK == app_tws_ibrt_get_link_type_by_addr((const bt_bdaddr_t *)p_addr)))
#endif
            {
                bt_coex_mgr_set_link_info(0, conn_hdl,
                    COEX_MGR_LINK_SUPERV_INVALID_THD, false, COEX_MGR_TDD_A2DP_WM);
            }
        } break;
        default:
        {
        } break;
    }
}

#ifdef BT_SOURCE
static void bt_coex_mgr_src_audio_event_handler(bt_bdaddr_t *addr,
    enum app_bt_source_audio_event_t event,  struct app_bt_source_audio_event_param_t *event_param)
{
    struct BT_SOURCE_DEVICE_T *curr_device = app_bt_source_find_device((bt_bdaddr_t *)addr);

    if (!curr_device || !curr_device->base_device)
    {
        return;
    }

    switch (event)
    {
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_STREAM_START:
        {
            uint8_t policy = COEX_CFG_ENABLE_BIT;
            bt_coex_mgr_set_link_info(policy, curr_device->base_device->acl_conn_hdl,
                COEX_MGR_LINK_SUPERV_DEFAULT_THD, false, COEX_MGR_TDD_A2DP_WM);
        } break;
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_STREAM_CLOSE:
        case APP_BT_SOURCE_AUDIO_EVENT_SRC_STREAM_SUSPEND:
        {
            bt_coex_mgr_set_link_info(0, curr_device->base_device->acl_conn_hdl,
                COEX_MGR_LINK_SUPERV_INVALID_THD, false, COEX_MGR_INVALID_TDD);
        } break;
        default:
        {
        } break;
    }
}
#endif /* BT_SOURCE */

static __inline int bt_coex_mgr_sanity_check(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, bool force, uint8_t tdd_ms)
{
    /* sanity check */
    if (((policy & COEX_CFG_ALL_LINK_BIT) == 0) &&
        (con_hdl == BT_INVALID_CONN_HANDLE))
    {
        return -1;
    }

    if (((policy & COEX_CFG_ENABLE_BIT)) &&
        ((tdd_ms > COEX_MGR_MAX_TDD) ||
        (tdd_ms < COEX_MGR_MIN_TDD) ||
        ((superv_thd_ms != 0) && (superv_thd_ms < COEX_MGR_LINK_SUPERV_MIN_THD))))
    {
        return -2;
    }

    return 0;
}

static __inline bool bt_coex_mgr_param_pick(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, bool force, uint8_t tdd_ms)
{
    uint8_t idx = btdrv_conhdl_to_linkid(con_hdl);
    if (idx >= COEX_MGR_MAX_NB_ACTIVE_ACL)
    {
        TRACE(2, "%s invalid link idx:%d hdl:0x%x", __func__, idx, con_hdl);
        return false;
    }

    bt_coex_mgr_link_info_t *p_info = &bt_coex_link_info[idx];
    p_info->con_hdl = con_hdl;
    bool is_enabled = (policy & COEX_CFG_ENABLE_BIT);

    bt_coex_mgr_link_params_t *target = force ? &p_info->force_params : &p_info->normal_params;
    if (is_enabled)
    {
        target->tdd = force ? tdd_ms : bt_coex_mgr_resolve_tdd(tdd_ms, target->tdd);
        target->superv_thd = force ? superv_thd_ms : bt_coex_mgr_resolve_link_superv(superv_thd_ms, target->superv_thd);
    }
    else
    {
        target->tdd = COEX_MGR_INVALID_TDD;
        target->superv_thd = COEX_MGR_LINK_SUPERV_INVALID_THD;
    }
    target->policy_bf = policy;
    p_info->dirty = true;

    return true;
}

static int bt_coex_mgr_send_link_info_cmd(uint16_t con_hdl,
    uint8_t enable_bf, uint8_t tdd_ms, uint8_t superv_thd)
{
    struct pp_buff *ppb = NULL;
    bt_coex_mgr_cfg_link_info_t *param = NULL;

    param = (bt_coex_mgr_cfg_link_info_t *)gap_create_hci_cmd_packet(&ppb,
                                        COEX_CFG_SET_STREAM_INFO_CMD_OPCODE,
                                        sizeof(bt_coex_mgr_cfg_link_info_t), NULL, NULL);

    if (param == NULL)
    {
        return -3;
    }

    memset(param, 0, sizeof(bt_coex_mgr_cfg_link_info_t));
    param->enable_bf = enable_bf;
    param->tdd_ms = tdd_ms;
    param->superv_thd = superv_thd;
    param->total_len = COEX_MGR_LINK_INFO_TOTAL_LEN;
    param->param_len = COEX_MGR_LINK_INFO_PARAM_LEN;
    param->param_type = COEX_CFG_STREAM_INFO_C;
    param->con_hdl = con_hdl;
    gap_send_hci_cmd_packet(ppb);

    return 0;
}

/*
 * Clear stale enable state for links whose connection no longer exists.
 * If a LINK_DISCONNECT event was missed or had a timing gap, stale
 * enable flags could cause dispatch to make wrong decisions.
 */
static void bt_coex_mgr_clear_stale_state(void)
{
    uint32_t active_link_mask = 0;

    for (uint32_t d = 0; d < BT_DEVICE_NUM; d++)
    {
        uint16_t hdl = app_bt_get_handle_by_device_id(d);
        if (hdl == BT_INVALID_CONN_HANDLE)
        {
            continue;
        }
        uint8_t idx = btdrv_conhdl_to_linkid(hdl);
        if (idx < COEX_MGR_MAX_NB_ACTIVE_ACL)
        {
            active_link_mask |= (1UL << idx);
        }
    }

    for (uint32_t li = 0; li < COEX_MGR_MAX_NB_ACTIVE_ACL; li++)
    {
        if (!(active_link_mask & (1UL << li)))
        {
            bool was_enabled = (bt_coex_mgr_pick_active(&bt_coex_link_info[li]) != NULL);
            uint16_t old_hdl = bt_coex_link_info[li].con_hdl;
            bt_coex_link_info[li].con_hdl = was_enabled ? old_hdl : BT_INVALID_CONN_HANDLE;
            bt_coex_link_info[li].force_params.policy_bf = 0;
            bt_coex_link_info[li].force_params.tdd = COEX_MGR_INVALID_TDD;
            bt_coex_link_info[li].force_params.superv_thd = COEX_MGR_LINK_SUPERV_INVALID_THD;
            bt_coex_link_info[li].normal_params.policy_bf = 0;
            bt_coex_link_info[li].normal_params.tdd = COEX_MGR_INVALID_TDD;
            bt_coex_link_info[li].normal_params.superv_thd = COEX_MGR_LINK_SUPERV_INVALID_THD;
            bt_coex_link_info[li].dirty = was_enabled;
#if COEX_MGR_SHARED_CTRL_CONFIG
            if (li == s_active_ctrl_link_idx)
            {
                s_active_ctrl_link_idx = COEX_MGR_MAX_NB_ACTIVE_ACL;
            }
#endif
        }
    }
}

/*
 * Phase 1: Update internal state (bt_coex_link_info[]) based on input
 * parameters. For each valid target link, call param_pick to apply the
 * new policy.
 */
static void bt_coex_mgr_update_state(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, bool force, uint8_t tdd_ms)
{
    uint32_t end_idx = 1;
    if (policy & COEX_CFG_ALL_LINK_BIT)
    {
        end_idx = BT_DEVICE_NUM;
    }

    for (uint32_t i = 0; i < end_idx; ++i)
    {
        uint16_t handle = con_hdl;

        if (policy & COEX_CFG_ALL_LINK_BIT)
        {
            handle = app_bt_get_handle_by_device_id(i);
        }

        if (handle == BT_INVALID_CONN_HANDLE)
        {
            continue;
        }

        bt_coex_mgr_param_pick(policy, handle, superv_thd_ms, force, tdd_ms);
    }
}

#if COEX_MGR_SHARED_CTRL_CONFIG
static bool bt_coex_mgr_find_enabled_link(bt_coex_mgr_enabled_link_t *result)
{
    if (s_active_ctrl_link_idx < COEX_MGR_MAX_NB_ACTIVE_ACL)
    {
        bt_coex_mgr_link_params_t *active = bt_coex_mgr_pick_active(
                            &bt_coex_link_info[s_active_ctrl_link_idx]);
        if (active)
        {
            result->idx = s_active_ctrl_link_idx;
            result->hdl = bt_coex_link_info[s_active_ctrl_link_idx].con_hdl;
            result->params = active;
            return true;
        }
    }

    for (uint32_t li = 0; li < COEX_MGR_MAX_NB_ACTIVE_ACL; li++)
    {
        bt_coex_mgr_link_params_t *active = bt_coex_mgr_pick_active(&bt_coex_link_info[li]);
        if (active)
        {
            result->idx = li;
            result->hdl = bt_coex_link_info[li].con_hdl;
            result->params = active;
            return true;
        }
    }

    return false;
}

/*
 * Shared config dispatch: Controller has one config slot.
 * First-come-first-served: keep the current active link until it closes.
 * - Active link still enabled: keep, no switch
 * - Active link disabled + has other enabled: disable old, enable new
 * - No enabled link + controller has config: send disable
 * - No enabled link + controller idle: do nothing
 */
static int bt_coex_mgr_dispatch_shared(void)
{
    int ret = 0;
    bt_coex_mgr_enabled_link_t target;

    if (bt_coex_mgr_find_enabled_link(&target))
    {
        if (target.idx == s_active_ctrl_link_idx)
        {
            TRACE(1, "%s keep active hdl:0x%x", __func__, target.hdl);
            return 0;
        }

        if (s_active_ctrl_link_idx < COEX_MGR_MAX_NB_ACTIVE_ACL)
        {
            ret = bt_coex_mgr_send_link_info_cmd(HCI_LINK_INDEX_INVALID, 0,
                                COEX_MGR_INVALID_TDD, COEX_MGR_LINK_SUPERV_INVALID_THD);
            if (ret != 0)
            {
                return ret;
            }
            s_active_ctrl_link_idx = COEX_MGR_MAX_NB_ACTIVE_ACL;
        }

        ret = bt_coex_mgr_send_link_info_cmd(target.hdl,
                            target.params->policy_bf, target.params->tdd,
                            target.params->superv_thd);
        if (ret == 0)
        {
            s_active_ctrl_link_idx = target.idx;
        }
    }
    else
    {
        if (s_active_ctrl_link_idx < COEX_MGR_MAX_NB_ACTIVE_ACL)
        {
            ret = bt_coex_mgr_send_link_info_cmd(HCI_LINK_INDEX_INVALID, 0,
                                COEX_MGR_INVALID_TDD, COEX_MGR_LINK_SUPERV_INVALID_THD);
            if (ret == 0)
            {
                s_active_ctrl_link_idx = COEX_MGR_MAX_NB_ACTIVE_ACL;
            }
        }
    }

    return ret;
}
#else
/*
 * Independent config: Each link is independent.
 * Read final state from bt_coex_link_info[] and send CMD for each link
 * whose effective params differ from the last dispatched values.
 */
static int bt_coex_mgr_dispatch_independent(void)
{
    int ret = 0;

    for (uint32_t li = 0; li < COEX_MGR_MAX_NB_ACTIVE_ACL; li++)
    {
        if (!bt_coex_link_info[li].dirty)
        {
            continue;
        }

        uint16_t hdl = bt_coex_link_info[li].con_hdl;
        bt_coex_mgr_link_params_t *active = bt_coex_mgr_pick_active(&bt_coex_link_info[li]);

        if (active)
        {
            ret = bt_coex_mgr_send_link_info_cmd(hdl, active->policy_bf,
                                active->tdd, active->superv_thd);
        }
        else
        {
            ret = bt_coex_mgr_send_link_info_cmd(hdl, 0,
                                COEX_MGR_INVALID_TDD, COEX_MGR_LINK_SUPERV_INVALID_THD);
        }

        bt_coex_link_info[li].dirty = false;

        if (ret != 0)
        {
            break;
        }
    }

    return ret;
}
#endif /*COEX_MGR_SHARED_CTRL_CONFIG*/

/*---------------------------------------------------------------------------
                            EXTERNAL PROCEDURES
---------------------------------------------------------------------------*/
bool bt_coex_mgr_set_link_info(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, bool force, uint8_t tdd_ms)
{
    int ret = 0;

    osMutexAcquire(s_bt_coex_mutex, osWaitForever);

    do
    {
        ret = bt_coex_mgr_sanity_check(policy, con_hdl, superv_thd_ms, force, tdd_ms);
        if (ret != 0)
        {
            break;
        }

        /* Phase 0: Clear stale enable state for disconnected links */
        bt_coex_mgr_clear_stale_state();

        /* Phase 1: Update internal state */
        bt_coex_mgr_update_state(policy, con_hdl, superv_thd_ms, force, tdd_ms);

        /* Phase 2: Dispatch HCI CMDs based on final state */
#if COEX_MGR_SHARED_CTRL_CONFIG
        ret = bt_coex_mgr_dispatch_shared();
#else
        ret = bt_coex_mgr_dispatch_independent();
#endif /*COEX_MGR_SHARED_CTRL_CONFIG*/
    } while(0);

    osMutexRelease(s_bt_coex_mutex);
    TRACE(1, "%s, ret:%d f:%d p:0x%x hdl:0x%x, tdd:%d, superv:%d ca:%p", __func__, ret,
        force, policy, con_hdl, tdd_ms, superv_thd_ms, __builtin_return_address(0));
    return ret == 0;
}

bool bt_coex_mgr_set_jitter_buffer(uint16_t jitter_buffer)
{
    uint8_t cur_id = app_bt_audio_get_curr_playing_a2dp();
    uint16_t con_hdl = app_bt_get_handle_by_device_id(cur_id);

    if ((cur_id == BT_DEVICE_INVALID_ID) || (con_hdl == BT_INVALID_CONN_HANDLE))
    {
        return false;
    }

    uint8_t jitter_buffer_ms = (uint8_t)sbm_convert_jitter_buf_count_to_ms(jitter_buffer);
    if (jitter_buffer_ms != 0 && jitter_buffer_ms < COEX_MGR_LINK_SUPERV_MIN_THD)
    {
        TRACE(1, "%s, jitter_buffer_ms:%d below min:%d", __func__, jitter_buffer_ms, COEX_MGR_LINK_SUPERV_MIN_THD);
        return false;
    }
    uint8_t policy = COEX_CFG_ENABLE_BIT;
    bt_coex_mgr_set_link_info(policy, con_hdl, jitter_buffer_ms, false, COEX_MGR_TDD_A2DP_WM);
    return true;
}

bool bt_coex_mgr_set_call_info(uint8_t retx_nb, uint8_t interval, uint8_t duration)
{
    struct pp_buff *ppb = NULL;
    bt_coex_mgr_cfg_call_info_t *param = NULL;

    osMutexAcquire(s_bt_coex_mutex, osWaitForever);

    param = (bt_coex_mgr_cfg_call_info_t *)gap_create_hci_cmd_packet(&ppb,
                                                COEX_CFG_SET_STREAM_INFO_CMD_OPCODE,
                                                sizeof(bt_coex_mgr_cfg_call_info_t), NULL, NULL);

    if (param == NULL)
    {
        osMutexRelease(s_bt_coex_mutex);
        return false;
    }

    memset(param, 0, sizeof(bt_coex_mgr_cfg_call_info_t));
    param->total_len = COEX_MGR_CALL_INFO_TOTAL_LEN;
    param->param_len = COEX_MGR_CALL_INFO_PARAM_LEN;
    param->param_type = COEX_CFG_CALL_INFO_C;
    param->switch_interval = interval;
    param->switch_duration = duration;
    param->switch_method = COEX_SCO_SWITCH_LOWER;
    param->retx_nb = retx_nb;
    gap_send_hci_cmd_packet(ppb);
    osMutexRelease(s_bt_coex_mutex);

    TRACE(3, "%s, retx:%d interval:%d duration:%d", __func__, retx_nb, interval, duration);
    return true;
}

void bt_coex_mgr_init(void)
{
    TRACE(0, "%s", __func__);
    s_bt_coex_mutex = osMutexNew(&bt_coex_mutex_attr);
    ASSERT(s_bt_coex_mutex, "%s, mutex null", __func__);
    memset(bt_coex_link_info, 0, sizeof(bt_coex_link_info));
#if COEX_MGR_SHARED_CTRL_CONFIG
    s_active_ctrl_link_idx = COEX_MGR_MAX_NB_ACTIVE_ACL;
#endif
    for (uint32_t i = 0; i < COEX_MGR_MAX_NB_ACTIVE_ACL; i++)
    {
        bt_coex_link_info[i].force_params.tdd = COEX_MGR_INVALID_TDD;
        bt_coex_link_info[i].force_params.superv_thd = COEX_MGR_LINK_SUPERV_INVALID_THD;
        bt_coex_link_info[i].normal_params.tdd = COEX_MGR_INVALID_TDD;
        bt_coex_link_info[i].normal_params.superv_thd = COEX_MGR_LINK_SUPERV_INVALID_THD;
    }
#ifndef BLE_ONLY_ENABLED
    app_bt_register_coex_sink_global_event_handle(bt_coex_mgr_global_event_handler);
    app_bt_register_coex_audio_sink_event_handler(bt_coex_mgr_sink_audio_event_handler);
#ifdef BT_SOURCE
    app_bt_source_register_coex_audio_event_handler(bt_coex_mgr_src_audio_event_handler);
#endif /* BT_SOURCE */
#endif /* BLE_ONLY_ENABLED */
}
