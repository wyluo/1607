/****************************************************************************
 * fs/socket/net_sockif.h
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

#ifndef __INCLUDE_BES_AOS_NET_SOCKIF_H__
#define __INCLUDE_BES_AOS_NET_SOCKIF_H__

/****************************************************************************
 * Included Files
 ****************************************************************************/
#include "plat_types.h"
#include "socket_types.h"
#include "fs/stat.h"
#include "fs/fs.h"

/******************************************************************************
 * Public Type Definitions
 ******************************************************************************/

typedef int (*si_accept_callback)(int s, struct sockaddr *addr, socklen_t *addrlen);
typedef int (*si_bind_callback)(int s, const struct sockaddr *name, socklen_t namelen);
typedef int (*si_shutdown_callback)(int s, int how);
typedef int (*si_getpeername_callback)(int s, struct sockaddr *name, socklen_t *namelen);
typedef int (*si_getsockname_callback)(int s, struct sockaddr *name, socklen_t *namelen);
typedef int (*si_setsockopt_callback)(int s, int level, int optname, const void *optval, socklen_t optlen);
typedef int (*si_getsockopt_callback)(int s, int level, int optname, void *optval, socklen_t *optlen);
typedef int (*si_connect_callback)(int s, const struct sockaddr *name, socklen_t namelen);
typedef int (*si_listen_callback)(int s, int backlog);
typedef int (*si_recv_calllback)(int s, void *mem, size_t len, int flags);
typedef int (*si_recvfrom_callback)(int s, void *mem, size_t len, int flags, struct sockaddr *from, socklen_t *fromlen);
typedef int (*si_send_callback)(int s, const void *dataptr, size_t size, int flags);
typedef int (*si_sendmsg_callback)(int s, const struct msghdr *message, int flags);
typedef int (*si_sendto_callback)(int s, const void *dataptr, size_t size, int flags, const struct sockaddr *to, socklen_t tolen);
typedef int (*si_socket_callback)(int domain, int type, int protocol);
typedef int (*si_select_callback)(int maxfdp1, fd_set *readset, fd_set *writeset, fd_set *exceptset, struct timeval *timeout);
typedef int (*si_ioctl_callback)(int s, long cmd, void *argp);
typedef int (*si_read_callback)(int s, void *mem, size_t len);
typedef int (*si_write_callback)(int s, const void *dataptr, size_t size);
typedef int (*si_writev_callback)(int s, const struct iovec *iov, int iovcnt);
typedef int (*si_close_callback)(int s);
typedef int (*si_fcntl_callback)(int s, int cmd, int val);
typedef int (*si_recvmsg_callback)(int s, struct msghdr *message, int flags);
typedef int (*si_poll_callback)(struct pollfd *fds, nfds_t nfds, int timeout);

struct bes_sock_intf_s {
    si_accept_callback      si_accept;
    si_bind_callback        si_bind;
    si_shutdown_callback    si_shutdown;
    si_getpeername_callback si_getpeername;
    si_getsockname_callback si_getsockname;
    si_setsockopt_callback  si_setsockopt;
    si_getsockopt_callback  si_getsockopt;
    si_connect_callback     si_connect;
    si_listen_callback      si_listen;
    si_recv_calllback       si_recv;
    si_recvfrom_callback    si_recvfrom;
    si_send_callback        si_send;
    si_sendmsg_callback     si_sendmsg;
    si_sendto_callback      si_sendto;
    si_socket_callback      si_socket;
    si_select_callback      si_select;
    si_ioctl_callback       si_ioctl;
    si_read_callback        si_read;
    si_write_callback       si_write;
    si_writev_callback      si_writev;
    si_close_callback       si_close;
    si_fcntl_callback       si_fcntl;
    si_recvmsg_callback     si_recvmsg;
    si_poll_callback        si_poll;
};

struct bes_socket {
    int fd;                      //socket fd from lwip
    struct bes_sock_intf_s intf; //reg lwip intf
};

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * Public Function Prototypes
 ******************************************************************************/
int sockfd_interface_reg(struct bes_sock_intf_s *intf);
int sockfd_stat(struct bes_socket *psock, struct stat *buf);
int sockfd_socket(int sockfd, struct file **filep, struct bes_socket **socketp);
int sockfd_allocate(struct bes_socket *psock, int oflags);
struct bes_socket *file_socket(struct file *filep);

#ifdef __cplusplus
}
#endif

#endif
