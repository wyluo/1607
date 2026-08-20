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
#include "mediainfo_id3.h"

/*
	ID3 v1 - 128 bytes at file tail.
*/
int media_info_id3_v1_get_from_evf(evfile_t *file, media_info_id3_v1_t *id3_v1)
{
	id3_v1->total_len = 0;

	return 0;
}

/*
	ID3 v2 - starting from file head.
	  2020-09-27 - find v2 and skip id3 v2

	 1. ID3 v2 header

	  	ID3v2/file identifier   "ID3"  - 3 bytes
	  	ID3v2 version           $03 00 - 2 bytes
	  	ID3v2 flags             %abc00000 - 1 bytes
	  	ID3v2 size              4 * %0xxxxxxx - 4 bytes

	  	$49 44 33 yy yy xx zz zz zz zz - Where yy is less than $FF, xx is the 'flags' byte and zz is less than $80.
*/
static int media_info_id3_v2_parse_head(unsigned char *buff, media_info_id3_v2_t *id3_v2)
{
	id3_v2->total_len = 0;
	if ( (buff[0] == 'I') && (buff[1] == 'D') && (buff[2] == '3') ) {
		id3_v2->version    = buff[3];
		id3_v2->revision   = buff[4];
		id3_v2->unsync     = (buff[5]>>7)&0x1;
		id3_v2->ext_header = (buff[5]>>6)&0x1;
		id3_v2->exp_indi   = (buff[5]>>5)&0x1;
		id3_v2->size       = (buff[6]<<(24-3))|(buff[7]<<(16-2))|(buff[8]<<(8-1))|buff[9];
		id3_v2->total_len = id3_v2->size + 10; // 10 is id3 v2 head length
	}

	return 0;
}

int media_info_id3_v2_get_from_evf(evfile_t *file, media_info_id3_v2_t *id3_v2)
{
	int ret = 0;
	unsigned char head[10];

	ret = evf_fseek(file, 0, SEEK_SET);
	if (ret == 0) {
		ret = evf_fread(head, 1, 10, file);
		if (ret == 10) {
			ret = media_info_id3_v2_parse_head(head, id3_v2);
		}
	}

	return ret;
}
