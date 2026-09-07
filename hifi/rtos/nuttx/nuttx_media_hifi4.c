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
#include "audioflinger.h"
#include "hal_aud.h"
#include "nuttx/kmalloc.h"
#include "tgt_hardware.h"
#if defined(ALSA_DEAMON_ENABLE)
#include "alsa.h"
#endif
//#include "audio_process.h"
#include "hal_location.h"
#include "bt_sco_codec.h"

#define BT_AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))

#if 1
#define CONFIG_AUDIO_BES_FRAME_MS   20
#define CONFIG_AUDIO_BES_BT_FRAME_MS 15
#else
#define CONFIG_AUDIO_BES_FRAME_MS 32
#endif

#define CONFIG_FIX_BUFFER
#define CONFIG_USE_SRAM

#define CONFIG_AUDIO_BES_BUFFER_ALIGN (0x10)
#define CONFIG_AUDIO_BES_BUFFER_MASK  (0x0f)

typedef uint32_t (*nuttx_audio_dma_callback_t)(uint8_t *buf, uint32_t len);
void nuttx_med_process_open(struct AF_STREAM_CONFIG_T *stream_cfg);
void nuttx_med_process_close();
extern int bes_global_shmem_get_audio_shmem(unsigned int *addr, unsigned int *len);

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
    uint32_t channel_num;
    bt_sco_codec_t *g_bt_sco_codec_ptr;
} nuttx_med_stream_t;

typedef struct
{
    bool capture_open;
    bool playback_open;
} sco_stream_state_t;

static uint16_t nuttx_med_volume_current = 8;
static nuttx_med_stream_t *current_stream;
#ifdef CONFIG_FIX_BUFFER

#define CAPTURE_BUF_OFFSET          (0)
#define CAPTURE_BUF_SIZE            (48*2*3*CONFIG_AUDIO_BES_FRAME_MS*2)
#define PLAYBACK_BUF_OFFSET         (CAPTURE_BUF_OFFSET + CAPTURE_BUF_SIZE)
#define PLAYBACK_BUF_SIZE           (48*2*2*CONFIG_AUDIO_BES_FRAME_MS*2)
#define BTCAPTURE_BUF_OFFSET        (PLAYBACK_BUF_OFFSET + PLAYBACK_BUF_SIZE)
#define BTCAPTURE_BUF_SIZE          (16*2*1*CONFIG_AUDIO_BES_BT_FRAME_MS*2)
#define BTPLAYBACK_BUF_OFFSET       (BTCAPTURE_BUF_OFFSET + BTCAPTURE_BUF_SIZE)
#define BTPLAYBACK_BUF_SIZE         (16*2*1*CONFIG_AUDIO_BES_BT_FRAME_MS*2)
#define BTPLAYBACK_BUF_OFFSET_END   (BTPLAYBACK_BUF_OFFSET + BTPLAYBACK_BUF_SIZE)

#ifndef CONFIG_USE_SRAM
static uint8_t capture_buf[CAPTURE_BUF_SIZE];
static uint8_t playback_buf[PLAYBACK_BUF_SIZE];
static uint8_t btcapture_buf[BTCAPTURE_BUF_SIZE];
static uint8_t btplayback_buf[BTPLAYBACK_BUF_SIZE];
#endif
#endif
sco_stream_state_t sco_state = {false, false};
int nuttx_med_sco_open(nuttx_med_stream_t *bt_stream,  enum AUD_SAMPRATE_T sample_rate, sco_stream_state_t *sco_state)
{
    if (sample_rate == AUD_SAMPRATE_16000)
        bt_stream->g_bt_sco_codec_ptr = &bt_sco_codec_msbc;
    else if (sample_rate == AUD_SAMPRATE_8000)
        bt_stream->g_bt_sco_codec_ptr = &bt_sco_codec_cvsd;
    else
        return ERROR;

    if (!sco_state->capture_open && !sco_state->playback_open)
        bt_stream->g_bt_sco_codec_ptr->init(sample_rate);

    if (bt_stream->stream == AUD_STREAM_CAPTURE)
        sco_state->capture_open = true;
    else
        sco_state->playback_open = true;

    return OK;
}

