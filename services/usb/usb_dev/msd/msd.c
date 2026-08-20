/***************************************************************************
 * Copyright 2015-2024 BES.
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
 ***************************************************************************/
#include "stdio.h"
#include "string.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "usb_msd.h"
#include "msd.h"
#include "hal_timer.h"
#ifdef USB_HIGH_SPEED
#include "heap_api.h"
#include "cqueue.h"
#include "hal_sysfreq.h"

#define CACHE_IO_THREAD_STACK_SIZE      (4096)
#define CACHE_IO_MAILBOX_SIZE           (128)
#define CACHE_IO_WRITE_CNT              (128)
#define CACHE_IO_HEAP_BUFFER_SIZE       (0x400 * 448) /* double comm buffer at least for perf */

static heap_handle_t        cache_io_heap;
static msd_block_operations_t   msd_block_ops;

typedef enum {
    CACHE_IO_IDLE = 0,
    CACHE_IO_WR,
} cache_io_state_t;

typedef struct {
    uint32_t    rw;
    uint32_t    start_block;
    uint32_t    block_count;
    void       *buffer_addr;
} cache_io_message_t;

static uint8_t         *cache_io_buffer=NULL;
static uint32_t         cache_io_mailbox_cnt = CACHE_IO_MAILBOX_SIZE;
static cache_io_state_t cache_io_current_do;

static osThreadId_t         cache_io_thread_id  = NULL;
static osMessageQueueId_t   cache_io_mailbox_id = NULL;
static osSemaphoreId_t      cache_io_cfg_sem_id = NULL;
static void read_block(uint8_t *data, uint32_t start_block, uint32_t block_count);
static void write_block(uint8_t *data, uint32_t start_block, uint32_t block_count);
#else
static msd_block_operations_t msd_block_ops;

volatile uint8_t usb_msd_configured = 0;
#endif

#ifdef USB_HIGH_SPEED
static const osThreadAttr_t cache_io_thread_attr = {
    .name       = "usb-cache-io",
    .attr_bits = osThreadDetached,
    .cb_mem    = NULL,
    .cb_size   = 0U,
    .stack_mem = NULL,
    .stack_size= CACHE_IO_THREAD_STACK_SIZE,
    .priority  = osPriorityNormal, //the priority mast lower than the thread of usb_msd_thread
    .tz_module = 1U,
    .reserved  = 0U,
};
#endif
static void get_sector_count(uint32_t *sector_count, uint32_t *sector_size)
{
    if (msd_block_ops.get_info) {
        msd_block_ops.get_info(sector_count, sector_size);
    } else {
        TRACE(1, "%s: msd_block_ops.get_info is NULL", __func__);
    }
}

static void device_status(uint32_t state, uint32_t param)
{
    TRACE(1, "%s:%d\n", __func__,state);
    if (state == USB_MSD_CONFIGURED) {
        #ifdef USB_HIGH_SPEED
        osSemaphoreRelease(cache_io_cfg_sem_id);
        #else
        usb_msd_configured = 1;
        #endif
    }
}

#ifdef USB_HIGH_SPEED
static void _cache_io_write(uint32_t start_block, uint32_t block_count, void *addr)
{
    uint32_t len = 0;
    uint32_t blk_count, block_size;

    static uint32_t w_size = 0;
    static uint32_t consume = 0;

    get_sector_count(&blk_count, &block_size);
    uint32_t stime = hal_sys_timer_get();
    // TRACE(0, "emmc write[%d]: %d us", block_count * 512, TICKS_TO_US(stime));
    if (msd_block_ops.write) {
        len = msd_block_ops.write(start_block, block_count, addr);
        if(len < 0) {
            TRACE(1, "%s: WR Fail: blockcnt:%d, ret = %d", __func__, block_count, len);
        }
        multi_heap_free(cache_io_heap, addr);
    } else {
        TRACE(1, "%s: msd_block_ops.write is NULL", __func__);
    }
    consume += TICKS_TO_US(hal_sys_timer_get() - stime);
    // TRACE(0, "emmc write[%d] done: %d us",block_count * 512, TICKS_TO_US(hal_sys_timer_get() - stime));
    w_size += block_count * 512;
    if (w_size >= 1024 * 1024){
        TRACE(0, "================>emmc write[%d] speed %d MB/S",w_size, w_size/consume);
        w_size = 0;
        consume = 0;
    }
}

static void cache_io_write(uint8_t *data, uint32_t start_block, uint32_t block_count)
{
    void *buffer_addr = NULL;
    uint32_t blk_count, blk_size;

    get_sector_count(&blk_count, &blk_size);

alloc_data:
    buffer_addr = multi_heap_malloc(cache_io_heap, blk_size*block_count);
    if (buffer_addr == NULL) {
        // TRACE(1, "%s: wait alloc ", __func__);
        osDelay(5);
        goto alloc_data;
    }

    memcpy(buffer_addr, data, blk_size*block_count);

    cache_io_message_t msg = {
        .rw          = CACHE_IO_WR,
        .start_block = start_block,
        .block_count = block_count,
        .buffer_addr = buffer_addr,
    };

    osMessageQueuePut(cache_io_mailbox_id, &msg, 0, osWaitForever);
}

