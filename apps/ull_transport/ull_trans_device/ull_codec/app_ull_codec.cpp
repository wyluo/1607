/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 * @brief ULL Transport LC3 codec module - implementation.
 *
 * Wraps the LC3 library (lc3_process.h) in a uniform create/delete/encode/
 * decode API so that the BIS and CIS transport modules can share the same
 * codec interface without each duplicating LC3 boilerplate.
 *
 ****************************************************************************/
#include "app_ull_codec.h"
#include "lc3_process.h"

/* ------------------------------------------------------------------ */
/* Internal types                                                     */
/* ------------------------------------------------------------------ */

/**
 * Runtime codec object: holds the LC3 info pointer, its role, and a mutex
 * to serialise concurrent encode/decode calls on the same instance.
 */
typedef struct
{
    ull_codec_type_t  type;
    void             *lc3_info;     ///< LC3_Dec_Info* or LC3_Enc_Info*
    osMutexId_t        mutex_id;
    uint32_t           pcm_frame_bytes;  ///< Expected PCM bytes per frame for input validation
} ull_codec_obj_t;

/* ------------------------------------------------------------------ */
/* LC3 alloc / free callbacks (use the BES heap)                                 */
/* ------------------------------------------------------------------ */

static void *ull_codec_lc3_alloc(void *pool, unsigned size)
{
    return gaf_stream_heap_cmalloc(1, size);
}

static void ull_codec_lc3_free(void *pool, void *ptr)
{
    gaf_stream_heap_free(ptr);
}

/* ------------------------------------------------------------------ */
/* Create                                                             */
/* ------------------------------------------------------------------ */

void *ull_codec_create(ull_codec_type_t type, const ull_codec_param_t *param)
{
    if (param == NULL)
    {
        return NULL;
    }

    ull_codec_obj_t *obj = (ull_codec_obj_t *)ull_codec_lc3_alloc(NULL, sizeof(ull_codec_obj_t));
    if (obj == NULL)
    {
        return NULL;
    }
    memset(obj, 0, sizeof(*obj));

    obj->type = type;

    obj->mutex_id = osMutexNew(NULL);
    if (obj->mutex_id == NULL)
    {
        ull_codec_lc3_free(NULL, obj);
        return NULL;
    }

    if (type == ULL_CODEC_ENCODER)
    {
        LC3_Enc_Info *enc = (LC3_Enc_Info *)ull_codec_lc3_alloc(NULL, sizeof(LC3_Enc_Info));
        if (enc == NULL)
        {
            osMutexDelete(obj->mutex_id);
            ull_codec_lc3_free(NULL, obj);
            return NULL;
        }
        memset(enc, 0, sizeof(*enc));

        enc->sample_rate   = param->sample_rate;
        enc->channels      = param->channel;
        enc->bitwidth      = param->bits_depth;
        enc->bitalign      = (param->bits_depth == 24) ? 32 : 0;
        enc->frame_dms     = param->frame_duration_ms * 10;
        enc->frame_size    = param->frame_size;
        enc->is_interlaced = param->pcm_interlaced;
        enc->plcMeth       = LC3_API_PLC_ADVANCED;
        enc->epmode        = LC3_API_EP_OFF;
        enc->quan_prec     = 48;
        enc->ltpf_flag     = 1;
        enc->cb_alloc      = ull_codec_lc3_alloc;
        enc->cb_free       = ull_codec_lc3_free;

        int32_t err = lc3_api_encoder_init(enc);
        if (err != LC3_API_OK)
        {
            ull_codec_lc3_free(NULL, enc);
            osMutexDelete(obj->mutex_id);
            ull_codec_lc3_free(NULL, obj);
            return NULL;
        }

        obj->pcm_frame_bytes = (uint32_t)param->frame_duration_ms * param->sample_rate /
                               1000 * param->channel * (param->bits_depth == 24 ? 32 : param->bits_depth) / 8;
        obj->lc3_info = enc;
    }
    else if (type == ULL_CODEC_DECODER)
    {
        LC3_Dec_Info *dec = (LC3_Dec_Info *)ull_codec_lc3_alloc(NULL, sizeof(LC3_Dec_Info));
        if (dec == NULL)
        {
            osMutexDelete(obj->mutex_id);
            ull_codec_lc3_free(NULL, obj);
            return NULL;
        }
        memset(dec, 0, sizeof(*dec));

        dec->sample_rate   = param->sample_rate;
        dec->channels      = param->channel;
        dec->bitwidth      = param->bits_depth;
        dec->bitalign      = (param->bits_depth == 24) ? 32 : 0;
        dec->frame_dms     = param->frame_duration_ms * 10;
        dec->frame_size    = param->frame_size;
        dec->is_interlaced = param->pcm_interlaced;
        dec->plcMeth       = LC3_API_PLC_ADVANCED;
        dec->epmode        = LC3_API_EP_OFF;
        dec->cb_alloc      = ull_codec_lc3_alloc;
        dec->cb_free       = ull_codec_lc3_free;

        int32_t err = lc3_api_decoder_init(dec);
        if (err != LC3_API_OK)
        {
            ull_codec_lc3_free(NULL, dec);
            osMutexDelete(obj->mutex_id);
            ull_codec_lc3_free(NULL, obj);
            return NULL;
        }

        obj->pcm_frame_bytes = (uint32_t)param->frame_duration_ms * param->sample_rate /
                               1000 * param->channel * (param->bits_depth == 24 ? 32 : param->bits_depth) / 8;
        obj->lc3_info = dec;
    }
    else
    {
        /* Invalid codec type: reject instead of falling through to decoder. */
        osMutexDelete(obj->mutex_id);
        ull_codec_lc3_free(NULL, obj);
        return NULL;
    }

    return obj;
}

