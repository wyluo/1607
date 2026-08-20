/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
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
#include "hci_service.h"

#ifdef BT_COEX_SUPPORT
#ifdef BTHOST_ENABLED
#include "bt_coex_cmd.h"
#include "bt_drv_interface.h"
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
//@MAX_NB_ACTIVE_ACL
#define COEX_MGR_MAX_NB_ACTIVE_ACL                                  (5)
#define COEX_CFG_SET_STREAM_INFO_CMD_OPCODE                         (0xFDFE)

/*---------------------------------------------------------------------------
                           PRIVATE TYPE DEFINITION
---------------------------------------------------------------------------*/
typedef struct
{
    uint8_t total_len;                                          // Total length of the configuration structure (in bytes)
    uint8_t param_len;                                          // Length of the parameter block (in bytes)
    uint8_t param_type;                                         // Type of parameters being configured
    uint16_t con_hdl;                                           // Connection handle for the music stream
    uint8_t superv_thd;                                         // Link supervision time (in ms)
    uint8_t tdd_ms;                                             // Expected Time Division Duplex (in milliseconds)
    uint8_t enable_bf;                                          // Configration field (@BT_COEX_CFG_POLICY_BF_E)
} __attribute__((packed)) bt_coex_mgr_cfg_link_info_t;
_Static_assert(sizeof(bt_coex_mgr_cfg_link_info_t) == 8,
               "Note: bt_coex_mgr_cfg_link_info_t layout changed");

typedef struct
{
    /* Forced mode parameters (higher priority) */
    struct
    {
        uint8_t policy_bf;
        /* TDD parameter for normal mode */
        uint8_t tdd;
        /* Supervision threshold for normal mode */
        uint8_t superv_thd;
    } force_params;

    /* Normal mode parameters (lower priority) */
    struct
    {
        uint8_t policy_bf;
        /* TDD parameter for normal mode */
        uint8_t tdd;
        /* Supervision threshold for normal mode */
        uint8_t superv_thd;
    } normal_params;
} bt_coex_mgr_link_info_t;

/*---------------------------------------------------------------------------
                            INTERNAL VARIABLES
---------------------------------------------------------------------------*/
static bt_coex_mgr_link_info_t bt_coex_link_info[COEX_MGR_MAX_NB_ACTIVE_ACL];

/*
* TODO: If external interfaces for NuttX platform are needed in the future,
* mutex should be used for mutual exclusion
* pthread_mutex_t s_bt_coex_mutex;
*/

/*---------------------------------------------------------------------------
                            INTERNAL PROCEDURES
---------------------------------------------------------------------------*/
static uint8_t bt_coex_mgr_max_link_superv(uint8_t a, uint8_t b)
{
    // If both are 255, return 255
    if (a == COEX_MGR_LINK_SUPERV_INVALID_THD && b == COEX_MGR_LINK_SUPERV_INVALID_THD)
    {
        return COEX_MGR_LINK_SUPERV_INVALID_THD;
    }

    // If one is 255, return the other
    if (a == COEX_MGR_LINK_SUPERV_INVALID_THD)
    {
        return b;
    }

    if (b == COEX_MGR_LINK_SUPERV_INVALID_THD)
    {
        return a;
    }

    // Both are valid, return the maximum
    return (a > b) ? a : b;
}

static uint8_t bt_coex_mgr_max_tdd(uint8_t a, uint8_t b)
{
    bool a_valid = (a != COEX_MGR_INVALID_TDD && a <= COEX_MGR_MAX_TDD);
    bool b_valid = (b != COEX_MGR_INVALID_TDD && b <= COEX_MGR_MAX_TDD);

    // Case 1: Both values are valid - return the larger one
    if (a_valid && b_valid)
    {
        return (a > b) ? a : b;
    }

    // Case 2: Only a is valid
    if (a_valid)
    {
        return a;
    }

    // Case 3: Only b is valid
    if (b_valid)
    {
        return b;
    }

    // Case 4: Both invalid - return the default
    return COEX_MGR_DEFAULT_TDD;
}

static int bt_coex_mgr_sanity_check(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, uint8_t tdd_ms)
{
    /* Sanity check */
    /* Note: ALL operation support is not yet implemented */
    if (((policy & COEX_CFG_ALL_LINK_BIT) != 0) ||
        ((con_hdl == BT_INVALID_CONN_HANDLE) &&
        ((policy & COEX_CFG_ALL_LINK_BIT) == 0)))
    {
        return -1;
    }

    if ((policy & COEX_CFG_ENABLE_BIT) &&
        ((tdd_ms > COEX_MGR_MAX_TDD) ||
        (tdd_ms < COEX_MGR_MIN_TDD) ||
        ((superv_thd_ms != 0) && (superv_thd_ms < COEX_MGR_LINK_SUPERV_MIN_THD))))
    {
        return -2;
    }

    return 0;
}

