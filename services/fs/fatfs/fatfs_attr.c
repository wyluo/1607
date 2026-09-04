/****************************************************************************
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

/****************************************************************************
 * Included Files
 ****************************************************************************/
#include <stdio.h>
#include <string.h>
#include "fs/fatfs_attr.h"
#include "inode/inode.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/****************************************************************************
 * Type Definitions
 ****************************************************************************/
extern int fatfs_chmod(struct inode *mountpt, const char *relpath, fatfs_attrib_t attrib, fatfs_attrib_t mask);
extern int fatfs_setlabel(struct inode *mountpt, char *volume);
extern int fatfs_getlabel(struct inode *mountpt, char *volume, uint32_t *volumeid);

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Name: bes_aos_fatfs_setattrib
 *
 * Description:
 *   Non-standard functions to set FATFS file/directory attributes
 *
 ****************************************************************************/

int bes_aos_fatfs_setattrib(const char *path, fatfs_attrib_t attrib, fatfs_attrib_t mask)
{
    struct inode_search_s desc;
    FAR struct inode *inode;
    int ret = FS_ERROR;

    /* Get an inode for this path */

    SETUP_SEARCH(&desc, path, true);

    ret = inode_find(&desc);
    if (ret < 0) {
        /* This name does not refer to an inode in the pseudo file system and
         * there is no mountpoint that includes in this path.
         */
        AOS_FS_TRACE(0, FS_ERR_TAG"path:[%s] inode not found, ret: %d", __FS_ERR_WHERE__, path, ret);
        goto errout_with_search;
    }

    /* Get the search results */

    inode = desc.node;
    DEBUGASSERT(inode != NULL);

    /* The way we handle the chstat depends on the type of inode that we
     * are dealing with.
     */
#ifdef CONFIG_PSEUDOFS_SOFTLINKS
    if (INODE_IS_SOFTLINK(inode)) {
        ret = fatfs_chmod(inode, inode->u.i_link, attrib, mask);
    }
    else
#endif
    if (INODE_IS_MOUNTPT(inode)) {
        ret = fatfs_chmod(inode, desc.relpath, attrib, mask);
    } else {
        AOS_FS_TRACE(0, FS_ERR_TAG"path:[%s] not suport", __FS_ERR_WHERE__, path);
    }

    inode_release(inode);

errout_with_search:
    RELEASE_SEARCH(&desc);
    return ret;
}

/****************************************************************************
 * Name: bes_aos_fatfs_setlabel
 *
 * Description:
 *   Non-standard functions to set FATFS volume name
 *
 ****************************************************************************/
int bes_aos_fatfs_setlabel(const char *path, char *volume)
{
    struct inode_search_s desc;
    FAR struct inode *inode;
    int ret = FS_ERROR;

    if (volume == NULL || strlen(volume) > 11 ) {
        AOS_FS_TRACE(0, FS_ERR_TAG"path:[%s] volume:[%s] name too long", __FS_ERR_WHERE__, path, volume);
        return FS_ERROR;
    }

    /* Get an inode for this path */

    SETUP_SEARCH(&desc, path, true);

    ret = inode_find(&desc);
    if (ret < 0) {
        /* This name does not refer to an inode in the pseudo file system and
         * there is no mountpoint that includes in this path.
         */
        AOS_FS_TRACE(0, FS_ERR_TAG"path:[%s] inode not found, ret: %d", __FS_ERR_WHERE__, path, ret);
        goto errout_with_search;
    }

    /* Get the search results */

    inode = desc.node;
    DEBUGASSERT(inode != NULL);

    /* The way we handle the chstat depends on the type of inode that we
     * are dealing with.
     */
    if (INODE_IS_MOUNTPT(inode)) {
        ret = fatfs_setlabel(inode, volume);
    } else {
        AOS_FS_TRACE(0, FS_ERR_TAG"path:[%s] not suport", __FS_ERR_WHERE__, path);
    }

    inode_release(inode);

errout_with_search:
    RELEASE_SEARCH(&desc);
    return ret;
}


/****************************************************************************
 * Name: fat_getattrib and fat_getattrib
 *
 * Description:
 *   Non-standard functions to get FATFS volume name
 *
 ****************************************************************************/
int bes_aos_fatfs_getlabel(const char *path, char *volume, uint32_t *volumeid)
{
    struct inode_search_s desc;
    FAR struct inode *inode;
    int ret = FS_ERROR;

    /* Get an inode for this path */

    SETUP_SEARCH(&desc, path, true);

    ret = inode_find(&desc);
    if (ret < 0) {
        /* This name does not refer to an inode in the pseudo file system and
         * there is no mountpoint that includes in this path.
         */
        AOS_FS_TRACE(0, FS_ERR_TAG"path:[%s] inode not found, ret: %d", __FS_ERR_WHERE__, path, ret);
        goto errout_with_search;
    }

    /* Get the search results */

    inode = desc.node;
    DEBUGASSERT(inode != NULL);

    /* The way we handle the chstat depends on the type of inode that we
     * are dealing with.
     */
    if (INODE_IS_MOUNTPT(inode)) {
        ret = fatfs_getlabel(inode, volume, volumeid);
    } else {
        AOS_FS_TRACE(0, FS_ERR_TAG"path:[%s] not suport", __FS_ERR_WHERE__, path);
    }

    inode_release(inode);

errout_with_search:
    RELEASE_SEARCH(&desc);
    return ret;
}
