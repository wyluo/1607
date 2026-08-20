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
#ifndef _XEASY_THREAD_H_
#define _XEASY_THREAD_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*xeasy_thread_func_t) (void* thread_handle, void* user_data);

typedef enum {
    XEASY_THREAD_STATUS_NEW = 0,
    XEASY_THREAD_STATUS_RUNNING,
    XEASY_THREAD_STATUS_EXIT,
    XEASY_THREAD_STATUS_RELEASE
} xeasy_thread_status_t;

typedef struct {
    char name[32];
    unsigned int stack_size;
    int priority;
    xeasy_thread_func_t func;
    void* func_param;
} xeasy_thread_attr_t;

typedef struct {
    xeasy_thread_attr_t attr;
    void* id;
    xeasy_thread_status_t status;
    void* sem;
} xeasy_thread_ctx_t;

xeasy_thread_ctx_t* xeasy_thread_open(xeasy_thread_attr_t* attr);
int xeasy_thread_start(xeasy_thread_ctx_t* handle);
void xeasy_thread_stop(xeasy_thread_ctx_t* handle);
void xeasy_thread_close(xeasy_thread_ctx_t* handle);
int xeasy_thread_is_running(xeasy_thread_ctx_t* handle);
xeasy_thread_attr_t xeasy_thread_get_attr(char* name, unsigned int stack_size, xeasy_thread_func_t func, void* arg);
void* xeasy_thread_get_id(xeasy_thread_ctx_t* handle);
int xeasy_thread_get_status(xeasy_thread_ctx_t* handle);

void xeasy_thread_unit_test();

#ifdef __cplusplus
}
#endif

#endif /* _XEASY_THREAD_H_ */
