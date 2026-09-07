/***************************************************************************
 *
 * Copyright 2020-2021 BES.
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
#include "string.h"
#include "hal_dma.h"
#include "hal_cmu.h"
#include "hal_codec.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_location.h"
#include "cqueue.h"
#include "cmsis.h"

#define DMA_DEBUG
#ifdef DMA_DEBUG
#define HAL_DMA_TRACE(attr, str, ...) TRACE(attr, str, ##__VA_ARGS__)
#define HAL_DMA_ERROR(attr, str, ...) TRACE(attr, str, ##__VA_ARGS__)
#else
#define HAL_DMA_TRACE(attr, str, ...) TRACE_DUMMY(attr, str, ##__VA_ARGS__)
#define HAL_DMA_ERROR(attr, str, ...) TRACE(attr, str, ##__VA_ARGS__)
#endif

#define ADDA_PLAYBACK_CHAN      2
#define ADDA_CAPTURE_CHAN       7
#define DMA_FRAME_NUM           4
#define DMA_FRAME_SIZE          (48 * 5)    // sample_rate / 1000 * n(ms)
#define LOOP_BUF_SIZE           (1024 * 10)
#define DMA_BUF_ALIGN           __attribute__((aligned(0x100)))

static uint8_t DTCM_BSS_LOC loop_buf[LOOP_BUF_SIZE];
static uint8_t DTCM_BSS_LOC capture_buf[DMA_FRAME_NUM][DMA_FRAME_SIZE * ADDA_CAPTURE_CHAN];
#if defined(DAC_24BITS) && !defined(ADC_24BITS) // 32-bit width, valid data is 24 bits.
#ifdef TEST_ADDA_LOOP
// capture 16bits convert to 32bits(valid 24bits)
static int32_t DTCM_BSS_LOC convert_buf[DMA_FRAME_SIZE * ADDA_PLAYBACK_CHAN * 2];
#endif
// playback data width 32bits, capture 16bits--->playback 32bits(valid 24bits) 
static uint8_t DTCM_BSS_LOC playback_buf[DMA_FRAME_NUM][DMA_FRAME_SIZE * ADDA_PLAYBACK_CHAN * 2];
#else
// capture data width 16bits
static uint8_t DTCM_BSS_LOC playback_buf[DMA_FRAME_NUM][DMA_FRAME_SIZE * ADDA_PLAYBACK_CHAN];
#endif

static uint8_t DTCM_BSS_LOC channel_buf[DMA_FRAME_SIZE * ADDA_PLAYBACK_CHAN];
static struct HAL_DMA_DESC_T DTCM_BSS_LOC capture_dma_desc[DMA_FRAME_NUM];
static struct HAL_DMA_DESC_T DTCM_BSS_LOC playback_dma_desc[DMA_FRAME_NUM];
static CQueue app_audio_pcm_queue;

int codec_test_output_pcmpatten(uint8_t *buf, uint32_t len);

int app_audio_pcmbuff_init(uint8_t *buff, uint16_t len)
{
    uint32_t lock;

    lock = int_lock();
    InitCQueue(&app_audio_pcm_queue, len, buff);
    memset(buff, 0x00, len);
    int_unlock(lock);

    return 0;
}

int app_audio_pcmbuff_space(void)
{
    int len;
    uint32_t lock;

    lock = int_lock();
    len = AvailableOfCQueue(&app_audio_pcm_queue);
    int_unlock(lock);

    return len;
}

int app_audio_pcmbuff_length(void)
{
    int len;
    uint32_t lock;

    lock = int_lock();
    len = LengthOfCQueue(&app_audio_pcm_queue);
    int_unlock(lock);

    return len;
}

int app_audio_pcmbuff_put(uint8_t *buff, uint16_t len)
{
    int status;
    uint32_t lock;

    lock = int_lock();
    status = EnCQueue(&app_audio_pcm_queue, buff, len);
    int_unlock(lock);

    return status;
}

int app_audio_pcmbuff_get(uint8_t *buff, uint16_t len)
{
    uint8_t *e1 = NULL, *e2 = NULL;
    uint32_t len1 = 0, len2 = 0;
    int status;
    uint32_t lock;

    lock = int_lock();
    status = PeekCQueue(&app_audio_pcm_queue, len, &e1, &len1, &e2, &len2);
    if (len == (len1+len2)) {
        memcpy(buff,e1,len1);
        memcpy(buff+len1,e2,len2);
        DeCQueue(&app_audio_pcm_queue, 0, len1);
        DeCQueue(&app_audio_pcm_queue, 0, len2);
    } else {
        memset(buff, 0x00, len);
        status = -1;
    }
    int_unlock(lock);

    return status;
}

POSSIBLY_UNUSED
static void inline a2dp_audio_convert_16bit_to_24bit(int32_t *out, int16_t *in, int len)
{
    int i;
    for (i = len - 1; i >= 0; i--) {
        out[i] = ((int32_t)in[i] << 8);
    }
}

/***************************************************************************
 * @brief Get the capture chanx data object
 * 
 * @param cap_buf 
 * @param chx_buf 
 * @param cap_len 
 * @param channel_num 
 * @param channel_map 
 * @return ** uint16_t 
 ***************************************************************************/
