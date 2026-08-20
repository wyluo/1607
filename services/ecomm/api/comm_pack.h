/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#ifndef __COMM_PACK_H__
#define __COMM_PACK_H__

#if defined(__cplusplus)
extern "C" {
#endif

#define __STRUCT_PACK__ __attribute__((packed))

// code
#define COMM_PACK_CODE_TX_TEST       (0x01)
#define COMM_PACK_CODE_SET_BT_STATE  (0x02)
#define COMM_PACK_CODE_SET_BLE_STATE (0x03)
#define COMM_PACK_CODE_START_PLAY    (0x04)
#define COMM_PACK_CODE_STOP_PLAY     (0x05)
#define COMM_PACK_CODE_START_STREAM  (0x06)
#define COMM_PACK_CODE_SEEK_STREAM   (0x07)
#define COMM_PACK_CODE_FETCH_STREAM  (0x08)
#define COMM_PACK_CODE_STREAM_DATA   (0x09)
#define COMM_PACK_CODE_PING_STREAM   (0x0A)

struct comm_pack_head {
    unsigned char code;
} __STRUCT_PACK__;

// test, benchmark
struct comm_pack_tx_test {
    struct comm_pack_head head;
	unsigned char data[128];
} __STRUCT_PACK__;

// bluetooth
struct comm_pack_set_bt_state {
    struct comm_pack_head head;
	unsigned char state;
} __STRUCT_PACK__;

struct comm_pack_set_ble_state {
    struct comm_pack_head head;
	unsigned char state;
} __STRUCT_PACK__;

// player
struct comm_pack_start_play {
    struct comm_pack_head head;
    unsigned int handle;
    char extname[16];
    long filesize;
} __STRUCT_PACK__;

struct comm_pack_stop_play {
    struct comm_pack_head head;
    unsigned int reason;
} __STRUCT_PACK__;

// stream
struct comm_pack_seek_stream {
    struct comm_pack_head head;
    unsigned int handle;
    unsigned int offset;
} __STRUCT_PACK__;

struct comm_pack_ping_stream {
    struct comm_pack_head head;
    unsigned int handle;
} __STRUCT_PACK__;

struct comm_pack_start_stream {
    struct comm_pack_head head;
    unsigned int handle;
} __STRUCT_PACK__;

struct comm_pack_fetch_stream {
    struct comm_pack_head head;
    unsigned int handle;
	unsigned int offset;
	unsigned int size;
} __STRUCT_PACK__;

#if defined(__cplusplus)
}
#endif

#endif /* __COMM_PACK_H__ */
