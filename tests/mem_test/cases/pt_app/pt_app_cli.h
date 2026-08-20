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
#ifndef __PT_APP_CLI_H__
#define __PT_APP_CLI_H__
#include "pt_app.h"
#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

enum PT_CLI_USER_T {
    PT_CLI_USER_MTEST    = (1<<0),
    PT_CLI_USER_KEY      = (1<<1),
    PT_CLI_USER_TERMINAL = (1<<2),
    PT_CLI_USER_AT       = (1<<3),
    PT_CLI_USER_WORK     = (1<<4),

    PT_CLI_USER_ALL      = 0xFF,
};

enum PT_WORK_RET_T {
    PT_WORK_RET_SUCCESS,
    PT_WORK_RET_ERROR,
    PT_WORK_RET_CONTINUE
};

typedef void *pt_work_param_t;
typedef enum PT_WORK_RET_T (*pt_work_entry_t)(pt_work_param_t *param);
typedef void (*pt_work_exit_t)(enum PT_WORK_RET_T ret);

typedef struct {
    pt_work_entry_t entry;
    pt_work_param_t param;
    pt_work_exit_t exit;
} pt_work_t;

void pt_work_queue_init(void);

int pt_work_enqueue(pt_work_t *work);

int pt_work_dequeue(pt_work_t *work);

pt_work_t *pt_work_queue_touch(void);

int pt_work_get_r_idx(void);

void pt_cli_request(enum PT_CLI_USER_T user);

void pt_cli_release(enum PT_CLI_USER_T user);

int  pt_cli_boot(void *arguments);

bool pt_cli_get_test_result(struct PT_RESULT_T *res);

#ifdef __cplusplus
}
#endif

#endif
