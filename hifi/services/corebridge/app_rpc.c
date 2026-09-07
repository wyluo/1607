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

#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"
#include "hal_timer.h"
#include "app_rpc.h"

#ifdef BTH_AS_MAIN_MCU
#include "rpc_bth_dsp.h"
#else
#include "rpc_m55_dsp.h"
#endif

int32_t app_rpc_send_data_no_rsp(enum RPC_CORE_T core, uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    switch (core)
    {
        case APP_RPC_CORE_BTH_M55:
            break;
        case APP_RPC_CORE_BTH_DSP:
#ifdef BTH_AS_MAIN_MCU
            rpc_bth_dsp_send_data_no_rsp(cmdcode, p_buff, length);
#endif
            break;
        case APP_RPC_CORE_DSP_M55:
#ifndef BTH_AS_MAIN_MCU
            rpc_m55_dsp_send_data_no_rsp(cmdcode, p_buff, length);
#endif
            break;
        default:
            break;
    }

    return 0;
}

int32_t app_rpc_send_data_waiting_rsp(enum RPC_CORE_T core, uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    switch (core)
    {
        case APP_RPC_CORE_BTH_M55:
            break;
        case APP_RPC_CORE_BTH_DSP:
#ifdef BTH_AS_MAIN_MCU
            rpc_bth_dsp_send_data_wait_rsp(cmdcode, p_buff, length);
#endif
            break;
        case APP_RPC_CORE_DSP_M55:
#ifndef BTH_AS_MAIN_MCU
            rpc_m55_dsp_send_data_wait_rsp(cmdcode, p_buff, length);
#endif
            break;
        default:
            break;
    }

    return 0;
}

int32_t app_rpc_send_cmd(enum RPC_CORE_T core, uint16_t cmd_code, uint8_t *p_buff, uint16_t length)
{
    switch (core)
    {
        case APP_RPC_CORE_BTH_M55:
            break;
        case APP_RPC_CORE_BTH_DSP:
#ifdef BTH_AS_MAIN_MCU
            rpc_bth_dsp_send_cmd(cmd_code, p_buff, length);
#endif
            break;
        case APP_RPC_CORE_DSP_M55:
#ifndef BTH_AS_MAIN_MCU
            rpc_m55_dsp_send_cmd(cmd_code, p_buff, length);
#endif
            break;
        default:
            break;
    }

   return 0;
}

int32_t app_rpc_send_cmd_rsp(enum RPC_CORE_T core, uint16_t rsp_code, uint8_t *p_buff, uint16_t length)
{
    switch (core)
    {
        case APP_RPC_CORE_BTH_M55:
            break;
        case APP_RPC_CORE_BTH_DSP:
#ifdef BTH_AS_MAIN_MCU
            rpc_bth_dsp_send_cmd_rsp(rsp_code, p_buff, length);
#endif
            break;
        case APP_RPC_CORE_DSP_M55:
#ifndef BTH_AS_MAIN_MCU
            rpc_m55_dsp_send_cmd_rsp(rsp_code, p_buff, length);
#endif
            break;
        default:
            break;
    }

   return 0;
}

void app_rpc_ctx_init(enum RPC_CORE_T core)
{
    switch (core)
    {
        case APP_RPC_CORE_BTH_M55:
            break;
        case APP_RPC_CORE_BTH_DSP:
#ifdef BTH_AS_MAIN_MCU
            rpc_bth_dsp_ctx_init();
#endif
            break;
        case APP_RPC_CORE_DSP_M55:
#ifndef BTH_AS_MAIN_MCU
            rpc_m55_dsp_ctx_init();
#endif
            break;
        default:
            break;
    }

    return;
}