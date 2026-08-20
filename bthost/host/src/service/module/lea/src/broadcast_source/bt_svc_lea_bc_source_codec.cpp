/**
 * @file bt_svc_lea_bc_sourcespond_wifi_input.c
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

#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bthost_logger.h"

#include "lc3_process.h"

//#include "dsp_codec.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/

/************************private type defination****************************/
typedef struct
{
    void* (*decoder_creat_func)(bt_svc_lea_bc_src_codec_param_t *param);
    void  (*decoder_delete_func)(void * decoder);
    int   (*decoder_decode_func)(void * decoder,
        uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len);
    void* (*encoder_creat_func)(bt_svc_lea_bc_src_codec_param_t *param);
    void  (*encoder_delete_func)(void * encoder);
    int   (*encoder_encode_func)(void * encoder,
        uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len);
} bt_svc_lea_bc_src_codec_func_t;

typedef struct
{
    uint8_t   codec_index;
    uint8_t   codec_type;
    osMutexId mutex_id;
    osMutexAttr_t mutex_attr;
    void *codec_object;
} bt_svc_lea_bc_src_codec_object_t;

static int (*g_cross_core_codec_ready_handler)(void) = NULL;
static void (*g_cross_core_encoder_creat_handler)(uint8_t codec_index, uint8_t codec_type, uint8_t pcm_interlaced, uint8_t bits_depth,
                                       uint8_t channel, uint32_t sample_rate, uint32_t frame_duration_ms, uint32_t frame_size) = NULL;
static void (*g_cross_core_encoder_delete_handler)(uint8_t codec_index) = NULL;
static int (*g_cross_core_encoder_encode_handler)(uint8_t codec_index,
    uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len) = NULL;

/**********************private function declaration*************************/

/************************private variable defination************************/
static void *bt_svc_lea_bc_src_codec_alloc(void *pool, unsigned size)
{
    void *buf_ptr;

    buf_ptr = bt_svc_lea_bc_src_buffer_malloc(size);

    RUNTIME_ASSERT(buf_ptr, "[%s][%d] codec malloc buffer fail!", __FUNCTION__,  __LINE__);
    return buf_ptr;
}

static void bt_svc_lea_bc_src_codec_free(void *pool, void *ptr)
{
    bt_svc_lea_bc_src_buffer_free(ptr);
}

static void *bt_svc_lea_bc_src_decoder_creat(bt_svc_lea_bc_src_codec_param_t *param)
{
    int err = LC3_API_OK;
    LC3_Dec_Info *dec_lc3_param = NULL;

    dec_lc3_param = (LC3_Dec_Info *)bt_svc_lea_bc_src_buffer_malloc(sizeof(LC3_Dec_Info));
    if (!dec_lc3_param)
    {
        LOG_E("[%s][%d]: creat codec fail!!!", __FUNCTION__, __LINE__);
        return NULL;
    }

    LOG_I("app_bap_stream_lc3_decoder_init");

    dec_lc3_param->sample_rate   = param->sample_rate;
    dec_lc3_param->channels      = param->channel;
    dec_lc3_param->bitwidth      = param->bits_depth;
    dec_lc3_param->bitalign      = (param->bits_depth==24)? 32:0;
    dec_lc3_param->frame_dms     = param->frame_duration_ms*10;
    dec_lc3_param->frame_size    = param->frame_size;
    dec_lc3_param->is_interlaced = param->pcm_interlaced;
    dec_lc3_param->plcMeth       = LC3_API_PLC_ADVANCED;
    dec_lc3_param->epmode        = LC3_API_EP_OFF;
    dec_lc3_param->cb_alloc      = bt_svc_lea_bc_src_codec_alloc;
    dec_lc3_param->cb_free       = bt_svc_lea_bc_src_codec_free;

    err = lc3_api_decoder_init(dec_lc3_param);

    RUNTIME_ASSERT(LC3_API_OK == err, "%s err %d", __func__, err);

    /* Print info */
    LOG_I("sample_rate:     %d", dec_lc3_param->sample_rate);
    LOG_I("channels:        %d", dec_lc3_param->channels);
    LOG_I("bitwidth:        %d", dec_lc3_param->bitwidth);
    LOG_I("Channels:        %d", dec_lc3_param->channels);
    LOG_I("frame_dms:       %d", dec_lc3_param->frame_dms);
    LOG_I("frame_size:      %d", dec_lc3_param->frame_size);
    LOG_I("is_interlaced:   %d", dec_lc3_param->is_interlaced);
    LOG_I("\n");

    return (void *)dec_lc3_param;
}
static void bt_svc_lea_bc_src_decoder_delete(void * decoder)
{
    LC3_Dec_Info *dec_lc3_param = (LC3_Dec_Info *)decoder;

    dec_lc3_param->cb_uninit(dec_lc3_param);
    lc3_api_decoder_extra_buf_deinit(dec_lc3_param);
}

static int  bt_svc_lea_bc_src_decoder_decode(void * decoder,
    uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len)
{
    int err = LC3_API_OK;
    LC3_Dec_Info *dec_info = (LC3_Dec_Info *)decoder;

    if(dec_info->is_interlaced)
    {
        err = dec_info->cb_decode_interlaced(dec_info, dec_info->scratch, input,
                                             input_len, output, (input_len==0)? 1:0);
    }
    else
    {
        uint8_t* temp_output = (uint8_t*)output;
        uint32_t xlen = dec_info->frame_samples*dec_info->bitalign/8;
        void* pcms[4];
        pcms[0] = temp_output;
        pcms[1] = temp_output + xlen;
        pcms[2] = temp_output + xlen*2;
        pcms[3] = temp_output + xlen*3;
        err = dec_info->cb_decode(dec_info, dec_info->scratch, input,
                                  input_len, pcms, (input_len==0)? 1:0);
    }

    if (err == LC3_API_OK)
    {
        *output_len = dec_info->frame_samples;
    }
    else
    {
        *output_len = 0;
        LOG_E("Encodec error!");
    }

    return err;
}

