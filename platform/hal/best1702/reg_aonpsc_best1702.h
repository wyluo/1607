/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
#ifndef __REG_AONPSC_BEST1702_H__
#define __REG_AONPSC_BEST1702_H__

#include "plat_types.h"

struct AONPSC_T {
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
    __IO uint32_t REG_0C8;
    __IO uint32_t REG_0CC;
    __IO uint32_t REG_0D0;
    __IO uint32_t REG_0D4;
    __IO uint32_t REG_0D8;
    __IO uint32_t REG_0DC;
    __IO uint32_t REG_0E0;
    __IO uint32_t REG_0E4;
    __IO uint32_t REG_0E8;
    __IO uint32_t REG_0EC;
    __IO uint32_t REG_0F0;
    __IO uint32_t REG_0F4;
    __IO uint32_t REG_0F8;
    __IO uint32_t REG_0FC;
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
    __IO uint32_t REG_1A8;
    __IO uint32_t REG_1AC;
    __IO uint32_t REG_1B0;
    __IO uint32_t REG_1B4;
    __IO uint32_t REG_1B8;
    __IO uint32_t REG_1BC;
    __IO uint32_t REG_1C0;
    __IO uint32_t REG_1C4;
    __IO uint32_t REG_1C8;
    __IO uint32_t REG_1CC;
    __IO uint32_t REG_1D0;
    __IO uint32_t REG_1D4;
    __IO uint32_t REG_1D8;
    __IO uint32_t REG_1DC;
    __IO uint32_t REG_1E0;
    __IO uint32_t REG_1E4;
    __IO uint32_t REG_1E8;
    __IO uint32_t REG_1EC;
    __IO uint32_t REG_1F0;
    __IO uint32_t REG_1F4;
    __IO uint32_t REG_1F8;
    __IO uint32_t REG_1FC;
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
    __IO uint32_t REG_264;
    __IO uint32_t REG_268;
    __IO uint32_t REG_26C;
    __IO uint32_t REG_270;
    __IO uint32_t REG_274;
    __IO uint32_t REG_278;
    __IO uint32_t REG_27C;
    __IO uint32_t REG_280;
    __IO uint32_t REG_284;
    __IO uint32_t REG_288;
    __IO uint32_t REG_28C;
    __IO uint32_t REG_290;
    __IO uint32_t REG_294;
    __IO uint32_t REG_298;
    __IO uint32_t REG_29C;
    __IO uint32_t REG_2A0;
    __IO uint32_t REG_2A4;
    __IO uint32_t REG_2A8;
    __IO uint32_t REG_2AC;
    __IO uint32_t REG_2B0;
    __IO uint32_t REG_2B4;
    __IO uint32_t REG_2B8;
    __IO uint32_t REG_2BC;
    __IO uint32_t REG_2C0;
    __IO uint32_t REG_2C4;
    __IO uint32_t REG_2C8;
    __IO uint32_t REG_2CC;
    __IO uint32_t REG_2D0;
};

// reg_00
#define PSC_AON_SYS_PG_AUTO_EN                              (1 << 0)
#define PSC_AON_SYS_PG_HW_EN                                (1 << 1)
#define PSC_AON_SYS_BYPASS_PWR_MEM                          (1 << 2)
#define PSC_AON_SYS_BUS_SLP_EN                              (1 << 3)
#define PSC_AON_SYS_BISR_EN                                 (1 << 4)
#define PSC_AON_SYS_BISR_DONE_DR                            (1 << 5)

// reg_04
#define PSC_AON_SYS_PSW_ACK_VALID                           (1 << 0)
#define PSC_AON_SYS_RESERVED(n)                             (((n) & 0x7F) << 1)
#define PSC_AON_SYS_RESERVED_MASK                           (0x7F << 1)
#define PSC_AON_SYS_RESERVED_SHIFT                          (1)
#define PSC_AON_SYS_MAIN_STATE(n)                           (((n) & 0x3) << 8)
#define PSC_AON_SYS_MAIN_STATE_MASK                         (0x3 << 8)
#define PSC_AON_SYS_MAIN_STATE_SHIFT                        (8)
#define PSC_AON_SYS_POWERDN_STATE(n)                        (((n) & 0x7) << 10)
#define PSC_AON_SYS_POWERDN_STATE_MASK                      (0x7 << 10)
#define PSC_AON_SYS_POWERDN_STATE_SHIFT                     (10)
#define PSC_AON_SYS_POWERUP_STATE(n)                        (((n) & 0xF) << 13)
#define PSC_AON_SYS_POWERUP_STATE_MASK                      (0xF << 13)
#define PSC_AON_SYS_POWERUP_STATE_SHIFT                     (13)

// reg_08
#define PSC_AON_SYS_POWERDN_TIMER1(n)                       (((n) & 0x3F) << 0)
#define PSC_AON_SYS_POWERDN_TIMER1_MASK                     (0x3F << 0)
#define PSC_AON_SYS_POWERDN_TIMER1_SHIFT                    (0)
#define PSC_AON_SYS_POWERDN_TIMER2(n)                       (((n) & 0x3F) << 6)
#define PSC_AON_SYS_POWERDN_TIMER2_MASK                     (0x3F << 6)
#define PSC_AON_SYS_POWERDN_TIMER2_SHIFT                    (6)
#define PSC_AON_SYS_POWERDN_TIMER3(n)                       (((n) & 0x3F) << 12)
#define PSC_AON_SYS_POWERDN_TIMER3_MASK                     (0x3F << 12)
#define PSC_AON_SYS_POWERDN_TIMER3_SHIFT                    (12)
#define PSC_AON_SYS_POWERDN_TIMER4(n)                       (((n) & 0x3F) << 18)
#define PSC_AON_SYS_POWERDN_TIMER4_MASK                     (0x3F << 18)
#define PSC_AON_SYS_POWERDN_TIMER4_SHIFT                    (18)
#define PSC_AON_SYS_POWERDN_TIMER5(n)                       (((n) & 0xFF) << 24)
#define PSC_AON_SYS_POWERDN_TIMER5_MASK                     (0xFF << 24)
#define PSC_AON_SYS_POWERDN_TIMER5_SHIFT                    (24)

