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

#ifndef __REG_APSRAM_CTRL_H__
#define __REG_APSRAM_CTRL_H__

#include "plat_types.h"

struct APSRAM_CTRL_T {
    __IO uint32_t REG_000;
    __IO uint32_t REG_004;
    __IO uint32_t REG_008;
    __IO uint32_t REG_00C;
    __IO uint32_t REG_010;
    __IO uint32_t REG_014;
    __IO uint32_t REG_018;
    __IO uint32_t REG_01C;
    __IO uint32_t REG_020;
    __IO uint32_t REG_024;
    __IO uint32_t REG_028;
    __IO uint32_t REG_02C;
    __IO uint32_t REG_030;
    __IO uint32_t REG_034;
    __IO uint32_t REG_038;
    __IO uint32_t REG_03C;
    __IO uint32_t REG_040;
    __IO uint32_t REG_044;
    __IO uint32_t REG_048;
    __IO uint32_t REG_04C;
    __IO uint32_t REG_050;
    __IO uint32_t REG_054;
    __IO uint32_t REG_058;
    __IO uint32_t REG_05C;
    __IO uint32_t REG_060;
    __IO uint32_t REG_064;
    __IO uint32_t REG_068;
    __IO uint32_t REG_06C;
    __IO uint32_t REG_070;
    __IO uint32_t REG_074;
    __IO uint32_t REG_078;
    __IO uint32_t REG_07C;
    __IO uint32_t REG_080;
    __IO uint32_t REG_084;
    __IO uint32_t REG_088;
    __IO uint32_t REG_08C;
    __IO uint32_t REG_090;
    __IO uint32_t REG_094;
    __IO uint32_t REG_098;
    __IO uint32_t REG_09C;
    __IO uint32_t REG_0A0;
    __IO uint32_t REG_0A4;
    __IO uint32_t REG_0A8;
    __IO uint32_t REG_0AC;
    __IO uint32_t REG_0B0;
    __IO uint32_t REG_0B4;
    __IO uint32_t REG_0B8;
    __IO uint32_t REG_0BC;
    __IO uint32_t REG_0C0;
    __IO uint32_t REG_0C4;
    __IO uint32_t REG_RESERVED_0C8[0xE];
    __IO uint32_t REG_100;
    __IO uint32_t REG_104;
    __IO uint32_t REG_108;
    __IO uint32_t REG_10C;
    __IO uint32_t REG_110;
    __IO uint32_t REG_114;
    __IO uint32_t REG_118;
    __IO uint32_t REG_11C;
    __IO uint32_t REG_120;
    __IO uint32_t REG_124;
    __IO uint32_t REG_128;
    __IO uint32_t REG_12C;
    __IO uint32_t REG_130;
    __IO uint32_t REG_134;
    __IO uint32_t REG_138;
    __IO uint32_t REG_13C;
    __IO uint32_t REG_140;
    __IO uint32_t REG_144;
    __IO uint32_t REG_148;
    __IO uint32_t REG_14C;
    __IO uint32_t REG_150;
    __IO uint32_t REG_154;
    __IO uint32_t REG_158;
    __IO uint32_t REG_15C;
    __IO uint32_t REG_160;
    __IO uint32_t REG_164;
    __IO uint32_t REG_168;
    __IO uint32_t REG_16C;
    __IO uint32_t REG_170;
    __IO uint32_t REG_174;
    __IO uint32_t REG_178;
    __IO uint32_t REG_17C;
    __IO uint32_t REG_180;
    __IO uint32_t REG_184;
    __IO uint32_t REG_188;
    __IO uint32_t REG_18C;
    __IO uint32_t REG_190;
    __IO uint32_t REG_194;
    __IO uint32_t REG_198;
    __IO uint32_t REG_19C;
    __IO uint32_t REG_1A0;
    __IO uint32_t REG_1A4;
    __IO uint32_t REG_RESERVED_10C[0x16];
    __IO uint32_t REG_200;
    __IO uint32_t REG_204;
    __IO uint32_t REG_208;
    __IO uint32_t REG_20C;
    __IO uint32_t REG_210;
    __IO uint32_t REG_214;
    __IO uint32_t REG_218;
    __IO uint32_t REG_21C;
    __IO uint32_t REG_220;
    __IO uint32_t REG_224;
    __IO uint32_t REG_228;
    __IO uint32_t REG_22C;
    __IO uint32_t REG_230;
    __IO uint32_t REG_234;
    __IO uint32_t REG_238;
    __IO uint32_t REG_23C;
    __IO uint32_t REG_240;
    __IO uint32_t REG_244;
    __IO uint32_t REG_248;
    __IO uint32_t REG_24C;
    __IO uint32_t REG_250;
    __IO uint32_t REG_254;
    __IO uint32_t REG_258;
    __IO uint32_t REG_25C;
    __IO uint32_t REG_260;
};

struct APSRAM_SCAN_T {
    __IO uint32_t REG_RESERVED_00[0x80];
    __IO uint32_t REG_200;
    __IO uint32_t REG_204;
    __IO uint32_t REG_208;
    __IO uint32_t REG_20C;
    __IO uint32_t REG_210;
    __IO uint32_t REG_214;
    __IO uint32_t REG_218;
    __IO uint32_t REG_21C;
    __IO uint32_t REG_220;
    __IO uint32_t REG_224;
    __IO uint32_t REG_228;
    __IO uint32_t REG_22C;
    __IO uint32_t REG_230;
    __IO uint32_t REG_234;
    __IO uint32_t REG_238;
    __IO uint32_t REG_23C;
    __IO uint32_t REG_240;
    __IO uint32_t REG_244;
    __IO uint32_t REG_248;
    __IO uint32_t REG_24C;
};

struct APSRAM_MC_T {
    __IO uint32_t REG_000;
    __IO uint32_t REG_004;
    __IO uint32_t REG_008;
    __IO uint32_t REG_00C;
    __IO uint32_t REG_010;
    __IO uint32_t REG_014;
    __IO uint32_t REG_018;
    __IO uint32_t REG_01C;
    __IO uint32_t REG_020;
    __IO uint32_t REG_024;
    __IO uint32_t REG_028;
    __IO uint32_t REG_02C;
    __IO uint32_t REG_030;
    __IO uint32_t REG_034;
    __IO uint32_t REG_038;
    __IO uint32_t REG_03C;
    __IO uint32_t REG_040;
    __IO uint32_t REG_044;
    __IO uint32_t REG_048;
    __IO uint32_t REG_04C;
    __IO uint32_t REG_050;
    __IO uint32_t REG_054;
    __IO uint32_t REG_058;
    __IO uint32_t REG_05C;
    __IO uint32_t REG_060;
    __IO uint32_t REG_064;
    __IO uint32_t REG_068;
    __IO uint32_t REG_06C;
    __IO uint32_t REG_070;
    __IO uint32_t REG_074;
    __IO uint32_t REG_078;
    __IO uint32_t REG_07C;
    __IO uint32_t REG_080;
    __IO uint32_t REG_084;
    __IO uint32_t REG_088;
    __IO uint32_t REG_08C;
    __IO uint32_t REG_090;
    __IO uint32_t REG_094;
    __IO uint32_t REG_098;
    __IO uint32_t REG_09C;
    __IO uint32_t REG_0A0;
    __IO uint32_t REG_0A4;
    __IO uint32_t REG_0A8;
    __IO uint32_t REG_0AC;
    __IO uint32_t REG_0B0;
    __IO uint32_t REG_0B4;
    __IO uint32_t REG_0B8;
    __IO uint32_t REG_0BC;
    __IO uint32_t REG_0C0;
    __IO uint32_t REG_0C4;
};

struct APSRAM_DDRV_T {
    __IO uint32_t REG_000;
    __IO uint32_t REG_004;
    __IO uint32_t REG_008;
    __IO uint32_t REG_00C;
    __IO uint32_t REG_010;
    __IO uint32_t REG_014;
    __IO uint32_t REG_018;
    __IO uint32_t REG_01C;
    __IO uint32_t REG_020;
    __IO uint32_t REG_024;
    __IO uint32_t REG_028;
    __IO uint32_t REG_02C;
    __IO uint32_t REG_030;
    __IO uint32_t REG_034;
    __IO uint32_t REG_038;
    __IO uint32_t REG_03C;
    __IO uint32_t REG_040;
    __IO uint32_t REG_044;
    __IO uint32_t REG_048;
    __IO uint32_t REG_04C;
    __IO uint32_t REG_050;
    __IO uint32_t REG_054;
    __IO uint32_t REG_058;
    __IO uint32_t REG_05C;
    __IO uint32_t REG_060;
    __IO uint32_t REG_064;
    __IO uint32_t REG_068;
    __IO uint32_t REG_06C;
    __IO uint32_t REG_070;
    __IO uint32_t REG_074;
    __IO uint32_t REG_078;
    __IO uint32_t REG_07C;
    __IO uint32_t REG_080;
    __IO uint32_t REG_084;
    __IO uint32_t REG_088;
    __IO uint32_t REG_08C;
    __IO uint32_t REG_090;
    __IO uint32_t REG_094;
    __IO uint32_t REG_098;
    __IO uint32_t REG_09C;
    __IO uint32_t REG_0A0;
    __IO uint32_t REG_0A4;
    __IO uint32_t REG_0A8;
    __IO uint32_t REG_0AC;
    __IO uint32_t REG_0B0;
    __IO uint32_t REG_0B4;
    __IO uint32_t REG_0B8;
    __IO uint32_t REG_0BC;
    __IO uint32_t REG_0C0;
    __IO uint32_t REG_0C4;
    __IO uint32_t REG_RESERVED_0C8[0xE];
    __IO uint32_t REG_100;
    __IO uint32_t REG_104;
    __IO uint32_t REG_108;
    __IO uint32_t REG_10C;
    __IO uint32_t REG_110;
    __IO uint32_t REG_114;
    __IO uint32_t REG_118;
    __IO uint32_t REG_11C;
    __IO uint32_t REG_120;
    __IO uint32_t REG_124;
    __IO uint32_t REG_128;
    __IO uint32_t REG_12C;
    __IO uint32_t REG_130;
    __IO uint32_t REG_134;
    __IO uint32_t REG_138;
    __IO uint32_t REG_13C;
    __IO uint32_t REG_140;
    __IO uint32_t REG_144;
    __IO uint32_t REG_148;
    __IO uint32_t REG_14C;
    __IO uint32_t REG_150;
    __IO uint32_t REG_154;
    __IO uint32_t REG_158;
    __IO uint32_t REG_RESERVED_10C[0x29];
    __IO uint32_t REG_200;
    __IO uint32_t REG_204;
    __IO uint32_t REG_208;
    __IO uint32_t REG_20C;
    __IO uint32_t REG_210;
    __IO uint32_t REG_214;
    __IO uint32_t REG_218;
    __IO uint32_t REG_21C;
    __IO uint32_t REG_220;
    __IO uint32_t REG_224;
    __IO uint32_t REG_228;
    __IO uint32_t REG_22C;
    __IO uint32_t REG_230;
    __IO uint32_t REG_234;
    __IO uint32_t REG_238;
    __IO uint32_t REG_23C;
    __IO uint32_t REG_240;
    __IO uint32_t REG_244;
    __IO uint32_t REG_248;
    __IO uint32_t REG_24C;
    __IO uint32_t REG_250;
    __IO uint32_t REG_254;
    __IO uint32_t REG_258;
    __IO uint32_t REG_25C;
    __IO uint32_t REG_260;
    __IO uint32_t REG_RESERVED_10D[0x2B];
    __IO uint32_t REG_310;
    __IO uint32_t REG_314;
    __IO uint32_t REG_31C;
    __IO uint32_t REG_320;
};

// reg_000
#define APSRAM_CTRL_MEMORY_WIDTH(n)                         (((n) & 0x3) << 0)
#define APSRAM_CTRL_MEMORY_WIDTH_MASK                       (0x3 << 0)
#define APSRAM_CTRL_MEMORY_WIDTH_SHIFT                      (0)
#define APSRAM_CTRL_BURST_LENGTH(n)                         (((n) & 0x7) << 2)
#define APSRAM_CTRL_BURST_LENGTH_MASK                       (0x7 << 2)
#define APSRAM_CTRL_BURST_LENGTH_SHIFT                      (2)
#define APSRAM_CTRL_CP_WRAP_EN                              (1 << 5)
#define APSRAM_CTRL_PAGE_BOUNDARY(n)                        (((n) & 0x3) << 6)
#define APSRAM_CTRL_PAGE_BOUNDARY_MASK                      (0x3 << 6)
#define APSRAM_CTRL_PAGE_BOUNDARY_SHIFT                     (6)
#define APSRAM_CTRL_AUTO_PRECHARGE                          (1 << 8)
#define APSRAM_CTRL_BK_INTERLEAVE_EN                        (1 << 9)
#define APSRAM_CTRL_RD_OUT_OF_ORDER_EN                      (1 << 10)
#define APSRAM_CTRL_ALIGN_BL_EN                             (1 << 11)
#define APSRAM_CTRL_SPARSE_PRIORITY                         (1 << 12)

// reg_004
#define APSRAM_CTRL_ENTRY_SLEEP_IDLE                        (1 << 0)
#define APSRAM_CTRL_ENTRY_SELF_REFRESH_IDLE                 (1 << 1)
#define APSRAM_CTRL_AUTOWAKEUP_EN                           (1 << 2)
#define APSRAM_CTRL_REFRESH_EN                              (1 << 3)
#define APSRAM_CTRL_PER_BANK_REFRESH                        (1 << 4)
#define APSRAM_CTRL_REF_BANK_REORDER                        (1 << 5)
#define APSRAM_CTRL_EXIT_MODE_SEND_NOP                      (1 << 6)
#define APSRAM_CTRL_REG_APSRAM_RESERVED(n)                  (((n) & 0xFF) << 7)
#define APSRAM_CTRL_REG_APSRAM_RESERVED_MASK                (0xFF << 7)
#define APSRAM_CTRL_REG_APSRAM_RESERVED_SHIFT               (7)

// reg_008
#define APSRAM_CTRL_WB_DRAIN                                (1 << 0)
#define APSRAM_CTRL_WB_INVALID                              (1 << 1)
#define APSRAM_CTRL_SNP_DISABLE                             (1 << 2)
#define APSRAM_CTRL_WB_BYPASS                               (1 << 3)
#define APSRAM_CTRL_SNP_HIT_HALT_EN(n)                      (((n) & 0x1F) << 4)
#define APSRAM_CTRL_SNP_HIT_HALT_EN_MASK                    (0x1F << 4)
#define APSRAM_CTRL_SNP_HIT_HALT_EN_SHIFT                   (4)
#define APSRAM_CTRL_SNP_VALID_MASK(n)                       (((n) & 0x3) << 9)
#define APSRAM_CTRL_SNP_VALID_MASK_MASK                     (0x3 << 9)
#define APSRAM_CTRL_SNP_VALID_MASK_SHIFT                    (9)

// reg_00c
#define APSRAM_CTRL_COLUMN_BITS(n)                          (((n) & 0xF) << 0)
#define APSRAM_CTRL_COLUMN_BITS_MASK                        (0xF << 0)
#define APSRAM_CTRL_COLUMN_BITS_SHIFT                       (0)
#define APSRAM_CTRL_ROW_BITS(n)                             (((n) & 0xF) << 4)
#define APSRAM_CTRL_ROW_BITS_MASK                           (0xF << 4)
#define APSRAM_CTRL_ROW_BITS_SHIFT                          (4)
#define APSRAM_CTRL_BANK_BITS(n)                            (((n) & 0x7) << 8)
#define APSRAM_CTRL_BANK_BITS_MASK                          (0x7 << 8)
#define APSRAM_CTRL_BANK_BITS_SHIFT                         (8)
#define APSRAM_CTRL_CHIP_BITS(n)                            (((n) & 0x3) << 11)
#define APSRAM_CTRL_CHIP_BITS_MASK                          (0x3 << 11)
#define APSRAM_CTRL_CHIP_BITS_SHIFT                         (11)
#define APSRAM_CTRL_CHANNEL_BITS(n)                         (((n) & 0x3) << 13)
#define APSRAM_CTRL_CHANNEL_BITS_MASK                       (0x3 << 13)
#define APSRAM_CTRL_CHANNEL_BITS_SHIFT                      (13)

