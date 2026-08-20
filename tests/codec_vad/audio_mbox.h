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
#ifndef __AUDIO_MBOX_H__
#define __AUDIO_MBOX_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include "plat_types.h"

enum MBOX_ID {
    MBOX_ID_I2C,
    MBOX_ID_SPI,

    MBOX_ID_QTY,
};

enum MBOX_CMD_T {
    MBOX_CMD_START_PLAY = 0x30, //host start to play music
    MBOX_CMD_STOP_PLAY,         //host stop playing music
    MBOX_CMD_START_CAPTURE,     //host start to capture stream from BES chip
    MBOX_CMD_STOP_CAPTURE,      //host stop to capture stream from BES chip
    MBOX_CMD_SET_PLAY_VOLUME,   //host set volume of playback stream
    MBOX_CMD_SET_CAP_VOLUME,    //host set volume of capture stream
    MBOX_CMD_MUTE_PLAY,         //host mute volume of playback stream
    MBOX_CMD_MUTE_CAP,          //host mute volume of capture stream
    MBOX_CMD_VAD_ENABLE,        //host enable vad functions
    MBOX_CMD_VAD_DISABLE,       //host disable vad functions
    MBOX_CMD_SELF_TEST,         //host enable to BES chip self-test mode
};

struct mbox_cmd_t {
    uint8_t run:  1;
    uint8_t send: 1;
    uint8_t recv: 1;
    uint8_t rsvd: 5;
};

struct mbox_msg_t {
    uint32_t cmd;
    uint32_t data;
    uint32_t status;
};

struct audio_mbox_t {
    enum MBOX_ID id;
    struct mbox_cmd_t cmd;
    struct mbox_msg_t *msg;
    void (*init)(bool init,
            void (*mbox_recv_cb)(struct mbox_msg_t *msg),
            void (*mbox_send_cb)(struct mbox_msg_t *msg));
    int (*read)(struct mbox_msg_t *m);
    int (*write)(struct mbox_msg_t *m);
    void (*run)(void);
};

struct audio_mbox_t *audio_mbox_get(enum MBOX_ID id);

#ifdef __cplusplus
}
#endif

#endif
