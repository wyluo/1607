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

#ifndef __REG_DDRC_H__
#define __REG_DDRC_H__

#include "plat_types.h"

struct DDRC_T {
    __IO uint32_t REG_000;
    __IO uint32_t REG_004;
    __IO uint32_t REG_008;
    __IO uint32_t REG_RESERVED_00C;
    __IO uint32_t REG_010;
    __IO uint32_t REG_014;
    __IO uint32_t REG_018;
    __IO uint32_t REG_RESERVED_01C;
    __IO uint32_t REG_020;
    __IO uint32_t REG_RESERVED_024[3];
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
    __IO uint32_t REG_RESERVED_06C;
    __IO uint32_t REG_070;
    __IO uint32_t REG_074;
    __IO uint32_t REG_078;
    __IO uint32_t REG_07C;
    __IO uint32_t REG_080;
    __IO uint32_t REG_RESERVED_084;
    __IO uint32_t REG_088;
    __IO uint32_t REG_08C;
    __IO uint32_t REG_090;
    __IO uint32_t REG_094;
    __IO uint32_t REG_098;
    __IO uint32_t REG_09C;
    __IO uint32_t REG_0A0;
    __IO uint32_t REG_0A4;
    __IO uint32_t REG_RESERVED_0A8[2];
    __IO uint32_t REG_0B0;
    __IO uint32_t REG_0B4;
    __IO uint32_t REG_0B8;
    __IO uint32_t REG_0BC;
    __IO uint32_t REG_0C0;
    __IO uint32_t REG_RESERVED_0C4[15];
    __IO uint32_t REG_100;
    __IO uint32_t REG_RESERVED_104;
    __IO uint32_t REG_108;
    __IO uint32_t REG_RESERVED_10C;
    __IO uint32_t REG_110;
    __IO uint32_t REG_RESERVED_114[3];
    __IO uint32_t REG_120;
    __IO uint32_t REG_RESERVED_124;
    __IO uint32_t REG_128;
    __IO uint32_t REG_RESERVED_12C;
    __IO uint32_t REG_130;
    __IO uint32_t REG_RESERVED_134;
    __IO uint32_t REG_138;
    __IO uint32_t REG_RESERVED_13C;
    __IO uint32_t REG_140;
    __IO uint32_t REG_RESERVED_144;
    __IO uint32_t REG_148;
    __IO uint32_t REG_RESERVED_14C[45];
    __IO uint32_t REG_200;
    __IO uint32_t REG_204;
    __IO uint32_t REG_208;
    __IO uint32_t REG_20C;
    __IO uint32_t REG_RESERVED_210[2];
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
    __IO uint32_t REG_264;
    __IO uint32_t REG_268;
    __IO uint32_t REG_26C;
    __IO uint32_t REG_RESERVED_270[36];
    __IO uint32_t REG_300;
    __IO uint32_t REG_304;
    __IO uint32_t REG_308;
    __IO uint32_t REG_30C;
    __IO uint32_t REG_310;
    __IO uint32_t REG_RESERVED_314;
    __IO uint32_t REG_318;
    __IO uint32_t REG_31C;
    __IO uint32_t REG_RESERVED_320[2];
    __IO uint32_t REG_328;
    __IO uint32_t REG_32C;
    __IO uint32_t REG_330;
    __IO uint32_t REG_RESERVE_334;
    __IO uint32_t REG_338;
    __IO uint32_t REG_33C;
    __IO uint32_t REG_RESERVED_340[2];
    __IO uint32_t REG_348;
    __IO uint32_t REG_RESERVED_34C;
    __IO uint32_t REG_350;
    __IO uint32_t REG_RESERVED_354[43];
    __IO uint32_t REG_400;
    __IO uint32_t REG_404;
    __IO uint32_t REG_408;
    __IO uint32_t REG_RESERVED_40C[637];
    __IO uint32_t REG_E00;
    __IO uint32_t REG_RESERVED_E04;
    __IO uint32_t REG_E08;
    __IO uint32_t REG_E0C[117];
    __IO uint32_t REG_FE0;
    __IO uint32_t REG_FE4;
    __IO uint32_t REG_FE8;
    __IO uint32_t REG_FEC;
    __IO uint32_t REG_FF0;
    __IO uint32_t REG_FF4;
    __IO uint32_t REG_FF8;
    __IO uint32_t REG_FFC;
}; // length verify OK


// reg_00
#define DDRC_MEMC_STATUS(n)                                 (((n) & 0x3) << 0)
#define DDRC_MEMC_STATUS_MASK                               (0x3 << 0)
#define DDRC_MEMC_STATUS_SHIFT                              (0)

// reg_04
#define DDRC_SYSTEM_INTERFACES_CFG(n)                       (((n) & 0x3) << 0)
#define DDRC_SYSTEM_INTERFACES_CFG_MASK                     (0x3 << 0)
#define DDRC_SYSTEM_INTERFACES_CFG_SHIFT                    (0)
#define DDRC_RESERVED_REG04_1(n)                            (((n) & 0x3) << 2)
#define DDRC_RESERVED_REG04_1_MASK                          (0x3 << 2)
#define DDRC_RESERVED_REG04_1_SHIFT                         (2)
#define DDRC_MEMORY_INTERFACES_CFG(n)                       (((n) & 0x3) << 4)
#define DDRC_MEMORY_INTERFACES_CFG_MASK                     (0x3 << 4)
#define DDRC_MEMORY_INTERFACES_CFG_SHIFT                    (4)
#define DDRC_RESERVED_REG04_2(n)                            (((n) & 0x3) << 6)
#define DDRC_RESERVED_REG04_2_MASK                          (0x3 << 6)
#define DDRC_RESERVED_REG04_2_SHIFT                         (6)
#define DDRC_MEMORY_DATA_WIDTH_CFG(n)                       (((n) & 0x3) << 8)
#define DDRC_MEMORY_DATA_WIDTH_CFG_MASK                     (0x3 << 8)
#define DDRC_MEMORY_DATA_WIDTH_CFG_SHIFT                    (8)
#define DDRC_RESERVED_REG04_3(n)                            (((n) & 0x3) << 10)
#define DDRC_RESERVED_REG04_3_MASK                          (0x3 << 10)
#define DDRC_RESERVED_REG04_3_SHIFT                         (10)
#define DDRC_MEMORY_CHIP_SELECTS_CFG(n)                     (((n) & 0x3) << 12)
#define DDRC_MEMORY_CHIP_SELECTS_CFG_MASK                   (0x3 << 12)
#define DDRC_MEMORY_CHIP_SELECTS_CFG_SHIFT                  (12)
#define DDRC_RESERVED_REG04_4(n)                            (((n) & 0x3) << 14)
#define DDRC_RESERVED_REG04_4_MASK                          (0x3 << 14)
#define DDRC_RESERVED_REG04_4_SHIFT                         (14)
#define DDRC_READ_QUEUE_DEPTH_CFG(n)                        (((n) & 0x7) << 16)
#define DDRC_READ_QUEUE_DEPTH_CFG_MASK                      (0x7 << 16)
#define DDRC_READ_QUEUE_DEPTH_CFG_SHIFT                     (16)
#define DDRC_RESERVED_REG04_5                               (1 << 19)
#define DDRC_WRITE_QUEUE_DEPTH_CFG(n)                       (((n) & 0x7) << 20)
#define DDRC_WRITE_QUEUE_DEPTH_CFG_MASK                     (0x7 << 20)
#define DDRC_WRITE_QUEUE_DEPTH_CFG_SHIFT                    (20)
#define DDRC_RESERVED_REG04_6                               (1 << 23)
#define DDRC_MAX_BURST_LENGTH_CFG(n)                        (((n) & 0x3) << 24)
#define DDRC_MAX_BURST_LENGTH_CFG_MASK                      (0x3 << 24)
#define DDRC_MAX_BURST_LENGTH_CFG_SHIFT                     (24)
#define DDRC_RESERVED_REG04_7(n)                            (((n) & 0x3) << 26)
#define DDRC_RESERVED_REG04_7_MASK                          (0x3 << 26)
#define DDRC_RESERVED_REG04_7_SHIFT                         (26)
#define DDRC_MEMORY_ECC_CFG                                 (1 << 28)

