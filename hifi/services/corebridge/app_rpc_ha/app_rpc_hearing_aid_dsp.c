/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "cmsis.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"
#include "app_rpc.h"
#include "ha_algo_dsp_rpc.h"

static void ha_init_cmd_received_handler(uint8_t* param, uint16_t len)
{
    ha_algo_dsp_rpc_init(param, len);
}

RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_HA_INIT_NO_RSP,
                            "BTH_DSP_TASK_CMD_HA_INIT_NO_RSP",
                            NULL,
                            ha_init_cmd_received_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);

static void ha_deinit_cmd_received_handler(uint8_t* param, uint16_t len)
{
    ha_algo_dsp_rpc_deinit(param, len);
}

RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_HA_DEINIT_NO_RSP,
                            "BTH_DSP_TASK_CMD_HA_DEINIT_NO_RSP",
                            NULL,
                            ha_deinit_cmd_received_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);

static void ha_capture_cmd_received_handler(uint8_t* param, uint16_t len)
{
    ha_algo_dsp_rpc_capture_process(param, len);
}

RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_HA_CAPTURE_NO_RSP,
                            "BTH_DSP_TASK_CMD_HA_CAPTURE_NO_RSP",
                            NULL,
                            ha_capture_cmd_received_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);

static void ha_playback_cmd_received_handler(uint8_t* param, uint16_t len)
{
    ha_algo_dsp_rpc_playback_process(param, len);
}

RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_HA_PLAYBACK_NO_RSP,
                            "BTH_DSP_TASK_CMD_HA_PLAYBACK_NO_RSP",
                            NULL,
                            ha_playback_cmd_received_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);