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

#ifndef __EAUDIO_BUFFER_H__
#define __EAUDIO_BUFFER_H__

#include "eaudio_defines.h"
#include "cqueue.h"

#if defined(__cplusplus)
extern "C" {
#endif

typedef struct eaudio_buffer {
    void *lock;
    void *signal_read;
    void *signal_write;
    int read_wait_len;
    int write_wait_len;
    unsigned char *buff;
    unsigned int buff_len;
    CQueue queue;
} eaudio_buffer_t;

int eaudio_buffer_init(eaudio_buffer_t *buf);
int eaudio_buffer_deinit(eaudio_buffer_t *buf);
int eaudio_buffer_length(eaudio_buffer_t *buf);
int eaudio_buffer_space(eaudio_buffer_t *buf);
int eaudio_buffer_read(eaudio_buffer_t *buf, unsigned char *buff, unsigned int buff_len, unsigned int timeout_ms);
int eaudio_buffer_write(eaudio_buffer_t *buf, unsigned char *buff, unsigned int buff_len, unsigned int timeout_ms);
int eaudio_buffer_get_read_ptr(eaudio_buffer_t *buf, unsigned char **ptr, unsigned int *nowrap_len, unsigned int *total_len);
int eaudio_buffer_get_read_info(eaudio_buffer_t *buf, unsigned char **base_ptr, unsigned int *length, unsigned int *offset);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_BUFFER_H__ */