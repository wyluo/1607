/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __RANGING_PROFILE_ASSEMBLER_H__
#define __RANGING_PROFILE_ASSEMBLER_H__

#include <stdbool.h>
#include <stdint.h>

#include "co_list.h"

#include "ras_types.h"

typedef struct {
    uint16_t ranging_counter; /** ranging counter that current procedure is based on */
    struct single_link_head_t head;
} rap_seg_list_t;

typedef enum {
    RAP_RAD_CHECK_RESULT_OK, /** pass */
    RAP_RAD_CHECK_RESULT_FAIL, /** fail that cannot be fixed */
    RAP_RAD_CHECK_RESULT_MISSING, /** fail that because of missing segment */
} rap_rad_check_result_t;

typedef struct {
    rap_rad_check_result_t result;

    const uint8_t *p_data;
    uint16_t len;

    const ras_sub_res_t **p_ras_sr_l;
    uint8_t num;
} rap_asm_ranging_data_t;

typedef struct {
    const ras_sub_res_t **p_ras_sr_l;
    uint8_t num;
} rap_rad_t;

bool rap_add_new_seg(rap_seg_list_t *p_seg_l, const uint8_t *p_data, uint16_t len);
bool rap_clear_segs(rap_seg_list_t *p_seg_l);
rap_asm_ranging_data_t rap_asm_create_ranging_data(rap_seg_list_t *p_seg_l);

#endif
