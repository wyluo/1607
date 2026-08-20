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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "eplatform.h"
#include "emediainfo.h"

#include "mediainfo_mp3.h"
#include "mediainfo_dump.h"

static ep_media_parser_t media_parsers[] = {
    { ".mp3", EP_MEDIA_FMT_MP3, mediainfo_mp3_quick_guess, mediainfo_mp3_parse },
    { ".dump", EP_MEDIA_FMT_DUMP, mediainfo_dump_quick_guess, mediainfo_dump_parse },
    { ".dup", EP_MEDIA_FMT_DUMP, mediainfo_dump_quick_guess, mediainfo_dump_parse },
};

static ep_media_format_t detect_filename_suffix(const char *filename, ep_media_parser_t **parser_got)
{
    int i = 0, c = 0;
    char *index = NULL;
    ep_media_parser_t *parser = NULL;

    index = strrchr(filename, '.');
    if (index == NULL) {
        return EP_MEDIA_FMT_UNKOWN;
    }

    c = sizeof(media_parsers)/sizeof(ep_media_parser_t);
    for (i = 0; i < c; ++i) {
        parser = &media_parsers[i];

        if (memcmp(parser->suffix, index, strlen(parser->suffix)) == 0) {
            if (parser_got != NULL)
                *parser_got = parser;
            return parser->format;
        }
    }

    return EP_MEDIA_FMT_UNKOWN;
}

int ep_media_info_get_from_evf(evfile_t *file, ep_media_info_t *info)
{
    int ret = -1;
    ep_media_parser_t *parser = NULL;
    // from suffix
    if (detect_filename_suffix(file->filename, &parser) != EP_MEDIA_FMT_UNKOWN) {
        if (parser->parse(file, info) == 0) {
            ret = 0;
            goto _ret;
        }
    }

    // quick guess
    // scan one by one

_ret:
    return ret;
}
