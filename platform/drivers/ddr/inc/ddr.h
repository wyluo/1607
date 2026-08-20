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

#ifndef __DDR_H
#define __DDR_H

#include "pmu.h"
#include "mipiphy.h"
#include "reg_ddrc_add.h"
#include "reg_ddrc.h"
#include "reg_ddr_ana.h"
#include "reg_ddr_phy.h"
#include "ddr_timing.h"
#include "ddr_debug.h"

typedef void (*DDR_INIT_T)(void);
typedef void (*DDR_SLEEP_T)(void);
typedef void (*DDR_WAKEUP_T)(void);

struct DDR_INFO_T {
    char* manufacturers;
    char* type;
    uint32_t capacity_mb;
};

enum MX_STATE_T {
    MX_STATE_IDLE       = 0,
    MX_STATE_OTHER      = 1,
};

enum DDR_DIRECT_CMD_T {
    DIRECT_CMD_NOP                     = 0,
    DIRECT_CMD_MRS                     = 1,
    DIRECT_CMD_PRECHARGEALL            = 2,
    DIRECT_CMD_AUTOREFRESH             = 3,
    DIRECT_CMD_SELFREFRESH_ENTRY       = 4,
    DIRECT_CMD_ZQC                     = 5,
    DIRECT_CMD_MRR                     = 6,
    DIRECT_CMD_POWERDOWN_ENTRY         = 7,
    DIRECT_CMD_DEEP_POWERDOWN_ENTRY    = 8,
    //to support lpddr4 mpc command
    DIRECT_CMD_MPC_ZQCL                = 9,
    DIRECT_CMD_MPC_RDFIFO              = 10,
    DIRECT_CMD_MPC_RDDQC               = 11,
    DIRECT_CMD_MPC_WRFIFO              = 12,
    DIRECT_CMD_MPC_STTDQSOSC           = 13,
    DIRECT_CMD_MPC_STPDQSOSC           = 15,
    DIRECT_CMD_CKE_HIGH                = DIRECT_CMD_MPC_STPDQSOSC,
    DIRECT_CMD_CKE_LOW                 = 16,
    DIRECT_CMD_MPC_NOP                 = 17,
    DIRECT_CMD_GLB_RST                 = 18, //for psram
    DIRECT_CMD_STR_CLK                 = 19, //for psram
    DIRECT_CMD_STP_CLK                 = 20, //for psram
    DIRECT_CMD_SELFREFRESH_EXIT        = 24,
    DIRECT_CMD_DES                     = 30,
    DIRECT_CMD_LOOPBACK                = 31
};

enum DDR_MC_FSM_STATE_T{
    DDR_MC_FSM_STATE_CONFIG = 0,
    DDR_MC_FSM_STATE_LP     = 1,
    DDR_MC_FSM_STATE_PAUSED = 2,
    DDR_MC_FSM_STATE_READY  = 3
};

enum DDR_MC_FSM_CMD {
    DDR_MC_FSM_CONFIG       = 0,
    DDR_MC_FSM_SLEEP        = 1,
    DDR_MC_FSM_PAUSE        = 2,
    DDR_MC_FSM_GO           = 3,
    DDR_MC_FSM_INVALIDATE   = 4
};

enum DDR_MEM_STATE_T {
    DDR_MEM_STATE_STANDBY       = 0,
    DDR_MEM_STATE_DPD           = 1,
    DDR_MEM_STATE_IDLE          = 2,
    DDR_MEM_STATE_SELF_REFRESH  = 3,
    DDR_MEM_STATE_READING       = 4,
    DDR_MEM_STATE_POWER_DOWN    = 5,
    DDR_MEM_STATE_WRITING       = 6
};

enum DDR_MEMORY_WIDTH_T {
    DDR_MEMORY_WIDTH_BITS_256   = 0,
    DDR_MEMORY_WIDTH_BITS_64    = 2,
    DDR_MEMORY_WIDTH_BITS_128   = 3
};

enum DDR_MEMORY_BURST_T {
    DDR_MEMORY_BURST_LEN_1     = 0,
    DDR_MEMORY_BURST_LEN_2     = 1,
    DDR_MEMORY_BURST_LEN_4     = 2,
    DDR_MEMORY_BURST_LEN_8     = 3,
    DDR_MEMORY_BURST_LEN_16    = 4
};

