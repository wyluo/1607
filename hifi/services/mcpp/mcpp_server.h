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
#ifndef __MCPP_SERVER_H__
#define __MCPP_SERVER_H__

#include <plat_types.h>
#include "app_mcpp_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef APP_MCPP_SRV
int32_t mcpp_srv_stream_open(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len);

int32_t mcpp_srv_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index);

int32_t mcpp_srv_stream_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len);

int32_t mcpp_srv_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len);

int32_t mcpp_srv_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type);
#else
static inline int32_t mcpp_srv_stream_open(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len) { return 0; };

static inline int32_t mcpp_srv_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index) { return 0; };

static inline int32_t mcpp_srv_stream_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len) { return 0; };

static inline int32_t mcpp_srv_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len) { return 0; };

static inline int32_t mcpp_srv_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type) { return 0; };
#endif

#ifdef __cplusplus
}
#endif

#endif