static void *bt_svc_lea_bc_src_encoder_creat(bt_svc_lea_bc_src_codec_param_t *param)
{
    int err = LC3_API_OK;
    LC3_Enc_Info *enc_lc3_param = NULL;

    enc_lc3_param = (LC3_Enc_Info *)bt_svc_lea_bc_src_buffer_malloc(sizeof(LC3_Enc_Info));
    if (!enc_lc3_param)
    {
        LOG_E("[%s][%d]: creat codec fail!!!", __FUNCTION__, __LINE__);
        return NULL;
    }

    if (g_cross_core_encoder_creat_handler)
    {
        g_cross_core_encoder_creat_handler(param->codec_index, param->codec_type, param->pcm_interlaced, param->bits_depth,
                                                param->channel, param->sample_rate, param->frame_duration_ms, param->frame_size);
    }
    else
    {
        LOG_I("app_bap_stream_lc3_encoder_init");

        enc_lc3_param->sample_rate   = param->sample_rate;
        enc_lc3_param->channels      = param->channel;
        enc_lc3_param->bitwidth      = param->bits_depth;
        enc_lc3_param->bitalign      = (param->bits_depth==24)? 32:0;
        enc_lc3_param->frame_dms     = param->frame_duration_ms*10;
        enc_lc3_param->frame_size    = param->frame_size;
        enc_lc3_param->is_interlaced = param->pcm_interlaced;
        enc_lc3_param->plcMeth       = LC3_API_PLC_ADVANCED;
        enc_lc3_param->epmode        = LC3_API_EP_OFF;
        enc_lc3_param->quan_prec     = 48;
        enc_lc3_param->ltpf_flag     = 1;
        enc_lc3_param->cb_alloc      = bt_svc_lea_bc_src_codec_alloc;
        enc_lc3_param->cb_free       = bt_svc_lea_bc_src_codec_free;

        err = lc3_api_encoder_init(enc_lc3_param);
        RUNTIME_ASSERT(LC3_API_OK == err, "%s err %d", __func__, err);

        /* Print info */
        LOG_I("sample_rate:     %d", enc_lc3_param->sample_rate);
        LOG_I("channels:        %d", enc_lc3_param->channels);
        LOG_I("bitwidth:        %d", enc_lc3_param->bitwidth);
        LOG_I("Channels:        %d", enc_lc3_param->channels);
        LOG_I("frame_dms:       %d", enc_lc3_param->frame_dms);
        LOG_I("frame_size:      %d", enc_lc3_param->frame_size);
        LOG_I("is_interlaced:   %d", enc_lc3_param->is_interlaced);
        LOG_I("\n");
    }

    return (void *)enc_lc3_param;
}
static void bt_svc_lea_bc_src_encoder_delete(void *encoder)
{
    bt_svc_lea_bc_src_codec_object_t *codec = (bt_svc_lea_bc_src_codec_object_t *)encoder;

    LC3_Enc_Info *enc_lc3_param = (LC3_Enc_Info *)codec->codec_object;

    if (g_cross_core_encoder_delete_handler)
    {
        bt_svc_lea_bc_src_buffer_free(enc_lc3_param);
        g_cross_core_encoder_delete_handler(codec->codec_index);
    }
    else
    {
        enc_lc3_param->cb_uninit(enc_lc3_param);
        lc3_api_encoder_extra_buf_deinit(enc_lc3_param);
    }
}

static int bt_svc_lea_bc_src_encoder_encode(void *encoder,
    uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len)
{
    int err = LC3_API_ERROR;
    bt_svc_lea_bc_src_codec_object_t *codec = (bt_svc_lea_bc_src_codec_object_t *)encoder;
    LC3_Enc_Info *enc_info = (LC3_Enc_Info *)codec->codec_object;

    if (g_cross_core_encoder_encode_handler)
    {
        err = g_cross_core_encoder_encode_handler(codec->codec_index, input, input_len, output, output_len);
    }
    else
    {
        if (enc_info->is_interlaced)
        {
            err = enc_info->cb_encode_interlaced(enc_info, enc_info->scratch,
                  (void *)input, output, enc_info->frame_size);
        }
        else
        {
            err = enc_info->cb_encode(enc_info, enc_info->scratch,
                  (void **)&input, output, enc_info->frame_size);
        }
        if (err == LC3_API_OK)
        {
            *output_len = enc_info->frame_size;
        }
        else
        {
            *output_len = 0;
            LOG_E("Encodec error!");
        }
    }

    return err;
}

#if APP_BIS_TRAN_CODE_CP_TYPE
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "heap_api.h"
#include "cp_accel.h"
#include "norflash_api.h"

#define CODEC_WAIT_CP_TIMEOUT_US    3000000 // 3 seconds
#define CODEC_WAIT_CP_US_PER_ROUND  10
#define CODEC_WAIT_CP_TIMEOUT_ROUNDS ((CODEC_WAIT_CP_TIMEOUT_US)/(CODEC_WAIT_CP_US_PER_ROUND))

typedef int32_t(*cb_encode)(void* instance, void* scratch, void** input_samples, void* output_bytes, int32_t num_bytes);
typedef int32_t(*cb_decode)(void* instance, void* scratch, void* input_bytes, int32_t num_bytes, void* output_samples, int32_t bfi_ext);

typedef enum
{
    CODEC_CP_STATE_IDLE = 0,
    CODEC_CP_STATE_IN_DECODING = 1,
    CODEC_CP_STATE_IN_ENCODING = 2,
} APP_BIS_TRAN_CODEC_CP_STATE_E;

typedef enum
{
    CODEC_CP_PROCESSING_TYPE_DECODE = 0,
    CODEC_CP_PROCESSING_TYPE_ENCODE = 1,
} APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E;

typedef struct
{
    APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E processing_type;
    uint32_t processor_func;
    void*   lc3_dec_instance;
    void*   scratch;
    void*   input_bytes;
    int32_t num_bytes;
    void*   output_samples;
    int32_t bfi_ext;
} app_bis_tran_cp_decoding_init_t;

