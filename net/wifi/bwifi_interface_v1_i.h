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

#ifndef __BWIFI_INTERFACE_V1_I_H
#define __BWIFI_INTERFACE_V1_I_H

#include "bwifi_common.h"

/**
 * Change the current status of STA interface
 *
 * @new_status: New status to set
 */
void bwifi_change_status(BWIFI_STATUS_T new_status);

#ifdef __P2P_MODE_SUPPORT__
/**
 * Change the current status of P2P interface
 *
 * @new_status: New status to set
 */
void bwifi_p2p_change_status(BWIFI_P2P_STATUS_T new_status);

/**
 * Handle P2P event
 *
 * @event: P2P event
 *
 * Returns: If true notify userspace of this event
 */
bool bwifi_p2p_event_handle(BWIFI_EVENT_P2P_T *event);

/**
 * Set the working channel of STA interface
 *
 * @chan: Station connected channel
 */
void bwifi_p2p_set_sta_channel(uint8_t chan);

/**
 * Check whether P2P and STA interface can work concurrently.
 * If yes, ensure P2P listen/find is stopped before wifi connect.
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_concurrent_check(void);

#ifdef __WIFI_P2P_RECOVERY__
/*
 * P2P interface recovery
 *     Persistent Group Owner (GO): Restart GO with previous configuration.
 *     Persistent Group Client (GC): Triggers reconnection to previous connected GO.
 *     Negotiated GO/GC: Only performs the P2P open operation (i.e., brings up the P2P interface),
 *                       It requires user to initiate the reconnection process on such case.
 * Returns: 0 on success, negative on failure
 */
int bwifi_p2p_recovery(void);
#endif
#endif  /* __P2P_MODE_SUPPORT__ */

#endif /* __BWIFI_INTERFACE_V1_I_H */
