/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifndef WIFI_P2P_DEBUG_H
#define WIFI_P2P_DEBUG_H

#include "hal_trace.h"

#define WIFI_P2P_MAIN_DEBUG                            1
#define WIFI_P2P_SEARCH_DEBUG                          0
#define WIFI_P2P_INFO_DEBUG                            0
#define WIFI_P2P_GO_DEBUG                              0
#define WIFI_P2P_GC_DEBUG                              0
#define WIFI_P2P_EVENT_DEBUG                           0
#define WIFI_P2P_CFG_DEBUG                             0
#define WIFI_P2P_CONN_DEBUG                            0
#define WIFI_P2P_CMD_DEBUG                             0

#define WIFI_P2P_TRACE_PREFIX                          "P2P SRV "

#define WIFI_P2P_TRACE(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)

#if WIFI_P2P_MAIN_DEBUG
#define WIFI_P2P_MAIN_DBG(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_MAIN_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_SEARCH_DEBUG
#define WIFI_P2P_SEARCH_DBG(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_SEARCH_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_INFO_DEBUG
#define WIFI_P2P_INFO_DBG(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_INFO_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_GO_DEBUG
#define WIFI_P2P_GO_DBG(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_GO_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_GC_DEBUG
#define WIFI_P2P_GC_DBG(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_GC_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_EVENT_DEBUG
#define WIFI_P2P_EVENT_DBG(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_EVENT_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_CFG_DEBUG
#define WIFI_P2P_CFG_DBG(format, arg...) TRACE(0, WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_CFG_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_CONN_DEBUG
#define WIFI_P2P_CONN_DBG(format, arg...) TRACE(0,WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_CONN_DBG(...) do {} while (0)
#endif
#if WIFI_P2P_CMD_DEBUG
#define WIFI_P2P_CMD_DBG(format, arg...) TRACE(0,WIFI_P2P_TRACE_PREFIX format, ## arg)
#else
#define WIFI_P2P_CMD_DBG(...) do {} while (0)
#endif

#endif /* WIFI_P2P_DEBUG_H */
