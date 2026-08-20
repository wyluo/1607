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

#ifndef __SSVT_STREAM_H__
#define __SSVT_STREAM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_aud.h"
#include "ssvt_lib.h"

/* Stream configuration for ssvt lib */
#define SSVT_SAMP_RATE    (AUD_SAMPRATE_16000)
#define SSVT_SAMP_BITS    (AUD_BITS_16)
#define SSVT_SAMP_SIZE    (2)
#define SSVT_CHAN_NUM     (AUD_CHANNEL_NUM_1)
#define SSVT_CHAN_MAP     (AUD_CHANNEL_MAP_CH0)
#define SSVT_FRM_NUM      (20)
#define SSVT_BUFF_SIZE    ((SSVT_SAMP_RATE/1000)*SSVT_SAMP_SIZE*SSVT_CHAN_NUM*SSVT_FRM_NUM)

enum SSVT_STREAM_HDLR_ID_T {
    SSVT_STREAM_HDLR_LIB, //for ssvt lib
    SSVT_STREAM_HDLR_APP, //for external APPs
    SSVT_STREAM_HDLR_QTY,
};

typedef uint32_t (*af_stream_handler_t)(uint8_t *buf, uint32_t len);

int ssvt_stream_init(bool init, ssvt_key_word_handler_t handler);
int ssvt_stream_start(uint8_t *buf, uint32_t len);
int ssvt_stream_stop(void);
int ssvt_stream_register_handler(enum SSVT_STREAM_HDLR_ID_T id, af_stream_handler_t handler);
int ssvt_stream_unregister_handler(enum SSVT_STREAM_HDLR_ID_T id);
int ssvt_stream_listen(bool enable);

#ifdef __cplusplus
}
#endif

#endif

