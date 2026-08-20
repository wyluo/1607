/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __DMA_AUDIO_SVR_H__
#define __DMA_AUDIO_SVR_H__

#ifdef __cplusplus
extern "C" {
#endif

enum DAUD_OP_FLAG_T {
    DAUD_OP_FLAG_NONE = 0x0,
    DAUD_OP_FLAG_APP = 0x1,
    DAUD_OP_FLAG_SUBSYS = 0x2,
};

enum DAUD_KEY_CODE_T {
    DAUD_KEY_NORMAL,
    DAUD_KEY_TEST_LOOP,
    DAUD_KEY_TEST_PLAY1,
    DAUD_KEY_TEST_PLAY2,
    DAUD_KEY_TEST_CAP1,
};

int dma_audio_svr_open(int op_flag, const void *param[]);

int dma_audio_svr_close(int op_flag);

void dma_audio_key_click(enum DAUD_KEY_CODE_T code);

void dma_audio_key_on(enum DAUD_KEY_CODE_T code);

void dma_audio_key_off(enum DAUD_KEY_CODE_T code);

#ifdef __cplusplus
}
#endif

#endif