// reg_010
#define APSRAM_CTRL_ADDRESS_DECODE(n)                       (((n) & 0x3) << 0)
#define APSRAM_CTRL_ADDRESS_DECODE_MASK                     (0x3 << 0)
#define APSRAM_CTRL_ADDRESS_DECODE_SHIFT                    (0)
#define APSRAM_CTRL_STRIPE_DECODE(n)                        (((n) & 0xF) << 2)
#define APSRAM_CTRL_STRIPE_DECODE_MASK                      (0xF << 2)
#define APSRAM_CTRL_STRIPE_DECODE_SHIFT                     (2)
#define APSRAM_CTRL_BANK_DECODE                             (1 << 6)
#define APSRAM_CTRL_SUB_PAGE_RANGE                          (1 << 7)

// reg_014
#define APSRAM_CTRL_MODE_HCLK_ACCESS                        (1 << 0)
#define APSRAM_CTRL_PIO_MC_SEL(n)                           (((n) & 0x3) << 1)
#define APSRAM_CTRL_PIO_MC_SEL_MASK                         (0x3 << 1)
#define APSRAM_CTRL_PIO_MC_SEL_SHIFT                        (1)

// reg_018
#define APSRAM_CTRL_T_INIT0(n)                              (((n) & 0xFFFFF) << 0)
#define APSRAM_CTRL_T_INIT0_MASK                            (0xFFFFF << 0)
#define APSRAM_CTRL_T_INIT0_SHIFT                           (0)

// reg_01c
#define APSRAM_CTRL_T_INIT1(n)                              (((n) & 0xFFFFF) << 0)
#define APSRAM_CTRL_T_INIT1_MASK                            (0xFFFFF << 0)
#define APSRAM_CTRL_T_INIT1_SHIFT                           (0)

// reg_020
#define APSRAM_CTRL_T_RCD(n)                                (((n) & 0x3F) << 0)
#define APSRAM_CTRL_T_RCD_MASK                              (0x3F << 0)
#define APSRAM_CTRL_T_RCD_SHIFT                             (0)

// reg_024
#define APSRAM_CTRL_T_RTP(n)                                (((n) & 0x1F) << 0)
#define APSRAM_CTRL_T_RTP_MASK                              (0x1F << 0)
#define APSRAM_CTRL_T_RTP_SHIFT                             (0)

// reg_028
#define APSRAM_CTRL_T_RRD(n)                                (((n) & 0xF) << 0)
#define APSRAM_CTRL_T_RRD_MASK                              (0xF << 0)
#define APSRAM_CTRL_T_RRD_SHIFT                             (0)
#define APSRAM_CTRL_T_RRD_REF2N(n)                          (((n) & 0x1F) << 4)
#define APSRAM_CTRL_T_RRD_REF2N_MASK                        (0x1F << 4)
#define APSRAM_CTRL_T_RRD_REF2N_SHIFT                       (4)
#define APSRAM_CTRL_T_RRD_REF(n)                            (((n) & 0xF) << 9)
#define APSRAM_CTRL_T_RRD_REF_MASK                          (0xF << 9)
#define APSRAM_CTRL_T_RRD_REF_SHIFT                         (9)

// reg_02c
#define APSRAM_CTRL_T_WR(n)                                 (((n) & 0x3F) << 0)
#define APSRAM_CTRL_T_WR_MASK                               (0x3F << 0)
#define APSRAM_CTRL_T_WR_SHIFT                              (0)

// reg_030
#define APSRAM_CTRL_T_RAS(n)                                (((n) & 0x3F) << 0)
#define APSRAM_CTRL_T_RAS_MASK                              (0x3F << 0)
#define APSRAM_CTRL_T_RAS_SHIFT                             (0)

// reg_034
#define APSRAM_CTRL_T_RP(n)                                 (((n) & 0x1F) << 0)
#define APSRAM_CTRL_T_RP_MASK                               (0x1F << 0)
#define APSRAM_CTRL_T_RP_SHIFT                              (0)

// reg_038
#define APSRAM_CTRL_T_RC(n)                                 (((n) & 0x7F) << 0)
#define APSRAM_CTRL_T_RC_MASK                               (0x7F << 0)
#define APSRAM_CTRL_T_RC_SHIFT                              (0)

// reg_03c
#define APSRAM_CTRL_T_RFC(n)                                (((n) & 0xFF) << 0)
#define APSRAM_CTRL_T_RFC_MASK                              (0xFF << 0)
#define APSRAM_CTRL_T_RFC_SHIFT                             (0)

// reg_040
#define APSRAM_CTRL_T_RFCI(n)                               (((n) & 0x7F) << 0)
#define APSRAM_CTRL_T_RFCI_MASK                             (0x7F << 0)
#define APSRAM_CTRL_T_RFCI_SHIFT                            (0)

// reg_044
#define APSRAM_CTRL_T_RFI(n)                                (((n) & 0xFFFF) << 0)
#define APSRAM_CTRL_T_RFI_MASK                              (0xFFFF << 0)
#define APSRAM_CTRL_T_RFI_SHIFT                             (0)

// reg_048
#define APSRAM_CTRL_T_WESR(n)                               (((n) & 0xF) << 0)
#define APSRAM_CTRL_T_WESR_MASK                             (0xF << 0)
#define APSRAM_CTRL_T_WESR_SHIFT                            (0)
#define APSRAM_CTRL_T_WEHR(n)                               (((n) & 0xF) << 4)
#define APSRAM_CTRL_T_WEHR_MASK                             (0xF << 4)
#define APSRAM_CTRL_T_WEHR_SHIFT                            (4)
#define APSRAM_CTRL_T_WESW(n)                               (((n) & 0xF) << 8)
#define APSRAM_CTRL_T_WESW_MASK                             (0xF << 8)
#define APSRAM_CTRL_T_WESW_SHIFT                            (8)
#define APSRAM_CTRL_T_WEHW(n)                               (((n) & 0xF) << 12)
#define APSRAM_CTRL_T_WEHW_MASK                             (0xF << 12)
#define APSRAM_CTRL_T_WEHW_SHIFT                            (12)

// reg_04c
#define APSRAM_CTRL_T_WTR(n)                                (((n) & 0xF) << 0)
#define APSRAM_CTRL_T_WTR_MASK                              (0xF << 0)
#define APSRAM_CTRL_T_WTR_SHIFT                             (0)

// reg_050
#define APSRAM_CTRL_T_RTW(n)                                (((n) & 0x1F) << 0)
#define APSRAM_CTRL_T_RTW_MASK                              (0x1F << 0)
#define APSRAM_CTRL_T_RTW_SHIFT                             (0)

// reg_054
#define APSRAM_CTRL_T_CK2DQ(n)                              (((n) & 0x1F) << 0)
#define APSRAM_CTRL_T_CK2DQ_MASK                            (0x1F << 0)
#define APSRAM_CTRL_T_CK2DQ_SHIFT                           (0)

// reg_060
#define APSRAM_CTRL_QUEUE_IDLE_CYCLE(n)                     (((n) & 0xFFFFF) << 0)
#define APSRAM_CTRL_QUEUE_IDLE_CYCLE_MASK                   (0xFFFFF << 0)
#define APSRAM_CTRL_QUEUE_IDLE_CYCLE_SHIFT                  (0)

// reg_064
#define APSRAM_CTRL_TURN_LIMIT(n)                           (((n) & 0x3F) << 0)
#define APSRAM_CTRL_TURN_LIMIT_MASK                         (0x3F << 0)
#define APSRAM_CTRL_TURN_LIMIT_SHIFT                        (0)
#define APSRAM_CTRL_TURN_PRIORITY(n)                        (((n) & 0x3F) << 6)
#define APSRAM_CTRL_TURN_PRIORITY_MASK                      (0x3F << 6)
#define APSRAM_CTRL_TURN_PRIORITY_SHIFT                     (6)
#define APSRAM_CTRL_HIT_LIMIT(n)                            (((n) & 0x3F) << 12)
#define APSRAM_CTRL_HIT_LIMIT_MASK                          (0x3F << 12)
#define APSRAM_CTRL_HIT_LIMIT_SHIFT                         (12)

// reg_068
#define APSRAM_CTRL_RX_POS_NEG_SEL                          (1 << 0)
#define APSRAM_CTRL_RX_CLK_SEL                              (1 << 1)
#define APSRAM_CTRL_RX_MODE(n)                              (((n) & 0x3) << 2)
#define APSRAM_CTRL_RX_MODE_MASK                            (0x3 << 2)
#define APSRAM_CTRL_RX_MODE_SHIFT                           (2)
#define APSRAM_CTRL_TX_CLK_INV                              (1 << 4)
#define APSRAM_CTRL_TX_CLK_SEL(n)                           (((n) & 0x3) << 5)
#define APSRAM_CTRL_TX_CLK_SEL_MASK                         (0x3 << 5)
#define APSRAM_CTRL_TX_CLK_SEL_SHIFT                        (5)
#define APSRAM_CTRL_RX_GATE_LAT(n)                          (((n) & 0xFFFFFF) << 7)
#define APSRAM_CTRL_RX_GATE_LAT_MASK                        (0xFFFFFF << 7)
#define APSRAM_CTRL_RX_GATE_LAT_SHIFT                       (7)

// reg_06c
#define APSRAM_CTRL_RX_GATE_LAT1(n)                         (((n) & 0xFFFFFF) << 0)
#define APSRAM_CTRL_RX_GATE_LAT1_MASK                       (0xFFFFFF << 0)
#define APSRAM_CTRL_RX_GATE_LAT1_SHIFT                      (0)

// reg_070
#define APSRAM_CTRL_REG_RSTB_DR                             (1 << 0)
#define APSRAM_CTRL_REG_RSTB                                (1 << 1)
#define APSRAM_CTRL_REG_PDN_DR                              (1 << 2)
#define APSRAM_CTRL_REG_PDN(n)                              (((n) & 0x3) << 3)
#define APSRAM_CTRL_REG_PDN_MASK                            (0x3 << 3)
#define APSRAM_CTRL_REG_PDN_SHIFT                           (3)

// reg_074
#define APSRAM_CTRL_MGR_CMD(n)                              (((n) & 0xFF) << 0)
#define APSRAM_CTRL_MGR_CMD_MASK                            (0xFF << 0)
#define APSRAM_CTRL_MGR_CMD_SHIFT                           (0)

// reg_078
#define APSRAM_CTRL_RX_DLY_SEL0(n)                          (((n) & 0x1F) << 0)
#define APSRAM_CTRL_RX_DLY_SEL0_MASK                        (0x1F << 0)
#define APSRAM_CTRL_RX_DLY_SEL0_SHIFT                       (0)
#define APSRAM_CTRL_RX_DLY_SEL1(n)                          (((n) & 0x1F) << 5)
#define APSRAM_CTRL_RX_DLY_SEL1_MASK                        (0x1F << 5)
#define APSRAM_CTRL_RX_DLY_SEL1_SHIFT                       (5)
#define APSRAM_CTRL_RX_DLY_SEL2(n)                          (((n) & 0x1F) << 10)
#define APSRAM_CTRL_RX_DLY_SEL2_MASK                        (0x1F << 10)
#define APSRAM_CTRL_RX_DLY_SEL2_SHIFT                       (10)
#define APSRAM_CTRL_RX_DLY_SEL3(n)                          (((n) & 0x1F) << 15)
#define APSRAM_CTRL_RX_DLY_SEL3_MASK                        (0x1F << 15)
#define APSRAM_CTRL_RX_DLY_SEL3_SHIFT                       (15)

// reg_07c
#define APSRAM_CTRL_RX_DLY_SEL4(n)                          (((n) & 0x1F) << 0)
#define APSRAM_CTRL_RX_DLY_SEL4_MASK                        (0x1F << 0)
#define APSRAM_CTRL_RX_DLY_SEL4_SHIFT                       (0)
#define APSRAM_CTRL_RX_DLY_SEL5(n)                          (((n) & 0x1F) << 5)
#define APSRAM_CTRL_RX_DLY_SEL5_MASK                        (0x1F << 5)
#define APSRAM_CTRL_RX_DLY_SEL5_SHIFT                       (5)
#define APSRAM_CTRL_RX_DLY_SEL6(n)                          (((n) & 0x1F) << 10)
#define APSRAM_CTRL_RX_DLY_SEL6_MASK                        (0x1F << 10)
#define APSRAM_CTRL_RX_DLY_SEL6_SHIFT                       (10)
#define APSRAM_CTRL_RX_DLY_SEL7(n)                          (((n) & 0x1F) << 15)
#define APSRAM_CTRL_RX_DLY_SEL7_MASK                        (0x1F << 15)
#define APSRAM_CTRL_RX_DLY_SEL7_SHIFT                       (15)

// reg_080
#define APSRAM_CTRL_RD_DF_EN                                (1 << 0)
#define APSRAM_CTRL_RD_DF_DEC_EN                            (1 << 1)
#define APSRAM_CTRL_WR_DM_EN                                (1 << 2)
#define APSRAM_CTRL_WR_DM_DEC_EN                            (1 << 3)
#define APSRAM_CTRL_RD_RIB_FIFO_POP_MERGE                   (1 << 4)
#define APSRAM_CTRL_PREFETCH_ENABLE                         (1 << 5)
#define APSRAM_CTRL_PREFETCH_SNP_EN                         (1 << 6)

// reg_084
#define APSRAM_CTRL_CACTIVE_OUT_M_MAN                       (1 << 0)
#define APSRAM_CTRL_CACTIVE_OUT_H_MAN                       (1 << 1)

// reg_088
#define APSRAM_CTRL_TRANS_TIMEOUT_PRESCALAR(n)              (((n) & 0x3) << 0)
#define APSRAM_CTRL_TRANS_TIMEOUT_PRESCALAR_MASK            (0x3 << 0)
#define APSRAM_CTRL_TRANS_TIMEOUT_PRESCALAR_SHIFT           (0)
#define APSRAM_CTRL_TRANS_TIMEOUT_MASK_EN                   (1 << 2)
#define APSRAM_CTRL_TRANS_SPLIT_MASK_EN                     (1 << 3)

// reg_08c
#define APSRAM_CTRL_WB_REQ_LEVEL(n)                         (((n) & 0xF) << 0)
#define APSRAM_CTRL_WB_REQ_LEVEL_MASK                       (0xF << 0)
#define APSRAM_CTRL_WB_REQ_LEVEL_SHIFT                      (0)
#define APSRAM_CTRL_WB_FULL_CTRL                            (1 << 4)
#define APSRAM_CTRL_WB_ACK_CTRL                             (1 << 5)
#define APSRAM_CTRL_RB_ACK_CTRL                             (1 << 6)
#define APSRAM_CTRL_WB_STALL_CTRL                           (1 << 7)
#define APSRAM_CTRL_RB_REGSLICE_BYPASS(n)                   (((n) & 0x3) << 8)
#define APSRAM_CTRL_RB_REGSLICE_BYPASS_MASK                 (0x3 << 8)
#define APSRAM_CTRL_RB_REGSLICE_BYPASS_SHIFT                (8)

// reg_090
#define APSRAM_CTRL_RB_BYPASS                               (1 << 0)
#define APSRAM_CTRL_RB_SQUELCH_DR                           (1 << 1)
#define APSRAM_CTRL_RB_SQUELCH(n)                           (((n) & 0xF) << 2)
#define APSRAM_CTRL_RB_SQUELCH_MASK                         (0xF << 2)
#define APSRAM_CTRL_RB_SQUELCH_SHIFT                        (2)
#define APSRAM_CTRL_WB_SQUELCH_DR                           (1 << 6)
#define APSRAM_CTRL_WB_SQUELCH(n)                           (((n) & 0xF) << 7)
#define APSRAM_CTRL_WB_SQUELCH_MASK                         (0xF << 7)
#define APSRAM_CTRL_WB_SQUELCH_SHIFT                        (7)

