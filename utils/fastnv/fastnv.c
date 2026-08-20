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
#include <assert.h>
#include "hal_sleep.h"
#include "besbt.h"
#include "fastnv.h"
#include "crc_c.h"
#include "btalloc.h"
#include "hal_timer.h"
#include "hal_norflash.h"
#include "pmu.h"
#include "tgt_hardware.h"
#include "med_memory.h"

///////////////// internal
#if 0
unsigned int _fastnv_gen_seqno(struct fastnv *fn)
{
#if 0
    unsigned int seqno = 0;
    unsigned int num_of_write_unit = 0;

    num_of_write_unit = ERASE_UNIT_SIZE_IN_BYTES/WRITE_UNIT_SIZE_IN_BYTES;

    seqno = fn->cur_inuse_erase_unit_index*num_of_write_unit
        +fn->cur_inuse_write_unit_index*fn->record_num_per_write_unit
        +fn->cur_inuse_record_index+1;
#else
    unsigned int seqno = 0;
#endif

    return seqno;
}
#endif

unsigned int _fastnv_record_seqno(struct fastnv *fn, unsigned int flash_address)
{
    unsigned char *address = (unsigned char *)flash_address;

    return (address[7]<<24|address[6]<<16|address[5]<<8|address[4]);
}

int _fastnv_is_record_valid(struct fastnv *fn, unsigned int flash_address)
{
    int ret = 0, i = 0;
    unsigned int read_crc = 0;
    unsigned int calc_crc = 0;
    unsigned char *address = (unsigned char *)flash_address;

    for (i = 0; i < fn->internal_record_size_in_bytes; ++i) {
        if (address[i] != 0xFF) {
            break;
        }
    }

    if (i == fn->internal_record_size_in_bytes) {
        return 0;
    }

    // first 4 bytes is crc, so skip them
    calc_crc = crc32_c(0, flash_address+4, fn->internal_record_size_in_bytes-4);

    read_crc = address[3]<<24|address[2]<<16|address[1]<<8|address[0];

    if (calc_crc == read_crc) {
        ret = 1;
    }
    else {
        ret = 0;
    }

    return ret;
}

int _fastnv_fill_record(struct fastnv *fn, unsigned char *data, unsigned char *dest_buff)
{
    int ret = 0;

    unsigned int calc_crc = 0, seqno = fn->cur_inuse_seqno, record_size_in_bytes = fn->record_size_in_bytes;

    memset(dest_buff, 0x0, fn->internal_record_size_in_bytes);

    dest_buff[4] = (seqno)&0xFF;
    dest_buff[5] = (seqno>>8)&0xFF;
    dest_buff[6] = (seqno>>16)&0xFF;
    dest_buff[7] = (seqno>>24)&0xFF;

    dest_buff[8] = (record_size_in_bytes)&0xFF;
    dest_buff[9] = (record_size_in_bytes>>8)&0xFF;
    dest_buff[10] = (record_size_in_bytes>>16)&0xFF;
    dest_buff[11] = (record_size_in_bytes>>24)&0xFF;

    memcpy(dest_buff+12, data, record_size_in_bytes);

    calc_crc = crc32_c(0, dest_buff+4, fn->internal_record_size_in_bytes-4);

    dest_buff[0] = (calc_crc)&0xFF;
    dest_buff[1] = (calc_crc>>8)&0xFF;
    dest_buff[2] = (calc_crc>>16)&0xFF;
    dest_buff[3] = (calc_crc>>24)&0xFF;

    return ret;
}

unsigned int _fastnv_get_record_address(struct fastnv *fn)
{
    return (fn->write_units[fn->cur_inuse_erase_unit_index][fn->cur_inuse_write_unit_index]
            + fn->cur_inuse_record_index*fn->internal_record_size_in_bytes);
}

void _fastnv_erase_unit_counter(struct fastnv *fn)
{
    //if (fn->empty_erase_unit_count >= 2) {
    if (fn->empty_erase_unit_count >= (ERASE_UNIT_COUNTS_MAX/2)) {
        fn->empty_erase_unit_is_enough = 1;
    }
    else {
        fn->empty_erase_unit_is_enough = 0;
    }
}

int _fastnv_is_on_erase_unit_boarder(struct fastnv *fn)
{
    unsigned int num_of_write_unit = 0;

    num_of_write_unit = ERASE_UNIT_SIZE_IN_BYTES/WRITE_UNIT_SIZE_IN_BYTES;

    return ((fn->cur_inuse_record_index == (fn->record_num_per_write_unit-1))
            && (fn->cur_inuse_write_unit_index == (num_of_write_unit-1)));
}

