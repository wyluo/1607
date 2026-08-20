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
#ifdef APSRAM_ENABLE

#include "plat_types.h"
#include "hal_location.h"
#include "apsram_drv.h"

SRAM_DATA_LOC struct APSRAM_DEVICE_CFG_T apsram_device_64a_cfg = {
    .repair              = 3,          // 3:close, 0:open
    .crc_val             = 0x03410000,
    .turn_on_soft        = 0x400,
};

APSRAM_DEVICE_VAR_LOC struct APSRAM_MR_T apsram_64a_mr = {
    .mr0 = 0x04,
    .mr1 = 0x0,
    .mr2 = 0x0,
    .mr3 = 0x0,
};

APSRAM_DEVICE_VAR_LOC struct APSRAM_DEVICE_TIMING_T apsram_64a_timing = {
    .t_refi_pb = T_NS_TO_CYCLE_NUM_FLOOR(APSRAM_SPEED * 1000000, 487.5),
    .t_refi_ab = T_NS_TO_CYCLE_NUM_FLOOR(APSRAM_SPEED * 1000000, 3900),
    .t_rcd_wr = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 15),
    .t_rcd_rd = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 15),
    .t_rtp = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 8),
    .t_rrd = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 4),
    .t_rrd_ref2n = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 8),
    .t_wr = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 25),
    .t_ras = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 24),
    .t_rp = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 12),
    .t_rc = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 36), //tras+trp
    .t_rfc = T_NS_TO_CYCLE_NUM(APSRAM_SPEED * 1000000, 64),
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
