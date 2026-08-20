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
#include <stdlib.h>
#include <memory.h>
#include "eplatform.h"
#include "decoder_mp3.h"

// minimp3 decoder logic from wifi_app
// -----------------------------------
/* strip MP1/MP2 decoding code */
//#define MINIMP3_ONLY_MP3

/* controls generic (non SSE/NEON) code generation (always enabled on x64/arm64 targets) */
//#define MINIMP3_ONLY_SIMD

/* do not want any platform-specific SIMD optimizations */
#define MINIMP3_NO_SIMD

/* saves some code bytes, and enforces non-stadnard but logical behaviour of mono-stereo transition (rare case) */
//#define MINIMP3_NONSTANDARD_BUT_LOGICAL

/* makes mp3dec_decode_frame() output to be float instead of short and additional function mp3dec_f32_to_s16 will be available for float->short conversion if needed */
//#define MINIMP3_FLOAT_OUTPUT

/* must define MINIMP3_IMPLEMENTATION in exactly one source file */
#define MINIMP3_IMPLEMENTATION

#include "minimp3.h"

static mp3dec_t mp3d;
static mp3dec_frame_info_t mp3d_frame_info;

#define RAW_MP3_DATA_BUF_SIZE (1024)
static unsigned char raw_mp3_data_buf[RAW_MP3_DATA_BUF_SIZE] = {0};

#define MP3_PCM_BUF_SIZE (4608)
static unsigned char mp3_pcm_data_buf[MP3_PCM_BUF_SIZE] = {0};

static unsigned int total_frame_decoded = 0;
static char first_frame = 0;

// decoder instance
static int decoder_mp3_load(struct ep_decoder *decoder)
{
    first_frame = 0;
    memset(&mp3d, 0, sizeof(mp3dec_t));
	mp3dec_init(&mp3d);

    return 0;
}

static int decoder_mp3_run(struct ep_decoder *decoder)
{
    int samples = 0, ret = 0;
    unsigned int out_bytes = 0;
    ep_source_t *source = decoder->source;
    ep_sink_t *sink     = decoder->sink;

    ret = source->get_data(source, raw_mp3_data_buf, RAW_MP3_DATA_BUF_SIZE);
    if (ret > 0) {
        mp3d_frame_info.frame_bytes = 0;
        samples = mp3dec_decode_frame(&mp3d, raw_mp3_data_buf, ret, (mp3d_sample_t *)mp3_pcm_data_buf, &mp3d_frame_info);

        if (samples) {
            out_bytes = samples*sizeof(mp3d_sample_t)*mp3d_frame_info.channels;

            if (first_frame == 0) {
                first_frame = 1;
                ep_sink_first_frame_data_t first_frame;
                first_frame.bits        = 16;
                first_frame.channel_num = mp3d_frame_info.channels;
                first_frame.sample_rate = mp3d_frame_info.hz;
                sink->first_frame(sink, &first_frame);
            }

            sink->write_pcm(sink, mp3_pcm_data_buf, out_bytes);
            total_frame_decoded += 1;
        }

        ep_logd("mp3_run:total_frame_decoded=%d,offset=%d,frame_bytes=%d\r\n", total_frame_decoded,
            source->get_offset(source), mp3d_frame_info.frame_bytes);
        
        //if (samples == 0) {
        //    for (int i = 0; i < RAW_MP3_DATA_BUF_SIZE; ++i) {
        //        TRACE(2, "%04d = 0x%02x", i, raw_mp3_data_buf[i]);
        //        osDelay(1);
        //    }

        //    ASSERT(0, "------------------");
        //}

        // this is not normal case, get data from source not enough and decoder process nothing
        // means input buffer too short, maybe end of file, so jump this block

        if ((ret < RAW_MP3_DATA_BUF_SIZE) && (mp3d_frame_info.frame_bytes == 0)) {
            ep_logw("mp3_run:warning,input buffer=%d, decoder used 0 bytes, forward %d bytes!", ret, ret);
            source->forw(source, ret);
        }
        else {
            source->forw(source, mp3d_frame_info.frame_bytes);
        }

        //sink->write_pcm(sink, raw_mp3_data_buf, ret);
        //source->forw(source, ret);

        return 0;
    }

    return -1;
}

static int decoder_mp3_unload(struct ep_decoder *decoder)
{
    first_frame = 0;
    return 0;
}

ep_decoder_t ep_decoder_mp3 = {
    .format = EP_MEDIA_FMT_MP3,
    .load = decoder_mp3_load,
    .unload = decoder_mp3_unload,
    .run = decoder_mp3_run,
};
