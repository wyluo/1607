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

#ifndef _NEWLIBC_ADAPT_MACHINE_LIMITS_H
#define _NEWLIBC_ADAPT_MACHINE_LIMITS_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include_next <limits.h>
#include <sys/syslimits.h>

#define SSIZE_MAX   LONG_MAX

#undef PATH_MAX
#undef NAME_MAX
#define PATH_MAX 256
#define NAME_MAX 256

#define PTHREAD_KEYS_MAX 128

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* _NEWLIBC_ADAPT_MACHINE_LIMITS_H */
