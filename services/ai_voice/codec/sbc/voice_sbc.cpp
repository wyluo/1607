/***************************************************************************
 *
 * Copyright 2024-2029 BES.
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
#include "voice_sbc.h"
#include "hal_trace.h"
#include "adapter_service.h"
#include "sbc_api.h"
#include "sbc_error_code.h"

#define SBC_DECODE_FRAME_SIZE    (56)

static sbc_encoder_t voice_sbc_encoder;
static sbc_decoder_t voice_sbc_decoder;
static uint32_t voice_sbc_frame_len = 0;
//static float voice_sbc_eq_band_gain[8] = {1, 1, 1, 1, 1, 1, 1, 1};

static sbc_stream_info_t voice_sbc_config = {
    VOICE_SBC_BIT_POOL,
    VOICE_SBC_SAMPLE_RATE,
    VOICE_SBC_CHANNEL_MODE,
    VOICE_SBC_ALLOC_METHOD,
    VOICE_SBC_NUM_BLOCKS,
    VOICE_SBC_NUM_SUB_BANDS,
    VOICE_SBC_CHANNEL_COUNT,
    VOICE_SBC_MSBC_FLAG,
    VOICE_SBC_SIZE_PER_SAMPLE,
};

static int voice_sbc_init_encoder(void)
{
    sbc_encoder_open(&voice_sbc_encoder, voice_sbc_config);

    voice_sbc_frame_len = sbc_get_frame_len(voice_sbc_config);

    TRACE(1,"frame len is %d", voice_sbc_frame_len);
    return 0;
}

static int POSSIBLY_UNUSED voice_sbc_init_decoder(void)
{
    sbc_decoder_open(&voice_sbc_decoder);
    return 0;
}

uint32_t voice_sbc_get_frame_len(void)
{
    return voice_sbc_frame_len;
}

uint32_t voice_sbc_encode(uint8_t *input, uint32_t inputBytes, uint32_t* purchasedBytes,
                          uint8_t *output, uint32_t outputBytes, uint8_t isReset)
{
    uint32_t encodedLen = 0;
    uint32_t usedPcmLen = 0;
    pcm_frame_t pcmData;
    pcmData.pcm_data = (int16_t *)input;
    pcmData.buffer_size = inputBytes;
    pcmData.valid_size = inputBytes;

    sbc_frame_t sbcData;
    sbcData.sbc_data = output;
    sbcData.buffer_size = outputBytes;
    sbcData.valid_size = 0;

    if (isReset)
    {
        voice_sbc_init_encoder();
    }

    while (pcmData.valid_size)
    {
        if (SBC_OK == sbc_encoder_process_frame(&voice_sbc_encoder, &pcmData, &sbcData))
        {
            usedPcmLen += pcmData.buffer_size-pcmData.valid_size;

            pcmData.pcm_data = (int16_t *)(input + usedPcmLen);
            pcmData.buffer_size = pcmData.valid_size;

            sbcData.sbc_data += sbcData.valid_size;
            sbcData.buffer_size -= sbcData.valid_size;
            encodedLen += sbcData.valid_size;
        }
        else
        {
            break;
        }
    }
    *purchasedBytes = usedPcmLen;
    return encodedLen;
}

uint32_t voice_sbc_decode(uint8_t* pcm_buffer, CQueue* encodedDataQueue, uint32_t expectedOutputSize, uint8_t isReset)
{
    if (isReset)
    {
        voice_sbc_init_decoder();
    }
    int r = 0;
    unsigned char *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    uint32_t sbcDataBytesToDecode;
    unsigned int pcm_offset = 0;
    int8_t ret;
    pcm_frame_t pcmDecData;
    sbc_frame_t sbcData;
    uint8_t sbcBuff[SBC_DECODE_FRAME_SIZE] = {0};

get_again:
    pcmDecData.pcm_data = (int16_t *)(pcm_buffer+pcm_offset);
    pcmDecData.buffer_size = 0;

    if (LengthOfCQueue(encodedDataQueue) > SBC_DECODE_FRAME_SIZE)
    {
        sbcDataBytesToDecode = SBC_DECODE_FRAME_SIZE;
    }
    else
    {
        sbcDataBytesToDecode = LengthOfCQueue(encodedDataQueue);
    }

    len1 = len2 = 0;
    r = PeekCQueue(encodedDataQueue, sbcDataBytesToDecode, &e1, &len1, &e2, &len2);
    if ((r == CQ_ERR) || (0 == len1)) {
        goto exit;
    }

    if (len2 != 0) {
        sbcData.sbc_data = sbcBuff;
        sbcData.buffer_size = sbcDataBytesToDecode;
        memcpy(sbcData.sbc_data, e1, len1);
        memcpy(sbcData.sbc_data+len1, e2, len2);
    }

    ret = sbc_decoder_process_frame(&voice_sbc_decoder, &sbcData, &pcmDecData);

    DeCQueue(encodedDataQueue, 0, sbcData.valid_size);

    pcm_offset += pcmDecData.valid_size;

    if (expectedOutputSize == pcm_offset)
    {
        goto exit;
    }

    if (ret == SBC_CONTINUE)  {
        goto get_again;
    }

exit:
    TRACE(1,"Get pcm data size %d", pcm_offset);
    return pcm_offset;
}

int voice_sbc_init(sbc_stream_info_t* pConfig)
{
    voice_sbc_config = *pConfig;
    return 0;
}
