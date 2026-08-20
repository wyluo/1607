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
#include "source_mem.h"

unsigned int mem_buff_offset = 0;

static int mem_get_media_info(struct ep_source *source, ep_media_info_t *media_info)
{
	media_info->format = EP_MEDIA_FMT_MP3;
	
	return 0;
}

static int mem_get_data(struct ep_source *source, unsigned char *buff, unsigned int buff_len)
{
    unsigned char *mem_buff = source->priv;
	
	memcpy(buff, mem_buff + mem_buff_offset, buff_len);

    return buff_len;
}

static int mem_seek(struct ep_source *source, unsigned int offset)
{
    return 0;
}

static int mem_forw(struct ep_source *source, unsigned int len)
{
	mem_buff_offset += len;
    return 0;
}

ep_source_t ep_source_mem = {
    .get_media_info = mem_get_media_info,
    .get_data = mem_get_data,
    .seek = mem_seek,
    .forw = mem_forw,
};
