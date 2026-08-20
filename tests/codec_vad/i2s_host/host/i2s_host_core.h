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
#ifndef __I2S_HOST_CORE_H__
#define __I2S_HOST_CORE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "host_transport.h"
#include "host_cmd.h"
#include "term_device.h"
#include "i2s_audio_stream.h"
#include "i2s_device.h"
#include "mem_device.h"

enum I2S_HOST_CMD_T {
    I2S_HOST_STATUS_NULL = 0,
    I2S_HOST_STATUS_OPEN_CLOSE = 0x01,
    I2S_HOST_STATUS_STREAM_OPEN_CLOSE = 0x02,
    I2S_HOST_STATUS_STREAM_START_STOP = 0x04,
    I2S_HOST_STATUS_STREAM_PAUSE_RESTART = 0x08,
    I2S_HOST_STATUS_MASK = 0x0F,
};

typedef struct {
    enum HOST_TRANSPORT_T trans_type;
    host_trans_ops_t *trans_ops;
    void *device;
    term_device_t *term;
    i2s_aud_stream_ops_t *aud_ops;
} i2s_host_core_t;

#ifdef __cplusplus
}
#endif

#endif /* __I2S_HOST_CORE_H__*/
