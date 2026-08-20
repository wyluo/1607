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
#ifndef __SPEECH_TEST_H__
#define __SPEECH_TEST_H__

#include "plat_types.h"
#include "hal_trace.h"

void system_send_signal(int id);

void module_test(void);

void com_test(void);

void mics_calibration_test(void);

void speech_com_test(void);

void loop_test(void);

void codec_i2s_test(void);

void resample_any_test(void);

void resample_fix_test(void);

void resample_fix2_test(void);

void audio_section_test(void);

void kws_test(void);

void vqe_test(void);

#endif