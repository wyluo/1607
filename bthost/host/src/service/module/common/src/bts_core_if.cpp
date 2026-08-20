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
 ****************************************************************************/

#include "bts_core_if.h"
#include "bts_core_conn.h"
#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_ctrl_thread.h"
#include "bts_tws_api.h"
#endif
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "bts_ibrt_conn.h"
#endif

int tws_ctrl_send_cmd(uint32_t cmd_code, uint8_t *p_buff, uint16_t length)
{
#if BT_SVC_MODULE_TWS_ENABLED
    return bts_tws_ctrl_send_cmd(cmd_code, p_buff, length);
#else
    return 0;
#endif
}

int tws_ctrl_send_rsp(uint16_t rsp_code, uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
#if BT_SVC_MODULE_TWS_ENABLED
    return bts_tws_ctrl_send_rsp(rsp_code, rsp_seq, p_buff, length);
#else
    return 0;
#endif
}

void tws_ctrl_free_cmd(uint32_t cmd_code)
{
#if BT_SVC_MODULE_TWS_ENABLED
    bts_tws_ctrl_free_cmd(cmd_code);
#endif
}

void bts_core_start_boost_freq()
{
    app_tws_ibrt_start_boost_freq();
}

void bts_core_stop_boost_freq(uint8_t extraDelay)
{
    app_tws_ibrt_stop_boost_freq(extraDelay);
}
