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
 * @brief ULL Transport LC3 codec module - header.
 *
 * Provides LC3 encode/decode capability for the ULL BIS and CIS transport
 * modules.  Each transport stream creates a codec handle via
 * ull_codec_create(), feeds PCM or encoded data through ull_codec_encode() /
 * ull_codec_decode(), and releases the handle with ull_codec_delete().
 *
 ****************************************************************************/
#ifndef APP_ULL_CODEC_H_
#define APP_ULL_CODEC_H_

#include "app_ull_trans.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Codec role.
 */
typedef enum
{
    ULL_CODEC_ENCODER = 0,   ///< Encode PCM -> LC3
    ULL_CODEC_DECODER = 1,   ///< Decode LC3 -> PCM
} ull_codec_type_t;

/**
 * @brief Codec parameters shared by encoder and decoder.
 */
typedef struct
{
    uint8_t  bits_depth;        ///< Sample bit depth (16 or 24)
    uint8_t  channel;           ///< Number of channels (1 or 2)
    uint32_t sample_rate;       ///< Sample rate in Hz (e.g. 48000)
    uint32_t frame_duration_ms; ///< Frame duration in milliseconds (e.g. 7.5, 10). Note: stored as uint32_t, so 2.5ms cannot be represented exactly; use 7.5 or 10.
    uint32_t frame_size;        ///< LC3 encoded frame size in bytes
    bool     pcm_interlaced;    ///< true = interleaved PCM, false = planar
} ull_codec_param_t;

/**
 * @brief Create an LC3 encoder or decoder instance.
 *
 * Allocates the LC3 info structure from syspool, initialises the LC3
 * library, and returns an opaque handle.
 *
 * @param type  Codec role (encoder or decoder).
 * @param param Codec parameters (must not be NULL).
 * @return      Codec handle on success, NULL on failure.
 */
void *ull_codec_create(ull_codec_type_t type, const ull_codec_param_t *param);

/**
 * @brief Destroy a codec instance and release its resources.
 *
 * @param codec  Handle returned by ull_codec_create().
 * @return       true on success, false if codec was NULL.
 */
bool ull_codec_delete(void *codec);

/**
 * @brief Encode one frame of PCM data to LC3.
 *
 * @param codec      Encoder handle.
 * @param input      PCM input buffer.
 * @param input_len  PCM input length in bytes.
 * @param output     Encoded output buffer.
 * @param output_len [in/out] output buffer size / actual encoded length.
 * @return           0 on success, non-zero on error.
 */
int ull_codec_encode(void *codec, const uint8_t *input, uint32_t input_len,
                     uint8_t *output, uint32_t *output_len);

/**
 * @brief Decode one LC3 frame to PCM data.
 *
 * @param codec      Decoder handle.
 * @param input      Encoded input buffer (NULL or 0-length triggers PLC).
 * @param input_len  Encoded input length in bytes.
 * @param output     PCM output buffer.
 * @param output_len [in/out] output buffer size / actual PCM length.
 * @return           0 on success, non-zero on error.
 */
int ull_codec_decode(void *codec, const uint8_t *input, uint32_t input_len,
                     uint8_t *output, uint32_t *output_len);

#ifdef __cplusplus
}
#endif

#endif /* APP_ULL_CODEC_H_ */