// reg_08
#define DDRC_MEMC_CMD(n)                                    (((n) & 0x7) << 0)
#define DDRC_MEMC_CMD_MASK                                  (0x7 << 0)
#define DDRC_MEMC_CMD_SHIFT                                 (0)

// reg_10
#define DDRC_COLUMN_BITS(n)                                 (((n) & 0xF) << 0)
#define DDRC_COLUMN_BITS_MASK                               (0xF << 0)
#define DDRC_COLUMN_BITS_SHIFT                              (0)
#define DDRC_RESERVED_REG10_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG10_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG10_1_SHIFT                         (4)
#define DDRC_ROW_BITS(n)                                    (((n) & 0xF) << 8)
#define DDRC_ROW_BITS_MASK                                  (0xF << 8)
#define DDRC_ROW_BITS_SHIFT                                 (8)
#define DDRC_RESERVED_REG10_2(n)                            (((n) & 0xF) << 12)
#define DDRC_RESERVED_REG10_2_MASK                          (0xF << 12)
#define DDRC_RESERVED_REG10_2_SHIFT                         (12)
#define DDRC_BANK_BITS(n)                                   (((n) & 0xF) << 16)
#define DDRC_BANK_BITS_MASK                                 (0xF << 16)
#define DDRC_BANK_BITS_SHIFT                                (16)
#define DDRC_RESERVED_REG10_3(n)                            (((n) & 0xF) << 20)
#define DDRC_RESERVED_REG10_3_MASK                          (0xF << 20)
#define DDRC_RESERVED_REG10_3_SHIFT                         (20)
#define DDRC_CHIP_BITS(n)                                   (((n) & 0x3) << 24)
#define DDRC_CHIP_BITS_MASK                                 (0x3 << 24)
#define DDRC_CHIP_BITS_SHIFT                                (24)
#define DDRC_RESERVED_REG10_4(n)                            (((n) & 0x3) << 26)
#define DDRC_RESERVED_REG10_4_MASK                          (0x3 << 26)
#define DDRC_RESERVED_REG10_4_SHIFT                         (26)
#define DDRC_CHANNEL_BITS(n)                                (((n) & 0x3) << 28)
#define DDRC_CHANNEL_BITS_MASK                              (0x3 << 28)
#define DDRC_CHANNEL_BITS_SHIFT                             (28)

// reg_14
#define DDRC_ADDRESS_DECODE(n)                              (((n) & 0x3) << 0)
#define DDRC_ADDRESS_DECODE_MASK                            (0x3 << 0)
#define DDRC_ADDRESS_DECODE_SHIFT                           (0)
#define DDRC_RESERVED_REG14_1(n)                            (((n) & 0x3) << 2)
#define DDRC_RESERVED_REG14_1_MASK                          (0x3 << 2)
#define DDRC_RESERVED_REG14_1_SHIFT                         (2)
#define DDRC_STRIPE_DECODE(n)                               (((n) & 0xF) << 4)
#define DDRC_STRIPE_DECODE_MASK                             (0xF << 4)
#define DDRC_STRIPE_DECODE_SHIFT                            (4)
#define DDRC_BANK_DECODE                                    (1 << 8)

// reg_18
#define DDRC_MEMORY_WIDTH(n)                                (((n) & 0x3) << 0)
#define DDRC_MEMORY_WIDTH_MASK                              (0x3 << 0)
#define DDRC_MEMORY_WIDTH_SHIFT                             (0)
#define DDRC_RESERVED_REG18_1(n)                            (((n) & 0x3F) << 2)
#define DDRC_RESERVED_REG18_1_MASK                          (0x3F << 2)
#define DDRC_RESERVED_REG18_1_SHIFT                         (2)
#define DDRC_MEMORY_BURST(n)                                (((n) & 0x7) << 8)
#define DDRC_MEMORY_BURST_MASK                              (0x7 << 8)
#define DDRC_MEMORY_BURST_SHIFT                             (8)
#define DDRC_RESERVED_REG18_2(n)                            (((n) & 0x1FFF) << 11)
#define DDRC_RESERVED_REG18_2_MASK                          (0x1FFF << 11)
#define DDRC_RESERVED_REG18_2_SHIFT                         (11)
#define DDRC_ACCESS_GRANULARITY(n)                          (((n) & 0x3) << 24)
#define DDRC_ACCESS_GRANULARITY_MASK                        (0x3 << 24)
#define DDRC_ACCESS_GRANULARITY_SHIFT                       (24)
#define DDRC_RESERVED_REG18_3(n)                            (((n) & 0x3) << 26)
#define DDRC_RESERVED_REG18_3_MASK                          (0x3 << 26)
#define DDRC_RESERVED_REG18_3_SHIFT                         (26)
#define DDRC_ALIGN_BOUNDARY(n)                              (((n) & 0x3) << 28)
#define DDRC_ALIGN_BOUNDARY_MASK                            (0x3 << 28)
#define DDRC_ALIGN_BOUNDARY_SHIFT                           (28)

// reg_20
#define DDRC_STOP_MEM_CLOCK_IDLE                            (1 << 0)
#define DDRC_STOP_MEM_CLOCK_SREF                            (1 << 1)
#define DDRC_AUTO_POWER_DOWN                                (1 << 2)
#define DDRC_AUTO_SELF_REFRESH                              (1 << 3)
#define DDRC_ASR_PERIOD(n)                                  (((n) & 0xF) << 4)
#define DDRC_ASR_PERIOD_MASK                                (0xF << 4)
#define DDRC_ASR_PERIOD_SHIFT                               (4)
#define DDRC_AUTO_SELF_REFRESH_POWER_DOWN                   (1 << 8)

// reg_30
#define DDRC_TURNAROUND_PRIORITY(n)                         (((n) & 0xF) << 0)
#define DDRC_TURNAROUND_PRIORITY_MASK                       (0xF << 0)
#define DDRC_TURNAROUND_PRIORITY_SHIFT                      (0)
#define DDRC_TURNAROUND_LIMIT(n)                            (((n) & 0xF) << 4)
#define DDRC_TURNAROUND_LIMIT_MASK                          (0xF << 4)
#define DDRC_TURNAROUND_LIMIT_SHIFT                         (4)

// reg_34
#define DDRC_HIT_PRIORITY(n)                                (((n) & 0xF) << 0)
#define DDRC_HIT_PRIORITY_MASK                              (0xF << 0)
#define DDRC_HIT_PRIORITY_SHIFT                             (0)
#define DDRC_HIT_LIMIT(n)                                   (((n) & 0xF) << 4)
#define DDRC_HIT_LIMIT_MASK                                 (0xF << 4)
#define DDRC_HIT_LIMIT_SHIFT                                (4)

// reg_38
#define DDRC_QOS0_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS0_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS0_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG38_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG38_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG38_1_SHIFT                         (4)
#define DDRC_QOS0_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS0_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS0_TIMEOUT_SHIFT                             (8)

// reg_3c
#define DDRC_QOS1_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS1_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS1_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG3C_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG3C_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG3C_1_SHIFT                         (4)
#define DDRC_QOS1_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS1_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS1_TIMEOUT_SHIFT                             (8)

// reg_40
#define DDRC_QOS2_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS2_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS2_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG40_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG40_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG40_1_SHIFT                         (4)
#define DDRC_QOS2_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS2_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS2_TIMEOUT_SHIFT                             (8)

// reg_44
#define DDRC_QOS3_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS3_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS3_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG44_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG44_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG44_1_SHIFT                         (4)
#define DDRC_QOS3_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS3_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS3_TIMEOUT_SHIFT                             (8)

// reg_48
#define DDRC_QOS4_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS4_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS4_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG48_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG48_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG48_1_SHIFT                         (4)
#define DDRC_QOS4_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS4_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS4_TIMEOUT_SHIFT                             (8)

// reg_4c
#define DDRC_QOS5_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS5_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS5_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG4C_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG4C_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG4C_1_SHIFT                         (4)
#define DDRC_QOS5_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS5_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS5_TIMEOUT_SHIFT                             (8)

// reg_50
#define DDRC_QOS6_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS6_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS6_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG50_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG50_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG50_1_SHIFT                         (4)
#define DDRC_QOS6_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS6_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS6_TIMEOUT_SHIFT                             (8)