void nuttx_med_sco_close(nuttx_med_stream_t *bt_stream, sco_stream_state_t *sco_state)
{
    if (bt_stream->stream == AUD_STREAM_CAPTURE)
        sco_state->capture_open = false;
    else
        sco_state->playback_open = false;

    if (!sco_state->capture_open && !sco_state->playback_open)
    {
        bt_stream->g_bt_sco_codec_ptr->deinit();
    }
    bt_stream->g_bt_sco_codec_ptr = NULL;
}

uint32_t nuttx_audio_codec_open(struct audio_caps_s *caps, nuttx_audio_dma_callback_t *callback, bool is_alsa_api)
{
    swarn("%s",__func__);
    int channel = caps->ac_channels;
    uint8_t *dma_buffer = NULL;
    int rate = caps->ac_controls.hw[0];
    int format = caps->ac_controls.b[2];
    struct AF_STREAM_CONFIG_T stream_cfg = {0};
    stream_cfg.handler = (AF_STREAM_HANDLER_T)callback;
    stream_cfg.channel_num = channel;
    stream_cfg.channel_map = caps->ac_chmap;
    if (stream_cfg.channel_map == 0)
        stream_cfg.channel_map = ~(0xffffffff<<channel);

    stream_cfg.bits = format;
    stream_cfg.sample_rate = rate;
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)kumm_malloc(sizeof(nuttx_med_stream_t));
    if (new_stream == NULL)
    {
        return (uint32_t)NULL;
    }
    memset(new_stream,0,sizeof(nuttx_med_stream_t));
#if defined(ALSA_DEAMON_ENABLE)
    if (is_alsa_api)
    {
        alsa_handle_t *hander = NULL;
        alsa_mode_t mode = caps->ac_type == AUDIO_TYPE_OUTPUT ? ALSA_MODE_OUT : ALSA_MODE_IN;
        if (format == 8)
           format = ALSA_PCM_FORMAT_S8;
        else if (format == 16)
            format = ALSA_PCM_FORMAT_S16_LE;
        else if (format == 24)
            format = ALSA_PCM_FORMAT_S24_LE;
        else if (format == 32)
            format = ALSA_PCM_FORMAT_S32_LE;
        hander = alsa_open((alsa_mode_t)mode, rate, channel, (alsa_pcm_format_t)format);
        new_stream->priv = (uint32_t)hander;
        return (uint32_t)new_stream;
    }
    else
#endif
    {
        af_lock_thread();
        if (caps->ac_type == AUDIO_TYPE_INPUT)
        {
            stream_cfg.vol = 16;
            stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
            //stream_cfg.channel_map |= AUD_VMIC_MAP_VMIC1;
            stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
            stream_cfg.channel_map = AUD_CHANNEL_MAP_DIGMIC_CH0;
            stream_cfg.data_size = ((rate * stream_cfg.channel_num * CONFIG_AUDIO_BES_FRAME_MS) / 1000) * (format / 8) * 2;
            if (stream_cfg.data_size % CONFIG_AUDIO_BES_BUFFER_ALIGN)
              {
                stream_cfg.data_size -= CONFIG_AUDIO_BES_BUFFER_ALIGN - (stream_cfg.data_size & CONFIG_AUDIO_BES_BUFFER_MASK);
              }
#if defined(CONFIG_FIX_BUFFER)
            #ifdef CONFIG_USE_SRAM
            unsigned int shmem_addr, shmem_len;
            bes_global_shmem_get_audio_shmem(&shmem_addr, &shmem_len);
            assert(BTPLAYBACK_BUF_OFFSET_END <= shmem_len);

            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(shmem_addr + CAPTURE_BUF_OFFSET);
            assert(CAPTURE_BUF_SIZE >= stream_cfg.data_size);
            #else
            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(capture_buf);
            assert(sizeof(capture_buf) >= stream_cfg.data_size);
            #endif
#else
            dma_buffer = kumm_malloc(stream_cfg.data_size);
            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(dma_buffer);
#endif
            if (stream_cfg.data_ptr == NULL)
            {
                af_unlock_thread();
                return (uint32_t)NULL;
            }
	    memset(stream_cfg.data_ptr, 0x00, stream_cfg.data_size);
            if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg) != AF_RES_SUCCESS)
            {
                af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
                af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
                if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg) != AF_RES_SUCCESS)
                {
#if !defined(CONFIG_FIX_BUFFER)
                    if (dma_buffer)
                        kumm_free(dma_buffer);
#endif
                    kumm_free(new_stream);
                    af_unlock_thread();
                    return (uint32_t)NULL;
                }
            }
