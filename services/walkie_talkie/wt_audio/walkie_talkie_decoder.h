/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __WT_DECODER_THREAD_H__
#define __WT_DECODER_THREAD_H__

#define START_DECODER_PKG_MSG                        (0)

#define SAFE_FREE_DECODER_RES_MSG                    (1)

#define ALLOC_DECODER_RES_MSG                        (2)

typedef struct
{
    void *stream_ctx;
    uint8_t msg_type;
    uint8_t playback_id;
} wt_decoder_recv_pkg_msg_t;

void wt_decoder_init();

void wt_decoder_deinit();

int wt_decoder_notify_decode_pkg(void* stream_ctx,uint32_t msg_type,uint8_t playback_id);

#endif /* __WT_DECODER_THREAD_H__ */
