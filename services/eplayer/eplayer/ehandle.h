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

#ifndef __EHANDLE_H__
#define __EHANDLE_H__

#include "esource.h"
#include "esink.h"
#include "emediainfo.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ep_handle_state {
    EP_HANDLE_ST_IDLE = 0,
    EP_HANDLE_ST_INUSE,
    EP_HANDLE_ST_MEDIA_INFO_READY,
    EP_HANDLE_ST_MEDIA_INFO_ERROR,
} ep_handle_state_t;

typedef struct ep_handle {
    ep_source_t *source;
    ep_sink_t *sink;
    ep_handle_state_t state;
    ep_media_info_t media_info;
    int index;
} ep_handle_t;

#ifdef __cplusplus
}
#endif


#endif // __EHANDLE_H__
