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
#ifndef COHERENCE_H
#define COHERENCE_H

void update_cross_psd(float *X1, float *X2, float *PX1X2, float lambda_x, int frame_size);

void calc_auto_psd(float *X, float *PX, int frame_size);

void update_auto_psd(float *X, float *PX, float lambda_x, int frame_size);

// work_buf size should be (frame_size + 1) * sizeof(float)
void update_auto_psd_simd(float *X, float *PX, float lambda_x, int frame_size, float *work_buf);

void calc_coherence(float *PX1, float *PX2, float *PX1X2, float *coh, int frame_size);

void calc_complex_coherence(float *PX1, float *PX2, float *PX1X2, float *coh, int frame_size);

#endif