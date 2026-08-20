/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#ifndef __ESOURCE_H__
#define __ESOURCE_H__

#include "emediainfo.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ep_source;
typedef int (*ep_source_get_media_info_t)(struct ep_source *source, ep_media_info_t *media_info);
typedef int (*ep_decode_intf_get_data_t)(struct ep_source *source, unsigned char *buff, unsigned int buff_len);
typedef int (*ep_decode_intf_seek_t)(struct ep_source *source, unsigned int offset);
typedef int (*ep_decode_intf_forward_t)(struct ep_source *source, unsigned int len);
typedef unsigned int (*ep_decode_intf_get_offset_t)(struct ep_source *source);

typedef struct ep_source {
    ep_source_get_media_info_t get_media_info;
    ep_decode_intf_get_data_t get_data;
    ep_decode_intf_seek_t seek;
    ep_decode_intf_forward_t forw;
    ep_decode_intf_get_offset_t get_offset;
    void *priv;
} ep_source_t;

int ep_source_copy(ep_source_t *dst, ep_source_t *src);

#ifdef __cplusplus
}
#endif


#endif // __ESOURCE_H__
