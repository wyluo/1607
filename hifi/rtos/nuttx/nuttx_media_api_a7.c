/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <nuttx/config.h>
#include <debug.h>
#if defined(CONFIG_AUDIO)
#include "cmsis_os.h"
#include "cmsis.h"
#include "fcntl.h"
#include "strings.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include <time.h>
#include "hal_sleep.h"
#include "nuttx/audio/audio.h"
#include "hal_aud.h"
#include "nuttx/kmalloc.h"
#include "tgt_hardware.h"
#include "transq_msg.h"
#include "mcu_audio.h"
#include "a7_cmd.h"
#include "hal_location.h"

static sem_t transq_tx_sem;
static sem_t af_lock;

#define nuttx_med_tx_wait_done(p) \
do{ \
    if(transq_msg_tx(p)) { \
            sem_wait(&transq_tx_sem); \
    } \
}while(0)

static inline void af_lock_thread(void)
{
    sem_wait(&af_lock);
}

static inline void af_unlock_thread(void)
{
    sem_post(&af_lock);
}

#define ALIGNED4                        ALIGNED(4)
#define CAPTURE_SIZE_RATIO 2

static SYNC_FLAGS_LOC uint8_t ALIGNED4 capture_buf[_CAPTURE_SIZE*CAPTURE_SIZE_RATIO];
static uint8_t *p_capture_buf = capture_buf;
static SYNC_FLAGS_LOC uint8_t ALIGNED4 playback_buf[PLAYBACK_SIZE*CAPTURE_SIZE_RATIO];
static uint8_t *p_playback_buf = playback_buf;
static SYNC_FLAGS_LOC TRANSQ_MSG_T transq_msg;//must be uncached static parameter
static TRANSQ_MSG_T *p_transq_msg = &transq_msg;

#define BT_AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))

#define CONFIG_AUDIO_BES_FRAME_MS 32

typedef uint32_t (*nuttx_med_codec_dma_callback_t)(uint8_t *buf, uint32_t len);

enum AF_RESULT_T{
    AF_RES_SUCCESS = 0,
    AF_RES_FAILD = 1
};

typedef struct {
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;
    uint8_t *dma_buffer;
    uint32_t buffer_len;
    uint32_t priv;
} nuttx_med_stream_t;

static uint16_t nuttx_med_volume_default = 4;
nuttx_med_codec_dma_callback_t capture_callbak_forward=NULL;
nuttx_med_codec_dma_callback_t playback_callbak_forward=NULL;

uint32_t nuttx_med_open(struct audio_caps_s *caps, nuttx_med_codec_dma_callback_t *callback, bool is_alsa_api)
{
    int channel = caps->ac_channels;
    int rate = caps->ac_controls.hw[0];
    int format = caps->ac_controls.b[2];
    swarn("%s", __FUNCTION__);
    
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)kumm_malloc(sizeof(nuttx_med_stream_t));
    if (new_stream == NULL)
    {
        return NULL;
    }
    memset(new_stream,0,sizeof(nuttx_med_stream_t));
    
    struct TRANSQ_MSG_AF_CONFIG_T *p_stream_cfg = (struct TRANSQ_MSG_AF_CONFIG_T *)kumm_malloc(sizeof(struct TRANSQ_MSG_AF_CONFIG_T));
    // pack stream_cfg
    p_stream_cfg->channel_map = caps->ac_chmap;
    if (p_stream_cfg->channel_map == 0)
        p_stream_cfg->channel_map = ~(0xffff<<channel);
    p_stream_cfg->bits = format;
    p_stream_cfg->channel_num = channel;
    p_stream_cfg->chan_sep_buf = 0;
    p_stream_cfg->sample_rate = rate;
    p_stream_cfg->device = AUD_STREAM_USE_INT_CODEC;
    af_lock_thread();
    if (caps->ac_type == AUDIO_TYPE_INPUT)
    {
        p_stream_cfg->vol = TGT_ADC_VOL_LEVEL_7;
        p_stream_cfg->io_path = AUD_INPUT_PATH_MAINMIC;
        p_stream_cfg->data_ptr = p_capture_buf;
        p_stream_cfg->data_size = (rate / 1000 * channel * CONFIG_AUDIO_BES_FRAME_MS)*(format/8)*2;
        swarn("%s, %d data_ptr=%p, data_size=%d[%dms]", __func__, __LINE__, p_stream_cfg->data_ptr, p_stream_cfg->data_size, CONFIG_AUDIO_BES_FRAME_MS);
        capture_callbak_forward = callback;
        new_stream->buffer_len = p_stream_cfg->data_size/2;
        new_stream->stream = AUD_STREAM_CAPTURE;
    }
    else if (caps->ac_type == AUDIO_TYPE_OUTPUT)
    {
        p_stream_cfg->vol = TGT_VOLUME_LEVEL_15;
        p_stream_cfg->io_path = AUD_OUTPUT_PATH_SPEAKER;
        p_stream_cfg->data_ptr = p_playback_buf;
        p_stream_cfg->data_size = (rate / 1000 * channel* CONFIG_AUDIO_BES_FRAME_MS)*(format/8)*2;;
        playback_callbak_forward = callback;        
        new_stream->buffer_len = p_stream_cfg->data_size/2;
        new_stream->stream = AUD_STREAM_PLAYBACK;
    }
    af_unlock_thread();
    new_stream->priv = (uint32_t)p_stream_cfg;
    return (uint32_t)new_stream;
}

