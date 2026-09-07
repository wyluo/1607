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

#include "demo_model.h"
#include "demo_model_param.h"
#include "demo_model_process.h"


void demo_model_init(DemoModelState* st, DemoModel* model)
{
    if (model) {
        st->model = model;
    } else {
        st->model = &model_org;
    }
}

DemoModelState *demo_model_create(DemoModel *model)
{
    DemoModelState* st = (DemoModelState*)calloc(1, sizeof(DemoModelState));

    st->feature_dim = 64;

    int32_t buf_size = beco_gru_s16_get_buffer_size(32);
    st->scratch_buffers = (int16_t *)malloc(buf_size);
    // state_len = batches * num_layers * num_outputs
    st->hidden_state = (int16_t*)calloc(8*32, sizeof(int16_t));
    st->share_memory_buffer = (int16_t*)calloc(1024, sizeof(int16_t));
    demo_model_init(st, model);

    return st;
}

void demo_model_destory(DemoModelState *st)
{
    free(st->scratch_buffers);
    free(st->hidden_state);
    free(st->share_memory_buffer);
    free(st);
}

void demo_model_process(DemoModelState *st, float *input, float *output)
{
    forward(st, input, output);
}