int _fastnv_iter(struct fastnv *fn)
{
    int i = 0, clean = 1;
    unsigned char *record_address = NULL;
    unsigned int total_record_num = 0;
    unsigned int num_of_write_unit = 0;
    unsigned int retry_times = 0;

    num_of_write_unit = ERASE_UNIT_SIZE_IN_BYTES/WRITE_UNIT_SIZE_IN_BYTES;
    total_record_num = ERASE_UNIT_COUNTS_MAX*num_of_write_unit*fn->record_num_per_write_unit;

    TRACE(2,"%s:total_record_num %d", __func__, total_record_num);

_iter_again:

    clean = 1;
    // last record of write unit?
    if (fn->cur_inuse_record_index == (fn->record_num_per_write_unit-1)) {
        if (fn->cur_inuse_write_unit_index == (num_of_write_unit-1)) {
            fn->cur_inuse_write_unit_index = 0;

            if (fn->cur_inuse_erase_unit_index == (ERASE_UNIT_COUNTS_MAX-1))
                fn->cur_inuse_erase_unit_index = 0;
            else
                ++(fn->cur_inuse_erase_unit_index);

            ASSERT(fn->empty_erase_unit_count>=0, "%s:ca 0x%x, inval empty_erase_unit_count!!!", __func__, __builtin_return_address(0));

            --(fn->empty_erase_unit_count);

            _fastnv_erase_unit_counter(fn);
        }
        else {
            ++(fn->cur_inuse_write_unit_index);
        }

        fn->cur_inuse_record_index = 0;
    }
    else {
        ++(fn->cur_inuse_record_index);
    }

#if 1
    record_address = (unsigned char*)(fn->write_units[fn->cur_inuse_erase_unit_index][fn->cur_inuse_write_unit_index]
            +fn->cur_inuse_record_index*fn->internal_record_size_in_bytes);

    // checkout current record is all 0xFF?
    for (int i = 0; i < fn->internal_record_size_in_bytes; ++i) {
        if (record_address[i] != 0xFF) {
            clean = 0;
            break;
        }
    }

    if (clean == 0) {
        TRACE(2,"dirty record found, skip address 0x%x, retry %d times", record_address, retry_times);
        hal_sys_timer_delay(MS_TO_TICKS(1));
#if 1
        DUMP8("%x ", record_address, fn->internal_record_size_in_bytes);
#endif

        if (retry_times >= total_record_num) {
            ASSERT(0, "%s:all flash record are dirty, please fix this!", __func__);
        }

        ++retry_times;
        goto _iter_again;
    }
#endif

    ++(fn->cur_inuse_seqno);

    if (fn->cur_inuse_seqno == RECORD_SEQNO_END) {
        fn->cur_inuse_seqno = RECORD_SEQNO_START;
    }

    TRACE(3,"%s:cur_inuse_seqno %d, cur_inuse_record_index %d",
            __func__, fn->cur_inuse_seqno, fn->cur_inuse_record_index);
    TRACE(3,"%s:cur_inuse_write_unit_index %d, cur_inuse_erase_unit_index %d",
            __func__, fn->cur_inuse_write_unit_index, fn->cur_inuse_erase_unit_index);

    return 0;
}