typedef struct
{
    APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E processing_type;
    uint32_t processor_func;
    void*   lc3_enc_instance;
    void*   scratch;
    void**   input_samples;
    void*   output_bytes;
    int32_t num_bytes;
} app_bis_tran_cp_encoding_init_t;

typedef struct
{
    int cp_codec_processing_result;
    APP_BIS_TRAN_CODEC_CP_STATE_E cp_codec_state;
    APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E processing_type;
    app_bis_tran_cp_decoding_init_t cp_decoding_info;
    app_bis_tran_cp_encoding_init_t cp_encoding_info;
} app_bis_tran_cp_codec_processing_info_t;

typedef struct
{
    uint8_t cp_codec_user_cnt;
    uint8_t cp_codec_heap_init_cnt;
    heap_handle_t cp_codec_heap;
    osSemaphoreId cp_codec_wait_done_id;
} app_bis_tran_cp_codec_env_info_t;

osSemaphoreDef(cp_codec_done);
app_bis_tran_cp_codec_env_info_t cp_codec_env = {0};
static CP_DATA_LOC app_bis_tran_cp_codec_processing_info_t cp_codec_processing_info = {0};
static unsigned int app_bis_tran_codec_cp_main(uint8_t event);
static unsigned int app_bis_tran_codec_mcu_event(uint8_t event);
static struct cp_task_desc TASK_DESC_BIS_TRAN_CODEC =
{
    CP_ACCEL_STATE_CLOSED, app_bis_tran_codec_cp_main, NULL, app_bis_tran_codec_mcu_event, NULL
};

static int32_t app_bis_tran_codec_audio_decode_over_cp(
    APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E processor_type,
    uint32_t processor_func,
    void*   lc3_dec_instance,
    void*   scratch,
    void*   input_bytes,
    int32_t num_bytes,
    void*   output_samples,
    int32_t bfi_ext)
{
    //app_bis_tran_codec_wait_for_cp_idle();
    osSignalWait(2, osWaitForever);
    cp_codec_processing_info.processing_type = processor_type;
    app_bis_tran_cp_decoding_init_t* pDecodingInfo =
        &(cp_codec_processing_info.cp_decoding_info);
    pDecodingInfo->processor_func = processor_func;
    pDecodingInfo->lc3_dec_instance = lc3_dec_instance;
    pDecodingInfo->scratch = scratch;
    pDecodingInfo->input_bytes = input_bytes;
    pDecodingInfo->num_bytes = num_bytes;
    pDecodingInfo->output_samples = output_samples;
    pDecodingInfo->bfi_ext = bfi_ext;
    cp_codec_processing_info.cp_codec_state = CODEC_CP_STATE_IN_DECODING;
    cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_AOB_CODEC, CP_EVENT_AOB_CODEC_PROCESSING));
    osSemaphoreWait(cp_codec_env.cp_codec_wait_done_id, osWaitForever);

    return cp_codec_processing_info.cp_codec_processing_result;
}

static int32_t app_bis_tran_codec_audio_encode_over_cp(
    APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E processor_type,
    uint32_t processor_func,
    void*   lc3_enc_instance,
    void*   scratch,
    void**   input_samples,
    void*   output_bytes,
    int32_t num_bytes)
{
    cp_codec_processing_info.processing_type = processor_type;
    app_bis_tran_cp_encoding_init_t* pEncodingInfo =
        &(cp_codec_processing_info.cp_encoding_info);
    pEncodingInfo->processor_func = processor_func;
    pEncodingInfo->lc3_enc_instance = lc3_enc_instance;
    pEncodingInfo->scratch = scratch;
    pEncodingInfo->input_samples = input_samples;
    pEncodingInfo->output_bytes = output_bytes;
    pEncodingInfo->num_bytes = num_bytes;

    cp_codec_processing_info.cp_codec_state = CODEC_CP_STATE_IN_ENCODING;
    cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_AOB_CODEC, CP_EVENT_AOB_CODEC_PROCESSING));

    osSemaphoreWait(cp_codec_env.cp_codec_wait_done_id, osWaitForever);

    return cp_codec_processing_info.cp_codec_processing_result;
}

static unsigned int app_bis_tran_codec_mcu_event(uint8_t event)
{
    osSemaphoreRelease(cp_codec_env.cp_codec_wait_done_id);
    return 0;
}

CP_TEXT_SRAM_LOC
static unsigned int app_bis_tran_codec_cp_main(uint8_t event)
{
    switch (event)
    {
    case CP_EVENT_AOB_CODEC_PROCESSING:
    {
        cp_codec_processing_info.cp_codec_processing_result = -1;
        switch (cp_codec_processing_info.processing_type)
        {
        case CODEC_CP_PROCESSING_TYPE_DECODE:
        {
            app_bis_tran_cp_decoding_init_t* pDecodingInfo =
                &(cp_codec_processing_info.cp_decoding_info);
            ASSERT(pDecodingInfo, "cp_decoding_info is empty");
            cp_codec_processing_info.cp_codec_processing_result =
                ((cb_decode)pDecodingInfo->processor_func)(
                    pDecodingInfo->lc3_dec_instance,
                    pDecodingInfo->scratch,
                    pDecodingInfo->input_bytes,
                    pDecodingInfo->num_bytes,
                    pDecodingInfo->output_samples,
                    pDecodingInfo->bfi_ext);
            break;
        }
        case CODEC_CP_PROCESSING_TYPE_ENCODE:
        {
            app_bis_tran_cp_encoding_init_t* pEncodingInfo =
                &(cp_codec_processing_info.cp_encoding_info);
            cp_codec_processing_info.cp_codec_processing_result =
                ((cb_encode)pEncodingInfo->processor_func)(
                    pEncodingInfo->lc3_enc_instance,
                    pEncodingInfo->scratch,
                    pEncodingInfo->input_samples,
                    pEncodingInfo->output_bytes,
                    pEncodingInfo->num_bytes);
            break;
        }
        default:
            break;
        }
        cp_codec_processing_info.cp_codec_state = CODEC_CP_STATE_IDLE;
        break;
    }
    default:
        break;
    }

    cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_AOB_CODEC, CP_EVENT_AOB_CODEC_PROCESSING));

    return 0;
}

