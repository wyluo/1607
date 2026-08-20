/*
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
* Date: 2024-01-19
*/

#ifndef _RPMSG_CMD_H_
#define _RPMSG_CMD_H_

#include <stdint.h>

#define BES_SND_RPMSG_XTLV_VAL_TX 0x0
#define BES_SND_RPMSG_XTLV_VAL_RX 0x1

typedef struct {
    uint32_t rate;
    uint8_t ch;
    uint8_t bits;
} __attribute__((packed)) hw_param_t;

typedef enum {
    TRIGGE_STOP, // 0
    TRIGGE_START,
    TRIGGE_PAUSE_PUSH,
    TRIGGE_PAUSE_RELEASE,
    TRIGGE_SUSPEND,
    TRIGGE_RESUME,
    TRIGGE_DRAIN
} BES_SND_RPMSG_XTLV_VLAUE_TRIGGER;

#define BES_SND_RPMSG_XTLV_TAG_DIR      0x0
#define BES_SND_RPMSG_XTLV_TAG_HW_PARAM 0x1
#define BES_SND_RPMSG_XTLV_TAG_TRIGGER  0x2
#define BES_SND_RPMSG_XTLV_TAG_SET_VOL  0x3

#define BES_SND_RPMSG_CMD_OPEN          0x0
#define BES_SND_RPMSG_CMD_HW_PARAM      0x1
#define BES_SND_RPMSG_CMD_TRIGGER       0x2
#define BES_SND_RPMSG_CMD_CLOSE         0x3
#define BES_SND_RPMSG_CMD_SET_VOL       0x4

int rpmsg_cmd_get_dir(uint8_t *buf, int len);
void *rpmsg_cmd_get_hw_param(uint8_t *buf, int len);
int rpmsg_cmd_get_trigger(uint8_t *buf, int len);
int rpmsg_cmd_get_vol_param(uint8_t *buf, int len);

#endif // _RPMSG_CMD_H_
