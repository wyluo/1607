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

#ifndef __REG_DDR_ANA_H__
#define __REG_DDR_ANA_H__

#include "plat_types.h"

struct DDR_ANA_T {
    __IO uint32_t REG_00;
    __IO uint32_t REG_04;
    __IO uint32_t REG_08;
    __IO uint32_t REG_0C;
    __IO uint32_t REG_10;
    __IO uint32_t REG_14;
    __IO uint32_t REG_18;
    __IO uint32_t REG_1C;
    __IO uint32_t REG_20;
    __IO uint32_t REG_24;
    __IO uint32_t REG_28;
    __IO uint32_t REG_2C;
    __IO uint32_t REG_30;
    __IO uint32_t REG_34;
    __IO uint32_t REG_38;
    __IO uint32_t REG_3C;
    __IO uint32_t REG_40;
    __IO uint32_t REG_44;
    __IO uint32_t REG_48;
    __IO uint32_t REG_4C;
    __IO uint32_t REG_50;
    __IO uint32_t REG_54;
    __IO uint32_t REG_58;
    __IO uint32_t REG_5C;
    __IO uint32_t REG_60;
    __IO uint32_t REG_64;
    __IO uint32_t REG_68;
    __IO uint32_t REG_6C;
    __IO uint32_t REG_70;
    __IO uint32_t REG_74;
    __IO uint32_t REG_78;
    __IO uint32_t REG_7C;
    __IO uint32_t REG_80;
    __IO uint32_t REG_84;
    __IO uint32_t REG_88;
    __IO uint32_t REG_8C;
    __IO uint32_t REG_90;
    __IO uint32_t REG_94;
    __IO uint32_t REG_98;
    __IO uint32_t REG_9C;
    __IO uint32_t REG_A0;
    __IO uint32_t REG_A4;
    __IO uint32_t REG_A8;
};

// reg_00
#define DDR_ANA_STS_DDR_ALL_ONE                             (1 << 0)
#define DDR_ANA_STS_DDR_ALL_ZERO                            (1 << 1)
#define DDR_ANA_STS_DDR_DLL_DLY_IN(n)                       (((n) & 0x3F) << 2)
#define DDR_ANA_STS_DDR_DLL_DLY_IN_MASK                     (0x3F << 2)
#define DDR_ANA_STS_DDR_DLL_DLY_IN_SHIFT                    (2)
#define DDR_ANA_STS_DDR_DLL_LOCK                            (1 << 8)

// reg_04
#define DDR_ANA_STS_DDR_CALI_CTRLN(n)                       (((n) & 0xF) << 0)
#define DDR_ANA_STS_DDR_CALI_CTRLN_MASK                     (0xF << 0)
#define DDR_ANA_STS_DDR_CALI_CTRLN_SHIFT                    (0)
#define DDR_ANA_STS_DDR_CALI_CTRLP(n)                       (((n) & 0xF) << 4)
#define DDR_ANA_STS_DDR_CALI_CTRLP_MASK                     (0xF << 4)
#define DDR_ANA_STS_DDR_CALI_CTRLP_SHIFT                    (4)
#define DDR_ANA_STS_DDR_CALI_DONE                           (1 << 8)
#define DDR_ANA_STS_DDR_CALI_ALL_ONE_N                      (1 << 9)
#define DDR_ANA_STS_DDR_CALI_ALL_ONE_P                      (1 << 10)

// reg_08
#define DDR_ANA_REG_DDR_DLL_RANGE(n)                        (((n) & 0x3) << 0)
#define DDR_ANA_REG_DDR_DLL_RANGE_MASK                      (0x3 << 0)
#define DDR_ANA_REG_DDR_DLL_RANGE_SHIFT                     (0)
#define DDR_ANA_REG_DDR_DLL_REG1(n)                         (((n) & 0xFF) << 2)
#define DDR_ANA_REG_DDR_DLL_REG1_MASK                       (0xFF << 2)
#define DDR_ANA_REG_DDR_DLL_REG1_SHIFT                      (2)
#define DDR_ANA_REG_DDR_DLL_REG2(n)                         (((n) & 0xFF) << 10)
#define DDR_ANA_REG_DDR_DLL_REG2_MASK                       (0xFF << 10)
#define DDR_ANA_REG_DDR_DLL_REG2_SHIFT                      (10)

// reg_0c
#define DDR_ANA_REG_DDR_CALI_REG1(n)                        (((n) & 0xFF) << 0)
#define DDR_ANA_REG_DDR_CALI_REG1_MASK                      (0xFF << 0)
#define DDR_ANA_REG_DDR_CALI_REG1_SHIFT                     (0)
#define DDR_ANA_REG_DDR_CALI_REG2(n)                        (((n) & 0xFF) << 8)
#define DDR_ANA_REG_DDR_CALI_REG2_MASK                      (0xFF << 8)
#define DDR_ANA_REG_DDR_CALI_REG2_SHIFT                     (8)
#define DDR_ANA_REG_DDR_CALI_REG3(n)                        (((n) & 0xFF) << 16)
#define DDR_ANA_REG_DDR_CALI_REG3_MASK                      (0xFF << 16)
#define DDR_ANA_REG_DDR_CALI_REG3_SHIFT                     (16)
#define DDR_ANA_REG_DDR_CALI_VREF_RES(n)                    (((n) & 0x7F) << 24)
#define DDR_ANA_REG_DDR_CALI_VREF_RES_MASK                  (0x7F << 24)
#define DDR_ANA_REG_DDR_CALI_VREF_RES_SHIFT                 (24)
#define DDR_ANA_REG_DDR_CALI_VREF_MODE                      (1 << 31)

