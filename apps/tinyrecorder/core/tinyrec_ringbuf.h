
/*****************************************************************************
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
 *****************************************************************************/
#ifndef __TINYREC_RINGBUF_H__
#define __TINYREC_RINGBUF_H__

#include "cmsis_os.h"

#ifdef __cplusplus
extern "C" {
#endif

struct TINYREC_RINGBUF_T {
    uint8_t *buffer;
    uint32_t size;
    uint32_t read_pos;
    uint32_t write_pos;
    uint32_t used;
    osMutexId_t lock;
};

int tinyrec_ringbuf_init(struct TINYREC_RINGBUF_T *rb, uint32_t size);
int tinyrec_ringbuf_deinit(struct TINYREC_RINGBUF_T *rb);

int tinyrec_ringbuf_write(struct TINYREC_RINGBUF_T *rb, const uint8_t *data, uint32_t len);
int tinyrec_ringbuf_fill_zero(struct TINYREC_RINGBUF_T *rb, uint32_t len);
int tinyrec_ringbuf_read(struct TINYREC_RINGBUF_T *rb, uint8_t *data, uint32_t len);

uint32_t tinyrec_ringbuf_data_len(struct TINYREC_RINGBUF_T *rb);
uint32_t tinyrec_ringbuf_free_len(struct TINYREC_RINGBUF_T *rb);

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_RINGBUF_H__ */