static void bt_coex_mgr_param_pick(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, bool force, uint8_t tdd_ms, bt_coex_mgr_cfg_link_info_t *p_param)
{
    uint8_t idx = btdrv_conhdl_to_linkid(con_hdl);
    ASSERT(idx < COEX_MGR_MAX_NB_ACTIVE_ACL, "(d%d)%s invalid param", idx, __func__);

    bt_coex_mgr_link_info_t *p_info = &bt_coex_link_info[idx];
    bool is_enabled = (policy & COEX_CFG_ENABLE_BIT);

    /* Update parameters based on policy and force flag */
    if (force)
    {
        p_info->force_params.tdd = is_enabled ? tdd_ms : COEX_MGR_INVALID_TDD;
        p_info->force_params.superv_thd = is_enabled ? superv_thd_ms : COEX_MGR_LINK_SUPERV_INVALID_THD;
        p_info->force_params.policy_bf = policy;
    }
    else
    {
        if (is_enabled)
        {
            p_info->normal_params.tdd = bt_coex_mgr_max_tdd(tdd_ms, p_info->normal_params.tdd);
            p_info->normal_params.superv_thd = bt_coex_mgr_max_link_superv(superv_thd_ms, p_info->normal_params.superv_thd);
        }
        else
        {
            p_info->normal_params.tdd = COEX_MGR_INVALID_TDD;
            p_info->normal_params.superv_thd = COEX_MGR_LINK_SUPERV_INVALID_THD;
        }
        p_info->normal_params.policy_bf = policy;
    }

#ifdef CHIP_BEST1607
    p_param->con_hdl = con_hdl;
#endif /*CHIP_BEST1607*/

    /* Select active parameters based on priority (force takes precedence) */
    if (p_info->force_params.policy_bf & COEX_CFG_ENABLE_BIT)
    {
        p_param->enable_bf = p_info->force_params.policy_bf;
        p_param->tdd_ms = p_info->force_params.tdd;
        p_param->superv_thd = p_info->force_params.superv_thd;
    }
    else if (p_info->normal_params.policy_bf & COEX_CFG_ENABLE_BIT)
    {
        p_param->enable_bf = p_info->normal_params.policy_bf;
        p_param->tdd_ms = p_info->normal_params.tdd;
        p_param->superv_thd = p_info->normal_params.superv_thd;
    }
    else
    {
        p_param->enable_bf = policy;
        p_param->tdd_ms = COEX_MGR_INVALID_TDD;
        p_param->superv_thd = COEX_MGR_LINK_SUPERV_INVALID_THD;
#ifdef CHIP_BEST1607
        p_param->con_hdl = HCI_LINK_INDEX_INVALID;
#endif /*CHIP_BEST1607*/
    }
}

/*---------------------------------------------------------------------------
                            EXTERNAL PROCEDURES
---------------------------------------------------------------------------*/
bool bt_coex_mgr_set_link_info(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, bool force, uint8_t tdd_ms)
{
    struct pp_buff *ppb = NULL;
    bt_coex_mgr_cfg_link_info_t *param = NULL;
    int ret = 0;

    /*
    * TODO: If external interfaces for NuttX platform are needed in the future,
    * mutex should be used for mutual exclusion
    * pthread_mutex_lock(&s_bt_coex_mutex);
    */
    do
    {
        ret = bt_coex_mgr_sanity_check(policy, con_hdl, superv_thd_ms, tdd_ms);
        if (ret != 0)
        {
            ret = -1;
            break;
        }

        // Allocate HCI command
        param = (bt_coex_mgr_cfg_link_info_t *)gap_create_hci_cmd_packet(&ppb,
                                            COEX_CFG_SET_STREAM_INFO_CMD_OPCODE,
                                            sizeof(bt_coex_mgr_cfg_link_info_t), NULL, NULL);

        if (param == NULL)
        {
            ret = -2;
            break;
        }

        /* Safer initialization */
        memset(param, 0, sizeof(bt_coex_mgr_cfg_link_info_t));

        /* Apply settings based on policy */
        bt_coex_mgr_param_pick(policy, con_hdl, superv_thd_ms, force, tdd_ms, param);

        param->total_len = sizeof(*param) - offsetof(bt_coex_mgr_cfg_link_info_t, param_len);
        param->param_len = sizeof(*param) - offsetof(bt_coex_mgr_cfg_link_info_t, param_type);
        param->param_type = COEX_CFG_STREAM_INFO_C;
#ifndef CHIP_BEST1607
        param->con_hdl = con_hdl;
#endif /*CHIP_BEST1607*/
        if (BT_STS_SUCCESS != gap_send_hci_cmd_packet(ppb))
        {
            ret = -3;
            break;
        }
    } while (0);

    /*
    * TODO: If external interfaces for NuttX platform are needed in the future,
    * mutex should be used for mutual exclusion
    * pthread_mutex_unlock(&s_bt_coex_mutex);
    */
    TRACE(1, "%s, ret:%d f:%d p:0x%x hdl:0x%x, tdd:%d, superv:%d", __func__, ret,
        force, policy, con_hdl, tdd_ms, superv_thd_ms);
    return ret == 0;
}

bool bt_coex_mgr_set_music_info(uint16_t con_hdl, uint8_t superv_thd)
{
    uint8_t policy = 0;
    if (superv_thd != COEX_MGR_LINK_SUPERV_INVALID_THD)
    {
        policy = COEX_CFG_ENABLE_BIT;
    }
    return bt_coex_mgr_set_link_info(policy, con_hdl,
        superv_thd, false, COEX_MGR_TDD_A2DP_WM);
}
#endif /*BTHOST_ENABLED*/
#endif /*BT_COEX_SUPPORT*/
