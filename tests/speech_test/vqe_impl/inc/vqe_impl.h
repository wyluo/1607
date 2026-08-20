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
#ifndef __VQE_IMPL_H__
#define __VQE_IMPL_H__

#include "vqe_type.h"

#ifdef __cplusplus
extern "C" {
#endif

// Add more
extern vqe_impl_t vqe_impl;

extern vqe_impl_t vqe_2mic_ns;

extern vqe_impl_t vqe_2mic_ns2;

extern vqe_impl_t vqe_iir_process;

extern vqe_impl_t vqe_noise_estimator;

extern vqe_impl_t vqe_signal_generator;

extern vqe_impl_t vqe_reframe;

#ifdef __cplusplus
}
#endif

#endif