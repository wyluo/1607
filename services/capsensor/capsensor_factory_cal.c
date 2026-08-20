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

#ifdef CAPSENSOR_FAC_CALCULATE
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "string.h"
#include "hal_trace.h"
#include "capsensor_factory_cal.h"
#include "tgt_hardware_capsensor.h"
#include <stdlib.h>
#include <math.h>

#define FACTORY_TEST_CYCLE                  10
#define EPSILON                             0.0001f
static int cal_count = 0;
static bool cal_offset_flag = false;
static bool cal_diff_flag = false;
static float cal_data_sum[CAP_CHNUM] = {0};
static float cal_data_offset_avg[CAP_CHNUM] = {0};
static float cal_data_diff_avg[CAP_CHNUM] = {0};
static float cal_data_max[CAP_CHNUM] = {0};
static float cal_data_min[CAP_CHNUM] = {0};
#if defined(CAPSENSOR_WEAR)
static struct capsensor_wear_cal_data wear_cal_data;
static struct capsensor_wear_cal_range wear_cal_range;
#endif
#if defined(CAPSENSOR_TOUCH)
static struct capsensor_touch_cal_data touch_cal_data;
static struct capsensor_touch_cal_range touch_cal_range;
#endif

static void capsensor_factory_calculate_reset(void)
{
    cal_count = 0;
    memset(cal_data_sum, 0, sizeof(cal_data_sum));
    memset(cal_data_offset_avg, 0, sizeof(cal_data_offset_avg));
    memset(cal_data_diff_avg, 0, sizeof(cal_data_diff_avg));
    memset(cal_data_max, 0, sizeof(cal_data_max));
    memset(cal_data_min, 0, sizeof(cal_data_min));
}

static void capsensor_calculate_ch_adc_sum(struct capsensor_sample_data *data, int ch_num, float *ch_data_sum, int len)
{
    if (data == NULL || ch_data_sum == NULL || ch_num <= 0 || len <= 0) {
        ASSERT(false, "[%s] invalid param", __func__);
    }

    if (len % ch_num) {
        ASSERT(false, "%s len(%d) not divisible by ch_num(%d)", __func__, len, ch_num);
    }

    int repnum = len / ch_num;

    for (int i = 0; i < ch_num; i++) {
        ch_data_sum[i] = 0;

        for (int j = 0; j < repnum; j++) {
            ch_data_sum[i] = ch_data_sum[i] + data[i * repnum + j].sdm;
        }
    }

    return;
}

