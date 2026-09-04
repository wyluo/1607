/****************************************************************************
 * fs/socket/socket.c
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

#include <string.h>
#include "conf/fs_memory.h"
#include "conf/fs_config.h"
#include "fs/fs.h"
#include "fs/fserrno.h"
#include "net_sockif.h"

/****************************************************************************
 * Private Functions Prototypes
 ****************************************************************************/
extern void aosfs_initialize(void);
static int sock_file_open(struct file *filep);
static int sock_file_close(struct file *filep);
static ssize_t sock_file_read(struct file *filep, char *buffer, size_t buflen);
static ssize_t sock_file_write(struct file *filep, const char *buffer, size_t buflen);
static int sock_file_ioctl(struct file *filep, int cmd, unsigned long arg);
#ifdef CONFIG_FILE_POLL
static int sock_file_poll(struct file *filep, struct pollfd *fds, bool setup);
#endif
static int sock_file_truncate(struct file *filep, off_t length);

/****************************************************************************
 * Private Data
 ****************************************************************************/

static const struct file_operations g_sock_fileops = {
    sock_file_open,     /* open */
    sock_file_close,    /* close */
    sock_file_read,     /* read */
    sock_file_write,    /* write */
    NULL,               /* seek */
    sock_file_ioctl,    /* ioctl */
#ifdef CONFIG_FILE_MMAP
    NULL,               /* mmap */
#endif
    sock_file_truncate, /* truncate */
#ifdef CONFIG_FILE_POLL
    sock_file_poll,     /* poll */
#endif
};

static struct inode g_sock_inode = {
    NULL,                   /* i_parent */
    NULL,                   /* i_peer */
    NULL,                   /* i_child */
    1,                      /* i_crefs */
    FSNODEFLAG_TYPE_SOCKET, /* i_flags */
    {
        &g_sock_fileops     /* u */
    }
};

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static int sock_file_open(struct file *filep)
{
    return 0;
}

static int sock_file_close(struct file *filep)
{
    struct bes_socket *psock = (struct bes_socket *)filep->f_priv;
    psock->intf.si_close(psock->fd);
    fs_heap_free(filep->f_priv);
    AOS_FS_TRACE(1, FS_DEBUG_TAG"lwip_close", __FS_ERR_WHERE__);
    return 0;
}

static ssize_t sock_file_read(struct file *filep, FAR char *buffer, size_t buflen)
{
    ssize_t len = 0;
    struct bes_socket *psock = (struct bes_socket *)filep->f_priv;
    len = psock->intf.si_read(psock->fd, buffer, buflen);
    AOS_FS_TRACE(1, FS_DEBUG_TAG"lwip_read", __FS_ERR_WHERE__);
    return len;
}

static ssize_t sock_file_write(struct file *filep, const char *buffer, size_t buflen)
{
    ssize_t len = 0;
    struct bes_socket *psock = (struct bes_socket *)filep->f_priv;
    len = psock->intf.si_write(psock->fd, buffer, buflen);
    AOS_FS_TRACE(1, FS_DEBUG_TAG"lwip_write", __FS_ERR_WHERE__);
    return len;
}

static int sock_file_ioctl(struct file *filep, int cmd, unsigned long arg)
{
    int ret = 0;
    struct bes_socket *psock = (struct bes_socket *)filep->f_priv;
    ret = psock->intf.si_ioctl(psock->fd, cmd, (void *)arg);
    AOS_FS_TRACE(1, FS_DEBUG_TAG"lwip_write", __FS_ERR_WHERE__);
    return ret;
}

#ifdef CONFIG_FILE_POLL
static int sock_file_poll(struct file *filep, FAR struct pollfd *fds, bool setup)
{
    return -EINVAL;;
}
#endif

static int sock_file_truncate(FAR struct file *filep, off_t length)
{
    return -EINVAL;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: sockfd_allocate
 *
 * Description:
 *   Allocate a socket descriptor
 *
 * Input Parameters:
 *   psock    A pointer to socket structure.
 *   oflags   Open mode flags.
 *
 * Returned Value:
 *   Allocate a struct files instance and associate it with an socket
 *   instance.  Returns the file descriptor == index into the files array.
 *
 ****************************************************************************/

int sockfd_allocate(FAR struct bes_socket *psock, int oflags)
{
    return file_allocate(&g_sock_inode, oflags, 0, psock, 0, true);
}

/****************************************************************************
 * Name: sockfd_socket
 *
 * Description:
 *   Given a socket descriptor, return the underlying socket structure.
 *
 * Input Parameters:
 *   sockfd - The socket descriptor index to use.
 *
 * Returns zero (OK) on success.  On failure, it returns a negated errno
 * value to indicate the nature of the error.
 *
 *    EBADF
 *      The file descriptor is not a valid index in the descriptor table.
 *    ENOTSOCK
 *      psock is a descriptor for a file, not a socket.
 *
 ****************************************************************************/

struct bes_socket *file_socket(struct file *filep)
{
    if (filep != NULL && INODE_IS_SOCKET(filep->f_inode)) {
        return filep->f_priv;
    }
    return NULL;
}

int sockfd_socket(int sockfd, struct file **filep, struct bes_socket **socketp)
{
    if (fs_getfilep(sockfd, filep) < 0) {
        *socketp = NULL;
        return -EBADF;
    }
    *socketp = file_socket(*filep);
    return *socketp != NULL ? FS_OK : -ENOTSOCK;
}

/****************************************************************************
 * Name: socket
 *
 * Description:
 *   socket() creates an endpoint for communication and returns a descriptor.
 *
 * Input Parameters:
 *   domain   (see sys/socket.h)
 *   type     (see sys/socket.h)
 *   protocol (see sys/socket.h)
 *
 * Returned Value:
 *   A non-negative socket descriptor on success; -1 on error with errno set
 *   appropriately.
 * Assumptions:
 *
 ****************************************************************************/

int socket(int domain, int type, int protocol)
{
    FAR struct bes_socket *psock;
    int oflags = O_RDWR;
    int sockfd = 0;
    int ret;

    aosfs_initialize();

    psock = fs_heap_zalloc(sizeof(*psock));
    if (psock == NULL) {
        ret = -ENOMEM;
        return ret;
    }

    sockfd_interface_reg(&psock->intf);
    sockfd = psock->intf.si_socket(domain, type, protocol);
    if (sockfd < 0) {
        fs_heap_free(psock);
        AOS_FS_TRACE(0, FS_ERR_TAG"lwip_socket failed", __FS_ERR_WHERE__);
        return -1;
    }

    psock->fd = sockfd;
    /* Allocate a socket descriptor */
    ret = sockfd_allocate(psock, oflags);
    if (ret < 0) {
        AOS_FS_TRACE(0, FS_ERR_TAG"ERROR: Failed to allocate a socket descriptor", __FS_ERR_WHERE__);
        psock->intf.si_close(sockfd);
        fs_heap_free(psock);
        ret = -ENOMEM;
        return ret;
    }

    return ret;
}


