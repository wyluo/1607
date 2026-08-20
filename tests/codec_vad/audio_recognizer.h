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
#ifndef __AUDIO_RECOGNIZER_H__
#define __AUDIO_RECOGNIZER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "hal_trace.h"
#include "audio_gbl.h"

/**< KWS configuration settings          */
#define KWS_MIC_BITS_PER_SAMPLE           (AUD_BITS_16)
#define KWS_MIC_SAMPLE_RATE               (8000)//(16000) // (AUD_SAMPRATE_8000)
#define KWS_MIC_VOLUME                    (15)


/**< KWS Engine configuration settings   */
#define KWS_ENGINE_SAMPLES_PER_FRAME      (128)
#define KWS_ENGINE_SAMPLE_RATE            (8000)
#define KWS_ENGINE_SYSFREQ                (APP_SYSFREQ_26M)  // (APP_SYSFREQ_26M)

/* Utility functions                     */
#define KWS_TRACE(s, ...) TRACE("%s: " s, __FUNCTION__, ## __VA_ARGS__)

struct aud_voice_recognizer {
    int id;
    int (*init)(bool init, void (*callback)(int word, int score));
    int (*parse)(uint8_t *buf, uint32_t len);
};

struct aud_voice_recognizer *vad_get_recognizer(int id);

#ifdef __cplusplus
}
#endif

#endif