// reg_094
#define APSRAM_CTRL_BUS_HALT_EN                             (1 << 0)
#define APSRAM_CTRL_BUS_HALT_STS(n)                         (((n) & 0x3) << 1)
#define APSRAM_CTRL_BUS_HALT_STS_MASK                       (0x3 << 1)
#define APSRAM_CTRL_BUS_HALT_STS_SHIFT                      (1)

// reg_098
#define APSRAM_CTRL_PREFETCH_LIMIT0(n)                      (((n) & 0xF) << 0)
#define APSRAM_CTRL_PREFETCH_LIMIT0_MASK                    (0xF << 0)
#define APSRAM_CTRL_PREFETCH_LIMIT0_SHIFT                   (0)
#define APSRAM_CTRL_PREFETCH_LIMIT1(n)                      (((n) & 0xF) << 4)
#define APSRAM_CTRL_PREFETCH_LIMIT1_MASK                    (0xF << 4)
#define APSRAM_CTRL_PREFETCH_LIMIT1_SHIFT                   (4)
#define APSRAM_CTRL_VWAQOS_SEL0                             (1 << 8)
#define APSRAM_CTRL_VWAQOS_SEL1                             (1 << 9)
#define APSRAM_CTRL_VRAQOS_SEL0                             (1 << 10)
#define APSRAM_CTRL_VRAQOS_SEL1                             (1 << 11)

// reg_09c
#define APSRAM_CTRL_REG_APSRAM_RESERVED1(n)                 (((n) & 0xFFFF) << 0)
#define APSRAM_CTRL_REG_APSRAM_RESERVED1_MASK               (0xFFFF << 0)
#define APSRAM_CTRL_REG_APSRAM_RESERVED1_SHIFT              (0)

// reg_0a0
#define APSRAM_CTRL_WR_QOS0_PRIORITY(n)                     (((n) & 0xF) << 0)
#define APSRAM_CTRL_WR_QOS0_PRIORITY_MASK                   (0xF << 0)
#define APSRAM_CTRL_WR_QOS0_PRIORITY_SHIFT                  (0)
#define APSRAM_CTRL_WR_QOS1_PRIORITY(n)                     (((n) & 0xF) << 4)
#define APSRAM_CTRL_WR_QOS1_PRIORITY_MASK                   (0xF << 4)
#define APSRAM_CTRL_WR_QOS1_PRIORITY_SHIFT                  (4)
#define APSRAM_CTRL_WR_QOS2_PRIORITY(n)                     (((n) & 0xF) << 8)
#define APSRAM_CTRL_WR_QOS2_PRIORITY_MASK                   (0xF << 8)
#define APSRAM_CTRL_WR_QOS2_PRIORITY_SHIFT                  (8)
#define APSRAM_CTRL_WR_QOS3_PRIORITY(n)                     (((n) & 0xF) << 12)
#define APSRAM_CTRL_WR_QOS3_PRIORITY_MASK                   (0xF << 12)
#define APSRAM_CTRL_WR_QOS3_PRIORITY_SHIFT                  (12)
#define APSRAM_CTRL_WR_QOS4_PRIORITY(n)                     (((n) & 0xF) << 16)
#define APSRAM_CTRL_WR_QOS4_PRIORITY_MASK                   (0xF << 16)
#define APSRAM_CTRL_WR_QOS4_PRIORITY_SHIFT                  (16)
#define APSRAM_CTRL_WR_QOS5_PRIORITY(n)                     (((n) & 0xF) << 20)
#define APSRAM_CTRL_WR_QOS5_PRIORITY_MASK                   (0xF << 20)
#define APSRAM_CTRL_WR_QOS5_PRIORITY_SHIFT                  (20)
#define APSRAM_CTRL_WR_QOS6_PRIORITY(n)                     (((n) & 0xF) << 24)
#define APSRAM_CTRL_WR_QOS6_PRIORITY_MASK                   (0xF << 24)
#define APSRAM_CTRL_WR_QOS6_PRIORITY_SHIFT                  (24)
#define APSRAM_CTRL_WR_QOS7_PRIORITY(n)                     (((n) & 0xF) << 28)
#define APSRAM_CTRL_WR_QOS7_PRIORITY_MASK                   (0xF << 28)
#define APSRAM_CTRL_WR_QOS7_PRIORITY_SHIFT                  (28)

// reg_0a4
#define APSRAM_CTRL_RD_QOS0_PRIORITY(n)                     (((n) & 0xF) << 0)
#define APSRAM_CTRL_RD_QOS0_PRIORITY_MASK                   (0xF << 0)
#define APSRAM_CTRL_RD_QOS0_PRIORITY_SHIFT                  (0)
#define APSRAM_CTRL_RD_QOS1_PRIORITY(n)                     (((n) & 0xF) << 4)
#define APSRAM_CTRL_RD_QOS1_PRIORITY_MASK                   (0xF << 4)
#define APSRAM_CTRL_RD_QOS1_PRIORITY_SHIFT                  (4)
#define APSRAM_CTRL_RD_QOS2_PRIORITY(n)                     (((n) & 0xF) << 8)
#define APSRAM_CTRL_RD_QOS2_PRIORITY_MASK                   (0xF << 8)
#define APSRAM_CTRL_RD_QOS2_PRIORITY_SHIFT                  (8)
#define APSRAM_CTRL_RD_QOS3_PRIORITY(n)                     (((n) & 0xF) << 12)
#define APSRAM_CTRL_RD_QOS3_PRIORITY_MASK                   (0xF << 12)
#define APSRAM_CTRL_RD_QOS3_PRIORITY_SHIFT                  (12)
#define APSRAM_CTRL_RD_QOS4_PRIORITY(n)                     (((n) & 0xF) << 16)
#define APSRAM_CTRL_RD_QOS4_PRIORITY_MASK                   (0xF << 16)
#define APSRAM_CTRL_RD_QOS4_PRIORITY_SHIFT                  (16)
#define APSRAM_CTRL_RD_QOS5_PRIORITY(n)                     (((n) & 0xF) << 20)
#define APSRAM_CTRL_RD_QOS5_PRIORITY_MASK                   (0xF << 20)
#define APSRAM_CTRL_RD_QOS5_PRIORITY_SHIFT                  (20)
#define APSRAM_CTRL_RD_QOS6_PRIORITY(n)                     (((n) & 0xF) << 24)
#define APSRAM_CTRL_RD_QOS6_PRIORITY_MASK                   (0xF << 24)
#define APSRAM_CTRL_RD_QOS6_PRIORITY_SHIFT                  (24)
#define APSRAM_CTRL_RD_QOS7_PRIORITY(n)                     (((n) & 0xF) << 28)
#define APSRAM_CTRL_RD_QOS7_PRIORITY_MASK                   (0xF << 28)
#define APSRAM_CTRL_RD_QOS7_PRIORITY_SHIFT                  (28)

// reg_0a8
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_1_16THS(n)          (((n) & 0xF) << 0)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_1_16THS_MASK        (0xF << 0)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_1_16THS_SHIFT       (0)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_2_16THS(n)          (((n) & 0xF) << 4)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_2_16THS_MASK        (0xF << 4)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_2_16THS_SHIFT       (4)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_3_16THS(n)          (((n) & 0xF) << 8)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_3_16THS_MASK        (0xF << 8)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_3_16THS_SHIFT       (8)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_4_16THS(n)          (((n) & 0xF) << 12)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_4_16THS_MASK        (0xF << 12)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_4_16THS_SHIFT       (12)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_5_16THS(n)          (((n) & 0xF) << 16)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_5_16THS_MASK        (0xF << 16)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_5_16THS_SHIFT       (16)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_6_16THS(n)          (((n) & 0xF) << 20)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_6_16THS_MASK        (0xF << 20)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_6_16THS_SHIFT       (20)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_7_16THS(n)          (((n) & 0xF) << 24)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_7_16THS_MASK        (0xF << 24)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_7_16THS_SHIFT       (24)

// reg_0ac
#define APSRAM_CTRL_CHIP_SWITCH                             (1 << 0)

// reg_0b0
#define APSRAM_CTRL_READ_FILL_PRIORITY_1_16THS(n)           (((n) & 0xF) << 0)
#define APSRAM_CTRL_READ_FILL_PRIORITY_1_16THS_MASK         (0xF << 0)
#define APSRAM_CTRL_READ_FILL_PRIORITY_1_16THS_SHIFT        (0)
#define APSRAM_CTRL_READ_FILL_PRIORITY_2_16THS(n)           (((n) & 0xF) << 4)
#define APSRAM_CTRL_READ_FILL_PRIORITY_2_16THS_MASK         (0xF << 4)
#define APSRAM_CTRL_READ_FILL_PRIORITY_2_16THS_SHIFT        (4)
#define APSRAM_CTRL_READ_FILL_PRIORITY_3_16THS(n)           (((n) & 0xF) << 8)
#define APSRAM_CTRL_READ_FILL_PRIORITY_3_16THS_MASK         (0xF << 8)
#define APSRAM_CTRL_READ_FILL_PRIORITY_3_16THS_SHIFT        (8)
#define APSRAM_CTRL_READ_FILL_PRIORITY_4_16THS(n)           (((n) & 0xF) << 12)
#define APSRAM_CTRL_READ_FILL_PRIORITY_4_16THS_MASK         (0xF << 12)
#define APSRAM_CTRL_READ_FILL_PRIORITY_4_16THS_SHIFT        (12)
#define APSRAM_CTRL_READ_FILL_PRIORITY_5_16THS(n)           (((n) & 0xF) << 16)
#define APSRAM_CTRL_READ_FILL_PRIORITY_5_16THS_MASK         (0xF << 16)
#define APSRAM_CTRL_READ_FILL_PRIORITY_5_16THS_SHIFT        (16)
#define APSRAM_CTRL_READ_FILL_PRIORITY_6_16THS(n)           (((n) & 0xF) << 20)
#define APSRAM_CTRL_READ_FILL_PRIORITY_6_16THS_MASK         (0xF << 20)
#define APSRAM_CTRL_READ_FILL_PRIORITY_6_16THS_SHIFT        (20)
#define APSRAM_CTRL_READ_FILL_PRIORITY_7_16THS(n)           (((n) & 0xF) << 24)
#define APSRAM_CTRL_READ_FILL_PRIORITY_7_16THS_MASK         (0xF << 24)
#define APSRAM_CTRL_READ_FILL_PRIORITY_7_16THS_SHIFT        (24)

// reg_0b4
#define APSRAM_CTRL_TIMEOUT_PRESCALAR_0(n)                  (((n) & 0x3) << 0)
#define APSRAM_CTRL_TIMEOUT_PRESCALAR_0_MASK                (0x3 << 0)
#define APSRAM_CTRL_TIMEOUT_PRESCALAR_0_SHIFT               (0)
#define APSRAM_CTRL_TIMEOUT_PRESCALAR_1(n)                  (((n) & 0x3) << 2)
#define APSRAM_CTRL_TIMEOUT_PRESCALAR_1_MASK                (0x3 << 2)
#define APSRAM_CTRL_TIMEOUT_PRESCALAR_1_SHIFT               (2)
#define APSRAM_CTRL_TIMEOUT_ESCALATE_EN_0                   (1 << 4)
#define APSRAM_CTRL_TIMEOUT_ESCALATE_EN_1                   (1 << 5)

// reg_0b8
#define APSRAM_CTRL_WRITE_THRESHOLD_ENABLE                  (1 << 0)
#define APSRAM_CTRL_READ_THRESHOLD_ENABLE                   (1 << 1)

// reg_0bc
#define APSRAM_CTRL_RD_PREFETCH_TOKEN_TARGET_0(n)           (((n) & 0xF) << 0)
#define APSRAM_CTRL_RD_PREFETCH_TOKEN_TARGET_0_MASK         (0xF << 0)
#define APSRAM_CTRL_RD_PREFETCH_TOKEN_TARGET_0_SHIFT        (0)
#define APSRAM_CTRL_RD_PREFETCH_TOKEN_TARGET_1(n)           (((n) & 0xF) << 4)
#define APSRAM_CTRL_RD_PREFETCH_TOKEN_TARGET_1_MASK         (0xF << 4)
#define APSRAM_CTRL_RD_PREFETCH_TOKEN_TARGET_1_SHIFT        (4)
#define APSRAM_CTRL_WR_PREFETCH_TOKEN_TARGET_0(n)           (((n) & 0xF) << 8)
#define APSRAM_CTRL_WR_PREFETCH_TOKEN_TARGET_0_MASK         (0xF << 8)
#define APSRAM_CTRL_WR_PREFETCH_TOKEN_TARGET_0_SHIFT        (8)
#define APSRAM_CTRL_WR_PREFETCH_TOKEN_TARGET_1(n)           (((n) & 0xF) << 12)
#define APSRAM_CTRL_WR_PREFETCH_TOKEN_TARGET_1_MASK         (0xF << 12)
#define APSRAM_CTRL_WR_PREFETCH_TOKEN_TARGET_1_SHIFT        (12)

// reg_0c0
#define APSRAM_CTRL_WVQOS0_DR_EN                            (1 << 0)
#define APSRAM_CTRL_WVQOS0(n)                               (((n) & 0xF) << 1)
#define APSRAM_CTRL_WVQOS0_MASK                             (0xF << 1)
#define APSRAM_CTRL_WVQOS0_SHIFT                            (1)
#define APSRAM_CTRL_WVQOS1_DR_EN                            (1 << 5)
#define APSRAM_CTRL_WVQOS1(n)                               (((n) & 0xF) << 6)
#define APSRAM_CTRL_WVQOS1_MASK                             (0xF << 6)
#define APSRAM_CTRL_WVQOS1_SHIFT                            (6)
#define APSRAM_CTRL_RVQOS0_DR_EN                            (1 << 10)
#define APSRAM_CTRL_RVQOS0(n)                               (((n) & 0xF) << 11)
#define APSRAM_CTRL_RVQOS0_MASK                             (0xF << 11)
#define APSRAM_CTRL_RVQOS0_SHIFT                            (11)
#define APSRAM_CTRL_RVQOS1_DR_EN                            (1 << 15)
#define APSRAM_CTRL_RVQOS1(n)                               (((n) & 0xF) << 16)
#define APSRAM_CTRL_RVQOS1_MASK                             (0xF << 16)
#define APSRAM_CTRL_RVQOS1_SHIFT                            (16)

// reg_0c4
#define APSRAM_CTRL_APSRAM_PCK_CLK_FORCE_0                  (1 << 0)
#define APSRAM_CTRL_APSRAM_PCK_CLK_FORCE_1                  (1 << 1)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_0(n)             (((n) & 0xFF) << 2)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_0_MASK           (0xFF << 2)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_0_SHIFT          (2)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_1(n)             (((n) & 0xFF) << 10)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_1_MASK           (0xFF << 10)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_1_SHIFT          (10)
#define APSRAM_CTRL_APSRAM_PCK_CLK_FORCE_MPC0               (1 << 18)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_MPC0(n)          (((n) & 0xFF) << 19)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_MPC0_MASK        (0xFF << 19)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_MPC0_SHIFT       (19)