// reg_54
#define DDRC_QOS7_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS7_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS7_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG54_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG54_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG54_1_SHIFT                         (4)
#define DDRC_QOS7_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS7_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS7_TIMEOUT_SHIFT                             (8)

// reg_58
#define DDRC_QOS8_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS8_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS8_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG58_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG58_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG58_1_SHIFT                         (4)
#define DDRC_QOS8_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS8_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS8_TIMEOUT_SHIFT                             (8)

// reg_5c
#define DDRC_QOS9_PRIORITY(n)                               (((n) & 0xF) << 0)
#define DDRC_QOS9_PRIORITY_MASK                             (0xF << 0)
#define DDRC_QOS9_PRIORITY_SHIFT                            (0)
#define DDRC_RESERVED_REG5C_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG5C_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG5C_1_SHIFT                         (4)
#define DDRC_QOS9_TIMEOUT(n)                                (((n) & 0xF) << 8)
#define DDRC_QOS9_TIMEOUT_MASK                              (0xF << 8)
#define DDRC_QOS9_TIMEOUT_SHIFT                             (8)

// reg_60
#define DDRC_QOS10_PRIORITY(n)                              (((n) & 0xF) << 0)
#define DDRC_QOS10_PRIORITY_MASK                            (0xF << 0)
#define DDRC_QOS10_PRIORITY_SHIFT                           (0)
#define DDRC_RESERVED_REG60_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG60_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG60_1_SHIFT                         (4)
#define DDRC_QOS10_TIMEOUT(n)                               (((n) & 0xF) << 8)
#define DDRC_QOS10_TIMEOUT_MASK                             (0xF << 8)
#define DDRC_QOS10_TIMEOUT_SHIFT                            (8)

// reg_64
#define DDRC_QOS11_PRIORITY(n)                              (((n) & 0xF) << 0)
#define DDRC_QOS11_PRIORITY_MASK                            (0xF << 0)
#define DDRC_QOS11_PRIORITY_SHIFT                           (0)
#define DDRC_RESERVED_REG64_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG64_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG64_1_SHIFT                         (4)
#define DDRC_QOS11_TIMEOUT(n)                               (((n) & 0xF) << 8)
#define DDRC_QOS11_TIMEOUT_MASK                             (0xF << 8)
#define DDRC_QOS11_TIMEOUT_SHIFT                            (8)

// reg_68
#define DDRC_QOS12_PRIORITY(n)                              (((n) & 0xF) << 0)
#define DDRC_QOS12_PRIORITY_MASK                            (0xF << 0)
#define DDRC_QOS12_PRIORITY_SHIFT                           (0)
#define DDRC_RESERVED_REG68_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG68_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG68_1_SHIFT                         (4)
#define DDRC_QOS12_TIMEOUT(n)                               (((n) & 0xF) << 8)
#define DDRC_QOS12_TIMEOUT_MASK                             (0xF << 8)
#define DDRC_QOS12_TIMEOUT_SHIFT                            (8)

// reg_70
#define DDRC_QOS13_PRIORITY(n)                              (((n) & 0xF) << 0)
#define DDRC_QOS13_PRIORITY_MASK                            (0xF << 0)
#define DDRC_QOS13_PRIORITY_SHIFT                           (0)
#define DDRC_RESERVED_REG70_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG70_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG70_1_SHIFT                         (4)
#define DDRC_QOS13_TIMEOUT(n)                               (((n) & 0xF) << 8)
#define DDRC_QOS13_TIMEOUT_MASK                             (0xF << 8)
#define DDRC_QOS13_TIMEOUT_SHIFT                            (8)

// reg_74
#define DDRC_QOS14_PRIORITY(n)                              (((n) & 0xF) << 0)
#define DDRC_QOS14_PRIORITY_MASK                            (0xF << 0)
#define DDRC_QOS14_PRIORITY_SHIFT                           (0)
#define DDRC_RESERVED_REG74_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG74_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG74_1_SHIFT                         (4)
#define DDRC_QOS14_TIMEOUT(n)                               (((n) & 0xF) << 8)
#define DDRC_QOS14_TIMEOUT_MASK                             (0xF << 8)
#define DDRC_QOS14_TIMEOUT_SHIFT                            (8)

// reg_78
#define DDRC_QOS15_PRIORITY(n)                              (((n) & 0xF) << 0)
#define DDRC_QOS15_PRIORITY_MASK                            (0xF << 0)
#define DDRC_QOS15_PRIORITY_SHIFT                           (0)
#define DDRC_RESERVED_REG78_1(n)                            (((n) & 0xF) << 4)
#define DDRC_RESERVED_REG78_1_MASK                          (0xF << 4)
#define DDRC_RESERVED_REG78_1_SHIFT                         (4)
#define DDRC_QOS15_TIMEOUT(n)                               (((n) & 0xF) << 8)
#define DDRC_QOS15_TIMEOUT_MASK                             (0xF << 8)
#define DDRC_QOS15_TIMEOUT_SHIFT                            (8)

// reg_7c
#define DDRC_TIMEOUT_PRESCALAR(n)                           (((n) & 0x3) << 0)
#define DDRC_TIMEOUT_PRESCALAR_MASK                         (0x3 << 0)
#define DDRC_TIMEOUT_PRESCALAR_SHIFT                        (0)

// reg_80
#define DDRC_S0_RESERVE(n)                                  (((n) & 0xF) << 0)
#define DDRC_S0_RESERVE_MASK                                (0xF << 0)
#define DDRC_S0_RESERVE_SHIFT                               (0)
#define DDRC_S1_RESERVE(n)                                  (((n) & 0xF) << 4)
#define DDRC_S1_RESERVE_MASK                                (0xF << 4)
#define DDRC_S1_RESERVE_SHIFT                               (4)
#define DDRC_S2_RESERVE(n)                                  (((n) & 0xF) << 8)
#define DDRC_S2_RESERVE_MASK                                (0xF << 8)
#define DDRC_S2_RESERVE_SHIFT                               (8)
#define DDRC_S3_RESERVE(n)                                  (((n) & 0xF) << 12)
#define DDRC_S3_RESERVE_MASK                                (0xF << 12)
#define DDRC_S3_RESERVE_SHIFT                               (12)

// reg_88
#define DDRC_WRITE_THRESHOLD_ENABLE                         (1 << 0)
#define DDRC_RESERVED_REG88_1(n)                            (((n) & 0x7) << 1)
#define DDRC_RESERVED_REG88_1_MASK                          (0x7 << 1)
#define DDRC_RESERVED_REG88_1_SHIFT                         (1)
#define DDRC_WRITE_FILL_PRIORITY_1_16THS(n)                 (((n) & 0xF) << 4)
#define DDRC_WRITE_FILL_PRIORITY_1_16THS_MASK               (0xF << 4)
#define DDRC_WRITE_FILL_PRIORITY_1_16THS_SHIFT              (4)
#define DDRC_WRITE_FILL_PRIORITY_2_16THS(n)                 (((n) & 0xF) << 8)
#define DDRC_WRITE_FILL_PRIORITY_2_16THS_MASK               (0xF << 8)
#define DDRC_WRITE_FILL_PRIORITY_2_16THS_SHIFT              (8)
#define DDRC_WRITE_FILL_PRIORITY_3_16THS(n)                 (((n) & 0xF) << 12)
#define DDRC_WRITE_FILL_PRIORITY_3_16THS_MASK               (0xF << 12)
#define DDRC_WRITE_FILL_PRIORITY_3_16THS_SHIFT              (12)
#define DDRC_WRITE_FILL_PRIORITY_4_16THS(n)                 (((n) & 0xF) << 16)
#define DDRC_WRITE_FILL_PRIORITY_4_16THS_MASK               (0xF << 16)
#define DDRC_WRITE_FILL_PRIORITY_4_16THS_SHIFT              (16)
#define DDRC_WRITE_FILL_PRIORITY_5_16THS(n)                 (((n) & 0xF) << 20)
#define DDRC_WRITE_FILL_PRIORITY_5_16THS_MASK               (0xF << 20)
#define DDRC_WRITE_FILL_PRIORITY_5_16THS_SHIFT              (20)
#define DDRC_WRITE_FILL_PRIORITY_6_16THS(n)                 (((n) & 0xF) << 24)
#define DDRC_WRITE_FILL_PRIORITY_6_16THS_MASK               (0xF << 24)
#define DDRC_WRITE_FILL_PRIORITY_6_16THS_SHIFT              (24)
#define DDRC_WRITE_FILL_PRIORITY_7_16THS(n)                 (((n) & 0xF) << 28)
#define DDRC_WRITE_FILL_PRIORITY_7_16THS_MASK               (0xF << 28)
#define DDRC_WRITE_FILL_PRIORITY_7_16THS_SHIFT              (28)

