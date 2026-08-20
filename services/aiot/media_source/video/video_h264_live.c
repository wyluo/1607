/*
* Copyright 2015-2023 BES.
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
* Author: jianchen@bestechnic.com
* Date: 2023-05-06
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "hal_timer.h"
#include "hal_trace.h"
#include "cmsis_os2.h"

#include "pipe_buffer.h"
#include "video_source_api.h"
#include "video_stream_distribution.h"
#include "h264_utils.h"
#include "media_log.h"

/*
前提：H264流已经启动。

这里仅仅注册取流函数和销毁取流函数。如果帧满，则丢帧，直到下一次I帧，如果还是满，则继续丢。按正常情况来讲是取一帧编码一帧。
才能保证实时性。不然会有缓存帧。

*/

struct source_ctx {
    void *pipe;
    int taskStatus;
    int force_I_frame;
    int frame_droped;
    int remove_spspps;
    int frame_cache_count;
    int insert_extra_frame;
    unsigned frame_pts;
    int frame_interval;
    osMutexId_t mtx;
};

#define CACHE_MEMORY_SIZE               (256*1024)
#define YUV420_FRAME_SIZE               ((int)(320*240*1.5))
#define MAX_FRAME_SIZE                  (96*1024)

// static unsigned t = 0;


#define FRAME_SIZE_MARK             (4)
#define FRAME_SIZE_MAGIC            (0xBA000000)

// static char frameBuffer[MAX_FRAME_SIZE] = {0};

static void h264_source_input(unsigned char*data, unsigned int size, void* user_data)
{
    if(user_data == NULL) {
        return ;
    }

    struct source_ctx* context = (struct source_ctx*)user_data;
    int ret = -1;
    int frame_length = (int)size - YUV420_FRAME_SIZE;
    uint8_t *frame = (uint8_t *)data;
    /* Jump YUV420 Data */
    frame += YUV420_FRAME_SIZE;

    /* 获取帧类型 */
    int frame_type = getFrameType(frame, frame_length);
    if(frame_type == UNKNOWN_FRAME) {
        context->frame_droped = 1;
        DBG_LOG_E("This is bug !!!");
        return ;
    }

    /* 判断是否可以存下帧，不能则丢帧处理，把丢帧标志设置为1 */
    int remain_size = pipe_buffer_available_length(context->pipe);
    if(remain_size < (frame_length + FRAME_SIZE_MARK)) {
        DBG_LOG(DBG_LEVEL_WARN, "drop frame, because pipe full.");
        context->frame_droped = 1;
        return;
    }

    /* 程序启动后，存入的第一帧，一定是I帧。这个暂时可以作为程序可以继续往下走的标志。 */
    if(context->force_I_frame && frame_type != P_FRAME) {
        context->force_I_frame = 0;
        context->remove_spspps = 0;
        /* 确保能将帧存入到缓存区 */
        context->frame_droped = 0;
    }

    /* 判定是不是I帧，如果是I帧，则清除掉丢帧标志 */
    if(context->frame_droped && (frame_type != P_FRAME)) {
        DBG_LOG(DBG_LEVEL_WARN, "stop drop frame, because receive I frame.");
        context->frame_droped = 0;
    }

    /* 丢帧标志为0，则可以将帧存入到缓存区中。 */
    if(context->frame_droped == 0) {
        DBG_LOG_D("##Write Frame[%#x]", frame_type);
        uint8_t *data = frame;
        int data_size = frame_length;
        // 如果sps 已经来过，那么就剔除掉SPS & PPS，保留I帧。
        int offset = 0;
        if(context->remove_spspps == 1 && frame_type == SPS_FRAME) {
            offset = find_I_frame(data, data_size);
            if(offset == -1) {
                context->frame_droped = 1;
                DBG_LOG_E("this is bug, not found i frame.");
                return;
            }
            data += offset;
            data_size -= offset;
        }

        context->frame_cache_count++;
        // unsigned char* hdr = (unsigned char*)data;
        // DBG_LOG_D( "%02x %02x %02x %02x %02x", hdr[0] & 0xFF, hdr[1] & 0xFF, hdr[2] & 0xFF, hdr[3] & 0xFF, hdr[4] & 0xFF);

        // 将一帧的长度写入到fifo.

        uint32_t frame_magic_size = FRAME_SIZE_MAGIC;
        frame_magic_size |= data_size;

        ret = pipe_buffer_write(context->pipe, (unsigned char*)&frame_magic_size, sizeof(uint32_t));
        if(ret != 0) {
            DBG_LOG_E("This is bug!!");
        }

        ret = pipe_buffer_write(context->pipe, data, data_size);
        if(ret != 0) {
            DBG_LOG_E("This is bug!!");
        }

        // int used_size = pipe_buffer_filled_length(context->pipe);
        if(context->remove_spspps == 0 && frame_type == SPS_FRAME) {
            context->remove_spspps = 0;
        }

    } else {
        DBG_LOG_D( "Drop Frame[%#x]", frame_type);
    }
    return ;
}

