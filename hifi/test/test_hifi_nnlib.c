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

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "hal_trace.h"
#include "hal_timer.h"

#include "xa_type_def.h"
#include "xa_nnlib_kernels_api.h"

static void hifi_nn_fully_connected_s8_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_dim = 256;
    const int32_t output_dim = 128;

    int8_t *input_data = (int8_t *)calloc(input_dim, sizeof(int8_t));
    int8_t *output_data = (int8_t *)calloc(output_dim, sizeof(int8_t));
    int8_t *weight_data = (int8_t *)calloc(input_dim * output_dim, sizeof(int8_t));
    int32_t *bias_data = (int32_t *)calloc(output_dim, sizeof(int32_t));

    int32_t multiplier = 1871248859;
    int32_t shift = 0;
    int32_t input_offset = 0;
    int32_t output_offset = 10;

    for (int i = 0; i < input_dim; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < input_dim * output_dim; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_dim; i++) {
        bias_data[i] = i % 100;
    }

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_fully_connected_sym8sxasym8s_asym8s(
                output_data,
                weight_data,
                input_data,
                bias_data,
                input_dim,
                output_dim,
                input_offset,
                multiplier,
                shift,
                output_offset);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "fc_s8 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
}

static void hifi_nn_fully_connected_s16_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_dim = 256;
    const int32_t output_dim = 128;

    int16_t *input_data = (int16_t *)calloc(input_dim, sizeof(int16_t));
    int16_t *output_data = (int16_t *)calloc(output_dim, sizeof(int16_t));
    int8_t *weight_data = (int8_t *)calloc(input_dim * output_dim, sizeof(int8_t));
    int64_t *bias_data = (int64_t *)calloc(output_dim, sizeof(int64_t));

    int32_t multiplier = 1871248859;
    int32_t shift = -10;

    for (int i = 0; i < input_dim; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < input_dim * output_dim; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_dim; i++) {
        bias_data[i] = i % 100;
    }

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_fully_connected_sym8sxsym16s_sym16s(
                output_data,
                weight_data,
                input_data,
                bias_data,
                input_dim,
                output_dim,
                multiplier,
                shift);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "fc_s16 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
}

static void hifi_nn_conv2d_std_s8_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_h = 4;
    const int32_t input_w = 64;
    const int32_t input_ch = 3;
    const int32_t kernel_y = 3;
    const int32_t kernel_x = 3;
    const int32_t output_h = 4;
    const int32_t output_w = 64;
    const int32_t output_ch = 64;
    const int32_t stride_y = 1;
    const int32_t stride_x = 1;
    const int32_t padding_y = 1;
    const int32_t padding_x = 1;
    int32_t input_offset = 0;
    int32_t output_offset = 0;
    int8_t *input_data = (int8_t *)calloc(input_h*input_w*input_ch, sizeof(int8_t));
    int8_t *output_data = (int8_t *)calloc(output_h*output_w*output_ch, sizeof(int8_t));
    int8_t *weight_data = (int8_t *)calloc(output_ch*kernel_y*kernel_x*input_ch, sizeof(int8_t));
    int32_t *bias_data = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *multiplier = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *shift = (int32_t *)calloc(output_ch, sizeof(int32_t));

    for (int i = 0; i < input_h*input_w*input_ch; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch*kernel_y*kernel_x*input_ch; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch; i++) {
        bias_data[i] = i % 100;
        multiplier[i] = 1871248859;
        shift[i] = -8;
    }

    int buf_len = xa_nn_conv2d_std_getsize(input_h, input_w, input_ch,
                                           kernel_y, kernel_x, input_ch,
                                           stride_y, padding_y, stride_x, padding_x,
                                           output_h, output_w, output_ch, 8, 8, 1, 1, 0);
    WORD8 *p_scratch = (WORD8 *)malloc(buf_len*sizeof(WORD8));

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_conv2d_std_per_chan_sym8sxasym8s(
            output_data,
            input_data,
            weight_data,
            bias_data,
            input_h,
            input_w,
            input_ch,
            kernel_y,
            kernel_x,
            output_ch,
            stride_x,
            stride_y,
            padding_x,
            padding_y,
            output_h,
            output_w,
            input_offset,
            multiplier,
            shift,
            output_offset,
            0,
            p_scratch);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "conv_s8 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
    free(multiplier);
    free(shift);
    free(p_scratch);
}