#if defined(AUDIO_DEBUG)
            audio_dump_init((rate/1000)*CONFIG_AUDIO_BES_FRAME_MS, stream_cfg.bits/8, stream_cfg.channel_num);
#endif
            new_stream->stream = AUD_STREAM_CAPTURE;
        }
        else if (caps->ac_type == AUDIO_TYPE_OUTPUT)
        {
            stream_cfg.vol = nuttx_med_volume_current;
            stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
#ifdef CONFIG_PLAYBACK_USE_I2S
            stream_cfg.device = AUD_STREAM_USE_I2S1_MASTER;
#if defined(CONFIG_PLAYBACK_I2S_DEVICE_ID) && (CONFIG_PLAYBACK_I2S_DEVICE_ID == 0)
            stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
#elif defined(CONFIG_PLAYBACK_I2S_DEVICE_ID) && (CONFIG_PLAYBACK_I2S_DEVICE_ID == 1)
            stream_cfg.device = AUD_STREAM_USE_I2S1_MASTER;
#endif
            stream_cfg.channel_num = 2;
#else /*CONFIG_PLAYBACK_USE_I2S*/
            stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
            if (stream_cfg.channel_num == 1)
                stream_cfg.channel_map = AUD_CHANNEL_MAP_CH1; //Right Channel first
#endif /*CONFIG_PLAYBACK_USE_I2S*/
            stream_cfg.data_size = ((rate * stream_cfg.channel_num * CONFIG_AUDIO_BES_FRAME_MS) / 1000) * (format / 8) * 2;
#if defined(CONFIG_FIX_BUFFER)
            #ifdef CONFIG_USE_SRAM
            unsigned int shmem_addr, shmem_len;
            bes_global_shmem_get_audio_shmem(&shmem_addr, &shmem_len);
            assert(BTPLAYBACK_BUF_OFFSET_END <= shmem_len);

            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(shmem_addr + PLAYBACK_BUF_OFFSET);
            assert(PLAYBACK_BUF_SIZE >= stream_cfg.data_size);
            #else
            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(playback_buf);
            assert(sizeof(playback_buf) >= stream_cfg.data_size);
            #endif
#else
            dma_buffer = kumm_malloc(stream_cfg.data_size);
            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(dma_buffer);
#endif
            if (stream_cfg.data_ptr == NULL)
            {
                kumm_free(new_stream);
                af_unlock_thread();
                return (uint32_t)NULL;
            }
	    memset(stream_cfg.data_ptr, 0x00, stream_cfg.data_size);
            if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg) != AF_RES_SUCCESS)
            {
                af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#if defined(CONFIG_BES_AUDIO_PROCESS)
                nuttx_med_process_close();
#endif
                af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
                if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg) != AF_RES_SUCCESS)
                {
#if !defined(CONFIG_FIX_BUFFER)
                    if (dma_buffer)
                        kumm_free(dma_buffer);
#endif
                    kumm_free(new_stream);
                    af_unlock_thread();
                    return (uint32_t)NULL;
                }
            }
