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
#include <stdio.h>
#include <stdlib.h>
#include "eplatform.h"
#include "eplayer.h"
#include "edecode.h"
#include "edecoder.h"

#include "decoder_dump.h"
#include "decoder_mp3.h"

static ep_decoder_t *decoders[] = {
    &ep_decoder_dump,
    &ep_decoder_mp3,
    NULL,
};

ep_decoder_t *ep_decoder_get_decoder(ep_handle_t *handle)
{
    int i = 0;
    ep_decoder_t *decoder = NULL;

    while (decoders[i] != NULL) {
        decoder = decoders[i];
        if (handle->media_info.format == decoder->format)
            return decoder;
        ++i;
    }

    return NULL;
}
