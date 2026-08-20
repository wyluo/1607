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
* Date: 2023-05-08
*/

#ifndef __VIDEO_SOURCE_API_H__
#define __VIDEO_SOURCE_API_H__

#ifdef __cplusplus
extern "C" {
#endif

struct video_config {
    int width;
    int height;
    int fps;
    int bit_rate;
};

typedef struct video_ops_s {
    /* 根据参数初始化多媒体流 */
    int (*init)(void **ctx, void* cfg);

    /* 销毁多媒体流*/
    void (*deinit)(void **ctx);

    /* 读取多媒体流，此方法参考标准的fread功能实现 */
    int (*read)(void *ctx, unsigned char* data, int size);

    /* 判定流是否可读 */
    int (*is_readable)(void *ctx);
} video_ops_t;


/* 获取实时多媒体流的源句柄 */
video_ops_t* get_video_h264_ops();

#ifdef __cplusplus
}
#endif

#endif /* __VIDEO_SOURCE_API_H__ */