// reg_0c
#define PSC_AON_SYS_POWERUP_TIMER1(n)                       (((n) & 0x3F) << 0)
#define PSC_AON_SYS_POWERUP_TIMER1_MASK                     (0x3F << 0)
#define PSC_AON_SYS_POWERUP_TIMER1_SHIFT                    (0)
#define PSC_AON_SYS_POWERUP_TIMER2(n)                       (((n) & 0xFF) << 6)
#define PSC_AON_SYS_POWERUP_TIMER2_MASK                     (0xFF << 6)
#define PSC_AON_SYS_POWERUP_TIMER2_SHIFT                    (6)
#define PSC_AON_SYS_POWERUP_TIMER3(n)                       (((n) & 0x3F) << 14)
#define PSC_AON_SYS_POWERUP_TIMER3_MASK                     (0x3F << 14)
#define PSC_AON_SYS_POWERUP_TIMER3_SHIFT                    (14)
#define PSC_AON_SYS_POWERUP_TIMER4(n)                       (((n) & 0x3F) << 20)
#define PSC_AON_SYS_POWERUP_TIMER4_MASK                     (0x3F << 20)
#define PSC_AON_SYS_POWERUP_TIMER4_SHIFT                    (20)
#define PSC_AON_SYS_POWERUP_TIMER5(n)                       (((n) & 0x3F) << 26)
#define PSC_AON_SYS_POWERUP_TIMER5_MASK                     (0x3F << 26)
#define PSC_AON_SYS_POWERUP_TIMER5_SHIFT                    (26)

// reg_10
#define PSC_AON_SYS_POWERDN_START                           (1 << 0)

// reg_14
#define PSC_AON_SYS_POWERUP_START                           (1 << 0)
#define PSC_AON_SYS_BISR_SELECT_BUF_CLR                     (1 << 1)

// reg_18
#define PSC_AON_SYS_CLK_STOP_REG                            (1 << 0)
#define PSC_AON_SYS_ISO_EN_REG                              (1 << 1)
#define PSC_AON_SYS_RESETN_ASSERT_REG                       (1 << 2)
#define PSC_AON_SYS_PSW_EN_REG                              (1 << 3)
#define PSC_AON_SYS_CLK_STOP_DR                             (1 << 4)
#define PSC_AON_SYS_ISO_EN_DR                               (1 << 5)
#define PSC_AON_SYS_RESETN_ASSERT_DR                        (1 << 6)
#define PSC_AON_SYS_PSW_EN_DR                               (1 << 7)
#define PSC_AON_SYS_MEM_PSW_EN_REG                          (1 << 8)
#define PSC_AON_SYS_MEM_PSW_EN_DR                           (1 << 9)
#define PSC_AON_SYS_BUS_SLP_REQ_REG                         (1 << 10)
#define PSC_AON_SYS_BUS_SLP_REQ_DR                          (1 << 11)
#define PSC_AON_SYS_BISR_EN_REG                             (1 << 12)
#define PSC_AON_SYS_BISR_EN_DR                              (1 << 13)
#define PSC_AON_SYS_BISR_RSTN_REG                           (1 << 14)
#define PSC_AON_SYS_BISR_RSTN_DR                            (1 << 15)
#define PSC_AON_SYS_BUS_SLP_ACK_SYNC                        (1 << 16)

#if 0
// reg_1c
#define PSC_AON_SYS_MAIN_STATE(n)                           (((n) & 0x3) << 0)
#define PSC_AON_SYS_MAIN_STATE_MASK                         (0x3 << 0)
#define PSC_AON_SYS_MAIN_STATE_SHIFT                        (0)
#define PSC_AON_SYS_POWERDN_STATE(n)                        (((n) & 0x7) << 2)
#define PSC_AON_SYS_POWERDN_STATE_MASK                      (0x7 << 2)
#define PSC_AON_SYS_POWERDN_STATE_SHIFT                     (2)
#define PSC_AON_SYS_POWERUP_STATE(n)                        (((n) & 0xF) << 5)
#define PSC_AON_SYS_POWERUP_STATE_MASK                      (0xF << 5)
#define PSC_AON_SYS_POWERUP_STATE_SHIFT                     (5)
#define PSC_AON_BTC_MAIN_STATE(n)                           (((n) & 0x3) << 9)
#define PSC_AON_BTC_MAIN_STATE_MASK                         (0x3 << 9)
#define PSC_AON_BTC_MAIN_STATE_SHIFT                        (9)
#define PSC_AON_BTC_POWERDN_STATE(n)                        (((n) & 0x7) << 11)
#define PSC_AON_BTC_POWERDN_STATE_MASK                      (0x7 << 11)
#define PSC_AON_BTC_POWERDN_STATE_SHIFT                     (11)
#define PSC_AON_BTC_POWERUP_STATE(n)                        (((n) & 0x7) << 14)
#define PSC_AON_BTC_POWERUP_STATE_MASK                      (0x7 << 14)
#define PSC_AON_BTC_POWERUP_STATE_SHIFT                     (14)
#define PSC_AON_HP_MAIN_STATE(n)                            (((n) & 0x3) << 17)
#define PSC_AON_HP_MAIN_STATE_MASK                          (0x3 << 17)
#define PSC_AON_HP_MAIN_STATE_SHIFT                         (17)
#define PSC_AON_HP_POWERDN_STATE(n)                         (((n) & 0x7) << 19)
#define PSC_AON_HP_POWERDN_STATE_MASK                       (0x7 << 19)
#define PSC_AON_HP_POWERDN_STATE_SHIFT                      (19)
#define PSC_AON_HP_POWERUP_STATE(n)                         (((n) & 0xF) << 22)
#define PSC_AON_HP_POWERUP_STATE_MASK                       (0xF << 22)
#define PSC_AON_HP_POWERUP_STATE_SHIFT                      (22)
#define PSC_AON_CODEC_MAIN_STATE(n)                         (((n) & 0x3) << 26)
#define PSC_AON_CODEC_MAIN_STATE_MASK                       (0x3 << 26)
#define PSC_AON_CODEC_MAIN_STATE_SHIFT                      (26)
#define PSC_AON_CODEC_POWERDN_STATE(n)                      (((n) & 0x7) << 28)
#define PSC_AON_CODEC_POWERDN_STATE_MASK                    (0x7 << 28)
#define PSC_AON_CODEC_POWERDN_STATE_SHIFT                   (28)
#endif

