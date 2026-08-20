/**
 *
 * @copyright Copyright (c) 2015-2022 BES Technic.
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

#ifdef WT_CODEC_CP

#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "app_utils.h"
#include "plat_types.h"
#include "app_utils.h"
#include "app_audio.h"
#include "walkie_talkie_utils.h"
#include "walkie_talkie_dbg.h"
#include "app_overlay.h"
#include "walkie_talkie_codec_over_cp.h"
#include "audio_dump.h"
#include "bt_drv_interface.h"
#include "hal_memsc.h"
#include "cp_accel.h"
#include "norflash_api.h"
#include "opus.h"
#include "opus_types.h"


typedef struct
{
    uint32_t r_pos;
    uint32_t w_pos;
    void*    buff;
    uint32_t buff_size;
} cache_t;

typedef struct
{
    uint32_t isize;
    uint32_t osize;
    void* hdl;
    void* func;
    cache_t in_cache;
    cache_t out_cache;
} WT_CODEC_CP_INFO_T;

static WT_CODEC_CP_INFO_T encoder;
static WT_CODEC_CP_INFO_T decoder[10];

static uint32_t get_cache_len(cache_t* cache) {
    if (cache->w_pos >= cache->r_pos) {
        return cache->w_pos - cache->r_pos;
    } else {
        return cache->w_pos + cache->buff_size - cache->r_pos;
    }
}

static cache_t* dec_in_cache_find(void* hdl) {
    for (int i = 0; i < 10; i++) {
        if (hdl == decoder[i].hdl)
            return &decoder[i].in_cache;
    }

    return NULL;
}

static cache_t* dec_out_cache_find(void* hdl) {
    for (int i = 0; i < 10; i++) {
        if (hdl == decoder[i].hdl)
            return &decoder[i].out_cache;
    }

    return NULL;
}

static uint32_t cache_write(cache_t* cache, void* buff, uint32_t size) {
    uint32_t c_len = get_cache_len(cache);
    if ((cache->buff_size - c_len) < size) {
        return 0; //too large size
    } else {
        //LOG_I("cache->buff + cache->w_pos = %p", (char*)cache->buff + cache->w_pos);
        if (cache->w_pos < cache->r_pos) {
            memcpy((char*)cache->buff + cache->w_pos, buff, size);
        } else {
            if ((cache->buff_size - cache->w_pos) > size)
                memcpy((char*)cache->buff + cache->w_pos, buff, size);
            else {
                uint32_t f_wsize = cache->buff_size - cache->w_pos;
                memcpy((char*)cache->buff + cache->w_pos, buff, f_wsize);
                memcpy((char*)cache->buff, (char*)buff+f_wsize, size-f_wsize);
            }
        }
        cache->w_pos += size;
        if (cache->w_pos >= cache->buff_size)
            cache->w_pos = cache->w_pos- cache->buff_size;
    }
    return size;
}

static uint32_t cache_write_with_flag(cache_t* cache, void* buff, uint32_t size, uint8_t flag) {
    uint32_t c_len = get_cache_len(cache);
    if ((cache->buff_size - c_len) < (size + sizeof(flag))) {
        return 0; //too large size
    } else {
        memcpy((char*)cache->buff + cache->w_pos, &flag, sizeof(flag));
        cache->w_pos += 1;
        if (cache->w_pos >= cache->buff_size)
            cache->w_pos = cache->w_pos- cache->buff_size;

        if (cache->w_pos < cache->r_pos) {
            memcpy((char*)cache->buff + cache->w_pos, buff, size);
        } else {
            if ((cache->buff_size - cache->w_pos) > size) {
                memcpy((char*)cache->buff + cache->w_pos, buff, size);
            }
            else {
                uint32_t f_wsize = cache->buff_size - cache->w_pos;
                memcpy((char*)cache->buff + cache->w_pos, buff, f_wsize);
                memcpy((char*)cache->buff, (char*)buff+f_wsize, size-f_wsize);
            }
        }
        cache->w_pos += size;
        if (cache->w_pos >= cache->buff_size)
            cache->w_pos = cache->w_pos- cache->buff_size;
    }
    return size;
}

static uint32_t cache_read(cache_t* cache, void* buff, uint32_t size) {
    uint32_t c_len = get_cache_len(cache);
    if ((cache->buff_size - c_len) < size) {
        return 0; //too large size
    } else {
        //LOG_I("cache->buff + cache->r_pos = %p", (char*)cache->buff + cache->r_pos);
        if (cache->r_pos < cache->w_pos) {
            memcpy(buff, (char*)cache->buff + cache->r_pos, size);
        } else {
            if ((cache->buff_size - cache->r_pos) > size)
                memcpy(buff, (char*)cache->buff + cache->r_pos, size);
            else {
                uint32_t f_rsize = cache->buff_size - cache->r_pos;
                memcpy(buff, (char*)cache->buff + cache->r_pos, f_rsize);
                memcpy((char*)buff+f_rsize, cache->buff, size-f_rsize);
            }
        }
        cache->r_pos += size;
        if (cache->r_pos >= cache->buff_size)
            cache->r_pos = cache->r_pos - cache->buff_size;
    }

    return size;
}

static uint32_t cache_read_with_flag(cache_t* cache, void* buff, uint32_t size, uint8_t* flag) {
    uint32_t c_len = get_cache_len(cache);
    if ((cache->buff_size - c_len) < (size + sizeof(uint8_t))) {
        return 0; //too large size
    } else {
        memcpy(flag, (char*)cache->buff + cache->r_pos, sizeof(uint8_t));
        cache->r_pos += 1;
        if (cache->r_pos >= cache->buff_size)
            cache->r_pos = cache->r_pos - cache->buff_size;

        if (cache->r_pos < cache->w_pos) {
            memcpy(buff, (char*)cache->buff + cache->r_pos, size);
        } else {
            if ((cache->buff_size - cache->r_pos) > size)
                memcpy(buff, (char*)cache->buff + cache->r_pos, size);
            else {
                uint32_t f_rsize = cache->buff_size - cache->r_pos;
                memcpy(buff, (char*)cache->buff + cache->r_pos, f_rsize);
                memcpy((char*)buff+f_rsize, cache->buff, size-f_rsize);
            }
        }
        cache->r_pos += size;
        if (cache->r_pos >= cache->buff_size)
            cache->r_pos = cache->r_pos - cache->buff_size;
    }

    return size;
}


//opus encode decode function type
typedef int32_t(*cb_opus_decode)(void* dec_handle, void* inbuf, uint16_t in_length, void* outbuff, int out_length, int decode_fec);
typedef int32_t(*cb_opus_encode)(void* enc_handle, void* inbuf, uint16_t in_length, void* outbuff, int out_length);

//codec2 encode decode function type
typedef void(*cb_codec2_decode)(void* dec_handle, short* obuff,  unsigned char* inbuff);
typedef void(*cb_codec2_encode)(void* enc_handle, unsigned char* obuff,  short* inbuff);


static uint8_t wt_codec_cp_user_cnt = 0;

static unsigned int wt_audio_opus_codec_main(uint8_t event);

static struct cp_task_desc TASK_DESC_WT_CODEC_OPUS = {
    CP_ACCEL_STATE_CLOSED,wt_audio_opus_codec_main, NULL, NULL, NULL};

static unsigned int wt_audio_codec2_codec_main(uint8_t event);

static struct cp_task_desc TASK_DESC_WT_CODEC_CODEC2 = {
    CP_ACCEL_STATE_CLOSED,wt_audio_codec2_codec_main, NULL, NULL, NULL};

void wt_audio_opus_stop_cp_process(void)
{
    //LOG_I("W-T-Codec stop cp process,user cnt = %d",wt_codec_cp_user_cnt);
    if (wt_codec_cp_user_cnt > 0)
    {
        wt_codec_cp_user_cnt--;
        if (0 == wt_codec_cp_user_cnt)
        {
            LOG_I("opus stop codec processing in cp");
            cp_accel_close(CP_TASK_WT_CODEC);
        }
    }
}

void wt_audio_opus_start_cp_process(void)
{
    //LOG_I("W-T-Codec: start cp process, user cnt = %d",wt_codec_cp_user_cnt);
    if (0 == wt_codec_cp_user_cnt)
    {
        norflash_api_flush_disable(NORFLASH_API_USER_CP,(uint32_t)cp_accel_init_done,false);
        cp_accel_open(CP_TASK_WT_CODEC, &TASK_DESC_WT_CODEC_OPUS);
        while (cp_accel_init_done() == false)
        {
            LOG_I("[%s] delay...", __func__);
            osDelay(1);
        }
        norflash_api_flush_enable(NORFLASH_API_USER_CP);

        LOG_I("[%s]", __func__);
    }
    wt_codec_cp_user_cnt++;
}

void wt_audio_codec2_stop_cp_process(void)
{
    //LOG_I("W-T-Codec stop cp process,user cnt = %d",wt_codec_cp_user_cnt);
    if (wt_codec_cp_user_cnt > 0)
    {
        wt_codec_cp_user_cnt--;
        if (0 == wt_codec_cp_user_cnt)
        {
            LOG_I("codec2 stop codec processing in cp");
            cp_accel_close(CP_TASK_WT_CODEC);
        }
    }
}

void wt_audio_codec2_start_cp_process(void)
{
    //LOG_I("W-T-Codec: start cp process, user cnt = %d",wt_codec_cp_user_cnt);
    if (0 == wt_codec_cp_user_cnt)
    {
        norflash_api_flush_disable(NORFLASH_API_USER_CP,(uint32_t)cp_accel_init_done,false);
        cp_accel_open(CP_TASK_WT_CODEC, &TASK_DESC_WT_CODEC_CODEC2);
        while (cp_accel_init_done() == false)
        {
            LOG_I("[%s] delay...", __func__);
            osDelay(1);
        }
        norflash_api_flush_enable(NORFLASH_API_USER_CP);

        //LOG_I("[%s]", __func__);
    }
    wt_codec_cp_user_cnt++;
}

CP_TEXT_SRAM_LOC
static unsigned int wt_audio_opus_codec_main(uint8_t event)
{
    static char in_buff[2000];
    static char out_buff[2000];

    memset(in_buff, 0, sizeof(in_buff));
    memset(out_buff, 0, sizeof(out_buff));

    if (encoder.hdl) {
        cache_read(&encoder.in_cache, in_buff, encoder.isize);
        //encode
        ((cb_opus_encode)encoder.func)(encoder.hdl, in_buff, encoder.isize/2, out_buff, encoder.osize);
        cache_write(&encoder.out_cache, out_buff, encoder.osize);
        //LOG_I("%s, %d ,ret = %d  osize = %d enc", __func__, __LINE__, ret, osize);
    }
    for (uint32_t i = 0; i < 10; i++) {
       if (decoder[i].hdl) {
            uint8_t flag = 0;
            cache_read_with_flag(&decoder[i].in_cache,  in_buff, decoder[i].isize, &flag);
            //decode
            ((cb_opus_decode)decoder[i].func)(decoder[i].hdl, in_buff, decoder[i].isize, out_buff, decoder[i].osize/2, flag);
            //LOG_I("%s, %d osample = %d", __func__, __LINE__, osample);
            cache_write(&decoder[i].out_cache, out_buff, decoder[i].osize);        
       }
    }

    return 0;
}

CP_TEXT_SRAM_LOC
static unsigned int wt_audio_codec2_codec_main(uint8_t event)
{
    static char in_buff[2000];
    static char out_buff[2000];

    memset(in_buff, 0, sizeof(in_buff));
    memset(out_buff, 0, sizeof(out_buff));

    if (encoder.hdl) {
        cache_read(&encoder.in_cache, in_buff, encoder.isize);
        //encode
        ((cb_codec2_encode)encoder.func)(encoder.hdl, (unsigned char*)out_buff, (short*)in_buff);
        cache_write(&encoder.out_cache, out_buff, encoder.osize);
    }
    for (uint32_t i = 0; i < 10; i++) {
       if (decoder[i].hdl) {
            uint8_t flag = 0;
            cache_read_with_flag(&decoder[i].in_cache,  in_buff, decoder[i].isize, &flag);
            //decode
            ((cb_codec2_decode)decoder[i].func)(decoder[i].hdl, (short*)out_buff, (unsigned char*)in_buff);
            cache_write(&decoder[i].out_cache, out_buff, decoder[i].osize);
       }
    }

    return 0;
}

int32_t wt_audio_codec_decode_over_cp(WT_CODEC_CP_PROCESSING_TYPE_E processor_type,
                    uint32_t dec_func,void* dec_handle,void* input_buf,int32_t input_bytes,void* output, int32_t output_len, uint8_t flag)
{
    int32_t ret = 0;
    cache_t* dec_in_cache = dec_in_cache_find(dec_handle);
    cache_t* dec_out_cache = dec_out_cache_find(dec_handle);

    //ret = cache_write_with_flag(dec_in_cache, (char*)input_buf, input_bytes, flag);
    //LOG_I("%s %d %d", __func__, input_bytes, output_len);
    ret = cache_write_with_flag(dec_in_cache, (char*)input_buf, input_bytes, flag);
    if (ret != input_bytes) {
        LOG_I("dec in cache overflow! ret = %d", ret);
    }
    //cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_WT_CODEC, CP_EVENT_WT_CODEC_PROCESSING));
    ret = cache_read(dec_out_cache, (char*)output, output_len);
    if (ret != output_len) {
        LOG_I("dec out cache underflow! ret = %d", ret);
    }

    return ret;
}


POSSIBLY_UNUSED static uint32_t wt_audio_codec_get_sysfreq(void)
{
    enum HAL_CMU_FREQ_T cpu_freq = hal_sysfreq_get();

    LOG_I("W-T-Codec: opus sysfreq = %d", cpu_freq);
    switch(cpu_freq)
    {
        case HAL_CMU_FREQ_32K:
            return 0;
            break;
        case HAL_CMU_FREQ_26M:
            return 26;
            break;
        case HAL_CMU_FREQ_52M:
            return 52;
            break;
        case HAL_CMU_FREQ_78M:
            return 78;
            break;
        case HAL_CMU_FREQ_104M:
            return 104;
            break;
        case HAL_CMU_FREQ_208M:
            return 208;
            break;
        default:
            return 0;
            break;
    }
}


int32_t wt_audio_codec_encode_over_cp(
        WT_CODEC_CP_PROCESSING_TYPE_E processor_type,
        uint32_t processor_func,
        void*   enc_instance,
        void*   input_buff,
        int32_t input_bytes,
        void*   output_buff,
        int32_t output_bytes)
{
    int32_t ret = 0;
    if (input_bytes) {
        //LOG_I("%s %d %d %d", __func__, encoder.isize, output_bytes, encoder.osize);
        ret = cache_write(&encoder.in_cache, (char*)input_buff, encoder.isize);    
        if (ret != input_bytes) {
            LOG_I("enc in cache overflow! ret = %d", ret);
        }
        //LOG_I("%s, %d, output_bytes= %d", __func__, __LINE__, encoder.osize);
        ret = cache_read(&encoder.out_cache, (char*)output_buff, encoder.osize);
        if (ret != output_bytes) {
            LOG_I("enc out cache underflow! ret = %d", ret);
        }
    }
    cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_WT_CODEC, CP_EVENT_WT_CODEC_PROCESSING));
    return ret;
}

void wt_audio_encode_cp_init(void* ptr, void* stream_info, void* func)
{
    APP_WT_AUDIO_STREAM_INFO_T* enc_s_info = (APP_WT_AUDIO_STREAM_INFO_T*)stream_info;
    // LOG_I("enc_s_info->sample_rate = %d", enc_s_info->sample_rate);
    // LOG_I("enc_s_info->num_channels = %d", enc_s_info->num_channels);
    // LOG_I("enc_s_info->bits_depth = %d", enc_s_info->bits_depth);
    // LOG_I("enc_s_info->frame_ms = %d", (uint32_t)enc_s_info->frame_ms*10);
    // LOG_I("enc_s_info->frame_bitrate = %d", enc_s_info->frame_bitrate);
    // LOG_I("enc_s_info->encoded_frame_size = %d", enc_s_info->encoded_frame_size);

    if (encoder.hdl == NULL) {
        encoder.hdl = ptr;
        encoder.func = func;
        encoder.isize = ((uint32_t)enc_s_info->frame_ms*enc_s_info->sample_rate/1000)*(enc_s_info->bits_depth/8);
        encoder.osize = enc_s_info->encoded_frame_size;
        // LOG_I("encoder.isize = %d", encoder.isize);
        // LOG_I("encoder.osize = %d", encoder.osize);
        syspool_get_buff((uint8_t**)&encoder.in_cache.buff, encoder.isize*2);
        encoder.in_cache.buff_size = encoder.isize*2;
        syspool_get_buff((uint8_t**)&encoder.out_cache.buff, encoder.osize*2);
        encoder.out_cache.buff_size = encoder.osize*2;
    }
}

void wt_audio_encode_cp_deinit(void)
{
    int32_t lock = int_lock();
    LOCK_CP_PROCESS();
    encoder.hdl = NULL;
    encoder.isize = 0;
    encoder.osize = 0;
    encoder.func = NULL;
    encoder.in_cache.r_pos = 0;
    encoder.in_cache.w_pos = 0;
    encoder.out_cache.r_pos = 0;
    encoder.out_cache.w_pos = 0;
    UNLOCK_CP_PROCESS();
    int_unlock(lock);
}

void wt_audio_decode_cp_init(void* ptr, void* stream_info, void* func)
{

    APP_WT_AUDIO_STREAM_INFO_T* dec_s_info = (APP_WT_AUDIO_STREAM_INFO_T*)stream_info;
    // LOG_I("dec_s_info->sample_rate = %d", dec_s_info->sample_rate);
    // LOG_I("dec_s_info->num_channels = %d", dec_s_info->num_channels);
    // LOG_I("dec_s_info->bits_depth = %d", dec_s_info->bits_depth);
    // LOG_I("dec_s_info->frame_ms = %d", (uint32_t)dec_s_info->frame_ms*10);
    // LOG_I("dec_s_info->frame_bitrate = %d", dec_s_info->frame_bitrate);
    // LOG_I("dec_s_info->encoded_frame_size = %d", dec_s_info->encoded_frame_size);

    for (int i = 0; i < 10; i++) {
        if (decoder[i].hdl == NULL) {
            decoder[i].hdl = ptr;
            decoder[i].isize = dec_s_info->encoded_frame_size;
            decoder[i].osize = ((uint32_t)dec_s_info->frame_ms*dec_s_info->sample_rate/1000)*(dec_s_info->bits_depth/8);
            // LOG_I("decoder[%d].isize = %d", i, decoder[i].isize);
            // LOG_I("decoder[%d].osize = %d", i, decoder[i].osize);
            decoder[i].func = func;
            if (decoder[i].in_cache.buff == NULL) {
                syspool_get_buff((uint8_t**)&decoder[i].in_cache.buff, (decoder[i].isize + 1)*2);
                decoder[i].in_cache.buff_size = (decoder[i].isize + 1)*2;
                decoder[i].in_cache.r_pos = 0;
                decoder[i].in_cache.w_pos = 0;
            }

            if (decoder[i].out_cache.buff == NULL) {
                syspool_get_buff((uint8_t**)&decoder[i].out_cache.buff, decoder[i].osize*2);
                decoder[i].out_cache.buff_size = decoder[i].osize*2;
                decoder[i].out_cache.r_pos = 0;
                decoder[i].out_cache.w_pos = 0;
            }

            break;
        }
    }
}

void wt_audio_decode_cp_deinit(void* ptr)
{
    int32_t lock = int_lock();
    LOCK_CP_PROCESS();
    for (int i = 0; i < 10; i++) {
        if (decoder[i].hdl == ptr) {
            decoder[i].hdl = NULL;
            decoder[i].isize = 0;
            decoder[i].osize = 0;
            decoder[i].func = NULL;
            decoder[i].in_cache.r_pos = 0;
            decoder[i].in_cache.w_pos = 0;
            decoder[i].out_cache.r_pos = 0;
            decoder[i].out_cache.w_pos = 0;
            break;
        }
    }
	UNLOCK_CP_PROCESS();
    int_unlock(lock);
}

#endif /* #ifdef WT_CODEC_CP */
