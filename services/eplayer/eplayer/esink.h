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

#ifndef __ESINK_H__
#define __ESINK_H__

#ifdef __cplusplus
extern "C" {
#endif

struct ep_sink;

typedef struct ep_sink_first_frame {
    int bits;
    int channel_num;
    int sample_rate;
} ep_sink_first_frame_data_t;

typedef int (*ep_sink_first_frame_t)(struct ep_sink *sink, ep_sink_first_frame_data_t *first_frame);
typedef int (*ep_sink_write_pcm_t)(struct ep_sink *sink, unsigned char *pcm, unsigned int pcm_len_bytes);

typedef struct ep_sink {
    ep_sink_first_frame_t first_frame;
    ep_sink_write_pcm_t write_pcm;
    void *priv;
} ep_sink_t;

int ep_sink_copy(ep_sink_t *dst, ep_sink_t *src);

#ifdef __cplusplus
}
#endif


#endif // __ESINK_H__