/* ------------------------------------------------------------------ */
/* Delete                                                             */
/* ------------------------------------------------------------------ */

bool ull_codec_delete(void *codec)
{
    if (codec == NULL)
    {
        return false;
    }

    ull_codec_obj_t *obj = (ull_codec_obj_t *)codec;

    if (obj->type == ULL_CODEC_ENCODER)
    {
        LC3_Enc_Info *enc = (LC3_Enc_Info *)obj->lc3_info;
        if (enc)
        {
            if (enc->cb_uninit)
            {
                enc->cb_uninit(enc);
            }
            lc3_api_encoder_extra_buf_deinit(enc);
            ull_codec_lc3_free(NULL, enc);
        }
    }
    else
    {
        LC3_Dec_Info *dec = (LC3_Dec_Info *)obj->lc3_info;
        if (dec)
        {
            if (dec->cb_uninit)
            {
                dec->cb_uninit(dec);
            }
            lc3_api_decoder_extra_buf_deinit(dec);
            ull_codec_lc3_free(NULL, dec);
        }
    }

    if (obj->mutex_id)
    {
        osMutexDelete(obj->mutex_id);
    }

    ull_codec_lc3_free(NULL, obj);
    return true;
}

/* ------------------------------------------------------------------ */
/* Encode                                                             */
/* ------------------------------------------------------------------ */

int ull_codec_encode(void *codec, const uint8_t *input, uint32_t input_len,
                     uint8_t *output, uint32_t *output_len)
{
    int err = LC3_API_ERROR;

    if (codec == NULL || input == NULL || output == NULL || output_len == NULL)
    {
        return err;
    }

    ull_codec_obj_t *obj = (ull_codec_obj_t *)codec;

    if (obj->type != ULL_CODEC_ENCODER)
    {
        return err;
    }

    LC3_Enc_Info *enc = (LC3_Enc_Info *)obj->lc3_info;

    if (enc == NULL)
    {
        return err;
    }

    if (input_len < obj->pcm_frame_bytes)
    {
        TRACE(2, "[%s] input_len %u < required %u", __func__, input_len, obj->pcm_frame_bytes);
        return err;
    }

    osMutexAcquire(obj->mutex_id, osWaitForever);

    if (enc->is_interlaced)
    {
        if (enc->cb_encode_interlaced == NULL)
        {
            TRACE(0, "[%s] cb_encode_interlaced is NULL", __func__);
            osMutexRelease(obj->mutex_id);
            return err;
        }
        err = enc->cb_encode_interlaced(enc, enc->scratch,
              (void *)input, output, enc->frame_size);
    }
    else
    {
        if (enc->cb_encode == NULL)
        {
            TRACE(0, "[%s] cb_encode is NULL", __func__);
            osMutexRelease(obj->mutex_id);
            return err;
        }
        void *input_ptr = (void *)input;
        err = enc->cb_encode(enc, enc->scratch,
              &input_ptr, output, enc->frame_size);
    }

    if (err == LC3_API_OK)
    {
        *output_len = enc->frame_size;
    }
    else
    {
        *output_len = 0;
    }

    osMutexRelease(obj->mutex_id);
    return err;
}

/* ------------------------------------------------------------------ */
/* Decode                                                             */
/* ------------------------------------------------------------------ */

int ull_codec_decode(void *codec, const uint8_t *input, uint32_t input_len,
                     uint8_t *output, uint32_t *output_len)
{
    int err = LC3_API_ERROR;

    if (codec == NULL || output == NULL || output_len == NULL)
    {
        return err;
    }

    ull_codec_obj_t *obj = (ull_codec_obj_t *)codec;

    if (obj->type != ULL_CODEC_DECODER)
    {
        return err;
    }

    LC3_Dec_Info *dec = (LC3_Dec_Info *)obj->lc3_info;

    if (dec == NULL)
    {
        return err;
    }

    osMutexAcquire(obj->mutex_id, osWaitForever);

    if (dec->is_interlaced)
    {
        if (dec->cb_decode_interlaced == NULL)
        {
            TRACE(0, "[%s] cb_decode_interlaced is NULL", __func__);
            osMutexRelease(obj->mutex_id);
            return err;
        }
        err = dec->cb_decode_interlaced(dec, dec->scratch, (void *)input,
              input_len, output, (input_len == 0) ? 1 : 0);
    }
    else
    {
        if (dec->cb_decode == NULL)
        {
            TRACE(0, "[%s] cb_decode is NULL", __func__);
            osMutexRelease(obj->mutex_id);
            return err;
        }
        uint8_t *temp_output = (uint8_t *)output;
        uint32_t xlen = dec->frame_samples * dec->bitalign / 8;
        void *pcms[4];
        pcms[0] = temp_output;
        pcms[1] = temp_output + xlen;
        pcms[2] = temp_output + xlen * 2;
        pcms[3] = temp_output + xlen * 3;

        err = dec->cb_decode(dec, dec->scratch, (void *)input,
              input_len, pcms, (input_len == 0) ? 1 : 0);
    }

    if (err == LC3_API_OK)
    {
        *output_len = dec->frame_samples * dec->bitalign / 8;
    }
    else
    {
        *output_len = 0;
    }

    osMutexRelease(obj->mutex_id);
    return err;
}