static void app_bis_tran_audio_lc3_stop_cp_process(void)
{
    if (cp_codec_env.cp_codec_user_cnt > 0)
    {
        cp_codec_env.cp_codec_user_cnt--;
        if (0 == cp_codec_env.cp_codec_user_cnt)
        {
            LOG_I("lc3 stop codec processing in cp:%s", __func__);
            cp_accel_close(CP_TASK_AOB_CODEC);
        }
    }
}

static void app_bis_tran_audio_lc3_start_cp_process(void)
{
    if (0 == cp_codec_env.cp_codec_user_cnt)
    {
        norflash_api_flush_disable(NORFLASH_API_USER_CP,(uint32_t)cp_accel_init_done);
        cp_accel_open(CP_TASK_AOB_CODEC, &TASK_DESC_BIS_TRAN_CODEC);
        while (cp_accel_init_done() == false)
        {
            LOG_D("[%s] Delay...", __func__);
            osDelay(1);
        }
        norflash_api_flush_enable(NORFLASH_API_USER_CP);

        LOG_I("[%s]", __func__);
    }
    cp_codec_env.cp_codec_user_cnt++;
}

static void app_bis_tran_codec_cp_heap_init(void)
{
    cp_codec_env.cp_codec_heap_init_cnt++;

    if (NULL == cp_codec_env.cp_codec_heap)
    {
        uint8_t *heap_addr;
        uint32_t heap_size;

        cp_pool_init();
        heap_size = cp_pool_total_size();
        cp_pool_get_buff(&heap_addr, heap_size);
        ASSERT(heap_addr, "%s: Failed to get buffer from CP pool: size=%u", __func__, heap_size);

        if (heap_addr)
        {
            cp_codec_env.cp_codec_heap = heap_register(heap_addr, heap_size);
            ASSERT(cp_codec_env.cp_codec_heap, "%s: Failed to register CP heap: ptr=%p size=%u",
                   __func__, heap_addr, heap_size);
        }
    }
}

static void app_bis_tran_codec_cp_heap_deinit(void)
{
    if (cp_codec_env.cp_codec_heap_init_cnt > 0)
    {
        cp_codec_env.cp_codec_heap_init_cnt--;
        if (0 == cp_codec_env.cp_codec_heap_init_cnt)
        {
            cp_codec_env.cp_codec_heap = NULL;
        }
    }
}

static void *app_bis_tran_codec_alloc(void *pool, unsigned size)
{
    void *ptr = NULL;

    if (cp_codec_env.cp_codec_heap)
    {
        ptr = heap_malloc(cp_codec_env.cp_codec_heap, size);
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, size);
    }
    if (ptr == NULL)
    {
        ptr =app_bis_tran_buffer_malloc(size);
        LOG_I("[%s][%d]: %d", __FUNCTION__, __LINE__, size);
        ASSERT(ptr, "%s: Failed to alloc mem in gaf_codec_cp_heap: %u", __func__, size);
    }
    return ptr;
}

static void app_bis_tran_codec_free(void *pool, void *ptr)
{
    if (ptr)
    {
        if (cp_codec_env.cp_codec_heap)
        {
            heap_free(cp_codec_env.cp_codec_heap,ptr);
            LOG_I("gaf cp heap allocate %p", ptr);
        }
        else
        {
            app_bis_tran_buffer_free(ptr);
        }
    }
}

static void app_bis_tran_decoder_init(void)
{
    int err = LC3_API_OK;
    LC3_Dec_Info *dec_lc3_param = &codec_env.decoder_info.dec_param;

    LOG_I("app_bap_stream_lc3_decoder_init");

    if (!cp_codec_env.cp_codec_wait_done_id)
    {
        cp_codec_env.cp_codec_wait_done_id =
            osSemaphoreCreate(osSemaphore(cp_codec_done), 0);
    }

    app_bis_tran_codec_cp_heap_init();
    app_bis_tran_audio_lc3_start_cp_process();

    dec_lc3_param->sample_rate   = codec_env.decoder_info.param.sample_rate;
    dec_lc3_param->channels      = codec_env.decoder_info.param.channel;
    dec_lc3_param->bitwidth      = codec_env.decoder_info.param.bits_depth;
    dec_lc3_param->bitalign      = (dec_lc3_param->bitwidth==24)? 32:0;
    dec_lc3_param->frame_dms     = codec_env.decoder_info.param.frame_duration_ms*10;
    dec_lc3_param->frame_size    = codec_env.decoder_info.param.frame_size;
    dec_lc3_param->is_interlaced = codec_env.decoder_info.param.pcm_interlaced;
    dec_lc3_param->plcMeth       = LC3_API_PLC_ADVANCED;
    dec_lc3_param->epmode        = LC3_API_EP_OFF;
    dec_lc3_param->cb_alloc      = app_bis_tran_codec_alloc;
    dec_lc3_param->cb_free       = app_bis_tran_codec_free;

    err = lc3_api_decoder_init(dec_lc3_param);

    ASSERT(LC3_API_OK == err, "%s err %d", __func__, err);

    /* Print info */
    LOG_I("sample_rate:     %d", dec_lc3_param->sample_rate);
    LOG_I("channels:        %d", dec_lc3_param->channels);
    LOG_I("bitwidth:        %d", dec_lc3_param->bitwidth);
    LOG_I("Channels:        %d", dec_lc3_param->channels);
    LOG_I("frame_dms:       %d", dec_lc3_param->frame_dms);
    LOG_I("frame_size:      %d", dec_lc3_param->frame_size);
    LOG_I("is_interlaced:   %d", dec_lc3_param->is_interlaced);
    LOG_I("\n");
}

static void app_bis_tran_decoder_deinit(void)
{
    LC3_Dec_Info *dec_lc3_param = &codec_env.decoder_info.dec_param;

    app_bis_tran_audio_lc3_stop_cp_process();
    app_bis_tran_codec_cp_heap_deinit();

    if (0 == cp_codec_env.cp_codec_user_cnt)
    {
        cp_codec_env.cp_codec_wait_done_id = NULL;
    }

    if(dec_lc3_param->cb_uninit)
        dec_lc3_param->cb_uninit(dec_lc3_param);
}