void _fastnv_daemon_do(struct fastnv *fn, char allow_suspend)
{
    int ret = 0;

    //TRACE(2,"%s:%d", __func__, __LINE__);

    ASSERT((fn->flash_write_suspended==0||fn->flash_erase_suspended==0), "%s:error state both write and erase suspended!", __func__);

    //TRACE(2,"flash_write_suspended %d, flash_erase_suspended %d", fn->flash_write_suspended, fn->flash_erase_suspended);

    if (!(fn->flash_write_suspended == 1
            ||fn->flash_erase_suspended == 1
            ||fn->empty_erase_unit_is_enough == 0))
        return;


    pmu_flash_write_config();

    // continue write
    if ((fn->flash_write_suspended == 1) && (fn->flash_erase_suspended == 0)) {
        ret = hal_norflash_write_resume(HAL_FLASH_ID_0, allow_suspend);
        TRACE(2,"%s:flash write resume ret %d", __func__, ret);
        if (ret == HAL_NORFLASH_OK) {
            fn->flash_write_suspended = 0;

            // iter a proper address, index, ...
            _fastnv_iter(fn);
            _fastnv_fill_record(fn, fn->record_cache, fn->record_buff);
            ret = hal_norflash_write_suspend(HAL_FLASH_ID_0, (uint32_t)_fastnv_get_record_address(fn),
                    fn->record_buff, fn->internal_record_size_in_bytes, allow_suspend);

            if (ret == HAL_NORFLASH_SUSPENDED) {
                fn->flash_write_suspended = 1;
            }
            else {
                fn->flash_write_suspended = 0;
            }
        }
        else if (ret == HAL_NORFLASH_SUSPENDED) {
            fn->flash_write_suspended = 1;
        }
        else {
            ASSERT(0, "func %s:line %d invalid state!", __func__, __LINE__);
        }
    }

    // continue erase
    if ((fn->flash_erase_suspended == 1) && (fn->flash_write_suspended == 0)) {
        ret = hal_norflash_erase_resume(HAL_FLASH_ID_0, allow_suspend);
        TRACE(2,"%s:flash erase resume ret %d", __func__, ret);
        if (ret == HAL_NORFLASH_OK) {
            goto erase_done;
        }
        else if (ret == HAL_NORFLASH_SUSPENDED) {
            fn->flash_erase_suspended = 1;
        }
        else {
            ASSERT(0, "func %s:line %d invalid state!", __func__, __LINE__);
        }
    }

    // try to erase other erase units?
    if (fn->flash_erase_suspended == 0 && fn->flash_write_suspended == 0) {
        if (fn->empty_erase_unit_is_enough == 0) {
            // decide which erase unit to erase, here we choose next erase unit
            unsigned int next_erase_unit_index = fn->prev_erased_unit_index + 1;
            if (next_erase_unit_index >= ERASE_UNIT_COUNTS_MAX) {
                next_erase_unit_index = 0;
            }

            TRACE(2,"cur_inuse_erase_unit_index %d, next_erase_unit_index %d", fn->cur_inuse_erase_unit_index, next_erase_unit_index);

            if (next_erase_unit_index == fn->cur_inuse_erase_unit_index) {
                ++next_erase_unit_index;
                if (next_erase_unit_index >= ERASE_UNIT_COUNTS_MAX) {
                    next_erase_unit_index = 0;
                }
            }

            fn->erasing_unit_index = next_erase_unit_index;
            ret = hal_norflash_erase_suspend(HAL_FLASH_ID_0, (uint32_t)(fn->write_units[fn->erasing_unit_index][0]), ERASE_UNIT_SIZE_IN_BYTES, allow_suspend);
            TRACE(3,"%s:flash erase ret %d, address 0x%x", __func__, ret, fn->write_units[fn->erasing_unit_index][0]);
            if (ret == HAL_NORFLASH_SUSPENDED) {
                fn->flash_erase_suspended = 1;
            }
            else {
                goto erase_done;
            }
        }
    }

    goto _exit_do;

erase_done:

    fn->flash_erase_suspended = 0;
    ++(fn->empty_erase_unit_count);
    fn->prev_erased_unit_index = fn->erasing_unit_index;

    _fastnv_erase_unit_counter(fn);

    // after erase suspend done, we need to check if write is pending
    if (fn->record_cache_pending) {
        fn->record_cache_pending = 0;

        // iter a proper address, index, ...
        _fastnv_iter(fn);
        _fastnv_fill_record(fn, fn->record_cache, fn->record_buff);
        ret = hal_norflash_write_suspend(HAL_FLASH_ID_0, (uint32_t)_fastnv_get_record_address(fn),
                fn->record_buff, fn->internal_record_size_in_bytes, allow_suspend);

        TRACE(2,"%s:flash write ret %d", __func__, ret);

        if (ret == HAL_NORFLASH_SUSPENDED) {
            fn->flash_write_suspended = 1;
        }
        else {
            fn->flash_write_suspended = 0;
        }
    }

    goto _exit_do;

write_done:

    goto _exit_do;

_exit_do:

    pmu_flash_read_config();
}

int fastnv_daemon(struct fastnv *fn, char allow_suspend)
{
    int ret = 0;
    int lock = 0;

    lock = int_lock_global();

    _fastnv_daemon_do(fn, allow_suspend);

    int_unlock_global(lock);

    return 0;
}

