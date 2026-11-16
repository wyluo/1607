/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef INTEGER_DELAY_F32_H
#define INTEGER_DELAY_F32_H

struct IntegerDelayState_;

typedef struct IntegerDelayState_ IntegerDelayState;

#ifdef __cplusplus
extern "C" {
#endif

IntegerDelayState *integer_delay_init_f32(int frame_size, int delay, int sample_size);

void integer_delay_destroy_f32(IntegerDelayState *st);

void integer_delay_process_f32(IntegerDelayState *st, float *in, float *out);

void integer_delay_process2_f32(IntegerDelayState *st, float *in, int in_stride, float *out, int out_stride);

float integer_delay_get_required_mips_f32(IntegerDelayState *st);

#ifdef __cplusplus
}
#endif

#endif