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
#include "plat_addr_map.h"
#include "hal_trace.h"
#include "cmsis_os2.h"

#ifndef PSRAMFS_BASE
#define PSRAMFS_BASE            (PSRAM_NC_BASE + PSRAMFS_OFFSET)
#endif
#ifdef FS_LOAD_FROM_FLASH
#ifndef FLASHFS_BASE
#error "no config FLASHFS_BASE"
#endif
#ifndef FLASHFS_SIZE
#error "no config FLASHFS_SIZE"
#endif
#else
extern uint32_t __fs_bin_start[];
extern uint32_t __fs_bin_end[];
#endif /* FS_LOAD_FROM_FLASH */

#if DUMP_PSRAM_BUF_EN
static void dump_buf(uint8_t *buf, uint32_t size)
{
    uint32_t remain_len = size;
    uint32_t offset = 0;
    uint32_t dump_len = 16;

    while (remain_len) {
        dump_len = 16;
        dump_len = dump_len > remain_len ? remain_len : dump_len;
        hal_trace_dump("0x%02x ", 1, dump_len, buf + offset);
        offset += dump_len;
        remain_len -= dump_len;
        osDelay(1);
    }
}
#endif

#ifdef LZMA_DECOMP_EN
//extern void dsp_code_decom(int inbuf, int in_size, unsigned char *outbuf);
extern int dsp_code_decom (unsigned char *outStream, unsigned int *uncompressedSize,
                unsigned char *inStream,  unsigned int  length);
#endif

void load_fs_bin_temple(uint32_t fs_entry, uint32_t fs_bin_start, uint32_t fs_remains)
{
    TRACE(0, "fs load start fs_entry:%p __fs_bin_start:%p fs_remains:%d",(void *)fs_entry, (void *)fs_bin_start,fs_remains);
#ifdef LZMA_DECOMP_EN
    unsigned int uncompressed_size;
    int ret = dsp_code_decom ((unsigned char *)fs_entry, &uncompressed_size, (unsigned char *)fs_bin_start, fs_remains);
    if (ret != 0) {
        TRACE(2|TR_ATTR_IMM, "%s:%d fs decompress FAIL!", __FUNCTION__, __LINE__);
        return;
    }
    TRACE(0, "fs decompress end");
#else
    memcpy((unsigned char *)fs_entry, (unsigned char *)fs_bin_start, fs_remains);
    TRACE(0, "fs load end");
#endif
#if DUMP_PSRAM_BUF_EN
    dump_buf((uint8_t *)fs_entry,(uint32_t)fs_remains);
#endif
}

void load_fs_bin(void)
{
#ifdef FS_LOAD_FROM_FLASH
    load_fs_bin_temple(PSRAMFS_BASE, FLASHFS_BASE, FLASHFS_SIZE);
#else
    load_fs_bin_temple(PSRAMFS_BASE, __fs_bin_start, (__fs_bin_end - __fs_bin_start));
#endif /* FS_LOAD_FROM_FLASH */
}
