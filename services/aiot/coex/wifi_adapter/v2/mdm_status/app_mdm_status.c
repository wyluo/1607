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
#ifdef WIFI_BT_COEX_SUPPORT
#include "app_wifi_bt_coex_service_thread.h"
#include "bwifi_interface.h"
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#endif
#include "hal_trace.h"

void app_mdm_status_notify(int freq, int status)
{
    struct app_mdm_status_cmd coex_cmd = {0};

    coex_cmd.freq = freq;
    coex_cmd.status = status;
    TRACE(0, "app_mdm_status_notify, freq=%d, status=%d\n", freq, status);
    app_wifi_bt_ts_request(APP_MODEM_STATUS_NOTIFY_CMD, (uint8_t *)&coex_cmd, sizeof(struct app_mdm_status_cmd));
}

void app_mdm_status_init(void)
{
}

void app_mdm_status_deinit(void)
{
}
#endif //WIFI_BT_COEX_SUPPORT