static int bt_svc_lea_bc_src_decoder_decode(void *input, uint32_t input_len, void *output, uint32_t *output_len)
{
    int32_t err = LC3_API_OK;
    LC3_Dec_Info *p_lc3_dec_info = &codec_env.decoder_info.dec_param;
    ASSERT(p_lc3_dec_info, "p_lc3_dec_info is empty in %s ", __func__);

    APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E sampleBits = CODEC_CP_PROCESSING_TYPE_DECODE;
    if(p_lc3_dec_info->bitwidth ==24 )
        sampleBits = CODEC_CP_PROCESSING_TYPE_DECODE;
    if(p_lc3_dec_info->is_interlaced)
    {
        err = app_bis_tran_codec_audio_decode_over_cp(sampleBits,
                (uint32_t)p_lc3_dec_info->cb_decode_interlaced, p_lc3_dec_info, p_lc3_dec_info->scratch,
                input, input_len, output, (input_len==0)? 1:0);
    }
    else
    {
        uint8_t* temp_output = (uint8_t*)output;
        uint32_t xlen = p_lc3_dec_info->frame_samples*p_lc3_dec_info->bitalign/8;
        void* pcms[4];
        pcms[0] = temp_output;
        pcms[1] = temp_output + xlen;
        pcms[2] = temp_output + xlen*2;
        pcms[3] = temp_output + xlen*3;
        err = app_bis_tran_codec_audio_decode_over_cp(sampleBits,
                (uint32_t)p_lc3_dec_info->cb_decode, p_lc3_dec_info, p_lc3_dec_info->scratch,
                input, input_len, pcms, (input_len==0)? 1:0);
    }

    if (err == LC3_API_OK)
    {
        *output_len = p_lc3_dec_info->frame_samples;
    }
    else
    {
        *output_len = 0;
        LOG_E("Encodec error!");
    }

    LOG_D("[dec]%d->%d\n",p_lc3_dec_info->frame_size,p_lc3_dec_info->frame_samples);
    return (int)err;
}

static void app_bis_tran_encoder_init(void)
{
    int err = LC3_API_OK;
    LC3_Enc_Info *enc_lc3_param = &codec_env.encoder_info.enc_param;

    LOG_I("app_bap_stream_lc3_encoder_init, %d", sizeof(cp_codec_env));

    if (!cp_codec_env.cp_codec_wait_done_id)
    {
        cp_codec_env.cp_codec_wait_done_id =
            osSemaphoreCreate(osSemaphore(cp_codec_done), 0);
    }

    app_bis_tran_codec_cp_heap_init();
    app_bis_tran_audio_lc3_start_cp_process();

    enc_lc3_param->sample_rate   = codec_env.encoder_info.param.sample_rate;
    enc_lc3_param->channels      = codec_env.encoder_info.param.channel;
    enc_lc3_param->bitwidth      = codec_env.encoder_info.param.bits_depth;
    enc_lc3_param->bitalign      = (enc_lc3_param->bitwidth==24)? 32:0;
    enc_lc3_param->frame_dms     = codec_env.encoder_info.param.frame_duration_ms*10;
    enc_lc3_param->frame_size    = codec_env.encoder_info.param.frame_size;
    enc_lc3_param->is_interlaced = codec_env.encoder_info.param.pcm_interlaced;
    enc_lc3_param->plcMeth       = LC3_API_PLC_ADVANCED;
    enc_lc3_param->epmode        = LC3_API_EP_OFF;
    enc_lc3_param->cb_alloc      = app_bis_tran_codec_alloc;
    enc_lc3_param->cb_free       = app_bis_tran_codec_free;

    err = lc3_api_encoder_init(enc_lc3_param);
    ASSERT(LC3_API_OK == err, "%s err %d", __func__, err);

    /* Print info */
    LOG_I("sample_rate:     %d", enc_lc3_param->sample_rate);
    LOG_I("channels:        %d", enc_lc3_param->channels);
    LOG_I("bitwidth:        %d", enc_lc3_param->bitwidth);
    LOG_I("Channels:        %d", enc_lc3_param->channels);
    LOG_I("frame_dms:       %d", enc_lc3_param->frame_dms);
    LOG_I("frame_size:      %d", enc_lc3_param->frame_size);
    LOG_I("is_interlaced:   %d", enc_lc3_param->is_interlaced);

    LOG_I("\n");
}
static void app_bis_tran_encoder_deinit(void)
{
    LC3_Dec_Info *enc_lc3_param = &codec_env.decoder_info.enc_param;

    app_bis_tran_audio_lc3_stop_cp_process();
    app_bis_tran_codec_cp_heap_deinit();

    if (0 == cp_codec_env.cp_codec_user_cnt)
    {
        cp_codec_env.cp_codec_wait_done_id = NULL;
    }

    if(enc_lc3_param->cb_uninit)
        enc_lc3_param->cb_uninit(enc_lc3_param);
}

static int bt_svc_lea_bc_src_encoder_encode(void *input, uint32_t input_len, void *output, uint32_t *output_len)
{
    int err = LC3_API_OK;
    LC3_Enc_Info *enc_info = &codec_env.encoder_info.enc_param;
    APP_BIS_TRAN_CODEC_CP_PROCESSING_TYPE_E sampleBits = CODEC_CP_PROCESSING_TYPE_ENCODE;

    if(enc_info->bitwidth==24)
        sampleBits = CODEC_CP_PROCESSING_TYPE_ENCODE;
    err = app_bis_tran_codec_audio_encode_over_cp(sampleBits,
        (uint32_t)enc_info->cb_encode, enc_info, enc_info->scratch,
        &input, output, enc_info->frame_size);

    if (err == LC3_API_OK)
    {
        *output_len = enc_info->frame_size;
    }
    else
    {
        *output_len = 0;
        LOG_E("Encodec error!");
    }

    LOG_D("[lc3][enc]%d->%d\n",enc_info->frame_samples,enc_info->frame_size);
    return (int)err;
}