// reg_0c8
#define APSRAM_CTRL_RX_DLY_SEL8(n)                          (((n) & 0x1F) << 0)
#define APSRAM_CTRL_RX_DLY_SEL8_MASK                        (0x1F << 0)
#define APSRAM_CTRL_RX_DLY_SEL8_SHIFT                       (0)
#define APSRAM_CTRL_RX_DLY_SEL9(n)                          (((n) & 0x1F) << 5)
#define APSRAM_CTRL_RX_DLY_SEL9_MASK                        (0x1F << 5)
#define APSRAM_CTRL_RX_DLY_SEL9_SHIFT                       (5)
#define APSRAM_CTRL_RX_DLY_SEL10(n)                         (((n) & 0x1F) << 10)
#define APSRAM_CTRL_RX_DLY_SEL10_MASK                       (0x1F << 10)
#define APSRAM_CTRL_RX_DLY_SEL10_SHIFT                      (10)
#define APSRAM_CTRL_RX_DLY_SEL11(n)                         (((n) & 0x1F) << 15)
#define APSRAM_CTRL_RX_DLY_SEL11_MASK                       (0x1F << 15)
#define APSRAM_CTRL_RX_DLY_SEL11_SHIFT                      (15)

// reg_0cc
#define APSRAM_CTRL_RX_DLY_SEL12(n)                         (((n) & 0x1F) << 0)
#define APSRAM_CTRL_RX_DLY_SEL12_MASK                       (0x1F << 0)
#define APSRAM_CTRL_RX_DLY_SEL12_SHIFT                      (0)
#define APSRAM_CTRL_RX_DLY_SEL13(n)                         (((n) & 0x1F) << 5)
#define APSRAM_CTRL_RX_DLY_SEL13_MASK                       (0x1F << 5)
#define APSRAM_CTRL_RX_DLY_SEL13_SHIFT                      (5)
#define APSRAM_CTRL_RX_DLY_SEL14(n)                         (((n) & 0x1F) << 10)
#define APSRAM_CTRL_RX_DLY_SEL14_MASK                       (0x1F << 10)
#define APSRAM_CTRL_RX_DLY_SEL14_SHIFT                      (10)
#define APSRAM_CTRL_RX_DLY_SEL15(n)                         (((n) & 0x1F) << 15)
#define APSRAM_CTRL_RX_DLY_SEL15_MASK                       (0x1F << 15)
#define APSRAM_CTRL_RX_DLY_SEL15_SHIFT                      (15)
#define APSRAM_CTRL_RX_DLY_IGNORE                           (1 << 20)

// reg_0d0
#define APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_0(n)            (((n) & 0xFF) << 0)
#define APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_0_MASK          (0xFF << 0)
#define APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_0_SHIFT         (0)
#define APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_1(n)            (((n) & 0xFF) << 8)
#define APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_1_MASK          (0xFF << 8)
#define APSRAM_CTRL_REG_APSRAM_RX_DLY_RANGE_1_SHIFT         (8)
#define APSRAM_CTRL_REG_RCLK0_SRC_SEL                       (1 << 16)
#define APSRAM_CTRL_REG_RCLK1_SRC_SEL                       (1 << 17)
#define APSRAM_CTRL_REG_APSRAM_TX_CLK0_DLY_RANGE            (1 << 18)
#define APSRAM_CTRL_REG_APSRAM_TX_CLK1_DLY_RANGE            (1 << 19)
#define APSRAM_CTRL_REG_APSRAM_TX_DLY_SEL_0(n)              (((n) & 0xF) << 20)
#define APSRAM_CTRL_REG_APSRAM_TX_DLY_SEL_0_MASK            (0xF << 20)
#define APSRAM_CTRL_REG_APSRAM_TX_DLY_SEL_0_SHIFT           (20)
#define APSRAM_CTRL_REG_APSRAM_TX_DLY_SEL_1(n)              (((n) & 0xF) << 24)
#define APSRAM_CTRL_REG_APSRAM_TX_DLY_SEL_1_MASK            (0xF << 24)
#define APSRAM_CTRL_REG_APSRAM_TX_DLY_SEL_1_SHIFT           (24)

// reg_0d4
#define APSRAM_CTRL_REG_POWER0_DR                           (1 << 0)
#define APSRAM_CTRL_REG_POWER1_DR                           (1 << 1)
#define APSRAM_CTRL_REG_DRAM_WLACT(n)                       (((n) & 0xFF) << 2)
#define APSRAM_CTRL_REG_DRAM_WLACT_MASK                     (0xFF << 2)
#define APSRAM_CTRL_REG_DRAM_WLACT_SHIFT                    (2)
#define APSRAM_CTRL_REG_DRAM_PDN(n)                         (((n) & 0x3) << 10)
#define APSRAM_CTRL_REG_DRAM_PDN_MASK                       (0x3 << 10)
#define APSRAM_CTRL_REG_DRAM_PDN_SHIFT                      (10)
#define APSRAM_CTRL_REG_DRAM_RESETB                         (1 << 12)

// reg_0d8
#define APSRAM_CTRL_CP_FSM_STATE_DR                         (1 << 0)
#define APSRAM_CTRL_CP_FSM_STATE_REG(n)                     (((n) & 0x1F) << 1)
#define APSRAM_CTRL_CP_FSM_STATE_REG_MASK                   (0x1F << 1)
#define APSRAM_CTRL_CP_FSM_STATE_REG_SHIFT                  (1)

// reg_0e0
#define APSRAM_CTRL_WIB_EMPTY                               (1 << 0)
#define APSRAM_CTRL_WIB_COUNT(n)                            (((n) & 0xFF) << 1)
#define APSRAM_CTRL_WIB_COUNT_MASK                          (0xFF << 1)
#define APSRAM_CTRL_WIB_COUNT_SHIFT                         (1)
#define APSRAM_CTRL_RIB_EMPTY                               (1 << 9)
#define APSRAM_CTRL_RIB_COUNT(n)                            (((n) & 0xFF) << 10)
#define APSRAM_CTRL_RIB_COUNT_MASK                          (0xFF << 10)
#define APSRAM_CTRL_RIB_COUNT_SHIFT                         (10)
#define APSRAM_CTRL_WGS_EMPTY                               (1 << 18)
#define APSRAM_CTRL_RGS_EMPTY                               (1 << 19)

// reg_0e4
#define APSRAM_CTRL_WR_ADDR_STS(n)                          (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_WR_ADDR_STS_MASK                        (0xFFFFFFFF << 0)
#define APSRAM_CTRL_WR_ADDR_STS_SHIFT                       (0)

// reg_0e8
#define APSRAM_CTRL_AXI_WR_ADDR_0(n)                        (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_AXI_WR_ADDR_0_MASK                      (0xFFFFFFFF << 0)
#define APSRAM_CTRL_AXI_WR_ADDR_0_SHIFT                     (0)

// reg_0ec
#define APSRAM_CTRL_AXI_WR_ADDR_1(n)                        (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_AXI_WR_ADDR_1_MASK                      (0xFFFFFFFF << 0)
#define APSRAM_CTRL_AXI_WR_ADDR_1_SHIFT                     (0)

// reg_0f0
#define APSRAM_CTRL_AXI_RD_ADDR_0(n)                        (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_AXI_RD_ADDR_0_MASK                      (0xFFFFFFFF << 0)
#define APSRAM_CTRL_AXI_RD_ADDR_0_SHIFT                     (0)

// reg_0f4
#define APSRAM_CTRL_AXI_RD_ADDR_1(n)                        (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_AXI_RD_ADDR_1_MASK                      (0xFFFFFFFF << 0)
#define APSRAM_CTRL_AXI_RD_ADDR_1_SHIFT                     (0)

// reg_0f8
#define APSRAM_CTRL_RX_VALID_STS(n)                         (((n) & 0xFFFF) << 0)
#define APSRAM_CTRL_RX_VALID_STS_MASK                       (0xFFFF << 0)
#define APSRAM_CTRL_RX_VALID_STS_SHIFT                      (0)

// reg_0fc
#define APSRAM_CTRL_TPORT_SEL(n)                            (((n) & 0x3) << 0)
#define APSRAM_CTRL_TPORT_SEL_MASK                          (0x3 << 0)
#define APSRAM_CTRL_TPORT_SEL_SHIFT                         (0)

// reg_100
#define APSRAM_CTRL_BUSY                                    (1 << 0)
#define APSRAM_CTRL_RESERVED(n)                             (((n) & 0x1F) << 1)
#define APSRAM_CTRL_RESERVED_MASK                           (0x1F << 1)
#define APSRAM_CTRL_RESERVED_SHIFT                          (1)
#define APSRAM_CTRL_WB_EMPTY                                (1 << 6)
#define APSRAM_CTRL_RB_EMPTY                                (1 << 7)
#define APSRAM_CTRL_CP_FSM_STATE(n)                         (((n) & 0x1F) << 8)
#define APSRAM_CTRL_CP_FSM_STATE_MASK                       (0x1F << 8)
#define APSRAM_CTRL_CP_FSM_STATE_SHIFT                      (8)
#define APSRAM_CTRL_CFG_STATUS_0(n)                         (((n) & 0x7) << 13)
#define APSRAM_CTRL_CFG_STATUS_0_MASK                       (0x7 << 13)
#define APSRAM_CTRL_CFG_STATUS_0_SHIFT                      (13)
#define APSRAM_CTRL_CFG_STATUS_1(n)                         (((n) & 0x7) << 16)
#define APSRAM_CTRL_CFG_STATUS_1_MASK                       (0x7 << 16)
#define APSRAM_CTRL_CFG_STATUS_1_SHIFT                      (16)
#define APSRAM_CTRL_RST_INIT_STATUS(n)                      (((n) & 0x3) << 19)
#define APSRAM_CTRL_RST_INIT_STATUS_MASK                    (0x3 << 19)
#define APSRAM_CTRL_RST_INIT_STATUS_SHIFT                   (19)
#define APSRAM_CTRL_WB_FILL_LEVEL(n)                        (((n) & 0x3F) << 21)
#define APSRAM_CTRL_WB_FILL_LEVEL_MASK                      (0x3F << 21)
#define APSRAM_CTRL_WB_FILL_LEVEL_SHIFT                     (21)

// reg_104
#define APSRAM_CTRL_RD_ADDR_STS(n)                          (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_RD_ADDR_STS_MASK                        (0xFFFFFFFF << 0)
#define APSRAM_CTRL_RD_ADDR_STS_SHIFT                       (0)

// reg_108
#define APSRAM_CTRL_EN_CLK_DR                               (1 << 0)
#define APSRAM_CTRL_PWR_UP_REQ                              (1 << 1)
#define APSRAM_CTRL_INIT_BYPASS                             (1 << 2)
#define APSRAM_CTRL_INIT_DONE_REQ                           (1 << 3)

// reg_10c
#define APSRAM_CTRL_WR_QOS8_PRIORITY(n)                     (((n) & 0xF) << 0)
#define APSRAM_CTRL_WR_QOS8_PRIORITY_MASK                   (0xF << 0)
#define APSRAM_CTRL_WR_QOS8_PRIORITY_SHIFT                  (0)
#define APSRAM_CTRL_WR_QOS9_PRIORITY(n)                     (((n) & 0xF) << 4)
#define APSRAM_CTRL_WR_QOS9_PRIORITY_MASK                   (0xF << 4)
#define APSRAM_CTRL_WR_QOS9_PRIORITY_SHIFT                  (4)
#define APSRAM_CTRL_WR_QOS10_PRIORITY(n)                    (((n) & 0xF) << 8)
#define APSRAM_CTRL_WR_QOS10_PRIORITY_MASK                  (0xF << 8)
#define APSRAM_CTRL_WR_QOS10_PRIORITY_SHIFT                 (8)
#define APSRAM_CTRL_WR_QOS11_PRIORITY(n)                    (((n) & 0xF) << 12)
#define APSRAM_CTRL_WR_QOS11_PRIORITY_MASK                  (0xF << 12)
#define APSRAM_CTRL_WR_QOS11_PRIORITY_SHIFT                 (12)
#define APSRAM_CTRL_WR_QOS12_PRIORITY(n)                    (((n) & 0xF) << 16)
#define APSRAM_CTRL_WR_QOS12_PRIORITY_MASK                  (0xF << 16)
#define APSRAM_CTRL_WR_QOS12_PRIORITY_SHIFT                 (16)
#define APSRAM_CTRL_WR_QOS13_PRIORITY(n)                    (((n) & 0xF) << 20)
#define APSRAM_CTRL_WR_QOS13_PRIORITY_MASK                  (0xF << 20)
#define APSRAM_CTRL_WR_QOS13_PRIORITY_SHIFT                 (20)
#define APSRAM_CTRL_WR_QOS14_PRIORITY(n)                    (((n) & 0xF) << 24)
#define APSRAM_CTRL_WR_QOS14_PRIORITY_MASK                  (0xF << 24)
#define APSRAM_CTRL_WR_QOS14_PRIORITY_SHIFT                 (24)
#define APSRAM_CTRL_WR_QOS15_PRIORITY(n)                    (((n) & 0xF) << 28)
#define APSRAM_CTRL_WR_QOS15_PRIORITY_MASK                  (0xF << 28)
#define APSRAM_CTRL_WR_QOS15_PRIORITY_SHIFT                 (28)

// reg_110
#define APSRAM_CTRL_RD_QOS8_PRIORITY(n)                     (((n) & 0xF) << 0)
#define APSRAM_CTRL_RD_QOS8_PRIORITY_MASK                   (0xF << 0)
#define APSRAM_CTRL_RD_QOS8_PRIORITY_SHIFT                  (0)
#define APSRAM_CTRL_RD_QOS9_PRIORITY(n)                     (((n) & 0xF) << 4)
#define APSRAM_CTRL_RD_QOS9_PRIORITY_MASK                   (0xF << 4)
#define APSRAM_CTRL_RD_QOS9_PRIORITY_SHIFT                  (4)
#define APSRAM_CTRL_RD_QOS10_PRIORITY(n)                    (((n) & 0xF) << 8)
#define APSRAM_CTRL_RD_QOS10_PRIORITY_MASK                  (0xF << 8)
#define APSRAM_CTRL_RD_QOS10_PRIORITY_SHIFT                 (8)
#define APSRAM_CTRL_RD_QOS11_PRIORITY(n)                    (((n) & 0xF) << 12)
#define APSRAM_CTRL_RD_QOS11_PRIORITY_MASK                  (0xF << 12)
#define APSRAM_CTRL_RD_QOS11_PRIORITY_SHIFT                 (12)
#define APSRAM_CTRL_RD_QOS12_PRIORITY(n)                    (((n) & 0xF) << 16)
#define APSRAM_CTRL_RD_QOS12_PRIORITY_MASK                  (0xF << 16)
#define APSRAM_CTRL_RD_QOS12_PRIORITY_SHIFT                 (16)
#define APSRAM_CTRL_RD_QOS13_PRIORITY(n)                    (((n) & 0xF) << 20)
#define APSRAM_CTRL_RD_QOS13_PRIORITY_MASK                  (0xF << 20)
#define APSRAM_CTRL_RD_QOS13_PRIORITY_SHIFT                 (20)
#define APSRAM_CTRL_RD_QOS14_PRIORITY(n)                    (((n) & 0xF) << 24)
#define APSRAM_CTRL_RD_QOS14_PRIORITY_MASK                  (0xF << 24)
#define APSRAM_CTRL_RD_QOS14_PRIORITY_SHIFT                 (24)
#define APSRAM_CTRL_RD_QOS15_PRIORITY(n)                    (((n) & 0xF) << 28)
#define APSRAM_CTRL_RD_QOS15_PRIORITY_MASK                  (0xF << 28)
#define APSRAM_CTRL_RD_QOS15_PRIORITY_SHIFT                 (28)

