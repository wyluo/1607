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
#include "hal_timer.h"
#include "plat_types.h"
#include "mcpp_core.h"
#include "mcpp_common.h"
#ifdef APP_MCPP_BTH_CP
#include "cmsis_os.h"
#include "cp_accel.h"
#include "norflash_api.h"
#endif
#ifndef MCPP_CMD_SIMPLE_COMPILATION
#include "mcpp_cmd.h"
#include "mcx.h"
#endif

#if defined(APP_MCPP_CLI_BTH)
const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_BTH;
#elif defined(APP_MCPP_CLI_M55)
const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_M55;
#elif defined(APP_MCPP_CLI_HIFI)
const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_HIFI;
#elif defined(APP_MCPP_CLI_SENS)
const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_SENS;
#elif defined(APP_MCPP_CLI_CP_SUBSYS)
const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_CP_SUBSYS;
#elif defined(APP_MCPP_CLI_CP_SUBSYS1)
const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_CP_SUBSYS1;
#elif defined(APP_MCPP_CLI_CP_SUBSYS2)
const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_CP_SUBSYS2;
#else
#error "APP_MCPP_CLI_<NAME> not defined. Check APP_MCPP_CLI in build config."
#endif

bool mcpp_target_core_is_coprocessor(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_BTH_CP
    if (server == APP_MCPP_CORE_CP) {
        return true;
    }
#endif
    return false;
}

#ifdef APP_MCPP_BTH_CP
extern const struct cp_task_desc task_desc_mcpp;

static void mcpp_srv_core_cp_init(void)
{
    cp_accel_init();
    norflash_api_flush_disable(NORFLASH_API_USER_CP, (uint32_t)cp_accel_init_done, false);
    cp_accel_open(CP_TASK_MCPP, &task_desc_mcpp);
}

static void mcpp_srv_core_cp_deinit(void)
{
    cp_accel_close(CP_TASK_MCPP);
}

static bool mcpp_srv_core_cp_inited(void)
{
    bool cp_inited = cp_accel_init_done();
    if (cp_inited) {
        norflash_api_flush_enable(NORFLASH_API_USER_CP);
    }
    return cp_inited;
}
#endif

static int32_t mcpp_core_open_coprocessor(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_BTH_CP
    if (server == APP_MCPP_CORE_CP) {
        mcpp_srv_core_cp_init();
        return 0;
    }
#endif
    return -1;
}

static POSSIBLY_UNUSED bool mcpp_core_coprocessor_is_opened(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_BTH_CP
    if (server == APP_MCPP_CORE_CP) {
        return mcpp_srv_core_cp_inited();
    }
#endif
    return false;
}

static void mcpp_core_wait_coprocessor_opened(APP_MCPP_CORE_T server, uint32_t timeout_ms)
{
#ifdef APP_MCPP_BTH_CP
    uint32_t wait_cnt = 0;
    if (server == APP_MCPP_CORE_CP) {
        while (mcpp_core_coprocessor_is_opened(server) == false) {
            hal_sys_timer_delay_us(1000);
            if (wait_cnt++ > timeout_ms) {
                ASSERT(0, "%s: server core is hung, core:%d", __func__, server);
            }
        }
    }
#endif
}

static int32_t mcpp_core_close_coprocessor(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_BTH_CP
    if (server == APP_MCPP_CORE_CP) {
        mcpp_srv_core_cp_deinit();
        return 0;
    }
#endif
    return -1;
}

#ifndef MCPP_CMD_SIMPLE_COMPILATION
static mcx_type_t g_mcpp_type;
static bool g_mcpp_type_allocated;

