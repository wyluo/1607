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
 ****************************************************************************/
#ifndef _JPEG_API_H_
#define _JPEG_API_H_
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef struct {
    void *(*malloc) (const uint32_t size);
    void (*free) (void *ptr);
    void (*trace)(void *log_data);
} jpeg_ext_api_t;

typedef struct {
    int image_width;
    int image_height;
    int num_components;
    int pic_size;
} pic_info_t;

/* ============================ decoder ============================ */

/* return handle, NULL on failure */
void* jpeg_decoder_open(jpeg_ext_api_t ext_api);

/* stateless size probe: scans SOF markers, no handle needed.
 * all-zero info on failure. */
pic_info_t jpeg_get_pic_info(const uint8_t* jpeg_data, int jpeg_size);

/* return error code, 0:ok
 * NOTE: jpeg_data MUST point to writable RAM (the HiFi libjpeg rewrites
 * the bitstream in place to strip byte-stuffing), and the caller must
 * restore its contents before re-using the same buffer for another decode.
 * out_yuv receives 8-bit I420 in 16-aligned (aw x ah) layout:
 *   Y[aw*ah] + U[(aw/2)*(ah/2)] + V[(aw/2)*(ah/2)]
 * caller must allocate aw*ah*3/2 bytes, aw/ah being w/h rounded up to 16. */
int jpeg_decompress(void* handle, uint8_t *jpeg_data, int jpeg_size,
                          uint8_t *out_yuv, int *out_width, int *out_height);

void jpeg_decoder_close(void* handle);

/* ============================ encoder ============================ */

/* return handle, NULL on failure */
void* jpeg_encoder_open(jpeg_ext_api_t ext_api);

/* return error code, 0:ok
 * Compress one 8-bit I420 frame into a JPEG stream.
 *   in_yuv     : I420 planes, 16-aligned (aw x ah) layout, same as decoder
 *                output: Y[aw*ah] + U[(aw/2)*(ah/2)] + V[(aw/2)*(ah/2)]
 *                MUST be writable RAM (the encoder pre-processes it).
 *   w, h       : real image size (non-aligned). aw=(w+15)&~15, ah=(h+15)&~15
 *                are derived internally.
 *   quality    : 1..100 (50=default, higher=better)
 *   out_jpeg   : output stream buffer (writable RAM)
 *   out_size   : receives the compressed byte count
 * at least aw*ah*3/2 bytes*/
int jpeg_compress(void* handle, uint8_t *in_yuv,
                        int w, int h, int quality,
                        uint8_t *out_jpeg, int *out_size);

void jpeg_encoder_close(void* handle);

#ifdef __cplusplus
}
#endif
#endif /* _JPEG_API_H_ */