// reg_8c
#define DDRC_WRITE_FILL_PRIORITY_8_16THS(n)                 (((n) & 0xF) << 0)
#define DDRC_WRITE_FILL_PRIORITY_8_16THS_MASK               (0xF << 0)
#define DDRC_WRITE_FILL_PRIORITY_8_16THS_SHIFT              (0)
#define DDRC_WRITE_FILL_PRIORITY_9_16THS(n)                 (((n) & 0xF) << 4)
#define DDRC_WRITE_FILL_PRIORITY_9_16THS_MASK               (0xF << 4)
#define DDRC_WRITE_FILL_PRIORITY_9_16THS_SHIFT              (4)
#define DDRC_WRITE_FILL_PRIORITY_10_16THS(n)                (((n) & 0xF) << 8)
#define DDRC_WRITE_FILL_PRIORITY_10_16THS_MASK              (0xF << 8)
#define DDRC_WRITE_FILL_PRIORITY_10_16THS_SHIFT             (8)
#define DDRC_WRITE_FILL_PRIORITY_11_16THS(n)                (((n) & 0xF) << 12)
#define DDRC_WRITE_FILL_PRIORITY_11_16THS_MASK              (0xF << 12)
#define DDRC_WRITE_FILL_PRIORITY_11_16THS_SHIFT             (12)
#define DDRC_WRITE_FILL_PRIORITY_12_16THS(n)                (((n) & 0xF) << 16)
#define DDRC_WRITE_FILL_PRIORITY_12_16THS_MASK              (0xF << 16)
#define DDRC_WRITE_FILL_PRIORITY_12_16THS_SHIFT             (16)
#define DDRC_WRITE_FILL_PRIORITY_13_16THS(n)                (((n) & 0xF) << 20)
#define DDRC_WRITE_FILL_PRIORITY_13_16THS_MASK              (0xF << 20)
#define DDRC_WRITE_FILL_PRIORITY_13_16THS_SHIFT             (20)
#define DDRC_WRITE_FILL_PRIORITY_14_16THS(n)                (((n) & 0xF) << 24)
#define DDRC_WRITE_FILL_PRIORITY_14_16THS_MASK              (0xF << 24)
#define DDRC_WRITE_FILL_PRIORITY_14_16THS_SHIFT             (24)
#define DDRC_WRITE_FILL_PRIORITY_15_16THS(n)                (((n) & 0xF) << 28)
#define DDRC_WRITE_FILL_PRIORITY_15_16THS_MASK              (0xF << 28)
#define DDRC_WRITE_FILL_PRIORITY_15_16THS_SHIFT             (28)

// reg_90
#define DDRC_READ_ESCALATION                                (1 << 0)
#define DDRC_READ_IN_BURST_PRIORITISATION                   (1 << 1)
#define DDRC_RESERVED_REG90_1(n)                            (((n) & 0x3) << 2)
#define DDRC_RESERVED_REG90_1_MASK                          (0x3 << 2)
#define DDRC_RESERVED_REG90_1_SHIFT                         (2)
#define DDRC_READ_FILL_PRIORITY_1_16THS(n)                  (((n) & 0xF) << 4)
#define DDRC_READ_FILL_PRIORITY_1_16THS_MASK                (0xF << 4)
#define DDRC_READ_FILL_PRIORITY_1_16THS_SHIFT               (4)
#define DDRC_READ_FILL_PRIORITY_2_16THS(n)                  (((n) & 0xF) << 8)
#define DDRC_READ_FILL_PRIORITY_2_16THS_MASK                (0xF << 8)
#define DDRC_READ_FILL_PRIORITY_2_16THS_SHIFT               (8)
#define DDRC_READ_FILL_PRIORITY_3_16THS(n)                  (((n) & 0xF) << 12)
#define DDRC_READ_FILL_PRIORITY_3_16THS_MASK                (0xF << 12)
#define DDRC_READ_FILL_PRIORITY_3_16THS_SHIFT               (12)
#define DDRC_READ_FILL_PRIORITY_4_16THS(n)                  (((n) & 0xF) << 16)
#define DDRC_READ_FILL_PRIORITY_4_16THS_MASK                (0xF << 16)
#define DDRC_READ_FILL_PRIORITY_4_16THS_SHIFT               (16)
#define DDRC_READ_FILL_PRIORITY_5_16THS(n)                  (((n) & 0xF) << 20)
#define DDRC_READ_FILL_PRIORITY_5_16THS_MASK                (0xF << 20)
#define DDRC_READ_FILL_PRIORITY_5_16THS_SHIFT               (20)
#define DDRC_READ_FILL_PRIORITY_6_16THS(n)                  (((n) & 0xF) << 24)
#define DDRC_READ_FILL_PRIORITY_6_16THS_MASK                (0xF << 24)
#define DDRC_READ_FILL_PRIORITY_6_16THS_SHIFT               (24)
#define DDRC_READ_FILL_PRIORITY_7_16THS(n)                  (((n) & 0xF) << 28)
#define DDRC_READ_FILL_PRIORITY_7_16THS_MASK                (0xF << 28)
#define DDRC_READ_FILL_PRIORITY_7_16THS_SHIFT               (28)

// reg_94
#define DDRC_READ_FILL_PRIORITY_8_16THS(n)                  (((n) & 0xF) << 0)
#define DDRC_READ_FILL_PRIORITY_8_16THS_MASK                (0xF << 0)
#define DDRC_READ_FILL_PRIORITY_8_16THS_SHIFT               (0)
#define DDRC_READ_FILL_PRIORITY_9_16THS(n)                  (((n) & 0xF) << 4)
#define DDRC_READ_FILL_PRIORITY_9_16THS_MASK                (0xF << 4)
#define DDRC_READ_FILL_PRIORITY_9_16THS_SHIFT               (4)
#define DDRC_READ_FILL_PRIORITY_10_16THS(n)                 (((n) & 0xF) << 8)
#define DDRC_READ_FILL_PRIORITY_10_16THS_MASK               (0xF << 8)
#define DDRC_READ_FILL_PRIORITY_10_16THS_SHIFT              (8)
#define DDRC_READ_FILL_PRIORITY_11_16THS(n)                 (((n) & 0xF) << 12)
#define DDRC_READ_FILL_PRIORITY_11_16THS_MASK               (0xF << 12)
#define DDRC_READ_FILL_PRIORITY_11_16THS_SHIFT              (12)
#define DDRC_READ_FILL_PRIORITY_12_16THS(n)                 (((n) & 0xF) << 16)
#define DDRC_READ_FILL_PRIORITY_12_16THS_MASK               (0xF << 16)
#define DDRC_READ_FILL_PRIORITY_12_16THS_SHIFT              (16)
#define DDRC_READ_FILL_PRIORITY_13_16THS(n)                 (((n) & 0xF) << 20)
#define DDRC_READ_FILL_PRIORITY_13_16THS_MASK               (0xF << 20)
#define DDRC_READ_FILL_PRIORITY_13_16THS_SHIFT              (20)
#define DDRC_READ_FILL_PRIORITY_14_16THS(n)                 (((n) & 0xF) << 24)
#define DDRC_READ_FILL_PRIORITY_14_16THS_MASK               (0xF << 24)
#define DDRC_READ_FILL_PRIORITY_14_16THS_SHIFT              (24)
#define DDRC_READ_FILL_PRIORITY_15_16THS(n)                 (((n) & 0xF) << 28)
#define DDRC_READ_FILL_PRIORITY_15_16THS_MASK               (0xF << 28)
#define DDRC_READ_FILL_PRIORITY_15_16THS_SHIFT              (28)

