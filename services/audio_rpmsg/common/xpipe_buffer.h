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

#ifndef _XPIPE_BUFFER_H_
#define _XPIPE_BUFFER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void *xpipe_buffer_open(int size);
void *xpipe_buffer_open2(int size, uint8_t *external_buffer);
void xpipe_buffer_close(void *handle);

int xpipe_buffer_write_writable(void *handle, unsigned char *buff, unsigned int len, int *writed);
int xpipe_buffer_write(void *handle, unsigned char *buff, unsigned int len);
int xpipe_buffer_write_sync(void *handle, unsigned char *buff, unsigned int len, int timeout_ms);

int xpipe_buffer_read_readable(void *handle, unsigned char *buff, unsigned int len, int *readed);
int xpipe_buffer_read(void *handle, unsigned char *buff, unsigned int len);
int xpipe_buffer_peek(void *handle, unsigned char *buff, unsigned int len);

void xpipe_buffer_reset(void *handle);
int xpipe_buffer_available_length(void *handle);
int xpipe_buffer_filled_length(void *handle);
int xpipe_buffer_drop(void *handle, unsigned int len);

#ifdef __cplusplus
}
#endif

#endif //_XPIPE_BUFFER_H_
