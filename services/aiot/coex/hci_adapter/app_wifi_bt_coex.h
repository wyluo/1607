/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifndef __APP_WIFI_BT_COEX_H__
#define __APP_WIFI_BT_COEX_H__


#ifdef __cplusplus
extern "C" {
#endif

void wifi_bt_coex_hci_send_bt_stat(uint32_t bt_stat);
int wifi_bt_coex_hci_set_bt_durtion(uint32_t bt_dur);
void wifi_bt_coex_hci_init(void);
void wifi_bt_coex_hci_deinit(void);

#ifdef __cplusplus
}
#endif

#endif