// reg_98
#define DDRC_RESERVED_REG98_1(n)                            (((n) & 0xFFF) << 0)
#define DDRC_RESERVED_REG98_1_MASK                          (0xFFF << 0)
#define DDRC_RESERVED_REG98_1_SHIFT                         (0)
#define DDRC_ACCESS_ADDRESS_MATCH(n)                        (((n) & 0xFFFFF) << 12)
#define DDRC_ACCESS_ADDRESS_MATCH_MASK                      (0xFFFFF << 12)
#define DDRC_ACCESS_ADDRESS_MATCH_SHIFT                     (12)

// reg_9c
#define DDRC_ACCESS_ADDRESS_MATCH_63_32(n)                  (((n) & 0xFFFFFFFF) << 0)
#define DDRC_ACCESS_ADDRESS_MATCH_63_32_MASK                (0xFFFFFFFF << 0)
#define DDRC_ACCESS_ADDRESS_MATCH_63_32_SHIFT               (0)

// reg_a0
#define DDRC_RESERVED_REGA0_1(n)                            (((n) & 0xFFF) << 0)
#define DDRC_RESERVED_REGA0_1_MASK                          (0xFFF << 0)
#define DDRC_RESERVED_REGA0_1_SHIFT                         (0)
#define DDRC_ACCESS_ADDRESS_MASK(n)                         (((n) & 0xFFFFF) << 12)
#define DDRC_ACCESS_ADDRESS_MASK_MASK                       (0xFFFFF << 12)
#define DDRC_ACCESS_ADDRESS_MASK_SHIFT                      (12)

// reg_a4
#define DDRC_ACCESS_ADDRESS_MASK_63_32(n)                   (((n) & 0xFFFFFFFF) << 0)
#define DDRC_ACCESS_ADDRESS_MASK_63_32_MASK                 (0xFFFFFFFF << 0)
#define DDRC_ACCESS_ADDRESS_MASK_63_32_SHIFT                (0)

// reg_b0
#define DDRC_PSRAM_CP_BIT                                   (1 << 0)
#define DDRC_PSRAM_CP_X16                                   (1 << 1)
#define DDRC_PSRAM_WRAP_EN                                  (1 << 2)
#define DDRC_PSRAM_HYPERBUS                                 (1 << 3)
#define DDRC_PSRAM_CA_PATTERN(n)                            (((n) & 0x7) << 4)
#define DDRC_PSRAM_CA_PATTERN_MASK                          (0x7 << 4)
#define DDRC_PSRAM_CA_PATTERN_SHIFT                         (4)
#define DDRC_PSRAM_CA_MAP(n)                                (((n) & 0x7) << 7)
#define DDRC_PSRAM_CA_MAP_MASK                              (0x7 << 7)
#define DDRC_PSRAM_CA_MAP_SHIFT                             (7)

// reg_b4
#define DDRC_PSRAM_CMD_WR(n)                                (((n) & 0xFF) << 0)
#define DDRC_PSRAM_CMD_WR_MASK                              (0xFF << 0)
#define DDRC_PSRAM_CMD_WR_SHIFT                             (0)
#define DDRC_PSRAM_CMD_RD(n)                                (((n) & 0xFF) << 8)
#define DDRC_PSRAM_CMD_RD_MASK                              (0xFF << 8)
#define DDRC_PSRAM_CMD_RD_SHIFT                             (8)
#define DDRC_PSRAM_CMD_MRS(n)                               (((n) & 0xFF) << 16)
#define DDRC_PSRAM_CMD_MRS_MASK                             (0xFF << 16)
#define DDRC_PSRAM_CMD_MRS_SHIFT                            (16)
#define DDRC_PSRAM_CMD_MRR(n)                               (((n) & 0xFF) << 24)
#define DDRC_PSRAM_CMD_MRR_MASK                             (0xFF << 24)
#define DDRC_PSRAM_CMD_MRR_SHIFT                            (24)

// reg_b8
#define DDRC_PSRAM_CMD_DPD(n)                               (((n) & 0xFF) << 0)
#define DDRC_PSRAM_CMD_DPD_MASK                             (0xFF << 0)
#define DDRC_PSRAM_CMD_DPD_SHIFT                            (0)
#define DDRC_PSRAM_CMD_SREF(n)                              (((n) & 0xFF) << 8)
#define DDRC_PSRAM_CMD_SREF_MASK                            (0xFF << 8)
#define DDRC_PSRAM_CMD_SREF_SHIFT                           (8)
#define DDRC_PSRAM_CMD_AUTO_REF(n)                          (((n) & 0xFF) << 16)
#define DDRC_PSRAM_CMD_AUTO_REF_MASK                        (0xFF << 16)
#define DDRC_PSRAM_CMD_AUTO_REF_SHIFT                       (16)
#define DDRC_PSRAM_CMD_PD(n)                                (((n) & 0xFF) << 24)
#define DDRC_PSRAM_CMD_PD_MASK                              (0xFF << 24)
#define DDRC_PSRAM_CMD_PD_SHIFT                             (24)

// reg_bc
#define DDRC_PSRAM_CMD_NOP(n)                               (((n) & 0xFF) << 0)
#define DDRC_PSRAM_CMD_NOP_MASK                             (0xFF << 0)
#define DDRC_PSRAM_CMD_NOP_SHIFT                            (0)
#define DDRC_PSRAM_CMD_GLB_RST(n)                           (((n) & 0xFF) << 8)
#define DDRC_PSRAM_CMD_GLB_RST_MASK                         (0xFF << 8)
#define DDRC_PSRAM_CMD_GLB_RST_SHIFT                        (8)
#define DDRC_PSRAM_CMD_SREFX(n)                             (((n) & 0xFF) << 16)
#define DDRC_PSRAM_CMD_SREFX_MASK                           (0xFF << 16)
#define DDRC_PSRAM_CMD_SREFX_SHIFT                          (16)

// reg_c0
#define DDRC_T_CPHW(n)                                      (((n) & 0xFF) << 0)
#define DDRC_T_CPHW_MASK                                    (0xFF << 0)
#define DDRC_T_CPHW_SHIFT                                   (0)
#define DDRC_T_CPHR(n)                                      (((n) & 0xFF) << 8)
#define DDRC_T_CPHR_MASK                                    (0xFF << 8)
#define DDRC_T_CPHR_SHIFT                                   (8)

// reg_100
#define DDRC_M0_STATE(n)                                    (((n) & 0xF) << 0)
#define DDRC_M0_STATE_MASK                                  (0xF << 0)
#define DDRC_M0_STATE_SHIFT                                 (0)
#define DDRC_M1_STATE(n)                                    (((n) & 0xF) << 4)
#define DDRC_M1_STATE_MASK                                  (0xF << 4)
#define DDRC_M1_STATE_SHIFT                                 (4)
#define DDRC_M0_STATE_RESERVE                               (1 << 8)
#define DDRC_M1_STATE_RESERVE                               (1 << 9)

// reg_108
#define DDRC_DIRECT_ADDR(n)                                 (((n) & 0xFFFF) << 0)
#define DDRC_DIRECT_ADDR_MASK                               (0xFFFF << 0)
#define DDRC_DIRECT_ADDR_SHIFT                              (0)
#define DDRC_DIRECT_BA(n)                                   (((n) & 0x7) << 16)
#define DDRC_DIRECT_BA_MASK                                 (0x7 << 16)
#define DDRC_DIRECT_BA_SHIFT                                (16)
#define DDRC_RESERVED_REG108_1                              (1 << 19)
#define DDRC_CHIP_ADDR                                      (1 << 20)
#define DDRC_RESERVED_REG108_2(n)                           (((n) & 0x7) << 21)
#define DDRC_RESERVED_REG108_2_MASK                         (0x7 << 21)
#define DDRC_RESERVED_REG108_2_SHIFT                        (21)
#define DDRC_CHANNEL_ADDR                                   (1 << 24)
#define DDRC_RESERVED_REG108_3(n)                           (((n) & 0x3) << 25)
#define DDRC_RESERVED_REG108_3_MASK                         (0x3 << 25)
#define DDRC_RESERVED_REG108_3_SHIFT                        (25)
#define DDRC_DIRECT_CMD(n)                                  (((n) & 0x1F) << 27)
#define DDRC_DIRECT_CMD_MASK                                (0x1F << 27)
#define DDRC_DIRECT_CMD_SHIFT                               (27)

