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


#ifndef __DEMO_MODEL_H_
#define __DEMO_MODEL_H_

#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#include "arm_nnfunctions.h"
#include "arm_nnsupportfunctions.h"
#include "beco_nn/beco_nnfunctions.h"

#include "demo_model_type.h"
#include "demo_model_process.h"

#ifdef __cplusplus
extern "C" {
#endif

DemoModelState *demo_model_create(DemoModel *model);

void demo_model_init(DemoModelState *st, DemoModel *model);

void demo_model_destory(DemoModelState *st);

void demo_model_process(DemoModelState *st, float *input, float *output);


#ifdef __cplusplus
}
#endif

#endif