// reg_10
#define DDR_ANA_REG_DDR_CALI_VREF_IBIAS(n)                  (((n) & 0x3) << 0)
#define DDR_ANA_REG_DDR_CALI_VREF_IBIAS_MASK                (0x3 << 0)
#define DDR_ANA_REG_DDR_CALI_VREF_IBIAS_SHIFT               (0)
#define DDR_ANA_REG_DDR_COM_EN_ACBUF_MAIN(n)                (((n) & 0xF) << 2)
#define DDR_ANA_REG_DDR_COM_EN_ACBUF_MAIN_MASK              (0xF << 2)
#define DDR_ANA_REG_DDR_COM_EN_ACBUF_MAIN_SHIFT             (2)
#define DDR_ANA_REG_DDR_COM_EN_DRV1_MAIN(n)                 (((n) & 0xF) << 6)
#define DDR_ANA_REG_DDR_COM_EN_DRV1_MAIN_MASK               (0xF << 6)
#define DDR_ANA_REG_DDR_COM_EN_DRV1_MAIN_SHIFT              (6)
#define DDR_ANA_REG_DDR_COM_EN_DRV2_MAIN(n)                 (((n) & 0xF) << 10)
#define DDR_ANA_REG_DDR_COM_EN_DRV2_MAIN_MASK               (0xF << 10)
#define DDR_ANA_REG_DDR_COM_EN_DRV2_MAIN_SHIFT              (10)
#define DDR_ANA_REG_DDR_COM_LOBUF_SWRC_MAIN(n)              (((n) & 0x3) << 14)
#define DDR_ANA_REG_DDR_COM_LOBUF_SWRC_MAIN_MASK            (0x3 << 14)
#define DDR_ANA_REG_DDR_COM_LOBUF_SWRC_MAIN_SHIFT           (14)

// reg_14
#define DDR_ANA_REG_DDR_DVDD_LDO_PU                         (1 << 0)
#define DDR_ANA_REG_DDR_CALI_CK_RDY                         (1 << 1)
#define DDR_ANA_REG_DDR_CALI_EN                             (1 << 2)
#define DDR_ANA_REG_DDR_DLL_CK_RDY                          (1 << 3)
#define DDR_ANA_REG_DDR_DLL_RESETB                          (1 << 4)
#define DDR_ANA_REG_DDR_CALI_VREF_LDO_PU                    (1 << 5)
#define DDR_ANA_REG_DDR_COM_PU_CKBUF_MAIN                   (1 << 6)
#define DDR_ANA_REG_DDR_CH_CK_RDY                           (1 << 7)
#define DDR_ANA_REG_DDR_CA_PU_CKBUF                         (1 << 8)
#define DDR_ANA_REG_DDR_DQL_PU_CKBUF                        (1 << 9)
#define DDR_ANA_REG_DDR_DQU_PU_CKBUF                        (1 << 10)
#define DDR_ANA_REG_DDR_DQL_PU                              (1 << 11)
#define DDR_ANA_REG_DDR_DQU_PU                              (1 << 12)
#define DDR_ANA_REG_DDR_PAD_EN                              (1 << 13)
#define DDR_ANA_REG_DDR_PUOK                                (1 << 14)
#define DDR_ANA_REG_DDR_DVDD_LDO_PRECHARGE                  (1 << 15)
#define DDR_ANA_REG_DDR_CH_DVDD_LDO_PU                      (1 << 16)
#define DDR_ANA_REG_DDR_CA_LPDDR4_DVDD_LDO_PU               (1 << 17)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_DVDD_LDO_PU              (1 << 18)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_DVDD_LDO_PU              (1 << 19)
#define DDR_ANA_REG_DDR_VDDHL_LDO_PRECHARGE                 (1 << 20)
#define DDR_ANA_REG_DDR_VDDHL_LDO_PU                        (1 << 21)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_LDO_PU              (1 << 22)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_LDO_PU              (1 << 23)
#define DDR_ANA_REG_DDR_VDDHL_LPEN                          (1 << 24)

// reg_18
#define DDR_ANA_REG_DDR_CAP_TUNE(n)                         (((n) & 0x7) << 0)
#define DDR_ANA_REG_DDR_CAP_TUNE_MASK                       (0x7 << 0)
#define DDR_ANA_REG_DDR_CAP_TUNE_SHIFT                      (0)
#define DDR_ANA_REG_DDR_CATRAIN_EN                          (1 << 3)
#define DDR_ANA_REG_DDR_CTRLN(n)                            (((n) & 0xF) << 4)
#define DDR_ANA_REG_DDR_CTRLN_MASK                          (0xF << 4)
#define DDR_ANA_REG_DDR_CTRLN_SHIFT                         (4)
#define DDR_ANA_REG_DDR_CTRLP(n)                            (((n) & 0xF) << 8)
#define DDR_ANA_REG_DDR_CTRLP_MASK                          (0xF << 8)
#define DDR_ANA_REG_DDR_CTRLP_SHIFT                         (8)
#define DDR_ANA_REG_DDR_DCC_BYPASS                          (1 << 12)
#define DDR_ANA_REG_DDR_DCC_SEL(n)                          (((n) & 0xF) << 13)
#define DDR_ANA_REG_DDR_DCC_SEL_MASK                        (0xF << 13)
#define DDR_ANA_REG_DDR_DCC_SEL_SHIFT                       (13)
#define DDR_ANA_REG_DDR_RANGE(n)                            (((n) & 0x3) << 17)
#define DDR_ANA_REG_DDR_RANGE_MASK                          (0x3 << 17)
#define DDR_ANA_REG_DDR_RANGE_SHIFT                         (17)
#define DDR_ANA_REG_DDR_BL_SEL                              (1 << 19)

