/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __JPEG_UTILS_H__
#define __JPEG_UTILS_H__

#ifdef __cplusplus
extern "C" {
#endif

enum JPEG_RESULT {
    JPEG_OK = 0,
    JPEG_FAILED,
    JPEG_TIMEOUT,
    JPEG_FILE_ERR,
    JPEG_HAL_ERR,
    JPEG_NOT_SUPPORT,
    JPEG_BUF_UNALIGNED,
};

enum JPEG_FORMAT {
    JPEG_YUV422 = 0,
    JPEG_YUV420,
    JPEG_YUV444,
};

enum PIX_FORMAT {
    PIX_YUV422_VYUY = 0,
    PIX_YUV422_YUYV,
    PIX_YUV422_UYVY,
    PIX_YUV422_YVYU,
};

struct jpeg_handle_t {
    uint16_t jpeg_width;          /* Orignal jpeg image width, output for decode. */
    uint16_t jpeg_height;         /* Orignal jpeg image height, output for decode. */
    enum JPEG_FORMAT jpeg_fmt;    /* Picture format, output for decode, input for encode. */

    uint16_t width;               /* Decoded image width, aligned to 16/8 pixels, output for decode, input for encode. */
    uint16_t height;              /* Decoded image height, aligned to 16/8 pixels, output for decode, input for encode. */
    enum PIX_FORMAT pix_fmt;      /* Pixel format, input for decode and encode. */

    uint8_t *pix_data;            /* Pixel data buffer, output for decode, input for encode. */
    uint32_t pix_size;            /* Pixel data size, output for decode, input for encode. */

    uint8_t *jpeg_data;           /* JPEG file data buffer, input for decode, output for encode;
                                     the buffer address must be aligned to 4 bytes. */
    uint32_t jpeg_size;           /* JPEG file data size, input for decode, output for encode. */

    uint8_t *ecs_buf;             /* ECS data buffer for decode & encode, the buffer address must
                                     be aligned to 4 bytes. */
    uint32_t ecs_bufsz;           /* ECS data buffer size, better equal to JPEG file data size */
};

/**
 * @brief jpegutils initialize;
 */
void jpeg_init(void);

/**
 * @brief jpegutils de-initialize;
 */
void jpeg_exit(void);

/**
 * @brief decode jpeg file to pixel data;
 *
 * @param handle decoding handle pointer;
 *
 * @return 0 for OK, other for failed;
 */
int jpeg_decode(struct jpeg_handle_t *handle);

/**
 * @brief encode pixel data to a jpeg file;
 *
 * @param handle encoding handle pointer;
 *
 * @return 0 for OK, other for failed;
 */
int jpeg_encode(struct jpeg_handle_t *handle);


#ifdef __cplusplus
}
#endif
#endif /* __JPEG_UTILS_H__ */
