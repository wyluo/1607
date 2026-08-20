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

#ifndef __CAPSENSOR_FAC_CAL_H__
#define __CAPSENSOR_FAC_CAL_H__
#include <stdint.h>
#include <stdbool.h>
#include "capsensor_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(CAPSENSOR_WEAR)
struct capsensor_wear_cal_data {
    float   wear_offset0;
    float   wear_offset1;
    float   wear_noise0;
    float   wear_noise1;
    float   wear_diff0;
    float   wear_diff1;
    float   wear_snr0;
    float   wear_snr1;
    uint8_t wear_snr_result;
    uint8_t wear_diff_result;
};

struct capsensor_wear_cal_range {
    float wear_offset_up;
    float wear_offset_down;
    float wear_diff0_up;
    float wear_diff0_down;
    float wear_diff1_up;
    float wear_diff1_down;
    float wear_snr0_down;
    float wear_snr1_down;
};

void capsensor_set_wear_cal_range(struct capsensor_wear_cal_range *range);

void capsensor_get_wear_cal_data(struct capsensor_wear_cal_data *data);
#endif

#if defined(CAPSENSOR_TOUCH)
struct capsensor_touch_cal_data {
#ifdef CAPSENSOR_SLIDE
    float   touch_diff0;
    float   touch_diff1;
    float   touch_diff2;
    float   touch_noise0;
    float   touch_noise1;
    float   touch_noise2;
    float   touch_snr0;
    float   touch_snr1;
    float   touch_snr2;
#else
    float   touch_diff0;
    float   touch_noise0;
    float   touch_snr0;
#endif
    uint8_t touch_snr_result;
    uint8_t touch_diff_result;
};

struct capsensor_touch_cal_range {
#ifdef CAPSENSOR_SLIDE
    float touch_diff0_up;
    float touch_diff0_down;
    float touch_diff1_up;
    float touch_diff1_down;
    float touch_diff2_up;
    float touch_diff2_down;
    float touch_snr0_down;
    float touch_snr1_down;
    float touch_snr2_down;
#else
    float touch_diff0_up;
    float touch_diff0_down;
    float touch_snr0_down;
#endif
};

void capsensor_set_touch_cal_range(struct capsensor_touch_cal_range *range);

void capsensor_get_touch_cal_data(struct capsensor_touch_cal_data *data);
#endif

void capsensor_factory_calculate_flag_set(bool enable_offset_cal, bool enable_diff_cal);

void capsensor_factory_calculate(struct capsensor_sample_data *data, int len);

#ifdef __cplusplus
}
#endif

#endif /* __CAPSENSOR_FAC_CAL_H__ */
