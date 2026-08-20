/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef _REG_U55_H_
#define _REG_U55_H_

// Register subpage BP
//
#define U55_REG_BASEP0     0x00000080
#define U55_REG_BASEP1     0x00000084
#define U55_REG_BASEP2     0x00000088
#define U55_REG_BASEP3     0x0000008C
#define U55_REG_BASEP4     0x00000090
#define U55_REG_BASEP5     0x00000094
#define U55_REG_BASEP6     0x00000098
#define U55_REG_BASEP7     0x0000009C
#define U55_REG_BASEP8     0x000000A0

// Register subpage U55_REG
//
#define U55_REG_ID         0x00000000
#define U55_REG_STATUS     0x00000004
#define U55_REG_CMD        0x00000008
#define U55_REG_RESET      0x0000000C
#define U55_REG_QBASE0     0x00000010
#define U55_REG_QBASE1     0x00000014
#define U55_REG_QREAD      0x00000018
#define U55_REG_QCONFIG    0x0000001C
#define U55_REG_QSIZE      0x00000020
#define U55_REG_PROT       0x00000024
#define U55_REG_CONFIG     0x00000028
#define U55_REG_REGIONCFG  0x0000003C
#define U55_REG_AXI_LIMIT0 0x00000040
#define U55_REG_AXI_LIMIT1 0x00000044
#define U55_REG_AXI_LIMIT2 0x00000048
#define U55_REG_AXI_LIMIT3 0x0000004C

// Register subpage PMU
//
#define U55_REG_PMCR       0x00000180

#endif
