/*
* Copyright 2015-2024 BES.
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
* Date: 2024-01-19
*/

#ifndef _XXTLV_H_
#define _XXTLV_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdio.h>

#define MATH_HTONS(x) ((uint16_t)((((x) & (uint16_t)0x00ffU) << 8) | (((x) & (uint16_t)0xff00U) >> 8)))
#define MATH_NTOHS(x) MATH_HTONS(x)
#define MATH_HTONL(x) ((((x) & (uint32_t)0x000000ffUL) << 24) | \
                       (((x) & (uint32_t)0x0000ff00UL) << 8) |  \
                       (((x) & (uint32_t)0x00ff0000UL) >> 8) |  \
                       (((x) & (uint32_t)0xff000000UL) >> 24))
#define MATH_NTOHL(x) MATH_HTONL(x)

typedef struct { // 10 bytes
    uint32_t magic;
    uint8_t type;
    uint8_t xtlv_count;
    uint32_t bodylen;
} __attribute__((packed)) cmd_header_t;

typedef struct { // 3 bytes
    uint8_t tag;
    uint16_t len;
    uint8_t value[0];
} __attribute__((packed)) XTLV;

typedef struct {
    cmd_header_t header;
    uint8_t body[0];
} __attribute__((packed)) xpkg_t;

#define XTLV_MAGIC 0x20220629
#define INIT_HEADER(header, cmd, count, body)     \
    do {                                          \
        memset(&header, 0, sizeof(cmd_header_t)); \
        header.magic = XTLV_MAGIC;                \
        header.type = cmd;                        \
        header.xtlv_count = count;                \
        header.bodylen = MATH_HTONL(body);        \
    } while (0)

XTLV *xtlv_get(uint8_t tag, uint8_t *data, int datalen);
int xtlv_get_tlvs_sum(XTLV **tlvs, int xtlv_count);
xpkg_t *xtlv_get_pkg(int type, XTLV **tlvs, int xtlv_count, int *outlen);

int pkg_get_xtlv_count(xpkg_t *pkg);
XTLV *pkg_get_xtlv(xpkg_t *pkg, int index);
void xtlv_dump(XTLV *tlv);
void xpkg_dump(xpkg_t *pkg, int pkg_len);

#ifdef __cplusplus
}
#endif

#endif // _XTLV_H_
