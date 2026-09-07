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

#include "demo_model_process.h"
#include "dsp/matrix_functions.h"


void demo_compute_conv(const ConvLayer* layer,
                       const int16_t* input,
                       int16_t* output)
{
    // Init Conv params
    cmsis_nn_context ctx = {NULL, 0};
    cmsis_nn_conv_params conv_params;
    conv_params.padding.w = layer->padding_x;
    conv_params.padding.h = layer->padding_y;
    conv_params.stride.w = layer->stride_x;
    conv_params.stride.h = layer->stride_y;
    conv_params.dilation.w = 1;
    conv_params.dilation.h = 1;
    conv_params.input_offset = 0;
    conv_params.output_offset = 0;
    if (layer->relu_flag) {
        conv_params.activation.min = 0;
    } else {
        conv_params.activation.min = NN_Q15_MIN;
    }
    conv_params.activation.max = NN_Q15_MAX;
    cmsis_nn_per_channel_quant_params quant_params = {(int32_t*)layer->multiplier, (int32_t*)layer->shift};
    cmsis_nn_dims input_dims = {1, layer->input_h, layer->input_w, layer->input_ch};
    cmsis_nn_dims filter_dims = {1, layer->kernel_y, layer->kernel_x, layer->input_ch};
    cmsis_nn_dims bias_dims = {0, 0, 0, 0};
    cmsis_nn_dims output_dims = {1, layer->output_h, layer->output_w, layer->output_ch};

    if (layer->output_ch % 8 == 0) {
        if (layer->kernel_y == 1 && layer->kernel_x == 1) {
            int32_t buf_size = beco_convolve_1x1_s16_get_buffer_size(&input_dims, &filter_dims);
            ctx.buf = malloc(buf_size);
            beco_convolve_1x1_s16(&ctx, &conv_params, &quant_params, &input_dims, input,
                                  &filter_dims, layer->weights, &bias_dims, layer->bias, &output_dims, output);
            free(ctx.buf);
        } else {
            int32_t buf_size = beco_convolve_s16_get_buffer_size(
                &input_dims, &output_dims, &conv_params, &filter_dims);
            ctx.buf = malloc(buf_size);
            beco_convolve_s16(&ctx, &conv_params, &quant_params, &input_dims, input, &filter_dims, layer->weights,
                              &bias_dims, layer->bias, &output_dims, output);
            free(ctx.buf);
        }
    } else {
        int buf_size = arm_convolve_wrapper_s16_get_buffer_size(&conv_params, &input_dims, &filter_dims, &output_dims);
        const cmsis_nn_bias_data bias_data = {layer->bias64, false};
        ctx.buf = malloc(buf_size);
        arm_convolve_wrapper_s16(&ctx, &conv_params, &quant_params, &input_dims, input, &filter_dims, layer->weights,
                                 &bias_dims, &bias_data, &output_dims, output);
        if (ctx.buf) {
            free(ctx.buf);
        }
    }
}

void demo_compute_fc(const FCLayer* layer,
                     const int16_t* input,
                     int16_t* output)
{
    // Init FC params
    cmsis_nn_context ctx = {NULL, 0};
    cmsis_nn_fc_params fc_params;
    fc_params.input_offset = 0;
    fc_params.filter_offset = 0;
    fc_params.output_offset = 0;
    if (layer->relu_flag) {
        fc_params.activation.min = 0;
    } else {
        fc_params.activation.min = NN_Q15_MIN;
    }
    fc_params.activation.max = NN_Q15_MAX;
    cmsis_nn_per_tensor_quant_params quant_params = {layer->multiplier, layer->shift};
    cmsis_nn_dims input_dims = {1, 1, 1, layer->input_dim};
    cmsis_nn_dims filter_dims = {layer->input_dim, 1, 1, layer->output_dim};
    cmsis_nn_dims bias_dims = {1, 1, 1, 1};
    cmsis_nn_dims output_dims = {1, 1, 1, layer->output_dim};
    int32_t buf_size = beco_fully_connected_s16_get_buffer_size(&output_dims);
    ctx.buf = malloc(buf_size);

    for (int i = 0; i < layer->batches; i++) {
        beco_fully_connected_s16(
            &ctx, &fc_params, &quant_params, &input_dims,
            input + i*layer->input_dim,
            &filter_dims, layer->weights, &bias_dims, layer->bias, &output_dims,
            output + i*layer->output_dim);
    }
    free(ctx.buf);
}

void demo_compute_gru(const GRULayer* layer,
                      const int16_t* input,
                      int16_t* scratch_buffers,
                      int16_t* hidden_state,
                      int16_t* output)
{
    beco_gru_s16_pt(input,
                    layer->input_weights_0,
                    layer->input_weights_n,
                    layer->recurrent_weight,
                    layer->num_times,
                    layer->num_batches,
                    layer->num_inputs,
                    layer->num_outputs,
                    layer->num_layers,
                    layer->input_bias,
                    layer->recurrent_bias,
                    layer->input_multiplier,
                    layer->input_shift,
                    layer->recurrent_multiplier,
                    layer->recurrent_shift,
                    scratch_buffers,
                    hidden_state,
                    output);
}

void forward(DemoModelState* st,
             const float* input,
             float* output)
{
    // quant float to int16
    // chw: 1, 1, 64
    int16_t *mid_data1_i16 = (int16_t *)st->share_memory_buffer;
    int16_t *mid_data2_i16 = mid_data1_i16 + 512;
    for (int i = 0; i < st->feature_dim; i++) {
        mid_data1_i16[i] = __SSAT((int32_t)round(input[i]/st->model->input_scale), 16);
    }

    // conv layer1
    // 1, 64 -> 8, 64
    demo_compute_conv(st->model->conv_layer1, mid_data1_i16, mid_data2_i16);

    // gru_layer
    // 8, 64 -> 8, 32
    demo_compute_gru(st->model->gru_layer, mid_data2_i16, st->scratch_buffers,
                     st->hidden_state, mid_data1_i16);

    // fc layer
    // 8, 32 -> 8, 64
    demo_compute_fc(st->model->fc_layer, mid_data1_i16, mid_data2_i16);

    // conv layer2
    // 8, 64 -> 1, 64
    // out_ch = 1, does not satisfy the limitation of beco, so use cmsis function
    // transpose chw->hwc: 8, 64 -> 64, 8
    arm_matrix_instance_q15 pISrc;
    pISrc.numRows = 8;
    pISrc.numCols = 64;
    pISrc.pData = mid_data2_i16;
    arm_matrix_instance_q15 pIDst;
    pIDst.numRows = 64;
    pIDst.numCols = 8;
    pIDst.pData = mid_data1_i16;
    arm_mat_trans_q15(&pISrc, &pIDst);
    demo_compute_conv(st->model->conv_layer2, mid_data1_i16, mid_data2_i16);

    // dequant int16 to float
    for (int i = 0; i < st->feature_dim; i++) {
        output[i] = mid_data2_i16[i] * st->model->output_scale;
    }
}
