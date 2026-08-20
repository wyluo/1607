/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.02.14         v1.0
 *
 ****************************************************************************/
#ifndef __ACTIVITY_MANAGER_DEBUG_H__
#define __ACTIVITY_MANAGER_DEBUG_H__

#include "hal_trace.h"

#define ACTIVITY_MODULE_TRACE_ENABLE

#define MODULE_TRACE_LEVEL  TR_LEVEL_DEBUG

#define MODULE_PREFIX   "ACT_MGR:"

#ifdef __cplusplus
extern "C"{
#endif

#ifdef ACTIVITY_MODULE_TRACE_ENABLE
#define LOG_V(str, ...)     if (MODULE_TRACE_LEVEL >= TR_LEVEL_VERBOSE) TRACE(0, MODULE_PREFIX str, ##__VA_ARGS__)
#define LOG_D(str, ...)     if (MODULE_TRACE_LEVEL >= TR_LEVEL_DEBUG)   TRACE(0, MODULE_PREFIX str, ##__VA_ARGS__)
#define LOG_I(str, ...)     if (MODULE_TRACE_LEVEL >= TR_LEVEL_INFO)    TRACE(0, MODULE_PREFIX str, ##__VA_ARGS__)
#define LOG_W(str, ...)     if (MODULE_TRACE_LEVEL >= TR_LEVEL_WARN)    TRACE(0, MODULE_PREFIX str, ##__VA_ARGS__)
#define LOG_E(str, ...)     if (MODULE_TRACE_LEVEL >= TR_LEVEL_ERROR)   TRACE(0, MODULE_PREFIX str, ##__VA_ARGS__)
#define LOG_IMM(str, ...)   TR_INFO(TR_ATTR_IMM, str, ##__VA_ARGS__)
#else
#define LOG_V(str, ...)
#define LOG_D(str, ...)
#define LOG_I(str, ...)
#define LOG_W(str, ...)
#define LOG_E(str, ...)
#define LOG_IMM(str, ...)
#endif

#ifdef __cplusplus
}
#endif

#endif /*__ACTIVITY_MANAGER_DEBUG_H__ */
