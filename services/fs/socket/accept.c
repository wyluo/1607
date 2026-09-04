/****************************************************************************
 * fs/socket/accept.c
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
 * Name: accept
 *
 * Description:
 *   The accept function is used with connection-based socket types
 *   (SOCK_STREAM, SOCK_SEQPACKET and SOCK_RDM). It extracts the first
 *   connection request on the queue of pending connections, creates a new
 *   connected socket with mostly the same properties as 'sockfd', and
 *   allocates a new socket descriptor for the socket, which is returned. The
 *   newly created socket is no longer in the listening state. The original
 *   socket 'sockfd' is unaffected by this call.  Per file descriptor flags
 *   are not inherited across an accept.
 *
 *   The 'sockfd' argument is a socket descriptor that has been created with
 *   socket(), bound to a local address with bind(), and is listening for
 *   connections after a call to listen().
 *
 *   On return, the 'addr' structure is filled in with the address of the
 *   connecting entity. The 'addrlen' argument initially contains the size
 *   of the structure pointed to by 'addr'; on return it will contain the
 *   actual length of the address returned.
 *
 *   If no pending connections are present on the queue, and the socket is
 *   not marked as non-blocking, accept blocks the caller until a connection
 *   is present. If the socket is marked non-blocking and no pending
 *   connections are present on the queue, accept returns EAGAIN.
 *
 * Input Parameters:
 *   sockfd   The listening socket descriptor
 *   addr     Receives the address of the connecting client
 *   addrlen  Input: allocated size of 'addr',
 *            Return: returned size of 'addr'
 *
 * Returned Value:
 *  Returns -1 on error. If it succeeds, it returns a non-negative integer
 *  that is a descriptor for the accepted socket.
 *
 ****************************************************************************/

int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
    struct bes_socket *psock;
    struct bes_socket *newpsock;
    struct file *pfile;
    int ret;
    int newfd;
    int oflags = O_RDWR;

    ret = sockfd_socket(sockfd, &pfile, &psock);
    if (ret != FS_OK) {
        return ret;
    }

    newpsock = fs_heap_zalloc(sizeof(*newpsock));
    if (newpsock == NULL) {
        ret = -ENOMEM;
        return ret;
    }

    ret = psock->intf.si_accept(psock->fd, addr, addrlen);
    if (ret < 0) {
        fs_heap_free(newpsock);
        return ret;
    }

    newpsock->fd = ret;
    sockfd_interface_reg(&newpsock->intf);
    newfd = sockfd_allocate(newpsock, oflags);
    if (newfd < 0) {
        ret = -ENFILE;
        psock->intf.si_close(newpsock->fd);
        fs_heap_free(newpsock);
        return ret;
    }

    return newfd;
}

/****************************************************************************
 * Name: accept4
 *
 * Description:
 *   The accept function is used with connection-based socket types
 *   (SOCK_STREAM, SOCK_SEQPACKET and SOCK_RDM). It extracts the first
 *   connection request on the queue of pending connections, creates a new
 *   connected socket with mostly the same properties as 'sockfd', and
 *   allocates a new socket descriptor for the socket, which is returned. The
 *   newly created socket is no longer in the listening state. The original
 *   socket 'sockfd' is unaffected by this call.  Per file descriptor flags
 *   are not inherited across an accept.
 *
 *   The 'sockfd' argument is a socket descriptor that has been created with
 *   socket(), bound to a local address with bind(), and is listening for
 *   connections after a call to listen().
 *
 *   On return, the 'addr' structure is filled in with the address of the
 *   connecting entity. The 'addrlen' argument initially contains the size
 *   of the structure pointed to by 'addr'; on return it will contain the
 *   actual length of the address returned.
 *
 *   If no pending connections are present on the queue, and the socket is
 *   not marked as non-blocking, accept blocks the caller until a connection
 *   is present. If the socket is marked non-blocking and no pending
 *   connections are present on the queue, accept returns EAGAIN.
 *
 * Input Parameters:
 *   sockfd   The listening socket descriptor
 *   addr     Receives the address of the connecting client
 *   addrlen  Input: allocated size of 'addr',
 *            Return: returned size of 'addr'
 *   flags    The flags used for initialization
 *
 * Returned Value:
 *  Returns -1 on error. If it succeeds, it returns a non-negative integer
 *  that is a descriptor for the accepted socket.
 *
 ****************************************************************************/

int accept4(int sockfd, struct sockaddr *addr, socklen_t *addrlen, int flags)
{
    struct bes_socket *psock;
    struct bes_socket *newpsock;
    struct file *pfile;
    int ret;
    int newfd;

    ret = sockfd_socket(sockfd, &pfile, &psock);
    if (ret != FS_OK) {
        return ret;
    }

    newpsock = fs_heap_zalloc(sizeof(*newpsock));
    if (newpsock == NULL) {
        ret = -ENOMEM;
        return ret;
    }

    ret = psock->intf.si_accept(psock->fd, addr, addrlen);
    if (ret < 0) {
        fs_heap_free(newpsock);
        return ret;
    }

    newpsock->fd = ret;
    sockfd_interface_reg(&newpsock->intf);
    newfd = sockfd_allocate(newpsock, flags);
    if (newfd < 0) {
        ret = -ENFILE;
        psock->intf.si_close(newpsock->fd);
        fs_heap_free(newpsock);
        return ret;
    }

    return newfd;
}

