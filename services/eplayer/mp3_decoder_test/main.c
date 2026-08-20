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
#include "eplayer.h"
#include "source_evf_file.h"

int eplayer_write_pcm(struct ep_sink *sink, unsigned char *pcm, unsigned int pcm_len_bytes);

eplayer_t eplayer;

ep_sink_t dump_sink = {
    .write_pcm = eplayer_write_pcm,
};

ep_source_t dump_source;

evfile_t *media_file = NULL;
evfile_t *dump_file = NULL;
ep_handle_t *handle = NULL;

int eplayer_test_callback(eplayer_event_t event, eplayer_event_param_t *param)
{
    ep_logd("player_evt:event=%d%s,param=0x%x", event, eplayer_event_2_str(event), param);

    switch (event) {
        case EPLAYER_EVT_STOPPED:
        {
            if (media_file != NULL) {
                evf_fclose(media_file);
                media_file = NULL;
            }

            if (dump_file != NULL) {
                evf_fclose(dump_file);
                dump_file = NULL;
            }
        }
        break;
        default:
        break;
    }

    return 0;
}

int eplayer_write_pcm(struct ep_sink *sink, unsigned char *pcm, unsigned int pcm_len_bytes)
{
    if (dump_file != NULL) {
        evf_fwrite(pcm, pcm_len_bytes, 1, dump_file);
    }
    return 0;
}

void eplayer_dump_test(void)
{
    // freopen("log.log", "w", stderr);
    char *media_name = "file:../resource/DreamItPossible/Dream_It_Possible.mp3";
    char *dump_name = "file:Dream_It_Possible.dump";

    media_file = evf_fopen(media_name, "rb");
    dump_file = evf_fopen(dump_name, "wb+");

    // configuration
    eplayer_config_t config;
    config.decode_task = 1;

    // open player
    eplayer_open(&eplayer, eplayer_test_callback, &config);

    // add
    ep_source_copy(&dump_source, &ep_source_evf_file);
    dump_source.priv = media_file;
    dump_sink.priv = media_file;
    handle = eplayer_setup_handle(&eplayer, &dump_source, &dump_sink, media_name);

    // start player
    eplayer_start(&eplayer, handle);
}

int main(void)
{
    eplayer_dump_test();


    getchar();

    return 0;
}
