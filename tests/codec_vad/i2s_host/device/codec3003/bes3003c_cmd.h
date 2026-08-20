/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __BES3003C_CMD_H__
#define __BES3003C_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

#define CMD_REG_ADDR (0x20000200)
#define TRG_REG_ADDR (0x40000078)
#define TRG_CMD_MASK (1)

enum HC_CMD_ID {
    HC_CMD_SLEEP_ALLOW     = 0x51,
    HC_CMD_WAKEUP          = 0x52,
    HC_CMD_CPU_GO          = 0x53,
    HC_CMD_START_PLAY      = 0x54,   //start to play music
    HC_CMD_STOP_PLAY       = 0x55,   //stop playing music
    HC_CMD_MUTE_PLAY       = 0x56,   //mute volume of playback stream
    HC_CMD_UNMUTE_PLAY     = 0x57,   //unmute volume of playback stream
    HC_CMD_SET_PLAY_VOLUME = 0x58,   //set volume of playback stream
    HC_CMD_ANC_ON          = 0x59,
    HC_CMD_ANC_OFF         = 0x60,
    HC_CMD_ANC_CTRL        = 0x61,
    HC_CMD_VAD_ON          = 0x62,    //enable vad functions
    HC_CMD_VAD_OFF         = 0x63,    //disable vad functions
    HC_CMD_VAD_CTRL        = 0x64,    //ctrl vad functions
    HC_CMD_SELF_TEST1      = 0x65,    //enable to BES chip self-test mode
    HC_CMD_SELF_TEST2      = 0x66,    //chip self-test mode
    HC_CMD_PLAY_CTRL       = 0x67,
    HC_CMD_CHIP_CTRL       = 0x68,
    HC_CMD_ACK             = 0x69,
    HC_CMD_START_CALL      = 0x6A,   //host start to phone calling
    HC_CMD_STOP_CALL       = 0x6B,   //host stop phone calling
    HC_CMD_MUTE_CALL       = 0x6C,   //
    HC_CMD_UNMUTE_CALL     = 0x6D,   //
    HC_CMD_SET_CALL_VOLUME = 0x6E,
    HC_CMD_CALL_CTRL       = 0x6F,
    HC_CMD_ANC_ADPT_ON     = 0x70,   // anc self-adaptive on
    HC_CMD_ANC_ADPT_OFF    = 0x71,   //
    HC_CMD_QUERY_STATUS    = 0x72,   //
    HC_CMD_START_REC       = 0x73,
    HC_CMD_STOP_REC        = 0x74,   //
    HC_CMD_MUTE_REC        = 0x75,   //
    HC_CMD_UNMUTE_REC      = 0x76,   //
    HC_CMD_SET_REC_VOLUME  = 0x77,   //
    HC_CMD_REC_CTRL        = 0x78,
    HC_CMD_ACC_ST_ON       = 0x79,
    HC_CMD_ACC_ON          = 0x7A,
    HC_CMD_ACC_OFF         = 0x7B,
    HC_CMD_EQ_CTRL         = 0x7C,   // eq control
    HC_CMD_MISC_CTRL       = 0x7D,   // misc control
    HC_CMD_ACC_BW_TST_ON   = 0x7E,   //acc bandwidth test
    HC_CMD_ACC_VB_TST_ON   = 0x7F,   //acc vibration test
    HC_CMD_DC_CALIB        = 0x80,
    HC_CMD_START_NB_CALL   = 0x81,
    HC_CMD_SETUP_CALIB_DATA= 0x82,
    HC_CMD_NOTIFY_ALGO_VOL = 0x83,
    HC_CMD_ACC_DEVICE_DRV  = 0x84,
    HC_CMD_SET_EQ_STYLE    = 0x85,
    HC_CMD_SYNC_ANC        = 0x86,

    HC_CMD_PLAY_NOTIFY     = 0x8D,
    HC_CMD_PLAY_SYS_SOUND  = 0x8E,
    HC_CMD_TUNE_PLL        = 0x8F,

    HC_CMD_SLEEP_ALLOW_I2C = 0xB1,   // wakeup cpu by I2C cmd
    HC_CMD_SLEEP_ALLOW_I2C_HS = 0xB2,   // wakeup cpu by HS-I2C cmd

};

enum CMD_ACK_TYPE {
    CMD_ACK_T0,  //ACK0 for basic cmd
    CMD_ACK_T1,  //ACK1 for acc st test
    CMD_ACK_T2,  //ACK2 for chip self test
    CMD_ACK_T3,  //ACK3 for ACC dump mode
    CMD_ACK_T4,  //ACK4 for ACC bandwidth test
    CMD_ACK_T5,  //ACK5 for ACC vibration test
    CMD_ACK_T6,  //ACK6 for VAD ctrl
    CMD_ACK_T7,  //ACK7
    CMD_ACK_T8,  //ACK8 for ACC device driver
    CMD_ACK_T9,  //ACK9 for calib data setup
    CMD_ACK_T10, //ACK10 for calib 10hz gain
    CMD_ACK_T11, //ACK11 for dc calib

    CMD_ACK_NONE,
    CMD_ACK_QTY,
};

struct hc_cmd_opt {
    char ch;
    const char *str;
};

struct hc_cmd_desc {
    const char *name;
    const char *group;
    uint8_t id;
    uint8_t flag;
    uint32_t scmd;
    enum CMD_ACK_TYPE type;
};

#define CTRL_MSG_MAX_PARAM_NUM 32
#define ACK_MSG_MAX_PARAM_NUM 32

typedef struct {
    uint32_t cmd;
    uint32_t raw_cmd;
    uint32_t param[CTRL_MSG_MAX_PARAM_NUM];
    uint32_t pnum;
} ctrl_msg_t;

typedef struct {
    uint32_t owner;
    uint32_t ack;
    uint32_t param[ACK_MSG_MAX_PARAM_NUM];
    uint32_t pnum;
} ack_msg_t;

typedef struct {
    ctrl_msg_t ctrl;
    ack_msg_t  ack;
} i2s_device_msg_t;

#ifdef __cplusplus
}
#endif

#endif
