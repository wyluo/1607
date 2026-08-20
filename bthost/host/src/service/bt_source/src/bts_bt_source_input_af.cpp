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
 * @brief xxx.
 *
 ****************************************************************************/
#if defined(BT_SOURCE)

/****************************** header include ********************************/
#include <stdint.h>

#include "bt_service.h"
#include "bthost_logger.h"

#include "bts_bt_src_if.h"

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/

/*****************************  type defination ********************************/
typedef struct
{
    uint8_t input_type;
} bts_bt_src_af_env_t;

/*****************************  variable defination *****************************/
static bts_bt_src_af_env_t bts_bt_src_af_env = {0};

/*****************************  function declaration ****************************/

int bts_bt_src_input_af_open(uint8_t input_type)
{
    bts_bt_src_af_env.input_type = input_type;
    return BT_SVC_ERROR_NO;
}

int bts_bt_src_input_af_close(void)
{
    return BT_SVC_ERROR_NO;
}

int bts_bt_src_input_af_stream(bool operate, uint8_t directiom)
{
    if (operate)
    {
        if ((directiom == BTS_BT_SRC_DIRECTION_TX) || (directiom == BTS_BT_SRC_DIRECTION_TX_RX))
        {
            bts_bt_src_stream_start(BTS_BT_SRC_DIRECTION_TX, NULL);
        }

        if ((directiom == BTS_BT_SRC_DIRECTION_RX) || (directiom == BTS_BT_SRC_DIRECTION_TX_RX))
        {
            bts_bt_src_stream_start(BTS_BT_SRC_DIRECTION_RX, NULL);
        }
    }
    else
    {
        if ((directiom == BTS_BT_SRC_DIRECTION_TX) || (directiom == BTS_BT_SRC_DIRECTION_TX_RX))
        {
            bts_bt_src_stream_stop(BTS_BT_SRC_DIRECTION_TX);
        }

        if ((directiom == BTS_BT_SRC_DIRECTION_RX) || (directiom == BTS_BT_SRC_DIRECTION_TX_RX))
        {
            bts_bt_src_stream_stop(BTS_BT_SRC_DIRECTION_RX);
        }
    }

    return BT_SVC_ERROR_NO;
}


static bts_bt_src_input_func_t bts_bt_src_input_af_list = 
{
    .open         = bts_bt_src_input_af_open,
    .close        = bts_bt_src_input_af_close,
    .stream_set   = bts_bt_src_input_af_stream,
};

void bts_bt_src_input_af_get(bts_bt_src_input_func_t** input)
{
    *input = &bts_bt_src_input_af_list;
}

#endif //BT_SOURCE