// reg_110
#define DDRC_MR_DATA(n)                                     (((n) & 0xFF) << 0)
#define DDRC_MR_DATA_MASK                                   (0xFF << 0)
#define DDRC_MR_DATA_SHIFT                                  (0)

// reg_120
#define DDRC_PER_BANK_REFRESH                               (1 << 0)

// reg_128
#define DDRC_COMBINED_INT_EN                                (1 << 0)
#define DDRC_ECC_SEC_INT_EN                                 (1 << 1)
#define DDRC_ECC_DED_INT_EN                                 (1 << 2)
#define DDRC_ECC_OVERFLOW_INT_EN                            (1 << 3)

// reg_130
#define DDRC_COMBINED_INT_CLR                               (1 << 0)
#define DDRC_ECC_SEC_INT_CLR                                (1 << 1)
#define DDRC_ECC_DED_INT_CLR                                (1 << 2)
#define DDRC_ECC_OVERFLOW_INT_CLR                           (1 << 3)

// reg_138
#define DDRC_COMBINED_INT_STATUS                            (1 << 0)
#define DDRC_ECC_SEC_INT_STATUS                             (1 << 1)
#define DDRC_ECC_DED_INT_STATUS                             (1 << 2)
#define DDRC_ECC_OVERFLOW_INT_STATUS                        (1 << 3)

// reg_140
#define DDRC_INTERRUPT_ADDR(n)                              (((n) & 0xFFFFFFFF) << 0)
#define DDRC_INTERRUPT_ADDR_MASK                            (0xFFFFFFFF << 0)
#define DDRC_INTERRUPT_ADDR_SHIFT                           (0)

// reg_148
#define DDRC_ECC_ENABLE                                     (1 << 0)

// reg_200
#define DDRC_T_REFI(n)                                      (((n) & 0x7FF) << 0)
#define DDRC_T_REFI_MASK                                    (0x7FF << 0)
#define DDRC_T_REFI_SHIFT                                   (0)

// reg_204
#define DDRC_T_RFC(n)                                       (((n) & 0x1FF) << 0)
#define DDRC_T_RFC_MASK                                     (0x1FF << 0)
#define DDRC_T_RFC_SHIFT                                    (0)
#define DDRC_RESERVED_REG204_1(n)                           (((n) & 0x7F) << 9)
#define DDRC_RESERVED_REG204_1_MASK                         (0x7F << 9)
#define DDRC_RESERVED_REG204_1_SHIFT                        (9)
#define DDRC_T_RFCAB(n)                                     (((n) & 0x1FF) << 16)
#define DDRC_T_RFCAB_MASK                                   (0x1FF << 16)
#define DDRC_T_RFCAB_SHIFT                                  (16)

// reg_208
#define DDRC_T_MRR(n)                                       (((n) & 0x7) << 0)
#define DDRC_T_MRR_MASK                                     (0x7 << 0)
#define DDRC_T_MRR_SHIFT                                    (0)

// reg_20c
#define DDRC_T_MRW(n)                                       (((n) & 0x7F) << 0)
#define DDRC_T_MRW_MASK                                     (0x7F << 0)
#define DDRC_T_MRW_SHIFT                                    (0)
#define DDRC_T_MRW_VRCG(n)                                  (((n) & 0x1FF) << 7)
#define DDRC_T_MRW_VRCG_MASK                                (0x1FF << 7)
#define DDRC_T_MRW_VRCG_SHIFT                               (7)

// reg_218
#define DDRC_T_RCD(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_RCD_MASK                                     (0xFF << 0)
#define DDRC_T_RCD_SHIFT                                    (0)

// reg_21c
#define DDRC_T_RAS(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_RAS_MASK                                     (0xFF << 0)
#define DDRC_T_RAS_SHIFT                                    (0)

// reg_220
#define DDRC_T_RP(n)                                        (((n) & 0xFF) << 0)
#define DDRC_T_RP_MASK                                      (0xFF << 0)
#define DDRC_T_RP_SHIFT                                     (0)

// reg_224
#define DDRC_T_RPALL(n)                                     (((n) & 0xFF) << 0)
#define DDRC_T_RPALL_MASK                                   (0xFF << 0)
#define DDRC_T_RPALL_SHIFT                                  (0)

// reg_228
#define DDRC_T_RRD(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_RRD_MASK                                     (0xFF << 0)
#define DDRC_T_RRD_SHIFT                                    (0)
#define DDRC_T_RRD_L(n)                                     (((n) & 0xFF) << 8)
#define DDRC_T_RRD_L_MASK                                   (0xFF << 8)
#define DDRC_T_RRD_L_SHIFT                                  (8)

// reg_22c
#define DDRC_T_FAW(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_FAW_MASK                                     (0xFF << 0)
#define DDRC_T_FAW_SHIFT                                    (0)

// reg_230
#define DDRC_READ_LATENCY(n)                                (((n) & 0xFF) << 0)
#define DDRC_READ_LATENCY_MASK                              (0xFF << 0)
#define DDRC_READ_LATENCY_SHIFT                             (0)

// reg_234
#define DDRC_T_RTR(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_RTR_MASK                                     (0xFF << 0)
#define DDRC_T_RTR_SHIFT                                    (0)
#define DDRC_T_RTR_CS(n)                                    (((n) & 0xFF) << 8)
#define DDRC_T_RTR_CS_MASK                                  (0xFF << 8)
#define DDRC_T_RTR_CS_SHIFT                                 (8)

// reg_238
#define DDRC_T_RTW(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_RTW_MASK                                     (0xFF << 0)
#define DDRC_T_RTW_SHIFT                                    (0)

// reg_23c
#define DDRC_T_RTP(n)                                       (((n) & 0x1F) << 0)
#define DDRC_T_RTP_MASK                                     (0x1F << 0)
#define DDRC_T_RTP_SHIFT                                    (0)

// reg_240
#define DDRC_WRITE_LATENCY(n)                               (((n) & 0xFF) << 0)
#define DDRC_WRITE_LATENCY_MASK                             (0xFF << 0)
#define DDRC_WRITE_LATENCY_SHIFT                            (0)

// reg_244
#define DDRC_T_WR(n)                                        (((n) & 0xFF) << 0)
#define DDRC_T_WR_MASK                                      (0xFF << 0)
#define DDRC_T_WR_SHIFT                                     (0)

// reg_248
#define DDRC_T_WTR(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_WTR_MASK                                     (0xFF << 0)
#define DDRC_T_WTR_SHIFT                                    (0)
#define DDRC_RESERVED_REG248_1(n)                           (((n) & 0xFF) << 8)
#define DDRC_RESERVED_REG248_1_MASK                         (0xFF << 8)
#define DDRC_RESERVED_REG248_1_SHIFT                        (8)
#define DDRC_T_WTR_CS(n)                                    (((n) & 0xFF) << 16)
#define DDRC_T_WTR_CS_MASK                                  (0xFF << 16)
#define DDRC_T_WTR_CS_SHIFT                                 (16)

// reg_24c
#define DDRC_T_WTW(n)                                       (((n) & 0xFF) << 0)
#define DDRC_T_WTW_MASK                                     (0xFF << 0)
#define DDRC_T_WTW_SHIFT                                    (0)
#define DDRC_T_MWTMW(n)                                     (((n) & 0x3F) << 8)
#define DDRC_T_MWTMW_MASK                                   (0x3F << 8)
#define DDRC_T_MWTMW_SHIFT                                  (8)
#define DDRC_T_MWTW(n)                                      (((n) & 0x3F) << 14)
#define DDRC_T_MWTW_MASK                                    (0x3F << 14)
#define DDRC_T_MWTW_SHIFT                                   (14)
#define DDRC_T_WTMW(n)                                      (((n) & 0x3F) << 20)
#define DDRC_T_WTMW_MASK                                    (0x3F << 20)
#define DDRC_T_WTMW_SHIFT                                   (20)
#define DDRC_T_WTW_CS(n)                                    (((n) & 0x3F) << 26)
#define DDRC_T_WTW_CS_MASK                                  (0x3F << 26)
#define DDRC_T_WTW_CS_SHIFT                                 (26)

// reg_250
#define DDRC_T_ECKD(n)                                      (((n) & 0xF) << 0)
#define DDRC_T_ECKD_MASK                                    (0xF << 0)
#define DDRC_T_ECKD_SHIFT                                   (0)

