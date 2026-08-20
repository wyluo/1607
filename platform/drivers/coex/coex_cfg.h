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
#ifndef _COEX_CFG_H_
#define _COEX_CFG_H_
/*--------------------------------------------------------------------
                           GENERAL INCLUDES
--------------------------------------------------------------------*/
#if (WIFI_BT_COEX_VER >= 2)
#include CHIP_SPECIFIC_HDR(coex_cfg)
#endif

/*--------------------------------------------------------------------
                               MACROS
--------------------------------------------------------------------*/
typedef enum
{
    COEX_MODULE_BT = 0,                                 // Bluetooth module identifier
    COEX_MODULE_WIFI                                    // WiFi module identifier
} COEX_MODULE_E;

/*--------------------------------------------------------------------
                              FUNCTION DECLARATIONS
--------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif
/**
 * @brief Initialize coexistence configuration
 *
 * @param[module] module The calling module identifier (BT or WiFi)
 *
 * This function:
 * - Provides thread-safe one-time initialization of shared resources
 * - Performs module-specific configuration based on the input parameter
 * - Must be called by both BT and WiFi modules during their startup sequences
 *
 */
#if (WIFI_BT_COEX_VER >= 2)
extern void coex_cfg_init(COEX_MODULE_E module);
#else
static inline void coex_cfg_init(COEX_MODULE_E module) {;}
#endif

/**
 * @brief Deinitialize coexistence
 *
 * @param[module] module The calling module identifier (BT or WiFi)
 *
 */
#if (WIFI_BT_COEX_VER >= 2)
extern void coex_cfg_deinit(COEX_MODULE_E module);
#else
static inline void coex_cfg_deinit(COEX_MODULE_E module) {;}
#endif
#ifdef __cplusplus
}
#endif
#endif // _COEX_CFG_H_