// reg_114
#define APSRAM_CTRL_READ_FILL_PRIORITY_8_16THS(n)           (((n) & 0xF) << 0)
#define APSRAM_CTRL_READ_FILL_PRIORITY_8_16THS_MASK         (0xF << 0)
#define APSRAM_CTRL_READ_FILL_PRIORITY_8_16THS_SHIFT        (0)
#define APSRAM_CTRL_READ_FILL_PRIORITY_9_16THS(n)           (((n) & 0xF) << 4)
#define APSRAM_CTRL_READ_FILL_PRIORITY_9_16THS_MASK         (0xF << 4)
#define APSRAM_CTRL_READ_FILL_PRIORITY_9_16THS_SHIFT        (4)
#define APSRAM_CTRL_READ_FILL_PRIORITY_10_16THS(n)          (((n) & 0xF) << 8)
#define APSRAM_CTRL_READ_FILL_PRIORITY_10_16THS_MASK        (0xF << 8)
#define APSRAM_CTRL_READ_FILL_PRIORITY_10_16THS_SHIFT       (8)
#define APSRAM_CTRL_READ_FILL_PRIORITY_11_16THS(n)          (((n) & 0xF) << 12)
#define APSRAM_CTRL_READ_FILL_PRIORITY_11_16THS_MASK        (0xF << 12)
#define APSRAM_CTRL_READ_FILL_PRIORITY_11_16THS_SHIFT       (12)
#define APSRAM_CTRL_READ_FILL_PRIORITY_12_16THS(n)          (((n) & 0xF) << 16)
#define APSRAM_CTRL_READ_FILL_PRIORITY_12_16THS_MASK        (0xF << 16)
#define APSRAM_CTRL_READ_FILL_PRIORITY_12_16THS_SHIFT       (16)
#define APSRAM_CTRL_READ_FILL_PRIORITY_13_16THS(n)          (((n) & 0xF) << 20)
#define APSRAM_CTRL_READ_FILL_PRIORITY_13_16THS_MASK        (0xF << 20)
#define APSRAM_CTRL_READ_FILL_PRIORITY_13_16THS_SHIFT       (20)
#define APSRAM_CTRL_READ_FILL_PRIORITY_14_16THS(n)          (((n) & 0xF) << 24)
#define APSRAM_CTRL_READ_FILL_PRIORITY_14_16THS_MASK        (0xF << 24)
#define APSRAM_CTRL_READ_FILL_PRIORITY_14_16THS_SHIFT       (24)
#define APSRAM_CTRL_READ_FILL_PRIORITY_15_16THS(n)          (((n) & 0xF) << 28)
#define APSRAM_CTRL_READ_FILL_PRIORITY_15_16THS_MASK        (0xF << 28)
#define APSRAM_CTRL_READ_FILL_PRIORITY_15_16THS_SHIFT       (28)

// reg_118
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_8_16THS(n)          (((n) & 0xF) << 0)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_8_16THS_MASK        (0xF << 0)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_8_16THS_SHIFT       (0)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_9_16THS(n)          (((n) & 0xF) << 4)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_9_16THS_MASK        (0xF << 4)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_9_16THS_SHIFT       (4)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_10_16THS(n)         (((n) & 0xF) << 8)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_10_16THS_MASK       (0xF << 8)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_10_16THS_SHIFT      (8)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_11_16THS(n)         (((n) & 0xF) << 12)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_11_16THS_MASK       (0xF << 12)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_11_16THS_SHIFT      (12)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_12_16THS(n)         (((n) & 0xF) << 16)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_12_16THS_MASK       (0xF << 16)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_12_16THS_SHIFT      (16)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_13_16THS(n)         (((n) & 0xF) << 20)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_13_16THS_MASK       (0xF << 20)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_13_16THS_SHIFT      (20)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_14_16THS(n)         (((n) & 0xF) << 24)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_14_16THS_MASK       (0xF << 24)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_14_16THS_SHIFT      (24)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_15_16THS(n)         (((n) & 0xF) << 28)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_15_16THS_MASK       (0xF << 28)
#define APSRAM_CTRL_WRITE_FILL_PRIORITY_15_16THS_SHIFT      (28)

// reg_11c
#define APSRAM_CTRL_BIST_DATA_MODE                          (1 << 0)

// reg_120
#define APSRAM_CTRL_QOS0_TIMEOUT(n)                         (((n) & 0xF) << 0)
#define APSRAM_CTRL_QOS0_TIMEOUT_MASK                       (0xF << 0)
#define APSRAM_CTRL_QOS0_TIMEOUT_SHIFT                      (0)
#define APSRAM_CTRL_QOS1_TIMEOUT(n)                         (((n) & 0xF) << 4)
#define APSRAM_CTRL_QOS1_TIMEOUT_MASK                       (0xF << 4)
#define APSRAM_CTRL_QOS1_TIMEOUT_SHIFT                      (4)
#define APSRAM_CTRL_QOS2_TIMEOUT(n)                         (((n) & 0xF) << 8)
#define APSRAM_CTRL_QOS2_TIMEOUT_MASK                       (0xF << 8)
#define APSRAM_CTRL_QOS2_TIMEOUT_SHIFT                      (8)
#define APSRAM_CTRL_QOS3_TIMEOUT(n)                         (((n) & 0xF) << 12)
#define APSRAM_CTRL_QOS3_TIMEOUT_MASK                       (0xF << 12)
#define APSRAM_CTRL_QOS3_TIMEOUT_SHIFT                      (12)
#define APSRAM_CTRL_QOS4_TIMEOUT(n)                         (((n) & 0xF) << 16)
#define APSRAM_CTRL_QOS4_TIMEOUT_MASK                       (0xF << 16)
#define APSRAM_CTRL_QOS4_TIMEOUT_SHIFT                      (16)
#define APSRAM_CTRL_QOS5_TIMEOUT(n)                         (((n) & 0xF) << 20)
#define APSRAM_CTRL_QOS5_TIMEOUT_MASK                       (0xF << 20)
#define APSRAM_CTRL_QOS5_TIMEOUT_SHIFT                      (20)
#define APSRAM_CTRL_QOS6_TIMEOUT(n)                         (((n) & 0xF) << 24)
#define APSRAM_CTRL_QOS6_TIMEOUT_MASK                       (0xF << 24)
#define APSRAM_CTRL_QOS6_TIMEOUT_SHIFT                      (24)
#define APSRAM_CTRL_QOS7_TIMEOUT(n)                         (((n) & 0xF) << 28)
#define APSRAM_CTRL_QOS7_TIMEOUT_MASK                       (0xF << 28)
#define APSRAM_CTRL_QOS7_TIMEOUT_SHIFT                      (28)

// reg_124
#define APSRAM_CTRL_QOS8_TIMEOUT(n)                         (((n) & 0xF) << 0)
#define APSRAM_CTRL_QOS8_TIMEOUT_MASK                       (0xF << 0)
#define APSRAM_CTRL_QOS8_TIMEOUT_SHIFT                      (0)
#define APSRAM_CTRL_QOS9_TIMEOUT(n)                         (((n) & 0xF) << 4)
#define APSRAM_CTRL_QOS9_TIMEOUT_MASK                       (0xF << 4)
#define APSRAM_CTRL_QOS9_TIMEOUT_SHIFT                      (4)
#define APSRAM_CTRL_QOS10_TIMEOUT(n)                        (((n) & 0xF) << 8)
#define APSRAM_CTRL_QOS10_TIMEOUT_MASK                      (0xF << 8)
#define APSRAM_CTRL_QOS10_TIMEOUT_SHIFT                     (8)
#define APSRAM_CTRL_QOS11_TIMEOUT(n)                        (((n) & 0xF) << 12)
#define APSRAM_CTRL_QOS11_TIMEOUT_MASK                      (0xF << 12)
#define APSRAM_CTRL_QOS11_TIMEOUT_SHIFT                     (12)
#define APSRAM_CTRL_QOS12_TIMEOUT(n)                        (((n) & 0xF) << 16)
#define APSRAM_CTRL_QOS12_TIMEOUT_MASK                      (0xF << 16)
#define APSRAM_CTRL_QOS12_TIMEOUT_SHIFT                     (16)
#define APSRAM_CTRL_QOS13_TIMEOUT(n)                        (((n) & 0xF) << 20)
#define APSRAM_CTRL_QOS13_TIMEOUT_MASK                      (0xF << 20)
#define APSRAM_CTRL_QOS13_TIMEOUT_SHIFT                     (20)
#define APSRAM_CTRL_QOS14_TIMEOUT(n)                        (((n) & 0xF) << 24)
#define APSRAM_CTRL_QOS14_TIMEOUT_MASK                      (0xF << 24)
#define APSRAM_CTRL_QOS14_TIMEOUT_SHIFT                     (24)
#define APSRAM_CTRL_QOS15_TIMEOUT(n)                        (((n) & 0xF) << 28)
#define APSRAM_CTRL_QOS15_TIMEOUT_MASK                      (0xF << 28)
#define APSRAM_CTRL_QOS15_TIMEOUT_SHIFT                     (28)

// reg_128
#define APSRAM_CTRL_WB_FULL_QOS_DR                          (1 << 0)
#define APSRAM_CTRL_WB_FULL_QOS(n)                          (((n) & 0xF) << 1)
#define APSRAM_CTRL_WB_FULL_QOS_MASK                        (0xF << 1)
#define APSRAM_CTRL_WB_FULL_QOS_SHIFT                       (1)

// reg_12c
#define APSRAM_CTRL_WB_FREE_SEL                             (1 << 0)
#define APSRAM_CTRL_RB_FREE_SEL                             (1 << 1)

// reg_130
#define APSRAM_CTRL_GWS_STALL_REQ                           (1 << 0)

// reg_134
#define APSRAM_CTRL_GWS_INVALIDATE_REQ                      (1 << 0)

// reg_138
#define APSRAM_CTRL_GRS_STALL_REQ                           (1 << 0)

// reg_140
#define APSRAM_CTRL_ROW_OPEN_TIMEOUT_EN                     (1 << 0)

// reg_144
#define APSRAM_CTRL_ROW_OPEN_TIMER(n)                       (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_ROW_OPEN_TIMER_MASK                     (0xFFFFFFFF << 0)
#define APSRAM_CTRL_ROW_OPEN_TIMER_SHIFT                    (0)

// reg_150
#define APSRAM_CTRL_READ_ESCALATION                         (1 << 0)
#define APSRAM_CTRL_READ_IN_BURST_PRIORITISATION            (1 << 1)
#define APSRAM_CTRL_READ_TIMEOUT_PRESCALAR(n)               (((n) & 0x7) << 2)
#define APSRAM_CTRL_READ_TIMEOUT_PRESCALAR_MASK             (0x7 << 2)
#define APSRAM_CTRL_READ_TIMEOUT_PRESCALAR_SHIFT            (2)

// reg_154
#define APSRAM_CTRL_BK_TIMEOUT_PRESCALAR(n)                 (((n) & 0x7) << 0)
#define APSRAM_CTRL_BK_TIMEOUT_PRESCALAR_MASK               (0x7 << 0)
#define APSRAM_CTRL_BK_TIMEOUT_PRESCALAR_SHIFT              (0)

// reg_158
#define APSRAM_CTRL_FORCE_AUTO_PRECHARGE                    (1 << 0)

// reg_160
#define APSRAM_CTRL_RF_SP_RTSEL(n)                          (((n) & 0x3) << 0)
#define APSRAM_CTRL_RF_SP_RTSEL_MASK                        (0x3 << 0)
#define APSRAM_CTRL_RF_SP_RTSEL_SHIFT                       (0)
#define APSRAM_CTRL_RF_SP_WTSEL(n)                          (((n) & 0x3) << 2)
#define APSRAM_CTRL_RF_SP_WTSEL_MASK                        (0x3 << 2)
#define APSRAM_CTRL_RF_SP_WTSEL_SHIFT                       (2)
#define APSRAM_CTRL_RF_SP_SD                                (1 << 4)
#define APSRAM_CTRL_RF_SP_DSLP                              (1 << 5)

// reg_180
#define APSRAM_CTRL_BK_CCD_S_EN                             (1 << 0)
#define APSRAM_CTRL_BK_CCD_D_EN                             (1 << 1)
#define APSRAM_CTRL_BK_CCDMW_S_EN                           (1 << 2)
#define APSRAM_CTRL_BK_CCDMW_D_EN                           (1 << 3)
#define APSRAM_CTRL_T_CCD_S(n)                              (((n) & 0xF) << 4)
#define APSRAM_CTRL_T_CCD_S_MASK                            (0xF << 4)
#define APSRAM_CTRL_T_CCD_S_SHIFT                           (4)
#define APSRAM_CTRL_T_CCD_D(n)                              (((n) & 0xF) << 8)
#define APSRAM_CTRL_T_CCD_D_MASK                            (0xF << 8)
#define APSRAM_CTRL_T_CCD_D_SHIFT                           (8)
#define APSRAM_CTRL_T_CCDMW_S(n)                            (((n) & 0xF) << 12)
#define APSRAM_CTRL_T_CCDMW_S_MASK                          (0xF << 12)
#define APSRAM_CTRL_T_CCDMW_S_SHIFT                         (12)
#define APSRAM_CTRL_T_CCDMW_D(n)                            (((n) & 0xF) << 16)
#define APSRAM_CTRL_T_CCDMW_D_MASK                          (0xF << 16)
#define APSRAM_CTRL_T_CCDMW_D_SHIFT                         (16)

// reg_190
#define APSRAM_CTRL_T_XP(n)                                 (((n) & 0x1F) << 0)
#define APSRAM_CTRL_T_XP_MASK                               (0x1F << 0)
#define APSRAM_CTRL_T_XP_SHIFT                              (0)
#define APSRAM_CTRL_T_SRX(n)                                (((n) & 0xFF) << 5)
#define APSRAM_CTRL_T_SRX_MASK                              (0xFF << 5)
#define APSRAM_CTRL_T_SRX_SHIFT                             (5)

// reg_194
#define APSRAM_CTRL_T_XDPD(n)                               (((n) & 0xFFFFF) << 0)
#define APSRAM_CTRL_T_XDPD_MASK                             (0xFFFFF << 0)
#define APSRAM_CTRL_T_XDPD_SHIFT                            (0)

// reg_198
#define APSRAM_CTRL_T_PD(n)                                 (((n) & 0xFF) << 0)
#define APSRAM_CTRL_T_PD_MASK                               (0xFF << 0)
#define APSRAM_CTRL_T_PD_SHIFT                              (0)
#define APSRAM_CTRL_T_SRF(n)                                (((n) & 0x7FF) << 8)
#define APSRAM_CTRL_T_SRF_MASK                              (0x7FF << 8)
#define APSRAM_CTRL_T_SRF_SHIFT                             (8)

// reg_19c
#define APSRAM_CTRL_T_DPD(n)                                (((n) & 0x7FFFF) << 0)
#define APSRAM_CTRL_T_DPD_MASK                              (0x7FFFF << 0)
#define APSRAM_CTRL_T_DPD_SHIFT                             (0)

// reg_1a0
#define APSRAM_CTRL_REG_ADR_EXT                             (1 << 0)

// reg_1a4
#define APSRAM_CTRL_APSRAM_REF_HP                           (1 << 0)
#define APSRAM_CTRL_APSRAM_REF_ARB_SEL(n)                   (((n) & 0x7) << 1)
#define APSRAM_CTRL_APSRAM_REF_ARB_SEL_MASK                 (0x7 << 1)
#define APSRAM_CTRL_APSRAM_REF_ARB_SEL_SHIFT                (1)

// reg_1b0
#define APSRAM_CTRL_REG_APSRAM_CAP_0(n)                     (((n) & 0x7) << 0)
#define APSRAM_CTRL_REG_APSRAM_CAP_0_MASK                   (0x7 << 0)
#define APSRAM_CTRL_REG_APSRAM_CAP_0_SHIFT                  (0)
#define APSRAM_CTRL_SCAN_FAIL_0                             (1 << 3)
#define APSRAM_CTRL_SCAN_DONE_0                             (1 << 4)
#define APSRAM_CTRL_REG_SCAN_INOUT_EN_0                     (1 << 5)
#define APSRAM_CTRL_REG_SCAN_BYPASS_EN_0                    (1 << 6)
#define APSRAM_CTRL_REG_APSRAM_CAP_1(n)                     (((n) & 0x7) << 7)
#define APSRAM_CTRL_REG_APSRAM_CAP_1_MASK                   (0x7 << 7)
#define APSRAM_CTRL_REG_APSRAM_CAP_1_SHIFT                  (7)
#define APSRAM_CTRL_SCAN_FAIL_1                             (1 << 10)
#define APSRAM_CTRL_SCAN_DONE_1                             (1 << 11)
#define APSRAM_CTRL_REG_SCAN_INOUT_EN_1                     (1 << 12)
#define APSRAM_CTRL_REG_SCAN_BYPASS_EN_1                    (1 << 13)

