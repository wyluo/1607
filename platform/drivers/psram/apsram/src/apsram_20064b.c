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
#if APSRAM_ENABLE

#include "plat_types.h"
#include "hal_location.h"
#include "apsram_drv.h"

#ifdef APSRAM_X128_MODE
#define T_REFI                              975
#define T_RFC                               3 * T_RRD_REF
#ifdef APSRAM_256M_MODE
#define T_RRD_REF                           20
#elif defined(APSRAM_128M_MODE)
#define T_RRD_REF                           16
#else
#define T_RRD_REF                           12
#endif //APSRAM_256M_MODE
#else
#define T_REFI                              487.5
#define T_RFC                               7 * T_RRD_REF
#ifdef APSRAM_256M_MODE
#define T_RRD_REF                           10
#elif defined(APSRAM_128M_MODE)
#define T_RRD_REF                           8
#elif defined(APSRAM_64M_MODE)
#define T_RRD_REF                           6
#else
#define T_RRD_REF                           4
#endif //APSRAM_256M_MODE
#endif //APSRAM_X128_MODE

APSRAM_DEVICE_VAR_LOC struct APSRAM_DDRV_CFG_T apsram_ddrv_cfg[] = {
    {.size               = 32,
    .ddrv_lyr08          = 0x2d909484,
    .ddrv_lyr20          = 0x0000007d,
    .ddrv_cap            = 0,
    }, {
    .size                = 64,
    .ddrv_lyr08          = 0x3d909484,
    .ddrv_lyr20          = 0x0000007d,
    .ddrv_cap            = 1,
    }, {
    .size                = 128,
    .ddrv_lyr08          = 0x4d909484,
    .ddrv_lyr20          = 0x000000fa,
    .ddrv_cap            = 2,
    }, {
    .size                = 256,
    .ddrv_lyr08          = 0x5d909484,
    .ddrv_lyr20          = 0x000001f4,
    .ddrv_cap            = 3,
    }
};

SRAM_DATA_LOC struct APSRAM_DEVICE_CFG_T apsram_device_64b_cfg = {
    .repair              = 3,          // 3:close, 0:open
    .crc_val             = 0x03410000,
    .turn_on_soft        = 0x20400,
    .ddrv_cfg            = apsram_ddrv_cfg,
    .ddrv_count          = ARRAY_SIZE(apsram_ddrv_cfg),
};

APSRAM_DEVICE_VAR_LOC struct APSRAM_MR_T apsram_64b_mr = {
    .mr0 = 0x04,
    .mr1 = 0x0,
    .mr2 = 0x0,
    .mr3 = 0x0,
};

APSRAM_DEVICE_VAR_LOC struct APSRAM_DEVICE_TIMING_T apsram_64b_timing = {
    .t_refi_pb = T_NS_TO_CYCLE_NUM_FLOOR(APSRAM_SPEED * 1000000, T_REFI),
    .t_refi_ab = T_NS_TO_CYCLE_NUM_FLOOR(APSRAM_SPEED * 1000000, 3900),
    .t_rcd_wr = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 15),
    .t_rcd_rd = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 15),
    .t_rtp = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 8),
    .t_rrd = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 4),
    .t_rrd_ref2n = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 8),
    .t_rrd_ref = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, T_RRD_REF),
    .t_wr = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 25),
    .t_ras = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 24),
    .t_rp = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 12),
    .t_rc = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 36), //tras+trp
    // .t_rfc = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 64),
    .t_rfc = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, T_RFC),
    .t_rfci = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 36),
    .t_wesr = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 4),
    .t_wehr = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 7),
    .t_wesw = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 3),
    .t_wehw = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 2),
    .t_wtr = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 6),
    .t_rtw = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 12),
    .t_ck2dq = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 7),
    .t_xp = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 8),
    .t_srx = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 76),
    .t_xdpd = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 200000),
    .t_pd = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 100),
    .t_srf = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 1000),
    .t_dpd = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 100000),
};


#endif