// reg_20
#define PSC_AON_BTC_PG_AUTO_EN                              (1 << 0)
#define PSC_AON_BTC_PG_HW_EN                                (1 << 1)
#define PSC_AON_BTC_BYPASS_PWR_MEM                          (1 << 2)

// reg_24
#define PSC_AON_BTC_PSW_ACK_VALID                           (1 << 0)
#define PSC_AON_BTC_RESERVED(n)                             (((n) & 0x7F) << 1)
#define PSC_AON_BTC_RESERVED_MASK                           (0x7F << 1)
#define PSC_AON_BTC_RESERVED_SHIFT                          (1)
#define PSC_AON_BTC_MAIN_STATE(n)                           (((n) & 0x3) << 8)
#define PSC_AON_BTC_MAIN_STATE_MASK                         (0x3 << 8)
#define PSC_AON_BTC_MAIN_STATE_SHIFT                        (8)
#define PSC_AON_BTC_POWERDN_STATE(n)                        (((n) & 0x7) << 10)
#define PSC_AON_BTC_POWERDN_STATE_MASK                      (0x7 << 10)
#define PSC_AON_BTC_POWERDN_STATE_SHIFT                     (10)
#define PSC_AON_BTC_POWERUP_STATE(n)                        (((n) & 0x7) << 13)
#define PSC_AON_BTC_POWERUP_STATE_MASK                      (0x7 << 13)
#define PSC_AON_BTC_POWERUP_STATE_SHIFT                     (13)

#define PSC_AON_BTC_SLEEP_NO_WFI                            (1 << 2)

// reg_28
#define PSC_AON_BTC_POWERDN_START                           (1 << 0)

// reg_2c
#define PSC_AON_BTC_POWERUP_START                           (1 << 0)

// reg_30
#define PSC_AON_BTC_CLK_STOP_REG                            (1 << 0)
#define PSC_AON_BTC_ISO_EN_REG                              (1 << 1)
#define PSC_AON_BTC_RESETN_ASSERT_REG                       (1 << 2)
#define PSC_AON_BTC_PSW_EN_REG                              (1 << 3)
#define PSC_AON_BTC_CLK_STOP_DR                             (1 << 4)
#define PSC_AON_BTC_ISO_EN_DR                               (1 << 5)
#define PSC_AON_BTC_RESETN_ASSERT_DR                        (1 << 6)
#define PSC_AON_BTC_PSW_EN_DR                               (1 << 7)
#define PSC_AON_BTC_MEM_PSW_EN_REG                          (1 << 8)
#define PSC_AON_BTC_MEM_PSW_EN_DR                           (1 << 9)

// reg_34
#define PSC_AON_HP_PG_AUTO_EN                               (1 << 0)
#define PSC_AON_HP_PG_HW_EN                                 (1 << 1)
#define PSC_AON_HP_BYPASS_PWR_MEM                           (1 << 2)
#define PSC_AON_HP_BUS_SLP_EN                               (1 << 3)
#define PSC_AON_HP_BISR_EN                                  (1 << 4)
#define PSC_AON_HP_BISR_DONE_DR                             (1 << 5)

// reg_38
#define PSC_AON_HP_PSW_ACK_VALID                            (1 << 0)
#define PSC_AON_HP_RESERVED(n)                              (((n) & 0x7F) << 1)
#define PSC_AON_HP_RESERVED_MASK                            (0x7F << 1)
#define PSC_AON_HP_RESERVED_SHIFT                           (1)
#define PSC_AON_HP_MAIN_STATE(n)                            (((n) & 0x3) << 8)
#define PSC_AON_HP_MAIN_STATE_MASK                          (0x3 << 8)
#define PSC_AON_HP_MAIN_STATE_SHIFT                         (8)
#define PSC_AON_HP_POWERDN_STATE(n)                         (((n) & 0x7) << 10)
#define PSC_AON_HP_POWERDN_STATE_MASK                       (0x7 << 10)
#define PSC_AON_HP_POWERDN_STATE_SHIFT                      (10)
#define PSC_AON_HP_POWERUP_STATE(n)                         (((n) & 0xF) << 13)
#define PSC_AON_HP_POWERUP_STATE_MASK                       (0xF << 13)
#define PSC_AON_HP_POWERUP_STATE_SHIFT                      (13)

