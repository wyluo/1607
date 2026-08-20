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
#ifndef __I2S_DEVICE_H__
#define __I2S_DEVICE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "host_transport.h"

enum I2S_DEVICE_ID_T {
    I2S_DEVICE_ID_0,
    I2S_DEVICE_ID_1,

    I2S_DEVICE_QTY,
};

typedef struct {
    uint32_t open  : 1;
    uint32_t play  : 1;
    uint32_t call  : 1;
    uint32_t record: 1;
    uint32_t anc   : 1;
    uint32_t resvd : 27;
} i2s_device_state_t;

typedef uint32_t (*i2s_send_data_handler_t)(uint8_t *buf, uint32_t len);
typedef uint32_t (*i2s_recv_data_handler_t)(uint8_t *buf, uint32_t len);

enum I2S_ITF_FORMAT_T {
    I2S_ITF_FORMAT_I2S,          //trandition I2S
    I2S_ITF_FORMAT_TDM_LJ_SHORT, //left justified, short frame
    I2S_ITF_FORMAT_TDM_LJ_LONG,  //left justified, long fram
};

typedef struct {
    // I2S interface data formation
    enum I2S_ITF_FORMAT_T i2s_format;
    uint32_t i2s_samp_rate; //16000,48000,
    uint32_t i2s_samp_bits; //16,24,32;

    //send path: host --> device --> speaker
    uint32_t send_samp_bits; //16,24,32;
    uint32_t send_chan_num;  //1,2,3
    uint32_t send_frame_num; //unit=ms
    i2s_send_data_handler_t play_send_data_handler;
    i2s_send_data_handler_t call_send_data_handler;

    //recv path: host <-- device <-- microphone
    uint32_t recv_samp_bits; //16,24,32
    uint32_t recv_chan_num;  //1,2
    uint32_t recv_frame_num; //unit=ms
    i2s_recv_data_handler_t record_recv_data_handler;
    i2s_recv_data_handler_t call_recv_data_handler;
} i2s_device_cfg_t;

typedef struct {
    int (*open)(int mode, i2s_device_cfg_t *cfg);
    int (*close)(void);
    int (*ping)(void);
    int (*play)(bool on);   //host ---> device ---> {speaker}
    int (*call)(bool on);   //host <--> device <--> {speaker/microphone}
    int (*record)(bool on); //host <--- device <--- {microphone}
    int (*config)(bool set, i2s_device_cfg_t *cfg);
    int (*play_volume)(bool set, uint8_t chan, uint8_t volume);
    int (*record_volume)(bool set, uint8_t chan, uint8_t volume);
    int (*anc_ctrl)(uint8_t cmd, void *param);
    int (*ctrl)(uint8_t cmd, void *param);
} i2s_device_ops_t;

typedef struct {
    const char *name;
    enum I2S_DEVICE_ID_T id;
    bool inited;
    i2s_device_state_t state;
    i2s_device_ops_t *ops;
    i2s_device_cfg_t cfg;
    enum HOST_TRANSPORT_T trans_type;
    host_trans_ops_t *trans_ops;
} i2s_device_t;

void i2s_device_init(enum I2S_DEVICE_ID_T, host_trans_ops_t *ops);
i2s_device_t *i2s_device_get(void);
int i2s_device_boot(i2s_device_t *device);

#ifdef __cplusplus
}
#endif

#endif

