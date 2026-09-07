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
 * @brief ULL Transport device-side command dispatch module - header.
 *
 * The device (data transport chip) does NOT expose a public API. All commands
 * arrive via the UART bridge as wire-format packets defined in app_ull_trans.h.
 * The dispatch handler is registered at compile time via the
 * UART_BRIDGE_TASK_COMMAND_TO_ADD macro and decodes each incoming message into
 * the appropriate transport API call (ull_bis_open/close, ull_acl_open/close,
 * ull_cis_open/close). No explicit init/deinit is required from board code.
 *
 ****************************************************************************/
#ifndef APP_ULL_TRANS_DEVICE_H_
#define APP_ULL_TRANS_DEVICE_H_

#ifdef ULL_TRANSPORT_DEVICE

#include "app_ull_trans.h"

#endif /* ULL_TRANSPORT_DEVICE */

#endif /* APP_ULL_TRANS_DEVICE_H_ */