int fastnv_write(struct fastnv *fn, unsigned char *buff)
{
    int ret = 0;
    int lock  = 0;

    ASSERT((buff!=NULL), "%s:invalid buff!", __func__);

    TRACE(2,"%s:empty_erase_unit_count %d", __func__, fn->empty_erase_unit_count);
    TRACE(3,"%s:cur_inuse_seqno %d, cur_inuse_record_index %d", __func__, fn->cur_inuse_seqno, fn->cur_inuse_record_index);
    TRACE(3,"%s:cur_inuse_write_unit_index %d, cur_inuse_erase_unit_index %d", __func__, fn->cur_inuse_write_unit_index, fn->cur_inuse_erase_unit_index);

    lock = int_lock_global();

    if (fn->ram_mode == 0) {
        if ((fn->record_cache_pending == 1) || (fn->flash_erase_suspended == 1) || (fn->flash_write_suspended == 1)) {
            memcpy(fn->record_cache, buff, fn->record_size_in_bytes);
            fn->record_cache_pending = 1;
        }
        else {

            // for some reasons, we do not have empty erase unit to write, suspend erase first
            if (fn->empty_erase_unit_count == 0 && _fastnv_is_on_erase_unit_boarder(fn)) {
                _fastnv_daemon_do(fn, 1);
            }

            // if erase pending, also data to write are pending
            // worst case : suspend erase + pending write
            if (fn->flash_erase_suspended == 1) {
                memcpy(fn->record_cache, buff, fn->record_size_in_bytes);
                fn->record_cache_pending = 1;
            }
            // best case : write directly
            else {
                _fastnv_iter(fn);
                _fastnv_fill_record(fn, buff, fn->record_buff);
                ret = hal_norflash_write_suspend(HAL_FLASH_ID_0, (uint32_t)_fastnv_get_record_address(fn),
                        fn->record_buff, fn->internal_record_size_in_bytes, 0);
            }
        }
    }
    else {
        memcpy(fn->record_cache, buff, fn->record_size_in_bytes);
    }

    fn->record_valid = 1;

    int_unlock_global(lock);

    return 0;
}

int fastnv_read(struct fastnv *fn, unsigned char *buff)
{
    int ret = 0;
    int lock = 0;

    ASSERT((buff!=NULL), "%s:invalid buff!", __func__);

    lock = int_lock();

    if (fn->record_valid == 0) {
        ret = 1;
    }
    else {
        if (fn->ram_mode == 0) {
            if ((fn->record_cache_pending == 1) || (fn->flash_write_suspended == 1)) {
                memcpy(buff, fn->record_cache, fn->record_size_in_bytes);
            }
            else {
                memcpy(buff, (void *)(_fastnv_get_record_address(fn)+12), fn->record_size_in_bytes);
            }
        }
        else {
            memcpy(buff, fn->record_cache, fn->record_size_in_bytes);
        }
        ret = 0;
    }

    int_unlock(lock);

    return ret;
}

