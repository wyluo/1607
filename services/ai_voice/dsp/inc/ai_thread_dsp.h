/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
#ifndef __AI_THREAD_DSP_H__
#define __AI_THREAD_DSP_H__

#ifdef __cplusplus
extern "C"{
#endif

void dsp_ai_voice_init(void);

bool dsp_ai_voice_get_state(void);

int dsp_ai_mailbox_put(DSP_AI_MESSAGE_BLOCK *msg_src);

#ifdef __cplusplus
}
#endif

#endif // #ifndef __AI_THREAD_DSP_H__