// reg_1b4
#define APSRAM_CTRL_PIO_DRAM_BYPASS_EN_0                    (1 << 0)
#define APSRAM_CTRL_PIO_DRAM_RESET_N_0                      (1 << 1)
#define APSRAM_CTRL_PIO_DRAM_BYPASS_EN_1                    (1 << 2)
#define APSRAM_CTRL_PIO_DRAM_RESET_N_1                      (1 << 3)

// reg_1b8
#define APSRAM_CTRL_DDRV_SCAN_CKDIV(n)                      (((n) & 0x7) << 0)
#define APSRAM_CTRL_DDRV_SCAN_CKDIV_MASK                    (0x7 << 0)
#define APSRAM_CTRL_DDRV_SCAN_CKDIV_SHIFT                   (0)

// reg_1c0
#define APSRAM_CTRL_BK_RW_ARB_MODE(n)                       (((n) & 0x3) << 0)
#define APSRAM_CTRL_BK_RW_ARB_MODE_MASK                     (0x3 << 0)
#define APSRAM_CTRL_BK_RW_ARB_MODE_SHIFT                    (0)

// reg_200
#define APSRAM_CTRL_PMU_MONITOR_START                       (1 << 0)
#define APSRAM_CTRL_PMU_MONITOR_END                         (1 << 1)
#define APSRAM_CTRL_PMU_MONITOR_STS                         (1 << 2)
#define APSRAM_CTRL_PMU_MONITOR_START_1                     (1 << 3)
#define APSRAM_CTRL_PMU_MONITOR_END_1                       (1 << 4)
#define APSRAM_CTRL_PMU_MONITOR_STS_1                       (1 << 5)

// reg_204
#define APSRAM_CTRL_PMU_MONITOR_CYC_S0_0(n)                 (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S0_0_MASK               (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S0_0_SHIFT              (0)

// reg_208
#define APSRAM_CTRL_PMU_MONITOR_CYC_S0_1(n)                 (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S0_1_MASK               (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S0_1_SHIFT              (0)

// reg_20c
#define APSRAM_CTRL_PMU_TOL_MON_CLK_CYCLE0(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_TOL_MON_CLK_CYCLE0_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_TOL_MON_CLK_CYCLE0_SHIFT            (0)

// reg_210
#define APSRAM_CTRL_PMU_TOL_WR_DATA_BYTES0(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_TOL_WR_DATA_BYTES0_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_TOL_WR_DATA_BYTES0_SHIFT            (0)

// reg_214
#define APSRAM_CTRL_PMU_TOL_RD_DATA_BYTES0(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_TOL_RD_DATA_BYTES0_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_TOL_RD_DATA_BYTES0_SHIFT            (0)

// reg_218
#define APSRAM_CTRL_PMU_TOL_MON_CLK_CYCLE1(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_TOL_MON_CLK_CYCLE1_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_TOL_MON_CLK_CYCLE1_SHIFT            (0)

// reg_21c
#define APSRAM_CTRL_PMU_TOL_WR_DATA_BYTES1(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_TOL_WR_DATA_BYTES1_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_TOL_WR_DATA_BYTES1_SHIFT            (0)

// reg_220
#define APSRAM_CTRL_PMU_TOL_RD_DATA_BYTES1(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_TOL_RD_DATA_BYTES1_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_TOL_RD_DATA_BYTES1_SHIFT            (0)

// reg_224
#define APSRAM_CTRL_SEL_ID0_MONITOR_S0(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_S0_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_S0_SHIFT                (0)

// reg_228
#define APSRAM_CTRL_SEL_ID1_MONITOR_S0(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_S0_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_S0_SHIFT                (0)

// reg_22c
#define APSRAM_CTRL_SEL_ID2_MONITOR_S0(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_S0_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_S0_SHIFT                (0)

// reg_230
#define APSRAM_CTRL_SEL_ID3_MONITOR_S0(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_S0_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_S0_SHIFT                (0)

// reg_234
#define APSRAM_CTRL_SEL_ID_S0(n)                            (((n) & 0x7) << 0)
#define APSRAM_CTRL_SEL_ID_S0_MASK                          (0x7 << 0)
#define APSRAM_CTRL_SEL_ID_S0_SHIFT                         (0)

// reg_238
#define APSRAM_CTRL_SEL_ID_S1(n)                            (((n) & 0x7) << 0)
#define APSRAM_CTRL_SEL_ID_S1_MASK                          (0x7 << 0)
#define APSRAM_CTRL_SEL_ID_S1_SHIFT                         (0)

// reg_23c
#define APSRAM_CTRL_SEL_ID0_MONITOR_S1(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_S1_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_S1_SHIFT                (0)

// reg_240
#define APSRAM_CTRL_SEL_ID1_MONITOR_S1(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_S1_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_S1_SHIFT                (0)

// reg_244
#define APSRAM_CTRL_SEL_ID2_MONITOR_S1(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_S1_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_S1_SHIFT                (0)

// reg_248
#define APSRAM_CTRL_SEL_ID3_MONITOR_S1(n)                   (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_S1_MASK                 (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_S1_SHIFT                (0)

// reg_24c
#define APSRAM_CTRL_APSRAM_PCK_CLK_FORCE                    (1 << 0)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY(n)               (((n) & 0xFF) << 1)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_MASK             (0xFF << 1)
#define APSRAM_CTRL_APSRAM_PCK_ENTRY_DELAY_SHIFT            (1)

// reg_250
#define APSRAM_CTRL_WRITE_UNLOCK_CLR                        (1 << 0)

// reg_254
#define APSRAM_CTRL_WRITE_UNLOCK_SET                        (1 << 0)

// reg_260
#define APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S0(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S0_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S0_SHIFT           (0)

// reg_264
#define APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S0(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S0_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S0_SHIFT           (0)

// reg_268
#define APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S0(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S0_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S0_SHIFT           (0)

// reg_26c
#define APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S0(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S0_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S0_SHIFT           (0)

// reg_270
#define APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S1(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S1_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID0_MONITOR_MASK_S1_SHIFT           (0)

// reg_274
#define APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S1(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S1_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID1_MONITOR_MASK_S1_SHIFT           (0)

// reg_278
#define APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S1(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S1_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID2_MONITOR_MASK_S1_SHIFT           (0)

// reg_27c
#define APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S1(n)              (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S1_MASK            (0x1FFFF << 0)
#define APSRAM_CTRL_SEL_ID3_MONITOR_MASK_S1_SHIFT           (0)

// reg_280
#define APSRAM_CTRL_PMU_MONITOR_CYC_S1_0(n)                 (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S1_0_MASK               (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S1_0_SHIFT              (0)

// reg_284
#define APSRAM_CTRL_PMU_MONITOR_CYC_S1_1(n)                 (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S1_1_MASK               (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PMU_MONITOR_CYC_S1_1_SHIFT              (0)

// reg_288
#define APSRAM_CTRL_MONITOR_SYNC_S0                         (1 << 0)
#define APSRAM_CTRL_MONITOR_SYNC_S1                         (1 << 1)

// reg_28c
#define APSRAM_CTRL_SEL_PERF_IDX_S0(n)                      (((n) & 0x3) << 0)
#define APSRAM_CTRL_SEL_PERF_IDX_S0_MASK                    (0x3 << 0)
#define APSRAM_CTRL_SEL_PERF_IDX_S0_SHIFT                   (0)
#define APSRAM_CTRL_SEL_PERF_IDX_S1(n)                      (((n) & 0x3) << 2)
#define APSRAM_CTRL_SEL_PERF_IDX_S1_MASK                    (0x3 << 2)
#define APSRAM_CTRL_SEL_PERF_IDX_S1_SHIFT                   (2)
#define APSRAM_CTRL_SEL_LAT_IDX_S0(n)                       (((n) & 0x3) << 4)
#define APSRAM_CTRL_SEL_LAT_IDX_S0_MASK                     (0x3 << 4)
#define APSRAM_CTRL_SEL_LAT_IDX_S0_SHIFT                    (4)
#define APSRAM_CTRL_SEL_LAT_IDX_S1(n)                       (((n) & 0x3) << 6)
#define APSRAM_CTRL_SEL_LAT_IDX_S1_MASK                     (0x3 << 6)
#define APSRAM_CTRL_SEL_LAT_IDX_S1_SHIFT                    (6)

// reg_290
#define APSRAM_CTRL_PP_SEL_PERF_IDX_S0(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_PP_SEL_PERF_IDX_S0_MASK                 (0x7 << 0)
#define APSRAM_CTRL_PP_SEL_PERF_IDX_S0_SHIFT                (0)
#define APSRAM_CTRL_PP_SEL_PERF_IDX_S1(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_PP_SEL_PERF_IDX_S1_MASK                 (0x7 << 3)
#define APSRAM_CTRL_PP_SEL_PERF_IDX_S1_SHIFT                (3)

// reg_294
#define APSRAM_CTRL_PP_MAX_RLATENCY_S0(n)                   (((n) & 0xFFFF) << 0)
#define APSRAM_CTRL_PP_MAX_RLATENCY_S0_MASK                 (0xFFFF << 0)
#define APSRAM_CTRL_PP_MAX_RLATENCY_S0_SHIFT                (0)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S0_1(n)               (((n) & 0xFFFF) << 16)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S0_1_MASK             (0xFFFF << 16)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S0_1_SHIFT            (16)