#if defined(CONFIG_BES_AUDIO_PROCESS)
            nuttx_med_process_open(&stream_cfg);
#endif
            new_stream->stream = AUD_STREAM_PLAYBACK;
            current_stream = new_stream;
        }
        af_unlock_thread();
        new_stream->buffer_len = stream_cfg.data_size/2;
        new_stream->dma_buffer = dma_buffer;
        new_stream->id = AUD_STREAM_ID_0;
        new_stream->channel_num = stream_cfg.channel_num;
        return (uint32_t)new_stream;
    }
}

uint32_t nuttx_audio_btpcm_open(struct audio_caps_s *caps, nuttx_audio_dma_callback_t *callback)
{
    swarn("%s",__func__);
    uint8_t *dma_buffer = NULL;
    struct AF_STREAM_CONFIG_T stream_cfg = {0};
    int rate = caps->ac_controls.hw[0];
    int format = caps->ac_controls.b[2];
    stream_cfg.bits = format;
    stream_cfg.sample_rate = rate;
    stream_cfg.handler = (AF_STREAM_HANDLER_T)callback;
    stream_cfg.channel_num = caps->ac_channels;
    stream_cfg.device = AUD_STREAM_USE_BT_PCM;
    stream_cfg.data_size = ((rate * stream_cfg.channel_num * CONFIG_AUDIO_BES_BT_FRAME_MS) / 1000) * (format / 8) * 2;
    if(stream_cfg.sample_rate == AUD_SAMPRATE_16000)
    {
        stream_cfg.data_size /= 2;
        //swarn("Bad sample rate for sco:%s stream_cfg.sample_rate %d",__func__,stream_cfg.sample_rate);
        //return NULL;


    }
#if defined(CONFIG_FIX_BUFFER)
    #ifdef CONFIG_USE_SRAM
    unsigned int shmem_addr, shmem_len;
    bes_global_shmem_get_audio_shmem(&shmem_addr, &shmem_len);
    assert(BTPLAYBACK_BUF_OFFSET_END <= shmem_len);

    if (caps->ac_type == AUDIO_TYPE_INPUT) {
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(shmem_addr + BTCAPTURE_BUF_OFFSET);
        assert(BTCAPTURE_BUF_SIZE >= stream_cfg.data_size);
    } else {
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(shmem_addr + BTPLAYBACK_BUF_OFFSET);
        assert(BTPLAYBACK_BUF_SIZE >= stream_cfg.data_size);
    }
    #else
    if (caps->ac_type == AUDIO_TYPE_INPUT) {
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(btcapture_buf);
        assert(sizeof(btcapture_buf) >= stream_cfg.data_size);
    } else {
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(btplayback_buf);
        assert(sizeof(btplayback_buf) >= stream_cfg.data_size);
    }
    #endif
#else
    dma_buffer = kumm_malloc(stream_cfg.data_size);
    stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(dma_buffer);
#endif

    memset(stream_cfg.data_ptr, 0x00, stream_cfg.data_size);
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)kumm_malloc(sizeof(nuttx_med_stream_t));
    if (new_stream == NULL)
    {
        return (uint32_t)NULL;
    }
    memset(new_stream,0,sizeof(nuttx_med_stream_t));

    af_lock_thread();
    if (caps->ac_type == AUDIO_TYPE_INPUT)
    {
        af_stream_open(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE, &stream_cfg);
        new_stream->stream = AUD_STREAM_CAPTURE;
    }
    else if (caps->ac_type == AUDIO_TYPE_OUTPUT)
    {
        af_stream_open(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK, &stream_cfg);
        new_stream->stream = AUD_STREAM_PLAYBACK;
    }

    if (nuttx_med_sco_open(new_stream, stream_cfg.sample_rate, &sco_state) != OK)
    {
#if !defined(CONFIG_FIX_BUFFER)
        swarn("Bad sample rate for sco:%s sample_rate %d",__func__,sample_rate);
        kmm_free(dma_buffer);
#endif
        af_unlock_thread();
        return (uint32_t)NULL;
    }
    af_unlock_thread();
    new_stream->buffer_len = stream_cfg.data_size/2;
    new_stream->dma_buffer = dma_buffer;
    new_stream->id = AUD_STREAM_ID_1;
    new_stream->channel_num = stream_cfg.channel_num;
    return (uint32_t)new_stream;
}

