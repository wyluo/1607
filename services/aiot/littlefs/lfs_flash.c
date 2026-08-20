/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <string.h>
#include <stdlib.h>
#include "lfs_flash.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_norflash.h"
#include "ana/pmu.h"

#define NORFLASH_API_WRAP(x)    x

#define FLASH_PAGE_SIZE_IN_BYTES 256

extern const hal_logic_partition_t hal_partitions[];

typedef struct
{
    char *bin_name;
    hal_partition_t partition;
} user_writeable_flash_info;

user_writeable_flash_info user_writeable_partitions[] =
{
    // {"boot_info",  HAL_PARTITION_PARAMETER_1},
    {"littlefs",   HAL_PARTITION_LITTLEFS},
    // {"KV",         HAL_PARTITION_PARAMETER_2}
};

int bes_check_user_write_flash_addr(const uint32_t addr, const uint32_t size)
{
    hal_logic_partition_t info;
    int32_t ret = -1;
    int32_t index = 0;

    for (index = 0; index < sizeof(user_writeable_partitions) / sizeof(user_writeable_partitions[0]); index ++) {
        if (hal_flash_info_get(user_writeable_partitions[index].partition, &info) != 0) {
            TRACE(0,"hal_flash_info_get fail\n");
            break;
        }
        if ((info.partition_start_addr <= addr) && ((addr + size) <= (info.partition_start_addr + info.partition_length) )) {
            ret = 0;
            break;
        }
    }

    return ret;
}

osMutexId mutexRw = NULL;
osMutexDef_t os_mutex_def_rw;
void osMutexWaitRw(void)
{
    if(mutexRw == NULL)
        mutexRw = osMutexCreate(&os_mutex_def_rw);

    osMutexWait(mutexRw, osWaitForever);
}

void osMutexReleaseRw(void)
{
    if(mutexRw != NULL)
        osMutexRelease(mutexRw);
}

void * my_memcpy(void *dst, void *src, size_t num)
{
    int offset1 = (4 - ((uint32_t)dst & 3)) & 3;
    int offset2 = (4 - ((uint32_t)src & 3)) & 3;

    if(offset1 != offset2) {
        return memcpy(dst, src, num);
    }

    int wordnum = num > offset1 ? (num - offset1) /8 : 0;
    int slice = num > offset1 ? (num-offset1) % 8 : 0;
    char *pdst = (char *)dst;
    char *psrc = (char *)src;
    long long * pintsrc;
    long long * pintdst;

    while(offset1--) {
        *pdst++ = *psrc++;
    }

    pintdst = (long long*)pdst;
    pintsrc = (long long*)psrc;
    while(wordnum--) {
        *pintdst++ = *pintsrc++;
    }

    pdst = (char*)pintdst;
    psrc = (char*)pintsrc;
    while(slice--) {
        *pdst++ = *psrc++;
    }

    return dst;
}

int bes_hal_flash_read(const uint32_t addr, uint8_t *dst, const uint32_t size)
{
    int ret = 0;
    volatile char *flashPointer = NULL;

    if(NULL == dst) {
        ret = -1;
        goto RETURN;
    }

    osMutexWaitRw();
    flashPointer = (volatile char *)(FLASH_NC_BASE + addr);
    //memcpy(dst, (void *)flashPointer, size);
    my_memcpy(dst, (void *)flashPointer, size);
    osMutexReleaseRw();

RETURN:
    return ret;
}

int bes_hal_flash_write(const uint32_t addr, const uint8_t *src, const uint32_t size)
{
    int ret = 0;
    uint32_t lock;

    ret = bes_check_user_write_flash_addr(addr, size);
    if (ret) {
        TRACE(0,"*****************fatal error *****************");
        TRACE(0,"fatal error %s %d, addr:0x%x, size:0x%x", __func__, __LINE__, addr, size);
        TRACE(0,"*****************fatal error *****************");
        return ret;
    }

    osMutexWaitRw();
    lock = int_lock();
    pmu_flash_write_config();
    ret = NORFLASH_API_WRAP(hal_norflash_write)(HAL_FLASH_ID_0, addr, src, size);
    pmu_flash_read_config();
    int_unlock(lock);
    osMutexReleaseRw();

    if (ret != HAL_NORFLASH_OK) {
        TRACE(0,"error %s %d, hal_norflash_write ret:%d", __func__, __LINE__, ret);
    }
    return ret;
}

