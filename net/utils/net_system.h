/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef _NET_SYSTEM_H_
#define _NET_SYSTEM_H_

#include "hal_sysfreq.h"
#include "hal_sleep.h"

/* NET used WAKELOCK USERs
 */
#define HAL_BUS_WAKE_LOCK_USER_CONN      HAL_BUS_WAKE_LOCK_USER_NET
#define HAL_BUS_WAKE_LOCK_USER_BTHCI     HAL_BUS_WAKE_LOCK_USER_12


enum {
    NET_BUS_LOCK_USER_WFRP_DAT_TX = 0,
    NET_BUS_LOCK_USER_WFRP_DAT_RX,
    NET_BUS_LOCK_USER_WFRP_EVT_RX,
    NET_BUS_LOCK_USER_QTY
};

/* NET used SYSFREQ USERs
 */
enum NET_SYSFREQ_USER_T {
    NET_SYSFREQ_USER_APP_0 = 0x1A3C0000,
    NET_SYSFREQ_USER_TEST_MODE,
    NET_SYSFREQ_USER_CONN,
    NET_SYSFREQ_USER_WIFI_IPC,
    NET_SYSFREQ_USER_WIFI_MAC,
    NET_SYSFREQ_USER_WIFI_INIT,
    NET_SYSFREQ_USER_WIFI_STA,
    NET_SYSFREQ_USER_WIFI_SAP,
    NET_SYSFREQ_USER_WIFI_P2P,
    NET_SYSFREQ_USER_NET,

    NET_SYSFREQ_USER_MAX
};

int net_sysfreq_req(enum NET_SYSFREQ_USER_T user, enum HAL_CMU_FREQ_T freq);

uint32_t net_sysfreq_get(void);

int net_bus_wake_lock(uint32_t user);

int net_bus_wake_unlock(uint32_t user);

#endif /* _NET_SYSTEM_H_ */
