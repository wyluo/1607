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

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "ecomm_utils.h"
#include "eplatform_list.h"
#include "ecomm_pack.h"
#include "ecomm.h"

#define CASE_ENUM(e) case e: return "["#e"]"; break;

const char *ecomm_channel_event_2_str(ecomm_channel_event_t event)
{
    switch (event) {
        CASE_ENUM(ECOMM_CHANNEL_EVENT_NONE);
        CASE_ENUM(ECOMM_CHANNEL_EVENT_SEND_DONE);
        CASE_ENUM(ECOMM_CHANNEL_EVENT_RECV_INDICATE);
        CASE_ENUM(ECOMM_CHANNEL_EVENT_FLOW_CONTROL_UPDATE);
    }

    return "[]";
}

int ecomm_init_channels(ecomm_t *ecomm)
{
    int i = 0;
    for (i = 0; i < ECOMM_CFG_CHANNEL_QTY; ++i) {
        ecomm->channels[i].cb = NULL;
        ecomm->channels[i].state = ECOMM_CHANNEL_STATE_IDLE;
    }
    return 0;
}

ecomm_channel_t *ecomm_get_channel(ecomm_t *ecomm, ecomm_channel_num_t channel_num)
{
    if (ecomm->channels[channel_num].state == ECOMM_CHANNEL_STATE_INUSE)
        return &ecomm->channels[channel_num];

    return NULL;
}

int ecomm_register_channel(ecomm_t *ecomm, ecomm_channel_num_t channel_num, ecomm_channel_callback_t cb, void *channel_data)
{
    ecomm->channels[channel_num].cb = cb;
    ecomm->channels[channel_num].channel_data = channel_data;
    ecomm->channels[channel_num].state = ECOMM_CHANNEL_STATE_INUSE;

	return 0;
}

int ecomm_unregister_channel(ecomm_t *ecomm, ecomm_channel_num_t channel_num)
{
    ecomm->channels[channel_num].state = ECOMM_CHANNEL_STATE_IDLE;
	return 0;
}