static void nuttx_med_capture_callback(void *param)
{
    static uint32_t cnt;
#if 0
    if ((cnt++ % 60) == 0)
        swarn("A7 capture cnt:%u", cnt);
#endif
    TRANSQ_MSG_T *msg = (TRANSQ_MSG_T *)param;
    if (msg->type == TRANSQ_MSG_TYPE_AF_CAPTURE_IRQ) {
        uint8_t *buf = msg->msg.stream_buf.buf;
        uint32_t len = msg->msg.stream_buf.len;
        //swarn("capture_callback msg=0x%x,buf=0x%x,len=%d",msg,buf,len);
        //a7_record_process_hook(buf,len);
        if (capture_callbak_forward)
            capture_callbak_forward(buf, len);
    } else if (msg->type == TRANSQ_MSG_TYPE_AF_CAPTURE_START) {
        swarn("%s TRANSQ_MSG_TYPE_AF_CAPTURE_START", __FUNCTION__);
    } else if (msg->type == TRANSQ_MSG_TYPE_AF_CAPTURE_STOP) {
        swarn("%s TRANSQ_MSG_TYPE_AF_CAPTURE_STOP", __FUNCTION__);
    }
}

static void nuttx_med_playback_callback(void *param)
{
    static uint32_t cnt;
    if ((cnt++ % 60) == 0)
        swarn("A7 playback cnt:%u", cnt);
    TRANSQ_MSG_T *msg = (TRANSQ_MSG_T *)param;
    if (msg->type == TRANSQ_MSG_TYPE_AF_PLAYBACK_IRQ) {
        uint8_t *buf = msg->msg.stream_buf.buf;
        uint32_t len = msg->msg.stream_buf.len;
        //swarn("playback_callback msg=0x%x,buf=0x%x,len=%d",msg,buf,len);
        if (playback_callbak_forward)
            playback_callbak_forward(buf, len);
    } else if (msg->type == TRANSQ_MSG_TYPE_AF_PLAYBACK_START) {
        swarn("%s TRANSQ_MSG_TYPE_AF_PLAYBACK_START", __FUNCTION__);
    } else if (msg->type == TRANSQ_MSG_TYPE_AF_PLAYBACK_STOP) {
        swarn("%s TRANSQ_MSG_TYPE_AF_PLAYBACK_STOP", __FUNCTION__);
    }
}

int nuttx_med_write(uint32_t h, uint8_t *buf, uint32_t size)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;	
    ASSERT(0,"Wrong API used:%s",__func__);
}