// reg_40
#define PSC_AON_HP_CLK_STOP_REG                             (1 << 0)
#define PSC_AON_HP_ISO_EN_REG                               (1 << 1)
#define PSC_AON_HP_RESETN_ASSERT_REG                        (1 << 2)
#define PSC_AON_HP_PSW_EN_REG                               (1 << 3)
#define PSC_AON_HP_CLK_STOP_DR                              (1 << 4)
#define PSC_AON_HP_ISO_EN_DR                                (1 << 5)
#define PSC_AON_HP_RESETN_ASSERT_DR                         (1 << 6)
#define PSC_AON_HP_PSW_EN_DR                                (1 << 7)
#define PSC_AON_HP_MEM_PSW_EN_REG                           (1 << 8)
#define PSC_AON_HP_MEM_PSW_EN_DR                            (1 << 9)
#define PSC_AON_HP_BUS_SLP_REQ_REG                          (1 << 10)
#define PSC_AON_HP_BUS_SLP_REQ_DR                           (1 << 11)
#define PSC_AON_HP_BISR_EN_REG                              (1 << 12)
#define PSC_AON_HP_BISR_EN_DR                               (1 << 13)
#define PSC_AON_HP_BISR_RSTN_REG                            (1 << 14)
#define PSC_AON_HP_BISR_RSTN_DR                             (1 << 15)
#define PSC_AON_HP_BUS_SLP_ACK_SYNC                         (1 << 16)

// reg_44
#define PSC_AON_HP_POWERDN_START                            (1 << 0)

// reg_48
#define PSC_AON_HP_POWERUP_START                            (1 << 0)
#define PSC_AON_HP_BISR_SELECT_BUF_CLR                      (1 << 1)

// reg_5c
#define PSC_AON_CODEC_PG_AUTO_EN                            (1 << 0)
#define PSC_AON_CODEC_BYPASS_PWR_MEM                        (1 << 1)

// reg_60
#define PSC_AON_CODEC_PSW_ACK_VALID                         (1 << 0)
#define PSC_AON_CODEC_RESERVED(n)                           (((n) & 0x7F) << 1)
#define PSC_AON_CODEC_RESERVED_MASK                         (0x7F << 1)
#define PSC_AON_CODEC_RESERVED_SHIFT                        (1)
#define PSC_AON_CODEC_MAIN_STATE(n)                         (((n) & 0x3) << 8)
#define PSC_AON_CODEC_MAIN_STATE_MASK                       (0x3 << 8)
#define PSC_AON_CODEC_MAIN_STATE_SHIFT                      (8)
#define PSC_AON_CODEC_POWERDN_STATE(n)                      (((n) & 0x7) << 10)
#define PSC_AON_CODEC_POWERDN_STATE_MASK                    (0x7 << 10)
#define PSC_AON_CODEC_POWERDN_STATE_SHIFT                   (10)
#define PSC_AON_CODEC_POWERUP_STATE(n)                      (((n) & 0x7) << 13)
#define PSC_AON_CODEC_POWERUP_STATE_MASK                    (0x7 << 13)
#define PSC_AON_CODEC_POWERUP_STATE_SHIFT                   (13)

// reg_64
#define PSC_AON_CODEC_POWERDN_START                         (1 << 0)

// reg_68
#define PSC_AON_CODEC_POWERUP_START                         (1 << 0)

// reg_6c
#define PSC_AON_CODEC_CLK_STOP_REG                          (1 << 0)
#define PSC_AON_CODEC_ISO_EN_REG                            (1 << 1)
#define PSC_AON_CODEC_RESETN_ASSERT_REG                     (1 << 2)
#define PSC_AON_CODEC_PSW_EN_REG                            (1 << 3)
#define PSC_AON_CODEC_CLK_STOP_DR                           (1 << 4)
#define PSC_AON_CODEC_ISO_EN_DR                             (1 << 5)
#define PSC_AON_CODEC_RESETN_ASSERT_DR                      (1 << 6)
#define PSC_AON_CODEC_PSW_EN_DR                             (1 << 7)
#define PSC_AON_CODEC_MEM_PSW_EN_REG                        (1 << 8)
#define PSC_AON_CODEC_MEM_PSW_EN_DR                         (1 << 9)

// reg_70
#define PSC_AON_CVA_PG_AUTO_EN                              (1 << 0)
#define PSC_AON_CVA_BYPASS_PWR_MEM                          (1 << 1)

// reg_74
#define PSC_AON_CVA_PSW_ACK_VALID                           (1 << 0)
#define PSC_AON_CVA_RESERVED(n)                             (((n) & 0x7F) << 1)
#define PSC_AON_CVA_RESERVED_MASK                           (0x7F << 1)
#define PSC_AON_CVA_RESERVED_SHIFT                          (1)
#define PSC_AON_CVA_MAIN_STATE(n)                           (((n) & 0x3) << 8)
#define PSC_AON_CVA_MAIN_STATE_MASK                         (0x3 << 8)
#define PSC_AON_CVA_MAIN_STATE_SHIFT                        (8)
#define PSC_AON_CVA_POWERDN_STATE(n)                        (((n) & 0x7) << 10)
#define PSC_AON_CVA_POWERDN_STATE_MASK                      (0x7 << 10)
#define PSC_AON_CVA_POWERDN_STATE_SHIFT                     (10)
#define PSC_AON_CVA_POWERUP_STATE(n)                        (((n) & 0x7) << 13)
#define PSC_AON_CVA_POWERUP_STATE_MASK                      (0x7 << 13)
#define PSC_AON_CVA_POWERUP_STATE_SHIFT                     (13)