static void hifi_nn_conv2d_std_s16_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_h = 4;
    const int32_t input_w = 64;
    const int32_t input_ch = 3;
    const int32_t kernel_y = 3;
    const int32_t kernel_x = 3;
    const int32_t output_h = 4;
    const int32_t output_w = 64;
    const int32_t output_ch = 64;
    const int32_t stride_y = 1;
    const int32_t stride_x = 1;
    const int32_t padding_y = 1;
    const int32_t padding_x = 1;
    int16_t *input_data = (int16_t *)calloc(input_h*input_w*input_ch, sizeof(int16_t));
    int16_t *output_data = (int16_t *)calloc(output_h*output_w*output_ch, sizeof(int16_t));
    int8_t *weight_data = (int8_t *)calloc(output_ch*kernel_y*kernel_x*input_ch, sizeof(int8_t));
    int64_t *bias_data = (int64_t *)calloc(output_ch, sizeof(int64_t));
    int32_t *multiplier = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *shift = (int32_t *)calloc(output_ch, sizeof(int32_t));

    for (int i = 0; i < input_h*input_w*input_ch; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch*kernel_y*kernel_x*input_ch; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch; i++) {
        bias_data[i] = i % 100;
        multiplier[i] = 1871248859;
        shift[i] = -8;
    }

    int buf_len = xa_nn_conv2d_std_getsize(input_h, input_w, input_ch,
                                           kernel_y, kernel_x, input_ch,
                                           stride_y, padding_y, stride_x, padding_x,
                                           output_h, output_w, output_ch, 16, 8, 1, 1, 0);
    WORD16 *p_scratch = (WORD16 *)malloc(buf_len*sizeof(WORD16));

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_conv2d_std_per_chan_sym8sxsym16s(
            output_data,
            input_data,
            weight_data,
            bias_data,
            input_h,
            input_w,
            input_ch,
            kernel_y,
            kernel_x,
            output_ch,
            stride_x,
            stride_y,
            padding_x,
            padding_y,
            output_h,
            output_w,
            0,
            multiplier,
            shift,
            0,
            0,
            p_scratch);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "conv_s16 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
    free(multiplier);
    free(shift);
    free(p_scratch);
}

static void hifi_nn_conv1x1_s8_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_h = 4;
    const int32_t input_w = 64;
    const int32_t input_ch = 64;
    const int32_t kernel_y = 1;
    const int32_t kernel_x = 1;
    const int32_t output_h = 4;
    const int32_t output_w = 64;
    const int32_t output_ch = 64;
    int32_t input_offset = 0;
    int32_t output_offset = 0;
    int8_t *input_data = (int8_t *)calloc(input_h*input_w*input_ch, sizeof(int8_t));
    int8_t *output_data = (int8_t *)calloc(output_h*output_w*output_ch, sizeof(int8_t));
    int8_t *weight_data = (int8_t *)calloc(output_ch*kernel_y*kernel_x*input_ch, sizeof(int8_t));
    int32_t *bias_data = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *multiplier = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *shift = (int32_t *)calloc(output_ch, sizeof(int32_t));

    for (int i = 0; i < input_h*input_w*input_ch; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch*kernel_y*kernel_x*input_ch; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch; i++) {
        bias_data[i] = i % 100;
        multiplier[i] = 1871248859;
        shift[i] = -8;
    }

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_conv2d_pointwise_per_chan_sym8sxasym8s(
            output_data,
            weight_data,
            input_data,
            bias_data,
            input_h,
            input_w,
            input_ch,
            output_ch,
            input_offset,
            multiplier,
            shift,
            output_offset,
            0);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "hifi_conv1x1_s8 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
    free(multiplier);
    free(shift);
}

