/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef _NEWLIBC_ADAPT_SYS_SIGNAL_H
#define _NEWLIBC_ADAPT_SYS_SIGNAL_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define _PTHREAD_H  1

#define __NEED_sched_param
#define __NEED_pthread_attr_t
#define __NEED_pthread_t
#define __NEED_pid_t

#include <sys/types.h>
#include <bits/schedtypes.h>
#include <bits/pthreadtypes.h>
#include_next <sys/signal.h>

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* _NEWLIBC_ADAPT_SYS_SIGNAL_H */
