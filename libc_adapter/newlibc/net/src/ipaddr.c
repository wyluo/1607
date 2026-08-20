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

#define _MACHINE_BITS_TYPES_H   1
#define _NET_BITS_TYPES_H       1

#define __NEED_u32_t
#define __NEED_u8_t

#include <arpa/inet.h>
#include <bits/types.h>
#include <bits/sockaddr.h>
#include <netinet/in.h>

// #define LWIP_HDR_OPT_H  1
// #define LWIP_HDR_DEF_H  1
// #define LWIP_IPV4       1
#include "lwip/ip_addr.h"
// #include "lwip/ip6_addr.h"

/* Convert Internet host address from numbers-and-dots notation in CP
   into binary data in network byte order.  */
#if 0
static struct in_addr addr;
in_addr_t inet_addr (const char *__cp)
{
    return ipaddr_addr(__cp);
}

/* Return the local host address part of the Internet address in IN.  */
in_addr_t inet_lnaof (struct in_addr __in)
{
    return 0;
}

/* Make Internet host address in network byte order by combining the
   network number NET with the local address HOST.  */
struct in_addr inet_makeaddr (in_addr_t __net, in_addr_t __host)
{
    return addr;
}

/* Return network number part of the Internet address IN.  */
in_addr_t inet_netof (struct in_addr __in)
{
    return 0;
}

/* Extract the network number in network byte order from the address
   in numbers-and-dots natation starting at CP.  */
in_addr_t inet_network (const char *__cp)
{
    return 0;
}

/* Convert from presentation format of an Internet number in buffer
   starting at CP to the binary network format and store result for
   interface type AF in buffer starting at BUF.  */
int inet_pton (int __af, const char *__restrict __cp, void *__restrict __buf)
{
    return 0;
}

/* Convert a Internet address in binary network format for interface
   type AF in buffer starting at CP to presentation form and place
   result in buffer of length LEN astarting at BUF.  */
const char *inet_ntop (int __af, const void *__restrict __cp, char *__restrict __buf, socklen_t __len)
{
    return NULL;
}


/* Format a network number NET into presentation format and place result
   in buffer starting at BUF with length of LEN bytes.  */
char *inet_neta (in_addr_t __net, char *__buf, size_t __len)
{
    return NULL;
}

/* Convert network number for interface type AF in buffer starting at
   CP to presentation format.  The result will specifiy BITS bits of
   the number.  */
char *inet_net_ntop (int __af, const void *__cp, int __bits,
                char *__buf, size_t __len)
{
    return NULL;
}

/* Convert network number for interface type AF from presentation in
   buffer starting at CP to network format and store result int
   buffer starting at BUF of size LEN.  */
int inet_net_pton (int __af, const char *__cp,
              void *__buf, size_t __len)
{
    return 0;
}

/* Convert ASCII representation in hexadecimal form of the Internet
   address to binary form and place result in buffer of length LEN
   starting at BUF.  */
unsigned int inet_nsap_addr (const char *__cp,
                    unsigned char *__buf, int __len)
{
    return 0;
}

/* Convert internet address in binary form in LEN bytes starting at CP
   a presentation form and place result in BUF.  */
char *inet_nsap_ntoa (int __len, const unsigned char *__cp,
                 char *__buf)
{
    return NULL;
}
#endif
char *inet_ntoa_r(const struct in_addr addr, char *buf, ...)
{
    return ip4addr_ntoa_r((const ip4_addr_t*)&(addr), buf, sizeof(buf));
}

/* Convert Internet host address from numbers-and-dots notation in CP
   into binary data and store the result in the structure INP.  */
int inet_aton (const char *__cp, struct in_addr *__inp)
{
    return ip4addr_aton(__cp, (ip4_addr_t*)__inp);
}


/* Convert Internet number in IN to ASCII representation.  The return value
   is a pointer to an internal array containing the string.  */
char *inet_ntoa (struct in_addr __in)
{
    return ip4addr_ntoa((const ip4_addr_t*)&(__in));
}
