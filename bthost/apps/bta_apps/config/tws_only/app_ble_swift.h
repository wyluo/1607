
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

#pragma once

#include "cmsis_os2.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef SWIFT_ENABLED

/**
 * @brief  Refresh swift advertising data
 *
 * @return  None
 */
void app_ble_swift_adv_refresh(void);

/**
 * @brief  Enter swift pairing mode
 *
 * @return None
 */
void app_swift_enter_pairing_mode(void);

/**
 * @brief  Exit swift pairing mode
 *
 * @return None
 */
void app_swift_exit_pairing_mode(void);

#endif // SWIFT_ENABLED

#ifdef __cplusplus
}
#endif
