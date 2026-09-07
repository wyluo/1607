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
#include "cmsis.h"
#include "plat_types.h"
#include "mcx_ipc_node.h"

#ifdef MCX_IPC_BTH_HIFI
#include "dsp_hifi4_ipc.h"
#endif

#ifdef MCX_IPC_M55_HIFI
#include "dsp_hifi4_ipc.h"
#endif

bool mcx_ipc_node_is_opened(mcx_node_id_t node)
{
    return false;
}

bool mcx_ipc_node_is_running(mcx_node_id_t node)
{
    return false;
}

mcx_status_t mcx_ipc_node_open(mcx_node_id_t node)
{
    ASSERT(0, "[%s]:node:%d is error", __func__, node);

    return MCX_OK;
}

mcx_status_t mcx_ipc_node_close(mcx_node_id_t node)
{
    ASSERT(0, "[%s]:node:%d is error", __func__, node);

    return MCX_OK;
}

int mcx_ipc_node_send(mcx_node_id_t node, uint8_t *data, uint32_t len)
{
    int ret = 0;
#ifdef MCX_IPC_BTH_HIFI
    if (node == MCX_NODE_BTH) {
        ret = dsp_hifi4_send(data, len);
    } else
#endif
#ifdef MCX_IPC_M55_HIFI
    if (node == MCX_NODE_M55) {
        ret = dsp_hifi4_send(data, len);
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }

    return ret;
}


