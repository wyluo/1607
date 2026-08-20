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

#include "hal_trace.h"
#include <stdlib.h>
#include <string.h>

#include "inner_debug.h"
#include "xtlv.h"
#include "xmemory.h"

void xtlv_dump(XTLV *tlv)
{
    int tag = tlv->tag;
    int xtlv_len = MATH_NTOHS(tlv->len);
    log_i("tag:%x", tag);
    log_i("xtlv_len:%d", xtlv_len);
    HEX_CHAR_DUMP("value", (uint8_t *)tlv->value, xtlv_len);
}

void pkg_dump(xpkg_t *pkg, int pkg_len)
{
    // HEX_CHAR_DUMP("pkg", (uint8_t*)pkg, pkg_len);
    log_i("type:%x", pkg->header.type);
    log_i("xtlv_count:%d", pkg->header.xtlv_count);
    log_i("body_len:%d", MATH_NTOHL(pkg->header.bodylen));

    uint8_t *ptr = (uint8_t *)pkg->body;
    int xtlv_len;
    int i;
    for (i = 0; i < pkg->header.xtlv_count; i++) {
        XTLV *tmp = (XTLV *)ptr;
        xtlv_dump(tmp);
        xtlv_len = MATH_NTOHS(tmp->len) + sizeof(XTLV);
        ptr = ptr + xtlv_len;
    }
}

XTLV *xtlv_get(uint8_t tag, uint8_t *data, int datalen)
{
    int tlvlen = sizeof(XTLV) + datalen;
    XTLV *tlv = (XTLV *)xmemory_malloc(tlvlen);
    CHECK_RET_RETURN(!tlv, NULL, "xmemory_malloc");
    memset(tlv, 0, tlvlen);
    tlv->len = MATH_HTONS(datalen);
    tlv->tag = tag;
    memcpy(tlv->value, data, datalen);
    return tlv;
}

int xtlv_get_tlvs_sum(XTLV **tlvs, int xtlv_count)
{
    int bodylen = 0;
    for (int i = 0; i < xtlv_count; i++) {
        XTLV *tlv = tlvs[i];
        bodylen += sizeof(XTLV) + MATH_NTOHS(tlv->len);
    }
    // dprt("bodylen %d", bodylen);
    return bodylen;
}

xpkg_t *xtlv_get_pkg(int type, XTLV **tlvs, int xtlv_count, int *outlen)
{
    int bodylen = xtlv_get_tlvs_sum(tlvs, xtlv_count);
    xpkg_t *pkg = NULL;
    int pkg_len = bodylen + sizeof(xpkg_t);
    pkg = (xpkg_t *)xmemory_malloc(pkg_len);
    CHECK_RET_RETURN(!pkg, NULL, "xmemory_malloc");
    // TRACE(0, "len:%d", bodylen);
    INIT_HEADER(pkg->header, type, xtlv_count, bodylen);
    int offset = 0;
    for (int i = 0; i < xtlv_count; i++) {
        XTLV *tlv = tlvs[i];
        int tlvlen = sizeof(XTLV) + MATH_NTOHS(tlv->len);
        memcpy(pkg->body + offset, tlv, tlvlen);
        offset += tlvlen;
    }
    *outlen = pkg_len;
    return pkg;
}

int pkg_get_xtlv_count(xpkg_t *pkg)
{
    return pkg->header.xtlv_count;
}

XTLV *pkg_get_xtlv(xpkg_t *pkg, int index)
{
    int xtlv_len;
    XTLV *tlv = (XTLV *)pkg->body;
    int ret = -1;
    for (int i = 0; i < pkg->header.xtlv_count; i++) {
        if (i == index) {
            ret = 0;
            break;
        }
        xtlv_len = MATH_NTOHS(tlv->len) + sizeof(XTLV);
        tlv = (XTLV *)((uint8_t *)tlv + xtlv_len);
    }

    if (ret == 0) {
        return tlv;
    } else {
        return NULL;
    }
}