// reg_1c
#define DDR_ANA_REG_DDR_CA_DRV(n)                           (((n) & 0x7) << 0)
#define DDR_ANA_REG_DDR_CA_DRV_MASK                         (0x7 << 0)
#define DDR_ANA_REG_DDR_CA_DRV_SHIFT                        (0)
#define DDR_ANA_REG_DDR_CA_EN_ACBUF(n)                      (((n) & 0xF) << 3)
#define DDR_ANA_REG_DDR_CA_EN_ACBUF_MASK                    (0xF << 3)
#define DDR_ANA_REG_DDR_CA_EN_ACBUF_SHIFT                   (3)
#define DDR_ANA_REG_DDR_CA_EN_DRV1(n)                       (((n) & 0xF) << 7)
#define DDR_ANA_REG_DDR_CA_EN_DRV1_MASK                     (0xF << 7)
#define DDR_ANA_REG_DDR_CA_EN_DRV1_SHIFT                    (7)
#define DDR_ANA_REG_DDR_CA_EN_DRV2(n)                       (((n) & 0xF) << 11)
#define DDR_ANA_REG_DDR_CA_EN_DRV2_MASK                     (0xF << 11)
#define DDR_ANA_REG_DDR_CA_EN_DRV2_SHIFT                    (11)
#define DDR_ANA_REG_DDR_CA_LOBUF_SWRC(n)                    (((n) & 0x3) << 15)
#define DDR_ANA_REG_DDR_CA_LOBUF_SWRC_MASK                  (0x3 << 15)
#define DDR_ANA_REG_DDR_CA_LOBUF_SWRC_SHIFT                 (15)
#define DDR_ANA_REG_DDR_CA_TX_FIFO_SYNC_DLY(n)              (((n) & 0x7) << 17)
#define DDR_ANA_REG_DDR_CA_TX_FIFO_SYNC_DLY_MASK            (0x7 << 17)
#define DDR_ANA_REG_DDR_CA_TX_FIFO_SYNC_DLY_SHIFT           (17)
#define DDR_ANA_REG_DDR_CA_TX_RD_CK_PSEL                    (1 << 20)
#define DDR_ANA_REG_DDR_CA_TX_RDCK_DLY(n)                   (((n) & 0x7) << 21)
#define DDR_ANA_REG_DDR_CA_TX_RDCK_DLY_MASK                 (0x7 << 21)
#define DDR_ANA_REG_DDR_CA_TX_RDCK_DLY_SHIFT                (21)
#define DDR_ANA_REG_DDR_CA_TX_WR_CK_PSEL                    (1 << 24)
#define DDR_ANA_REG_DDR_CA_TX_WR_PUSH_PSEL                  (1 << 25)

// reg_20
#define DDR_ANA_REG_DDR_DQL_EN_ACBUF(n)                     (((n) & 0xF) << 0)
#define DDR_ANA_REG_DDR_DQL_EN_ACBUF_MASK                   (0xF << 0)
#define DDR_ANA_REG_DDR_DQL_EN_ACBUF_SHIFT                  (0)
#define DDR_ANA_REG_DDR_DQL_EN_DRV1(n)                      (((n) & 0xF) << 4)
#define DDR_ANA_REG_DDR_DQL_EN_DRV1_MASK                    (0xF << 4)
#define DDR_ANA_REG_DDR_DQL_EN_DRV1_SHIFT                   (4)
#define DDR_ANA_REG_DDR_DQL_EN_DRV2(n)                      (((n) & 0xF) << 8)
#define DDR_ANA_REG_DDR_DQL_EN_DRV2_MASK                    (0xF << 8)
#define DDR_ANA_REG_DDR_DQL_EN_DRV2_SHIFT                   (8)
#define DDR_ANA_REG_DDR_DQL_LOBUF_SWRC(n)                   (((n) & 0x3) << 12)
#define DDR_ANA_REG_DDR_DQL_LOBUF_SWRC_MASK                 (0x3 << 12)
#define DDR_ANA_REG_DDR_DQL_LOBUF_SWRC_SHIFT                (12)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_ITUNE_HV(n)              (((n) & 0x7) << 14)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_ITUNE_HV_MASK            (0x7 << 14)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_ITUNE_HV_SHIFT           (14)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_MODE                (1 << 17)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES(n)           (((n) & 0x7F) << 18)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES_MASK         (0x7F << 18)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES_SHIFT        (18)
#define DDR_ANA_REG_DDR_DQL_RDGT_RANGE(n)                   (((n) & 0x3) << 25)
#define DDR_ANA_REG_DDR_DQL_RDGT_RANGE_MASK                 (0x3 << 25)
#define DDR_ANA_REG_DDR_DQL_RDGT_RANGE_SHIFT                (25)
#define DDR_ANA_REG_DDR_DQL_SWAP_PN                         (1 << 27)

// reg_24
#define DDR_ANA_REG_DDR_DQL_TX_FIFO_SYNC_DLY(n)             (((n) & 0x7) << 0)
#define DDR_ANA_REG_DDR_DQL_TX_FIFO_SYNC_DLY_MASK           (0x7 << 0)
#define DDR_ANA_REG_DDR_DQL_TX_FIFO_SYNC_DLY_SHIFT          (0)
#define DDR_ANA_REG_DDR_DQL_TX_RD_CK_PSEL                   (1 << 3)
#define DDR_ANA_REG_DDR_DQL_TX_RDCK_DLY(n)                  (((n) & 0x7) << 4)
#define DDR_ANA_REG_DDR_DQL_TX_RDCK_DLY_MASK                (0x7 << 4)
#define DDR_ANA_REG_DDR_DQL_TX_RDCK_DLY_SHIFT               (4)
#define DDR_ANA_REG_DDR_DQL_TX_WR_CK_PSEL                   (1 << 7)
#define DDR_ANA_REG_DDR_DQL_TX_WR_PUSH_PSEL                 (1 << 8)

