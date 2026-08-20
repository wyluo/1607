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

#ifndef _WIFI_TWS_H_
#define _WIFI_TWS_H_

typedef enum {
    STATUS_IDLE = 0,
    SWITCH_TO_BT,
    BT_PLAY,
    BT_PAUSE,
    SWITCH_TO_WIFI,
    WIFI_PLAY,
    WIFI_PAUSE,
} WIFI_TWS_STATUS_T;

/*
 * wifi tws status monitor init
 * Returns: 0 on success, others on failure
 */
int wifi_tws_status_monitor_init(void);

/*
 * wifi tws status monitor deinit
 * Returns: 0 on success, others on failure
 */
int wifi_tws_status_monitor_deinit(void);

/*
 * wifi tws status set
 * @status: the status to set
 * Returns: 0 on success, others on failure
 */
int wifi_tws_status_set(WIFI_TWS_STATUS_T status);

#endif