#if defined(CONFIG_PLAYBACK_USE_I2S1) || defined(CONFIG_CAPTURE_USE_I2S1)
static uint32_t nuttx_audio_i2s_open(const struct audio_caps_s *caps, nuttx_audio_dma_callback_t *callback,
            enum AUD_STREAM_ID_T stream_id, enum AUD_STREAM_USE_DEVICE_T device)
{
    uint8_t *dma_buffer = NULL;
    struct AF_STREAM_CONFIG_T stream_cfg = {0};
    int rate = caps->ac_controls.hw[0];
    int format = caps->ac_controls.b[2];
    stream_cfg.bits = format;
    stream_cfg.sample_rate = rate;
    stream_cfg.handler = (AF_STREAM_HANDLER_T)callback;
    stream_cfg.channel_num = caps->ac_channels;
    stream_cfg.device = device;
    stream_cfg.data_size = ((rate * stream_cfg.channel_num * CONFIG_AUDIO_BES_FRAME_MS) / 1000) * (format / 8) * 2;
    syslog(1, "%s %d: data_size %d, device %d\n", __func__, __LINE__, stream_cfg.data_size, device);
    dma_buffer = kumm_malloc(stream_cfg.data_size);
    stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(dma_buffer);
    if (stream_cfg.data_ptr == NULL){
        return (uint32_t)NULL;
    }
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)kumm_malloc(sizeof(nuttx_med_stream_t));
    if (new_stream == NULL){
        if (dma_buffer){
            kumm_free(dma_buffer);
            dma_buffer = NULL;
        }
        return (uint32_t)NULL;
    }
    memset(new_stream, 0, sizeof(nuttx_med_stream_t));
    af_lock_thread();
    if (caps->ac_type == AUDIO_TYPE_INPUT){
        af_stream_open(stream_id, AUD_STREAM_CAPTURE, &stream_cfg);
        new_stream->stream = AUD_STREAM_CAPTURE;
    } else if (caps->ac_type == AUDIO_TYPE_OUTPUT){
        af_stream_open(stream_id, AUD_STREAM_PLAYBACK, &stream_cfg);
        new_stream->stream = AUD_STREAM_PLAYBACK;
    }
    af_unlock_thread();
    new_stream->buffer_len = stream_cfg.data_size / 2;
    new_stream->dma_buffer = dma_buffer;
    new_stream->id = stream_id;
    new_stream->channel_num = stream_cfg.channel_num;
    return (uint32_t)new_stream;
}

uint32_t nuttx_audio_i2s_slave_open(const struct audio_caps_s *caps, nuttx_audio_dma_callback_t *callback)
{
    enum AUD_STREAM_USE_DEVICE_T device = AUD_STREAM_USE_I2S0_SLAVE;
#if defined(CONFIG_PLAYBACK_I2S1_DEVICE_ID) && (CONFIG_PLAYBACK_I2S1_DEVICE_ID == 0)
    device = AUD_STREAM_USE_I2S0_SLAVE;
#elif defined(CONFIG_PLAYBACK_I2S1_DEVICE_ID) && (CONFIG_PLAYBACK_I2S1_DEVICE_ID == 1)
    device = AUD_STREAM_USE_I2S1_SLAVE;
#endif
    return nuttx_audio_i2s_open(caps, callback, AUD_STREAM_ID_2, device);
}