enum DDR_MEMORY_BOUNDARY_T {
    DDR_MEMORY_BOUNDARY_N1  = 0,
    DDR_MEMORY_BOUNDARY_N2  = 1,
    DDR_MEMORY_BOUNDARY_N4  = 2,
    DDR_MEMORY_BOUNDARY_N8  = 3
};

enum DDR_MEMORY_COLUMN_BITS_T {
    DDR_MEMORY_COLUMN_BITS_8    = 0,
    DDR_MEMORY_COLUMN_BITS_9    = 1,
    DDR_MEMORY_COLUMN_BITS_10   = 2,
    DDR_MEMORY_COLUMN_BITS_11   = 3,
    DDR_MEMORY_COLUMN_BITS_12   = 4
};

enum DDR_MEMORY_ROW_BITS_T {
    DDR_MEMORY_ROW_BITS_11  =   0,
    DDR_MEMORY_ROW_BITS_12  =   1,
    DDR_MEMORY_ROW_BITS_13  =   2,
    DDR_MEMORY_ROW_BITS_14  =   3,
    DDR_MEMORY_ROW_BITS_15  =   4,
    DDR_MEMORY_ROW_BITS_16  =   5,
    DDR_MEMORY_ROW_BITS_17  =   6
};

enum DDR_MEMORY_BANK_BITS_T {
    DDR_MEMORY_BANK_BITS_0  = 0,
    // DDR_MEMORY_BANK_BITS_1  = 1,
    DDR_MEMORY_BANK_BITS_2  = 2,
    DDR_MEMORY_BANK_BITS_3  = 3
};

enum DDR_MEMORY_CHIPS_T {
    DDR_MEMORY_CHIPS_1 = 0,
    DDR_MEMORY_CHIPS_2 = 1
};

enum DDR_MEMORY_CHANNEL_T {
    DDR_MEMORY_CHANNEL_1 = 0,
    DDR_MEMORY_CHANNEL_2 = 1
};

enum DDR_MEMORY_ADDRESS_DECODE_T {
    DDR_MEMORY_ADDRESS_DECODE_IRB = 0,
    DDR_MEMORY_ADDRESS_DECODE_RIB = 1,
    DDR_MEMORY_ADDRESS_DECODE_BRI = 2,
    DDR_MEMORY_ADDRESS_DECODE_RBI = 3
};


enum DDR_MEMORY_STRIPE_DECODE_BYTES_T {
    DDR_MEMORY_STRIPE_DECODE_BYTES_4K   = 0,
    DDR_MEMORY_STRIPE_DECODE_BYTES_2K   = 1,
    DDR_MEMORY_STRIPE_DECODE_BYTES_1K   = 2,
    DDR_MEMORY_STRIPE_DECODE_BYTES_512  = 3,
    DDR_MEMORY_STRIPE_DECODE_BYTES_256  = 4,
    DDR_MEMORY_STRIPE_DECODE_BYTES_128  = 5,
    DDR_MEMORY_STRIPE_DECODE_BYTES_64   = 6,
    DDR_MEMORY_STRIPE_DECODE_BYTES_32   = 7
};

#define MEMORY_WIDTH    /// ? 128
#define MEMORY_BURST    /// ? 1 -- BL16
#define COlUMN_BITS     //  10
#define ROW_BITS        // 14
#define CHIP_BITS       // 0
#define BANK_NUMS       // 8
#define CHANNEL_NUM     // 0
#define ADDRESS_DECODE  /// ? ==2
#define STRIPE_DECODE   /// ? ==3

struct DDR_T {
    struct DDR_INFO_T info;
    DDR_INIT_T init;
    DDR_SLEEP_T sleep;
    DDR_WAKEUP_T wakeup;
};

extern struct DDR_T ddr;

void ddr_drivers_register(void);

int func_find_bubble(uint32_t v32);

int func_find_boundary_l(uint32_t v32);

int func_find_boundary_r(uint32_t v32);

int func_find_boundary_r_l(uint32_t v32);

int func_find_boundary_l_r(uint32_t v32);

int func_find_center(uint32_t v32);

void ddr_init(void);

#endif /* __DDR_H */