uint16_t get_capture_chanx_data(uint8_t *cap_buf, uint8_t *chx_buf, uint16_t cap_len,
                                uint8_t channel_num, uint8_t channel_map)
{
    uint8_t count = 0;
    uint8_t i;
    uint16_t get_len = 0;
#if defined(DAC_24BITS) && defined(ADC_24BITS)
    int32_t *src;
    int32_t *src_end;
    int32_t *dst;
    int32_t *dst_end;
#else
    int16_t *src;
    int16_t *src_end;
    int16_t *dst;
    int16_t *dst_end;
#endif

    get_len = cap_len * ADDA_PLAYBACK_CHAN / ADDA_CAPTURE_CHAN;

#if defined(DAC_24BITS) && defined(ADC_24BITS)
    src = (int32_t *)cap_buf;
    src_end = (int32_t *)(cap_buf + cap_len);
    dst = (int32_t *)chx_buf;
    dst_end = (int32_t *)(chx_buf + get_len);
#else
    src = (int16_t *)cap_buf;
    src_end = (int16_t *)(cap_buf + cap_len);
    dst = (int16_t *)chx_buf;
    dst_end = (int16_t *)(chx_buf + get_len);
#endif

    for (i = 0; i < ADDA_CAPTURE_CHAN; i++) {
        if ((1 << i) & channel_map) {
            count++;
        }
    }

    ASSERT(count == channel_num, "%s Invalid capture chan cfg:\
                chan num=0x%x chan map=0x%x", __func__, channel_num, channel_map);

    while (dst < dst_end) {
        for (i = 0; i < ADDA_CAPTURE_CHAN; i++) {
            if ((1 << i) & channel_map) {
                *dst++ = *src++;
            } else {
                src++;
            }
        }

        if (src >= src_end) {
#if defined(DAC_24BITS) && defined(ADC_24BITS)
            src = (int32_t *)cap_buf;
#else
            src = (int16_t *)cap_buf;
#endif
            break;
        }
    }

    return get_len;
}

static void capture_rx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    uint8_t *buf = NULL;
    uint32_t len = 0;
    uint32_t cur_src_addr = 0;
    static uint32_t fast_stime;
    static uint32_t fast_etime;

    fast_stime = fast_etime;
    fast_etime = hal_fast_sys_timer_get();

    cur_src_addr = hal_audma_get_cur_dst_addr(chan);
    if (cur_src_addr >= (uint32_t)capture_buf[0] && 
        cur_src_addr < (uint32_t)capture_buf[2]) {
        buf = capture_buf[2];
    } else if (cur_src_addr >= (uint32_t)capture_buf[2] &&
        cur_src_addr < (uint32_t)capture_buf[3]) {
        buf = capture_buf[0];
    }

    len = (0xFFF & lli->ctrl) * 2 * 2; // 16-bit = 2 bytes.
#ifdef ADC_24BITS
    len = (0xFFF & lli->ctrl) * 2 * 4; // 24/32-bit = 4 bytes.
#endif
    HAL_DMA_TRACE(0, "rx timer interval:%dus len:%d",
                    FAST_TICKS_TO_US(fast_etime - fast_stime), len);

    len = get_capture_chanx_data(buf, channel_buf, len, 2, 0x3);

#ifdef TEST_ADDA_LOOP
#if defined(DAC_24BITS) && !defined(ADC_24BITS)
    // memset(convert_buf, 0, sizeof(convert_buf));
    // a2dp_audio_convert_16bit_to_24bit(convert_buf, (int16_t *)buf, len / (sizeof(int16_t) / sizeof(uint8_t)));
    a2dp_audio_convert_16bit_to_24bit(convert_buf, (int16_t *)channel_buf, len / (sizeof(int16_t) / sizeof(uint8_t)));
    app_audio_pcmbuff_put((uint8_t *)convert_buf, len * (sizeof(int32_t) / sizeof(uint16_t)));
#else
    // app_audio_pcmbuff_put(buf, len);
    app_audio_pcmbuff_put(channel_buf, len);
#endif
#endif
}

