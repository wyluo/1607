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

#ifndef __EINDEXFIFO_H__
#define __EINDEXFIFO_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int ep_index_fifo_type_t;

typedef struct ep_index_fifo {
	int size;
	int count;
	int read;
	int write;
	ep_index_fifo_type_t *data;
} ep_index_fifo_t;

int ep_index_fifo_push(ep_index_fifo_t *fifo, ep_index_fifo_type_t data);
int ep_index_fifo_pop(ep_index_fifo_t *fifo, ep_index_fifo_type_t *data);
int ep_index_fifo_init(ep_index_fifo_t *fifo, ep_index_fifo_type_t *fifo_buff, int fifo_buff_size_in_bytes);
int ep_index_fifo_add_tail(ep_index_fifo_t *fifo, ep_index_fifo_type_t data);
int ep_index_fifo_remove_head(ep_index_fifo_t *fifo);
int ep_index_fifo_get_head(ep_index_fifo_t *fifo, ep_index_fifo_type_t *data);
int ep_index_fifo_get_data_by_index(ep_index_fifo_t *fifo, int index, ep_index_fifo_type_t *data);
int ep_index_fifo_next_index(ep_index_fifo_t *fifo, int index);
int ep_index_fifo_reset(ep_index_fifo_t *fifo);
int ep_index_fifo_space_count(ep_index_fifo_t *fifo);
int ep_index_fifo_data_count(ep_index_fifo_t *fifo);

#ifdef __cplusplus
}
#endif


#endif // __EINDEXFIFO_H__
