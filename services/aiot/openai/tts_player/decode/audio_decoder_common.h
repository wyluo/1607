/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __AUDIO_DECODER_COMMON_H__
#define __AUDIO_DECODER_COMMON_H__

#include <stdint.h>

enum
{
    AUDIO_DECODER_ERROR = -1,
    AUDIO_DECODER_SUCC = 0,
    AUDIO_DECODER_NEED_MORE_DATA = 1,
};

typedef struct
{
    uint32_t used_input_length;
    uint8_t *packet_buffer;
    uint32_t packet_length;
} audio_decoder_rst_t;

typedef void audio_decoder_handle_t;

typedef audio_decoder_handle_t *(*audio_decoder_open_t)(void *user_data);
typedef int (*audio_decoder_close_t)(audio_decoder_handle_t *handle);
typedef int (*audio_decoder_process_t)(audio_decoder_handle_t *handle, uint8_t *input_buffer, uint32_t input_len, audio_decoder_rst_t *rst);
typedef int (*audio_decoder_free_packet_t)(uint8_t *packet);

typedef struct
{
    audio_decoder_open_t open;
    audio_decoder_close_t close;
    audio_decoder_process_t process;
    audio_decoder_free_packet_t free_packet;
} audio_decoder_op_t;

#endif