#endif

#if APP_BIS_TRAN_CODE_M55_TYPE

GAF_AUDIO_STREAM_ENV_T bis_trans_StreamEnv = {};

bool bis_tran_to_store_pcm(GAF_AUDIO_STREAM_ENV_T *pStreamEnv,     uint8_t* ptrBuf, 
        uint32_t length, uint32_t frameLen, CODEC_CORE_INFO_T *coreInfo)
{
    if (coreInfo->instance_status < INSTANCE_INITIALIZED) {
        LOG_W("instance_status:%d err", coreInfo->instance_status);
        return false;
    }

    cfifo *fifo = pStreamEnv->stream_context.capture_pcm_fifo[coreInfo->instance_handle];
    CC_CAPTURE_DATA_T header;

    if (cfifo_free_space(fifo) < length + sizeof(CC_CAPTURE_DATA_T))
    {
        LOG_W("b_instance:%d pcm len:%d fifo overflow", coreInfo->instance_handle, length);
        goto exit;
    }

    static uint32_t cnt = 0;
    cnt++;

    header.time_stamp = cnt;
    header.data_len = length;
    header.frame_size = frameLen;

    cfifo_put(fifo, (uint8_t*)(&header), sizeof(CC_CAPTURE_DATA_T));
    cfifo_put(fifo, ptrBuf, length);
    // LOG_I("ZHY %d send pcm %u", coreInfo->instance_handle, header.time_stamp);
exit:
    if (!(*pStreamEnv->stream_context.isEncoding[coreInfo->instance_handle]))
    {
        gaf_cc_capture_data_notify(coreInfo->core_type);
    }

    return true;
}

bool bis_tran_to_fetch_frame(GAF_AUDIO_STREAM_ENV_T *pStreamEnv, uint8_t *ptrData,
            uint32_t dataLen, uint8_t instance_handle)
{
    uint8_t waitFrameCnt = 0;
    cfifo *fifo = pStreamEnv->stream_context.capture_frame_fifo[instance_handle];
    uint32_t headerLen = sizeof(CC_CAPTURE_DATA_T);
    uint32_t frame_size = pStreamEnv->stream_info.captureInfo.codec_info.frame_size * \
                pStreamEnv->stream_info.captureInfo.codec_info.num_channels;
    CC_CAPTURE_DATA_T out_frame = {0};

    do
    {
peek_packet:
        if (cfifo_len(fifo) < frame_size + headerLen)
        {
            waitFrameCnt++;
            if (1 >= waitFrameCnt)
            {
                osDelay(2);
                goto peek_packet;
            }
            else
            {
                LOG_D("instance:%d frame fifo empty, pcm fifo len %d, wait %d ms!",
                    instance_handle, cfifo_len(pStreamEnv->stream_context.capture_pcm_fifo[instance_handle]), waitFrameCnt * 2);
                return false;
            }
        }

        cfifo_peek_to_buf(fifo, (uint8_t *)&out_frame, headerLen);
        // LOG_I("ZHY %d get frame %u", instance_handle, out_frame.time_stamp);
        cfifo_pop(fifo, NULL, headerLen);
        cfifo_pop(fifo, ptrData, dataLen);
        cfifo_pop(fifo, NULL, frame_size - dataLen);

    }while(0);
    return true;
}

static uint8_t codec_num = 0;
static uint8_t codec_rsp = 0;

static void bis_trans_capture_encoder_init_rsp(void *_initRsp)
{
    CC_CAPTURE_INIT_RSP_T *initRsp = (CC_CAPTURE_INIT_RSP_T*)_initRsp;
    GAF_AUDIO_STREAM_ENV_T *pStreamEnv = (GAF_AUDIO_STREAM_ENV_T*)initRsp->ptr2;

    codec_rsp++;

    LOG_I("%s instance_handle:%d codec num %d rsp num %d", __func__, initRsp->instance_handle, codec_num, codec_rsp);

    GAF_AUDIO_BIS_STREAM_CHANNEL_INFO_T *pInfo = (GAF_AUDIO_BIS_STREAM_CHANNEL_INFO_T*)initRsp->ptr;
    pInfo->codec_core_info.instance_handle = initRsp->instance_handle;
    pInfo->codec_core_info.instance_status = INSTANCE_INITIALIZED;

    pStreamEnv->stream_context.capture_frame_fifo[initRsp->instance_handle] = initRsp->frame_fifo;
    pStreamEnv->stream_context.capture_pcm_fifo[initRsp->instance_handle] = initRsp->pcm_fifo;
    pStreamEnv->stream_context.isEncoding[initRsp->instance_handle] = initRsp->isEncoding;

}

const MEDIA_STREAM_CC_FUNC_LIST bis_trans_cc_func_list =
{
    .decoder_core_init_rsp = NULL,
    .encoder_core_init_rsp = bis_trans_capture_encoder_init_rsp,
};

uint8_t app_bis_tran_codec_ready(void)
{
    return codec_rsp;
}

static void app_bis_register_cc_func_list(void)
{
    if (codec_num == 0)
    {
        codec_rsp = 0;
        gaf_cc_media_stream_func_register((void*)&bis_trans_cc_func_list);
    }
    codec_num++;
}

