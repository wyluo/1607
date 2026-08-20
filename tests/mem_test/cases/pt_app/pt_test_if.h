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
#ifndef __PT_TEST_H__
#define __PT_TEST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "mem_tc.h"

enum PT_CMD_T {
    PT_CMD_PING           = 0x01,
    PT_CMD_TEST_SETUP     = 0x02,
    PT_CMD_TEST_GO        = 0x03,
    PT_CMD_BT_TEST_START  = 0x04,
    PT_CMD_MEM_TEST_START = 0x05,
    PT_CMD_TEST_STALL     = 0x06,

    PT_CMD_TEST_DONE      = 0x13,
    PT_CMD_BT_TEST_DONE   = 0x14,
    PT_CMD_MEM_TEST_DONE  = 0x15,

};

enum PT_TEST_CASE_T {
    PT_BT_TEST,
    PT_MEM_TEST,

    PT_TEST_CASE_QTY
};

typedef void (*PT_TEST_DONE_CB_T)(uint32_t case_id, uint32_t result, uint8_t *log_data, uint32_t log_size);

typedef uint32_t (*PT_TEST_EXEC_CB_T)(void *arg);

typedef struct {
    uint32_t addr;
    uint32_t val;
    uint32_t patt;
} mem_test_info_t;

typedef struct {
    uint32_t mem_addr;
    uint32_t mem_size;
} mem_test_cfg_t;

typedef struct {
    int retval;
    uint32_t result;
    mem_test_cfg_t cfg;
    mem_test_info_t err;
} mem_test_log_t;

typedef struct {
    int retval;
    uint32_t result;
} bt_test_log_t ;

struct PT_TEST_INST_T {
    uint32_t id;
    uint32_t result;
    bool ongoing;
    bool done;
    PT_TEST_DONE_CB_T done_cb;
    PT_TEST_EXEC_CB_T exec_cb;
    uint32_t log_size;
    uint8_t log_buff[64];
};

const char *pt_cmd_to_string(uint32_t cmd);

void rpc_pipe_get_delay_param(enum PT_CMD_T cmd, uint32_t *pdly, uint32_t *pcnt, uint8_t *pwait);

void pt_test_init(enum PT_TEST_CASE_T id);

void *pt_test_get_log(enum PT_TEST_CASE_T id, uint32_t *log_size);

void pt_test_print_log(enum PT_TEST_CASE_T id, uint8_t *log, uint32_t log_size);

#ifdef __cplusplus
}
#endif

#endif
