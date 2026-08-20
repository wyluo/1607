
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

#if !defined _MACHINE_BITS_TYPES_H
# error "Never include <bits/types.h> directly;  toolchain internal use."
#endif

#if defined(__NEED_u8_t) && !defined(__DEFINED_u8_t)
typedef unsigned char u8_t;
#define __DEFINED_u8_t
#endif

#if defined(__NEED_int8) && !defined(__DEFINED_int8)
typedef signed char int8;
#define __DEFINED_int8
#endif

#if defined(__NEED_uint8) && !defined(__DEFINED_uint8)
typedef unsigned char uint8;
#define __DEFINED_uint8
#endif

#if defined(__NEED_int16) && !defined(__DEFINED_int16)
typedef signed short int int16;
#define __DEFINED_int16
#endif

#if defined(__NEED_uint16) && !defined(__DEFINED_uint16)
typedef unsigned short int uint16;
#define __DEFINED_uint16
#endif

#if defined(__NEED_int32) && !defined(__DEFINED_int32)
typedef signed int int32;
#define __DEFINED_int32
#endif

#if defined(__NEED_int32) && !defined(__DEFINED_int32)
typedef signed int int32;
#define __DEFINED_int32
#endif

#if defined(__NEED_uint32) && !defined(__DEFINED_uint32)
typedef unsigned int uint32;
#define __DEFINED_uint32
#endif

#if defined(__NEED_u32_t) && !defined(__DEFINED_u32_t)
typedef unsigned int u32_t;
#define __DEFINED_u32_t
#endif

#if defined(__NEED_u32) && !defined(__DEFINED_u32)
typedef unsigned int u32;
#define __DEFINED_u32
#endif