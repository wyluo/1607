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
#ifndef __BTHCI_H__
#define __BTHCI_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "bthci_usb_io.h"
#include "usb_wifi_conn.h"

#define BWIFI_BT_STATUS_SHUTDOWN         (0)
#define BWIFI_BT_STATUS_DISCONNECTED     (1)
#define BWIFI_BT_STATUS_CONNECTING       (2)
#define BWIFI_BT_STATUS_CONNECTED_SNIFF  (3)
#define BWIFI_BT_STATUS_CONNECTED        (4)
// BIT[2:0]
#define BT_REQUEST_STATUS_SHIFT          0
#define BT_REQUEST_STATUS_MASK           (0x7 << BT_REQUEST_STATUS_SHIFT)
#define BT_REQUEST_STATUS(n)             BITFIELD_VAL(BT_REQUEST_STATUS, n)

#define BWIFI_BT_BOTHSCAN_DISABLE        (0)
#define BWIFI_BT_BOTHSCAN_ENABLE         (1)
#define BWIFI_BT_PSCAN_ENABLE            (2)
#define BWIFI_BT_ISCAN_ENABLE            (3)
// BIT[5:3]
#define BT_REQUEST_SCAN_SHIFT            3
#define BT_REQUEST_SCAN_MASK             (0x7 << BT_REQUEST_SCAN_SHIFT)
#define BT_REQUEST_SCAN(n)               BITFIELD_VAL(BT_REQUEST_SCAN, n)

#define BWIFI_BT_AUDIO_NONE              (0)
#define BWIFI_BT_AUDIO_A2DP              (1)
#define BWIFI_BT_AUDIO_SCO               (2)
// BIT[8:6]
#define BT_REQUEST_AUDIO_SHIFT           6
#define BT_REQUEST_AUDIO_MASK            (0x7 << BT_REQUEST_AUDIO_SHIFT)
#define BT_REQUEST_AUDIO(n)              BITFIELD_VAL(BT_REQUEST_AUDIO, n)

#define BWIFI_BT_INQ_STOP                (0)
#define BWIFI_BT_INQ_START               (1)
// BIT[10:9]
#define BT_REQUEST_INQ_SHIFT             9
#define BT_REQUEST_INQ_MASK              (0x3 << BT_REQUEST_INQ_SHIFT)
#define BT_REQUEST_INQ(n)                BITFIELD_VAL(BT_REQUEST_INQ, n)

#define BWIFI_LE_SCAN_STOP               (0)
#define BWIFI_LE_SCAN_START              (1)
// BIT[12:11]
#define BT_REQUEST_LE_SCAN_SHIFT         11
#define BT_REQUEST_LE_SCAN_MASK          (0x3 << BT_REQUEST_LE_SCAN_SHIFT)
#define BT_REQUEST_LE_SCAN(n)            BITFIELD_VAL(BT_REQUEST_LE_SCAN, n)

#define BWIFI_LE_ADV_STOP               (0)
#define BWIFI_LE_ADV_START              (1)
// BIT[15:13]
#define BT_REQUEST_LE_ADV_SHIFT         13
#define BT_REQUEST_LE_ADV_MASK          (0x7 << BT_REQUEST_LE_ADV_SHIFT)
#define BT_REQUEST_LE_ADV(n)            BITFIELD_VAL(BT_REQUEST_LE_ADV, n)

#define BWIFI_LE_DISCONNECTED           (0)
#define BWIFI_LE_CONNECTED              (1)
// BIT[17:16]
#define BT_REQUEST_LE_STATUS_SHIFT      16
#define BT_REQUEST_LE_STATUS_MASK       (0x3 << BT_REQUEST_LE_STATUS_SHIFT)
#define BT_REQUEST_LE_STATUS(n)         BITFIELD_VAL(BT_REQUEST_LE_STATUS, n)

#define BWIFI_CONN_EVT                   (0)
#define BWIFI_SCAN_EVT                   (1)
#define BWIFI_AUDIO_EVT                  (2)
#define BWIFI_INQ_EVT                    (3)
#define BWIFI_LE_SCAN_EVT                (4)
#define BWIFI_LE_ADV_EVT                 (5)
#define BWIFI_LE_CONN_EVT                (6)
// BIT[31:28]
#define BT_REQUEST_EVENT_TYPE_SHIFT     28
#define BT_REQUEST_EVENT_TYPE_MASK      (0xF << BT_REQUEST_EVENT_TYPE_SHIFT)
#define BT_REQUEST_EVENT_TYPE(n)        BITFIELD_VAL(BT_REQUEST_EVENT_TYPE, n)

typedef uint32_t APP_WIFI_BT_TS_E;

void hci_open(void);

void hci_close(void);

void coex_bt_state_notify(uint32_t cmd_type);

void hci_bt_state_set(APP_WIFI_BT_TS_E new_state);

APP_WIFI_BT_TS_E hci_bt_state_get();

bool bthci_is_enabled(void);

void hci_bt_set_bad_channel_classification(uint32_t freq_start, uint32_t freq_end);

#ifdef __cplusplus
}
#endif
#endif /*__BTHCI_H__*/