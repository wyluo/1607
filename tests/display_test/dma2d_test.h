/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef __DMA2D_TEST_H__
#define __DMA2D_TEST_H__

void dma2d_test_init(void);
void dma2d_test_exit(void);

int dma2d_test_fill_color(disp_buffer_t *buf,  disp_area_t *area, uint32_t color);

int dma2d_test_blit(disp_buffer_t *src_buf, disp_area_t *src_area,
                    disp_buffer_t *dst_buf, disp_area_t *dst_area);

int dma2d_test_blend(disp_buffer_t *src_buf, disp_area_t *src_area,
                    disp_buffer_t *dst_buf, disp_area_t *dst_area,
                    uint8_t blend, uint8_t opacity);

#endif