int video_h264_live_init(void** ctx, void* cfg)
{
    if(ctx == NULL) {
        return -1;
    }
    struct source_ctx* context = (struct source_ctx*)malloc(sizeof(struct source_ctx));
    if(context == NULL) {
        return -1;
    }

    do {
        context->force_I_frame = 1;
        context->frame_droped = 1;
        context->remove_spspps = 0;
        context->frame_cache_count = 0;
        context->mtx = osMutexNew(NULL);
        if(context->pipe == NULL) {
            context->pipe = pipe_buffer_open(CACHE_MEMORY_SIZE);
        }

        if(context->pipe == NULL) {
            break;
        }

        pipe_buffer_reset(context->pipe);
        video_stream_distribution_init();
        video_stream_distribution_subscribe(h264_source_input, context);
        unsigned t = GET_CURRENT_MS();

        // 确保已经可以拿到H264数据。
        int err = 0;
        while(1) {
            if(context->frame_cache_count > 2) {
                break;
            }
            if((GET_CURRENT_MS() - t) > 1100) {
                err = -1;
                break;
            }
            osDelay(10);
        };

        if(err) {
            break;
        }

        *ctx = (void*)context;
        return 0;
    } while(0);

    video_stream_distribution_unsubscribe(h264_source_input, context);
    if(context->pipe) {
        pipe_buffer_close(context->pipe);
        context->pipe = NULL;
    }

    if(context->mtx) {
        osMutexDelete(context->mtx);
    }

    if(context) {
        free(context);
    }

    *ctx = NULL;
    return -1;
}

void video_h264_live_deinit(void** ctx)
{

    if(*ctx == NULL) {
        return ;
    }
    struct source_ctx* context = (struct source_ctx*)(*ctx);
    video_stream_distribution_unsubscribe(h264_source_input, context);
    context->frame_droped = 1;
    if(context->pipe) {
        osMutexAcquire(context->mtx, 0xFFFFFFFF);
        pipe_buffer_close(context->pipe);
        context->pipe = NULL;
        osMutexRelease(context->mtx);
    }
    osMutexDelete(context->mtx);
    context->force_I_frame = 1;
    free(context);
    *ctx = NULL;
}

int video_h264_live_read(void* ctx, unsigned char* data, int size)
{
    if(ctx == NULL) {
        DBG_LOG_E("parameter error");
        return -1;
    }

    if(data == NULL && size <= 0) {
        return -1;
    }

    struct source_ctx* context = (struct source_ctx*)ctx;
    int read_size = 0;
    int used_size = 0;
    const int timeout = 500; /* ms */
    int ret = 0;

    unsigned int t = hal_sys_timer_get();
    osMutexAcquire(context->mtx, 0xFFFFFFFF);
    do {
        used_size = pipe_buffer_filled_length(context->pipe);
        if(used_size <= FRAME_SIZE_MARK) {
            osDelay(10);
        } else {
            uint32_t magic_size = 0;
            ret = pipe_buffer_read(context->pipe, (unsigned char*)&magic_size, sizeof(uint32_t));
            if(ret != 0) {
                DBG_LOG_W("This is bug!!");
                pipe_buffer_reset(context->pipe);
                ret = 0;
                break;
            }
            if((magic_size & 0xFF000000) != FRAME_SIZE_MAGIC) {
                DBG_LOG_W("This is bug %#x!!", magic_size&0xFF000000);
                pipe_buffer_reset(context->pipe);
                ret = 0;
                break;
            }
            used_size = magic_size & 0xFFFFFF;
            if(used_size > size) {
                pipe_buffer_reset(context->pipe);
                ret = 0;
                break;
            }
            read_size = used_size;
            ret = pipe_buffer_read(context->pipe, data, read_size);
            if(ret != 0) {
                DBG_LOG_E("This is bug!!");
                pipe_buffer_reset(context->pipe);
                ret = 0;
                break;
            } else {
                ret = read_size;
                DBG_LOG_I("size:%d want:%d read:%d", size, used_size, read_size);
                break;
            }
        }
    } while(timeout >= TICKS_TO_MS(hal_sys_timer_get() - t) && context->pipe != NULL);
    osMutexRelease(context->mtx);
    DBG_LOG_I("H264 :%u len:%d", TICKS_TO_MS(hal_sys_timer_get() - t), ret);
    return ret;
}

int video_h264_live_is_readable(void *ctx)
{
    if(ctx == NULL) {
        DBG_LOG_E("Err %s(%d)", __FUNCTION__, __LINE__);
        return -1;
    }
    struct source_ctx* context = (struct source_ctx*)ctx;
    if(pipe_buffer_filled_length(context->pipe) > 0) {
        return 1;
    } else {
        return 0;
    }
}

static video_ops_t h264_ops = {
    .init = video_h264_live_init,
    .deinit = video_h264_live_deinit,
    .read = video_h264_live_read,
    .is_readable = video_h264_live_is_readable,
};

video_ops_t* get_video_h264_ops()
{
    return &h264_ops;
}