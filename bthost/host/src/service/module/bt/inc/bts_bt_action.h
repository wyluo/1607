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
#ifndef __BTS_BT_ACTION_H__
#define __BTS_BT_ACTION_H__

#include "bluetooth_bt_api.h"

#ifdef __cplusplus
extern "C" {
#endif
struct bts_bt_action_header{
    uint8_t action;
    bt_bdaddr_t remote;
    uint32_t param;
    uint32_t param2;
} __attribute__((packed));

#define BTS_BT_ACTION_PLAY            0x01
#define BTS_BT_ACTION_PAUSE           0x02
#define BTS_BT_ACTION_FORWARD         0x03
#define BTS_BT_ACTION_BACKWARD        0x04
#define BTS_BT_ACTION_AVRCP_VOLUP     0x05
#define BTS_BT_ACTION_AVRCP_VOLDN     0x06
#define BTS_BT_ACTION_HFSCO_CREATE    0x07
#define BTS_BT_ACTION_HFSCO_DISC      0x08
#define BTS_BT_ACTION_REDIAL          0x09
#define BTS_BT_ACTION_ANSWER          0x0a
#define BTS_BT_ACTION_HANGUP          0x0b
#define BTS_BT_ACTION_LOCAL_VOLUP     0x0c
#define BTS_BT_ACTION_LOCAL_VOLDN     0x0d
#define BTS_BT_ACTION_SWITCH_A2DP     0x0e
#define BTS_BT_ACTION_AVRCP_ABS_VOL   0x0f
#define BTS_BT_ACTION_SWITCH_SCO      0x10
#define BTS_BT_ACTION_TELL_MASTER_CONN_PROFILE      0x11
#define BTS_BT_ACTION_TELL_MASTER_DISC_PROFILE      0x12
#define BTS_BT_ACTION_HID_SEND_CAPTURE              0x13
#define BTS_BT_ACTION_SEND_TOTA_DATA                0x14
#define BTS_BT_ACTION_TELL_MASTER_DISC_RFCOMM       0x15
#define BTS_BT_ACTION_HOLD_ACTIVE_CALL              0x16
#define BTS_BT_ACTION_3WAY_HUNGUP_INCOMING          0x17
#define BTS_BT_ACTION_RELEASE_ACTIVE_ACCEPT_ANOTHER 0x18
#define BTS_BT_ACTION_HOLD_SWITCH                   0x19
#define BTS_BT_ACTION_RELEASE_HOLD_CALL             0x1A
#define BTS_BT_ACTION_OPEN_VOICE_ASSISTANT          0x1B
#define BTS_BT_ACTION_CLOSE_VOICE_ASSISTANT         0x1C
#define BTS_BT_ACTION_HID_SENSOR_REPORT             0x1D
#define BTS_BT_ACTION_AVRCP_FAST_FORWARD_START      0x1E
#define BTS_BT_ACTION_AVRCP_FAST_FORWARD_STOP       0x1F
#define BTS_BT_ACTION_AVRCP_REWIND_START            0x20
#define BTS_BT_ACTION_AVRCP_REWIND_STOP             0x21
#define BTS_BT_ACTION_TOGGLE_A2DP_CIS               0x22
#define BTS_BT_ACTION_AVRCP_TG_ABS_SET              0x23

void bts_bt_action_start(uint8_t device_id, uint8_t action, uint32_t param, uint32_t param2);
void bts_bt_action_perform(uint8_t *p_buff, uint16_t length);
void bts_bt_action_sync_volume_info(uint8_t device_id);
#ifdef __cplusplus
}
#endif
#endif
