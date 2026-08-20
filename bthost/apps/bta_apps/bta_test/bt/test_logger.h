/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __BES_BTA_TEST_LOGGER_H__
#define __BES_BTA_TEST_LOGGER_H__

#include "hal_trace.h"


#define CONCAT_TAG(ta, tb)      "[" ta "]" "[" tb "]"
#define PREFIX_TAG              "bta"
#define TAG_WITH_PREFIX(tag)    CONCAT_TAG(PREFIX_TAG, tag)
#define LOG_TAG     TAG_WITH_PREFIX(MODULE_TAG)

#define LOG_V(fmt, ...)  TRACE(0, "[V]" fmt, ##__VA_ARGS__)
#define LOG_D(fmt, ...)  TRACE(0, "[D]" fmt, ##__VA_ARGS__)
#define LOG_I(fmt, ...)  TRACE(0, "[I]" fmt, ##__VA_ARGS__)
#define LOG_W(fmt, ...)  TRACE(0, "[W]" fmt, ##__VA_ARGS__)
#define LOG_E(fmt, ...)  TRACE(0, "[E]" fmt, ##__VA_ARGS__)

#define DUMP8_I(buf, cnt) DUMP8("%02x ", buf, cnt)

#endif