static void app_bis_capture_encoder_init(bt_svc_lea_bc_src_codec_param_t *param)
{
    CC_CAPTURE_INIT_REQ_T initReq;
    uint32_t core_type = M55_CORE;

    GAF_AUDIO_BIS_STREAM_CHANNEL_INFO_T *bisChInfo = &bis_trans_StreamEnv.stream_info.captureInfo.bisChInfo[param->codec_id];

    uint32_t sample_bytes = param->bits_depth/8;
    if (24 == param->bits_depth) {
        sample_bytes = 4;
    }

    uint32_t pcm_size_cumpute=
                (uint32_t)(((param->frame_duration_ms * 1000)*
             param->sample_rate * sample_bytes *
             param->channel) / (1000 * 1000));

    uint16_t frame_size_cumpute =((param->frame_size)/(param ->channel)) ;

    bis_trans_StreamEnv.stream_info.captureInfo.codec_info.frame_size = (frame_size_cumpute);
    bis_trans_StreamEnv.stream_info.captureInfo.codec_info.bits_depth = param->bits_depth;
    bis_trans_StreamEnv.stream_info.captureInfo.codec_info.frame_ms = param ->frame_duration_ms;
    bis_trans_StreamEnv.stream_info.captureInfo.codec_info.num_channels = param ->channel;
    bis_trans_StreamEnv.stream_info.captureInfo.codec_info.pcm_size = (pcm_size_cumpute);
    bis_trans_StreamEnv.stream_info.captureInfo.codec_info.sample_rate = param->sample_rate;

    bis_trans_StreamEnv.stream_info.is_bis = 1;
    bisChInfo->codec_core_info.core_type = core_type;
    bisChInfo->codec_core_info.instance_status = INSTANCE_INITIALIZING;

    initReq.encoder_info.sample_rate = param->sample_rate;
    initReq.encoder_info.num_channels = param->channel;
    initReq.encoder_info.bits_depth = param->bits_depth;
    initReq.encoder_info.frame_ms = param ->frame_duration_ms;
    initReq.encoder_info.frame_size = frame_size_cumpute;

    initReq.encoder_info.pcm_size = (pcm_size_cumpute);

    initReq.codec_type = LC3;
    initReq.pcm_size = (uint16_t)(pcm_size_cumpute);

    LOG_I("%s id %d pcm_size:%d",__func__, param->codec_id, initReq.pcm_size);

    initReq.algoProcess = false;
    initReq.isBis = true;
    initReq.ptr = (void*)bisChInfo;
    initReq.ptr2 = &bis_trans_StreamEnv;

    gaf_cc_capture_feed_init_req(&initReq, core_type);
}

void app_bis_capture_encoder_deinit(GAF_AUDIO_STREAM_ENV_T *pStreamEnv, uint8_t codec_id, bool isRetrigger)
{
    CC_CAPTURE_DEINIT_REQ_T deinitReq;
    uint32_t core_type;
    deinitReq.isRetrigger = isRetrigger;
    deinitReq.isBis = pStreamEnv->stream_info.is_bis;
    if (pStreamEnv->stream_info.is_bis) {
        deinitReq.instance_handle = pStreamEnv->stream_info.captureInfo.bisChInfo[codec_id].codec_core_info.instance_handle;
        core_type = pStreamEnv->stream_info.captureInfo.bisChInfo[codec_id].codec_core_info.core_type;
        pStreamEnv->stream_info.captureInfo.bisChInfo[codec_id].codec_core_info.instance_status = INSTANCE_IDLE;
    }
    else {
        deinitReq.instance_handle = pStreamEnv->stream_info.captureInfo.aseChInfo[codec_id].codec_core_info.instance_handle;
        core_type = pStreamEnv->stream_info.captureInfo.aseChInfo[codec_id].codec_core_info.core_type;
        pStreamEnv->stream_info.captureInfo.aseChInfo[codec_id].codec_core_info.instance_status = INSTANCE_IDLE;
    }

    gaf_cc_capture_feed_deinit_req(&deinitReq, core_type);
}


static void *bt_svc_lea_bc_src_decoder_creat(bt_svc_lea_bc_src_codec_param_t *param)
{

    return NULL;
}

static void bt_svc_lea_bc_src_decoder_delete(void * decoder)
{

}

static int  bt_svc_lea_bc_src_decoder_decode(void * decoder,
    uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len)
{

    return 0;
}

static void *bt_svc_lea_bc_src_encoder_creat(bt_svc_lea_bc_src_codec_param_t *param)
{
    LC3_Enc_Info *enc_lc3_param = NULL;

    enc_lc3_param = (LC3_Enc_Info *)bt_svc_lea_bc_src_codec_alloc(NULL, sizeof(LC3_Enc_Info));

    if (!enc_lc3_param)
    {
        LOG_E("[%s][%d]: creat codec fail!!!", __FUNCTION__, __LINE__);
        return NULL;
    }

    app_bis_register_cc_func_list();

    app_bis_capture_encoder_init(param);

    LOG_I("app_bap_stream_lc3_encoder_init %d m55", param->codec_id);


    return (void *)enc_lc3_param;
}

static void bt_svc_lea_bc_src_encoder_delete(void *encoder)
{
    bt_svc_lea_bc_src_codec_object_t *codec = (bt_svc_lea_bc_src_codec_object_t *)encoder;

    LC3_Enc_Info *enc_lc3_param = (LC3_Enc_Info *)codec->codec_object;

    bt_svc_lea_bc_src_codec_free(NULL, enc_lc3_param);

    codec_num--;

    LOG_I("app_bap_stream_lc3_encoder_deinit %d m55", codec->codec_id);

    app_bis_capture_encoder_deinit(&bis_trans_StreamEnv, codec->codec_id, false);
}

static int bt_svc_lea_bc_src_encoder_encode(void *encoder,
    uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len)
{
    int err = LC3_API_ERROR;

    bool is_fetch = false;

    uint32_t frame_len = (uint32_t)(bis_trans_StreamEnv.stream_info.captureInfo.codec_info.frame_size *
                bis_trans_StreamEnv.stream_info.captureInfo.codec_info.num_channels);

    bt_svc_lea_bc_src_codec_object_t *codec = NULL;
    codec = (bt_svc_lea_bc_src_codec_object_t *)encoder;

    bis_tran_to_store_pcm(&bis_trans_StreamEnv, input , input_len,
        frame_len, &bis_trans_StreamEnv.stream_info.captureInfo.bisChInfo[codec->codec_id].codec_core_info);
    // LOG_I("ZHY codec_id %d", codec->codec_id);

    uint8_t cnt = 0;
    while(cnt<5)
    {
        is_fetch = bis_tran_to_fetch_frame(&bis_trans_StreamEnv,output,frame_len,
                    bis_trans_StreamEnv.stream_info.captureInfo.bisChInfo[codec->codec_id].codec_core_info.instance_handle);
        cnt++;
        if(is_fetch == true)
        {
            break;
        }

    }

    if(is_fetch == true)
    {
        err = LC3_API_OK;
        *output_len = frame_len;
    }
    else
    {
        *output_len = 0;
        LOG_E("Encodec error!");
    }

    return err;
}