int bes_hal_flash_erase(const uint32_t addr, const uint32_t size)
{
    int ret = 0;
    uint32_t lock = 0;

    ret = bes_check_user_write_flash_addr(addr, size);
    if (ret) {
        TRACE(0,"*****************fatal error *****************");
        TRACE(0,"fatal error %s %d, addr:0x%x, size:0x%x", __func__, __LINE__, addr, size);
        TRACE(0,"*****************fatal error *****************");
        return ret;
    }

    osMutexWaitRw();
    lock = int_lock();
    pmu_flash_write_config();

    ret = NORFLASH_API_WRAP(hal_norflash_erase)(HAL_FLASH_ID_0, addr, size);
    if (ret != HAL_NORFLASH_OK) {
        TRACE(0,"error %s %d, ret:%d", __func__, __LINE__, ret);
    }

    pmu_flash_read_config();
    int_unlock(lock);
    osMutexReleaseRw();

    return ret;
}

/**
 * Get the information of the specified flash area
 *
 * @param[in]  in_partition     The target flash logical partition
 * @param[in]  partition        The buffer to store partition info
 *
 * @return  0: On success， otherwise is error
 */
int32_t hal_flash_info_get(hal_partition_t in_partition, hal_logic_partition_t *partition)
{
    hal_logic_partition_t *logic_partition;

    logic_partition = (hal_logic_partition_t *)&hal_partitions[in_partition];
    memcpy(partition, logic_partition, sizeof(hal_logic_partition_t));

    return 0;
}

/**
 * Erase an area on a Flash logical partition
 *
 * @note  Erase on an address will erase all data on a sector that the
 *        address is belonged to, this function does not save data that
 *        beyond the address area but in the affected sector, the data
 *        will be lost.
 *
 * @param[in]  in_partition  The target flash logical partition which should be erased
 * @param[in]  off_set       Start address of the erased flash area
 * @param[in]  size          Size of the erased flash area
 *
 * @return  0 : On success, EIO : If an error occurred with any step
 */
int32_t hal_flash_erase(hal_partition_t in_partition, uint32_t off_set, uint32_t size)
{
    uint32_t start_addr;
    hal_logic_partition_t info;
    int32_t ret = 0;

    if (hal_flash_info_get(in_partition, &info) != 0) {
        TRACE(0,"hal_flash_info_get fail\n");
        ret = -1;
        goto RETURN;
    }
    start_addr = info.partition_start_addr + off_set;
    // TRACE(0,"hal_flash_erase part start0x%x offset 0x%x  size 0x%x\n", info.partition_start_addr, off_set, size);
    ret = bes_hal_flash_erase(start_addr, size);

RETURN:
    return ret;
}

/**
 * Write data to an area on a flash logical partition without erase
 *
 * @param[in]  in_partition    The target flash logical partition which should be read which should be written
 * @param[in]  off_set         Point to the start address that the data is written to, and
 *                             point to the last unwritten address after this function is
 *                             returned, so you can call this function serval times without
 *                             update this start address.
 * @param[in]  inBuffer        point to the data buffer that will be written to flash
 * @param[in]  inBufferLength  The length of the buffer
 *
 * @return  0 : On success, EIO : If an error occurred with any step
 */
int32_t hal_flash_write(hal_partition_t in_partition, uint32_t *off_set,
                        const void *in_buf, uint32_t in_buf_len)
{
    int32_t ret = 0;
    uint32_t start_addr;
    uint32_t partition_end;
    hal_logic_partition_t info;

    if (hal_flash_info_get(in_partition, &info) != 0) {
        TRACE(0,"hal_flash_info_get fail\n");
        ret = -1;
        goto RETURN;
    }

    start_addr = info.partition_start_addr + *off_set;
    partition_end = info.partition_start_addr + info.partition_length;
    // TRACE(0,"hal_flash_write partstart 0x%x offset 0x%x len 0x%x\n", info.partition_start_addr, *off_set, in_buf_len);
    if(start_addr >= partition_end){
        TRACE(0,"flash over write\r\n");
        ret = -1;
        goto RETURN;
    }

    if((start_addr + in_buf_len) > partition_end){
        in_buf_len = partition_end - start_addr;
        TRACE(0,"flash over write, new len is %d\r\n", in_buf_len);
    }

    ret = bes_hal_flash_write(start_addr, in_buf, in_buf_len);
    if (!ret) {
        *off_set += in_buf_len;
    }

RETURN:
    return ret;
}

