/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.02.27         v1.0
 *
 ****************************************************************************/
#ifndef __APP_WIRELESS_IPSCAN_MGR_H__
#define __APP_WIRELESS_IPSCAN_MGR_H__
#include <stdio.h>
#include "stdint.h"
#include "stdbool.h"

#define RADICAL_SAN_INTERVAL_NV_MASTER                  ((BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL/4)-0x24)
#define RADICAL_SAN_INTERVAL_NV_SLAVE                   ((BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL/4)-0x48)

#define SCAN_INTERVAL_IN_SCO_TWS_DISCONNECTED           (BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL)
#define SCAN_WINDOW_IN_SCO_TWS_DISCONNECTED             (BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW)
#define SCAN_INTERVAL_IN_SCO_TWS_CONNECTED              (BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL+0x400)
#define SCAN_WINDOW_IN_SCO_TWS_CONNECTED                (BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW)
#define SCAN_INTERVAL_IN_A2DP_TWS_DISCONNECTED          (BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL)
#define SCAN_WINDOW_IN_A2DP_TWS_DISCONNECTED            (BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW)
#ifdef SASS_ENABLED
#define SCAN_INTERVAL_IN_A2DP_TWS_CONNECTED             (BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL)
#else
#define SCAN_INTERVAL_IN_A2DP_TWS_CONNECTED             (BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL+0x400)
#endif
#define SCAN_WINDOW_IN_A2DP_TWS_CONNECTED               (BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW)

// void scanMgrReset();
// void scanMgrUpdate(scanUpdateEvent event);
// bool scanMgrModeStash();
// void scanMgrModeRecover();
// const char *scanEvt2Str(scanUpdateEvent event);








typedef enum scanUpdateEvent {
    SCAN_EV_ENABLE,
    SCAN_EV_DISABLE,
    SCAN_EV_ENTER_PAIRING,
    SCAN_EV_EXIT_PAIRING,
    SCAN_EV_A2DP_PLAYING,
    SCAN_EV_A2DP_SUSPEND,
    SCAN_EV_SCO_PLAYING,
    SCAN_EV_SCO_SUSPEND,
    SCAN_EV_ENTER_LIMITED_MODE,
    SCAN_EV_EXIT_LIMITED_MODE,

    SCAN_EV_UPDATE,

    SCAN_EV_ERROR,
} scanUpdateEvent;

typedef enum {
    Enter_pairing,
    Exit_pairing,
} pairing_evt_e;

void app_wireless_pairing_ctl_init(void);
void app_wireless_enter_pairing_mode(uint32_t timeout);
void app_wireless_exit_pairing_mode(void);
bool app_wireless_in_pairing_mode(void);

void app_wireless_scan_init();
void app_wireless_update_scan(scanUpdateEvent event);

#endif /* #ifndef __APP_WIRELESS_IPSCAN_MGR_H__ */