// reg_78
#define PSC_AON_CVA_POWERDN_START                           (1 << 0)

// reg_7c
#define PSC_AON_CVA_POWERUP_START                           (1 << 0)

// reg_80
#define PSC_AON_CVA_CLK_STOP_REG                            (1 << 0)
#define PSC_AON_CVA_ISO_EN_REG                              (1 << 1)
#define PSC_AON_CVA_RESETN_ASSERT_REG                       (1 << 2)
#define PSC_AON_CVA_PSW_EN_REG                              (1 << 3)
#define PSC_AON_CVA_CLK_STOP_DR                             (1 << 4)
#define PSC_AON_CVA_ISO_EN_DR                               (1 << 5)
#define PSC_AON_CVA_RESETN_ASSERT_DR                        (1 << 6)
#define PSC_AON_CVA_PSW_EN_DR                               (1 << 7)
#define PSC_AON_CVA_MEM_PSW_EN_REG                          (1 << 8)
#define PSC_AON_CVA_MEM_PSW_EN_DR                           (1 << 9)

// reg_84
#define PSC_AON_HIFI_PG_AUTO_EN                             (1 << 0)
#define PSC_AON_HIFI_PG_HW_EN                               (1 << 1)
#define PSC_AON_HIFI_BYPASS_PWR_MEM                         (1 << 2)
#define PSC_AON_HIFI_BUS_SLP_EN                             (1 << 3)
#define PSC_AON_HIFI_BISR_EN                                (1 << 4)
#define PSC_AON_HIFI_BISR_DONE_DR                           (1 << 5)

// reg_88
#define PSC_AON_HIFI_PSW_ACK_VALID                          (1 << 0)
#define PSC_AON_HIFI_RESERVED(n)                            (((n) & 0x7F) << 1)
#define PSC_AON_HIFI_RESERVED_MASK                          (0x7F << 1)
#define PSC_AON_HIFI_RESERVED_SHIFT                         (1)
#define PSC_AON_HIFI_MAIN_STATE(n)                          (((n) & 0x3) << 8)
#define PSC_AON_HIFI_MAIN_STATE_MASK                        (0x3 << 8)
#define PSC_AON_HIFI_MAIN_STATE_SHIFT                       (8)
#define PSC_AON_HIFI_POWERDN_STATE(n)                       (((n) & 0x7) << 10)
#define PSC_AON_HIFI_POWERDN_STATE_MASK                     (0x7 << 10)
#define PSC_AON_HIFI_POWERDN_STATE_SHIFT                    (10)
#define PSC_AON_HIFI_POWERUP_STATE(n)                       (((n) & 0xF) << 13)
#define PSC_AON_HIFI_POWERUP_STATE_MASK                     (0xF << 13)
#define PSC_AON_HIFI_POWERUP_STATE_SHIFT                    (13)

// reg_8c
#define PSC_AON_HIFI_CLK_STOP_REG                           (1 << 0)
#define PSC_AON_HIFI_ISO_EN_REG                             (1 << 1)
#define PSC_AON_HIFI_RESETN_ASSERT_REG                      (1 << 2)
#define PSC_AON_HIFI_PSW_EN_REG                             (1 << 3)
#define PSC_AON_HIFI_CLK_STOP_DR                            (1 << 4)
#define PSC_AON_HIFI_ISO_EN_DR                              (1 << 5)
#define PSC_AON_HIFI_RESETN_ASSERT_DR                       (1 << 6)
#define PSC_AON_HIFI_PSW_EN_DR                              (1 << 7)
#define PSC_AON_HIFI_MEM_PSW_EN_REG                         (1 << 8)
#define PSC_AON_HIFI_MEM_PSW_EN_DR                          (1 << 9)
#define PSC_AON_HIFI_BUS_SLP_REQ_REG                        (1 << 10)
#define PSC_AON_HIFI_BUS_SLP_REQ_DR                         (1 << 11)
#define PSC_AON_HIFI_BISR_EN_REG                            (1 << 12)
#define PSC_AON_HIFI_BISR_EN_DR                             (1 << 13)
#define PSC_AON_HIFI_BISR_RSTN_REG                          (1 << 14)
#define PSC_AON_HIFI_BISR_RSTN_DR                           (1 << 15)
#define PSC_AON_HIFI_BUS_SLP_ACK_SYNC                       (1 << 16)

// reg_90
#define PSC_AON_HIFI_POWERDN_START                          (1 << 0)

// reg_94
#define PSC_AON_HIFI_POWERUP_START                          (1 << 0)
#define PSC_AON_HIFI_BISR_SELECT_BUF_CLR                    (1 << 1)

// reg_e8
#define PSC_AON_BLK_PG_AUTO_EN                              (1 << 0)
#define PSC_AON_BLK_POWERDN_HW_EN                           (1 << 1)
#define PSC_AON_BLK_POWERUP_HW_EN                           (1 << 2)
#define PSC_AON_BLK_BISR_EN                                 (1 << 3)
#define PSC_AON_BLK_BISR_DONE_DR                            (1 << 4)
#define PSC_AON_BLK_BISR_ONLY                               (1 << 5)