// reg_28
#define DDR_ANA_REG_DDR_DQU_EN_ACBUF(n)                     (((n) & 0xF) << 0)
#define DDR_ANA_REG_DDR_DQU_EN_ACBUF_MASK                   (0xF << 0)
#define DDR_ANA_REG_DDR_DQU_EN_ACBUF_SHIFT                  (0)
#define DDR_ANA_REG_DDR_DQU_EN_DRV1(n)                      (((n) & 0xF) << 4)
#define DDR_ANA_REG_DDR_DQU_EN_DRV1_MASK                    (0xF << 4)
#define DDR_ANA_REG_DDR_DQU_EN_DRV1_SHIFT                   (4)
#define DDR_ANA_REG_DDR_DQU_EN_DRV2(n)                      (((n) & 0xF) << 8)
#define DDR_ANA_REG_DDR_DQU_EN_DRV2_MASK                    (0xF << 8)
#define DDR_ANA_REG_DDR_DQU_EN_DRV2_SHIFT                   (8)
#define DDR_ANA_REG_DDR_DQU_LOBUF_SWRC(n)                   (((n) & 0x3) << 12)
#define DDR_ANA_REG_DDR_DQU_LOBUF_SWRC_MASK                 (0x3 << 12)
#define DDR_ANA_REG_DDR_DQU_LOBUF_SWRC_SHIFT                (12)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_ITUNE_HV(n)              (((n) & 0x7) << 14)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_ITUNE_HV_MASK            (0x7 << 14)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_ITUNE_HV_SHIFT           (14)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_MODE                (1 << 17)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES(n)           (((n) & 0x7F) << 18)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES_MASK         (0x7F << 18)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES_SHIFT        (18)
#define DDR_ANA_REG_DDR_DQU_RDGT_RANGE(n)                   (((n) & 0x3) << 25)
#define DDR_ANA_REG_DDR_DQU_RDGT_RANGE_MASK                 (0x3 << 25)
#define DDR_ANA_REG_DDR_DQU_RDGT_RANGE_SHIFT                (25)
#define DDR_ANA_REG_DDR_DQU_SWAP_PN                         (1 << 27)

// reg_2c
#define DDR_ANA_REG_DDR_DQU_TX_FIFO_SYNC_DLY(n)             (((n) & 0x7) << 0)
#define DDR_ANA_REG_DDR_DQU_TX_FIFO_SYNC_DLY_MASK           (0x7 << 0)
#define DDR_ANA_REG_DDR_DQU_TX_FIFO_SYNC_DLY_SHIFT          (0)
#define DDR_ANA_REG_DDR_DQU_TX_RD_CK_PSEL                   (1 << 3)
#define DDR_ANA_REG_DDR_DQU_TX_RDCK_DLY(n)                  (((n) & 0x7) << 4)
#define DDR_ANA_REG_DDR_DQU_TX_RDCK_DLY_MASK                (0x7 << 4)
#define DDR_ANA_REG_DDR_DQU_TX_RDCK_DLY_SHIFT               (4)
#define DDR_ANA_REG_DDR_DQU_TX_WR_CK_PSEL                   (1 << 7)
#define DDR_ANA_REG_DDR_DQU_TX_WR_PUSH_PSEL                 (1 << 8)

// reg_30
#define DDR_ANA_REG_DDR_FIR(n)                              (((n) & 0xF) << 0)
#define DDR_ANA_REG_DDR_FIR_MASK                            (0xF << 0)
#define DDR_ANA_REG_DDR_FIR_SHIFT                           (0)
#define DDR_ANA_REG_DDR_DVDD_LDO_RES(n)                     (((n) & 0xF) << 4)
#define DDR_ANA_REG_DDR_DVDD_LDO_RES_MASK                   (0xF << 4)
#define DDR_ANA_REG_DDR_DVDD_LDO_RES_SHIFT                  (4)
#define DDR_ANA_REG_DDR_VDDH_LDO_RES(n)                     (((n) & 0xF) << 8)
#define DDR_ANA_REG_DDR_VDDH_LDO_RES_MASK                   (0xF << 8)
#define DDR_ANA_REG_DDR_VDDH_LDO_RES_SHIFT                  (8)
#define DDR_ANA_REG_DDR_VDDL_LDO_RES(n)                     (((n) & 0xF) << 12)
#define DDR_ANA_REG_DDR_VDDL_LDO_RES_MASK                   (0xF << 12)
#define DDR_ANA_REG_DDR_VDDL_LDO_RES_SHIFT                  (12)
#define DDR_ANA_REG_DDR_OCD_N_CTRLP_CLK(n)                  (((n) & 0xF) << 16)
#define DDR_ANA_REG_DDR_OCD_N_CTRLP_CLK_MASK                (0xF << 16)
#define DDR_ANA_REG_DDR_OCD_N_CTRLP_CLK_SHIFT               (16)
#define DDR_ANA_REG_DDR_OCD_N_CTRLP_DQS(n)                  (((n) & 0xF) << 20)
#define DDR_ANA_REG_DDR_OCD_N_CTRLP_DQS_MASK                (0xF << 20)
#define DDR_ANA_REG_DDR_OCD_N_CTRLP_DQS_SHIFT               (20)
#define DDR_ANA_REG_DDR_OCD_P_CTRLP_CLK(n)                  (((n) & 0xF) << 24)
#define DDR_ANA_REG_DDR_OCD_P_CTRLP_CLK_MASK                (0xF << 24)
#define DDR_ANA_REG_DDR_OCD_P_CTRLP_CLK_SHIFT               (24)
#define DDR_ANA_REG_DDR_OCD_P_CTRLP_DQS(n)                  (((n) & 0xF) << 28)
#define DDR_ANA_REG_DDR_OCD_P_CTRLP_DQS_MASK                (0xF << 28)
#define DDR_ANA_REG_DDR_OCD_P_CTRLP_DQS_SHIFT               (28)

