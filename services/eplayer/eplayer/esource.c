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
#include "esource.h"

int ep_source_copy(ep_source_t *dst, ep_source_t *src)
{
    dst->get_media_info = src->get_media_info;
    dst->get_data = src->get_data;
    dst->seek = src->seek;
    dst->forw = src->forw;
    dst->get_offset = src->get_offset;

    return 0;
}