// reg_254
#define DDRC_T_XCKD(n)                                      (((n) & 0xF) << 0)
#define DDRC_T_XCKD_MASK                                    (0xF << 0)
#define DDRC_T_XCKD_SHIFT                                   (0)
#define DDRC_T_CKD(n)                                       (((n) & 0xF) << 4)
#define DDRC_T_CKD_MASK                                     (0xF << 4)
#define DDRC_T_CKD_SHIFT                                    (4)

// reg_258
#define DDRC_T_EP(n)                                        (((n) & 0xFFFFF) << 0)
#define DDRC_T_EP_MASK                                      (0xFFFFF << 0)
#define DDRC_T_EP_SHIFT                                     (0)

// reg_25c
#define DDRC_T_XP(n)                                        (((n) & 0xFFFF) << 0)
#define DDRC_T_XP_MASK                                      (0xFFFF << 0)
#define DDRC_T_XP_SHIFT                                     (0)
#define DDRC_T_XPDLL(n)                                     (((n) & 0xFFFF) << 16)
#define DDRC_T_XPDLL_MASK                                   (0xFFFF << 16)
#define DDRC_T_XPDLL_SHIFT                                  (16)

// reg_260
#define DDRC_T_ESR(n)                                       (((n) & 0xFFFF) << 0)
#define DDRC_T_ESR_MASK                                     (0xFFFF << 0)
#define DDRC_T_ESR_SHIFT                                    (0)

// reg_264
#define DDRC_T_XSR(n)                                       (((n) & 0xFFFF) << 0)
#define DDRC_T_XSR_MASK                                     (0xFFFF << 0)
#define DDRC_T_XSR_SHIFT                                    (0)
#define DDRC_T_XSRDLL(n)                                    (((n) & 0xFFFF) << 16)
#define DDRC_T_XSRDLL_MASK                                  (0xFFFF << 16)
#define DDRC_T_XSRDLL_SHIFT                                 (16)

// reg_268
#define DDRC_T_SRCKD(n)                                     (((n) & 0xF) << 0)
#define DDRC_T_SRCKD_MASK                                   (0xF << 0)
#define DDRC_T_SRCKD_SHIFT                                  (0)

// reg_26c
#define DDRC_T_CKSRD(n)                                     (((n) & 0xF) << 0)
#define DDRC_T_CKSRD_MASK                                   (0xF << 0)
#define DDRC_T_CKSRD_SHIFT                                  (0)

// reg_300
#define DDRC_T_RDDATA_EN(n)                                 (((n) & 0xFF) << 0)
#define DDRC_T_RDDATA_EN_MASK                               (0xFF << 0)
#define DDRC_T_RDDATA_EN_SHIFT                              (0)
#define DDRC_T_RDDATA_EN1(n)                                (((n) & 0xFF) << 8)
#define DDRC_T_RDDATA_EN1_MASK                              (0xFF << 8)
#define DDRC_T_RDDATA_EN1_SHIFT                             (8)

// reg_304
#define DDRC_T_PHYWRLAT(n)                                  (((n) & 0xFF) << 0)
#define DDRC_T_PHYWRLAT_MASK                                (0xFF << 0)
#define DDRC_T_PHYWRLAT_SHIFT                               (0)
#define DDRC_T_PHYWRDATA(n)                                 (((n) & 0x3) << 8)
#define DDRC_T_PHYWRDATA_MASK                               (0x3 << 8)
#define DDRC_T_PHYWRDATA_SHIFT                              (8)

// reg_308
#define DDRC_RDLVL_MODE(n)                                  (((n) & 0x3) << 0)
#define DDRC_RDLVL_MODE_MASK                                (0x3 << 0)
#define DDRC_RDLVL_MODE_SHIFT                               (0)
#define DDRC_RESERVED_REG308_1(n)                           (((n) & 0x3) << 2)
#define DDRC_RESERVED_REG308_1_MASK                         (0x3 << 2)
#define DDRC_RESERVED_REG308_1_SHIFT                        (2)
#define DDRC_RDLVL_SETUP                                    (1 << 4)
#define DDRC_RESERVED_REG308_2(n)                           (((n) & 0x7) << 5)
#define DDRC_RESERVED_REG308_2_MASK                         (0x7 << 5)
#define DDRC_RESERVED_REG308_2_SHIFT                        (5)
#define DDRC_RDLVL_COMMAND(n)                               (((n) & 0x3) << 8)
#define DDRC_RDLVL_COMMAND_MASK                             (0x3 << 8)
#define DDRC_RDLVL_COMMAND_SHIFT                            (8)
#define DDRC_RESERVED_REG308_3(n)                           (((n) & 0x3) << 10)
#define DDRC_RESERVED_REG308_3_MASK                         (0x3 << 10)
#define DDRC_RESERVED_REG308_3_SHIFT                        (10)
#define DDRC_RDLVL_REFRESH(n)                               (((n) & 0x3) << 12)
#define DDRC_RDLVL_REFRESH_MASK                             (0x3 << 12)
#define DDRC_RDLVL_REFRESH_SHIFT                            (12)
#define DDRC_RESERVED_REG308_4(n)                           (((n) & 0x3) << 14)
#define DDRC_RESERVED_REG308_4_MASK                         (0x3 << 14)
#define DDRC_RESERVED_REG308_4_SHIFT                        (14)
#define DDRC_RDLVL_REG_SELECT                               (1 << 16)

// reg_30c
#define DDRC_RDLVL_MRS(n)                                   (((n) & 0x1FFF) << 0)
#define DDRC_RDLVL_MRS_MASK                                 (0x1FFF << 0)
#define DDRC_RDLVL_MRS_SHIFT                                (0)

// reg_310
#define DDRC_RDLVL_REQ(n)                                   (((n) & 0x3) << 0)
#define DDRC_RDLVL_REQ_MASK                                 (0x3 << 0)
#define DDRC_RDLVL_REQ_SHIFT                                (0)
#define DDRC_RESERVED_REG310_1(n)                           (((n) & 0x3FFFFF) << 2)
#define DDRC_RESERVED_REG310_1_MASK                         (0x3FFFFF << 2)
#define DDRC_RESERVED_REG310_1_SHIFT                        (2)
#define DDRC_RDLVL_CHIP_ADDR                                (1 << 24)
#define DDRC_RESERVED_REG310_2(n)                           (((n) & 0x7) << 25)
#define DDRC_RESERVED_REG310_2_MASK                         (0x7 << 25)
#define DDRC_RESERVED_REG310_2_SHIFT                        (25)
#define DDRC_RDLVL_CHANNEL_ADDR                             (1 << 28)

// reg_318
#define DDRC_T_RDLVL_EN(n)                                  (((n) & 0x3F) << 0)
#define DDRC_T_RDLVL_EN_MASK                                (0x3F << 0)
#define DDRC_T_RDLVL_EN_SHIFT                               (0)

// reg_31c
#define DDRC_T_RDLVL_RR(n)                                  (((n) & 0x3F) << 0)
#define DDRC_T_RDLVL_RR_MASK                                (0x3F << 0)
#define DDRC_T_RDLVL_RR_SHIFT                               (0)

// reg_328
#define DDRC_WRLVL_MODE(n)                                  (((n) & 0x3) << 0)
#define DDRC_WRLVL_MODE_MASK                                (0x3 << 0)
#define DDRC_WRLVL_MODE_SHIFT                               (0)
#define DDRC_RESERVED_REG328_1(n)                           (((n) & 0x3FF) << 2)
#define DDRC_RESERVED_REG328_1_MASK                         (0x3FF << 2)
#define DDRC_RESERVED_REG328_1_SHIFT                        (2)
#define DDRC_WRLVL_REFRESH(n)                               (((n) & 0x3) << 12)
#define DDRC_WRLVL_REFRESH_MASK                             (0x3 << 12)
#define DDRC_WRLVL_REFRESH_SHIFT                            (12)

// reg_32c
#define DDRC_WRLVL_MRS(n)                                   (((n) & 0x1FFF) << 0)
#define DDRC_WRLVL_MRS_MASK                                 (0x1FFF << 0)
#define DDRC_WRLVL_MRS_SHIFT                                (0)