// reg_34
#define DDR_ANA_REG_DDR_FIR_EN                              (1 << 0)
#define DDR_ANA_REG_DDR_VDDHL_MODE                          (1 << 1)
#define DDR_ANA_REG_DDR_ODT_MODE_SEL(n)                     (((n) & 0x3) << 2)
#define DDR_ANA_REG_DDR_ODT_MODE_SEL_MASK                   (0x3 << 2)
#define DDR_ANA_REG_DDR_ODT_MODE_SEL_SHIFT                  (2)
#define DDR_ANA_REG_DDR_ODT_SEL(n)                          (((n) & 0x7) << 4)
#define DDR_ANA_REG_DDR_ODT_SEL_MASK                        (0x7 << 4)
#define DDR_ANA_REG_DDR_ODT_SEL_SHIFT                       (4)
#define DDR_ANA_REG_DDR_PAD_LOOPBACK                        (1 << 7)
#define DDR_ANA_REG_DDR_RES_TUNE(n)                         (((n) & 0x7) << 8)
#define DDR_ANA_REG_DDR_RES_TUNE_MASK                       (0x7 << 8)
#define DDR_ANA_REG_DDR_RES_TUNE_SHIFT                      (8)
#define DDR_ANA_REG_DDR_RX_BIAS(n)                          (((n) & 0x3) << 11)
#define DDR_ANA_REG_DDR_RX_BIAS_MASK                        (0x3 << 11)
#define DDR_ANA_REG_DDR_RX_BIAS_SHIFT                       (11)
#define DDR_ANA_REG_DDR_RX_DQS_MODE_SEL                     (1 << 13)
#define DDR_ANA_REG_DDR_SWAP_PN_CLK                         (1 << 14)
#define DDR_ANA_REG_DDR_TX_CKE_DRV(n)                       (((n) & 0x7) << 15)
#define DDR_ANA_REG_DDR_TX_CKE_DRV_MASK                     (0x7 << 15)
#define DDR_ANA_REG_DDR_TX_CKE_DRV_SHIFT                    (15)
#define DDR_ANA_REG_DDR_TX_DRV(n)                           (((n) & 0x7) << 18)
#define DDR_ANA_REG_DDR_TX_DRV_MASK                         (0x7 << 18)
#define DDR_ANA_REG_DDR_TX_DRV_SHIFT                        (18)

// reg_38
#define DDR_ANA_REG_DDR_WK_CKE_PDEN                         (1 << 0)
#define DDR_ANA_REG_DDR_WK_CKE_PUEN                         (1 << 1)
#define DDR_ANA_REG_DDR_WK_CS_PDEN                          (1 << 2)
#define DDR_ANA_REG_DDR_WK_CS_PUEN                          (1 << 3)
#define DDR_ANA_REG_DDR_WK_N_PDEN                           (1 << 4)
#define DDR_ANA_REG_DDR_WK_N_PUEN                           (1 << 5)
#define DDR_ANA_REG_DDR_WK_P_PDEN                           (1 << 6)
#define DDR_ANA_REG_DDR_WK_P_PUEN                           (1 << 7)
#define DDR_ANA_REG_DDR_WK_RSTN_PDEN                        (1 << 8)
#define DDR_ANA_REG_DDR_WK_RSTN_PUEN                        (1 << 9)

// reg_3c
#define DDR_ANA_REG_DDR_CKE_PAD_EN                          (1 << 0)
#define DDR_ANA_REG_DDR_CS_PAD_EN                           (1 << 1)
#define DDR_ANA_REG_DDR_RSTN_PAD_EN                         (1 << 2)

// reg_40
#define DDR_ANA_REG_DDR_TX_CS_DLY(n)                        (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_TX_CS_DLY_MASK                      (0x3F << 0)
#define DDR_ANA_REG_DDR_TX_CS_DLY_SHIFT                     (0)
#define DDR_ANA_REG_DDR_TX_CKE_DLY(n)                       (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_TX_CKE_DLY_MASK                     (0x3F << 6)
#define DDR_ANA_REG_DDR_TX_CKE_DLY_SHIFT                    (6)
#define DDR_ANA_REG_DDR_TX_CLK_DLY(n)                       (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_TX_CLK_DLY_MASK                     (0x3F << 12)
#define DDR_ANA_REG_DDR_TX_CLK_DLY_SHIFT                    (12)
#define DDR_ANA_REG_DDR_TX_ODT_DLY(n)                       (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_TX_ODT_DLY_MASK                     (0x3F << 18)
#define DDR_ANA_REG_DDR_TX_ODT_DLY_SHIFT                    (18)

// reg_44
#define DDR_ANA_REG_DDR_DQL_RDGT_DLY(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_DQL_RDGT_DLY_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_DQL_RDGT_DLY_SHIFT                  (0)
#define DDR_ANA_REG_DDR_DQU_RDGT_DLY(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_DQU_RDGT_DLY_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_DQU_RDGT_DLY_SHIFT                  (6)

// reg_48
#define DDR_ANA_REG_DDR_RX_DQL_DLY_0(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_0_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_0_SHIFT                  (0)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_1(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_1_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_1_SHIFT                  (6)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_2(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_2_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_2_SHIFT                  (12)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_3(n)                     (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_3_MASK                   (0x3F << 18)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_3_SHIFT                  (18)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_4(n)                     (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_4_MASK                   (0x3F << 24)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_4_SHIFT                  (24)

// reg_4c
#define DDR_ANA_REG_DDR_RX_DQL_DLY_5(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_5_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_5_SHIFT                  (0)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_6(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_6_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_6_SHIFT                  (6)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_7(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_7_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_RX_DQL_DLY_7_SHIFT                  (12)
#define DDR_ANA_REG_DDR_RX_DML_DLY(n)                       (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_RX_DML_DLY_MASK                     (0x3F << 18)
#define DDR_ANA_REG_DDR_RX_DML_DLY_SHIFT                    (18)
#define DDR_ANA_REG_DDR_RX_DQSL_DLY(n)                      (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_RX_DQSL_DLY_MASK                    (0x3F << 24)
#define DDR_ANA_REG_DDR_RX_DQSL_DLY_SHIFT                   (24)

