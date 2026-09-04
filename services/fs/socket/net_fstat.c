/****************************************************************************
 * fs/socket/net_fstat.c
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

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "conf/fs_config.h"
#include "fs/fs.h"
#include "net_sockif.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: sockfd_stat
 *
 * Description:
 *   Performs fstat operations on socket
 *
 * Input Parameters:
 *   psock  - The pointer of the socket to operate on
 *   buf    - Caller-provided location in which to return the fstat data
 *
 * Returned Value:
 *   Zero (OK) is returned on success; a negated errno value is returned on
 *   any failure to indicate the nature of the failure.
 *
 ****************************************************************************/

int sockfd_stat(struct bes_socket *psock, struct stat *buf)
{
    if (psock == NULL) {
        /* sockfd does not refer to a valid, open socket */
        return -EBADF;
    }

    /* Return fstat data.  The st_mode and st_blksize fields are the only
    * fields set for socket descriptors.  The st_mode field is set to a value
    * that indicates the descriptor is a socket descriptor and the st_blksize
    * field is set to an optimal value determined by the system.  The optimal
    * packet size is the MSS.
    */
    memset(buf, 0, sizeof(struct stat));
    buf->st_mode = S_IFSOCK;
    buf->st_blksize = 0; //mss
    return FS_OK;
}

