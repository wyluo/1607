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

#ifndef __EMEDIAINFO_H__
#define __EMEDIAINFO_H__

#include "evf.h"
#include "mediainfo_id3.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ep_media_format {
    EP_MEDIA_FMT_UNKOWN = 0,
    EP_MEDIA_FMT_DUMP,
    EP_MEDIA_FMT_DUP,
    EP_MEDIA_FMT_MP3,
    EP_MEDIA_FMT_AAC,
    EP_MEDIA_FMT_QTY,
} ep_media_format_t;

typedef struct ep_media_info {
    int bits;
    int channel_num;
    int sample_rate;
    ep_media_format_t format;
    media_info_id3_v2_t id3_v2;
} ep_media_info_t;

typedef int (*ep_media_parser_parse_t)(evfile_t *file, ep_media_info_t *info);
typedef int (*ep_media_parser_quick_guess_t)(evfile_t *file, ep_media_format_t *format);

typedef struct ep_media_parser
{
    const char *suffix;
    ep_media_format_t format;
    ep_media_parser_quick_guess_t quick_guess;
    ep_media_parser_parse_t parse;
} ep_media_parser_t;

int ep_media_info_get_from_evf(evfile_t *file, ep_media_info_t *info);

#ifdef __cplusplus
}
#endif


#endif // __EMEDIAINFO_H__