int fastnv_init(struct fastnv *fn, unsigned int record_size_in_bytes, unsigned int fastnv_flash_address)
{
    int lock = 0;
    unsigned int num_of_write_unit = 0;
    int latest_seq_num = 0, latest_write_unit_index = 0, latest_erase_unit_index = 0, latest_record_address_index = 0;
    int br_latest_seq_num = 0, br_latest_write_unit_index = 0, br_latest_erase_unit_index = 0, br_latest_record_address_index = 0;
    int last_seq_num = 0, last_write_unit_index = 0, last_erase_unit_index = 0, last_record_address_index = 0;

    num_of_write_unit = ERASE_UNIT_SIZE_IN_BYTES/WRITE_UNIT_SIZE_IN_BYTES;

    ASSERT((record_size_in_bytes<=(WRITE_UNIT_SIZE_IN_BYTES-RESEVED_BYTES_IN_RECORD_SPACE)), "%s:invalid record_size_in_bytes %d", __func__, record_size_in_bytes);

    memset(fn, 0, sizeof(struct fastnv));

    fn->record_size_in_bytes = record_size_in_bytes;

    fn->internal_record_size_in_bytes = (record_size_in_bytes+RESEVED_BYTES_IN_RECORD_SPACE);

    // how many records can be store without considering 'write times whthout erasing'
    fn->record_num_per_write_unit = WRITE_UNIT_SIZE_IN_BYTES/(fn->internal_record_size_in_bytes);

    // this records number should NOT be bigger than 'write times whthout erasing'
    if (fn->record_num_per_write_unit > WRITE_TIMES_WITHOUT_ERASING) {
        fn->record_num_per_write_unit = WRITE_TIMES_WITHOUT_ERASING;
    }

    // we should ensure seqno wrap state
    ASSERT((ERASE_UNIT_COUNTS_MAX*num_of_write_unit*fn->record_num_per_write_unit*2<(RECORD_SEQNO_END-RECORD_SEQNO_START)),
            "%s:invalid record num that do NOT match seqno defined!", __func__);

    // fill all write units address, address of first write unit of each erase unit is the address of erase unit
    for (int i = 0; i < ERASE_UNIT_COUNTS_MAX; ++i) {
        for (int j = 0; j < (ERASE_UNIT_SIZE_IN_BYTES/WRITE_UNIT_SIZE_IN_BYTES); ++j) {
            fn->write_units[i][j] = fastnv_flash_address + (i*ERASE_UNIT_SIZE_IN_BYTES) + (j*WRITE_UNIT_SIZE_IN_BYTES);
            //   try to fetch flash data
            for (int k = 0; k < fn->record_num_per_write_unit; ++k) {
                unsigned int record_address = fn->write_units[i][j]+fn->internal_record_size_in_bytes*k;
                TRACE(1,"scan record_address %x", record_address);
                hal_sys_timer_delay(MS_TO_TICKS(1));
                if (_fastnv_is_record_valid(fn, record_address)) {
                    unsigned int seqno = _fastnv_record_seqno(fn, record_address);
                    TRACE(2,"seqno %d, last_seq_num %d", seqno, last_seq_num);
                    hal_sys_timer_delay(MS_TO_TICKS(1));

                    if (last_seq_num != 0) {
                        // found break point
                        if ((seqno - last_seq_num) != 1) {
                            // maybe it is a wrap not break point
                            if ((last_seq_num == (RECORD_SEQNO_END-1)) && (seqno == (RECORD_SEQNO_START))) {
                                TRACE(0,"found wrap, reset var latest_seq_num!");
                                latest_seq_num = 0;
                            }
                            else {
                                ASSERT(br_latest_seq_num==0, "%s:already have a break point!", __func__);
                                TRACE(0,"found break point, save this point!");
                                br_latest_seq_num = last_seq_num;
                                br_latest_erase_unit_index = last_erase_unit_index;
                                br_latest_write_unit_index = last_write_unit_index;
                                br_latest_record_address_index = last_record_address_index;
                            }
                        }
                    }

                    last_seq_num = seqno;
                    last_erase_unit_index = i;
                    last_write_unit_index = j;
                    last_record_address_index = k;

                    // found bigger seqno
                    if (seqno > latest_seq_num) {
                        latest_seq_num = seqno;
                        latest_erase_unit_index = i;
                        latest_write_unit_index = j;
                        latest_record_address_index = k;
                    }
                }
            }
        }
    }

    TRACE(3,"%s:latest_seq_num %d, latest_record_address_index %d",
            __func__, latest_seq_num, latest_record_address_index);
    TRACE(2,"latest_write_unit_index %d, latest_erase_unit_index %d",
            latest_write_unit_index, latest_erase_unit_index);

        hal_sys_timer_delay(MS_TO_TICKS(1));
    TRACE(3,"%s:br_latest_seq_num %d, br_latest_record_address_index %d",
            __func__, br_latest_seq_num, br_latest_record_address_index);
    TRACE(2,"br_latest_write_unit_index %d, br_latest_erase_unit_index %d",
            br_latest_write_unit_index, br_latest_erase_unit_index);
        hal_sys_timer_delay(MS_TO_TICKS(1));

    lock = int_lock_global();
    if (br_latest_seq_num != 0) {
        fn->cur_inuse_seqno  = br_latest_seq_num;
        fn->cur_inuse_record_index = br_latest_record_address_index;
        fn->cur_inuse_write_unit_index = br_latest_write_unit_index;
        fn->cur_inuse_erase_unit_index = br_latest_erase_unit_index;
        fn->prev_erased_unit_index = br_latest_erase_unit_index;
        fn->record_valid = 1;
        _fastnv_daemon_do(fn, 0);
    }
    else if (latest_seq_num != 0) {
        fn->cur_inuse_seqno  = latest_seq_num;
        fn->cur_inuse_record_index = latest_record_address_index;
        fn->cur_inuse_write_unit_index = latest_write_unit_index;
        fn->cur_inuse_erase_unit_index = latest_erase_unit_index;
        fn->prev_erased_unit_index = latest_erase_unit_index;
        fn->record_valid = 1;
        _fastnv_daemon_do(fn, 0);
    }
    else {
        fn->prev_erased_unit_index = 1;
        fn->cur_inuse_erase_unit_index = 1;
        // we have at least one erase unit to write after this function
        _fastnv_daemon_do(fn, 0);
        fn->cur_inuse_seqno = RECORD_SEQNO_START;
        fn->cur_inuse_erase_unit_index = 0;
        fn->cur_inuse_write_unit_index = 0;
        fn->cur_inuse_record_index = 0;
        fn->record_valid = 0;
    }
    int_unlock_global(lock);

    return 0;
}

int fastnv_deinit(struct fastnv *fn)
{
    return 0;
}
