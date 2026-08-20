/*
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
* Date: 2024-01-19
*/

#ifndef __XQUEUE_LIST_H__
#define __XQUEUE_LIST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define Error(Str) FatalError(Str)
#define FatalError(Str) printf("%s\n", Str)

void *xbuff_queue_open(const char *name);
void xbuff_queue_close(void *q);
int xbuff_queue_len(void *q);
int xbuff_queue_push(void *q, void *buffer, int len);
int xbuff_queue_front_and_dequeue(void *q, uint8_t **buffer, uint32_t *length);
int xbuff_queue_flush(void *q);
typedef void (*xlist_iter_cb)(void *data, int len, void *user_data);
void xbuff_queue_foreach(void *q, xlist_iter_cb callback, void *user_data);

#ifdef __cplusplus
};
#endif

#endif /* __XQUEUE_LIST_H__ */
