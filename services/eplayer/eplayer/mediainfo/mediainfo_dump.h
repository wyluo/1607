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

#ifndef __MEDIAINFO_DUMP_H__
#define __MEDIAINFO_DUMP_H__

#include "evf.h"
#include "emediainfo.h"

#ifdef __cplusplus
extern "C" {
#endif

int mediainfo_dump_quick_guess(evfile_t *file, ep_media_format_t *format);
int mediainfo_dump_parse(evfile_t *file, ep_media_info_t *info);

#ifdef __cplusplus
}
#endif


#endif // __MEDIAINFO_DUMP_H__