// reg_50
#define DDR_ANA_REG_DDR_RX_DQU_DLY_0(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_0_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_0_SHIFT                  (0)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_1(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_1_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_1_SHIFT                  (6)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_2(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_2_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_2_SHIFT                  (12)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_3(n)                     (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_3_MASK                   (0x3F << 18)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_3_SHIFT                  (18)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_4(n)                     (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_4_MASK                   (0x3F << 24)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_4_SHIFT                  (24)

// reg_54
#define DDR_ANA_REG_DDR_RX_DQU_DLY_5(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_5_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_5_SHIFT                  (0)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_6(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_6_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_6_SHIFT                  (6)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_7(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_7_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_RX_DQU_DLY_7_SHIFT                  (12)
#define DDR_ANA_REG_DDR_RX_DMU_DLY(n)                       (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_RX_DMU_DLY_MASK                     (0x3F << 18)
#define DDR_ANA_REG_DDR_RX_DMU_DLY_SHIFT                    (18)
#define DDR_ANA_REG_DDR_RX_DQSU_DLY(n)                      (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_RX_DQSU_DLY_MASK                    (0x3F << 24)
#define DDR_ANA_REG_DDR_RX_DQSU_DLY_SHIFT                   (24)

// reg_58
#define DDR_ANA_REG_DDR_TX_DQL_DLY_0(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_0_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_0_SHIFT                  (0)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_1(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_1_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_1_SHIFT                  (6)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_2(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_2_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_2_SHIFT                  (12)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_3(n)                     (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_3_MASK                   (0x3F << 18)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_3_SHIFT                  (18)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_4(n)                     (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_4_MASK                   (0x3F << 24)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_4_SHIFT                  (24)

// reg_5c
#define DDR_ANA_REG_DDR_TX_DQL_DLY_5(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_5_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_5_SHIFT                  (0)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_6(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_6_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_6_SHIFT                  (6)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_7(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_7_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_TX_DQL_DLY_7_SHIFT                  (12)
#define DDR_ANA_REG_DDR_TX_DML_DLY(n)                       (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_TX_DML_DLY_MASK                     (0x3F << 18)
#define DDR_ANA_REG_DDR_TX_DML_DLY_SHIFT                    (18)
#define DDR_ANA_REG_DDR_TX_DQSL_DLY(n)                      (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_TX_DQSL_DLY_MASK                    (0x3F << 24)
#define DDR_ANA_REG_DDR_TX_DQSL_DLY_SHIFT                   (24)

// reg_60
#define DDR_ANA_REG_DDR_TX_DQU_DLY_0(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_0_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_0_SHIFT                  (0)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_1(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_1_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_1_SHIFT                  (6)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_2(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_2_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_2_SHIFT                  (12)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_3(n)                     (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_3_MASK                   (0x3F << 18)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_3_SHIFT                  (18)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_4(n)                     (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_4_MASK                   (0x3F << 24)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_4_SHIFT                  (24)

// reg_64
#define DDR_ANA_REG_DDR_TX_DQU_DLY_5(n)                     (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_5_MASK                   (0x3F << 0)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_5_SHIFT                  (0)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_6(n)                     (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_6_MASK                   (0x3F << 6)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_6_SHIFT                  (6)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_7(n)                     (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_7_MASK                   (0x3F << 12)
#define DDR_ANA_REG_DDR_TX_DQU_DLY_7_SHIFT                  (12)
#define DDR_ANA_REG_DDR_TX_DMU_DLY(n)                       (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_TX_DMU_DLY_MASK                     (0x3F << 18)
#define DDR_ANA_REG_DDR_TX_DMU_DLY_SHIFT                    (18)
#define DDR_ANA_REG_DDR_TX_DQSU_DLY(n)                      (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_TX_DQSU_DLY_MASK                    (0x3F << 24)
#define DDR_ANA_REG_DDR_TX_DQSU_DLY_SHIFT                   (24)

// reg_68
#define DDR_ANA_REG_DDR_TX_CA_DLY_0(n)                      (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_TX_CA_DLY_0_MASK                    (0x3F << 0)
#define DDR_ANA_REG_DDR_TX_CA_DLY_0_SHIFT                   (0)
#define DDR_ANA_REG_DDR_TX_CA_DLY_1(n)                      (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_TX_CA_DLY_1_MASK                    (0x3F << 6)
#define DDR_ANA_REG_DDR_TX_CA_DLY_1_SHIFT                   (6)
#define DDR_ANA_REG_DDR_TX_CA_DLY_2(n)                      (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_TX_CA_DLY_2_MASK                    (0x3F << 12)
#define DDR_ANA_REG_DDR_TX_CA_DLY_2_SHIFT                   (12)
#define DDR_ANA_REG_DDR_TX_CA_DLY_3(n)                      (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_TX_CA_DLY_3_MASK                    (0x3F << 18)
#define DDR_ANA_REG_DDR_TX_CA_DLY_3_SHIFT                   (18)
#define DDR_ANA_REG_DDR_TX_CA_DLY_4(n)                      (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_TX_CA_DLY_4_MASK                    (0x3F << 24)
#define DDR_ANA_REG_DDR_TX_CA_DLY_4_SHIFT                   (24)