int nuttx_med_start(uint32_t h)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    swarn("%s :%d", __FUNCTION__,new_stream->stream);
    af_lock_thread();
    memset(p_transq_msg, 0, sizeof(TRANSQ_MSG_T));
    struct TRANSQ_MSG_AF_CONFIG_T *p_stream_cfg = &p_transq_msg->msg.stream_cfg;
    memcpy(p_stream_cfg,(const void *)new_stream->priv,sizeof(struct TRANSQ_MSG_AF_CONFIG_T));
    if (new_stream->stream == AUD_STREAM_CAPTURE)
        p_transq_msg->type = TRANSQ_MSG_TYPE_AF_CAPTURE_START;
    else if (new_stream->stream == AUD_STREAM_PLAYBACK)
        p_transq_msg->type = TRANSQ_MSG_TYPE_AF_PLAYBACK_START;
    p_transq_msg->pri = HAL_TRANSQ_PRI_HIGH;
    transq_msg_tx(p_transq_msg);
    af_unlock_thread();
    swarn("%s end", __FUNCTION__);
    return 0;
}

int nuttx_med_stop(uint32_t h)
{
    return 0;
}

int nuttx_med_close(uint32_t h)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    swarn("%s :%d", __FUNCTION__,new_stream->stream);
    af_lock_thread();
    memset(p_transq_msg, 0, sizeof(TRANSQ_MSG_T));
    if (new_stream->stream == AUD_STREAM_CAPTURE)
        p_transq_msg->type = TRANSQ_MSG_TYPE_AF_CAPTURE_STOP;
    else if (new_stream->stream == AUD_STREAM_PLAYBACK)
        p_transq_msg->type = TRANSQ_MSG_TYPE_AF_PLAYBACK_STOP;
    p_transq_msg->pri = HAL_TRANSQ_PRI_HIGH;
    transq_msg_tx(p_transq_msg);
    kumm_free((const void *)new_stream->priv);
    kumm_free(new_stream);
    af_unlock_thread();
    swarn("%s end", __FUNCTION__);
    return 0;
}

int nuttx_med_buffer_size(uint32_t h)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    return new_stream->buffer_len;
}

void nuttx_med_volume_set(uint32_t h, uint16_t vol_percent)
{
#if 0
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    if (new_stream == NULL)
        nuttx_med_volume_default = vol_percent*16/1000;
    else
    {    
        {
            uint32_t ret;
            struct AF_STREAM_CONFIG_T *stream_cfg = NULL;
            ret = af_stream_get_cfg(new_stream->id, new_stream->stream, &stream_cfg, false);
            if (ret == 0) {
                stream_cfg->vol = vol_percent*16/1000;
                af_stream_setup(new_stream->id, new_stream->stream, stream_cfg);
            }
        }
    }
#endif
}

static void set_transq_tx_done(void *param)
{
    sem_post(&transq_tx_sem);
}

static void a7_cmd_callback(void *param)
{
    TRANSQ_MSG_T *msg = (TRANSQ_MSG_T *)param;
    A7_CMD_T *cmd = msg->user_data;
    if (msg->type != TRANSQ_MSG_TYPE_CMD) {
        swarn("%s type=%d, should be TRANSQ_MSG_TYPE_CMD!\n", __FUNCTION__, msg->type);
        return;
    }
    swarn("a7_cmd_callback cmd->type=%d,p1=%d,p2=%d",cmd->type,cmd->p1,cmd->p2);
    switch (cmd->type) {
        case A7_CMD_TYPE_DEBUG_MM:
            break;
        case A7_CMD_TYPE_AUDIO_DUMP:
            break;
        case A7_CMD_TYPE_UART2_TRACE:
            break;
        case A7_CMD_TYPE_STATPRINT:
            break;
        case A7_CMD_TYPE_PANIC:
            __asm__ __volatile__("udf":::"memory");
            break;
        case A7_CMD_TYPE_HEAP_INIT:
            break;
        case A7_CMD_TYPE_HANDSHAKE:
            break;
        default:
            break;
    }
}

void nuttx_med_transmsg_init(void)
{
    sem_init(&transq_tx_sem, 0, 0);
    sem_init(&af_lock,0,1);
    transq_msg_register(TRANSQ_MSG_TYPE_CMD, a7_cmd_callback, false);
    transq_msg_register(TRANSQ_MSG_TYPE_AF_CAPTURE_IRQ, nuttx_med_capture_callback, false);    
    transq_msg_register(TRANSQ_MSG_TYPE_AF_PLAYBACK_IRQ, nuttx_med_playback_callback, false);
}

#endif
