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
#include "audio_process.h"
#include "hal_location.h"

#define BT_AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))

#if 1
#define CONFIG_AUDIO_BES_FRAME_MS 20
#else
#define CONFIG_AUDIO_BES_FRAME_MS 32
#endif

typedef uint32_t (*nuttx_audio_dma_callback_t)(uint8_t *buf, uint32_t len);
void nuttx_med_process_open(struct AF_STREAM_CONFIG_T *stream_cfg);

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
} nuttx_med_stream_t;

static uint16_t nuttx_med_volume_default = 8;
static uint16_t nuttx_med_volume_current = 8;
static nuttx_med_stream_t *current_stream;
#if defined(CONFIG_PSRAM_ENABLE) && (CONFIG_PSRAM_SIZE > 0)
SRAM_BSS_LOC static uint32_t capture_buf[48*2*3*CONFIG_AUDIO_BES_FRAME_MS*2/4];
SRAM_BSS_LOC static uint32_t playback_buf[48*2*2*CONFIG_AUDIO_BES_FRAME_MS*2/4];
#endif
uint32_t nuttx_audio_codec_open(struct audio_caps_s *caps, nuttx_audio_dma_callback_t *callback, bool is_alsa_api)
{
    int channel = caps->ac_channels;
    uint8_t *dma_buffer = NULL;
    int rate = caps->ac_controls.hw[0];
    int format = caps->ac_controls.b[2];
    struct AF_STREAM_CONFIG_T stream_cfg = {0};
    enum AUD_STREAM_ID_T stream_id = AUD_STREAM_ID_NUM;
    stream_cfg.handler = callback;
    stream_cfg.channel_num = channel;
    stream_cfg.channel_map = caps->ac_chmap;
    if (stream_cfg.channel_map == 0)
        stream_cfg.channel_map = ~(0xffffffff<<channel);

    stream_cfg.bits = format;
    stream_cfg.sample_rate = rate;
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)kumm_malloc(sizeof(nuttx_med_stream_t));
    if (new_stream == NULL)
    {
        return NULL;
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
        return new_stream;
    }
    else
#endif
    {
        af_lock_thread();
        if (caps->ac_type == AUDIO_TYPE_INPUT)
        {
            int ret = AF_RES_FAILD;
            stream_cfg.vol = 16;
            stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
            //stream_cfg.channel_map |= AUD_VMIC_MAP_VMIC1;
            stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
            stream_cfg.data_size = (rate / 1000 * stream_cfg.channel_num * CONFIG_AUDIO_BES_FRAME_MS)*(format/8)*2;
#if defined(CONFIG_PSRAM_ENABLE) && (CONFIG_PSRAM_SIZE > 0)
            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(capture_buf);
#else
            dma_buffer = kumm_malloc(stream_cfg.data_size);
            stream_cfg.data_ptr = dma_buffer;
#endif
            if (stream_cfg.data_ptr == NULL)
            {
                af_unlock_thread();
                return NULL;
            }
            if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg) != AF_RES_SUCCESS)
            {
                af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
                af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
                if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg) != AF_RES_SUCCESS)
                {
                    if (dma_buffer)
                        kumm_free(dma_buffer);
                    kumm_free(new_stream);
                    af_unlock_thread();
                    return NULL;
                }
            }
#if defined(AUDIO_DEBUG)
            audio_dump_init((rate/1000)*CONFIG_AUDIO_BES_FRAME_MS, stream_cfg.bits/8, stream_cfg.channel_num);
#endif
            new_stream->stream = AUD_STREAM_CAPTURE;
        }
        else if (caps->ac_type == AUDIO_TYPE_OUTPUT)
        {
            int ret = AF_RES_FAILD;
            stream_cfg.vol = nuttx_med_volume_current;
            stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
#if defined(CONFIG_PLAYBACK_USE_I2S)
            stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
            stream_cfg.channel_num = 2;
#else
            stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
            if (stream_cfg.channel_num == 1)
                stream_cfg.channel_map = AUD_CHANNEL_MAP_CH1; //Right Channel first
#endif
            stream_cfg.data_size = (rate / 1000 * stream_cfg.channel_num * CONFIG_AUDIO_BES_FRAME_MS)*(format/8)*2;
#if defined(CONFIG_PSRAM_ENABLE) && (CONFIG_PSRAM_SIZE > 0)
            stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(playback_buf);
#else
            dma_buffer = kumm_malloc(stream_cfg.data_size);
            stream_cfg.data_ptr = dma_buffer;
#endif
            if (stream_cfg.data_ptr == NULL)
            {
                kumm_free(new_stream);
                af_unlock_thread();
                return NULL;
            }
            if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg) != AF_RES_SUCCESS)
            {
                af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#if defined(CONFIG_BES_AUDIO_PROCESS)
                nuttx_med_process_close();
#endif
                af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
                if (af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg) != AF_RES_SUCCESS)
                {
                    if (dma_buffer)
                        kumm_free(dma_buffer);
                    kumm_free(new_stream);
                    af_unlock_thread();
                    return NULL;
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
    uint8_t *dma_buffer = NULL;
    struct AF_STREAM_CONFIG_T stream_cfg = {0};
    int rate = caps->ac_controls.hw[0];
    int format = caps->ac_controls.b[2];
    stream_cfg.bits = format;
    stream_cfg.sample_rate = rate;
    stream_cfg.handler = callback;
    stream_cfg.channel_num = caps->ac_channels;
    stream_cfg.device = AUD_STREAM_USE_BT_PCM;

    stream_cfg.data_size = (rate / 1000 * stream_cfg.channel_num * CONFIG_AUDIO_BES_FRAME_MS)*(format/8)*2;
    dma_buffer = kumm_malloc(stream_cfg.data_size);
    stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(dma_buffer);

    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)kumm_malloc(sizeof(nuttx_med_stream_t));
    if (new_stream == NULL)
    {
        return NULL;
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
    af_unlock_thread();
    new_stream->buffer_len = stream_cfg.data_size/2;
    new_stream->dma_buffer = dma_buffer;
    new_stream->id = AUD_STREAM_ID_1;
    new_stream->channel_num = stream_cfg.channel_num;
    return (uint32_t)new_stream;
}

int nuttx_med_write(uint32_t h, uint8_t *buf, uint32_t size)
{
    nuttx_med_stream_t *new_stream = (nuttx_med_stream_t *)h;
#if defined(ALSA_DEAMON_ENABLE)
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
            if (new_stream->dma_buffer != NULL)
                kumm_free(new_stream->dma_buffer);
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
    uint8_t channel_num = new_stream->channel_num;
#if defined(CONFIG_WIFI_RECORDER)
    wifi_recorder_process_hook(0, buf,size);
#endif
    if (new_stream->stream == AUD_STREAM_CAPTURE)
    {
#if defined(AUDIO_DEBUG)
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
#endif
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
        af_stream_stop(new_stream->id, new_stream->stream);
#if defined(CONFIG_BES_AUDIO_PROCESS)
        if (new_stream->stream == AUD_STREAM_PLAYBACK && new_stream->id == AUD_STREAM_ID_0)
        {
            nuttx_med_process_close();
        }
#endif
        af_stream_close(new_stream->id, new_stream->stream);
        if (new_stream->dma_buffer != NULL)
            kumm_free(new_stream->dma_buffer);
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
    if (new_stream->priv != NULL)
        return 8192;
    else
        return new_stream->buffer_len;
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
        swarn("nuttx_med_volume_set new_stream=0x%x,volume=%d",new_stream,nuttx_med_volume_current);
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
