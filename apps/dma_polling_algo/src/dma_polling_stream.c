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
#include "cmsis_os.h"
#include "app_utils.h"
#include "audioflinger.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "string.h"
#include "audio_dump.h"
#include "dma_polling_cli.h"
#include "tgt_hardware.h"

#define CHAR_BYTES          (1)
#define SHORT_BYTES         (2)
#define INT_BYTES           (4)

#define SAMPLE_BITS         (16)
#define SAMPLE_BYTES        (2 * ((SAMPLE_BITS + 8) / 16))

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   VOICE_PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     VOICE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

#define FRAME_LEN           (240)

#define TX_SAMPLE_RATE      (48000)

#define CAP_MIC_CH_MAP      (AUD_CHANNEL_MAP_CH0)

#define TX_CHANNEL_NUM_MAX  (4)

#define TX_FRAME_BUF_SIZE   (FRAME_LEN * SAMPLE_BYTES * 2)

#define CODEC_STREAM_ID     AUD_STREAM_ID_3

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TX_FRAME_BUF_SIZE * TX_CHANNEL_NUM_MAX];

static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
// only for debug
    return len;
}

int dma_polling_capture_stream_on(bool on)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    uint32_t tx_channel_num = 0;
    uint32_t ret = 0;
    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_208M;

    if (on) {
        TRACE(1, "[%s] ON", __func__);
        app_sysfreq_req(APP_SYSFREQ_USER_PSAP_SW, freq);
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        tx_channel_num = hal_codec_get_input_map_chan_num(CAP_MIC_CH_MAP);
        ASSERT(tx_channel_num <= TX_CHANNEL_NUM_MAX, "[%s] tx_channel_num(%d) > TX_CHANNEL_NUM_MAX", __func__, tx_channel_num);
        stream_cfg.channel_map = CAP_MIC_CH_MAP;
        stream_cfg.channel_num = tx_channel_num;
        stream_cfg.data_size = TX_FRAME_BUF_SIZE * tx_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)TX_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = false;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(3, "[%s] Capture: sample rate: %d, data size: %d, num: %d ptr:%p", __func__,
                stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num, stream_cfg.data_ptr);
        ret = af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        dma_polling_init_sample_blocks(CODEC_STREAM_ID, 64);
        dma_polling_open();
    } else {
        dma_polling_close();
        dma_polling_deinit();
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        app_sysfreq_req(APP_SYSFREQ_USER_PSAP_SW, APP_SYSFREQ_32K);
    }

    return 0;
}
