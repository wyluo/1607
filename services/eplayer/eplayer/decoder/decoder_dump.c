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
#include "eplatform.h"
#include "decoder_dump.h"

#define DECODER_DUMP_BUFF_SIZE (1024)
static unsigned char decoder_dump_buff[DECODER_DUMP_BUFF_SIZE];

static int first_frame = 0;

static int decoder_dump_load(struct ep_decoder *decoder)
{
    return 0;
}

static int decoder_dump_run(struct ep_decoder *decoder)
{
    int len = 0;
    ep_source_t *source = decoder->source;
    ep_sink_t *sink = decoder->sink;

    len = source->get_data(source, decoder_dump_buff, DECODER_DUMP_BUFF_SIZE);
    if (len <= 0) {
        return 1;
    }

    if (first_frame == 0) {
        first_frame = 1;
        ep_sink_first_frame_data_t first_frame;
        first_frame.bits        = 16;
        first_frame.channel_num = 2;
        first_frame.sample_rate = 44100;
        sink->first_frame(sink, &first_frame);
    }

    sink->write_pcm(sink, decoder_dump_buff, len);
    source->forw(source, len);

    return 0;
}

static int decoder_dump_unload(struct ep_decoder *decoder)
{
    return 0;
}

ep_decoder_t ep_decoder_dump = {
    .format = EP_MEDIA_FMT_DUMP,
    .load = decoder_dump_load,
    .unload = decoder_dump_unload,
    .run = decoder_dump_run,
};
