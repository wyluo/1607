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
#ifndef __A2DP_SYSVIEW_H__
#define __A2DP_SYSVIEW_H__

#ifdef EVR_TRACING_A2DP

#include "SEGGER_SYSVIEW.h"

#ifdef __cplusplus
extern "C" {
#endif

enum A2DP_SYSVIEW_EVTID {
    A2DP_EVTID_PLAYER_START = 0,
    A2DP_EVTID_PLAYER_STOP,
    A2DP_EVTID_STORE_PACKET,
    A2DP_EVTID_DMA_CB_ENTER,
    A2DP_EVTID_DMA_CB_EXIT,
    A2DP_EVTID_PLAYBACK_HANDLER_ENTER,
    A2DP_EVTID_PLAYBACK_HANDLER_EXIT,
    A2DP_EVTID_AUDIO_PROCESS_ENTER,
    A2DP_EVTID_AUDIO_PROCESS_EXIT,
    A2DP_EVTID_NUM,
};

void a2dp_sysview_init(void);
U32  a2dp_sysview_get_evtid(unsigned int local_id);

#define A2DP_SYSVIEW_EVTID(id)  a2dp_sysview_get_evtid(id)

#define A2DP_SYSVIEW_RECORD_VOID(id) \
    SEGGER_SYSVIEW_RecordVoid(A2DP_SYSVIEW_EVTID(id))

#define A2DP_SYSVIEW_RECORD_U32(id, v0) \
    SEGGER_SYSVIEW_RecordU32(A2DP_SYSVIEW_EVTID(id), (U32)(v0))

#define A2DP_SYSVIEW_RECORD_U32X2(id, v0, v1) \
    SEGGER_SYSVIEW_RecordU32x2(A2DP_SYSVIEW_EVTID(id), (U32)(v0), (U32)(v1))

#define A2DP_SYSVIEW_RECORD_U32X3(id, v0, v1, v2) \
    SEGGER_SYSVIEW_RecordU32x3(A2DP_SYSVIEW_EVTID(id), (U32)(v0), (U32)(v1), (U32)(v2))

#define A2DP_SYSVIEW_PLAYER_START(codec_type) \
    A2DP_SYSVIEW_RECORD_U32(A2DP_EVTID_PLAYER_START, codec_type)

#define A2DP_SYSVIEW_PLAYER_STOP() \
    A2DP_SYSVIEW_RECORD_VOID(A2DP_EVTID_PLAYER_STOP)

#define A2DP_SYSVIEW_STORE_PACKET(seq, len) \
    A2DP_SYSVIEW_RECORD_U32X2(A2DP_EVTID_STORE_PACKET, seq, len)

#define A2DP_SYSVIEW_DMA_CB_ENTER(len) \
    A2DP_SYSVIEW_RECORD_U32(A2DP_EVTID_DMA_CB_ENTER, len)

#define A2DP_SYSVIEW_DMA_CB_EXIT() \
    A2DP_SYSVIEW_RECORD_VOID(A2DP_EVTID_DMA_CB_EXIT)

#define A2DP_SYSVIEW_PLAYBACK_HANDLER_ENTER(buffer_bytes) \
    A2DP_SYSVIEW_RECORD_U32(A2DP_EVTID_PLAYBACK_HANDLER_ENTER, buffer_bytes)

#define A2DP_SYSVIEW_PLAYBACK_HANDLER_EXIT() \
    A2DP_SYSVIEW_RECORD_VOID(A2DP_EVTID_PLAYBACK_HANDLER_EXIT)

#define A2DP_SYSVIEW_AUDIO_PROCESS_ENTER(len) \
    A2DP_SYSVIEW_RECORD_U32(A2DP_EVTID_AUDIO_PROCESS_ENTER, len)

#define A2DP_SYSVIEW_AUDIO_PROCESS_EXIT() \
    A2DP_SYSVIEW_RECORD_VOID(A2DP_EVTID_AUDIO_PROCESS_EXIT)

#ifdef __cplusplus
}
#endif

#else /* !EVR_TRACING_A2DP */

#define a2dp_sysview_init()

#define A2DP_SYSVIEW_PLAYER_START(codec_type)
#define A2DP_SYSVIEW_PLAYER_STOP()
#define A2DP_SYSVIEW_STORE_PACKET(seq, len)
#define A2DP_SYSVIEW_DMA_CB_ENTER(len)
#define A2DP_SYSVIEW_DMA_CB_EXIT()
#define A2DP_SYSVIEW_PLAYBACK_HANDLER_ENTER(buffer_bytes)
#define A2DP_SYSVIEW_PLAYBACK_HANDLER_EXIT(nRet)
#define A2DP_SYSVIEW_AUDIO_PROCESS_ENTER(len)
#define A2DP_SYSVIEW_AUDIO_PROCESS_EXIT()

#endif /* EVR_TRACING_A2DP */

#endif /* __A2DP_SYSVIEW_H__ */