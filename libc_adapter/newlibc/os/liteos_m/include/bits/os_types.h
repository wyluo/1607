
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

#if !defined _OS_TYPES_H
# error "Never include <bits/os_types.h> directly; toolchain internal use."
#endif

#define _MACHINE_BITS_TYPES_H   1
#define _NET_BITS_TYPES_H       1

#define __NEED_u8_t
#define __NEED_int8
#define __NEED_uint8
#define __NEED_int16
#define __NEED_uint16
#define __NEED_int32
#define __NEED_int32
#define __NEED_uint32
#define __NEED_u32_t
#define __NEED_u32
#include <bits/types.h>
#include <bits/sockaddr.h>