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

#ifndef __MEDIAINFO_ID3_H__
#define __MEDIAINFO_ID3_H__

#include "evf.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	int total_len;
} media_info_id3_v1_t;

typedef struct {
	char version;
	char revision;
	char unsync:1;
	char ext_header:1;
	char exp_indi:1;
	unsigned int size;
	unsigned int total_len;
} media_info_id3_v2_t;

int media_info_id3_v1_get_from_evf(evfile_t *file, media_info_id3_v1_t *id3_v1);
int media_info_id3_v2_get_from_evf(evfile_t *file, media_info_id3_v2_t *id3_v2);

#ifdef __cplusplus
}
#endif


#endif // __MEDIAINFO_ID3_H__