mcx_node_id_t mcpp_core_to_mcx_node(APP_MCPP_CORE_T core)
{
    switch (core) {
        case APP_MCPP_CORE_BTH:
            return MCX_NODE_BTH;
        case APP_MCPP_CORE_M55:
            return MCX_NODE_M55;
        case APP_MCPP_CORE_HIFI:
            return MCX_NODE_HIFI;
        case APP_MCPP_CORE_SENS:
            return MCX_NODE_SENS;
        case APP_MCPP_CORE_CP_SUBSYS:
            return MCX_NODE_CP_SUBSYS;
        case APP_MCPP_CORE_CP_SUBSYS1:
            return MCX_NODE_CP_SUBSYS1;
        case APP_MCPP_CORE_CP_SUBSYS2:
            return MCX_NODE_CP_SUBSYS2;
        default:
            return MCX_NODE_NULL;
    }
}

mcx_type_t mcpp_get_mcx_type(void)
{
    return g_mcpp_type;
}

void mcpp_mcx_setup(void)
{
    mcx_init();

    if (!g_mcpp_type_allocated) {
        mcx_status_t status = MCX_OK;
        mcx_type_t type = 0;

        mcx_type_alloc("mcpp", &type, &status);
        if (status == MCX_OK) {
            g_mcpp_type = type;
            g_mcpp_type_allocated = true;
        } else {
            MCPP_LOG_I("[%s] mcx_type_alloc(\"mcpp\") fail st:%d", __func__, status);
        }
    }
}

mcx_endpoint_t mcpp_core_get_peer_endpoint(APP_MCPP_CORE_T peer)
{
    mcx_status_t st = MCX_OK;
    mcx_endpoint_t ep = mcx_endpoint_get(mcpp_core_to_mcx_node(peer),
                                         mcpp_get_mcx_type(), &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] endpoint_get fail peer:%d st:%d", __func__, peer, st);
        return MCX_ENDPOINT_NULL;
    }
    return ep;
}
#endif

int32_t mcpp_core_open_peer(APP_MCPP_CORE_T peer)
{
    if (mcpp_target_core_is_coprocessor(peer)) {
        return mcpp_core_open_coprocessor(peer);
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    mcx_endpoint_t ep = mcpp_core_get_peer_endpoint(peer);
    if (ep == MCX_ENDPOINT_NULL) {
        return MCX_ERR_INVALID_PARAM;
    }

    mcx_status_t st = MCX_OK;
#ifndef MCPP_DSP_CORE
    /* Main core registers recv before opening. DSP cores register at init. */
    mcpp_cmd_register_recv(ep);
#endif
    mcx_open(ep, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] open fail peer:%d st:%d", __func__, peer, st);
    }
    return st;
#else
    return 0;
#endif
}

int32_t mcpp_core_close_peer(APP_MCPP_CORE_T peer)
{
    if (mcpp_target_core_is_coprocessor(peer)) {
        return mcpp_core_close_coprocessor(peer);
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    mcx_endpoint_t ep = mcpp_core_get_peer_endpoint(peer);
    if (ep == MCX_ENDPOINT_NULL) {
        return MCX_ERR_INVALID_PARAM;
    }

    mcx_status_t st = MCX_OK;
    mcx_close(ep, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] close fail peer:%d st:%d", __func__, peer, st);
    }
    return st;
#else
    return 0;
#endif
}

void mcpp_core_wait_peer_opened(APP_MCPP_CORE_T peer, uint32_t timeout_ms)
{
    if (mcpp_target_core_is_coprocessor(peer)) {
        mcpp_core_wait_coprocessor_opened(peer, timeout_ms);
        return;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    mcx_endpoint_t ep = mcpp_core_get_peer_endpoint(peer);
    if (ep == MCX_ENDPOINT_NULL) {
        ASSERT(0, "%s: server core is hung, core:%d, st:%d", __func__, peer, MCX_ERR_INVALID_PARAM);
    }

    mcx_status_t st = MCX_OK;
    mcx_wait_opened(ep, timeout_ms, &st);
    if (st != MCX_OK) {
        ASSERT(0, "%s: server core is hung, core:%d, st:%d", __func__, peer, st);
    }
#endif
}
