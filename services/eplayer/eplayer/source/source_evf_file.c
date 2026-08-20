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
#include <string.h>
#include "evf.h"
#include "source_evf_file.h"

static int evf_file_get_media_info(struct ep_source *source, ep_media_info_t *media_info)
{
    evfile_t *file = source->priv;

    if (file != NULL) {
        return ep_media_info_get_from_evf(file, media_info);
    }

    return -1;
}

static int evf_file_get_data(struct ep_source *source, unsigned char *buff, unsigned int buff_len)
{
    int ret = 0;
    evfile_t *file = source->priv;

    if (file != NULL) {
        ret = evf_fget(buff, 1, buff_len, file);
        if (evf_feof(file) || evf_ferror(file)) {
            ret = 0;
        }
    }

    return ret;
}

static int evf_file_seek(struct ep_source *source, unsigned int offset)
{
    evfile_t *file = source->priv;

    if (file != NULL) {
        return evf_fseek(file, offset, SEEK_SET);
    }

    return 0;
}

static int evf_file_forw(struct ep_source *source, unsigned int len)
{
    evfile_t *file = source->priv;

    if (file != NULL) {
        return evf_fseek(file, len, SEEK_CUR);
    }

    return 0;
}

static unsigned int evf_file_get_offset(struct ep_source *source)
{
    evfile_t *file = source->priv;
    return file->offset;
}

ep_source_t ep_source_evf_file = {
    .get_media_info = evf_file_get_media_info,
    .get_data = evf_file_get_data,
    .seek = evf_file_seek,
    .forw = evf_file_forw,
    .get_offset = evf_file_get_offset,
};
