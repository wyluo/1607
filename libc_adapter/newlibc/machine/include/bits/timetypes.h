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

#if !defined _MACHINE_TIME_TYPES_H
# error "Never include <bits/timetypes.h> directly;  toolchain internal use."
#endif

// todo not verify

#if defined(__NEED_time_t) && !defined(__DEFINED_time_t)
#include <time.h>
#define __DEFINED_time_t
#endif

#if defined(__NEED_clock_t) && !defined(__DEFINED_clock_t)
#include <time.h>
#define __DEFINED_clock_t
#endif

#if defined(__NEED_struct_timespec) && !defined(__DEFINED_struct_timespec)
#include <time.h>
#define __DEFINED_struct_timespec
#endif