static void cache_io_thread(void *argument)
{
    int ret = 0;
    uint32_t sector_count, sector_size;
    cache_io_message_t msg = {0};

    if (msd_block_ops.open) {
        ret = msd_block_ops.open();
        if (ret != 0) {
            TRACE(1, "emmc open %d\n", ret);
        }
    } else {
        TRACE(1, "%s: msd_block_ops.open is NULL", __func__);
    }


    get_sector_count(&sector_count, &sector_size);
    TRACE(0, "emmc sector count:%d, sector size: %d\n", sector_count, sector_size);

    ret = usb_msd_open(read_block, write_block, device_status, USB_MSD_API_NONBLOCKING,
                        sector_count, sector_size);
    if (ret != 0) {
        TRACE(0, "%s: usb msd open err %d\n", __func__, ret);
        return;
    }

    osSemaphoreAcquire(cache_io_cfg_sem_id, osWaitForever);

    usb_msd_start();

    while (1) {
        osMessageQueueGet(cache_io_mailbox_id, &msg, NULL, osWaitForever);

        if (msg.rw == CACHE_IO_WR) {
            cache_io_current_do = CACHE_IO_WR;
        }

        switch(cache_io_current_do) {
            case CACHE_IO_IDLE:
                break;
            case CACHE_IO_WR:
                _cache_io_write(msg.start_block, msg.block_count, msg.buffer_addr);
                break;
        }

        if (cache_io_mailbox_cnt == CACHE_IO_MAILBOX_SIZE) {
            cache_io_current_do = CACHE_IO_IDLE;
        }
    }
}

static int cache_io_init(void)
{
    cache_io_cfg_sem_id = osSemaphoreNew(1, 0, NULL);
    ASSERT(cache_io_cfg_sem_id != NULL, "semaphore new failed!");

    cache_io_mailbox_id = osMessageQueueNew(CACHE_IO_MAILBOX_SIZE,
                                            sizeof(cache_io_message_t), NULL);
    ASSERT(cache_io_mailbox_id != NULL, "Failed to Create cache io mailbox");
    syspool_get_buff(&cache_io_buffer, CACHE_IO_HEAP_BUFFER_SIZE);

    cache_io_heap = heap_register(cache_io_buffer, CACHE_IO_HEAP_BUFFER_SIZE);

    cache_io_thread_id = osThreadNew(cache_io_thread, NULL ,&cache_io_thread_attr);
    ASSERT(cache_io_thread_id != NULL, "Failed to Create cache io thread\n");

    return 0;
}

#endif

static void read_block(uint8_t *data, uint32_t start_block, uint32_t block_count)
{
    // TRACE(0, "emmc read[%d]: %d us", block_count * 512, TICKS_TO_US(stime));
    static uint32_t r_size = 0;
    static uint32_t consume = 0;

    uint32_t stime = hal_sys_timer_get();

    #ifdef USB_HIGH_SPEED
    uint32_t msg_cnt = 0;
write_data:
    msg_cnt = osMessageQueueGetCount(cache_io_mailbox_id);
    if (msg_cnt > 0 ) {
        TRACE(1, "%s: wait emmc write:%d ", __func__, msg_cnt);
        osDelay(4 * msg_cnt);
        goto write_data;
    }
    #endif
    if (msd_block_ops.read) {
        msd_block_ops.read(start_block, block_count, data);
        TRACE(1, "%s: RD blockcnt:%d, ret = %d", __func__, block_count, block_count);
    } else {
        TRACE(1, "%s: msd_block_ops.read is NULL", __func__);
    }
    consume += TICKS_TO_US(hal_sys_timer_get() - stime);
    // TRACE(0, "emmc read[%d] done: %d us",block_count * 512, TICKS_TO_US(hal_sys_timer_get() - stime));
    r_size += block_count * 512;
    if (r_size >= 1024 * 1024){
        TRACE(0, "================>emmc read[%d] speed %d MB/S",r_size, r_size/consume);
        r_size = 0;
        consume = 0;
    }
}

static void write_block(uint8_t *data, uint32_t start_block, uint32_t block_count)
{
    #ifndef USB_HIGH_SPEED
    int ret = 0;
    if (msd_block_ops.write) {
        msd_block_ops.write(start_block, block_count, data);
        TRACE(1, "%s: WR blockcnt:%d, ret = %d", __func__, block_count, ret);
    } else {
        TRACE(1, "%s: msd_block_ops.write is NULL", __func__);
    }
    #else
    cache_io_write(data, start_block, block_count);
    #endif
}

int msd_block_ops_register(msd_block_operations_t *c)
{
    if (c == NULL) {
        TRACE(0, "[%s] msd block ops is null!", __func__);
        return -1;
    }
    memcpy(&msd_block_ops, c, sizeof(msd_block_ops));
    return 0;
}

void usb_msd_init(void)
{
    int ret = 0;
    #ifndef USB_HIGH_SPEED
    uint32_t sector_count, sector_size;

    usb_msd_configured = 0;

    if (msd_block_ops.open) {
        ret = msd_block_ops.open();
        if (ret != 0) {
            TRACE(1, "emmc open %d\n", ret);
        }
    } else {
        TRACE(1, "%s: msd_block_ops.open is NULL", __func__);
    }


    get_sector_count(&sector_count, &sector_size);
    TRACE(0, "emmc sector count:%d, sector size: %d\n", sector_count, sector_size);

    ret = usb_msd_open(read_block, write_block, device_status, USB_MSD_API_NONBLOCKING,
                        sector_count, sector_size);
    if (ret != 0) {
        TRACE(0, "%s: usb msd open err %d\n", __func__, ret);
        return;
    }

    while (usb_msd_configured != 1) {
        osDelay(500);
    }

    usb_msd_start();
    #else
    ret = cache_io_init();
    if(ret != 0) {
        TRACE(1, "cache io init fail: %d\n", ret);
    }
    TRACE(1, "cache io init done:%d \n", HAL_CMU_FREQ_208M);
    #endif
}

void usb_msd_destory(void)
{
    if (msd_block_ops.close) {
        msd_block_ops.close();
        TRACE(0, "msd emmc close\n");
    } else {
        TRACE(0, "%s: msd_block_ops.close is NULL", __func__);
    }
    usb_msd_close();
}
