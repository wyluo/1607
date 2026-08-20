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
#include <stdio.h>
#include <stdlib.h>
#include "eindexfifo.h"

int ep_index_fifo_init(ep_index_fifo_t *fifo, ep_index_fifo_type_t *fifo_buff, int fifo_buff_size_in_bytes)
{
	fifo->size = fifo_buff_size_in_bytes/sizeof(void *);
	fifo->data = fifo_buff;
	fifo->read = fifo->write = fifo->count = 0;

	return 0;
}

int ep_index_fifo_add_tail(ep_index_fifo_t *fifo, ep_index_fifo_type_t data)
{
    if (fifo->count >= fifo->size)
        return -1;

    *(fifo->data + fifo->write) = data;

    ++fifo->count;
    fifo->write = (fifo->write+1)%fifo->size;

    return 0;
}

int ep_index_fifo_push(ep_index_fifo_t *fifo, ep_index_fifo_type_t data)
{
    return ep_index_fifo_add_tail(fifo, data);
}

int ep_index_fifo_remove_head(ep_index_fifo_t *fifo)
{
    if (fifo->count < 1)
        return -1;

    --fifo->count;
    fifo->read = (fifo->read+1)%fifo->size;

    return 0;
}

int ep_index_fifo_get_head(ep_index_fifo_t *fifo, ep_index_fifo_type_t *data)
{
    if (fifo->count < 1)
        return -1;

    if (data != NULL)
        *data = fifo->data[fifo->read];
    return 0;
}

int ep_index_fifo_pop(ep_index_fifo_t *fifo, ep_index_fifo_type_t *data)
{
    if (ep_index_fifo_get_head(fifo, data) != 0)
        return -1;
    ep_index_fifo_remove_head(fifo);

    return 0;
}

int ep_index_fifo_get_data_by_index(ep_index_fifo_t *fifo, int index, ep_index_fifo_type_t *data)
{
    if (fifo->count < 1)
        return -1;

    if ( (index >= fifo->read && index < fifo->write)
        || (index < fifo->read && index < fifo->write) )
        *data = fifo->data[index];

    return 0;
}

int ep_index_fifo_next_index(ep_index_fifo_t *fifo, int index)
{
    return (index+1)%fifo->size;
}

int ep_index_fifo_reset(ep_index_fifo_t *fifo)
{
    fifo->read = fifo->write = fifo->count = 0;

    return 0;
}

int ep_index_fifo_space_count(ep_index_fifo_t *fifo)
{
    return (fifo->size - fifo->count);
}

int ep_index_fifo_data_count(ep_index_fifo_t *fifo)
{
    return fifo->count;
}