uint32_t nuttx_audio_i2s_master_open(const struct audio_caps_s *caps, nuttx_audio_dma_callback_t *callback)
{
    enum AUD_STREAM_USE_DEVICE_T device = AUD_STREAM_USE_I2S0_MASTER;
#if defined(CONFIG_CAPTURE_I2S1_DEVICE_ID) && (CONFIG_CAPTURE_I2S1_DEVICE_ID == 0)
    device = AUD_STREAM_USE_I2S0_MASTER;
#elif defined(CONFIG_CAPTURE_I2S1_DEVICE_ID) && (CONFIG_CAPTURE_I2S1_DEVICE_ID == 1)
    device = AUD_STREAM_USE_I2S1_MASTER;
#endif
    return nuttx_audio_i2s_open(caps, callback, AUD_STREAM_ID_2, device);
}
#endif

int nuttx_med_write(uint32_t h, uint8_t *buf, uint32_t size)
{
#if defined(ALSA_DEAMON_ENABLE)
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    if (new_stream->priv != NULL)
        return alsa_write((alsa_handle_t *)new_stream->priv,buf,size);
    else
#endif
        ASSERT(0,"Wrong API used:%s",__func__);
}

int nuttx_med_start(uint32_t h)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    if (new_stream == NULL)
        return -1;
#if defined(ALSA_DEAMON_ENABLE)
    if (new_stream->priv != NULL)
        return alsa_start((alsa_handle_t *)new_stream->priv);
#endif
    {
        af_lock_thread();
        int ret = af_stream_start(new_stream->id, new_stream->stream);
        if (ret == AF_RES_FAILD)
        {
            af_stream_close(new_stream->id, new_stream->stream);
#if !defined(CONFIG_FIX_BUFFER)
            if (new_stream->dma_buffer != NULL)
                kumm_free(new_stream->dma_buffer);
#endif
            kumm_free(new_stream);
        }
        af_unlock_thread();
        return -ret;
    }
}

#if defined(CONFIG_BES_AUDIO_PROCESS)
uint8_t POSSIBLY_UNUSED *nuttx_eq_buff = NULL;
void nuttx_med_process_open(struct AF_STREAM_CONFIG_T *stream_cfg)
{
    uint32_t POSSIBLY_UNUSED eq_buff_size = 0;
    uint8_t POSSIBLY_UNUSED play_samp_size;
#if defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
        eq_buff_size = stream_cfg.data_size*2;
#elif defined(__HW_FIR_EQ_PROCESS__) && !defined(__HW_IIR_EQ_PROCESS__)

        play_samp_size = (stream_cfg.bits <= AUD_BITS_16) ? 2 : 4;
#if defined(CHIP_BEST2000)
        eq_buff_size = stream_cfg.data_size * sizeof(int32_t) / play_samp_size;
#elif defined(CHIP_BEST1000)
        eq_buff_size = stream_cfg.data_size * sizeof(int16_t) / play_samp_size;
#elif defined(CHIP_BEST2300) || defined(CHIP_BEST2300P)
        eq_buff_size = stream_cfg.data_size;
#endif
#elif !defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
        eq_buff_size = stream_cfg.data_size;
#else
        eq_buff_size = 0;
        nuttx_eq_buff = NULL;
#endif

        if(eq_buff_size > 0)
        {
            nuttx_eq_buff = kumm_malloc(eq_buff_size);
        }
#ifdef EQ_DRC_IN_CP
        audio_process_cp_open(stream_cfg->sample_rate, stream_cfg->bits, stream_cfg->channel_num, stream_cfg->data_size/(stream_cfg->bits <= AUD_BITS_16 ? 2 : 4)/2, nuttx_eq_buff, eq_buff_size);
#else
        audio_process_open(stream_cfg->sample_rate, stream_cfg->bits, stream_cfg->channel_num, stream_cfg->channel_num, stream_cfg->data_size/stream_cfg->channel_num/(stream_cfg->bits <= AUD_BITS_16 ? 2 : 4)/2, nuttx_eq_buff, eq_buff_size);
#endif
// disable audio eq config on a2dp start for audio tuning tools
#ifndef __PC_CMD_UART__
#ifdef __SW_IIR_EQ_PROCESS__
        extern const IIR_CFG_T * const audio_eq_sw_iir_cfg_list[];
        audio_eq_set_cfg(NULL,audio_eq_sw_iir_cfg_list[0],AUDIO_EQ_TYPE_SW_IIR);
#else
#error "eq type not set";
#endif
#endif
}