static void hifi_nn_conv1x1_s16_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_h = 4;
    const int32_t input_w = 64;
    const int32_t input_ch = 64;
    const int32_t kernel_y = 1;
    const int32_t kernel_x = 1;
    const int32_t output_h = 4;
    const int32_t output_w = 64;
    const int32_t output_ch = 64;
    int32_t input_offset = 0;
    int32_t output_offset = 0;
    int16_t *input_data = (int16_t *)calloc(input_h*input_w*input_ch, sizeof(int16_t));
    int16_t *output_data = (int16_t *)calloc(output_h*output_w*output_ch, sizeof(int16_t));
    int8_t *weight_data = (int8_t *)calloc(output_ch*kernel_y*kernel_x*input_ch, sizeof(int8_t));
    int64_t *bias_data = (int64_t *)calloc(output_ch, sizeof(int64_t));
    int32_t *multiplier = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *shift = (int32_t *)calloc(output_ch, sizeof(int32_t));

    for (int i = 0; i < input_h*input_w*input_ch; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch*kernel_y*kernel_x*input_ch; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch; i++) {
        bias_data[i] = i % 100;
        multiplier[i] = 1871248859;
        shift[i] = -8;
    }

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_conv2d_pointwise_per_chan_sym8sxsym16s(
            output_data,
            weight_data,
            input_data,
            bias_data,
            input_h,
            input_w,
            input_ch,
            output_ch,
            input_offset,
            multiplier,
            shift,
            output_offset,
            0);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "hifi_conv1x1_s16 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
    free(multiplier);
    free(shift);

    TRACE(3, "===== hifi_conv1x1_s16_test END =====");
}

static void hifi_nn_dw_conv_s8_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_h = 4;
    const int32_t input_w = 64;
    const int32_t input_ch = 64;
    const int32_t kernel_y = 3;
    const int32_t kernel_x = 3;
    const int32_t output_h = 4;
    const int32_t output_w = 64;
    const int32_t output_ch = 64;
    const int32_t stride_y = 1;
    const int32_t stride_x = 1;
    const int32_t padding_y = 1;
    const int32_t padding_x = 1;
    int32_t input_offset = 0;
    int32_t output_offset = 0;
    int8_t *input_data = (int8_t *)calloc(input_h*input_w*input_ch, sizeof(int8_t));
    int8_t *output_data = (int8_t *)calloc(output_h*output_w*output_ch, sizeof(int8_t));
    int8_t *weight_data = (int8_t *)calloc(output_ch*kernel_y*kernel_x, sizeof(int8_t));
    int32_t *bias_data = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *multiplier = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *shift = (int32_t *)calloc(output_ch, sizeof(int32_t));

    for (int i = 0; i < input_h*input_w*input_ch; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch*kernel_y*kernel_x; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch; i++) {
        bias_data[i] = i % 100;
        multiplier[i] = 1871248859;
        shift[i] = -8;
    }

    int buf_len = xa_nn_conv2d_depthwise_getsize(input_h, input_w, input_ch,
                                                 kernel_y, kernel_x, 1,
                                                 stride_x, stride_y, padding_x, padding_y,
                                                 output_h, output_w, 8, 0);
    WORD8 *p_scratch = (WORD8 *)malloc(buf_len*sizeof(WORD8));

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_conv2d_depthwise_per_chan_sym8sxasym8s(
            output_data,
            weight_data,
            input_data,
            bias_data,
            input_h,
            input_w,
            input_ch,
            kernel_y,
            kernel_x,
            1,
            stride_x,
            stride_y,
            padding_x,
            padding_y,
            output_h,
            output_w,
            input_offset,
            multiplier,
            shift,
            output_offset,
            0, 0,
            p_scratch);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "hifi_dw_conv_s8 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
    free(multiplier);
    free(shift);
    free(p_scratch);
}