// reg_330
#define DDRC_WRLVL_REQ                                      (1 << 0)
#define DDRC_RESERVED_REG330_1(n)                           (((n) & 0x7FFFFF) << 1)
#define DDRC_RESERVED_REG330_1_MASK                         (0x7FFFFF << 1)
#define DDRC_RESERVED_REG330_1_SHIFT                        (1)
#define DDRC_WRLVL_CHIP_ADDR                                (1 << 24)
#define DDRC_RESERVED_REG330_2(n)                           (((n) & 0x7) << 25)
#define DDRC_RESERVED_REG330_2_MASK                         (0x7 << 25)
#define DDRC_RESERVED_REG330_2_SHIFT                        (25)
#define DDRC_WRLVL_CHANNEL_ADDR                             (1 << 28)

// reg_338
#define DDRC_T_WRLVL_EN(n)                                  (((n) & 0x3F) << 0)
#define DDRC_T_WRLVL_EN_MASK                                (0x3F << 0)
#define DDRC_T_WRLVL_EN_SHIFT                               (0)

// reg_33c
#define DDRC_T_WRLVL_WW(n)                                  (((n) & 0x3F) << 0)
#define DDRC_T_WRLVL_WW_MASK                                (0x3F << 0)
#define DDRC_T_WRLVL_WW_SHIFT                               (0)

// reg_348
#define DDRC_LP_WR_EN                                       (1 << 0)
#define DDRC_LP_RD_EN                                       (1 << 1)
#define DDRC_LP_IDLE_EN                                     (1 << 2)
#define DDRC_LP_PD_EN                                       (1 << 3)
#define DDRC_LP_SREF_EN                                     (1 << 4)
#define DDRC_LP_DPD_EN                                      (1 << 5)
#define DDRC_LP_SREF_PD_EN                                  (1 << 6)
#define DDRC_RESERVED_REG348_1                              (1 << 7)
#define DDRC_LP_WAKEUP_WR(n)                                (((n) & 0xF) << 8)
#define DDRC_LP_WAKEUP_WR_MASK                              (0xF << 8)
#define DDRC_LP_WAKEUP_WR_SHIFT                             (8)
#define DDRC_LP_WAKEUP_RD(n)                                (((n) & 0xF) << 12)
#define DDRC_LP_WAKEUP_RD_MASK                              (0xF << 12)
#define DDRC_LP_WAKEUP_RD_SHIFT                             (12)
#define DDRC_LP_WAKEUP_IDLE(n)                              (((n) & 0xF) << 16)
#define DDRC_LP_WAKEUP_IDLE_MASK                            (0xF << 16)
#define DDRC_LP_WAKEUP_IDLE_SHIFT                           (16)
#define DDRC_LP_WAKEUP_PD(n)                                (((n) & 0xF) << 20)
#define DDRC_LP_WAKEUP_PD_MASK                              (0xF << 20)
#define DDRC_LP_WAKEUP_PD_SHIFT                             (20)
#define DDRC_LP_WAKEUP_SREF(n)                              (((n) & 0xF) << 24)
#define DDRC_LP_WAKEUP_SREF_MASK                            (0xF << 24)
#define DDRC_LP_WAKEUP_SREF_SHIFT                           (24)
#define DDRC_LP_WAKEUP_DPD(n)                               (((n) & 0xF) << 28)
#define DDRC_LP_WAKEUP_DPD_MASK                             (0xF << 28)
#define DDRC_LP_WAKEUP_DPD_SHIFT                            (28)

// reg_350
#define DDRC_PHYUPD_TYPE_00(n)                              (((n) & 0x3) << 0)
#define DDRC_PHYUPD_TYPE_00_MASK                            (0x3 << 0)
#define DDRC_PHYUPD_TYPE_00_SHIFT                           (0)
#define DDRC_PHYUPD_TYPE_01(n)                              (((n) & 0x3) << 2)
#define DDRC_PHYUPD_TYPE_01_MASK                            (0x3 << 2)
#define DDRC_PHYUPD_TYPE_01_SHIFT                           (2)
#define DDRC_PHYUPD_TYPE_10(n)                              (((n) & 0x3) << 4)
#define DDRC_PHYUPD_TYPE_10_MASK                            (0x3 << 4)
#define DDRC_PHYUPD_TYPE_10_SHIFT                           (4)
#define DDRC_PHYUPD_TYPE_11(n)                              (((n) & 0x3) << 6)
#define DDRC_PHYUPD_TYPE_11_MASK                            (0x3 << 6)
#define DDRC_PHYUPD_TYPE_11_SHIFT                           (6)

// reg_400
#define DDRC_USER_STATUS(n)                                 (((n) & 0xFF) << 0)
#define DDRC_USER_STATUS_MASK                               (0xFF << 0)
#define DDRC_USER_STATUS_SHIFT                              (0)

// reg_404
#define DDRC_USER_CONFIG0(n)                                (((n) & 0xFF) << 0)
#define DDRC_USER_CONFIG0_MASK                              (0xFF << 0)
#define DDRC_USER_CONFIG0_SHIFT                             (0)

// reg_408
#define DDRC_USER_CONFIG1(n)                                (((n) & 0xFF) << 0)
#define DDRC_USER_CONFIG1_MASK                              (0xFF << 0)
#define DDRC_USER_CONFIG1_SHIFT                             (0)

// reg_e00
#define DDRC_INTEG_TEST_EN                                  (1 << 0)

// reg_e08
#define DDRC_COMBINED_INTEG                                 (1 << 0)
#define DDRC_ECC_SEC_INTEG                                  (1 << 1)
#define DDRC_ECC_DED_INTEG                                  (1 << 2)
#define DDRC_ECC_OVERFLOW_INTEG                             (1 << 3)

// reg_fe0
#define DDRC_PART_0(n)                                      (((n) & 0xFF) << 0)
#define DDRC_PART_0_MASK                                    (0xFF << 0)
#define DDRC_PART_0_SHIFT                                   (0)

// reg_fe4
#define DDRC_PART_1(n)                                      (((n) & 0xF) << 0)
#define DDRC_PART_1_MASK                                    (0xF << 0)
#define DDRC_PART_1_SHIFT                                   (0)
#define DDRC_DES_0(n)                                       (((n) & 0xF) << 4)
#define DDRC_DES_0_MASK                                     (0xF << 4)
#define DDRC_DES_0_SHIFT                                    (4)

// reg_fe8
#define DDRC_DES_1(n)                                       (((n) & 0x7) << 0)
#define DDRC_DES_1_MASK                                     (0x7 << 0)
#define DDRC_DES_1_SHIFT                                    (0)
#define DDRC_JEDEC                                          (1 << 3)
#define DDRC_REVISION(n)                                    (((n) & 0xF) << 4)
#define DDRC_REVISION_MASK                                  (0xF << 4)
#define DDRC_REVISION_SHIFT                                 (4)

// reg_fec
#define DDRC_CMOD(n)                                        (((n) & 0xFF) << 0)
#define DDRC_CMOD_MASK                                      (0xFF << 0)
#define DDRC_CMOD_SHIFT                                     (0)

// reg_ff0
#define DDRC_PRMBL_0(n)                                     (((n) & 0xFF) << 0)
#define DDRC_PRMBL_0_MASK                                   (0xFF << 0)
#define DDRC_PRMBL_0_SHIFT                                  (0)

// reg_ff4
#define DDRC_PRMBL_1(n)                                     (((n) & 0xF) << 0)
#define DDRC_PRMBL_1_MASK                                   (0xF << 0)
#define DDRC_PRMBL_1_SHIFT                                  (0)
#define DDRC_CLASS(n)                                       (((n) & 0xF) << 4)
#define DDRC_CLASS_MASK                                     (0xF << 4)
#define DDRC_CLASS_SHIFT                                    (4)

// reg_ff8
#define DDRC_PRMBL_2(n)                                     (((n) & 0xFF) << 0)
#define DDRC_PRMBL_2_MASK                                   (0xFF << 0)
#define DDRC_PRMBL_2_SHIFT                                  (0)

// reg_ffc
#define DDRC_PRMBL_3(n)                                     (((n) & 0xFF) << 0)
#define DDRC_PRMBL_3_MASK                                   (0xFF << 0)
#define DDRC_PRMBL_3_SHIFT                                  (0)

#endif