void nuttx_med_process_close()
{
#ifdef EQ_DRC_IN_CP
    audio_process_cp_close();
#else
    audio_process_close();
#endif
    if (nuttx_eq_buff != NULL)
    {
        kumm_free(nuttx_eq_buff);
        nuttx_eq_buff = NULL;
    }
}
#endif

#if defined(AUDIO_DEBUG)
#define FRAME_LEN (16000 / 1000 * CONFIG_AUDIO_BES_FRAME_MS)
short dump_mic1[FRAME_LEN];
short dump_mic2[FRAME_LEN];
short dump_mic3[FRAME_LEN];
#endif
#if defined(CONFIG_WIFI_RECORDER)
void wifi_recorder_process_hook(uint8_t streamid, uint8_t * buf, uint32_t len);
#endif

void nuttx_audio_process(uint32_t h, uint16_t *buf, uint32_t size)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
#if defined(CONFIG_WIFI_RECORDER)
    wifi_recorder_process_hook(0, buf,size);
#endif
    if (new_stream->stream == AUD_STREAM_CAPTURE)
    {
#if defined(AUDIO_DEBUG)
        uint8_t channel_num = new_stream->channel_num;
        for(int i=0;i<(size/2)/channel_num;i++)
        {
            dump_mic1[i]=buf[channel_num*i+0];
            if (channel_num > 1)
                dump_mic2[i]=buf[channel_num*i+1];
            if (channel_num > 2)
                dump_mic3[i]=buf[channel_num*i+2];
        }
        audio_dump_clear_up();
        audio_dump_add_channel_data(0, dump_mic1, FRAME_LEN);
        if (channel_num > 1)
            audio_dump_add_channel_data(1, dump_mic2, FRAME_LEN);
        if (channel_num > 2)
            audio_dump_add_channel_data(2, dump_mic3, FRAME_LEN);
        audio_dump_run();
#endif
    }
    else
    {
#if defined(CONFIG_BES_AUDIO_PROCESS)
#ifdef ANC_APP
        bt_audio_updata_eq_for_anc(app_anc_work_status());
#endif
#ifdef EQ_DRC_IN_CP
        audio_process_event_mcu2cp(buf, size);
#else
        audio_process_run(buf, size);
#endif
#endif
    }
}

int nuttx_med_stop(uint32_t h)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    if (new_stream == NULL)
        return -1;
#if defined(ALSA_DEAMON_ENABLE)
    if (new_stream->priv != NULL)
        return alsa_stop((alsa_handle_t *)new_stream->priv);
    else
#endif
    {
        int ret;
        af_lock_thread();
        ret = af_stream_stop(new_stream->id, new_stream->stream);

        af_unlock_thread();
        return -ret;
    }

}

int nuttx_med_close(uint32_t h)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;

    if (new_stream == NULL)
        return -1;
#if defined(ALSA_DEAMON_ENABLE)
    if (new_stream->priv != NULL)
    {
        alsa_close((alsa_handle_t *)new_stream->priv);
        new_stream->priv == NULL;
        kumm_free(new_stream);
    }
    else