// reg_6c
#define DDR_ANA_REG_DDR_TX_CA_DLY_5(n)                      (((n) & 0x3F) << 0)
#define DDR_ANA_REG_DDR_TX_CA_DLY_5_MASK                    (0x3F << 0)
#define DDR_ANA_REG_DDR_TX_CA_DLY_5_SHIFT                   (0)
#define DDR_ANA_REG_DDR_TX_CA_DLY_6(n)                      (((n) & 0x3F) << 6)
#define DDR_ANA_REG_DDR_TX_CA_DLY_6_MASK                    (0x3F << 6)
#define DDR_ANA_REG_DDR_TX_CA_DLY_6_SHIFT                   (6)
#define DDR_ANA_REG_DDR_TX_CA_DLY_7(n)                      (((n) & 0x3F) << 12)
#define DDR_ANA_REG_DDR_TX_CA_DLY_7_MASK                    (0x3F << 12)
#define DDR_ANA_REG_DDR_TX_CA_DLY_7_SHIFT                   (12)
#define DDR_ANA_REG_DDR_TX_CA_DLY_8(n)                      (((n) & 0x3F) << 18)
#define DDR_ANA_REG_DDR_TX_CA_DLY_8_MASK                    (0x3F << 18)
#define DDR_ANA_REG_DDR_TX_CA_DLY_8_SHIFT                   (18)
#define DDR_ANA_REG_DDR_TX_CA_DLY_9(n)                      (((n) & 0x3F) << 24)
#define DDR_ANA_REG_DDR_TX_CA_DLY_9_MASK                    (0x3F << 24)
#define DDR_ANA_REG_DDR_TX_CA_DLY_9_SHIFT                   (24)

// reg_70
#define DDR_ANA_REG_DDR_DVDD_LDO_PU_LP                      (1 << 0)
#define DDR_ANA_REG_DDR_CALI_CK_RDY_LP                      (1 << 1)
#define DDR_ANA_REG_DDR_CALI_EN_LP                          (1 << 2)
#define DDR_ANA_REG_DDR_DLL_CK_RDY_LP                       (1 << 3)
#define DDR_ANA_REG_DDR_DLL_RESETB_LP                       (1 << 4)
#define DDR_ANA_REG_DDR_CALI_VREF_LDO_PU_LP                 (1 << 5)
#define DDR_ANA_REG_DDR_COM_PU_CKBUF_MAIN_LP                (1 << 6)
#define DDR_ANA_REG_DDR_CH_CK_RDY_LP                        (1 << 7)
#define DDR_ANA_REG_DDR_CA_PU_CKBUF_LP                      (1 << 8)
#define DDR_ANA_REG_DDR_DQL_PU_CKBUF_LP                     (1 << 9)
#define DDR_ANA_REG_DDR_DQU_PU_CKBUF_LP                     (1 << 10)
#define DDR_ANA_REG_DDR_DQL_PU_LP                           (1 << 11)
#define DDR_ANA_REG_DDR_DQU_PU_LP                           (1 << 12)
#define DDR_ANA_REG_DDR_PAD_EN_LP                           (1 << 13)
#define DDR_ANA_REG_DDR_CKE_PAD_EN_LP                       (1 << 14)
#define DDR_ANA_REG_DDR_CS_PAD_EN_LP                        (1 << 15)
#define DDR_ANA_REG_DDR_RSTN_PAD_EN_LP                      (1 << 16)
#define DDR_ANA_REG_DDR_PUOK_LP                             (1 << 17)
#define DDR_ANA_REG_DDR_DVDD_LDO_PRECHARGE_LP               (1 << 18)
#define DDR_ANA_REG_DDR_CH_DVDD_LDO_PU_LP                   (1 << 19)
#define DDR_ANA_REG_DDR_CA_LPDDR4_DVDD_LDO_PU_LP            (1 << 20)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_DVDD_LDO_PU_LP           (1 << 21)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_DVDD_LDO_PU_LP           (1 << 22)
#define DDR_ANA_REG_DDR_VDDHL_LDO_PRECHARGE_LP              (1 << 23)
#define DDR_ANA_REG_DDR_VDDHL_LDO_PU_LP                     (1 << 24)
#define DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_LDO_PU_LP           (1 << 25)
#define DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_LDO_PU_LP           (1 << 26)
#define DDR_ANA_REG_DDR_VDDHL_LPEN_LP                       (1 << 27)
#define DDR_ANA_REG_DDR_CA6_PAD_EN_LP                       (1 << 28)
#define DDR_ANA_REG_DDR_CA7_PAD_EN_LP                       (1 << 29)
#define DDR_ANA_REG_DDR_ODT_PAD_EN_LP                       (1 << 30)

// reg_74
#define DDR_ANA_REG_DDR_WK_CKE_PDEN_LP                      (1 << 0)
#define DDR_ANA_REG_DDR_WK_CKE_PUEN_LP                      (1 << 1)
#define DDR_ANA_REG_DDR_WK_CS_PDEN_LP                       (1 << 2)
#define DDR_ANA_REG_DDR_WK_CS_PUEN_LP                       (1 << 3)
#define DDR_ANA_REG_DDR_WK_N_PDEN_LP                        (1 << 4)
#define DDR_ANA_REG_DDR_WK_N_PUEN_LP                        (1 << 5)
#define DDR_ANA_REG_DDR_WK_P_PDEN_LP                        (1 << 6)
#define DDR_ANA_REG_DDR_WK_P_PUEN_LP                        (1 << 7)
#define DDR_ANA_REG_DDR_WK_RSTN_PDEN_LP                     (1 << 8)
#define DDR_ANA_REG_DDR_WK_RSTN_PUEN_LP                     (1 << 9)
#define DDR_ANA_REG_DDR_WK_CA6_PDEN_LP                      (1 << 10)
#define DDR_ANA_REG_DDR_WK_CA6_PUEN_LP                      (1 << 11)
#define DDR_ANA_REG_DDR_WK_CA7_PDEN_LP                      (1 << 12)
#define DDR_ANA_REG_DDR_WK_CA7_PUEN_LP                      (1 << 13)
#define DDR_ANA_REG_DDR_WK_ODT_PDEN_LP                      (1 << 14)
#define DDR_ANA_REG_DDR_WK_ODT_PUEN_LP                      (1 << 15)