// reg_ec
#define PSC_AON_BLK_PSW_ACK_VALID                           (1 << 0)
#define PSC_AON_BLK_RESERVED(n)                             (((n) & 0x7F) << 1)
#define PSC_AON_BLK_RESERVED_MASK                           (0x7F << 1)
#define PSC_AON_BLK_RESERVED_SHIFT                          (1)
#define PSC_AON_BLK_MAIN_STATE(n)                           (((n) & 0x3) << 8)
#define PSC_AON_BLK_MAIN_STATE_MASK                         (0x3 << 8)
#define PSC_AON_BLK_MAIN_STATE_SHIFT                        (8)
#define PSC_AON_BLK_POWERDN_STATE(n)                        (((n) & 0x7) << 10)
#define PSC_AON_BLK_POWERDN_STATE_MASK                      (0x7 << 10)
#define PSC_AON_BLK_POWERDN_STATE_SHIFT                     (10)
#define PSC_AON_BLK_POWERUP_STATE(n)                        (((n) & 0xF) << 13)
#define PSC_AON_BLK_POWERUP_STATE_MASK                      (0xF << 13)
#define PSC_AON_BLK_POWERUP_STATE_SHIFT                     (13)

// reg_f0
#define PSC_AON_BLK_POWERDN_START                           (1 << 0)

// reg_f4
#define PSC_AON_BLK_POWERUP_START                           (1 << 0)
#define PSC_AON_BLK_BISR_SELECT_BUF_CLR                     (1 << 1)

// reg_f8
#define PSC_AON_BLK_CLK_STOP_REG                            (1 << 0)
#define PSC_AON_BLK_ISO_EN_REG                              (1 << 1)
#define PSC_AON_BLK_RESETN_ASSERT_REG                       (1 << 2)
#define PSC_AON_BLK_PSW_EN_REG                              (1 << 3)
#define PSC_AON_BLK_CLK_STOP_DR                             (1 << 4)
#define PSC_AON_BLK_ISO_EN_DR                               (1 << 5)
#define PSC_AON_BLK_RESETN_ASSERT_DR                        (1 << 6)
#define PSC_AON_BLK_PSW_EN_DR                               (1 << 7)
#define PSC_AON_BLK_BISR_EN_REG                             (1 << 8)
#define PSC_AON_BLK_BISR_EN_DR                              (1 << 9)
#define PSC_AON_BLK_BISR_RSTN_REG                           (1 << 10)
#define PSC_AON_BLK_BISR_RSTN_DR                            (1 << 11)

