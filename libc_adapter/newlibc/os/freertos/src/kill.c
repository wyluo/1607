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

#include <sys/cdefs.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include "hal_trace.h"

int _kill(int pid, int sig)
{
    if (sig == SIGABRT)
#if defined(ASSERT_SHOW_FILE_FUNC)
        hal_trace_assert_dump("NUL", "NUL", 0, "NUL");
#elif defined(ASSERT_SHOW_FILE)
        hal_trace_assert_dump("NUL", "NUL", 0, "NUL");
#elif defined(ASSERT_SHOW_FUNC)
        hal_trace_assert_dump("NUL", 0, "NUL");
#else
        hal_trace_assert_dump("NUL");
#endif
    return 0;
}

