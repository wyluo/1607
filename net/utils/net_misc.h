/***************************************************************************
 *
 * Copyright 2015-2022 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef _NET_MISC_H_
#define _NET_MISC_H_

#include "stdint.h"
#include "stdbool.h"
#include "stdio.h"

#if !(defined(__NuttX__) && (WIFI_STACK_VER == 2))
#ifndef htons
#ifdef CPU_ARCH_BIG_ENDIAN
#define htons(x) ((uint16_t)(x))
#define ntohs(x) ((uint16_t)(x))
#define htonl(x) ((uint32_t)(x))
#define ntohl(x) ((uint32_t)(x))
#else
#define htons(x) ((uint16_t)((((x) & (uint16_t)0x00ffU) << 8) | (((x) & (uint16_t)0xff00U) >> 8)))
#define ntohs(x) htons(x)
#define htonl(x) ((((x) & (uint32_t)0x000000ffUL) << 24) | \
                  (((x) & (uint32_t)0x0000ff00UL) <<  8) | \
                  (((x) & (uint32_t)0x00ff0000UL) >>  8) | \
                  (((x) & (uint32_t)0xff000000UL) >> 24))
#define ntohl(x) htonl(x)
#endif
#endif
#endif /* __NuttX__ */

#ifndef ETH_ALEN
#define ETH_ALEN 6
#endif

#ifndef SSID_MAX_LEN
#define SSID_MAX_LEN 32
#endif

static inline bool net_is_zero_mac(const uint8_t *addr)
{
    return !(addr[0] | addr[1] | addr[2] | addr[3] | addr[4] | addr[5]);
}

static inline bool net_is_broadcast_mac(const uint8_t *addr)
{
    return (addr[0] & addr[1] & addr[2] & addr[3] & addr[4] & addr[5]) == 0xff;
}

static inline bool net_is_multicast_mac(const uint8_t *addr)
{
    return addr[0] & 0x01;
}

static inline bool net_is_valid_mac(const uint8_t *addr)
{
    return !net_is_zero_mac(addr) && !net_is_multicast_mac(addr);
}

static inline bool net_mac_addr_equal(const uint8_t *addr1,
                                      const uint8_t *addr2)
{
    const uint16_t *a = (const uint16_t *)addr1;
    const uint16_t *b = (const uint16_t *)addr2;

    return ((a[0] ^ b[0]) | (a[1] ^ b[1]) | (a[2] ^ b[2])) == 0;
}

int hexstring2bin(const char *hex, uint8_t *buf, size_t len);
int bin2hexstring(const uint8_t *in, size_t in_len, char *out, size_t out_len);
void str2mac(const char *str, uint8_t *mac);
const char *ssid_generate_txt(const uint8_t *ssid, uint8_t ssid_len);
void ssid_parse_txt(const char *str, uint8_t *ssid, uint8_t *ssid_len);

uint64_t div_u64_rem(uint64_t dividend, uint32_t divisor, uint32_t *remainder);
uint64_t div_u64(uint64_t dividend, uint32_t divisor);

#endif /* _NET_MISC_H_ */
