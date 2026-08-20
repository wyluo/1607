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

#ifndef __SW_UTILS_H__
#define __SW_UTILS_H__

int disp_sw_fill_color(disp_buffer_t *dst, disp_area_t *area, uint32_t color);

int disp_sw_blit(disp_buffer_t *src, disp_area_t *src_area,
                    disp_buffer_t *dst, disp_area_t *dst_area);

int disp_sw_blend(disp_buffer_t *src, disp_area_t *src_area,
                    disp_buffer_t *dst, disp_area_t *dst_area,
                    uint8_t blend, uint8_t opa);

#endif
