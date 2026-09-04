/****************************************************************************
 * fs/yaffs/yaffs_osglue.c
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/
#include <time.h>
#include <string.h>
#include "conf/fs_config.h"
#include "conf/fs_memory.h"
#include "conf/fs_mutex.h"
#include "fs/fserrno.h"
#include "yportenv.h"
#include "yaffs_trace.h"

/****************************************************************************
 * Public Data
 ****************************************************************************/
unsigned int yaffs_trace_mask =
    YAFFS_TRACE_MOUNT |
    YAFFS_TRACE_BAD_BLOCKS |
    YAFFS_TRACE_ALWAYS |
    YAFFS_TRACE_ERROR;

static void *g_yaffs_lock = NULL;

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void yaffsfs_Lock(void)
{
    if (g_yaffs_lock == NULL)
        g_yaffs_lock = fs_mutex_create("yaffsfs_g_lock");
    fs_mutex_lock(g_yaffs_lock);
}

void yaffsfs_Unlock(void)
{
    fs_mutex_unlock(g_yaffs_lock);
}

u32 yaffsfs_CurrentTime(void)
{
    return time(NULL);
}

void yaffsfs_SetError(int err)
{
    if (err < 0)
        set_errno(-err);
    else
        set_errno(err);
}

int yaffsfs_GetLastError(void)
{
    return -get_errno();
}

void *yaffsfs_malloc(size_t size)
{
    return fs_heap_malloc(size);
}

void yaffsfs_free(FAR void *ptr)
{
    return fs_heap_free(ptr);
}

int yaffsfs_CheckMemRegion(FAR const void *addr, size_t size,
                           int write_request)
{
    return 0;
}

void yaffs_bug_fn(const char *file_name, int line_no)
{
    AOS_FS_TRACE(0, "yaffs bug detected %s:%d", file_name, line_no);
}

