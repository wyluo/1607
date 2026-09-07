/****************************************************************************
 *  Copyright (C) 2025 BES
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 ***************************************************************************/
#ifndef _BT_LOOP_H__
#define _BT_LOOP_H__

#include <stdint.h>
#include <stdbool.h>
#include "bt_os_mem.h"
#include "bt_os.h"

typedef struct bt_os_loop bt_os_loop_t;

typedef struct bt_os_loop_timer bt_os_loop_timer_t;

typedef void (*bt_os_loop_timer_cb_t)(bt_os_loop_timer_t* timer, void* userdata);

typedef void (*bt_os_loop_func_t)(void* data);

typedef void (*bt_os_loop_exit_done_t)(void);

typedef struct
{
    bt_os_loop_func_t func;
    void* msg;
} bt_os_loop_msg_t;

bt_os_loop_t* bt_loop_create(bt_os_mem_t* mem, uint32_t queue_size, char* name, bool enable_wdg);

void bt_loop_destroy(bt_os_loop_t* loop, bt_os_loop_exit_done_t exit_done);

void bt_loop_run(bt_os_loop_t* loop, uint32_t stack_size, bt_os_loop_func_t loop_func, bt_os_priority_e priority);

bool bt_is_loop_thread(bt_os_loop_t* loop);

uint32_t bt_loop_get_msg_space(bt_os_loop_t* loop);

bt_os_loop_timer_t* bt_loop_timer(bt_os_loop_t* loop, uint64_t timeout, uint64_t repeat, bt_os_loop_timer_cb_t cb, void* userdata);

bt_os_loop_timer_t* bt_loop_timer_no_repeating(bt_os_loop_t* loop, uint64_t timeout, bt_os_loop_timer_cb_t cb, void* userdata);

void bt_loop_cancel_timer(bt_os_loop_t* loop, bt_os_loop_timer_t* timer);

void bt_loop_delete_timer(bt_os_loop_t* loop, bt_os_loop_timer_t* timer);

void bt_do_in_loop_with_msg(bt_os_loop_t* loop, bt_os_loop_func_t func, bt_os_loop_msg_t* msg);

void bt_do_in_loop(bt_os_loop_t* loop, bt_os_loop_func_t func, void* data);

void bt_do_in_loop_sync(bt_os_loop_t* loop, bt_os_loop_func_t func, void* data);

//if set once true, this task will remove after exec.
//should not call in irq
void bt_add_idle_task_in_loop(bt_os_loop_t* loop, bt_os_loop_func_t func, void* data, bool once);

void bt_remove_idle_task_in_loop(bt_os_loop_t* loop, bt_os_loop_func_t func);

#endif /* _BT_LOOP_H__ */