static void playback_tx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    uint8_t *buf = NULL;
    uint32_t len = 0;
    uint32_t cur_src_addr = 0;
    static uint32_t fast_stime;
    static uint32_t fast_etime;

    fast_stime = fast_etime;
    fast_etime = hal_fast_sys_timer_get();

    cur_src_addr = hal_audma_get_cur_src_addr(chan);
    if (cur_src_addr >= (uint32_t)playback_buf[0] &&
        cur_src_addr < (uint32_t)playback_buf[2]) {
        buf = playback_buf[2];
    } else if (cur_src_addr >= (uint32_t)playback_buf[2] &&
        cur_src_addr < (uint32_t)playback_buf[3]) {
        buf = playback_buf[0];
    }

    len = (0xFFF & lli->ctrl) * 2 * 2; // 16-bit = 2 bytes.
#ifdef DAC_24BITS
    len = (0xFFF & lli->ctrl) * 2 * 4; // 24/32-bit = 4 bytes.
#endif
    HAL_DMA_TRACE(0, "tx timer interval:%dus len:%d",
                    FAST_TICKS_TO_US(fast_etime - fast_stime), len);

    if (buf) {
#if defined(TEST_ADDA_LOOP)
        if (app_audio_pcmbuff_length() > 0) {
            app_audio_pcmbuff_get(buf, len);
        } else {
            HAL_DMA_TRACE(0, "app_audio_pcmbuff_length == 0");
        }
#else
        codec_test_output_pcmpatten(buf, len);
#endif
     }
}


void internal_codec_test_adda_loop(void)
{
    int i;
    int ret;
    struct HAL_DMA_CH_CFG_T codec_dma_cfg;

    app_audio_pcmbuff_init(loop_buf, LOOP_BUF_SIZE);

    // Setup codec in DMA, capture
    memset(&codec_dma_cfg, 0, sizeof(codec_dma_cfg));

    codec_dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    //codec_dma_cfg.dst_periph = HAL_AUDMA_PERIPH_QTY; //useless
    codec_dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
    codec_dma_cfg.handler = capture_rx_handler;
    codec_dma_cfg.src = 0; // useless
    codec_dma_cfg.src_bsize = HAL_DMA_BSIZE_1;
    codec_dma_cfg.src_periph = HAL_AUDMA_CODEC_RX;
    codec_dma_cfg.src_tsize = sizeof(capture_buf[0]) / 2;
    codec_dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
    codec_dma_cfg.try_burst = 1;
    codec_dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
#ifdef ADC_24BITS
    codec_dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
    codec_dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
    codec_dma_cfg.src_tsize = sizeof(capture_buf[0]) / 4;
#endif
    codec_dma_cfg.ch = hal_audma_get_chan(codec_dma_cfg.src_periph, HAL_DMA_HIGH_PRIO);

    for (i = 0; i < DMA_FRAME_NUM; i++) {
        codec_dma_cfg.dst = (uint32_t)&capture_buf[i][0];
        ret = hal_audma_init_desc(&capture_dma_desc[i], &codec_dma_cfg, 
        &capture_dma_desc[(i + 1) % DMA_FRAME_NUM], (i + 1) % (DMA_FRAME_NUM / 2) == 0);
        ASSERT(ret == 0, "Failed to hal_audma_init_desc for capture");
    }
    ret = hal_audma_sg_start(&capture_dma_desc[0], &codec_dma_cfg);
    ASSERT(ret == 0, "Failed to start dma sg for capture");

    // Setup codec out DMA, playback
    memset(&codec_dma_cfg, 0, sizeof(codec_dma_cfg));

    codec_dma_cfg.dst = 0; // useless
    codec_dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    codec_dma_cfg.dst_periph = HAL_AUDMA_CODEC_TX;
    codec_dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
    codec_dma_cfg.handler = playback_tx_handler;
    codec_dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    //codec_dma_cfg.src_periph = HAL_AUDMA_PERIPH_QTY; // useless
    codec_dma_cfg.src_tsize = sizeof(playback_buf[0]) / 2;
    codec_dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
    codec_dma_cfg.try_burst = 1;
    codec_dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
#ifdef DAC_24BITS
    codec_dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
    codec_dma_cfg.src_tsize = sizeof(playback_buf[0]) / 4;
    codec_dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
#endif
    codec_dma_cfg.ch = hal_audma_get_chan(codec_dma_cfg.dst_periph, HAL_DMA_HIGH_PRIO);

    for (i = 0; i < DMA_FRAME_NUM; i++) {
        codec_dma_cfg.src = (uint32_t)&playback_buf[i][0];
        ret = hal_audma_init_desc(&playback_dma_desc[i], &codec_dma_cfg, 
        &playback_dma_desc[(i + 1) % DMA_FRAME_NUM], (i + 1) % (DMA_FRAME_NUM / 2) == 0);
        ASSERT(ret == 0, "Failed to hal_audma_init_desc for playback");
    }
    ret = hal_audma_sg_start(&playback_dma_desc[0], &codec_dma_cfg);
    ASSERT(ret == 0, "Failed to start dma sg for playback");
}
