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

#ifndef __WALKIE_TALKIE_CODEC_OVER_CP_H__
#define __WALKIE_TALKIE_CODEC_OVER_CP_H__

typedef enum
{
    WT_CODEC_CP_PROCESSING_TYPE_DECODE = 0,
    WT_CODEC_CP_PROCESSING_TYPE_ENCODE = 1,
} WT_CODEC_CP_PROCESSING_TYPE_E;

void wt_audio_opus_start_cp_process(void);

void wt_audio_opus_stop_cp_process(void);

void wt_audio_codec2_start_cp_process(void);

void wt_audio_codec2_stop_cp_process(void);

typedef struct {
    void* buff;
    int size;
}in_buff_t;

typedef struct {
    void* buff;
    int size;
}out_buff_t;

void wt_audio_encode_cp_init(void*, void*, void*);
void wt_audio_encode_cp_deinit(void);
void wt_audio_decode_cp_init(void*, void*, void*);
void wt_audio_decode_cp_deinit(void*);

int32_t wt_audio_codec_decode_over_cp(WT_CODEC_CP_PROCESSING_TYPE_E processor_type,
                    uint32_t dec_func,void* dec_handle,void* input_buff, int32_t input_bytes,void* output_buff, int32_t output_bytes, uint8_t flag);

int32_t wt_audio_codec_encode_over_cp(WT_CODEC_CP_PROCESSING_TYPE_E processor_type,uint32_t processor_func,
        void* enc_instance, void* input_buff, int32_t input_bytes, void* output_buff,int32_t output_bytes);


#endif /* __WALKIE_TALKIE_CODEC_OVER_CP_H__ */
