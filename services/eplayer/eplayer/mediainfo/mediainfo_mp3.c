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
#include "eplatform.h"
#include "mediainfo_mp3.h"

int mediainfo_mp3_quick_guess(evfile_t *file, ep_media_format_t *format)
{
    return -1;
}

int mediainfo_mp3_parse(evfile_t *file, ep_media_info_t *info)
{
    int ret = 0;
    ret = media_info_id3_v2_get_from_evf(file, &info->id3_v2);
    info->format = EP_MEDIA_FMT_MP3;

    evf_fseek(file, info->id3_v2.total_len, SEEK_SET);

    return ret;
}