/**
 * Write data to an area on a flash logical partition with erase first
 *
 * @param[in]  in_partition    The target flash logical partition which should be read which should be written
 * @param[in]  off_set         Point to the start address that the data is written to, and
 *                             point to the last unwritten address after this function is
 *                             returned, so you can call this function serval times without
 *                             update this start address.
 * @param[in]  inBuffer        point to the data buffer that will be written to flash
 * @param[in]  inBufferLength  The length of the buffer
 *
 * @return  0 : On success, EIO : If an error occurred with any step
 */
int32_t hal_flash_erase_write(hal_partition_t in_partition, uint32_t *off_set,
                              const void *in_buf, uint32_t in_buf_len)
{
    int32_t ret = 0;
    uint32_t start_addr;
    uint32_t partition_end;
    hal_logic_partition_t info;

    if (hal_flash_info_get(in_partition, &info) != 0) {
        TRACE(0,"hal_flash_info_get fail\n");
        ret = -1;
        goto RETURN;
    }

    start_addr = info.partition_start_addr + *off_set;
    partition_end = info.partition_start_addr + info.partition_length;

    if(start_addr >= partition_end){
        TRACE(0,"flash over write\r\n");
        ret = -1;
        goto RETURN;
    }

    if((start_addr + in_buf_len) > partition_end){
        in_buf_len = partition_end - start_addr;
        TRACE(0,"flash over write, new len is %d\r\n", in_buf_len);
    }

    ret = bes_hal_flash_erase(start_addr, in_buf_len);
    if (ret) {
        TRACE(0,"flash erase fail\r\n");
        ret = -1;
        goto RETURN;
    }

    ret = bes_hal_flash_write(start_addr, in_buf, in_buf_len);
    if (!ret) {
        *off_set += in_buf_len;
    }

RETURN:
    return ret;
}

/**
 * Read data from an area on a Flash to data buffer in RAM
 *
 * @param[in]  in_partition    The target flash logical partition which should be read
 * @param[in]  off_set         Point to the start address that the data is read, and
 *                             point to the last unread address after this function is
 *                             returned, so you can call this function serval times without
 *                             update this start address.
 * @param[in]  outBuffer       Point to the data buffer that stores the data read from flash
 * @param[in]  inBufferLength  The length of the buffer
 *
 * @return  0 : On success, EIO : If an error occurred with any step
 */
int32_t hal_flash_read(hal_partition_t in_partition, uint32_t *off_set,
                       void *out_buf, uint32_t in_buf_len)
{
    int32_t ret = 0;
    uint32_t start_addr;
    hal_logic_partition_t info;

    if (hal_flash_info_get(in_partition, &info) != 0) {
        TRACE(0,"hal_flash_info_get fail\n");
        ret = -1;
        goto RETURN;
    }
    start_addr = info.partition_start_addr + *off_set;

    ret = bes_hal_flash_read(start_addr, out_buf, in_buf_len);

RETURN:
    return ret;
}

/**
 * Set security options on a logical partition
 *
 * @param[in]  partition  The target flash logical partition
 * @param[in]  offset     Point to the start address that the data is read, and
 *                        point to the last unread address after this function is
 *                        returned, so you can call this function serval times without
 *                        update this start address.
 * @param[in]  size       Size of enabled flash area
 *
 * @return  0 : On success, EIO : If an error occurred with any step
 */
int32_t hal_flash_enable_secure(hal_partition_t partition, uint32_t off_set, uint32_t size)
{
    return 0;
}

/**
 * Disable security options on a logical partition
 *
 * @param[in]  partition  The target flash logical partition
 * @param[in]  offset     Point to the start address that the data is read, and
 *                        point to the last unread address after this function is
 *                        returned, so you can call this function serval times without
 *                        update this start address.
 * @param[in]  size       Size of disabled flash area
 *
 * @return  0 : On success, EIO : If an error occurred with any step
 */
int32_t hal_flash_dis_secure(hal_partition_t partition, uint32_t off_set, uint32_t size)
{
    return 0;
}

/**
 * Convert physical address to logic partition id and offset in partition
 *
 * @param[out]  in_partition Point to the logic partition id
 * @param[out]  off_set      Point to the offset in logic partition
 * @param[in]   addr         The physical address
 *
 * @return 0 : On success, EIO : If an error occurred with any step
 */
int32_t hal_flash_addr2offset(hal_partition_t *in_partition, uint32_t *off_set, uint32_t addr)
{
    return 0;
}
