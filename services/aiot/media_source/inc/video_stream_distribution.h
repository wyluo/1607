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

#ifndef __VIDEO_STREAM_DISTRIBUTION_H__
#define __VIDEO_STREAM_DISTRIBUTION_H__

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_VIDEO_STREAM_NUMBER     (3) // Supports distribution of up to three streams.

typedef void(*subscribe_func_t)(unsigned char*data, unsigned int size, void* user_data);

int video_stream_distribution_init();

int video_stream_distribution_subscribe(subscribe_func_t subscribe, void* user_data);

void video_stream_distribution_unsubscribe(subscribe_func_t subscribe, void* user_data);

int video_stream_distribution_deinit();

#ifdef __cplusplus
}
#endif

#endif /* __VIDEO_STREAM_DISTRIBUTION_H__ */
