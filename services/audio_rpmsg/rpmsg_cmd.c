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

#include "xtlv.h"
#include "inner_debug.h"
#include "rpmsg_cmd.h"

int rpmsg_cmd_get_dir(uint8_t *buf, int len)
{
    xpkg_t *pkg = (xpkg_t *)buf;
    int xtlv_count = pkg_get_xtlv_count(pkg);
    dprt("xtlv_count:%d", xtlv_count);
    for (int i = 0; i < xtlv_count; i++) {
        XTLV *tlv = pkg_get_xtlv(pkg, i);
        if (tlv->tag == BES_SND_RPMSG_XTLV_TAG_DIR) {
            // int len = MATH_NTOHS(tlv->len);
            int value = *(int *)(tlv->value);
            return value;
        }
    }
    return -1;
}

void *rpmsg_cmd_get_hw_param(uint8_t *buf, int len)
{
    xpkg_t *pkg = (xpkg_t *)buf;
    int xtlv_count = pkg_get_xtlv_count(pkg);
    dprt("xtlv_count:%d", xtlv_count);
    for (int i = 0; i < xtlv_count; i++) {
        XTLV *tlv = pkg_get_xtlv(pkg, i);
        if (tlv->tag == BES_SND_RPMSG_XTLV_TAG_HW_PARAM) {
            return tlv->value;
        }
    }
    return NULL;
}

int rpmsg_cmd_get_trigger(uint8_t *buf, int len)
{
    xpkg_t *pkg = (xpkg_t *)buf;
    int xtlv_count = pkg_get_xtlv_count(pkg);
    dprt("xtlv_count:%d", xtlv_count);
    for (int i = 0; i < xtlv_count; i++) {
        XTLV *tlv = pkg_get_xtlv(pkg, i);
        if (tlv->tag == BES_SND_RPMSG_XTLV_TAG_TRIGGER) {
            int value = *(int *)(tlv->value);
            return value;
        }
    }
    return -1;
}

int rpmsg_cmd_get_vol_param(uint8_t *buf, int len)
{
    xpkg_t *pkg = (xpkg_t *)buf;
    int xtlv_count = pkg_get_xtlv_count(pkg);
    dprt("xtlv_count:%d", xtlv_count);
    for (int i = 0; i < xtlv_count; i++) {
        XTLV *tlv = pkg_get_xtlv(pkg, i);
        if (tlv->tag == BES_SND_RPMSG_XTLV_TAG_SET_VOL) {
            // int len = MATH_NTOHS(tlv->len);
            int value = *(int *)(tlv->value);
            return value;
        }
    }
    return -1;
}
