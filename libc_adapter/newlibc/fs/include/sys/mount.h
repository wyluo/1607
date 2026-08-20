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

#ifndef _NEWLIBC_ADAPT_FS_SYS_MOUNT_H
#define _NEWLIBC_ADAPT_FS_SYS_MOUNT_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#define MS_RDONLY       1
#define MS_NOSUID       2
#define MS_NODEV        4
#define MS_NOEXEC       8
#define MS_SYNCHRONOUS  16
#define MS_REMOUNT      32
#define MS_MANDLOCK     64
#define MS_DIRSYNC      128

#define MNT_FORCE       1
#define MNT_DETACH      2
#define MNT_EXPIRE      4
#define UMOUNT_NOFOLLOW 8

// int mount(const char *source, const char *target, const char *filesystemtype, \
//           unsigned long mountflags, const void *data);

int mount(void);
int umount(const char *target);
int umount2(const char *target, int flag);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _NEWLIBC_ADAPT_FS_SYS_MOUNT_H */
