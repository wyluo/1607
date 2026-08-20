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

#ifndef __EDECODER_H__
#define __EDECODER_H__

#include "ehandle.h"
#include "emediainfo.h"
#include "esource.h"
#include "esink.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ep_decoder;
typedef int (*ep_decoder_load_t)(struct ep_decoder *decoder);
typedef int (*ep_decoder_run_t)(struct ep_decoder *decoder);
typedef int (*ep_decoder_unload_t)(struct ep_decoder *decoder);

typedef struct ep_decoder {
    ep_media_format_t format;
    ep_source_t *source;
    ep_sink_t *sink;
    ep_decoder_load_t load;
    ep_decoder_run_t run;
    ep_decoder_unload_t unload;
} ep_decoder_t;

ep_decoder_t *ep_decoder_get_decoder(ep_handle_t *handle);

#ifdef __cplusplus
}
#endif


#endif // __EDECODER_H__
