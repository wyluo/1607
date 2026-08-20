/*
 * Copyright (c) 2024 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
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
#include <stdio.h>
#include <hal_trace.h>
#include <stdarg.h>

int hal_trace_printf_internal(uint32_t attr, const char *fmt, va_list ap);

int __wrap_printf (const char *__restrict fmt, ...)
{
    int ret;
    va_list ap;

    va_start (ap, fmt);
    ret = hal_trace_printf_internal(TR_ATTR_NO_LF|TR_ATTR_NO_TS|TR_ATTR_NO_ID, fmt,ap);
    va_end (ap);

    return ret;
}