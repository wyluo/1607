/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __PT_APP_H__
#define __PT_APP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"
#include "stdint.h"
#include "pt_test_if.h"

enum PT_CORE_T {
    PT_CORE_SENS,
    PT_CORE_BTH,
    PT_CORE_DSP_CP,
    PT_CORE_SYS,
    PT_CORE_BTC,

    PT_CORE_QTY
};

enum PT_STATE_T {
    STATE_NULL       = (0<<0),
    STATE_OPEN_CLOSE = (1<<1),
    STATE_START_STOP = (1<<2),

    PT_STATE_QTY
};

struct PT_RESULT_T {
    bool finish;
    uint32_t id;
    uint32_t state;
    uint32_t error;
};

int pt_open(enum PT_CORE_T core);

int pt_close(enum PT_CORE_T core);

int pt_ping(enum PT_CORE_T core);

bool pt_core_is_connected(enum PT_CORE_T core);

int pt_setup_test(enum PT_CORE_T core, enum PT_TEST_CASE_T case_id,
    PT_TEST_EXEC_CB_T exec_cb, PT_TEST_DONE_CB_T done_cb);

int pt_start_test(enum PT_CORE_T core, enum PT_TEST_CASE_T case_id);

int pt_stop_test(enum PT_CORE_T core, enum PT_TEST_CASE_T case_id);

void pt_loop(enum PT_CORE_T core);

int pt_app_entry(void *arguments);

bool pt_get_test_result(struct PT_RESULT_T *res);

#ifdef __cplusplus
}
#endif

#endif