static void capsensor_cal_offset(struct capsensor_sample_data *data, int len)
{
    float cap_per_chan_data_sum[CAP_CHNUM] = {0};
    capsensor_calculate_ch_adc_sum(data, CAP_CHNUM, cap_per_chan_data_sum, len);
    for (int i = 0; i < CAP_CHNUM; i++) {
        cal_data_sum[i] += cap_per_chan_data_sum[i];
        TRACE(0, "capsensor_cal_offset cap_per_chan_data_sum[%d] = %d.%03d", i, (int)cap_per_chan_data_sum[i], abs((int)(cap_per_chan_data_sum[i] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset cal_data_sum[%d] = %d.%03d", i, (int)cal_data_sum[i],  abs((int)(cal_data_sum[i] * 1000)) % 1000);

        if (cal_count == 0) {
            cal_data_min[i] = cap_per_chan_data_sum[i];
            TRACE(0, "capsensor_cal_offset cal_data_min[%d] = %d.%03d", i, (int)cal_data_min[i], abs((int)(cal_data_min[i] * 1000)) % 1000);
        }

        if (cap_per_chan_data_sum[i] > cal_data_max[i]) {
            cal_data_max[i] = cap_per_chan_data_sum[i];
            TRACE(0, "capsensor_cal_offset cal_data_max[%d] = %d.%03d", i, (int)cal_data_max[i], abs((int)(cal_data_max[i] * 1000)) % 1000);
        }

        if (cap_per_chan_data_sum[i] < cal_data_min[i]) {
            cal_data_min[i] = cap_per_chan_data_sum[i];
            TRACE(0, "capsensor_cal_offset cal_data_min[%d] = %d.%03d", i, (int)cal_data_min[i], abs((int)(cal_data_min[i] * 1000)) % 1000);
        }
    }

    if (cal_count >= (FACTORY_TEST_CYCLE - 1)) {
        cal_offset_flag = false;

        for (int i = 0; i < CAP_CHNUM; i++) {
            cal_data_offset_avg[i] = cal_data_sum[i] / FACTORY_TEST_CYCLE;
            TRACE(0, "capsensor_cal_offset cal_data_offset_avg[%d] = %d.%03d", i, (int)cal_data_offset_avg[i], abs((int)(cal_data_offset_avg[i] * 1000)) % 1000);
            cal_data_sum[i] = 0;
        }

#if defined(CAPSENSOR_WEAR)
        wear_cal_data.wear_offset0 = cal_data_offset_avg[cap_wear_config.wear_detect_channel_0] - cal_data_offset_avg[cap_wear_config.wear_reference_channel_0];
        wear_cal_data.wear_offset1 = cal_data_offset_avg[cap_wear_config.wear_detect_channel_1] - cal_data_offset_avg[cap_wear_config.wear_reference_channel_1];
        TRACE(0, "capsensor_cal_offset wear_offset0 = %d.%03d", (int)wear_cal_data.wear_offset0, abs((int)(wear_cal_data.wear_offset0 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset wear_offset1 = %d.%03d", (int)wear_cal_data.wear_offset1, abs((int)(wear_cal_data.wear_offset1 * 1000)) % 1000);
        wear_cal_data.wear_noise0  = cal_data_max[cap_wear_config.wear_detect_channel_0] - cal_data_min[cap_wear_config.wear_detect_channel_0];
        wear_cal_data.wear_noise1  = cal_data_max[cap_wear_config.wear_detect_channel_1] - cal_data_min[cap_wear_config.wear_detect_channel_1];
        TRACE(0, "capsensor_cal_offset wear_max0 = %d.%03d", (int)cal_data_max[cap_wear_config.wear_detect_channel_0], abs((int)(cal_data_max[cap_wear_config.wear_detect_channel_0] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset wear_max1 = %d.%03d", (int)cal_data_max[cap_wear_config.wear_detect_channel_1], abs((int)(cal_data_max[cap_wear_config.wear_detect_channel_1] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset wear_min0 = %d.%03d", (int)cal_data_min[cap_wear_config.wear_detect_channel_0], abs((int)(cal_data_min[cap_wear_config.wear_detect_channel_0] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset wear_min1 = %d.%03d", (int)cal_data_min[cap_wear_config.wear_detect_channel_1], abs((int)(cal_data_min[cap_wear_config.wear_detect_channel_1] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset wear_noise0 = %d.%03d", (int)wear_cal_data.wear_noise0, abs((int)(wear_cal_data.wear_noise0 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset wear_noise1 = %d.%03d", (int)wear_cal_data.wear_noise1, abs((int)(wear_cal_data.wear_noise1 * 1000)) % 1000);
#endif

#if defined(CAPSENSOR_TOUCH)
#ifdef CAPSENSOR_SLIDE
        touch_cal_data.touch_noise0 = cal_data_max[cap_touch_config.slide_channel_0] - cal_data_min[cap_touch_config.slide_channel_0];
        touch_cal_data.touch_noise1 = cal_data_max[cap_touch_config.slide_channel_1] - cal_data_min[cap_touch_config.slide_channel_1];
        touch_cal_data.touch_noise2 = cal_data_max[cap_touch_config.slide_channel_2] - cal_data_min[cap_touch_config.slide_channel_2];
        TRACE(0, "capsensor_cal_offset touch_max0 = %d.%03d", (int)cal_data_max[cap_touch_config.slide_channel_0], abs((int)(cal_data_max[cap_touch_config.slide_channel_0] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_max1 = %d.%03d", (int)cal_data_max[cap_touch_config.slide_channel_1], abs((int)(cal_data_max[cap_touch_config.slide_channel_1] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_max2 = %d.%03d", (int)cal_data_max[cap_touch_config.slide_channel_2], abs((int)(cal_data_max[cap_touch_config.slide_channel_2] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_min0 = %d.%03d", (int)cal_data_min[cap_touch_config.slide_channel_0], abs((int)(cal_data_min[cap_touch_config.slide_channel_0] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_min1 = %d.%03d", (int)cal_data_min[cap_touch_config.slide_channel_1], abs((int)(cal_data_min[cap_touch_config.slide_channel_1] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_min2 = %d.%03d", (int)cal_data_min[cap_touch_config.slide_channel_2], abs((int)(cal_data_min[cap_touch_config.slide_channel_2] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_noise0 = %d.%03d", (int)touch_cal_data.touch_noise0, abs((int)(touch_cal_data.touch_noise0 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_noise1 = %d.%03d", (int)touch_cal_data.touch_noise1, abs((int)(touch_cal_data.touch_noise1 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_noise2 = %d.%03d", (int)touch_cal_data.touch_noise2, abs((int)(touch_cal_data.touch_noise2 * 1000)) % 1000);
#else
        touch_cal_data.touch_noise0 = cal_data_max[cap_touch_config.slide_channel_0] - cal_data_min[cap_touch_config.slide_channel_0];
        TRACE(0, "capsensor_cal_offset touch_max0 = %d.%03d", (int)cal_data_max[cap_touch_config.slide_channel_0], abs((int)(cal_data_max[cap_touch_config.slide_channel_0] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_min0 = %d.%03d", (int)cal_data_min[cap_touch_config.slide_channel_0], abs((int)(cal_data_min[cap_touch_config.slide_channel_0] * 1000)) % 1000);
        TRACE(0, "capsensor_cal_offset touch_noise0 = %d.%03d", (int)touch_cal_data.touch_noise0, abs((int)(touch_cal_data.touch_noise0 * 1000)) % 1000);
#endif
#endif
    }
}

static void capsensor_cal_diff(struct capsensor_sample_data *data, int len)
{
    float cap_per_chan_data_sum[CAP_CHNUM] = {0};
    capsensor_calculate_ch_adc_sum(data, CAP_CHNUM, cap_per_chan_data_sum, len);
    for (int i = 0; i < CAP_CHNUM; i++) {
        cal_data_sum[i] += cap_per_chan_data_sum[i];
        TRACE(0, "capsensor_cal_diff cap_per_chan_data_sum[%d] = %d.%03d", i, (int)cap_per_chan_data_sum[i], abs((int)(cap_per_chan_data_sum[i] * 1000)) % 1000);
    }

    if (cal_count >= (FACTORY_TEST_CYCLE - 1)) {
        cal_diff_flag = false;

        for (int i = 0; i < CAP_CHNUM; i++) {
            cal_data_diff_avg[i] = cal_data_sum[i] / FACTORY_TEST_CYCLE;
            TRACE(0, "capsensor_cal_diff cal_data_diff_avg[%d] = %d.%03d", i, (int)cal_data_diff_avg[i], abs((int)(cal_data_diff_avg[i] * 1000)) % 1000);
        }

#if defined(CAPSENSOR_WEAR)
        wear_cal_data.wear_snr_result = 1;
        wear_cal_data.wear_diff_result = 1;

        wear_cal_data.wear_diff0 = cal_data_diff_avg[cap_wear_config.wear_detect_channel_0]
                                   - cal_data_diff_avg[cap_wear_config.wear_reference_channel_0]
                                   - wear_cal_data.wear_offset0;
        wear_cal_data.wear_diff1 = cal_data_diff_avg[cap_wear_config.wear_detect_channel_1]
                                   - cal_data_diff_avg[cap_wear_config.wear_reference_channel_1]
                                   - wear_cal_data.wear_offset1;
        TRACE(0, "capsensor_cal_diff wear_diff0 = %d.%03d", (int)wear_cal_data.wear_diff0, abs((int)(wear_cal_data.wear_diff0 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_diff wear_diff1 = %d.%03d", (int)wear_cal_data.wear_diff1, abs((int)(wear_cal_data.wear_diff1 * 1000)) % 1000);

        if ((fabsf(wear_cal_data.wear_noise0) < EPSILON) || (fabsf(wear_cal_data.wear_noise1) < EPSILON)) {
            TRACE(0, "capsensor_cal_diff wear noise = 0, return");
            wear_cal_data.wear_snr_result = 0;
            goto cleanup;
        }

        wear_cal_data.wear_snr0 = wear_cal_data.wear_diff0 / wear_cal_data.wear_noise0;
        wear_cal_data.wear_snr1 = wear_cal_data.wear_diff1 / wear_cal_data.wear_noise1;
        TRACE(0, "capsensor_cal_diff wear_snr0 = %d.%03d", (int)wear_cal_data.wear_snr0, abs((int)(wear_cal_data.wear_snr0 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_diff wear_snr1 = %d.%03d", (int)wear_cal_data.wear_snr1, abs((int)(wear_cal_data.wear_snr1 * 1000)) % 1000);

        if (wear_cal_data.wear_snr0 < wear_cal_range.wear_snr0_down || wear_cal_data.wear_snr1 < wear_cal_range.wear_snr1_down) {
            wear_cal_data.wear_snr_result = 0;
            TRACE(0, "capsensor_cal_diff wear_snr_result = %d", wear_cal_data.wear_snr_result);
        }

        if (wear_cal_data.wear_diff0 > wear_cal_range.wear_diff0_up || wear_cal_data.wear_diff0 < wear_cal_range.wear_diff0_down) {
            wear_cal_data.wear_diff_result = 0;
            TRACE(0, "capsensor_cal_diff wear_diff0_result = %d", wear_cal_data.wear_diff_result);
        }

        if (wear_cal_data.wear_diff1 > wear_cal_range.wear_diff1_up || wear_cal_data.wear_diff1 < wear_cal_range.wear_diff1_down) {
            wear_cal_data.wear_diff_result = 0;
            TRACE(0, "capsensor_cal_diff wear_diff1_result = %d", wear_cal_data.wear_diff_result);
        }
#endif

#if defined(CAPSENSOR_TOUCH)
        touch_cal_data.touch_snr_result = 1;
        touch_cal_data.touch_diff_result = 1;
#ifdef CAPSENSOR_SLIDE
        touch_cal_data.touch_diff0 = cal_data_diff_avg[cap_touch_config.slide_channel_0] - cal_data_offset_avg[cap_touch_config.slide_channel_0];
        touch_cal_data.touch_diff1 = cal_data_diff_avg[cap_touch_config.slide_channel_1] - cal_data_offset_avg[cap_touch_config.slide_channel_1];
        touch_cal_data.touch_diff2 = cal_data_diff_avg[cap_touch_config.slide_channel_2] - cal_data_offset_avg[cap_touch_config.slide_channel_2];
        TRACE(0, "capsensor_cal_diff touch_diff0 = %d.%03d", (int)touch_cal_data.touch_diff0, abs((int)(touch_cal_data.touch_diff0 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_diff touch_diff1 = %d.%03d", (int)touch_cal_data.touch_diff1, abs((int)(touch_cal_data.touch_diff1 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_diff touch_diff2 = %d.%03d", (int)touch_cal_data.touch_diff2, abs((int)(touch_cal_data.touch_diff2 * 1000)) % 1000);

        if ((fabsf(touch_cal_data.touch_noise0) < EPSILON) || (fabsf(touch_cal_data.touch_noise1) < EPSILON) || (fabsf(touch_cal_data.touch_noise2) < EPSILON)) {
            TRACE(0, "capsensor_cal_diff touch noise = 0, return");
            touch_cal_data.touch_snr_result = 0;
            goto cleanup;
        }

        touch_cal_data.touch_snr0 = touch_cal_data.touch_diff0 / touch_cal_data.touch_noise0;
        touch_cal_data.touch_snr1 = touch_cal_data.touch_diff1 / touch_cal_data.touch_noise1;
        touch_cal_data.touch_snr2 = touch_cal_data.touch_diff2 / touch_cal_data.touch_noise2;
        TRACE(0, "capsensor_cal_diff touch_snr0 = %d.%03d", (int)touch_cal_data.touch_snr0, abs((int)(touch_cal_data.touch_snr0 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_diff touch_snr1 = %d.%03d", (int)touch_cal_data.touch_snr1, abs((int)(touch_cal_data.touch_snr1 * 1000)) % 1000);
        TRACE(0, "capsensor_cal_diff touch_snr2 = %d.%03d", (int)touch_cal_data.touch_snr2, abs((int)(touch_cal_data.touch_snr2 * 1000)) % 1000);

        if (touch_cal_data.touch_snr0 < touch_cal_range.touch_snr0_down
            || touch_cal_data.touch_snr1 < touch_cal_range.touch_snr1_down
            || touch_cal_data.touch_snr2 < touch_cal_range.touch_snr2_down) {
            touch_cal_data.touch_snr_result = 0;
            TRACE(0, "capsensor_cal_diff touch_snr_result = %d", touch_cal_data.touch_snr_result);
        }

        if (touch_cal_data.touch_diff0 > touch_cal_range.touch_diff0_up || touch_cal_data.touch_diff0 < touch_cal_range.touch_diff0_down) {
            touch_cal_data.touch_diff_result = 0;
            TRACE(0, "capsensor_cal_diff touch_diff0_result = %d", touch_cal_data.touch_diff_result);
        }

        if (touch_cal_data.touch_diff1 > touch_cal_range.touch_diff1_up || touch_cal_data.touch_diff1 < touch_cal_range.touch_diff1_down) {
            touch_cal_data.touch_diff_result = 0;
            TRACE(0, "capsensor_cal_diff touch_diff1_result = %d", touch_cal_data.touch_diff_result);
        }

        if (touch_cal_data.touch_diff2 > touch_cal_range.touch_diff2_up || touch_cal_data.touch_diff2 < touch_cal_range.touch_diff2_down) {
            touch_cal_data.touch_diff_result = 0;
            TRACE(0, "capsensor_cal_diff touch_diff2_result = %d", touch_cal_data.touch_diff_result);
        }
#else
        touch_cal_data.touch_diff0 = cal_data_diff_avg[cap_touch_config.slide_channel_0] - cal_data_offset_avg[cap_touch_config.slide_channel_0];
        TRACE(0, "capsensor_cal_diff touch_diff0 = %d.%03d", (int)touch_cal_data.touch_diff0, abs((int)(touch_cal_data.touch_diff0 * 1000)) % 1000);

        if ((fabsf(touch_cal_data.touch_noise0) < EPSILON)) {
            TRACE(0, "capsensor_cal_diff touch noise = 0, return");
            touch_cal_data.touch_snr_result = 0;
            goto cleanup;
        }

        touch_cal_data.touch_snr0 = touch_cal_data.touch_diff0 / touch_cal_data.touch_noise0;
        TRACE(0, "capsensor_cal_diff touch_snr0 = %d.%03d", (int)touch_cal_data.touch_snr0, abs((int)(touch_cal_data.touch_snr0 * 1000)) % 1000);

        if (touch_cal_data.touch_snr0 < touch_cal_range.touch_snr0_down) {
            touch_cal_data.touch_snr_result = 0;
            TRACE(0, "capsensor_cal_diff touch_snr0_result = %d", touch_cal_data.touch_snr_result);
        }

        if (touch_cal_data.touch_diff0 > touch_cal_range.touch_diff0_up || touch_cal_data.touch_diff0 < touch_cal_range.touch_diff0_down) {
            touch_cal_data.touch_diff_result = 0;
            TRACE(0, "capsensor_cal_diff touch_diff0_result = %d", touch_cal_data.touch_diff_result);
        }
#endif
#endif

        capsensor_factory_calculate_reset();
    }
    return;

#if (defined(CAPSENSOR_TOUCH) || defined(CAPSENSOR_WEAR))
cleanup:
    capsensor_factory_calculate_reset();
    return;
#endif
}

#if defined(CAPSENSOR_WEAR)
void capsensor_set_wear_cal_range(struct capsensor_wear_cal_range *range)
{
    wear_cal_range = *range;
}

void capsensor_get_wear_cal_data(struct capsensor_wear_cal_data *data)
{
    data->wear_offset0  = wear_cal_data.wear_offset0;
    data->wear_offset1  = wear_cal_data.wear_offset1;
    data->wear_noise0 = wear_cal_data.wear_noise0;
    data->wear_noise1 = wear_cal_data.wear_noise1;
    data->wear_diff0 = wear_cal_data.wear_diff0;
    data->wear_diff1 = wear_cal_data.wear_diff1;
    data->wear_snr0 = wear_cal_data.wear_snr0;
    data->wear_snr1 = wear_cal_data.wear_snr1;
    data->wear_snr_result = wear_cal_data.wear_snr_result;
    data->wear_diff_result  = wear_cal_data.wear_diff_result;
}
#endif

#if defined(CAPSENSOR_TOUCH)
void capsensor_set_touch_cal_range(struct capsensor_touch_cal_range *range)
{
    touch_cal_range = *range;
}

/* Obtain touch_diff, touch_noise, and touch_snr to determine whether the device is a good unit. */
void capsensor_get_touch_cal_data(struct capsensor_touch_cal_data *data)
{
#ifdef CAPSENSOR_SLIDE
    data->touch_diff0 = touch_cal_data.touch_diff0;
    data->touch_diff1 = touch_cal_data.touch_diff1;
    data->touch_diff2 = touch_cal_data.touch_diff2;
    data->touch_noise0 = touch_cal_data.touch_noise0;
    data->touch_noise1 = touch_cal_data.touch_noise1;
    data->touch_noise2 = touch_cal_data.touch_noise2;
    data->touch_snr0 = touch_cal_data.touch_snr0;
    data->touch_snr1 = touch_cal_data.touch_snr1;
    data->touch_snr2 = touch_cal_data.touch_snr2;
#else
    data->touch_diff0 = touch_cal_data.touch_diff0;
    data->touch_noise0 = touch_cal_data.touch_noise0;
    data->touch_snr0 = touch_cal_data.touch_snr0;
#endif
    data->touch_snr_result = touch_cal_data.touch_snr_result;
    data->touch_diff_result = touch_cal_data.touch_diff_result;
}
#endif

void capsensor_factory_calculate_flag_set(bool enable_offset_cal, bool enable_diff_cal)
{
    cal_offset_flag = enable_offset_cal;
    cal_diff_flag = enable_diff_cal;
}

void capsensor_factory_calculate(struct capsensor_sample_data *data, int len)
{
    if (cal_offset_flag) {
        capsensor_cal_offset(data, len);
        TRACE(0, "capsensor_cal_offset cal_count = %d", cal_count);
        if (cal_count >= (FACTORY_TEST_CYCLE - 1)) {
            cal_count = 0;
        } else {
            cal_count++;
        }
    } else if (cal_diff_flag) {
        TRACE(0, "capsensor_cal_diff cal_count = %d", cal_count);
        capsensor_cal_diff(data, len);
        if (cal_count >= (FACTORY_TEST_CYCLE - 1)) {
            cal_count = 0;
        } else {
            cal_count++;
        }
    }
}
#endif /* CAPSENSOR_FAC_CALCULATE */