#endif

static const bt_svc_lea_bc_src_codec_func_t bt_svc_lea_bc_src_codec =
{
    .decoder_creat_func        = bt_svc_lea_bc_src_decoder_creat,
    .decoder_delete_func       = bt_svc_lea_bc_src_decoder_delete,
    .decoder_decode_func       = bt_svc_lea_bc_src_decoder_decode,
    .encoder_creat_func        = bt_svc_lea_bc_src_encoder_creat,
    .encoder_delete_func       = bt_svc_lea_bc_src_encoder_delete,
    .encoder_encode_func       = bt_svc_lea_bc_src_encoder_encode,
};


int bt_svc_lea_bc_src_codec_encode(void *codec, uint8_t *input, uint32_t input_len,
                                                    uint8_t *output, uint32_t *output_len)
{
    int ret = BT_SVC_LEA_BC_SRC_CODEC_ERROR;
    bt_svc_lea_bc_src_codec_object_t *encoder = NULL;

    if (!codec)
    {
        return ret;
    }

    encoder = (bt_svc_lea_bc_src_codec_object_t *)codec;
    osMutexAcquire(encoder->mutex_id , osWaitForever);
    if (encoder->codec_object && (encoder->codec_type == BT_SVC_LEA_BC_SRC_ENCODER))
    {
        ret = bt_svc_lea_bc_src_codec.encoder_encode_func(
            encoder, input, input_len, output, output_len);
    }
    osMutexRelease(encoder->mutex_id);

    return ret;
}

int bt_svc_lea_bc_src_codec_decode(void *codec, uint8_t *input, uint32_t input_len,
                                                    uint8_t *output, uint32_t *output_len)
{
    int ret = BT_SVC_LEA_BC_SRC_CODEC_OK;
    bt_svc_lea_bc_src_codec_object_t *decoder = NULL;

    decoder = (bt_svc_lea_bc_src_codec_object_t *)codec;
    osMutexAcquire(decoder->mutex_id , osWaitForever);
    if (decoder->codec_type == BT_SVC_LEA_BC_SRC_DECODER)
    {
        ret = bt_svc_lea_bc_src_codec.decoder_decode_func(
            decoder->codec_object, input, input_len, output, output_len);
    }
    osMutexRelease(decoder->mutex_id);

    return ret;
}

void *bt_svc_lea_bc_src_codec_creat(bt_svc_lea_bc_src_codec_param_t *param)
{
    bt_svc_lea_bc_src_codec_object_t *codec = NULL;

    codec = (bt_svc_lea_bc_src_codec_object_t *)bt_svc_lea_bc_src_buffer_malloc(sizeof(bt_svc_lea_bc_src_codec_object_t));
    if (!codec)
    {
        LOG_E("[%s][%d]: creat codec fail!!!", __FUNCTION__, __LINE__);
        return NULL;
    }
    codec->codec_index = param->codec_index;
    codec->codec_type = param->codec_type;
    codec->mutex_id = osMutexNew(&codec->mutex_attr);
    if (!codec->mutex_id )
    {
        RUNTIME_ASSERT(0, "[%s][%d] New mutex fail!", __FUNCTION__,  __LINE__);
    }

    if (param->codec_type == BT_SVC_LEA_BC_SRC_ENCODER)
    {
        codec->codec_object = bt_svc_lea_bc_src_codec.encoder_creat_func(param);
    }
    else
    {
        codec->codec_object = bt_svc_lea_bc_src_codec.decoder_creat_func(param);
    }

    return (void *)codec;
}

bool bt_svc_lea_bc_src_codec_delete(void *codec)
{
    bt_svc_lea_bc_src_codec_object_t *codec_obj = (bt_svc_lea_bc_src_codec_object_t *)codec;

    if (!codec)
    {
        LOG_E("[%s][%d]: codec delete fail!!!", __FUNCTION__, __LINE__);
        return false;
    }

    osMutexAcquire(codec_obj->mutex_id , osWaitForever);
    if (codec_obj->codec_type == BT_SVC_LEA_BC_SRC_ENCODER)
    {
        bt_svc_lea_bc_src_codec.encoder_delete_func(codec_obj);
        codec_obj->codec_object = NULL;
    }
    else
    {
        bt_svc_lea_bc_src_codec.decoder_delete_func(codec_obj->codec_object);
        codec_obj->codec_object = NULL;
    }
    osMutexRelease(codec_obj->mutex_id);
    osMutexDelete(codec_obj->mutex_id);
    bt_svc_lea_bc_src_buffer_free(codec_obj);

    return true;
}

int bt_svc_lea_bc_src_codec_ready(void)
{
    if (g_cross_core_codec_ready_handler)
    {
        return g_cross_core_codec_ready_handler();
    }
    else
    {
        return 0;
    }
}


void bt_svc_lea_bc_src_codec_set_cross_core_encoder_callbacks(int (*codec_ready_handler)(void),
    void (*creat_handler)(uint8_t codec_index, uint8_t codec_type, uint8_t pcm_interlaced, uint8_t bits_depth,
                          uint8_t channel, uint32_t sample_rate, uint32_t frame_duration_ms, uint32_t frame_size),
    void (*delete_handler)(uint8_t codec_index),
    int (*encode_handler)(uint8_t codec_index,
        uint8_t *input, uint32_t input_len, uint8_t *output, uint32_t *output_len))
{
    g_cross_core_codec_ready_handler = codec_ready_handler;
    g_cross_core_encoder_creat_handler = creat_handler;
    g_cross_core_encoder_delete_handler = delete_handler;
    g_cross_core_encoder_encode_handler = encode_handler;
}
