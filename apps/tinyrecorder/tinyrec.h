/*****************************************************************************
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
 *****************************************************************************/
#ifndef __TINYREC_H__
#define __TINYREC_H__

#include <stddef.h>
#include <stdint.h>
#include "tinyrec_errno.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Supported encoder types.
 */
enum TINYREC_ENCODE_E {
    TINYREC_ENCODE_NULL = 0,
    TINYREC_ENCODE_OPUS,
    TINYREC_ENCODE_NUM,
};

/**
 * @brief Supported input device types.
 */
enum TINYREC_DEVICE_ID_E {
    TINYREC_DEVICE_CODEC = 0,
    TINYREC_DEVICE_PCM,
    TINYREC_DEVICE_NUM,
};

/**
 * @brief Supported output file formats.
 */
enum TINYREC_FILE_FORMAT_E {
    TINYREC_FILE_FORMAT_RAW = 0,
    TINYREC_FILE_FORMAT_NUM,
};

/**
 * @brief Header written at the beginning of a raw tinyrec file.
 */
struct TINYREC_RAW_FILE_HEADER_T {
    uint32_t samprate;
    uint32_t bit_depth;
    uint32_t channels;
    uint32_t frame_ms;
    uint32_t frame_size;
};

/**
 * @brief Device configuration for a recorder instance.
 */
struct TINYREC_DEVICE_CFG_T {
    enum TINYREC_DEVICE_ID_E dev_id;
    uint32_t samprate;
    uint32_t bit_depth;
    uint32_t channels;
    uint32_t frame_ms;
};

/**
 * @brief Encoder configuration for a record session.
 */
struct TINYREC_ENCODE_CFG_T {
    enum TINYREC_ENCODE_E enc_id;
    int bitrate;
};

/**
 * @brief File output configuration for a record session.
 */
struct TINYREC_FILE_CFG_T {
    enum TINYREC_FILE_FORMAT_E fmt_id;
    char *filename;
};

/**
 * @brief Opaque recorder handle.
 */
typedef void * TINYREC_HANDLE_T;

/**
 * @brief Create a recorder instance.
 *
 * @return Recorder handle on success, or NULL on failure.
 */
TINYREC_HANDLE_T tinyrec_create(void);

/**
 * @brief Configure the input device for a recorder.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 * @param device_cfg Pointer to device configuration.
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_device(TINYREC_HANDLE_T handle, struct TINYREC_DEVICE_CFG_T *device_cfg);

/**
 * @brief Start a recording session.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 * @param file_cfg Pointer to output file configuration.
 * @param encode_cfg Pointer to encoder configuration.
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_record(TINYREC_HANDLE_T handle, struct TINYREC_FILE_CFG_T *file_cfg, struct TINYREC_ENCODE_CFG_T *encode_cfg);

/**
 * @brief Pause an active recording session.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_pause(TINYREC_HANDLE_T handle);

/**
 * @brief Resume a paused recording session.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_resume(TINYREC_HANDLE_T handle);

/**
 * @brief Stop recording and keep the output file.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_stop(TINYREC_HANDLE_T handle);

/**
 * @brief Abort recording and discard the output file.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_quit(TINYREC_HANDLE_T handle);

/**
 * @brief Destroy a recorder instance and release all related resources.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_destroy(TINYREC_HANDLE_T handle);

/**
 * @brief Push external PCM data into a recorder configured with TINYREC_DEVICE_PCM.
 *
 * @param handle Recorder handle returned by tinyrec_create().
 * @param data Pointer to PCM data buffer.
 * @param size Size of the PCM data in bytes.
 *
 * @return TINYREC_OK on success, otherwise a negative error code.
 */
int tinyrec_pcm_push_data(TINYREC_HANDLE_T handle, uint8_t *data, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_H__ */