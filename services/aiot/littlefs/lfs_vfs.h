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

#ifndef LFS_VFS_H
#define LFS_VFS_H
#ifdef __cplusplus
extern "C" {
#endif

#include "lfs.h"
#include <stdint.h>

int lfs_vfs_format(void);
int lfs_vfs_mount(void);
int lfs_vfs_unmount(void);

void *lfs_vfs_open(const char *path, int flags);
int32_t lfs_vfs_close(void *fp);
int32_t lfs_vfs_read(void *fp, char *buf, uint32_t len);
int32_t lfs_vfs_readdir(void *fp,struct lfs_info *info);
void *lfs_vfs_opendir(const char *path);
int32_t lfs_vfs_closedir(void *fp);
int32_t lfs_vfs_access(const char *path, struct lfs_info *st);
int32_t lfs_vfs_stat(const char *path,struct lfs_info *st);

#ifdef __cplusplus
}
#endif

#endif /* LFS_VFS_H */

