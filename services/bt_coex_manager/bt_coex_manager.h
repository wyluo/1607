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
#ifndef _BT_COEX_MANAGER_H_
#define _BT_COEX_MANAGER_H_

#ifdef __cplusplus
extern"C"{
#endif

/*---------------------------------------------------------------------------
                           PRIVATE TYPE DEFINITION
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
} BT_COEX_CFG_POLICY_BF_T;

/*---------------------------------------------------------------------------
                              FUNCTION DECLARATIONS
---------------------------------------------------------------------------*/
/**
 *brief Set TDD and supervision threshold parameters for specified Bluetooth link
 *
 *param[in] policy @BT_COEX_CFG_POLICY_BF_T
 *param[in] con_hdl Bluetooth ACL connection handle
 *param[in] superv_thd_ms Supervision timeout threshold in milliseconds
 *param[in] force Whether to force update the parameters immediately
 *param[in] tdd_ms TDD (Time Division Duplex) parameter in milliseconds
 *
 * @retval true   Configuration successful
 * @retval false  Configuration failed (invalid parameters or HCI command error)
 *
 */
bool bt_coex_mgr_set_link_info(uint8_t policy, uint16_t con_hdl,
    uint8_t superv_thd_ms, bool force, uint8_t tdd_ms);

/**
 * @brief Set jitter buffer for currently active A2DP device
 *
 * @param[in] jitter_buffer  Desired jitter buffer depth in milliseconds
 *
 * @retval true   Configuration successful
 * @retval false  Configuration failed
 *
 */
bool bt_coex_mgr_set_jitter_buffer(uint16_t jitter_buffer);

/**
 * @brief Configure coexistence parameters for voice call
 *
 * @param[in] retx_nb    Maximum number of packet retransmissions
 * @param[in] interval   Antenna switching interval
 * @param[in] duration   Antenna coverage duration per switch
 *
 * @return true  - Configuration successful
 * @return false - Invalid parameters or configuration failed
 *
 */
bool bt_coex_mgr_set_call_info(uint8_t retx_nb, uint8_t interval, uint8_t duration);

/**
 * @brief Initialize Bluetooth Coexistence Manager
 *
 * @details This function registers A2DP events for Bluetooth coexistence management.
 * It handles the initialization of necessary components and event callbacks required
 * for proper coexistence between Bluetooth and other wireless interfaces.
 *
 * @param[in] None
 * @param[out] None
 *
 * @return None
 */
void bt_coex_mgr_init(void);

#ifdef __cplusplus
}
#endif
#endif /* _BT_COEX_MANAGER_H_ */
