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

#ifndef VFS_OPS_H
#define VFS_OPS_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef FSTYPE
#define FSTYPE          vfs
#endif

#ifndef FSDES
#define FSDES           ops
#endif

#define FSPREFIX(x)    FSTYPE ## _ ## FSDES ## _ ## x

#ifndef FNAME_MAX
#define FNAME_MAX       255
#endif

/**
 * @brief file info struct
 */
typedef struct {
    uint8_t     ftype;
    uint32_t    fsize;
    char        *fname;
} FS_FINFO;
typedef FS_FINFO OPS_FINFO;

/**
 * @brief dirent info struct
 */
typedef FS_FINFO OPS_DINFO;

typedef struct {
    void            *_fsFile;
    OPS_FINFO       *_info;
} FS_FILE;

typedef struct {
    void            *_fsDir;
    OPS_DINFO       *_info;
} FS_DIR;

int FSPREFIX(mount)(void);
int FSPREFIX(unmount)(void);

/// directory operate functions 

int32_t FSPREFIX(mkdir)(const char *path);
int32_t FSPREFIX(rmdir)(const char *path);
FS_DIR *FSPREFIX(opendir)(const char *path);
int32_t FSPREFIX(closedir)(FS_DIR *dirp);
int32_t FSPREFIX(readdir)(FS_DIR *dirp);
int32_t FSPREFIX(rewinddir)(FS_DIR *dirp);
int32_t FSPREFIX(telldir)(FS_DIR *dirp);
int32_t FSPREFIX(seekdir)(FS_DIR *dirp, int32_t loc);

/// file operate functions 

FS_FILE *FSPREFIX(open)(char *path, int flags);
int32_t FSPREFIX(close)(FS_FILE *filep);
int32_t FSPREFIX(read)(FS_FILE *filep, char *buf, uint32_t len);
int32_t FSPREFIX(write)(FS_FILE *filep, const char *buf, uint32_t len);
int32_t FSPREFIX(lseek)(FS_FILE *filep, int64_t off, int32_t whence);
int32_t FSPREFIX(sync)(FS_FILE *filep);
int32_t FSPREFIX(stat)(char *path, FS_FINFO *finfo);
int32_t FSPREFIX(remove)(const char *path);
int32_t FSPREFIX(rename)(const char *oldPath, const char *newPath);


#define ENTER()  //printf("%s %d ENTER >>\r\n",__FUNCTION__, __LINE__);
#define LEAVE()  //printf("%s %d LEAVE <<\r\n",__FUNCTION__, __LINE__);

#ifdef __cplusplus
}
#endif

#endif /* VFS_OPS_H */

