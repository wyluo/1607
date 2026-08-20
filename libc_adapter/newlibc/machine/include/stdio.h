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

#ifndef _NEWLIBC_ADAPT_MACHINE_STDIO_H
#define _NEWLIBC_ADAPT_MACHINE_STDIO_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief platform releated content
 */
#ifdef LLD_PRINT_ENABLE
#define  sprintf sprintf_bes
int sprintf_bes(char *buffer, const char *format, ...);
#endif

#ifdef _COMPILING_NEWLIB
#else
#endif

#define _NEWLIBC_OS_SYS_FEATURE_H   1
#include <fcntl.h>
#include_next <stdio.h>

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* _NEWLIBC_ADAPT_MACHINE_STDIO_H */
