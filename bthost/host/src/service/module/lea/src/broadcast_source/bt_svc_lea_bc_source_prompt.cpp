/**
 * @file app_bis_transpond_linein_input.c
 * @author BES CD team
 * @version 0.1
 * @date 2023-01-07
 *
 * @copyright Copyright (c) 2015-2023 BES Technic.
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
 */

/*****************************header include********************************/
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"

#include "bt_service.h"
#include "bthost_logger.h"

#ifdef BT_SVC_LEA_BC_SRC_PROMPT
#include "sbc_api.h"
#include "sbc_error_code.h"
#include "app_media_player.h"
#include "app_audio.h"

/*********************external function declaration*************************/
extern "C" void us_fir_init(uint32_t upsampling_ratio);
extern "C" uint32_t us_fir_run(short *src_buf, short *dst_buf, uint32_t in_samp_num);

/************************private macro defination***************************/
#define APP_BIS_TRAN_PROMPT_BUF_SIZE  1024

/************************private type defination****************************/
typedef struct
{
    bool          play_flag;
    osMutexId     mutex_id;
    osMutexAttr_t mutex_attr;

    uint8_t       *pcm_buffer;
    uint32_t      pcm_buffer_valid_len;

    uint8_t*      g_audio_data;
    uint32_t      g_audio_len;
    uint32_t      g_audio_read;
    sbc_decoder_t *sbc_decoder;
} bt_svc_lea_bc_src_prompt_env_t;
/**********************private function declaration*************************/

/************************private variable defination************************/
static bt_svc_lea_bc_src_prompt_env_t prompt_env = {0};

static uint32_t bt_svc_lea_bc_src_channel_select(int16_t *dst_buf, int16_t *src_buf, uint32_t src_len)
{

    // Copy from tail so that it works even if dst_buf == src_buf
    for (int i = (int)(src_len - 1); i >= 0; i--)
    {
        dst_buf[i*2 + 0] = dst_buf[i*2 + 1] = src_buf[i];
    }

    return 0;
}

static uint32_t bt_svc_lea_bc_src_decode_sbc_frame(unsigned char *pcm_buffer, unsigned int pcm_len) 
{
    int ret = SBC_FAILED;
    //LOG_I("pcm_len:%d",pcm_len);
    static pcm_frame_t pcm_data;
    pcm_data.pcm_data = (int16_t *)pcm_buffer;
    pcm_data.buffer_size = pcm_len;
    pcm_data.valid_size = 0;

    sbc_frame_t sbc_data;
    sbc_data.sbc_data = prompt_env.g_audio_data + prompt_env.g_audio_read;
    sbc_data.buffer_size = prompt_env.g_audio_len - prompt_env.g_audio_read;
    sbc_data.valid_size = prompt_env.g_audio_len - prompt_env.g_audio_read;
    ret = sbc_decoder_process_frame(prompt_env.sbc_decoder, &sbc_data, &pcm_data);
    if (ret == SBC_FAILED)
        return 0;
    //LOG_I("valid size:%d, %d,%d", ret, pcm_data.valid_size, sbc_data.valid_size);
    prompt_env.g_audio_read += sbc_data.buffer_size - sbc_data.valid_size;
    prompt_env.pcm_buffer_valid_len += pcm_data.valid_size;

    return pcm_data.valid_size;
}

