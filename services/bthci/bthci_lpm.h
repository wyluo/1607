/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __BTHCI_LPM_H__
#define __BTHCI_LPM_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BT_ENTER_SLEEP_SIGNAL = 0,
    BT_ALLOW_SLEEP_SIGNAL,
    HOST_WAKEUP_BT_SIGNAL,
    BT_WAKEUP_HOST_SIGNAL,

    BT_LPM_STAT_QTY,
} BT_LPM_STAT_E;

void bthci_lpm_event_notify(BT_LPM_STAT_E event);
void bthci_lpm_tx_handler(void);
void bthci_lpm_rx_handler(void);
void bthci_lpm_init(void);
void bthci_lpm_deinit(void);

#ifdef __cplusplus
}
#endif

#endif