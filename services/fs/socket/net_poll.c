/****************************************************************************
 * fs/socket/net_poll.c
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
 * Name: poll
 *
 * Description:
 *   poll() waits for one of a set of file descriptors to become ready to
 *   perform I/O.  If none of the events requested (and no error) has
 *   occurred for any of  the  file  descriptors,  then  poll() blocks until
 *   one of the events occurs.
 *
 * Input Parameters:
 *   fds  - List of structures describing file descriptors to be monitored
 *   nfds - The number of entries in the list
 *   timeout - Specifies an upper limit on the time for which poll() will
 *     block in milliseconds.  A negative value of timeout means an infinite
 *     timeout.
 *
 * Returned Value:
 *   On success, the number of structures that have non-zero revents fields.
 *   A value of 0 indicates that the call timed out and no file descriptors
 *   were ready.  On error, -1 is returned, and errno is set appropriately:
 *
 ****************************************************************************/
int poll(struct pollfd *fds, nfds_t nfds, int timeout)
{
    struct bes_socket *psock;
    struct file *filep;
    int ret;
    struct pollfd *pfds = NULL;

    if (nfds <= 0) {
        return -1;
    }

    pfds = fs_heap_zalloc(sizeof(struct pollfd) * nfds);
    if (pfds == NULL) {
        return -1;
    }

    for (int i = 0; i < nfds; i++) {
        pfds[i].fd = fds[i].fd;
        ret = sockfd_socket(fds[i].fd, &filep, &psock);
        if (ret != FS_OK) {
            AOS_FS_TRACE(0, FS_ERR_TAG"error fd %d", __FS_DEBUG_WHERE__, fds[i].fd);
            fs_heap_free(pfds);
            return ret;
        }
        fds[i].fd = psock->fd;
    }
    ret = psock->intf.si_poll(fds, nfds, timeout);
    for (int i = 0; i < nfds; i++) {
        fds[i].fd = pfds[i].fd;
    }

    fs_heap_free(pfds);
    return ret;
}

