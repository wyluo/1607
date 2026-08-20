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
#ifndef __FASTNV_H__
#define __FASTNV_H__

#ifdef __cplusplus
extern "C" {
#endif

/* ### goal to achieve ### */
/* make 'data lose rate in case of power lose' as low as possiple */

/* ### things to know ### */
/*     do not do erasing before writing, we use erased page */
/*         assuming system have enough idle time to erase backup blank page */
/*     writing only part of flash */
/*         assuming no harm on flash, we need keep times of writing without erasing */
/*         assuming other place will be keep while writing one place */

/* ### usage ### */
/* 0. define flash section in link script and var __fastnv_start */
/* extern uint32_t __fastnv_start[]; */
/* 1. fastnv_init(&fn, 64, (unsigned int)__fastnv_start); init fastnv */
/* 2. fastnv_daemon(&fn, 1); idle or fast daemon call to gc */

/* ### TODO ### */
/* 1. all bad record (not FF) - changed to ram mode? */

#define ERASE_UNIT_SIZE_IN_BYTES (4096) /* always is a flash sector/block */
#define WRITE_UNIT_SIZE_IN_BYTES (256) /* always is a flash page */
#define WRITE_TIMES_WITHOUT_ERASING (2) /* 6 times in fact, we need a align number for write unit size */
#define RESEVED_BYTES_IN_RECORD_SPACE (4+4+4) /* 4 bytes for crc, 4 bytes for sequence number, 4 for real record size */

#define ERASE_UNIT_COUNTS_MAX (2)

#define RECORD_SEQNO_START (100)
#define RECORD_SEQNO_END (230)

#if ((ERASE_UNIT_SIZE_IN_BYTES%WRITE_UNIT_SIZE_IN_BYTES)!=0)
#error "ERASE_UNIT_SIZE_IN_BYTES%WRITE_UNIT_SIZE_IN_BYTES != 0!!!!!!!!!"
#endif

struct fastnv {
    unsigned int cur_inuse_seqno;
    unsigned int cur_inuse_record_index;
    unsigned int cur_inuse_write_unit_index;
    unsigned int cur_inuse_erase_unit_index;

    unsigned int record_size_in_bytes;
    unsigned int internal_record_size_in_bytes;
    unsigned int record_num_per_write_unit;

    char flash_write_suspended;
    char flash_erase_suspended;
    char empty_erase_unit_is_enough;
    unsigned int erasing_unit_index;
    unsigned int prev_erased_unit_index;
    int empty_erase_unit_count;

    char ram_mode;
    char record_valid;
    unsigned char record_buff[WRITE_UNIT_SIZE_IN_BYTES];
    char record_cache_pending;
    unsigned char record_cache[WRITE_UNIT_SIZE_IN_BYTES];
    unsigned int write_units[ERASE_UNIT_COUNTS_MAX][ERASE_UNIT_SIZE_IN_BYTES/WRITE_UNIT_SIZE_IN_BYTES];
};

/* should be called in proper place, call it in high priority thread (can be interupted) if you want this process as fast as possible */
int fastnv_daemon(struct fastnv *fn, char allow_suspend);

/* write data block */
int fastnv_write(struct fastnv *fn, unsigned char *buff);

/* read data block */
int fastnv_read(struct fastnv *fn, unsigned char *buff);

/* called one time while system boot up */
int fastnv_init(struct fastnv *fn, unsigned int record_size_in_bytes, unsigned int fastnv_flash_address);

/* called one time while system shutdown */
int fastnv_deinit(struct fastnv *fn); 

#ifdef __cplusplus
}
#endif

#endif /* __FASTNV_H__ */
