/***************************************************************************
 *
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
 ****************************************************************************/
#ifndef __MCPP_FIFO_H__
#define __MCPP_FIFO_H__

#include <stdint.h>
#include "mcpp_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void(*fifo_init)(struct mcpp_fifo *f, unsigned char *buff, unsigned int len);
    unsigned int(*fifo_put)(struct mcpp_fifo *f, unsigned char *buff, unsigned int len);
    unsigned int(*fifo_get)(struct mcpp_fifo *f, unsigned char *buff, unsigned int len);
    unsigned int(*fifo_peek_to_buf)(struct mcpp_fifo *f, unsigned char *buff, unsigned int len);
    unsigned int(*fifo_len)(struct mcpp_fifo *f);
    unsigned int(*fifo_get_free_space)(struct mcpp_fifo *f);
} MCPP_FIFO_HANDLER;

extern const MCPP_FIFO_HANDLER *g_fifo_handler;

uint32_t mcpp_pcm_fifo_delay_calculate(APP_MCPP_STREAM_PCM_INFO_T *pcm_info);
size_t mcpp_fifo_need_buffer_size(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint32_t in_flag);

void mcpp_fifo_init(uint8_t **fifo_heap, uint8_t *buffer, uint32_t buf_size);
void mcpp_fifo_deinit(uint8_t *fifo_heap);

uint8_t *mcpp_fifo_malloc(uint8_t *fifo_heap, struct mcpp_fifo **fifo, uint32_t fifo_len);
void mcpp_fifo_free(uint8_t *fifo_heap, struct mcpp_fifo *fifo, uint8_t *fifo_mem);

#ifdef __cplusplus
}
#endif

#endif
