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
#ifndef __COEX_BT_DEF_H__
#define __COEX_BT_DEF_H__

#ifdef __cplusplus
extern "C" {
#endif
#define COEX_BT_STATUS_SHUTDOWN         (0)
#define COEX_BT_STATUS_DISCONNECTED     (1)
#define COEX_BT_STATUS_CONNECTING       (2)
#define COEX_BT_STATUS_CONNECTED_SNIFF  (3)
#define COEX_BT_STATUS_CONNECTED        (4)
#define COEX_BT_STATUS_MAX              (5)
// BIT[2:0]
#define BT_REQUEST_STATUS_SHIFT          0
#define BT_REQUEST_STATUS_MASK           (0x7 << BT_REQUEST_STATUS_SHIFT)
#define BT_REQUEST_STATUS(n)             BITFIELD_VAL(BT_REQUEST_STATUS, n)
#define BT_REQUEST_STATUS_VALUE(n)       (((n) & BT_REQUEST_STATUS_MASK) >> BT_REQUEST_STATUS_SHIFT)


#define COEX_BT_BOTHSCAN_DISABLE        (0)
#define COEX_BT_BOTHSCAN_ENABLE         (1)
#define COEX_BT_PSCAN_ENABLE            (2)
#define COEX_BT_ISCAN_ENABLE            (3)
#define COEX_BT_SCAN_MAX                (4)
// BIT[5:3]
#define BT_REQUEST_SCAN_SHIFT            3
#define BT_REQUEST_SCAN_MASK             (0x7 << BT_REQUEST_SCAN_SHIFT)
#define BT_REQUEST_SCAN(n)               BITFIELD_VAL(BT_REQUEST_SCAN, n)
#define BT_REQUEST_SCAN_VALUE(n)         (((n) & BT_REQUEST_SCAN_MASK) >> BT_REQUEST_SCAN_SHIFT)

#define COEX_BT_AUDIO_NONE              (0)
#define COEX_BT_AUDIO_A2DP              (1)
#define COEX_BT_AUDIO_SCO               (2)
#define COEX_BT_AUDIO_MAX               (3)
// BIT[8:6]
#define BT_REQUEST_AUDIO_SHIFT           6
#define BT_REQUEST_AUDIO_MASK            (0x7 << BT_REQUEST_AUDIO_SHIFT)
#define BT_REQUEST_AUDIO(n)              BITFIELD_VAL(BT_REQUEST_AUDIO, n)
#define BT_REQUEST_AUDIO_VALUE(n)        (((n) & BT_REQUEST_AUDIO_MASK) >> BT_REQUEST_AUDIO_SHIFT)

#define COEX_BT_INQ_STOP                (0)
#define COEX_BT_INQ_START               (1)
#define COEX_BT_INQ_MAX                 (2)
// BIT[10:9]
#define BT_REQUEST_INQ_SHIFT             9
#define BT_REQUEST_INQ_MASK              (0x3 << BT_REQUEST_INQ_SHIFT)
#define BT_REQUEST_INQ(n)                BITFIELD_VAL(BT_REQUEST_INQ, n)
#define BT_REQUEST_INQ_VALUE(n)          (((n) & BT_REQUEST_INQ_MASK) >> BT_REQUEST_INQ_SHIFT)


#define COEX_LE_SCAN_STOP               (0)
#define COEX_LE_SCAN_START              (1)
#define COEX_LE_SCAN_MAX                (2)
// BIT[12:11]
#define BT_REQUEST_LE_SCAN_SHIFT         11
#define BT_REQUEST_LE_SCAN_MASK          (0x3 << BT_REQUEST_LE_SCAN_SHIFT)
#define BT_REQUEST_LE_SCAN(n)            BITFIELD_VAL(BT_REQUEST_LE_SCAN, n)
#define BT_REQUEST_LE_SCAN_VALUE(n)      (((n) & BT_REQUEST_LE_SCAN_MASK) >> BT_REQUEST_LE_SCAN_SHIFT)


#define COEX_LE_ADV_STOP               (0)
#define COEX_LE_ADV_START              (1)
#define COEX_LE_ADV_MAX                (2)
// BIT[15:13]
#define BT_REQUEST_LE_ADV_SHIFT         13
#define BT_REQUEST_LE_ADV_MASK          (0x7 << BT_REQUEST_LE_ADV_SHIFT)
#define BT_REQUEST_LE_ADV(n)            BITFIELD_VAL(BT_REQUEST_LE_ADV, n)
#define BT_REQUEST_LE_ADV_VALUE(n)      (((n) & BT_REQUEST_LE_ADV_MASK) >> BT_REQUEST_LE_ADV_SHIFT)


#define COEX_LE_DISCONNECTED           (0)
#define COEX_LE_CONNECTED              (1)
#define COEX_LE_MAX                    (2)
// BIT[17:16]
#define BT_REQUEST_LE_STATUS_SHIFT      16
#define BT_REQUEST_LE_STATUS_MASK       (0x3 << BT_REQUEST_LE_STATUS_SHIFT)
#define BT_REQUEST_LE_STATUS(n)         BITFIELD_VAL(BT_REQUEST_LE_STATUS, n)
#define BT_REQUEST_LE_STATUS_VALUE(n)   (((n) & BT_REQUEST_LE_STATUS_MASK) >> BT_REQUEST_LE_STATUS_SHIFT)


#define COEX_CONN_EVT                   (0)
#define COEX_SCAN_EVT                   (1)
#define COEX_AUDIO_EVT                  (2)
#define COEX_INQ_EVT                    (3)
#define COEX_LE_SCAN_EVT                (4)
#define COEX_LE_ADV_EVT                 (5)
#define COEX_LE_CONN_EVT                (6)
// BIT[31:28]
#define BT_REQUEST_EVENT_TYPE_SHIFT     28
#define BT_REQUEST_EVENT_TYPE_MASK      (0xF << BT_REQUEST_EVENT_TYPE_SHIFT)
#define BT_REQUEST_EVENT_TYPE(n)        BITFIELD_VAL(BT_REQUEST_EVENT_TYPE, n)
#define BT_REQUEST_EVENT_TYPE_VALUE(n)  (((n) & BT_REQUEST_EVENT_TYPE_MASK) >> BT_REQUEST_EVENT_TYPE_SHIFT)

#ifdef __cplusplus
}
#endif
#endif /*__COEX_BT_DEF_H__*/