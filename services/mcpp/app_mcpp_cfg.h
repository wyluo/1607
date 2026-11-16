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
#ifndef __APP_MCPP_CFG_H__
#define __APP_MCPP_CFG_H__

#include "hal_trace.h"
#include "hal_location.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Custom configuration
 */

#define SCO_MODE (0)

/**
 * Framework debug configuration
 */

// #define _APP_MCPP_DEBUG
// #define MCPP_PROCESS_DEBUG
// #define MCPP_FRAMEWORK_DEBUG
// #define MCPP_SERVER_THREAD_DEBUG

#if defined(_APP_MCPP_DEBUG)
#define MCPP_LOG_D(str, ...)          TR_INFO(TR_MOD(MCPP), str, ##__VA_ARGS__)
#else
#define MCPP_LOG_D(str, ...)
#endif
#define MCPP_LOG_I(str, ...)          TR_INFO(TR_MOD(MCPP), str, ##__VA_ARGS__)

/**
 * Framework information configuration
 */

#define MCPP_MAX_USER_NUMBER                 (3)
#define MCPP_MAX_LOCK_NUMBER                 (3)
#define MCPP_COPROCESSOR_MAX_USER_NUMBER     (1)
#define MCPP_PCM_PARAMS_NUMBER               (3)
#define MCPP_MAX_CHANNEL_NUMBER              (14)
#define MCPP_RPC_CMD_PARAMS_NUMBER           (4)
#define MCPP_RPC_CMD_FLAG                    (0x01)
#define MCPP_IMMED_TYPE_FLAG                 (0x10)

/**
 * Default server process time ratio (T_calc / frame period) used by
 * mcpp_pcm_fifo_delay_calculate when out.proc_ratio is not configured (0).
 */
#ifndef MCPP_DEFAULT_PROC_RATIO
#define MCPP_DEFAULT_PROC_RATIO              (0.9f)
#endif

/**
 * Communication detection between client core and server core
 */

#ifdef APP_MCPP_BTH_CP_SUBSYS
#ifndef APP_MCPP_BTH_CP_SUBSYS_NO_RTOS
#error "If you want to use CP_SUBSYS as the dsp core, you must enable APP_MCPP_BTH_CP_SUBSYS_NO_RTOS!"
#endif
#endif

/**
 * Compilation check of the framework
 */

#if defined(MCPP_SRV_CORE_SIMPLE_COMPILATION) && defined(MCPP_CMD_SIMPLE_COMPILATION)
#error "You cannot enable MCPP_SRV_CORE_SIMPLE_COMPILATION and MCPP_CMD_SIMPLE_COMPILATION at the same time."
#endif

#if defined(MCPP_CMD_SIMPLE_COMPILATION) && !defined(APP_MCPP_SRV)
#error "You cannot use the MCPP framework in non-cross-core scenarios without enabling APP_MCPP_SRV."
#endif

#if defined(MCPP_SRV_CORE_SIMPLE_COMPILATION) && defined(MCPP_COPROCESSOR_FLAG)
#error "You cannot enable MCPP_SRV_CORE_SIMPLE_COMPILATION and MCPP_COPROCESSOR_FLAG at the same time."
#endif

#if defined(MCPP_COPROCESSOR_FLAG) && !defined(APP_MCPP_SRV)
#error "You cannot use the MCPP co-processor without enabling APP_MCPP_SRV."
#endif

#if defined(PCM_PROCESS_HEAP_USE_STATIC_BUFF) && defined(PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF)
#error "PCM_PROCESS_HEAP_USE_STATIC_BUFF and PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF are mutually exclusive"
#endif

/**
 * MCPP RAM Location Config
 */

#ifdef MCPP_COPROCESSOR_FLAG
#define MCPP_DATA_LOC             SRAM_DATA_LOC
#define MCPP_BSS_LOC              SRAM_BSS_LOC
#define MCPP_TEXT_LOC             SRAM_TEXT_LOC

#define MCPP_CP_DATA_LOC          CP_DATA_LOC
#define MCPP_CP_BSS_LOC           CP_BSS_LOC
#define MCPP_CP_TEXT_LOC          CP_TEXT_SRAM_LOC
#else
#define MCPP_DATA_LOC             SRAM_DATA_LOC
#define MCPP_BSS_LOC              SRAM_BSS_LOC
#define MCPP_TEXT_LOC
#endif

#ifdef __cplusplus
}
#endif

#endif
