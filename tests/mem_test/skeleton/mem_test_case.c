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
#include "hal_trace.h"
#include "mem_test_case.h"
#include "mem_test_case_import.h"

static bool mt_case_inited = false;
static uint32_t mt_case_num = 0;

void mtest_case_init(void)
{
    if (!mt_case_inited) {
        MTEST_CASE_INST_T **list = mt_inst_list;
        while (*list != NULL) {
            mt_case_num++;
            list++;
        }
        mt_case_inited = true;
        TRACE(0, "[%s]: mt_inst_list=%x, num=%d", __func__, (int)mt_inst_list, mt_case_num);
    }
}

void mtest_case_get(MTEST_CASE_INST_T ***list, uint32_t *num)
{
    if (!mt_case_inited) {
        mtest_case_init();
    }
    if (list) {
        *list = mt_inst_list;
    }
    if (num) {
        *num = mt_case_num;
    }
    if ((list!=NULL) && (num!=NULL)) {
        TRACE(1, "[%s]: list=%x, num=%d", __func__, (uint32_t)*list, *num);
    }
}

int mtest_case_run(MTEST_CASE_INST_T *inst)
{
    int ret = 0;

    if (inst) {
        if (inst->init) {
            inst->init(inst->arguments);
        }
        if (inst->entry) {
            ret = inst->entry(inst->arguments);
        }
    }
    return ret;
}

void mtest_case_dump(MTEST_CASE_INST_T *p)
{
    if (p) {
        TRACE(0, "[%s]: mod=%d, case=%d, errcode=%x, entry=%x, param=%x",
            p->name, p->mod, p->cid, p->ecode,
            (int)(p->entry), (int)(p->arguments));
    }
}

void mtest_case_dump_all(void)
{
    uint32_t i;

    if (!mt_case_inited) {
        mtest_case_init();
    }
    for (i = 0; i < mt_case_num; i++) {
        mtest_case_dump(mt_inst_list[i]);
    }
}

