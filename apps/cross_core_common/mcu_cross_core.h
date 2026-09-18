/***************************************************************************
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
 ***************************************************************************/
#ifndef __MCU_CROSS_CORE_H__
#define __MCU_CROSS_CORE_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum  {
    APP_CROSS_CORE_M55_USER_INIT               = 0,
    APP_CROSS_CORE_M55_USER_A2DP,
    APP_CROSS_CORE_M55_USER_CALL,
    APP_CROSS_CORE_M55_USER_SMF_RPC,
    APP_CROSS_CORE_M55_USER_DMA_AUDIO,
    APP_CROSS_CORE_M55_USER_VOICE_ASSIST,
    APP_CROSS_CORE_M55_USER_LEA_AUDIO,
    APP_CROSS_CORE_M55_USER_AUDIO_TEST,
    APP_CROSS_CORE_M55_USER_AUDIO_DECODER,
    APP_CROSS_CORE_M55_USER_AUDIO_ENCODER,
    APP_CROSS_CORE_M55_USER_BIS,
    APP_CROSS_CORE_M55_USER_MCPP,
    APP_CROSS_CORE_M55_USER_MCX,
    APP_CROSS_CORE_M55_USER_GEMINI,
    APP_CROSS_CORE_M55_USER_END,

    APP_CROSS_CORE_M55C1_USER_INIT             = 0x10,
    APP_CROSS_CORE_M55C1_USER_A2DP,
    APP_CROSS_CORE_M55C1_USER_CALL,
    APP_CROSS_CORE_M55C1_USER_SMF_RPC,
    APP_CROSS_CORE_M55C1_USER_DMA_AUDIO,
    APP_CROSS_CORE_M55C1_USER_VOICE_ASSIST,
    APP_CROSS_CORE_M55C1_USER_LEA_AUDIO,
    APP_CROSS_CORE_M55C1_USER_AUDIO_TEST,
    APP_CROSS_CORE_M55C1_USER_AUDIO_DECODER,
    APP_CROSS_CORE_M55C1_USER_AUDIO_ENCODER,
    APP_CROSS_CORE_M55C1_USER_GEMINI,
    APP_CROSS_CORE_M55C1_USER_MCPP,
    APP_CROSS_CORE_M55C1_USER_MCX,
    APP_CROSS_CORE_M55C1_USER_END,

    APP_CROSS_CORE_M55C2_USER_INIT             = 0x20,
    APP_CROSS_CORE_M55C2_USER_A2DP,
    APP_CROSS_CORE_M55C2_USER_CALL,
    APP_CROSS_CORE_M55C2_USER_SMF_RPC,
    APP_CROSS_CORE_M55C2_USER_DMA_AUDIO,
    APP_CROSS_CORE_M55C2_USER_VOICE_ASSIST,
    APP_CROSS_CORE_M55C2_USER_LEA_AUDIO,
    APP_CROSS_CORE_M55C2_USER_AUDIO_TEST,
    APP_CROSS_CORE_M55C2_USER_AUDIO_DECODER,
    APP_CROSS_CORE_M55C2_USER_AUDIO_ENCODER,
    APP_CROSS_CORE_M55C2_USER_GEMINI,
    APP_CROSS_CORE_M55C2_USER_MCPP,
    APP_CROSS_CORE_M55C2_USER_MCX,
    APP_CROSS_CORE_M55C2_USER_END,

    APP_CROSS_CORE_HIFI4_USER_INIT             = 0x30,
    APP_CROSS_CORE_HIFI4_USER_MCPP,
    APP_CROSS_CORE_HIFI4_USER_DMA_AUDIO,
    APP_CROSS_CORE_HIFI4_USER_GAF_DSP,
    APP_CROSS_CORE_HIFI4_USER_WALKIE_TALK,
    APP_CROSS_CORE_HIFI4_USER_AIOT,
    APP_CROSS_CORE_HIFI4_USER_VOICE_ASSIST,
    APP_CROSS_CORE_HIFI4_USER_AUDIO_TEST,
    APP_CROSS_CORE_HIFI4_USER_A2DP,
    APP_CROSS_CORE_HIFI4_USER_AUDIO_DECODER,
    APP_CROSS_CORE_HIFI4_USER_AUDIO_ENCODER,
    APP_CROSS_CORE_HIFI4_USER_GEMINI,
    APP_CROSS_CORE_HIFI4_USER_MCX,
    APP_CROSS_CORE_HIFI4_USER_END,

    APP_DSP_M55_USER_AUDIO_DECODER,
    APP_DSP_M55_USER_AUDIO_ENCODER,
    APP_DSP_M55_USER_BIS,

    APP_CROSS_CORE_USER_QTY
} APP_CROSS_CORE_USER_E;

typedef enum  {
    APP_CROSS_CORE_M55              = 0,
    APP_CROSS_CORE_M55C1            = 1,
    APP_CROSS_CORE_M55C2            = 2,
    APP_CROSS_CORE_HIFI4            = 3,
    APP_CROSS_CORE_CP_SUBSYS        = 4,
    APP_CROSS_CORE_CP_SUBSYS1       = 5,
    APP_CROSS_CORE_CP_SUBSYS2       = 6,

    APP_CROSS_CORE_QTY
} APP_CROSS_CORE_E;

typedef unsigned int (*CROSS_CORE_RX_IRQ_HANDLER)(const void *data, unsigned int len);
typedef void (*CROSS_CORE_TX_IRQ_HANDLER)(const void *data, unsigned int len);

int app_cross_core_open(APP_CROSS_CORE_E core, CROSS_CORE_RX_IRQ_HANDLER rx_hdlr, CROSS_CORE_TX_IRQ_HANDLER tx_hdlr);
int app_cross_core_close(APP_CROSS_CORE_E core);

void app_cross_core_first_init(APP_CROSS_CORE_E core);
void app_cross_core_init(APP_CROSS_CORE_USER_E user);
void app_cross_core_deinit(APP_CROSS_CORE_USER_E user);
void app_cross_core_force_deinit(APP_CROSS_CORE_E core);
bool app_cross_core_is_running(APP_CROSS_CORE_E core);

#ifdef __cplusplus
}
#endif

#endif
