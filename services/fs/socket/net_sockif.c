/****************************************************************************
 * fs/socket/net_sockif.c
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

#include "net_sockif.h"
#include "plat_types.h"
#include "string.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: sockfd_interface_reg
 *
 * Description:
 *   reg lwip interface
 *
 ****************************************************************************/

int sockfd_interface_reg(struct bes_sock_intf_s *intf)
{
    memset(intf, 0x00, sizeof(struct bes_sock_intf_s));
    intf->si_accept       = lwip_accept;
    intf->si_bind         = lwip_bind;
    intf->si_shutdown     = lwip_shutdown;
    intf->si_getpeername  = lwip_getpeername;
    intf->si_getsockname  = lwip_getsockname;
    intf->si_setsockopt   = lwip_setsockopt;
    intf->si_getsockopt   = lwip_getsockopt;
    intf->si_connect      = lwip_connect;
    intf->si_listen       = lwip_listen;
    intf->si_recv         = lwip_recv;
    intf->si_recvfrom     = lwip_recvfrom;
    intf->si_send         = lwip_send;
    intf->si_sendmsg      = lwip_sendmsg;
    intf->si_sendto       = lwip_sendto;
    intf->si_socket       = lwip_socket;
    intf->si_select       = lwip_select;
    intf->si_ioctl        = lwip_ioctl;
    intf->si_read         = lwip_read;
    intf->si_write        = lwip_write;
    intf->si_writev       = lwip_writev;
    intf->si_close        = lwip_close;
    intf->si_fcntl        = lwip_fcntl;
    intf->si_recvmsg      = lwip_recvmsg;
    intf->si_poll         = lwip_poll;
    return 0;
}

