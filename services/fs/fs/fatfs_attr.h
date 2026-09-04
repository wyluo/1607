/****************************************************************************
 * fs/fatfs/fatfs_attr.h
 *
 * SPDX-License-Identifier: Apache-2.0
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

#ifndef __INCLUDE_BES_AOS_FS_FATFS_ATTR_H
#define __INCLUDE_BES_AOS_FS_FATFS_ATTR_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* File attribute bits in FAT directory entry */

#define FATATTR_READONLY  0x01
#define FATATTR_HIDDEN    0x02
#define FATATTR_SYSTEM    0x04
#define FATATTR_DIRECTORY 0x10
#define FATATTR_ARCHIVE   0x20

/****************************************************************************
 * Type Definitions
 ****************************************************************************/

typedef uint8_t fatfs_attrib_t;

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif

/****************************************************************************
 * Name: bes_aos_fatfs_setattrib
 *
 * Description:
 *   Non-standard functions to set FATFS file/directory attributes
 *
 ****************************************************************************/
int bes_aos_fatfs_setattrib(const char *path, fatfs_attrib_t setbits, fatfs_attrib_t mask);

/****************************************************************************
 * Name: bes_aos_fatfs_setlabel
 *
 * Description:
 *   Non-standard functions to set FATFS volume name
 *
 ****************************************************************************/
int bes_aos_fatfs_setlabel(const char *path, char *volume);

/****************************************************************************
 * Name: bes_aos_fatfs_getlabel
 *
 * Description:
 *   Non-standard functions to get FATFS volume name
 *
 ****************************************************************************/
int bes_aos_fatfs_getlabel(const char *path, char *volume, uint32_t *volumeid);

#ifdef __cplusplus
}
#endif

#endif /* __INCLUDE_BES_AOS_FS_FATFS_ATTR_H */
