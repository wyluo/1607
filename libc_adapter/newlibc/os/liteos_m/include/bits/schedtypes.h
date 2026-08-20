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

#if !defined _OS_SYS_SCHEDTYPES_H && !defined _PTHREAD_H
# error "Never include <bits/pthreadtypes.h> directly; use <sys/types.h> instead."
#endif

#if defined(__NEED_sched_param) && !defined(__DEFINED_sched_param)
struct sched_param {
    int sched_priority;
    int __reserved1;
#if _REDIR_TIME64
    long __reserved2[4];
#else
    struct {
        time_t __reserved1;
        long __reserved2;
    } __reserved2[2];
#endif
    int __reserved3;
};
#define __DEFINED_sched_param
#endif

