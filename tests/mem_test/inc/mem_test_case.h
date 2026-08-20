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
#ifndef __MEM_TEST_CASE_H__
#define __MEM_TEST_CASE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "plat_types.h"
#include "mem_test_case_def.h"

typedef int (*MTEST_CASE_ENTRY_T)(void *arguments);
typedef int (*MTEST_CASE_INIT_T)(void *arguments);

typedef struct {
    const char *name;
    enum MTEST_MODULE_T mod;
    enum MTEST_CASE_T cid;
    enum MTEST_ERRCODE_T ecode;
    MTEST_CASE_ENTRY_T entry;
    MTEST_CASE_INIT_T init;
    void *arguments;
} MTEST_CASE_INST_T;

#define MTEST_CASE_DEF(_inst, _name, _mod, _case, _errcode, _entry, _init, _arguments) \
    MTEST_CASE_INST_T _inst = { \
        .name = (_name), \
        .mod = (_mod), \
        .cid = (_case), \
        .ecode = (_errcode), \
        .entry = (_entry), \
        .init = (_init), \
        .arguments = (void *)(_arguments)};


void mtest_case_init(void);

void mtest_case_get(MTEST_CASE_INST_T ***list, uint32_t *num);

int mtest_case_run(MTEST_CASE_INST_T *inst);

void mtest_case_dump(MTEST_CASE_INST_T *inst);

void mtest_case_dump_list(void);

#ifdef __cplusplus
}
#endif

#endif