// reg_298
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S0_0(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S0_0_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S0_0_SHIFT            (0)

// reg_29c
#define APSRAM_CTRL_PP_RTRANS_CNT_S0(n)                     (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_RTRANS_CNT_S0_MASK                   (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_RTRANS_CNT_S0_SHIFT                  (0)

// reg_2a0
#define APSRAM_CTRL_PP_RID_S0(n)                            (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_PP_RID_S0_MASK                          (0x1FFFF << 0)
#define APSRAM_CTRL_PP_RID_S0_SHIFT                         (0)
#define APSRAM_CTRL_PP_SEL_RLAT_IDX_S0(n)                   (((n) & 0x7) << 17)
#define APSRAM_CTRL_PP_SEL_RLAT_IDX_S0_MASK                 (0x7 << 17)
#define APSRAM_CTRL_PP_SEL_RLAT_IDX_S0_SHIFT                (17)

// reg_2a4
#define APSRAM_CTRL_PP_MAX_WLATENCY_S0(n)                   (((n) & 0xFFFF) << 0)
#define APSRAM_CTRL_PP_MAX_WLATENCY_S0_MASK                 (0xFFFF << 0)
#define APSRAM_CTRL_PP_MAX_WLATENCY_S0_SHIFT                (0)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S0_1(n)               (((n) & 0xFFFF) << 16)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S0_1_MASK             (0xFFFF << 16)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S0_1_SHIFT            (16)

// reg_2a8
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S0_0(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S0_0_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S0_0_SHIFT            (0)

// reg_2ac
#define APSRAM_CTRL_PP_WTRANS_CNT_S0(n)                     (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_WTRANS_CNT_S0_MASK                   (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_WTRANS_CNT_S0_SHIFT                  (0)

// reg_2b0
#define APSRAM_CTRL_PP_WID_S0(n)                            (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_PP_WID_S0_MASK                          (0x1FFFF << 0)
#define APSRAM_CTRL_PP_WID_S0_SHIFT                         (0)
#define APSRAM_CTRL_PP_SEL_WLAT_IDX_S0(n)                   (((n) & 0x7) << 17)
#define APSRAM_CTRL_PP_SEL_WLAT_IDX_S0_MASK                 (0x7 << 17)
#define APSRAM_CTRL_PP_SEL_WLAT_IDX_S0_SHIFT                (17)

// reg_2b4
#define APSRAM_CTRL_PP_MAX_RLATENCY_S1(n)                   (((n) & 0xFFFF) << 0)
#define APSRAM_CTRL_PP_MAX_RLATENCY_S1_MASK                 (0xFFFF << 0)
#define APSRAM_CTRL_PP_MAX_RLATENCY_S1_SHIFT                (0)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S1_1(n)               (((n) & 0xFFFF) << 16)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S1_1_MASK             (0xFFFF << 16)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S1_1_SHIFT            (16)

// reg_2b8
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S1_0(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S1_0_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_TOTAL_RLATENCY_S1_0_SHIFT            (0)

// reg_2bc
#define APSRAM_CTRL_PP_RTRANS_CNT_S1(n)                     (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_RTRANS_CNT_S1_MASK                   (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_RTRANS_CNT_S1_SHIFT                  (0)

// reg_2c0
#define APSRAM_CTRL_PP_RID_S1(n)                            (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_PP_RID_S1_MASK                          (0x1FFFF << 0)
#define APSRAM_CTRL_PP_RID_S1_SHIFT                         (0)
#define APSRAM_CTRL_PP_SEL_RLAT_IDX_S1(n)                   (((n) & 0x7) << 17)
#define APSRAM_CTRL_PP_SEL_RLAT_IDX_S1_MASK                 (0x7 << 17)
#define APSRAM_CTRL_PP_SEL_RLAT_IDX_S1_SHIFT                (17)

// reg_2c4
#define APSRAM_CTRL_PP_MAX_WLATENCY_S1(n)                   (((n) & 0xFFFF) << 0)
#define APSRAM_CTRL_PP_MAX_WLATENCY_S1_MASK                 (0xFFFF << 0)
#define APSRAM_CTRL_PP_MAX_WLATENCY_S1_SHIFT                (0)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S1_1(n)               (((n) & 0xFFFF) << 16)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S1_1_MASK             (0xFFFF << 16)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S1_1_SHIFT            (16)

// reg_2c8
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S1_0(n)               (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S1_0_MASK             (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_TOTAL_WLATENCY_S1_0_SHIFT            (0)

// reg_2cc
#define APSRAM_CTRL_PP_WTRANS_CNT_S1(n)                     (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_PP_WTRANS_CNT_S1_MASK                   (0xFFFFFFFF << 0)
#define APSRAM_CTRL_PP_WTRANS_CNT_S1_SHIFT                  (0)

// reg_2d0
#define APSRAM_CTRL_PP_WID_S1(n)                            (((n) & 0x1FFFF) << 0)
#define APSRAM_CTRL_PP_WID_S1_MASK                          (0x1FFFF << 0)
#define APSRAM_CTRL_PP_WID_S1_SHIFT                         (0)
#define APSRAM_CTRL_PP_SEL_WLAT_IDX_S1(n)                   (((n) & 0x7) << 17)
#define APSRAM_CTRL_PP_SEL_WLAT_IDX_S1_MASK                 (0x7 << 17)
#define APSRAM_CTRL_PP_SEL_WLAT_IDX_S1_SHIFT                (17)

// reg_300
#define APSRAM_CTRL_DRAM0_MUX_BA0_IDX(n)                    (((n) & 0x3) << 0)
#define APSRAM_CTRL_DRAM0_MUX_BA0_IDX_MASK                  (0x3 << 0)
#define APSRAM_CTRL_DRAM0_MUX_BA0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM0_MUX_BA1_IDX(n)                    (((n) & 0x3) << 2)
#define APSRAM_CTRL_DRAM0_MUX_BA1_IDX_MASK                  (0x3 << 2)
#define APSRAM_CTRL_DRAM0_MUX_BA1_IDX_SHIFT                 (2)
#define APSRAM_CTRL_DRAM0_MUX_BA2_IDX(n)                    (((n) & 0x3) << 4)
#define APSRAM_CTRL_DRAM0_MUX_BA2_IDX_MASK                  (0x3 << 4)
#define APSRAM_CTRL_DRAM0_MUX_BA2_IDX_SHIFT                 (4)

// reg_304
#define APSRAM_CTRL_DRAM0_MUX_CA0_IDX(n)                    (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_CA0_IDX_MASK                  (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_CA0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM0_MUX_CA1_IDX(n)                    (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_CA1_IDX_MASK                  (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_CA1_IDX_SHIFT                 (3)
#define APSRAM_CTRL_DRAM0_MUX_CA2_IDX(n)                    (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_CA2_IDX_MASK                  (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_CA2_IDX_SHIFT                 (6)
#define APSRAM_CTRL_DRAM0_MUX_CA3_IDX(n)                    (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_CA3_IDX_MASK                  (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_CA3_IDX_SHIFT                 (9)
#define APSRAM_CTRL_DRAM0_MUX_CA4_IDX(n)                    (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_CA4_IDX_MASK                  (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_CA4_IDX_SHIFT                 (12)
#define APSRAM_CTRL_DRAM0_MUX_CA5_IDX(n)                    (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_CA5_IDX_MASK                  (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_CA5_IDX_SHIFT                 (15)
#define APSRAM_CTRL_DRAM0_MUX_CA6_IDX(n)                    (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_CA6_IDX_MASK                  (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_CA6_IDX_SHIFT                 (18)
#define APSRAM_CTRL_DRAM0_MUX_CA7_IDX(n)                    (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_CA7_IDX_MASK                  (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_CA7_IDX_SHIFT                 (21)

// reg_308
#define APSRAM_CTRL_DRAM0_MUX_RA0_IDX(n)                    (((n) & 0xF) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RA0_IDX_MASK                  (0xF << 0)
#define APSRAM_CTRL_DRAM0_MUX_RA0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM0_MUX_RA1_IDX(n)                    (((n) & 0xF) << 4)
#define APSRAM_CTRL_DRAM0_MUX_RA1_IDX_MASK                  (0xF << 4)
#define APSRAM_CTRL_DRAM0_MUX_RA1_IDX_SHIFT                 (4)
#define APSRAM_CTRL_DRAM0_MUX_RA2_IDX(n)                    (((n) & 0xF) << 8)
#define APSRAM_CTRL_DRAM0_MUX_RA2_IDX_MASK                  (0xF << 8)
#define APSRAM_CTRL_DRAM0_MUX_RA2_IDX_SHIFT                 (8)
#define APSRAM_CTRL_DRAM0_MUX_RA3_IDX(n)                    (((n) & 0xF) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RA3_IDX_MASK                  (0xF << 12)
#define APSRAM_CTRL_DRAM0_MUX_RA3_IDX_SHIFT                 (12)
#define APSRAM_CTRL_DRAM0_MUX_RA4_IDX(n)                    (((n) & 0xF) << 16)
#define APSRAM_CTRL_DRAM0_MUX_RA4_IDX_MASK                  (0xF << 16)
#define APSRAM_CTRL_DRAM0_MUX_RA4_IDX_SHIFT                 (16)
#define APSRAM_CTRL_DRAM0_MUX_RA5_IDX(n)                    (((n) & 0xF) << 20)
#define APSRAM_CTRL_DRAM0_MUX_RA5_IDX_MASK                  (0xF << 20)
#define APSRAM_CTRL_DRAM0_MUX_RA5_IDX_SHIFT                 (20)
#define APSRAM_CTRL_DRAM0_MUX_RA6_IDX(n)                    (((n) & 0xF) << 24)
#define APSRAM_CTRL_DRAM0_MUX_RA6_IDX_MASK                  (0xF << 24)
#define APSRAM_CTRL_DRAM0_MUX_RA6_IDX_SHIFT                 (24)
#define APSRAM_CTRL_DRAM0_MUX_RA7_IDX(n)                    (((n) & 0xF) << 28)
#define APSRAM_CTRL_DRAM0_MUX_RA7_IDX_MASK                  (0xF << 28)
#define APSRAM_CTRL_DRAM0_MUX_RA7_IDX_SHIFT                 (28)

// reg_30c
#define APSRAM_CTRL_DRAM0_MUX_RA8_IDX(n)                    (((n) & 0xF) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RA8_IDX_MASK                  (0xF << 0)
#define APSRAM_CTRL_DRAM0_MUX_RA8_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM0_MUX_RA9_IDX(n)                    (((n) & 0xF) << 4)
#define APSRAM_CTRL_DRAM0_MUX_RA9_IDX_MASK                  (0xF << 4)
#define APSRAM_CTRL_DRAM0_MUX_RA9_IDX_SHIFT                 (4)
#define APSRAM_CTRL_DRAM0_MUX_RA10_IDX(n)                   (((n) & 0xF) << 8)
#define APSRAM_CTRL_DRAM0_MUX_RA10_IDX_MASK                 (0xF << 8)
#define APSRAM_CTRL_DRAM0_MUX_RA10_IDX_SHIFT                (8)
#define APSRAM_CTRL_DRAM0_MUX_RA11_IDX(n)                   (((n) & 0xF) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RA11_IDX_MASK                 (0xF << 12)
#define APSRAM_CTRL_DRAM0_MUX_RA11_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_RA12_IDX(n)                   (((n) & 0xF) << 16)
#define APSRAM_CTRL_DRAM0_MUX_RA12_IDX_MASK                 (0xF << 16)
#define APSRAM_CTRL_DRAM0_MUX_RA12_IDX_SHIFT                (16)
#define APSRAM_CTRL_DRAM0_MUX_RA13_IDX(n)                   (((n) & 0xF) << 20)
#define APSRAM_CTRL_DRAM0_MUX_RA13_IDX_MASK                 (0xF << 20)
#define APSRAM_CTRL_DRAM0_MUX_RA13_IDX_SHIFT                (20)
#define APSRAM_CTRL_DRAM0_MUX_RA14_IDX(n)                   (((n) & 0xF) << 24)
#define APSRAM_CTRL_DRAM0_MUX_RA14_IDX_MASK                 (0xF << 24)
#define APSRAM_CTRL_DRAM0_MUX_RA14_IDX_SHIFT                (24)
#define APSRAM_CTRL_DRAM0_MUX_RA15_IDX(n)                   (((n) & 0xF) << 28)
#define APSRAM_CTRL_DRAM0_MUX_RA15_IDX_MASK                 (0xF << 28)
#define APSRAM_CTRL_DRAM0_MUX_RA15_IDX_SHIFT                (28)

// reg_310
#define APSRAM_CTRL_DRAM0_MUX_WLACT0_IDX(n)                 (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_WLACT0_IDX_MASK               (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_WLACT0_IDX_SHIFT              (0)
#define APSRAM_CTRL_DRAM0_MUX_WLACT1_IDX(n)                 (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_WLACT1_IDX_MASK               (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_WLACT1_IDX_SHIFT              (3)
#define APSRAM_CTRL_DRAM0_MUX_WLACT2_IDX(n)                 (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_WLACT2_IDX_MASK               (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_WLACT2_IDX_SHIFT              (6)
#define APSRAM_CTRL_DRAM0_MUX_WLACT3_IDX(n)                 (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_WLACT3_IDX_MASK               (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_WLACT3_IDX_SHIFT              (9)
#define APSRAM_CTRL_DRAM0_MUX_WLACT4_IDX(n)                 (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_WLACT4_IDX_MASK               (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_WLACT4_IDX_SHIFT              (12)
#define APSRAM_CTRL_DRAM0_MUX_WLACT5_IDX(n)                 (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_WLACT5_IDX_MASK               (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_WLACT5_IDX_SHIFT              (15)
#define APSRAM_CTRL_DRAM0_MUX_WLACT6_IDX(n)                 (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_WLACT6_IDX_MASK               (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_WLACT6_IDX_SHIFT              (18)
#define APSRAM_CTRL_DRAM0_MUX_WLACT7_IDX(n)                 (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_WLACT7_IDX_MASK               (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_WLACT7_IDX_SHIFT              (21)

// reg_314
#define APSRAM_CTRL_DRAM0_MUX_PDN0_IDX                      (1 << 0)
#define APSRAM_CTRL_DRAM0_MUX_PDN1_IDX                      (1 << 1)
#define APSRAM_CTRL_DDRV_SCAN_SWITCH                        (1 << 2)

// reg_318
#define APSRAM_CTRL_DRAM0_MUX_DQ0_IDX(n)                    (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ0_IDX_MASK                  (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ1_IDX(n)                    (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ1_IDX_MASK                  (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ1_IDX_SHIFT                 (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ2_IDX(n)                    (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ2_IDX_MASK                  (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ2_IDX_SHIFT                 (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ3_IDX(n)                    (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ3_IDX_MASK                  (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ3_IDX_SHIFT                 (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ4_IDX(n)                    (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ4_IDX_MASK                  (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ4_IDX_SHIFT                 (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ5_IDX(n)                    (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ5_IDX_MASK                  (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ5_IDX_SHIFT                 (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ6_IDX(n)                    (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ6_IDX_MASK                  (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ6_IDX_SHIFT                 (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ7_IDX(n)                    (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ7_IDX_MASK                  (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ7_IDX_SHIFT                 (21)

// reg_31c
#define APSRAM_CTRL_DRAM0_MUX_DQ8_IDX(n)                    (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ8_IDX_MASK                  (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ8_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ9_IDX(n)                    (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ9_IDX_MASK                  (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ9_IDX_SHIFT                 (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ10_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ10_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ10_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ11_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ11_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ11_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ12_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ12_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ12_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ13_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ13_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ13_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ14_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ14_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ14_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ15_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ15_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ15_IDX_SHIFT                (21)

// reg_320
#define APSRAM_CTRL_DRAM0_MUX_DQ16_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ16_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ16_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ17_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ17_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ17_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ18_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ18_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ18_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ19_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ19_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ19_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ20_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ20_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ20_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ21_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ21_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ21_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ22_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ22_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ22_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ23_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ23_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ23_IDX_SHIFT                (21)

// reg_324
#define APSRAM_CTRL_DRAM0_MUX_DQ24_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ24_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ24_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ25_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ25_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ25_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ26_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ26_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ26_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ27_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ27_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ27_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ28_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ28_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ28_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ29_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ29_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ29_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ30_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ30_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ30_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ31_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ31_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ31_IDX_SHIFT                (21)

// reg_328
#define APSRAM_CTRL_DRAM0_MUX_DQ32_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ32_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ32_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ33_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ33_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ33_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ34_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ34_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ34_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ35_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ35_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ35_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ36_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ36_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ36_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ37_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ37_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ37_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ38_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ38_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ38_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ39_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ39_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ39_IDX_SHIFT                (21)

// reg_32c
#define APSRAM_CTRL_DRAM0_MUX_DQ40_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ40_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ40_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ41_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ41_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ41_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ42_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ42_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ42_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ43_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ43_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ43_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ44_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ44_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ44_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ45_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ45_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ45_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ46_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ46_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ46_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ47_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ47_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ47_IDX_SHIFT                (21)

// reg_330
#define APSRAM_CTRL_DRAM0_MUX_DQ48_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ48_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ48_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ49_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ49_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ49_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ50_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ50_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ50_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ51_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ51_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ51_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ52_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ52_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ52_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ53_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ53_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ53_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ54_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ54_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ54_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ55_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ55_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ55_IDX_SHIFT                (21)

// reg_334
#define APSRAM_CTRL_DRAM0_MUX_DQ56_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ56_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_DQ56_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM0_MUX_DQ57_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ57_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_DQ57_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM0_MUX_DQ58_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ58_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_DQ58_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM0_MUX_DQ59_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ59_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_DQ59_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM0_MUX_DQ60_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ60_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_DQ60_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM0_MUX_DQ61_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ61_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_DQ61_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM0_MUX_DQ62_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ62_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_DQ62_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM0_MUX_DQ63_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ63_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_DQ63_IDX_SHIFT                (21)

// reg_338
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ0_IDX(n)                 (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ0_IDX_MASK               (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ0_IDX_SHIFT              (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ1_IDX(n)                 (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ1_IDX_MASK               (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ1_IDX_SHIFT              (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ2_IDX(n)                 (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ2_IDX_MASK               (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ2_IDX_SHIFT              (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ3_IDX(n)                 (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ3_IDX_MASK               (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ3_IDX_SHIFT              (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ4_IDX(n)                 (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ4_IDX_MASK               (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ4_IDX_SHIFT              (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ5_IDX(n)                 (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ5_IDX_MASK               (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ5_IDX_SHIFT              (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ6_IDX(n)                 (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ6_IDX_MASK               (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ6_IDX_SHIFT              (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ7_IDX(n)                 (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ7_IDX_MASK               (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ7_IDX_SHIFT              (21)

// reg_33c
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ8_IDX(n)                 (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ8_IDX_MASK               (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ8_IDX_SHIFT              (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ9_IDX(n)                 (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ9_IDX_MASK               (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ9_IDX_SHIFT              (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ10_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ10_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ10_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ11_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ11_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ11_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ12_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ12_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ12_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ13_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ13_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ13_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ14_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ14_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ14_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ15_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ15_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ15_IDX_SHIFT             (21)

// reg_340
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ16_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ16_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ16_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ17_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ17_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ17_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ18_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ18_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ18_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ19_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ19_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ19_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ20_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ20_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ20_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ21_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ21_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ21_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ22_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ22_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ22_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ23_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ23_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ23_IDX_SHIFT             (21)

// reg_344
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ24_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ24_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ24_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ25_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ25_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ25_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ26_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ26_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ26_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ27_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ27_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ27_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ28_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ28_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ28_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ29_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ29_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ29_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ30_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ30_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ30_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ31_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ31_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ31_IDX_SHIFT             (21)

// reg_348
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ32_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ32_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ32_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ33_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ33_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ33_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ34_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ34_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ34_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ35_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ35_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ35_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ36_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ36_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ36_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ37_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ37_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ37_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ38_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ38_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ38_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ39_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ39_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ39_IDX_SHIFT             (21)

// reg_34c
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ40_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ40_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ40_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ41_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ41_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ41_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ42_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ42_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ42_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ43_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ43_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ43_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ44_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ44_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ44_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ45_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ45_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ45_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ46_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ46_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ46_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ47_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ47_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ47_IDX_SHIFT             (21)

// reg_350
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ48_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ48_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ48_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ49_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ49_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ49_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ50_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ50_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ50_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ51_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ51_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ51_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ52_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ52_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ52_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ53_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ53_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ53_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ54_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ54_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ54_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ55_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ55_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ55_IDX_SHIFT             (21)

// reg_354
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ56_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ56_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ56_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ57_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ57_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ57_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ58_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ58_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ58_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ59_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ59_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ59_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ60_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ60_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ60_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ61_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ61_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ61_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ62_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ62_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ62_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ63_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ63_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM0_MUX_RX_DQ63_IDX_SHIFT             (21)

// reg_358
#define APSRAM_CTRL_DRAM1_MUX_BA0_IDX(n)                    (((n) & 0x3) << 0)
#define APSRAM_CTRL_DRAM1_MUX_BA0_IDX_MASK                  (0x3 << 0)
#define APSRAM_CTRL_DRAM1_MUX_BA0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM1_MUX_BA1_IDX(n)                    (((n) & 0x3) << 2)
#define APSRAM_CTRL_DRAM1_MUX_BA1_IDX_MASK                  (0x3 << 2)
#define APSRAM_CTRL_DRAM1_MUX_BA1_IDX_SHIFT                 (2)
#define APSRAM_CTRL_DRAM1_MUX_BA2_IDX(n)                    (((n) & 0x3) << 4)
#define APSRAM_CTRL_DRAM1_MUX_BA2_IDX_MASK                  (0x3 << 4)
#define APSRAM_CTRL_DRAM1_MUX_BA2_IDX_SHIFT                 (4)

// reg_35c
#define APSRAM_CTRL_DRAM1_MUX_CA0_IDX(n)                    (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_CA0_IDX_MASK                  (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_CA0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM1_MUX_CA1_IDX(n)                    (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_CA1_IDX_MASK                  (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_CA1_IDX_SHIFT                 (3)
#define APSRAM_CTRL_DRAM1_MUX_CA2_IDX(n)                    (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_CA2_IDX_MASK                  (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_CA2_IDX_SHIFT                 (6)
#define APSRAM_CTRL_DRAM1_MUX_CA3_IDX(n)                    (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_CA3_IDX_MASK                  (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_CA3_IDX_SHIFT                 (9)
#define APSRAM_CTRL_DRAM1_MUX_CA4_IDX(n)                    (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_CA4_IDX_MASK                  (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_CA4_IDX_SHIFT                 (12)
#define APSRAM_CTRL_DRAM1_MUX_CA5_IDX(n)                    (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_CA5_IDX_MASK                  (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_CA5_IDX_SHIFT                 (15)
#define APSRAM_CTRL_DRAM1_MUX_CA6_IDX(n)                    (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_CA6_IDX_MASK                  (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_CA6_IDX_SHIFT                 (18)
#define APSRAM_CTRL_DRAM1_MUX_CA7_IDX(n)                    (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_CA7_IDX_MASK                  (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_CA7_IDX_SHIFT                 (21)

// reg_360
#define APSRAM_CTRL_DRAM1_MUX_RA0_IDX(n)                    (((n) & 0xF) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RA0_IDX_MASK                  (0xF << 0)
#define APSRAM_CTRL_DRAM1_MUX_RA0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM1_MUX_RA1_IDX(n)                    (((n) & 0xF) << 4)
#define APSRAM_CTRL_DRAM1_MUX_RA1_IDX_MASK                  (0xF << 4)
#define APSRAM_CTRL_DRAM1_MUX_RA1_IDX_SHIFT                 (4)
#define APSRAM_CTRL_DRAM1_MUX_RA2_IDX(n)                    (((n) & 0xF) << 8)
#define APSRAM_CTRL_DRAM1_MUX_RA2_IDX_MASK                  (0xF << 8)
#define APSRAM_CTRL_DRAM1_MUX_RA2_IDX_SHIFT                 (8)
#define APSRAM_CTRL_DRAM1_MUX_RA3_IDX(n)                    (((n) & 0xF) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RA3_IDX_MASK                  (0xF << 12)
#define APSRAM_CTRL_DRAM1_MUX_RA3_IDX_SHIFT                 (12)
#define APSRAM_CTRL_DRAM1_MUX_RA4_IDX(n)                    (((n) & 0xF) << 16)
#define APSRAM_CTRL_DRAM1_MUX_RA4_IDX_MASK                  (0xF << 16)
#define APSRAM_CTRL_DRAM1_MUX_RA4_IDX_SHIFT                 (16)
#define APSRAM_CTRL_DRAM1_MUX_RA5_IDX(n)                    (((n) & 0xF) << 20)
#define APSRAM_CTRL_DRAM1_MUX_RA5_IDX_MASK                  (0xF << 20)
#define APSRAM_CTRL_DRAM1_MUX_RA5_IDX_SHIFT                 (20)
#define APSRAM_CTRL_DRAM1_MUX_RA6_IDX(n)                    (((n) & 0xF) << 24)
#define APSRAM_CTRL_DRAM1_MUX_RA6_IDX_MASK                  (0xF << 24)
#define APSRAM_CTRL_DRAM1_MUX_RA6_IDX_SHIFT                 (24)
#define APSRAM_CTRL_DRAM1_MUX_RA7_IDX(n)                    (((n) & 0xF) << 28)
#define APSRAM_CTRL_DRAM1_MUX_RA7_IDX_MASK                  (0xF << 28)
#define APSRAM_CTRL_DRAM1_MUX_RA7_IDX_SHIFT                 (28)

// reg_364
#define APSRAM_CTRL_DRAM1_MUX_RA8_IDX(n)                    (((n) & 0xF) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RA8_IDX_MASK                  (0xF << 0)
#define APSRAM_CTRL_DRAM1_MUX_RA8_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM1_MUX_RA9_IDX(n)                    (((n) & 0xF) << 4)
#define APSRAM_CTRL_DRAM1_MUX_RA9_IDX_MASK                  (0xF << 4)
#define APSRAM_CTRL_DRAM1_MUX_RA9_IDX_SHIFT                 (4)
#define APSRAM_CTRL_DRAM1_MUX_RA10_IDX(n)                   (((n) & 0xF) << 8)
#define APSRAM_CTRL_DRAM1_MUX_RA10_IDX_MASK                 (0xF << 8)
#define APSRAM_CTRL_DRAM1_MUX_RA10_IDX_SHIFT                (8)
#define APSRAM_CTRL_DRAM1_MUX_RA11_IDX(n)                   (((n) & 0xF) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RA11_IDX_MASK                 (0xF << 12)
#define APSRAM_CTRL_DRAM1_MUX_RA11_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_RA12_IDX(n)                   (((n) & 0xF) << 16)
#define APSRAM_CTRL_DRAM1_MUX_RA12_IDX_MASK                 (0xF << 16)
#define APSRAM_CTRL_DRAM1_MUX_RA12_IDX_SHIFT                (16)
#define APSRAM_CTRL_DRAM1_MUX_RA13_IDX(n)                   (((n) & 0xF) << 20)
#define APSRAM_CTRL_DRAM1_MUX_RA13_IDX_MASK                 (0xF << 20)
#define APSRAM_CTRL_DRAM1_MUX_RA13_IDX_SHIFT                (20)
#define APSRAM_CTRL_DRAM1_MUX_RA14_IDX(n)                   (((n) & 0xF) << 24)
#define APSRAM_CTRL_DRAM1_MUX_RA14_IDX_MASK                 (0xF << 24)
#define APSRAM_CTRL_DRAM1_MUX_RA14_IDX_SHIFT                (24)
#define APSRAM_CTRL_DRAM1_MUX_RA15_IDX(n)                   (((n) & 0xF) << 28)
#define APSRAM_CTRL_DRAM1_MUX_RA15_IDX_MASK                 (0xF << 28)
#define APSRAM_CTRL_DRAM1_MUX_RA15_IDX_SHIFT                (28)

// reg_368
#define APSRAM_CTRL_DRAM1_MUX_WLACT0_IDX(n)                 (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_WLACT0_IDX_MASK               (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_WLACT0_IDX_SHIFT              (0)
#define APSRAM_CTRL_DRAM1_MUX_WLACT1_IDX(n)                 (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_WLACT1_IDX_MASK               (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_WLACT1_IDX_SHIFT              (3)
#define APSRAM_CTRL_DRAM1_MUX_WLACT2_IDX(n)                 (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_WLACT2_IDX_MASK               (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_WLACT2_IDX_SHIFT              (6)
#define APSRAM_CTRL_DRAM1_MUX_WLACT3_IDX(n)                 (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_WLACT3_IDX_MASK               (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_WLACT3_IDX_SHIFT              (9)
#define APSRAM_CTRL_DRAM1_MUX_WLACT4_IDX(n)                 (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_WLACT4_IDX_MASK               (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_WLACT4_IDX_SHIFT              (12)
#define APSRAM_CTRL_DRAM1_MUX_WLACT5_IDX(n)                 (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_WLACT5_IDX_MASK               (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_WLACT5_IDX_SHIFT              (15)
#define APSRAM_CTRL_DRAM1_MUX_WLACT6_IDX(n)                 (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_WLACT6_IDX_MASK               (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_WLACT6_IDX_SHIFT              (18)
#define APSRAM_CTRL_DRAM1_MUX_WLACT7_IDX(n)                 (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_WLACT7_IDX_MASK               (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_WLACT7_IDX_SHIFT              (21)

// reg_36c
#define APSRAM_CTRL_DRAM1_MUX_PDN0_IDX                      (1 << 0)
#define APSRAM_CTRL_DRAM1_MUX_PDN1_IDX                      (1 << 1)

// reg_370
#define APSRAM_CTRL_DRAM1_MUX_DQ0_IDX(n)                    (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ0_IDX_MASK                  (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ0_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ1_IDX(n)                    (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ1_IDX_MASK                  (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ1_IDX_SHIFT                 (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ2_IDX(n)                    (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ2_IDX_MASK                  (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ2_IDX_SHIFT                 (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ3_IDX(n)                    (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ3_IDX_MASK                  (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ3_IDX_SHIFT                 (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ4_IDX(n)                    (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ4_IDX_MASK                  (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ4_IDX_SHIFT                 (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ5_IDX(n)                    (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ5_IDX_MASK                  (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ5_IDX_SHIFT                 (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ6_IDX(n)                    (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ6_IDX_MASK                  (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ6_IDX_SHIFT                 (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ7_IDX(n)                    (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ7_IDX_MASK                  (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ7_IDX_SHIFT                 (21)

// reg_374
#define APSRAM_CTRL_DRAM1_MUX_DQ8_IDX(n)                    (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ8_IDX_MASK                  (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ8_IDX_SHIFT                 (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ9_IDX(n)                    (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ9_IDX_MASK                  (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ9_IDX_SHIFT                 (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ10_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ10_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ10_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ11_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ11_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ11_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ12_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ12_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ12_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ13_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ13_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ13_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ14_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ14_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ14_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ15_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ15_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ15_IDX_SHIFT                (21)

// reg_378
#define APSRAM_CTRL_DRAM1_MUX_DQ16_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ16_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ16_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ17_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ17_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ17_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ18_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ18_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ18_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ19_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ19_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ19_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ20_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ20_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ20_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ21_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ21_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ21_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ22_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ22_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ22_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ23_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ23_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ23_IDX_SHIFT                (21)

// reg_37c
#define APSRAM_CTRL_DRAM1_MUX_DQ24_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ24_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ24_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ25_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ25_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ25_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ26_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ26_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ26_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ27_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ27_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ27_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ28_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ28_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ28_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ29_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ29_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ29_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ30_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ30_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ30_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ31_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ31_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ31_IDX_SHIFT                (21)

// reg_380
#define APSRAM_CTRL_DRAM1_MUX_DQ32_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ32_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ32_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ33_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ33_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ33_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ34_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ34_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ34_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ35_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ35_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ35_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ36_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ36_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ36_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ37_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ37_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ37_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ38_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ38_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ38_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ39_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ39_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ39_IDX_SHIFT                (21)

// reg_384
#define APSRAM_CTRL_DRAM1_MUX_DQ40_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ40_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ40_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ41_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ41_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ41_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ42_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ42_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ42_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ43_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ43_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ43_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ44_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ44_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ44_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ45_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ45_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ45_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ46_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ46_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ46_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ47_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ47_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ47_IDX_SHIFT                (21)

// reg_388
#define APSRAM_CTRL_DRAM1_MUX_DQ48_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ48_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ48_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ49_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ49_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ49_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ50_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ50_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ50_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ51_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ51_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ51_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ52_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ52_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ52_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ53_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ53_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ53_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ54_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ54_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ54_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ55_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ55_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ55_IDX_SHIFT                (21)

// reg_38c
#define APSRAM_CTRL_DRAM1_MUX_DQ56_IDX(n)                   (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ56_IDX_MASK                 (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_DQ56_IDX_SHIFT                (0)
#define APSRAM_CTRL_DRAM1_MUX_DQ57_IDX(n)                   (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ57_IDX_MASK                 (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_DQ57_IDX_SHIFT                (3)
#define APSRAM_CTRL_DRAM1_MUX_DQ58_IDX(n)                   (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ58_IDX_MASK                 (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_DQ58_IDX_SHIFT                (6)
#define APSRAM_CTRL_DRAM1_MUX_DQ59_IDX(n)                   (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ59_IDX_MASK                 (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_DQ59_IDX_SHIFT                (9)
#define APSRAM_CTRL_DRAM1_MUX_DQ60_IDX(n)                   (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ60_IDX_MASK                 (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_DQ60_IDX_SHIFT                (12)
#define APSRAM_CTRL_DRAM1_MUX_DQ61_IDX(n)                   (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ61_IDX_MASK                 (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_DQ61_IDX_SHIFT                (15)
#define APSRAM_CTRL_DRAM1_MUX_DQ62_IDX(n)                   (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ62_IDX_MASK                 (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_DQ62_IDX_SHIFT                (18)
#define APSRAM_CTRL_DRAM1_MUX_DQ63_IDX(n)                   (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ63_IDX_MASK                 (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_DQ63_IDX_SHIFT                (21)

// reg_390
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ0_IDX(n)                 (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ0_IDX_MASK               (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ0_IDX_SHIFT              (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ1_IDX(n)                 (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ1_IDX_MASK               (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ1_IDX_SHIFT              (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ2_IDX(n)                 (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ2_IDX_MASK               (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ2_IDX_SHIFT              (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ3_IDX(n)                 (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ3_IDX_MASK               (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ3_IDX_SHIFT              (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ4_IDX(n)                 (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ4_IDX_MASK               (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ4_IDX_SHIFT              (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ5_IDX(n)                 (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ5_IDX_MASK               (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ5_IDX_SHIFT              (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ6_IDX(n)                 (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ6_IDX_MASK               (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ6_IDX_SHIFT              (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ7_IDX(n)                 (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ7_IDX_MASK               (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ7_IDX_SHIFT              (21)

// reg_394
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ8_IDX(n)                 (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ8_IDX_MASK               (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ8_IDX_SHIFT              (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ9_IDX(n)                 (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ9_IDX_MASK               (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ9_IDX_SHIFT              (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ10_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ10_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ10_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ11_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ11_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ11_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ12_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ12_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ12_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ13_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ13_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ13_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ14_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ14_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ14_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ15_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ15_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ15_IDX_SHIFT             (21)

// reg_398
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ16_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ16_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ16_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ17_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ17_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ17_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ18_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ18_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ18_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ19_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ19_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ19_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ20_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ20_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ20_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ21_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ21_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ21_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ22_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ22_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ22_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ23_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ23_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ23_IDX_SHIFT             (21)

// reg_39c
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ24_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ24_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ24_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ25_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ25_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ25_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ26_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ26_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ26_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ27_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ27_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ27_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ28_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ28_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ28_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ29_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ29_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ29_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ30_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ30_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ30_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ31_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ31_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ31_IDX_SHIFT             (21)

// reg_3a0
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ32_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ32_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ32_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ33_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ33_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ33_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ34_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ34_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ34_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ35_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ35_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ35_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ36_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ36_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ36_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ37_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ37_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ37_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ38_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ38_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ38_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ39_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ39_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ39_IDX_SHIFT             (21)

// reg_3a4
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ40_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ40_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ40_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ41_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ41_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ41_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ42_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ42_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ42_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ43_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ43_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ43_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ44_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ44_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ44_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ45_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ45_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ45_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ46_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ46_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ46_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ47_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ47_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ47_IDX_SHIFT             (21)

// reg_3a8
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ48_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ48_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ48_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ49_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ49_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ49_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ50_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ50_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ50_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ51_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ51_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ51_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ52_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ52_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ52_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ53_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ53_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ53_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ54_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ54_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ54_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ55_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ55_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ55_IDX_SHIFT             (21)

// reg_3ac
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ56_IDX(n)                (((n) & 0x7) << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ56_IDX_MASK              (0x7 << 0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ56_IDX_SHIFT             (0)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ57_IDX(n)                (((n) & 0x7) << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ57_IDX_MASK              (0x7 << 3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ57_IDX_SHIFT             (3)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ58_IDX(n)                (((n) & 0x7) << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ58_IDX_MASK              (0x7 << 6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ58_IDX_SHIFT             (6)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ59_IDX(n)                (((n) & 0x7) << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ59_IDX_MASK              (0x7 << 9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ59_IDX_SHIFT             (9)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ60_IDX(n)                (((n) & 0x7) << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ60_IDX_MASK              (0x7 << 12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ60_IDX_SHIFT             (12)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ61_IDX(n)                (((n) & 0x7) << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ61_IDX_MASK              (0x7 << 15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ61_IDX_SHIFT             (15)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ62_IDX(n)                (((n) & 0x7) << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ62_IDX_MASK              (0x7 << 18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ62_IDX_SHIFT             (18)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ63_IDX(n)                (((n) & 0x7) << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ63_IDX_MASK              (0x7 << 21)
#define APSRAM_CTRL_DRAM1_MUX_RX_DQ63_IDX_SHIFT             (21)

// reg_400
#define APSRAM_CTRL_PIN_CTRL_RX_IN                          (1 << 0)
#define APSRAM_CTRL_PIN_CTRL_RX_OENB                        (1 << 1)

// reg_600
#define APSRAM_CTRL_DRAM_WLACT(n)                           (((n) & 0xFF) << 0)
#define APSRAM_CTRL_DRAM_WLACT_MASK                         (0xFF << 0)
#define APSRAM_CTRL_DRAM_WLACT_SHIFT                        (0)
#define APSRAM_CTRL_DRAM_PDN(n)                             (((n) & 0x3) << 8)
#define APSRAM_CTRL_DRAM_PDN_MASK                           (0x3 << 8)
#define APSRAM_CTRL_DRAM_PDN_SHIFT                          (8)

// reg_604
#define APSRAM_CTRL_BK_ROW_STATE(n)                         (((n) & 0xFF) << 0)
#define APSRAM_CTRL_BK_ROW_STATE_MASK                       (0xFF << 0)
#define APSRAM_CTRL_BK_ROW_STATE_SHIFT                      (0)

// reg_7f0
#define APSRAM_CTRL_VERSION(n)                              (((n) & 0xFFFFFFFF) << 0)
#define APSRAM_CTRL_VERSION_MASK                            (0xFFFFFFFF << 0)
#define APSRAM_CTRL_VERSION_SHIFT                           (0)

#endif

