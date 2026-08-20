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

#include <math.h>
#include <string.h>

#include "blend_utils.h"

int blend_bytes_per_pixel(blend_color_format_t format)
{
    switch (format) {
        case BLEND_COLOR_RGBA8888:
        case BLEND_COLOR_BGRA8888:
        case BLEND_COLOR_ARGB8888:
        case BLEND_COLOR_ABGR8888:
        case BLEND_COLOR_RGBX8888:
        case BLEND_COLOR_BGRX8888:
        case BLEND_COLOR_XRGB8888:
        case BLEND_COLOR_XBGR8888:
            return 4;
        case BLEND_COLOR_RGB888:
        case BLEND_COLOR_BGR888:
            return 3;
        case BLEND_COLOR_RGB565:
        case BLEND_COLOR_BGR565:
            return 2;
        default:
            break;
    }
    return 0;
}

void blend_transform_init(blend_transform_t *t)
{
    if (!t)
        return;

    memset(t, 0, sizeof(blend_transform_t));

    t->scale_x = 1.0f;
    t->scale_y = 1.0f;

    t->sin_r = sinf(0);
    t->cos_r = cosf(0);

    t->m[0][0] = 1.0f;
    t->m[1][1] = 1.0f;
    t->m[2][2] = 1.0f;
}

void blend_transform_translate(blend_transform_t *t, int x, int y)
{
    if (!t)
        return;

    t->target_x = x;
    t->target_y = y;

    t->m[0][2] = x;
    t->m[1][2] = y;
}

void blend_transform_scale(blend_transform_t *t, float scale_x, float scale_y)
{
    if (!t)
        return;

    t->scale_x = scale_x;
    t->scale_y = scale_y;

    t->m[0][0] = t->cos_r * scale_x;
    t->m[0][1] = -t->sin_r * scale_x;
    t->m[1][0] = t->sin_r * scale_y;
    t->m[1][1] = t->cos_r * scale_y;
}

void blend_transform_rotate(blend_transform_t *t, int rotate)
{
    if (!t)
        return;

    rotate = (360 + (rotate % 360)) % 360;

    t->rotate = rotate;
    t->sin_r = sinf(DEG2RAD(rotate));
    t->cos_r = cosf(DEG2RAD(rotate));

    t->m[0][0] = t->cos_r * t->scale_x;
    t->m[0][1] = -t->sin_r * t->scale_x;
    t->m[1][0] = t->sin_r * t->scale_y;
    t->m[1][1] = t->cos_r * t->scale_y;
}