// reg_fc
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK1(n)            (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK1_MASK          (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK1_SHIFT         (0)

// reg_100
#define PSC_AON_SYS_WAKEUP_INTR_MASK(n)                     (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_SYS_WAKEUP_INTR_MASK_MASK                   (0xFFFFFFF << 0)
#define PSC_AON_SYS_WAKEUP_INTR_MASK_SHIFT                  (0)

// reg_108
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK_STATUS1(n)     (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK_STATUS1_MASK   (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK_STATUS1_SHIFT  (0)

// reg_10c
#define PSC_AON_SYS_WAKEUP_INTR_MASK_STATUS(n)              (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_SYS_WAKEUP_INTR_MASK_STATUS_MASK            (0xFFFFFFF << 0)
#define PSC_AON_SYS_WAKEUP_INTR_MASK_STATUS_SHIFT           (0)

// reg_114
#define PSC_AON_BTC_GPIO_INTR_MASK1(n)                      (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK1_MASK                    (0xFFFFFFFF << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK1_SHIFT                   (0)

// reg_118
#define PSC_AON_BTC_WAKEUP_INTR_MASK(n)                     (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_BTC_WAKEUP_INTR_MASK_MASK                   (0xFFFFFFF << 0)
#define PSC_AON_BTC_WAKEUP_INTR_MASK_SHIFT                  (0)

// reg_120
#define PSC_AON_BTC_GPIO_INTR_MASK_STATUS1(n)               (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK_STATUS1_MASK             (0xFFFFFFFF << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK_STATUS1_SHIFT            (0)

// reg_124
#define PSC_AON_BTC_WAKEUP_INTR_MASK_STATUS(n)              (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_BTC_WAKEUP_INTR_MASK_STATUS_MASK            (0xFFFFFFF << 0)
#define PSC_AON_BTC_WAKEUP_INTR_MASK_STATUS_SHIFT           (0)

// reg_12c
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK1(n)            (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK1_MASK          (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK1_SHIFT         (0)

// reg_130
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK_STATUS1(n)     (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK_STATUS1_MASK   (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK_STATUS1_SHIFT  (0)

// reg_134
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK1(n)             (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK1_MASK           (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK1_SHIFT          (0)

// reg_138
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK_STATUS1(n)      (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK_STATUS1_MASK    (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK_STATUS1_SHIFT   (0)

// reg_13c
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK1(n)             (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK1_MASK           (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK1_SHIFT          (0)

// reg_140
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK_STATUS1(n)      (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK_STATUS1_MASK    (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK_STATUS1_SHIFT   (0)

// reg_144
#define PSC_AON_HP_DSP_GPIO_INTR_MASK1(n)                   (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK1_MASK                 (0xFFFFFFFF << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK1_SHIFT                (0)

// reg_148
#define PSC_AON_HP_DSP_GPIO_INTR_MASK_STATUS1(n)            (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK_STATUS1_MASK          (0xFFFFFFFF << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK_STATUS1_SHIFT         (0)

// reg_14c
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK2(n)            (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK2_MASK          (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK2_SHIFT         (0)

// reg_150
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK_STATUS2(n)     (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK_STATUS2_MASK   (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE0_GPIO_INTR_MASK_STATUS2_SHIFT  (0)

// reg_154
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK2(n)            (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK2_MASK          (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK2_SHIFT         (0)

// reg_158
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK_STATUS2(n)     (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK_STATUS2_MASK   (0xFFFFFFFF << 0)
#define PSC_AON_SYS_M55_CORE1_GPIO_INTR_MASK_STATUS2_SHIFT  (0)

// reg_15c
#define PSC_AON_GPIO_INTR_RAW_STATUS1(n)                    (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_GPIO_INTR_RAW_STATUS1_MASK                  (0xFFFFFFFF << 0)
#define PSC_AON_GPIO_INTR_RAW_STATUS1_SHIFT                 (0)

// reg_160
#define PSC_AON_WAKEUP_INTR_RAW_STATUS(n)                   (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_WAKEUP_INTR_RAW_STATUS_MASK                 (0xFFFFFFF << 0)
#define PSC_AON_WAKEUP_INTR_RAW_STATUS_SHIFT                (0)

// reg_164
#define PSC_AON_JTAG_SEL_CFG(n)                             (((n) & 0x3) << 0)
#define PSC_AON_JTAG_SEL_CFG_MASK                           (0x3 << 0)
#define PSC_AON_JTAG_SEL_CFG_SHIFT                          (0)

// reg_168
#define PSC_AON_SHAREMEM_A_0_CE_PSW_EN_REG                  (1 << 0)
#define PSC_AON_SHAREMEM_A_1_CE_PSW_EN_REG                  (1 << 1)
#define PSC_AON_SHAREMEM_B_0_CE_PSW_EN_REG                  (1 << 2)
#define PSC_AON_SHAREMEM_B_1_CE_PSW_EN_REG                  (1 << 3)
#define PSC_AON_SHAREMEM_B_2_CE_PSW_EN_REG                  (1 << 4)
#define PSC_AON_SHAREMEM_B_3_CE_PSW_EN_REG                  (1 << 5)
#define PSC_AON_SHAREMEM_B_4_CE_PSW_EN_REG                  (1 << 6)
#define PSC_AON_SHAREMEM_C_CE_PSW_EN_REG                    (1 << 7)
#define PSC_AON_SHAREMEM_A_0_CE_PSW_EN_DR                   (1 << 8)
#define PSC_AON_SHAREMEM_A_1_CE_PSW_EN_DR                   (1 << 9)
#define PSC_AON_SHAREMEM_B_0_CE_PSW_EN_DR                   (1 << 10)
#define PSC_AON_SHAREMEM_B_1_CE_PSW_EN_DR                   (1 << 11)
#define PSC_AON_SHAREMEM_B_2_CE_PSW_EN_DR                   (1 << 12)
#define PSC_AON_SHAREMEM_B_3_CE_PSW_EN_DR                   (1 << 13)
#define PSC_AON_SHAREMEM_B_4_CE_PSW_EN_DR                   (1 << 14)
#define PSC_AON_SHAREMEM_C_CE_PSW_EN_DR                     (1 << 15)

// reg_174
#define PSC_AON_SHAREMEM_A_0_CE_PDEN                        (1 << 0)
#define PSC_AON_SHAREMEM_A_1_CE_PDEN                        (1 << 1)
#define PSC_AON_SHAREMEM_B_0_CE_PDEN                        (1 << 2)
#define PSC_AON_SHAREMEM_B_1_CE_PDEN                        (1 << 3)
#define PSC_AON_SHAREMEM_B_2_CE_PDEN                        (1 << 4)
#define PSC_AON_SHAREMEM_B_3_CE_PDEN                        (1 << 5)
#define PSC_AON_SHAREMEM_B_4_CE_PDEN                        (1 << 6)
#define PSC_AON_SHAREMEM_C_CE_PDEN                          (1 << 7)
#define PSC_AON_BTC_RETMEM_PDEN                             (1 << 8)
#define PSC_AON_HP_RETMEM_PDEN                              (1 << 9)
#define PSC_AON_SYS_RETMEM_PDEN                             (1 << 10)
#define PSC_AON_EFUSE_SELECT_BUF_EN                         (1 << 11)
#define PSC_AON_SYS_DEEPSLEEP_MODE                          (1 << 12)
#define PSC_AON_HP_DEEPSLEEP_MODE                           (1 << 13)
#define PSC_AON_BTC_DEEPSLEEP_MODE                          (1 << 14)
#define PSC_AON_SYS_BISR_BUSY                               (1 << 15)
#define PSC_AON_HP_BISR_BUSY                                (1 << 16)
#define PSC_AON_BLK_BISR_BUSY                               (1 << 17)
#define PSC_AON_HIFI_BISR_BUSY                              (1 << 18)
#define PSC_AON_SYS_BISR_DONE                               (1 << 19)
#define PSC_AON_HP_BISR_DONE                                (1 << 20)
#define PSC_AON_BLK_BISR_DONE                               (1 << 21)
#define PSC_AON_HIFI_BISR_DONE                              (1 << 22)

// reg_178
#define PSC_AON_CODEC_IN_ISO_EN_REG                         (1 << 0)
#define PSC_AON_RF_IN_ISO_EN_REG                            (1 << 1)
#define PSC_AON_USBPHY_IN_ISO_EN_REG                        (1 << 2)
#define PSC_AON_SPIFLASH0_IN_ISO_EN_REG                     (1 << 3)
#define PSC_AON_SPIFLASH1_IN_ISO_EN_REG                     (1 << 4)
#define PSC_AON_PSRAM_IN_ISO_EN_REG                         (1 << 5)
#define PSC_AON_GPIO0_IN_ISO_EN_REG                         (1 << 6)
#define PSC_AON_GPIO1_IN_ISO_EN_REG                         (1 << 7)
#define PSC_AON_GPIO2_IN_ISO_EN_REG                         (1 << 8)
#define PSC_AON_GPIO3_IN_ISO_EN_REG                         (1 << 9)
#define PSC_AON_GPIO4_IN_ISO_EN_REG                         (1 << 10)
#define PSC_AON_GPIO5_IN_ISO_EN_REG                         (1 << 11)
#define PSC_AON_GPIO6_IN_ISO_EN_REG                         (1 << 12)
#define PSC_AON_GPIO7_IN_ISO_EN_REG                         (1 << 13)

// reg_17c
#define PSC_AON_USB_INTF_PSW_EN_REG                         (1 << 0)
#define PSC_AON_USB_INTF_ISO_EN_REG                         (1 << 1)

// reg_180
#define PSC_AON_SYS_PWRON_PRE_SEL                           (1 << 0)
#define PSC_AON_SYS_PWRDN_PRE_SEL                           (1 << 1)
#define PSC_AON_SYS_POWERDN_TIMER6(n)                       (((n) & 0xFF) << 2)
#define PSC_AON_SYS_POWERDN_TIMER6_MASK                     (0xFF << 2)
#define PSC_AON_SYS_POWERDN_TIMER6_SHIFT                    (2)
#define PSC_AON_SYS_POWERUP_TIMER6(n)                       (((n) & 0x3F) << 10)
#define PSC_AON_SYS_POWERUP_TIMER6_MASK                     (0x3F << 10)
#define PSC_AON_SYS_POWERUP_TIMER6_SHIFT                    (10)
#define PSC_AON_SYS_PWRON_BYPASS                            (1 << 16)
#define PSC_AON_SYS_PWRDN_BYPASS                            (1 << 17)
#define PSC_AON_SYS_POWERDN_TIMER5_PLUS(n)                  (((n) & 0x3) << 18)
#define PSC_AON_SYS_POWERDN_TIMER5_PLUS_MASK                (0x3 << 18)
#define PSC_AON_SYS_POWERDN_TIMER5_PLUS_SHIFT               (18)
#define PSC_AON_SYS_POWERUP_TIMER2_PLUS(n)                  (((n) & 0x3) << 20)
#define PSC_AON_SYS_POWERUP_TIMER2_PLUS_MASK                (0x3 << 20)
#define PSC_AON_SYS_POWERUP_TIMER2_PLUS_SHIFT               (20)
#define PSC_AON_HIFI_PWRDN_PRE_SEL                          (1 << 22)
#define PSC_AON_HP_PWRDN_BYPASS                             (1 << 23)

// reg_194
#define PSC_AON_DSP_WAKEUP_INTR_MASK_STATUS(n)              (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_DSP_WAKEUP_INTR_MASK_STATUS_MASK            (0xFFFFFFF << 0)
#define PSC_AON_DSP_WAKEUP_INTR_MASK_STATUS_SHIFT           (0)

// reg_198
#define PSC_AON_DSP_WAKEUP_INTR_MASK(n)                     (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_DSP_WAKEUP_INTR_MASK_MASK                   (0xFFFFFFF << 0)
#define PSC_AON_DSP_WAKEUP_INTR_MASK_SHIFT                  (0)

// reg_19c
#define PSC_AON_HP_WAKEUP_INTR_MASK(n)                      (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_HP_WAKEUP_INTR_MASK_MASK                    (0xFFFFFFF << 0)
#define PSC_AON_HP_WAKEUP_INTR_MASK_SHIFT                   (0)

// reg_1a0
#define PSC_AON_HP_WAKEUP_INTR_MASK_STATUS(n)               (((n) & 0xFFFFFFF) << 0)
#define PSC_AON_HP_WAKEUP_INTR_MASK_STATUS_MASK             (0xFFFFFFF << 0)
#define PSC_AON_HP_WAKEUP_INTR_MASK_STATUS_SHIFT            (0)

// reg_1ac
#define PSC_AON_BTC_GPIO_INTR_MASK2(n)                      (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK2_MASK                    (0xFFFFFFFF << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK2_SHIFT                   (0)

// reg_1b0
#define PSC_AON_BTC_GPIO_INTR_MASK_STATUS2(n)               (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK_STATUS2_MASK             (0xFFFFFFFF << 0)
#define PSC_AON_BTC_GPIO_INTR_MASK_STATUS2_SHIFT            (0)

// reg_1b4
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK2(n)             (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK2_MASK           (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK2_SHIFT          (0)

// reg_1b8
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK_STATUS2(n)      (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK_STATUS2_MASK    (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE2_GPIO_INTR_MASK_STATUS2_SHIFT   (0)

// reg_1bc
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK2(n)             (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK2_MASK           (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK2_SHIFT          (0)

// reg_1c0
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK_STATUS2(n)      (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK_STATUS2_MASK    (0xFFFFFFFF << 0)
#define PSC_AON_HP_M55_CORE3_GPIO_INTR_MASK_STATUS2_SHIFT   (0)

// reg_1c4
#define PSC_AON_GPIO_INTR_RAW_STATUS2(n)                    (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_GPIO_INTR_RAW_STATUS2_MASK                  (0xFFFFFFFF << 0)
#define PSC_AON_GPIO_INTR_RAW_STATUS2_SHIFT                 (0)

// reg_1c8
#define PSC_AON_HP_DSP_GPIO_INTR_MASK2(n)                   (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK2_MASK                 (0xFFFFFFFF << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK2_SHIFT                (0)

// reg_1cc
#define PSC_AON_HP_DSP_GPIO_INTR_MASK_STATUS2(n)            (((n) & 0xFFFFFFFF) << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK_STATUS2_MASK          (0xFFFFFFFF << 0)
#define PSC_AON_HP_DSP_GPIO_INTR_MASK_STATUS2_SHIFT         (0)

#endif
