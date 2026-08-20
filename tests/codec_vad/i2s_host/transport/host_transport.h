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
#ifndef __HOST_TRANSPORT_H__
#define __HOST_TRANSPORT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "host_trans_spi.h"
#include "host_trans_i2c.h"

enum HOST_TRANSPORT_T {
    HOST_TRANSPORT_I2C,
    HOST_TRANSPORT_SPI,

    HOST_TRANSPORT_QTY,
};

enum HOST_TRANSPORT_USER_T {
    HOST_TRANSPORT_USER_0,
    HOST_TRANSPORT_USER_1,
    HOST_TRANSPORT_USER_2,

    HOST_TRANSPORT_USER_QTY,
};

typedef struct {
    int (*write32)(uint32_t addr, uint32_t val);
    int (*read32)(uint32_t addr, uint32_t *val);
    int (*write8)(uint8_t addr, uint8_t val);
    int (*read8)(uint8_t addr, uint8_t *val);
    int (*write32_array)(uint32_t addr, const uint32_t *buf, uint32_t word_size);
    int (*read32_array)(uint32_t addr, uint32_t *buf, uint32_t size);
    void (*set_speed)(uint32_t speed_hz);
    void (*set_chip_addr)(uint8_t chip_addr);
} host_trans_ops_t;

int host_transport_open(enum HOST_TRANSPORT_T transport, enum HOST_TRANSPORT_USER_T user);

int host_transport_close(enum HOST_TRANSPORT_T transport, enum HOST_TRANSPORT_USER_T user);

bool host_transport_is_opened(enum HOST_TRANSPORT_T transport);

host_trans_ops_t *host_transport_get(enum HOST_TRANSPORT_T transport);

#ifdef __cplusplus
}
#endif

#endif