uint8_t bt_svc_lea_bc_src_prompt_play(uint8_t id)
{
    if (!prompt_env.mutex_id)
    {
        prompt_env.mutex_id = osMutexNew(&prompt_env.mutex_attr);
    }

    if (!prompt_env.pcm_buffer)
    {
        app_audio_mempool_get_buff((uint8_t **)&prompt_env.pcm_buffer, APP_BIS_TRAN_PROMPT_BUF_SIZE);
        if (!prompt_env.pcm_buffer)
        {
            LOG_E("Err: pcm_buffer create fail");
            return BT_SVC_ERROR_OPER_PRO;
        }
    }

    if (!prompt_env.sbc_decoder)
    {
        app_audio_mempool_get_buff((uint8_t **)&prompt_env.sbc_decoder, sizeof(sbc_decoder_t) + 4);
        if (!prompt_env.sbc_decoder)
        {
           LOG_E("Err: sbc_decoder buffer create fail");
            return BT_SVC_ERROR_OPER_PRO;
        }
    }
    us_fir_init(3);
    sbc_decoder_open(prompt_env.sbc_decoder);
    media_runtime_audio_prompt_update(id, &prompt_env.g_audio_data, &prompt_env.g_audio_len);
    if (!prompt_env.g_audio_data || !prompt_env.g_audio_len)
    {
        LOG_E("Err: prompt data get fail");
        return BT_SVC_ERROR_OPER_PRO;
    }
    LOG_I("prompt data/len:%p,%d", prompt_env.g_audio_data, prompt_env.g_audio_len);

    sbc_frame_t sbc_data;
    sbc_data.sbc_data = prompt_env.g_audio_data;
    sbc_data.buffer_size = prompt_env.g_audio_len;
    sbc_data.valid_size = prompt_env.g_audio_len;
    sbc_decoder_parser_frame(prompt_env.sbc_decoder, &sbc_data);
    sbc_stream_info_t info;
    sbc_decoder_get_stream_info(prompt_env.sbc_decoder, &info);
    LOG_I("sbc stream info:%d,%d,%d,%d", info.sample_rate, info.channel_mode, info.num_channels, info.pcm_samples);

    prompt_env.g_audio_read = 0;
    osMutexAcquire(prompt_env.mutex_id, osWaitForever);
    prompt_env.play_flag = true;
    osMutexRelease(prompt_env.mutex_id);

    return BT_SVC_ERROR_OPER_PRO;
}

uint32_t bt_svc_lea_bc_src_prompt_data_get(uint8_t *buf, uint32_t buf_len)
{
    uint32_t len = buf_len/3/2;
    uint32_t real_pcm_len = (prompt_env.pcm_buffer_valid_len >= len) ? len : prompt_env.pcm_buffer_valid_len;

    // Check prompt paly end
    if (!prompt_env.play_flag)
    {
        return 0;
    }
    memset(buf, 0, len);

    // Read prompt data
    if (!real_pcm_len)
    {
        bt_svc_lea_bc_src_decode_sbc_frame(prompt_env.pcm_buffer, 512);
        real_pcm_len = (prompt_env.pcm_buffer_valid_len >= len) ? len : prompt_env.pcm_buffer_valid_len;
    }
    if (!real_pcm_len)
    {
        return real_pcm_len;
    }

    us_fir_run((short*)prompt_env.pcm_buffer, (short*)buf, real_pcm_len/2);
    bt_svc_lea_bc_src_channel_select((int16_t*)buf, (int16_t*)buf, real_pcm_len/2*3);
    prompt_env.pcm_buffer_valid_len -= real_pcm_len;
    if (prompt_env.pcm_buffer_valid_len)
    {
        memmove(prompt_env.pcm_buffer, prompt_env.pcm_buffer+real_pcm_len, prompt_env.pcm_buffer_valid_len);
    }

    if ((prompt_env.pcm_buffer_valid_len < len) && (sizeof(prompt_env.pcm_buffer) - prompt_env.pcm_buffer_valid_len >= 512))
        bt_svc_lea_bc_src_decode_sbc_frame(prompt_env.pcm_buffer + prompt_env.pcm_buffer_valid_len, 512);

    // Check prompt paly end
    if (real_pcm_len < buf_len/3/2)
    {
        osMutexAcquire(prompt_env.mutex_id, osWaitForever);
        prompt_env.pcm_buffer_valid_len = 0;
        prompt_env.g_audio_read = 0;
        prompt_env.play_flag = false;
        osMutexRelease(prompt_env.mutex_id);
    }

    return buf_len;
}

#else

uint8_t bt_svc_lea_bc_src_prompt_play(uint8_t id)
{
    return BT_SVC_ERROR_OPER_PRO;
}

uint32_t bt_svc_lea_bc_src_prompt_data_get(uint8_t *buf, uint32_t buf_len)
{
    return 0;
}

#endif