// reg_78
#define DDR_ANA_REG_DDR_CKE_PAD_EN_CTRL_DR                  (1 << 0)
#define DDR_ANA_REG_DDR_CS_PAD_EN_CTRL_DR                   (1 << 1)
#define DDR_ANA_REG_DDR_RSTN_PAD_EN_CTRL_DR                 (1 << 2)
#define DDR_ANA_REG_DDR_CA6_PAD_EN_CTRL_DR                  (1 << 3)
#define DDR_ANA_REG_DDR_CA7_PAD_EN_CTRL_DR                  (1 << 4)
#define DDR_ANA_REG_DDR_ODT_PAD_EN_CTRL_DR                  (1 << 5)

// reg_80
#define DDR_ANA_LP_MODE_DR                                  (1 << 0)
#define DDR_ANA_LP_MODE(n)                                  (((n) & 0x3) << 1)
#define DDR_ANA_LP_MODE_MASK                                (0x3 << 1)
#define DDR_ANA_LP_MODE_SHIFT                               (1)
#define DDR_ANA_LP_REQ_DR                                   (1 << 3)
#define DDR_ANA_LP_REQ_SW                                   (1 << 4)
#define DDR_ANA_LP_ACK_SW                                   (1 << 5)
#define DDR_ANA_LP_ACK                                      (1 << 6)
#define DDR_ANA_LP_REQ                                      (1 << 7)
#define DDR_ANA_LP_FSM_STS(n)                               (((n) & 0xF) << 8)
#define DDR_ANA_LP_FSM_STS_MASK                             (0xF << 8)
#define DDR_ANA_LP_FSM_STS_SHIFT                            (8)

// reg_84
#define DDR_ANA_T_LP_PU1(n)                                 (((n) & 0xFFFF) << 0)
#define DDR_ANA_T_LP_PU1_MASK                               (0xFFFF << 0)
#define DDR_ANA_T_LP_PU1_SHIFT                              (0)
#define DDR_ANA_T_LP_PU2(n)                                 (((n) & 0xFFFF) << 16)
#define DDR_ANA_T_LP_PU2_MASK                               (0xFFFF << 16)
#define DDR_ANA_T_LP_PU2_SHIFT                              (16)

// reg_88
#define DDR_ANA_T_LP_PU3(n)                                 (((n) & 0xFFFF) << 0)
#define DDR_ANA_T_LP_PU3_MASK                               (0xFFFF << 0)
#define DDR_ANA_T_LP_PU3_SHIFT                              (0)
#define DDR_ANA_T_LP_PRECHARGE(n)                           (((n) & 0xFFFF) << 16)
#define DDR_ANA_T_LP_PRECHARGE_MASK                         (0xFFFF << 16)
#define DDR_ANA_T_LP_PRECHARGE_SHIFT                        (16)

// reg_8c
#define DDR_ANA_T_LP_WAIT(n)                                (((n) & 0xFF) << 0)
#define DDR_ANA_T_LP_WAIT_MASK                              (0xFF << 0)
#define DDR_ANA_T_LP_WAIT_SHIFT                             (0)
#define DDR_ANA_T_LP_PAD(n)                                 (((n) & 0xFF) << 8)
#define DDR_ANA_T_LP_PAD_MASK                               (0xFF << 8)
#define DDR_ANA_T_LP_PAD_SHIFT                              (8)

// reg_90
#define DDR_ANA_T_DLL_LOCK(n)                               (((n) & 0xFFFF) << 0)
#define DDR_ANA_T_DLL_LOCK_MASK                             (0xFFFF << 0)
#define DDR_ANA_T_DLL_LOCK_SHIFT                            (0)
#define DDR_ANA_T_CALI_LOCK(n)                              (((n) & 0xFFFF) << 16)
#define DDR_ANA_T_CALI_LOCK_MASK                            (0xFFFF << 16)
#define DDR_ANA_T_CALI_LOCK_SHIFT                           (16)

// reg_94
#define DDR_ANA_PWRUP_STAND_ALONE                           (1 << 0)
#define DDR_ANA_LP_STAND_ALONE                              (1 << 1)
#define DDR_ANA_INI_PWR_CTRL_DR_EN                          (1 << 2)
#define DDR_ANA_ANAPHY_PWRUP_REQ                            (1 << 3)
#define DDR_ANA_ANAPHY_PWRPD_REQ                            (1 << 4)
#define DDR_ANA_ANAPHY_INI_DONE                             (1 << 5)

// reg_98
#define DDR_ANA_REG_DDR_TX_RSTB_DR                          (1 << 0)
#define DDR_ANA_REG_DDR_TX_RSTB_AUTO                        (1 << 1)
#define DDR_ANA_REG_DDR_TX_RSTB                             (1 << 2)

// reg_9c
#define DDR_ANA_REG_LP_WAIT_FOR_DLL_LOCK                    (1 << 0)

// reg_a0
#define DDR_ANA_T_LP_PU_VDDQ(n)                             (((n) & 0xFFFFFF) << 0)
#define DDR_ANA_T_LP_PU_VDDQ_MASK                           (0xFFFFFF << 0)
#define DDR_ANA_T_LP_PU_VDDQ_SHIFT                          (0)

// reg_a4
#define DDR_ANA_REG_DDR_CA6_PAD_EN                          (1 << 0)
#define DDR_ANA_REG_DDR_CA7_PAD_EN                          (1 << 1)
#define DDR_ANA_REG_DDR_ODT_PAD_EN                          (1 << 2)

// reg_a8
#define DDR_ANA_REG_DDR_WK_CA6_PUEN                         (1 << 0)
#define DDR_ANA_REG_DDR_WK_CA6_PDEN                         (1 << 1)
#define DDR_ANA_REG_DDR_WK_CA7_PUEN                         (1 << 2)
#define DDR_ANA_REG_DDR_WK_CA7_PDEN                         (1 << 3)
#define DDR_ANA_REG_DDR_WK_ODT_PUEN                         (1 << 4)
#define DDR_ANA_REG_DDR_WK_ODT_PDEN                         (1 << 5)
#endif