static void hifi_nn_dw_conv_s16_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_h = 4;
    const int32_t input_w = 64;
    const int32_t input_ch = 64;
    const int32_t kernel_y = 3;
    const int32_t kernel_x = 3;
    const int32_t output_h = 4;
    const int32_t output_w = 64;
    const int32_t output_ch = 64;
    const int32_t stride_y = 1;
    const int32_t stride_x = 1;
    const int32_t padding_y = 1;
    const int32_t padding_x = 1;
    int32_t input_offset = 0;
    int32_t output_offset = 0;
    int16_t *input_data = (int16_t *)calloc(input_h*input_w*input_ch, sizeof(int16_t));
    int16_t *output_data = (int16_t *)calloc(output_h*output_w*output_ch, sizeof(int16_t));
    int8_t *weight_data = (int8_t *)calloc(kernel_y*kernel_x*input_ch, sizeof(int8_t));
    int64_t *bias_data = (int64_t *)calloc(output_ch, sizeof(int64_t));
    int32_t *multiplier = (int32_t *)calloc(output_ch, sizeof(int32_t));
    int32_t *shift = (int32_t *)calloc(output_ch, sizeof(int32_t));

    for (int i = 0; i < input_h*input_w*input_ch; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < kernel_y*kernel_x*input_ch; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_ch; i++) {
        bias_data[i] = i % 100;
        multiplier[i] = 1871248859;
        shift[i] = -8;
    }

    int buf_len = xa_nn_conv2d_depthwise_getsize(input_h, input_w, input_ch,
                                                 kernel_y, kernel_x, 1,
                                                 stride_x, stride_y, padding_x, padding_y,
                                                 output_h, output_w, 16, 0);
    WORD16 *p_scratch = (WORD16 *)malloc(buf_len*sizeof(WORD16));

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_conv2d_depthwise_per_chan_sym8sxsym16s(
            output_data,
            weight_data,
            input_data,
            bias_data,
            input_h,
            input_w,
            input_ch,
            kernel_y,
            kernel_x,
            1,
            stride_x,
            stride_y,
            padding_x,
            padding_y,
            output_h,
            output_w,
            input_offset,
            multiplier,
            shift,
            output_offset,
            0, 0,
            p_scratch);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "hifi_dw_conv_s16 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
    free(multiplier);
    free(shift);
    free(p_scratch);
}

static void hifi_nn_matmul_sym8sxsym16s_sym16s_test(void)
{
    TRACE(3, "===== %s =====", __func__);
    const int32_t input_dim = 256;
    const int32_t output_dim = 128;
    const int32_t batch = 4;

    int16_t *input_data = (int16_t *)calloc(input_dim * batch, sizeof(int16_t));
    int16_t *output_data = (int16_t *)calloc(output_dim * batch, sizeof(int16_t));
    int8_t *weight_data = (int8_t *)calloc(input_dim * output_dim, sizeof(int8_t));
    int64_t *bias_data = (int64_t *)calloc(output_dim, sizeof(int64_t));

    int32_t multiplier = 1871248859;
    int32_t shift = -10;

    for (int i = 0; i < input_dim * batch; i++) {
        input_data[i] = i % 100;
    }
    for (int i = 0; i < input_dim * output_dim; i++) {
        weight_data[i] = i % 100;
    }
    for (int i = 0; i < output_dim; i++) {
        bias_data[i] = i % 100;
    }

    for (int i = 0; i < 10; i++) {
        uint32_t s_time = hal_fast_sys_timer_get();
        uint32_t lock = int_lock();
        long ticks0 = xthal_get_ccount();

        xa_nn_matmul_sym8sxsym16s_sym16s(
                output_data,
                weight_data,
                input_data,
                bias_data,
                output_dim,
                input_dim,
                input_dim,
                batch,
                input_dim,
                output_dim,
                1,
                0,
                multiplier,
                shift,
                0);

        long ticks1 = xthal_get_ccount();
        int_unlock(lock);
        uint32_t e_time = hal_fast_sys_timer_get();
        TRACE(3, "mm_s16 cost %d us at sysfreq %d, cycles: %ld",
                FAST_TICKS_TO_US(e_time - s_time), hal_sys_timer_calc_cpu_freq(5, 0),
                ticks1 - ticks0);
    }

    free(input_data);
    free(output_data);
    free(weight_data);
    free(bias_data);
}

void test_hifi_nnlib(void)
{
    TRACE(3, "===== %s START =====", __func__);
    hifi_nn_fully_connected_s8_test();
    hifi_nn_fully_connected_s16_test();
    hifi_nn_conv2d_std_s8_test();
    hifi_nn_conv2d_std_s16_test();
    hifi_nn_conv1x1_s8_test();
    hifi_nn_conv1x1_s16_test();
    hifi_nn_dw_conv_s8_test();
    hifi_nn_dw_conv_s16_test();
    hifi_nn_matmul_sym8sxsym16s_sym16s_test();
    TRACE(3, "===== %s END =====", __func__);
}
