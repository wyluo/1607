
/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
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

#include <stdint.h>
#include <stdbool.h>

#ifndef __BT_COEX_CMD_H__
#define __BT_COEX_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

/*---------------------------------------------------------------------------
                               MACROS
---------------------------------------------------------------------------*/
#define COEX_MGR_INVALID_CONHDL                                     (0xFF)
#define COEX_MGR_LINK_SUPERV_INVALID_THD                            (0)
#define COEX_MGR_LINK_SUPERV_DEFAULT_THD                            (120)

/*---------------------------------------------------------------------------
                             TYPE DEFINITION
---------------------------------------------------------------------------*/
typedef enum
{
    /* No A2DP working mode configuration for the corresponding link */
    COEX_CFG_NO_A2DP_WM_BIT                 = (1 << 0),
    /* TDD configuration persists across link state changes */
    COEX_CFG_PERSISTENT_TDD_BIT             = (1 << 1),

    /* Reserved bits 2-5 for future extension */
    COEX_CFG_RESERVED_BIT_2                 = (1 << 2),
    COEX_CFG_RESERVED_BIT_3                 = (1 << 3),
    COEX_CFG_RESERVED_BIT_4                 = (1 << 4),
    COEX_CFG_RESERVED_BIT_5                 = (1 << 5),

    /* Apply configuration to all links or a specific link */
    COEX_CFG_ALL_LINK_BIT                   = (1 << 6),
    /* Enable or disable the configuration */
    COEX_CFG_ENABLE_BIT                     = (1 << 7),
} BT_COEX_CFG_POLICY_BF_E;

/*---------------------------------------------------------------------------
                              FUNCTION DECLARATIONS
---------------------------------------------------------------------------*/
/**
 * @brief Set link supervision threshold for currently active A2DP device
 *
 * @param[in] con_hdl Bluetooth ACL connection handle
 * @param[in] superv_thd  Desired link supervision threshold
 *
 * @retval true   Configuration successful
 * @retval false  Configuration failed
 *
 */
#ifdef BTHOST_ENABLED
bool bt_coex_mgr_set_music_info(uint16_t con_hdl, uint8_t superv_thd);
#else
static inline bool bt_coex_mgr_set_music_info(uint16_t con_hdl, uint8_t superv_thd)
{
    (void)con_hdl;
    (void)superv_thd;
    return false;
}
#endif

#ifdef __cplusplus
}
#endif

#endif
