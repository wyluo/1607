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
#ifndef _EASY_THREAD_H_
#define _EASY_THREAD_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*easy_thread_func_t) (void* thread_handle, void* user_data);

typedef enum {
    EASY_THREAD_STATUS_NEW = 0,
    EASY_THREAD_STATUS_RUNNING,
    EASY_THREAD_STATUS_EXIT,
    EASY_THREAD_STATUS_RELEASE
} easy_thread_status_t;

typedef struct {
    char name[32];
    unsigned int stack_size;
    int priority;
    easy_thread_func_t func;
    void* func_param;
} easy_thread_attr_t;


typedef struct {
    easy_thread_attr_t attr;
    void* id;
    easy_thread_status_t status;
    void* sem;
    void* sleep_sem;
    int thread_is_runing;
} easy_thread_ctx_t;


easy_thread_ctx_t* easy_thread_open(easy_thread_attr_t* attr);
int easy_thread_start(easy_thread_ctx_t* handle);
void easy_thread_stop(easy_thread_ctx_t* handle);
void easy_thread_close(easy_thread_ctx_t* handle);
int easy_thread_is_running(easy_thread_ctx_t* handle);
easy_thread_attr_t easy_thread_get_attr(char* name, unsigned int stack_size, easy_thread_func_t func, void* arg);
void* easy_thread_get_id(easy_thread_ctx_t* handle);
int easy_thread_get_status(easy_thread_ctx_t* handle);
int easy_thread_delay(easy_thread_ctx_t* handle, uint32_t delay_ms);
int easy_thread_wakeup(easy_thread_ctx_t* handle);

void easy_thread_unit_test();


#ifdef __cplusplus
}
#endif


#endif /* _EASY_THREAD_H_ */
