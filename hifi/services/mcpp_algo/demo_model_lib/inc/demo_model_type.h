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


#ifndef __DEMO_MODEL_TYPE_H_
#define __DEMO_MODEL_TYPE_H_

#include "demo_model.h"

typedef struct {
    const int8_t *weights;
    const int32_t *bias;
    const int64_t *bias64;
    const int32_t *multiplier;
    const int32_t *shift;
    int input_ch;
    int input_h;
    int input_w;
    int output_ch;
    int output_h;
    int output_w;
    int kernel_x;
    int kernel_y;
    int stride_x;
    int stride_y;
    int padding_x;
    int padding_y;
    int groups;
    bool relu_flag;
} ConvLayer;

typedef struct {
    const int8_t *weights;
    const int32_t *bias;
    int32_t multiplier;
    int32_t shift;
    int batches;
    int input_dim;
    int output_dim;
    bool relu_flag;
} FCLayer;

typedef struct {
    const int8_t *input_weights_0;
    const int8_t *input_weights_n;
    const int8_t *recurrent_weight;
    const int32_t *input_bias;
    const int32_t *recurrent_bias;

    const int32_t *input_multiplier;
    const int32_t *input_shift;
    const int32_t *recurrent_multiplier;
    const int32_t *recurrent_shift;

    int num_times;
    int num_batches;
    int num_inputs;
    int num_outputs;
    int num_layers;
} GRULayer;

typedef struct {
    float input_scale;
    float output_scale;

    const ConvLayer* conv_layer1;
    const GRULayer* gru_layer;
    const FCLayer* fc_layer;
    const ConvLayer* conv_layer2;
} DemoModel;

typedef struct {
    const DemoModel* model;

    int feature_dim;

    int16_t *scratch_buffers;
    int16_t *hidden_state;
    int16_t *share_memory_buffer;
} DemoModelState;


#endif
