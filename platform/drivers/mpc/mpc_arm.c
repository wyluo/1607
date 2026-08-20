/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "mpc_arm.h"
#include "reg_mpc_arm.h"

void mpc_arm_config(uint32_t mpc_base, uint32_t mem_base, uint32_t mem_end, uint32_t s_base, uint32_t s_end)
{
    struct MPC_T * const mpc = (struct MPC_T *)mpc_base;
    uint32_t start, end;
    uint32_t block_size, block_num;
    uint32_t index, offset;
    uint32_t max_cnt, cnt;
    uint32_t mask;
    uint32_t i;

    if (s_base <= mem_base && mem_end <= s_end) {
        goto _exit;
    }

    block_size = GET_BITFIELD(mpc->BLK_CFG, MPC_BLK_CFG_BLK_SIZE);
    block_size = 1 << (5 + block_size);
    block_num = 32 * (mpc->BLK_MAX + 1);

    mpc->CTRL &= ~MPC_CTRL_INC_BLK_IDX;

    for (i = 0; i < 2; i++) {
        if (i == 0) {
            start = mem_base;
            end = MIN(mem_end, s_base);
        } else {
            start = MAX(mem_base, s_end);
            end = mem_end;
        }
        if (start >= end) {
            continue;
        }

        start = (start - mem_base) / block_size;
        end = (end - mem_base + block_size - 1) / block_size;
        ASSERT(end <= block_num, "%s: Bad end=%u block_num=%u", __func__, end, block_num);

        index = start / 32;
        offset = start % 32;
        do {
            max_cnt = 32 - offset;
            cnt = end - start;
            if (cnt > max_cnt) {
                cnt = max_cnt;
            }
            mask = ((1 << cnt) - 1) << offset;
            mpc->BLK_IDX = index;
            mpc->BLK_LUTN = mask;

            index++;
            offset = 0;
            start += cnt;
        } while (start < end);
    }

_exit:
    mask = MPC_CTRL_INC_BLK_IDX | MPC_CTRL_SEC_CFG_LOCK;
#if !(defined (__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE > 0U))
    mask |= MPC_CTRL_ERR_RESP;
#endif
    mpc->CTRL |= mask;
}
