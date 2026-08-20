/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "asm_macros.h"

def_FuncExt  v1,  speech_dc_filter_create,                        0x0c2001c4
def_FuncExt  v1,  speech_dc_filter_create_with_custom_allocator,  0x0c200004
def_FuncExt  v1,  speech_dc_filter_destroy,                       0x0c200388
def_FuncExt  v1,  speech_dc_filter_set_config,                    0x0c2003a0
def_FuncExt  v1,  speech_dc_filter_ctl,                           0x0c200540
def_FuncExt  v1,  speech_dc_filter_process,                       0x0c2006dc
def_FuncExt  v1,  speech_dc_filter_process_int24,                 0x0c2007d0
def_FuncExt  v1,  speech_dc_filter_dump,                          0x0c20059c
def_FuncExt  v1,  speech_dc_filter_get_required_mips,             0x0c2005bc
def_FuncExt  v1,  ec2float_create,                                0x0c2009f0
def_FuncExt  v1,  ec2float_create_with_custom_allocator,          0x0c2007d8
def_FuncExt  v1,  ec2float_destroy,                               0x0c200c0c
def_FuncExt  v1,  ec2float_set_config,                            0x0c200c70
def_FuncExt  v1,  ec2float_process,                               0x0c200e40
def_FuncExt  v1,  ec2float_set_external_vad,                      0x0c200fe4
def_FuncExt  v1,  ec2float_get_fir_filter_coeffs,                 0x0c200ff8
def_FuncExt  v1,  ec2float_get_fir_filter_freq_coeffs,            0x0c201000
def_FuncExt  v1,  ec2float_get_adaptive_filter_length,            0x0c201008
def_FuncExt  v1,  ec2float_get_adaptive_filter_data,              0x0c201014
def_FuncExt  v1,  ec2float_get_required_mips,                     0x0c201028
def_FuncExt  v1,  ec2float_get_snr,                               0x0c2010a0
def_FuncExt  v1,  ec2float_get_noise_power,                       0x0c2010a8
def_FuncExt  v1,  speech_ns2float_create,                         0x0c201588
def_FuncExt  v1,  speech_ns2float_create_with_custom_allocator,   0x0c2013e0
def_FuncExt  v1,  speech_ns2float_destroy,                        0x0c2010b0
def_FuncExt  v1,  speech_ns2float_set_config,                     0x0c201144
def_FuncExt  v1,  speech_ns2float_process,                        0x0c2020fc
def_FuncExt  v1,  speech_ns2float_process_int24,                  0x0c202b74
def_FuncExt  v1,  speech_ns2float_set_echo_state,                 0x0c2015ac
def_FuncExt  v1,  speech_ns2float_set_echo_suppress,              0x0c2015c4
def_FuncExt  v1,  speech_ns2float_set_external_vad,               0x0c201660
def_FuncExt  v1,  speech_ns2float_get_required_mips,              0x0c201674
def_FuncExt  v1,  eq_arm_init,                                    0x0c202f04
def_FuncExt  v1,  eq_arm_init_with_custom_allocator,              0x0c202e98
def_FuncExt  v1,  multi_eq_arm_init,                              0x0c202f24
def_FuncExt  v1,  multi_eq_arm_init_with_custom_allocator,        0x0c202e34
def_FuncExt  v1,  eq_arm_destroy,                                 0x0c202b7c
def_FuncExt  v1,  eq_arm_set_config,                              0x0c202bbc
def_FuncExt  v1,  eq_arm_process,                                 0x0c202f88
def_FuncExt  v1,  eq_arm_process_int24,                           0x0c203064
def_FuncExt  v1,  eq_arm_process_float,                           0x0c203134
def_FuncExt  v1,  eq_arm_process2,                                0x0c2031c4
def_FuncExt  v1,  eq_arm_process2_int24,                          0x0c2032cc
def_FuncExt  v1,  eq_arm_process2_float,                          0x0c2033cc
def_FuncExt  v1,  eq_arm_get_required_mips,                       0x0c2034c8
def_FuncExt  v1,  speech_ns8_create,                              0x0c243bd4
def_FuncExt  v1,  speech_ns8_destory,                             0x0c242b2c
def_FuncExt  v1,  speech_ns8_process,                             0x0c242c2c
def_FuncExt  v1,  speech_ns8_set_config,                          0x0c243110
def_FuncExt  v1,  speech_2mic_ns8_create,                         0x0c240004
def_FuncExt  v1,  speech_2mic_ns8_destroy,                        0x0c240474
def_FuncExt  v1,  speech_2mic_ns8_process,                        0x0c240544
def_FuncExt  v1,  speech_2mic_ns8_get_required_mips,              0x0c240d1c
def_FuncExt  v1,  speech_2mic_ns8_get_delay,                      0x0c240d28
