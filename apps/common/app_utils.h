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
#ifndef __APP_UTILS_H__
#define __APP_UTILS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_sysfreq.h"

enum APP_SYSFREQ_USER_T {
    APP_SYSFREQ_USER_APP_0 = 0x1A2B0000,
    APP_SYSFREQ_USER_BT_MAIN,
    APP_SYSFREQ_USER_HCI,
    APP_SYSFREQ_USER_BT_A2DP,
    APP_SYSFREQ_USER_IBRT,
    APP_SYSFREQ_USER_AI_VOICE,
    APP_SYSFREQ_USER_BT_SCO,
    APP_SYSFREQ_USER_SPEECH_ALGO,
    APP_SYSFREQ_USER_OTA,
    APP_SYSFREQ_USER_PROMPT_MIXER,
    APP_SYSFREQ_USER_APP_NT,
    APP_SYSFREQ_USER_VOICE_ASSIST,
    APP_SYSFREQ_USER_TRIGGER,
    APP_SYSFREQ_USER_TOTA,
    APP_SYSFREQ_USER_SBM,
    APP_SYSFREQ_USER_AOB_PLAYBACK,
    APP_SYSFREQ_USER_AOB = APP_SYSFREQ_USER_AOB_PLAYBACK,
    APP_SYSFREQ_USER_AOB_CAPTURE,
    APP_SYSFREQ_USER_ESHELL,
    APP_SYSFREQ_USER_A2DP_ENCODE,
    APP_SYSFREQ_USER_BIS_TRAN,
    APP_SYSFREQ_USER_GRAPHIC,
    APP_SYSFREQ_USER_SMP_PAIRING,
    APP_SYSFREQ_USER_PSAP_SW,
    APP_SYSFREQ_USER_STREAM_BOOST,
    APP_SYSFREQ_USER_RIGHT_AFTER_BOOTUP,
    APP_SYSFREQ_USER_FIR_LMS,
    APP_SYSFREQ_USER_PRESS,
    APP_SYSFREQ_USER_VOICE_SERVER,
    APP_SYSFREQ_USER_LOCAL_PLAY,
    APP_SYSFREQ_USER_CUST_APP,
    APP_SYSFREQ_USER_MCPP,
    APP_SYSFREQ_USER_AUDIO_SWITCH,
    APP_SYSFREQ_USER_ASC,
    APP_SYSFREQ_USER_ADJ_EQ_REV,
    APP_SYSFREQ_USER_ULL_TRANS,
    // TODO: When the number of APP_SYSFREQ_USER_APP_** exceeds 63,
    //       the QOS_USERS needs to be adjusted accordingly, this
    //       problem will be reflected during compilation
    APP_SYSFREQ_USER_MAX
};

enum APP_SYSFREQ_FREQ_T {
    APP_SYSFREQ_32K =  HAL_CMU_FREQ_32K,
    APP_SYSFREQ_26M =  HAL_CMU_FREQ_26M,
    APP_SYSFREQ_52M =  HAL_CMU_FREQ_52M,
    APP_SYSFREQ_78M =  HAL_CMU_FREQ_78M,
    APP_SYSFREQ_104M = HAL_CMU_FREQ_104M,
#ifdef HAL_CMU_FREQ_15M
    APP_SYSFREQ_12M =  HAL_CMU_FREQ_12M,
    APP_SYSFREQ_15M =  HAL_CMU_FREQ_15M,
    APP_SYSFREQ_30M =  HAL_CMU_FREQ_30M,
    APP_SYSFREQ_36M =  HAL_CMU_FREQ_36M,
    APP_SYSFREQ_48M =  HAL_CMU_FREQ_48M,
    APP_SYSFREQ_72M =  HAL_CMU_FREQ_72M,
    APP_SYSFREQ_120M = HAL_CMU_FREQ_120M,
    APP_SYSFREQ_144M = HAL_CMU_FREQ_144M,
    APP_SYSFREQ_168M = HAL_CMU_FREQ_168M,
#endif
    APP_SYSFREQ_208M = HAL_CMU_FREQ_208M,
#ifdef HAL_CMU_FREQ_390M
    APP_SYSFREQ_390M = HAL_CMU_FREQ_390M,
#endif

    APP_SYSFREQ_FREQ_QTY =  HAL_CMU_FREQ_QTY
};

enum APP_WDT_THREAD_CHECK_USER_T {
    APP_WDT_THREAD_CHECK_USER_APP,
    APP_WDT_THREAD_CHECK_USER_AF,
    APP_WDT_THREAD_CHECK_USER_BT,
    APP_WDT_THREAD_CHECK_USER_3,
    APP_WDT_THREAD_CHECK_USER_4,
    APP_WDT_THREAD_CHECK_USER_5,
    APP_WDT_THREAD_CHECK_USER_6,
    APP_WDT_THREAD_CHECK_USER_7,
    APP_WDT_THREAD_CHECK_USER_8,
    APP_WDT_THREAD_CHECK_USER_9,
    APP_WDT_THREAD_CHECK_USER_10,

    APP_WDT_THREAD_CHECK_USER_QTY
};

int app_sysfreq_req(enum APP_SYSFREQ_USER_T user, enum APP_SYSFREQ_FREQ_T freq);
uint32_t app_sysfreq_get_value(enum APP_SYSFREQ_FREQ_T freq);
int app_sysfreq_get_real_freq(void);

#ifdef __cplusplus
}
#endif

#endif//__FMDEC_H__