#endif
    {
        af_lock_thread();
#if defined(CONFIG_BES_AUDIO_PROCESS)
        if (new_stream->stream == AUD_STREAM_PLAYBACK && new_stream->id == AUD_STREAM_ID_0)
        {
            nuttx_med_process_close();
        }
#endif
        af_stream_close(new_stream->id, new_stream->stream);

        if (new_stream->id == AUD_STREAM_ID_1)
            nuttx_med_sco_close(new_stream, &sco_state);

#if !defined(CONFIG_FIX_BUFFER)
        if (new_stream->dma_buffer != NULL)
            kumm_free(new_stream->dma_buffer);
#endif
        kumm_free(new_stream);
        current_stream = NULL;
        af_unlock_thread();
    }
    return 0;
}

int nuttx_med_buffer_size(uint32_t h)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    if (new_stream == NULL)
        return -1;
    if (new_stream->priv != (uint32_t)NULL)
        return 8192;
    else
        return new_stream->buffer_len;
}

int nuttx_med_bt_encoder(uint32_t h,uint8_t *codec_buf, uint32_t codec_size, uint8_t *pcm_buf, uint32_t pcm_size)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;

    if (!new_stream->g_bt_sco_codec_ptr || !new_stream->g_bt_sco_codec_ptr->encoder)
    {
        swarn("%s bt encoder is null\n",__func__);
        return ERROR;
    }

    return new_stream->g_bt_sco_codec_ptr->encoder(codec_buf, codec_size, pcm_buf, pcm_size);
}

int nuttx_med_bt_decoder(uint32_t h,uint8_t *codec_buf, uint32_t codec_size, uint8_t *pcm_buf, uint32_t pcm_size)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;

    if (!new_stream->g_bt_sco_codec_ptr || !new_stream->g_bt_sco_codec_ptr->encoder)
    {
        swarn("%s bt encoder is null\n",__func__);
        return ERROR;
    }
    return new_stream->g_bt_sco_codec_ptr->decoder(codec_buf, codec_size, pcm_buf, pcm_size);
}

void nuttx_med_volume_set(uint32_t h, uint16_t vol_percent)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
    vol_percent = vol_percent * 16 / 1000 + 1;
    if (vol_percent > TGT_VOLUME_LEVEL_15) {
        vol_percent = TGT_VOLUME_LEVEL_15;
    } else if (vol_percent < TGT_VOLUME_LEVEL_MUTE) {
        vol_percent = TGT_VOLUME_LEVEL_MUTE;
    }
#if defined(ALSA_DEAMON_ENABLE)
    if (new_stream->priv != NULL)
        alsa_volume_set(0, vol_percent);
    else
#endif
    {
        uint32_t ret;
        if (new_stream == NULL && current_stream == NULL)
            nuttx_med_volume_current = vol_percent;
        else if (new_stream == NULL)
            new_stream = current_stream;
        if (new_stream != NULL)
        {
            struct AF_STREAM_CONFIG_T *stream_cfg = NULL;
            ret = af_stream_get_cfg(new_stream->id, new_stream->stream, &stream_cfg, false);
            if (ret == 0) {
                stream_cfg->vol = vol_percent;
                af_stream_setup(new_stream->id, new_stream->stream, stream_cfg);
            }
            nuttx_med_volume_current = vol_percent;
        }
        swarn("nuttx_med_volume_set new_stream=0x%x,volume=%d",(unsigned int)new_stream,nuttx_med_volume_current);
    }
}

uint16_t nuttx_med_volume_get()
{
#if defined(ALSA_DEAMON_ENABLE)
    return alsa_volume_get();
#else
    return nuttx_med_volume_current;
#endif
}
#if 0
#include "transq_msg.h"
void mcu_dsp_af_capture_start(void *param);
void mcu_dsp_af_capture_stop();
void a7_cmd_recv_init(void);

void nuttx_med_transmsg_init(void)
{
    a7_cmd_recv_init();
    transq_msg_register(TRANSQ_MSG_TYPE_AF_CAPTURE_START, mcu_dsp_af_capture_start, false);
    transq_msg_register(TRANSQ_MSG_TYPE_AF_CAPTURE_STOP, mcu_dsp_af_capture_stop, false);
}
#endif
#endif
