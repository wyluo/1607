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
#ifndef __REG_XDMA_H__
#define __REG_XDMA_H__

#include "plat_types.h"

#define XDMA_NUMBER_CHANNELS                 8
#define INT_MASK_ALL                         0x1FFFFF
#define REQ_SYNC_ALL                         0xFFFF

struct XDMA_CH_T {
    __IO uint32_t SAR_L;                                         //REG_100*x
    __IO uint32_t SAR_H;
    __IO uint32_t DAR_L;                                         //REG_108*x
    __IO uint32_t DAR_H;
    __IO uint32_t BLOCK_TS;                                      //REG_110*x
    __I  uint32_t BLOCK_TS_RSVD;
    __IO uint32_t CTL_L;                                         //REG_118*x
    __IO uint32_t CTL_H;
    __IO uint32_t CFG_L;                                         //REG_120*x
    __IO uint32_t CFG_H;
    __IO uint32_t LLP_L;                                         //REG_128*x
    __IO uint32_t LLP_H;
    __I  uint32_t STATUS_L;                                      //REG_130*x
    __I  uint32_t STATUS_H;
    __IO uint32_t SWHSSRC;                                       //REG_138*x
    __I  uint32_t SWHSSRC_RSVD;
    __IO uint32_t SWHSDST;                                       //REG_140*x
    __I  uint32_t SWHSDST_RSVD;
    __IO uint32_t BLK_TFR_RESUMEREQ;                             //REG_148*x
    __IO uint32_t BLK_TFR_RESUMEREQ_RSVD;
    __IO uint32_t AXI_ID_L;                                      //REG_150*x
    __IO uint32_t AXI_ID_H;
    __IO uint32_t AXI_QOS;                                       //REG_158*x
    __I  uint32_t AXI_QOS_RSVD;
    __I  uint32_t SSTAT;                                         //REG_160*x
    __I  uint32_t SSTAT_RSVD;
    __I  uint32_t DSTAT;                                         //REG_168*x
    __I  uint32_t DSTAT_RSVD;
    __IO uint32_t SSTATAR_L;                                     //REG_170*x
    __IO uint32_t SSTATAR_H;
    __IO uint32_t DSTATAR_L;                                     //REG_178*x
    __IO uint32_t DSTATAR_H;
    __IO uint32_t INTSTATUS_ENABLE_L;                            //REG_180*x
    __IO uint32_t INTSTATUS_ENABLE_H;
    __I  uint32_t INTSTATUS_L;                                   //REG_188*x
    __I  uint32_t INTSTATUS_H;
    __IO uint32_t INTSIGNAL_ENABLE_L;                            //REG_190*x
    __IO uint32_t INTSIGNAL_ENABLE_H;
    __O  uint32_t INTCLEAR_L;                                    //REG_198*x
    __O  uint32_t INTCLEAR_H;
    __IO uint32_t EXTENDED_REG_L;                                //REG_1A0*x
    __IO uint32_t EXTENDED_REG_H;
    uint32_t CH_REG_RSVD[0x16];
};

struct XDMA_T {
    __I  uint32_t DMAC_ID;                                       //REG_00
    __I  uint32_t DMAC_ID_RSVD;
    __I  uint32_t DMAC_COMPVER;                                  //REG_08
    __I  uint32_t DMAC_COMPVER_RSVD;
    __IO uint32_t DMAC_CFG;                                      //REG_10
    __I  uint32_t DMAC_CFG_RSVD;
    __IO uint32_t DMAC_CHEN_L;                                   //REG_18
    __IO uint32_t DMAC_CHEN_H;
    __IO uint32_t DMAC_CHSUSP_L;                                 //REG_20
    __IO uint32_t DMAC_CHSUSP_H;
    __IO uint32_t DMAC_CHABORT_L;                                //REG_28
    __IO uint32_t DMAC_CHABORT_H;
    __I  uint32_t DMAC_INTSTATUS;                                //REG_30
    __I  uint32_t DMAC_INTSTATUS_RSVD;
    __O  uint32_t DMAC_COM_INTCLEAR;                             //REG_38
    __O  uint32_t DMAC_COM_INTCLEAR_RSVD;
    __IO uint32_t DMAC_COM_INTSTATUS_ENABLE;                     //REG_40
    __IO uint32_t DMAC_COM_INTSTATUS_ENABLE_RSVD;
    __IO uint32_t DMAC_COM_INTSIGNAL_ENABLE;                     //REG_48
    __IO uint32_t DMAC_COM_INTSIGNAL_ENABLE_RSVD;
    __I  uint32_t DMAC_COM_INTSTATUS;                            //REG_50
    __I  uint32_t DMAC_COM_INTSTATUS_RSVD;
    __IO uint32_t DMAC_RESET;                                    //REG_58
    __I  uint32_t DMAC_RESET_RSVD;
    __IO uint32_t DMAC_LP_CFG_L;                                 //REG_60
    __IO uint32_t DMAC_LP_CFG_H;
    uint32_t DMAC_REG_RSVD_1[2];
    __IO uint32_t DMAC_COM_PARCTL;                               //REG_70
    __I  uint32_t DMAC_COM_PARCTL_RSVD;
    __IO uint32_t DMAC_COM_ECCCTLSTATUS_L;                       //REG_78
    __IO uint32_t DMAC_COM_ECCCTLSTATUS_H;
    uint32_t DMAC_REG_RSVD_2[0x20];
    struct XDMA_CH_T CH[4];
};

// reg_00
#define XDMA_DMAC_ID(n)                                          (((n) & 0xFFFFFFFF) << 0)
#define XDMA_DMAC_ID_MASK                                        (0xFFFFFFFF << 0)
#define XDMA_DMAC_ID_SHIFT                                       (0)

// reg_08
#define XDMA_DMAC_COMPVER(n)                                     (((n) & 0xFFFFFFFF) << 0)
#define XDMA_DMAC_COMPVER_MASK                                   (0xFFFFFFFF << 0)
#define XDMA_DMAC_COMPVER_SHIFT                                  (0)

// reg_10
#define XDMA_DMAC_EN                                             (1 << 0)
#define XDMA_INT_EN                                              (1 << 1)
#define XDMA_DMAC_REQ_SYNC(n)                                    (((n) & 0xFFFF) << 2)
#define XDMA_DMAC_REQ_SYNC_MASK                                  (0xFFFF << 2)
#define XDMA_DMAC_REQ_SYNC_SHIFT                                 (2)

// reg_18
#define XDMA_CH1_EN                                              (1 << 0)
#define XDMA_CH2_EN                                              (1 << 1)
#define XDMA_CH3_EN                                              (1 << 2)
#define XDMA_CH4_EN                                              (1 << 3)
#define XDMA_CH5_EN                                              (1 << 4)
#define XDMA_CH6_EN                                              (1 << 5)
#define XDMA_CH7_EN                                              (1 << 6)
#define XDMA_CH8_EN                                              (1 << 7)
#define XDMA_CH1_EN_WE                                           (1 << 8)
#define XDMA_CH2_EN_WE                                           (1 << 9)
#define XDMA_CH3_EN_WE                                           (1 << 10)
#define XDMA_CH4_EN_WE                                           (1 << 11)
#define XDMA_CH5_EN_WE                                           (1 << 12)
#define XDMA_CH6_EN_WE                                           (1 << 13)
#define XDMA_CH7_EN_WE                                           (1 << 14)
#define XDMA_CH8_EN_WE                                           (1 << 15)
#define XDMA_CH1_SUSP                                            (1 << 16)
#define XDMA_CH2_SUSP                                            (1 << 17)
#define XDMA_CH3_SUSP                                            (1 << 18)
#define XDMA_CH4_SUSP                                            (1 << 19)
#define XDMA_CH5_SUSP                                            (1 << 20)
#define XDMA_CH6_SUSP                                            (1 << 21)
#define XDMA_CH7_SUSP                                            (1 << 22)
#define XDMA_CH8_SUSP                                            (1 << 23)
#define XDMA_CH1_SUSP_WE                                         (1 << 24)
#define XDMA_CH2_SUSP_WE                                         (1 << 25)
#define XDMA_CH3_SUSP_WE                                         (1 << 26)
#define XDMA_CH4_SUSP_WE                                         (1 << 27)
#define XDMA_CH5_SUSP_WE                                         (1 << 28)
#define XDMA_CH6_SUSP_WE                                         (1 << 29)
#define XDMA_CH7_SUSP_WE                                         (1 << 30)
#define XDMA_CH8_SUSP_WE                                         (1 << 31)

// reg_1c
#define XDMA_CH1_ABORT                                           (1 << 0)
#define XDMA_CH2_ABORT                                           (1 << 1)
#define XDMA_CH3_ABORT                                           (1 << 2)
#define XDMA_CH4_ABORT                                           (1 << 3)
#define XDMA_CH5_ABORT                                           (1 << 4)
#define XDMA_CH6_ABORT                                           (1 << 5)
#define XDMA_CH7_ABORT                                           (1 << 6)
#define XDMA_CH8_ABORT                                           (1 << 7)
#define XDMA_CH1_ABORT_WE                                        (1 << 8)
#define XDMA_CH2_ABORT_WE                                        (1 << 9)
#define XDMA_CH3_ABORT_WE                                        (1 << 10)
#define XDMA_CH4_ABORT_WE                                        (1 << 11)
#define XDMA_CH5_ABORT_WE                                        (1 << 12)
#define XDMA_CH6_ABORT_WE                                        (1 << 13)
#define XDMA_CH7_ABORT_WE                                        (1 << 14)
#define XDMA_CH8_ABORT_WE                                        (1 << 15)

// reg_30
#define XDMA_CH1_INTSTAT                                         (1 << 0)
#define XDMA_CH2_INTSTAT                                         (1 << 1)
#define XDMA_CH3_INTSTAT                                         (1 << 2)
#define XDMA_CH4_INTSTAT                                         (1 << 3)
#define XDMA_CH5_INTSTAT                                         (1 << 4)
#define XDMA_CH6_INTSTAT                                         (1 << 5)
#define XDMA_CH7_INTSTAT                                         (1 << 6)
#define XDMA_CH8_INTSTAT                                         (1 << 7)
#define XDMA_RSVD_DMAC_INTSTATUSREG(n)                           (((n) & 0xFF) << 8)
#define XDMA_RSVD_DMAC_INTSTATUSREG_MASK                         (0xFF << 8)
#define XDMA_RSVD_DMAC_INTSTATUSREG_SHIFT                        (8)
#define XDMA_COMMONREG_INTSTAT                                   (1 << 16)

// reg_38
#define XDMA_CLEAR_SLVIF_COMMONREG_DEC_ERR_INTSTAT               (1 << 0)
#define XDMA_CLEAR_SLVIF_COMMONREG_WR2RO_ERR_INTSTAT             (1 << 1)
#define XDMA_CLEAR_SLVIF_COMMONREG_RD2WO_ERR_INTSTAT             (1 << 2)
#define XDMA_CLEAR_SLVIF_COMMONREG_WRONHOLD_ERR_INTSTAT          (1 << 3)
#define XDMA_RSVD_DMAC_COMMONREG_INTCLEARREG(n)                  (((n) & 0xF) << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTCLEARREG_MASK                (0xF << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTCLEARREG_SHIFT               (4)
#define XDMA_CLEAR_SLVIF_UNDEFINEDREG_DEC_ERR_INTSTAT            (1 << 8)

// reg_40
#define XDMA_ENABLE_SLVIF_COMMONREG_DEC_ERR_INTSTAT              (1 << 0)
#define XDMA_ENABLE_SLVIF_COMMONREG_WR2RO_ERR_INTSTAT            (1 << 1)
#define XDMA_ENABLE_SLVIF_COMMONREG_RD2WO_ERR_INTSTAT            (1 << 2)
#define XDMA_ENABLE_SLVIF_COMMONREG_WRONHOLD_ERR_INTSTAT         (1 << 3)
#define XDMA_RSVD_DMAC_COMMONREG_INTSTATUS_ENABLEREG(n)          (((n) & 0xF) << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTSTATUS_ENABLEREG_MASK        (0xF << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTSTATUS_ENABLEREG_SHIFT       (4)
#define XDMA_ENABLE_SLVIF_UNDEFINEDREG_DEC_ERR_INTSTAT           (1 << 8)

// reg_48
#define XDMA_ENABLE_SLVIF_COMMONREG_DEC_ERR_INTSIGNAL            (1 << 0)
#define XDMA_ENABLE_SLVIF_COMMONREG_WR2RO_ERR_INTSIGNAL          (1 << 1)
#define XDMA_ENABLE_SLVIF_COMMONREG_RD2WO_ERR_INTSIGNAL          (1 << 2)
#define XDMA_ENABLE_SLVIF_COMMONREG_WRONHOLD_ERR_INTSIGNAL       (1 << 3)
#define XDMA_RSVD_DMAC_COMMONREG_INTSIGNAL_ENABLEREG(n)          (((n) & 0xF) << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTSIGNAL_ENABLEREG_MASK        (0xF << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTSIGNAL_ENABLEREG_SHIFT       (4)
#define XDMA_ENABLE_SLVIF_UNDEFINEDREG_DEC_ERR_INTSIGNAL         (1 << 8)

// reg_50
#define XDMA_SLVIF_COMMONREG_DEC_ERR_INTSTAT                     (1 << 0)
#define XDMA_SLVIF_COMMONREG_WR2RO_ERR_INTSTAT                   (1 << 1)
#define XDMA_SLVIF_COMMONREG_RD2WO_ERR_INTSTAT                   (1 << 2)
#define XDMA_SLVIF_COMMONREG_WRONHOLD_ERR_INTSTAT                (1 << 3)
#define XDMA_RSVD_DMAC_COMMONREG_INTSTATUSREG(n)                 (((n) & 0xF) << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTSTATUSREG_MASK               (0xF << 4)
#define XDMA_RSVD_DMAC_COMMONREG_INTSTATUSREG_SHIFT              (4)
#define XDMA_SLVIF_UNDEFINEDREG_DEC_ERR_INTSTAT                  (1 << 8)

// reg_58
#define XDMA_DMAC_RST                                            (1 << 0)

// reg_60
#define XDMA_GBL_CSLP_EN                                         (1 << 0)
#define XDMA_CHNL_CSLP_EN                                        (1 << 1)
#define XDMA_SBIU_CSLP_EN                                        (1 << 2)
#define XDMA_MXIF_CSLP_EN                                        (1 << 3)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG(n)                        (((n) & 0xFFFFFFF) << 4)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_MASK                      (0xFFFFFFF << 4)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_SHIFT                     (4)

// reg_64
#define XDMA_GLCH_LPDLY(n)                                       (((n) & 0xF) << 0)
#define XDMA_GLCH_LPDLY_MASK                                     (0xF << 0)
#define XDMA_GLCH_LPDLY_SHIFT                                    (0)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_36TO39(n)                 (((n) & 0xF) << 4)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_36TO39_MASK               (0xF << 4)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_36TO39_SHIFT              (4)
#define XDMA_SBIU_LPDLY(n)                                       (((n) & 0xF) << 8)
#define XDMA_SBIU_LPDLY_MASK                                     (0xF << 8)
#define XDMA_SBIU_LPDLY_SHIFT                                    (8)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_45TO48(n)                 (((n) & 0xF) << 12)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_45TO48_MASK               (0xF << 12)
#define XDMA_RSVD_DMAC_LOWPOWER_CFGREG_45TO48_SHIFT              (12)
#define XDMA_MXIF_LPDLY(n)                                       (((n) & 0xF) << 16)
#define XDMA_MXIF_LPDLY_MASK                                     (0xF << 16)
#define XDMA_MXIF_LPDLY_SHIFT                                    (16)

// reg_100
#define XDMA_SAR(n)                                              (((n) & 0x8000000000000000) << 0)
#define XDMA_SAR_MASK                                            (0x8000000000000000 << 0)
#define XDMA_SAR_SHIFT                                           (0)

// reg_108
#define XDMA_DAR(n)                                              (((n) & 0x8000000000000000) << 0)
#define XDMA_DAR_MASK                                            (0x8000000000000000 << 0)
#define XDMA_DAR_SHIFT                                           (0)

// reg_110
#define XDMA_BLOCK_TS(n)                                         (((n) & 0x3FFFFF) << 0)
#define XDMA_BLOCK_TS_MASK                                       (0x3FFFFF << 0)
#define XDMA_BLOCK_TS_SHIFT                                      (0)

// reg_118
#define XDMA_SMS                                                 (1 << 0)
#define XDMA_RSVD_DMAC_CHX_CTL_1                                 (1 << 1)
#define XDMA_DMS                                                 (1 << 2)
#define XDMA_RSVD_DMAC_CHX_CTL_3                                 (1 << 3)
#define XDMA_SINC_DIS                                            (1 << 4)
#define XDMA_RSVD_DMAC_CHX_CTL_5                                 (1 << 5)
#define XDMA_DINC_DIS                                            (1 << 6)
#define XDMA_RSVD_DMAC_CHX_CTL_7                                 (1 << 7)
#define XDMA_SRC_TR_WIDTH(n)                                     (((n) & 0x7) << 8)
#define XDMA_SRC_TR_WIDTH_MASK                                   (0x7 << 8)
#define XDMA_SRC_TR_WIDTH_SHIFT                                  (8)
#define XDMA_DST_TR_WIDTH(n)                                     (((n) & 0x7) << 11)
#define XDMA_DST_TR_WIDTH_MASK                                   (0x7 << 11)
#define XDMA_DST_TR_WIDTH_SHIFT                                  (11)
#define XDMA_SRC_MSIZE(n)                                        (((n) & 0xF) << 14)
#define XDMA_SRC_MSIZE_MASK                                      (0xF << 14)
#define XDMA_SRC_MSIZE_SHIFT                                     (14)
#define XDMA_DST_MSIZE(n)                                        (((n) & 0xF) << 18)
#define XDMA_DST_MSIZE_MASK                                      (0xF << 18)
#define XDMA_DST_MSIZE_SHIFT                                     (18)
#define XDMA_AR_CACHE(n)                                         (((n) & 0xF) << 22)
#define XDMA_AR_CACHE_MASK                                       (0xF << 22)
#define XDMA_AR_CACHE_SHIFT                                      (22)
#define XDMA_AW_CACHE(n)                                         (((n) & 0xF) << 26)
#define XDMA_AW_CACHE_MASK                                       (0xF << 26)
#define XDMA_AW_CACHE_SHIFT                                      (26)
#define XDMA_NONPOSTED_LASTWRITE_EN                              (1 << 30)
#define XDMA_RSVD_DMAC_CHX_CTL_31                                (1 << 31)

// reg_11c
#define XDMA_AR_PROT(n)                                          (((n) & 0x7) << 0)
#define XDMA_AR_PROT_MASK                                        (0x7 << 0)
#define XDMA_AR_PROT_SHIFT                                       (0)
#define XDMA_AW_PROT(n)                                          (((n) & 0x7) << 3)
#define XDMA_AW_PROT_MASK                                        (0x7 << 3)
#define XDMA_AW_PROT_SHIFT                                       (3)
#define XDMA_ARLEN_EN                                            (1 << 6)
#define XDMA_ARLEN(n)                                            (((n) & 0xFF) << 7)
#define XDMA_ARLEN_MASK                                          (0xFF << 7)
#define XDMA_ARLEN_SHIFT                                         (7)
#define XDMA_AWLEN_EN                                            (1 << 15)
#define XDMA_AWLEN(n)                                            (((n) & 0xFF) << 16)
#define XDMA_AWLEN_MASK                                          (0xFF << 16)
#define XDMA_AWLEN_SHIFT                                         (16)
#define XDMA_SRC_STAT_EN                                         (1 << 24)
#define XDMA_DST_STAT_EN                                         (1 << 25)
#define XDMA_IOC_BLKTFR                                          (1 << 26)
#define XDMA_RSVD_DMAC_CHX_CTL_59TO61(n)                         (((n) & 0x7) << 27)
#define XDMA_RSVD_DMAC_CHX_CTL_59TO61_MASK                       (0x7 << 27)
#define XDMA_RSVD_DMAC_CHX_CTL_59TO61_SHIFT                      (27)
#define XDMA_SHADOWREG_OR_LLI_LAST                               (1 << 30)
#define XDMA_SHADOWREG_OR_LLI_VALID                              (1 << 31)

// reg_120
#define XDMA_SRC_MULTBLK_TYPE(n)                                 (((n) & 0x3) << 0)
#define XDMA_SRC_MULTBLK_TYPE_MASK                               (0x3 << 0)
#define XDMA_SRC_MULTBLK_TYPE_SHIFT                              (0)
#define XDMA_DST_MULTBLK_TYPE(n)                                 (((n) & 0x3) << 2)
#define XDMA_DST_MULTBLK_TYPE_MASK                               (0x3 << 2)
#define XDMA_DST_MULTBLK_TYPE_SHIFT                              (2)
#define XDMA_RSVD_DMAC_CHX_CFG_4TO17(n)                          (((n) & 0x3FFF) << 4)
#define XDMA_RSVD_DMAC_CHX_CFG_4TO17_MASK                        (0x3FFF << 4)
#define XDMA_RSVD_DMAC_CHX_CFG_4TO17_SHIFT                       (4)
#define XDMA_RD_UID(n)                                           (((n) & 0xF) << 18)
#define XDMA_RD_UID_MASK                                         (0xF << 18)
#define XDMA_RD_UID_SHIFT                                        (18)
#define XDMA_RSVD_DMAC_CHX_CFG_22TO24(n)                         (((n) & 0x7) << 22)
#define XDMA_RSVD_DMAC_CHX_CFG_22TO24_MASK                       (0x7 << 22)
#define XDMA_RSVD_DMAC_CHX_CFG_22TO24_SHIFT                      (22)
#define XDMA_WR_UID(n)                                           (((n) & 0xF) << 25)
#define XDMA_WR_UID_MASK                                         (0xF << 25)
#define XDMA_WR_UID_SHIFT                                        (25)
#define XDMA_RSVD_DMAC_CHX_CFG_29TO31(n)                         (((n) & 0x7) << 29)
#define XDMA_RSVD_DMAC_CHX_CFG_29TO31_MASK                       (0x7 << 29)
#define XDMA_RSVD_DMAC_CHX_CFG_29TO31_SHIFT                      (29)

// reg_124
#define XDMA_TT_FC(n)                                            (((n) & 0x7) << 0)
#define XDMA_TT_FC_MASK                                          (0x7 << 0)
#define XDMA_TT_FC_SHIFT                                         (0)
#define XDMA_HS_SEL_SRC                                          (1 << 3)
#define XDMA_HS_SEL_DST                                          (1 << 4)
#define XDMA_SRC_HWHS_POL                                        (1 << 5)
#define XDMA_DST_HWHS_POL                                        (1 << 6)
#define XDMA_SRC_PER(n)                                          (((n) & 0xF) << 7)
#define XDMA_SRC_PER_MASK                                        (0xF << 7)
#define XDMA_SRC_PER_SHIFT                                       (7)
#define XDMA_RSVD_DMAC_CHX_CFG_43                                (1 << 11)
#define XDMA_DST_PER(n)                                          (((n) & 0xF) << 12)
#define XDMA_DST_PER_MASK                                        (0xF << 12)
#define XDMA_DST_PER_SHIFT                                       (12)
#define XDMA_RSVD_DMAC_CHX_CFG_48                                (1 << 16)
#define XDMA_CH_PRIOR(n)                                         (((n) & 0x7) << 17)
#define XDMA_CH_PRIOR_MASK                                       (0x7 << 17)
#define XDMA_CH_PRIOR_SHIFT                                      (17)
#define XDMA_LOCK_CH                                             (1 << 20)
#define XDMA_LOCK_CH_L(n)                                        (((n) & 0x3) << 21)
#define XDMA_LOCK_CH_L_MASK                                      (0x3 << 21)
#define XDMA_LOCK_CH_L_SHIFT                                     (21)
#define XDMA_SRC_OSR_LMT(n)                                      (((n) & 0xF) << 23)
#define XDMA_SRC_OSR_LMT_MASK                                    (0xF << 23)
#define XDMA_SRC_OSR_LMT_SHIFT                                   (23)
#define XDMA_DST_OSR_LMT(n)                                      (((n) & 0xF) << 27)
#define XDMA_DST_OSR_LMT_MASK                                    (0xF << 27)
#define XDMA_DST_OSR_LMT_SHIFT                                   (27)

// reg_128
#define XDMA_LMS                                                 (1 << 0)
#define XDMA_LOC_ALIGN_MODE                                      (1 << 1)
#define XDMA_LOC_L(n)                                            (((n) & 0x3FFFFFFF) << 2)
#define XDMA_LOC_L_MASK                                          (0x3FFFFFFF << 2)
#define XDMA_LOC_L_SHIFT                                         (2)

// reg_12c
#define XDMA_LOC_H(n)                                            (((n) & 0xFFFFFFFF) << 0)
#define XDMA_LOC_H_MASK                                          (0xFFFFFFFF << 0)
#define XDMA_LOC_H_SHIFT                                         (0)

// reg_130
#define XDMA_CMPLTD_BLK_TFR_SIZE(n)                              (((n) & 0x3FFFFF) << 0)
#define XDMA_CMPLTD_BLK_TFR_SIZE_MASK                            (0x3FFFFF << 0)
#define XDMA_CMPLTD_BLK_TFR_SIZE_SHIFT                           (0)
#define XDMA_RSVD_DMAC_CHX_STATUSREG_22TO31(n)                   (((n) & 0x3FF) << 22)
#define XDMA_RSVD_DMAC_CHX_STATUSREG_22TO31_MASK                 (0x3FF << 22)
#define XDMA_RSVD_DMAC_CHX_STATUSREG_22TO31_SHIFT                (22)

// reg_134
#define XDMA_DATA_LEFT_IN_FIFO(n)                                (((n) & 0x7FFF) << 0)
#define XDMA_DATA_LEFT_IN_FIFO_MASK                              (0x7FFF << 0)
#define XDMA_DATA_LEFT_IN_FIFO_SHIFT                             (0)

// reg_138
#define XDMA_SWHS_REQ_SRC                                        (1 << 0)
#define XDMA_SWHS_REQ_SRC_WE                                     (1 << 1)
#define XDMA_SWHS_SGLREQ_SRC                                     (1 << 2)
#define XDMA_SWHS_SGLREQ_SRC_WE                                  (1 << 3)
#define XDMA_SWHS_LST_SRC                                        (1 << 4)
#define XDMA_SWHS_LST_SRC_WE                                     (1 << 5)

// reg_140
#define XDMA_SWHS_REQ_DST                                        (1 << 0)
#define XDMA_SWHS_REQ_DST_WE                                     (1 << 1)
#define XDMA_SWHS_SGLREQ_DST                                     (1 << 2)
#define XDMA_SWHS_SGLREQ_DST_WE                                  (1 << 3)
#define XDMA_SWHS_LST_DST                                        (1 << 4)
#define XDMA_SWHS_LST_DST_WE                                     (1 << 5)

// reg_148
#define XDMA_BLK_TFR_RESUMEREQ                                   (1 << 0)

// reg_150
#define XDMA_AXI_READ_ID_SUFFIX                                  (1 << 0)
#define XDMA_RSVD_DMAC_CHX_AXI_IDREG_IDW_L2NCM1TO31(n)           (((n) & 0x7FFF) << 1)
#define XDMA_RSVD_DMAC_CHX_AXI_IDREG_IDW_L2NCM1TO31_MASK         (0x7FFF << 1)
#define XDMA_RSVD_DMAC_CHX_AXI_IDREG_IDW_L2NCM1TO31_SHIFT        (1)
#define XDMA_AXI_WRITE_ID_SUFFIX                                 (1 << 16)
#define XDMA_RSVD_DMAC_CHX_AXI_IDREG_IDW_L2NCM32TO63(n)          (((n) & 0x7FFF) << 17)
#define XDMA_RSVD_DMAC_CHX_AXI_IDREG_IDW_L2NCM32TO63_MASK        (0x7FFF << 17)
#define XDMA_RSVD_DMAC_CHX_AXI_IDREG_IDW_L2NCM32TO63_SHIFT       (17)

// reg_158
#define XDMA_AXI_AWQOS(n)                                        (((n) & 0xF) << 0)
#define XDMA_AXI_AWQOS_MASK                                      (0xF << 0)
#define XDMA_AXI_AWQOS_SHIFT                                     (0)
#define XDMA_AXI_ARQOS(n)                                        (((n) & 0xF) << 4)
#define XDMA_AXI_ARQOS_MASK                                      (0xF << 4)
#define XDMA_AXI_ARQOS_SHIFT                                     (4)

// reg_160
#define XDMA_SSTAT(n)                                            (((n) & 0xFFFFFFFF) << 16)
#define XDMA_SSTAT_MASK                                          (0xFFFFFFFF << 16)
#define XDMA_SSTAT_SHIFT                                         (16)

// reg_168
#define XDMA_DSTAT(n)                                            (((n) & 0xFFFFFFFF) << 0)
#define XDMA_DSTAT_MASK                                          (0xFFFFFFFF << 0)
#define XDMA_DSTAT_SHIFT                                         (0)

// reg_170
#define XDMA_SSTATAR(n)                                          (((n) & 0xFFFFFFFFFFFFFFFF) << 0)
#define XDMA_SSTATAR_MASK                                        (0xFFFFFFFFFFFFFFFF << 0)
#define XDMA_SSTATAR_SHIFT                                       (0)

// reg_178
#define XDMA_DSTATAR(n)                                          (((n) & 0xFFFFFFFFFFFFFFFF) << 0)
#define XDMA_DSTATAR_MASK                                        (0xFFFFFFFFFFFFFFFF << 0)
#define XDMA_DSTATAR_SHIFT                                       (0)

// reg_180
#define XDMA_ENABLE_BLOCK_TFR_DONE_INTSTAT                       (1 << 0)
#define XDMA_ENABLE_DMA_TFR_DONE_INTSTAT                         (1 << 1)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_2                 (1 << 2)
#define XDMA_ENABLE_SRC_TRANSCOMP_INTSTAT                        (1 << 3)
#define XDMA_ENABLE_DST_TRANSCOMP_INTSTAT                        (1 << 4)
#define XDMA_ENABLE_SRC_DEC_ERR_INTSTAT                          (1 << 5)
#define XDMA_ENABLE_DST_DEC_ERR_INTSTAT                          (1 << 6)
#define XDMA_ENABLE_SRC_SLV_ERR_INTSTAT                          (1 << 7)
#define XDMA_ENABLE_DST_SLV_ERR_INTSTAT                          (1 << 8)
#define XDMA_ENABLE_LLI_RD_DEC_ERR_INTSTAT                       (1 << 9)
#define XDMA_ENABLE_LLI_WR_DEC_ERR_INTSTAT                       (1 << 10)
#define XDMA_ENABLE_LLI_RD_SLV_ERR_INTSTAT                       (1 << 11)
#define XDMA_ENABLE_LLI_WR_SLV_ERR_INTSTAT                       (1 << 12)
#define XDMA_ENABLE_SHADOWREG_OR_LLI_INVALID_ERR_INTSTAT         (1 << 13)
#define XDMA_ENABLE_SLVIF_MULTIBLKTYPE_ERR_INTSTAT               (1 << 14)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_15                (1 << 15)
#define XDMA_ENABLE_SLVIF_DEC_ERR_INTSTAT                        (1 << 16)
#define XDMA_ENABLE_SLVIF_WR2RO_ERR_INTSTAT                      (1 << 17)
#define XDMA_ENABLE_SLVIF_RD2RWO_ERR_INTSTAT                     (1 << 18)
#define XDMA_ENABLE_SLVIF_WRONCHEN_ERR_INTSTAT                   (1 << 19)
#define XDMA_ENABLE_SLVIF_SHADOWREG_WRON_VALID_ERR_INTSTAT       (1 << 20)
#define XDMA_ENABLE_SLVIF_WRONHOLD_ERR_INTSTAT                   (1 << 21)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_22TO24(n)         (((n) & 0x7) << 22)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_22TO24_MASK       (0x7 << 22)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_22TO24_SHIFT      (22)
#define XDMA_ENABLE_SLVIF_WRPARITY_ERR_INTSTAT                   (1 << 25)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_26                (1 << 26)
#define XDMA_ENABLE_CH_LOCK_CLEARED_INTSTAT                      (1 << 27)
#define XDMA_ENABLE_CH_SRC_SUSPENDED_INTSTAT                     (1 << 28)
#define XDMA_ENABLE_CH_SUSPENDED_INTSTAT                         (1 << 29)
#define XDMA_ENABLE_CH_DISABLED_INTSTAT                          (1 << 30)
#define XDMA_ENABLE_CH_ABORTED_INTSTAT                           (1 << 31)

// reg_184
#define XDMA_ENABLE_ECC_PROT_CHMEM_CORRERR_INTSTAT               (1 << 0)
#define XDMA_ENABLE_ECC_PROT_CHMEM_UNCORRERR_INTSTAT             (1 << 1)
#define XDMA_ENABLE_ECC_PROT_UIDMEM_CORRERR_INTSTAT              (1 << 2)
#define XDMA_ENABLE_ECC_PROT_UIDMEM_UNCORRERR_INTSTAT            (1 << 3)

// reg_188
#define XDMA_BLOCK_TFR_DONE_INTSTAT                              (1 << 0)
#define XDMA_DMA_TFR_DONE_INTSTAT                                (1 << 1)
#define XDMA_RSVD_DMAC_CHX_INTSTATUSREG_2                        (1 << 2)
#define XDMA_SRC_TRANSCOMP_INTSTAT                               (1 << 3)
#define XDMA_DST_TRANSCOMP_INTSTAT                               (1 << 4)
#define XDMA_SRC_DEC_ERR_INTSTAT                                 (1 << 5)
#define XDMA_DST_DEC_ERR_INTSTAT                                 (1 << 6)
#define XDMA_SRC_SLV_ERR_INTSTAT                                 (1 << 7)
#define XDMA_DST_SLV_ERR_INTSTAT                                 (1 << 8)
#define XDMA_LLI_RD_DEC_ERR_INTSTAT                              (1 << 9)
#define XDMA_LLI_WR_DEC_ERR_INTSTAT                              (1 << 10)
#define XDMA_LLI_RD_SLV_ERR_INTSTAT                              (1 << 11)
#define XDMA_LLI_WR_SLV_ERR_INTSTAT                              (1 << 12)
#define XDMA_SHADOWREG_OR_LLI_INVALID_ERR_INTSTAT                (1 << 13)
#define XDMA_SLVIF_MULTIBLKTYPE_ERR_INTSTAT                      (1 << 14)
#define XDMA_RSVD_DMAC_CHX_INTSTATUSREG_15                       (1 << 15)
#define XDMA_SLVIF_DEC_ERR_INTSTAT                               (1 << 16)
#define XDMA_SLVIF_WR2RO_ERR_INTSTAT                             (1 << 17)
#define XDMA_SLVIF_RD2RWO_ERR_INTSTAT                            (1 << 18)
#define XDMA_SLVIF_WRONCHEN_ERR_INTSTAT                          (1 << 19)
#define XDMA_SLVIF_SHADOWREG_WRON_VALID_ERR_INTSTAT              (1 << 20)
#define XDMA_SLVIF_WRONHOLD_ERR_INTSTAT                          (1 << 21)
#define XDMA_RSVD_DMAC_CHX_INTSTATUSREG_22TO24(n)                (((n) & 0x7) << 22)
#define XDMA_RSVD_DMAC_CHX_INTSTATUSREG_22TO24_MASK              (0x7 << 22)
#define XDMA_RSVD_DMAC_CHX_INTSTATUSREG_22TO24_SHIFT             (22)
#define XDMA_SLVIF_WRPARITY_ERR_INTSTAT                          (1 << 25)
#define XDMA_RSVD_DMAC_CHX_INTSTATUSREG_26                       (1 << 26)
#define XDMA_CH_LOCK_CLEARED_INTSTAT                             (1 << 27)
#define XDMA_CH_SRC_SUSPENDED_INTSTAT                            (1 << 28)
#define XDMA_CH_SUSPENDED_INTSTAT                                (1 << 29)
#define XDMA_CH_DISABLED_INTSTAT                                 (1 << 30)
#define XDMA_CH_ABORTED_INTSTAT                                  (1 << 31)

// reg_18c
#define XDMA_ECC_PROT_CHMEM_CORRERR_INTSTAT                      (1 << 0)
#define XDMA_ECC_PROT_CHMEM_UNCORRERR_INTSTAT                    (1 << 1)
#define XDMA_ECC_PROT_UIDMEM_CORRERR_INTSTAT                     (1 << 2)
#define XDMA_ECC_PROT_UIDMEM_UNCORRERR_INTSTAT                   (1 << 3)

// reg_190
#define XDMA_ENABLE_BLOCK_TFR_DONE_INTSIGNAL                     (1 << 0)
#define XDMA_ENABLE_DMA_TFR_DONE_INTSIGNAL                       (1 << 1)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_2                 (1 << 2)
#define XDMA_ENABLE_SRC_TRANSCOMP_INTSIGNAL                      (1 << 3)
#define XDMA_ENABLE_DST_TRANSCOMP_INTSIGNAL                      (1 << 4)
#define XDMA_ENABLE_SRC_DEC_ERR_INTSIGNAL                        (1 << 5)
#define XDMA_ENABLE_DST_DEC_ERR_INTSIGNAL                        (1 << 6)
#define XDMA_ENABLE_SRC_SLV_ERR_INTSIGNAL                        (1 << 7)
#define XDMA_ENABLE_DST_SLV_ERR_INTSIGNAL                        (1 << 8)
#define XDMA_ENABLE_LLI_RD_DEC_ERR_INTSIGNAL                     (1 << 9)
#define XDMA_ENABLE_LLI_WR_DEC_ERR_INTSIGNAL                     (1 << 10)
#define XDMA_ENABLE_LLI_RD_SLV_ERR_INTSIGNAL                     (1 << 11)
#define XDMA_ENABLE_LLI_WR_SLV_ERR_INTSIGNAL                     (1 << 12)
#define XDMA_ENABLE_SHADOWREG_OR_LLI_INVALID_ERR_INTSIGNAL       (1 << 13)
#define XDMA_ENABLE_SLVIF_MULTIBLKTYPE_ERR_INTSIGNAL             (1 << 14)
#define XDMA_RSVD_DMAC_CHX_INTSTATUS_ENABLEREG_15                (1 << 15)
#define XDMA_ENABLE_SLVIF_DEC_ERR_INTSIGNAL                      (1 << 16)
#define XDMA_ENABLE_SLVIF_WR2RO_ERR_INTSIGNAL                    (1 << 17)
#define XDMA_ENABLE_SLVIF_RD2RWO_ERR_INTSIGNAL                   (1 << 18)
#define XDMA_ENABLE_SLVIF_WRONCHEN_ERR_INTSIGNAL                 (1 << 19)
#define XDMA_ENABLE_SLVIF_SHADOWREG_WRON_VALID_ERR_INTSIGNAL     (1 << 20)
#define XDMA_ENABLE_SLVIF_WRONHOLD_ERR_INTSIGNAL                 (1 << 21)
#define XDMA_RSVD_DMAC_CHX_INTSIGNAL_ENABLEREG_22TO24(n)         (((n) & 0x7) << 22)
#define XDMA_RSVD_DMAC_CHX_INTSIGNAL_ENABLEREG_22TO24_MASK       (0x7 << 22)
#define XDMA_RSVD_DMAC_CHX_INTSIGNAL_ENABLEREG_22TO24_SHIFT      (22)
#define XDMA_ENABLE_SLVIF_WRPARITY_ERR_INTSIGNAL                 (1 << 25)
#define XDMA_RSVD_DMAC_CHX_INTSIGNAL_ENABLEREG_26                (1 << 26)
#define XDMA_ENABLE_CH_LOCK_CLEARED_INTSIGNAL                    (1 << 27)
#define XDMA_ENABLE_CH_SRC_SUSPENDED_INTSIGNAL                   (1 << 28)
#define XDMA_ENABLE_CH_SUSPENDED_INTSIGNAL                       (1 << 29)
#define XDMA_ENABLE_CH_DISABLED_INTSIGNAL                        (1 << 30)
#define XDMA_ENABLE_CH_ABORTED_INTSIGNAL                         (1 << 31)

// reg_194
#define XDMA_ENABLE_ECC_PROT_CHMEM_CORRERR_INTSIGNAL             (1 << 0)
#define XDMA_ENABLE_ECC_PROT_CHMEM_UNCORRERR_INTSIGNAL           (1 << 1)
#define XDMA_ENABLE_ECC_PROT_UIDMEM_CORRERR_INTSIGNAL            (1 << 2)
#define XDMA_ENABLE_ECC_PROT_UIDMEM_UNCORRERR_INTSIGNAL          (1 << 3)

// reg_198
#define XDMA_CLEAR_BLOCK_TFR_DONE_INTSTAT                        (1 << 0)
#define XDMA_CLEAR_DMA_TFR_DONE_INTSTAT                          (1 << 1)
#define XDMA_RSVD_DMAC_CHX_INTCLEARREG_2                         (1 << 2)
#define XDMA_CLEAR_SRC_TRANSCOMP_INTSTAT                         (1 << 3)
#define XDMA_CLEAR_DST_TRANSCOMP_INTSTAT                         (1 << 4)
#define XDMA_CLEAR_SRC_DEC_ERR_INTSTAT                           (1 << 5)
#define XDMA_CLEAR_DST_DEC_ERR_INTSTAT                           (1 << 6)
#define XDMA_CLEAR_SRC_SLV_ERR_INTSTAT                           (1 << 7)
#define XDMA_CLEAR_DST_SLV_ERR_INTSTAT                           (1 << 8)
#define XDMA_CLEAR_LLI_RD_DEC_ERR_INTSTAT                        (1 << 9)
#define XDMA_CLEAR_LLI_WR_DEC_ERR_INTSTAT                        (1 << 10)
#define XDMA_CLEAR_LLI_RD_SLV_ERR_INTSTAT                        (1 << 11)
#define XDMA_CLEAR_LLI_WR_SLV_ERR_INTSTAT                        (1 << 12)
#define XDMA_CLEAR_SHADOWREG_OR_LLI_INVALID_ERR_INTSTAT          (1 << 13)
#define XDMA_CLEAR_SLVIF_MULTIBLKTYPE_ERR_INTSTAT                (1 << 14)
#define XDMA_RSVD_DMAC_CHX_INTCLEARREG_15                        (1 << 15)
#define XDMA_CLEAR_SLVIF_DEC_ERR_INTSTAT                         (1 << 16)
#define XDMA_CLEAR_SLVIF_WR2RO_ERR_INTSTAT                       (1 << 17)
#define XDMA_CLEAR_SLVIF_RD2RWO_ERR_INTSTAT                      (1 << 18)
#define XDMA_CLEAR_SLVIF_WRONCHEN_ERR_INTSTAT                    (1 << 19)
#define XDMA_CLEAR_SLVIF_SHADOWREG_WRON_VALID_ERR_INTSTAT        (1 << 20)
#define XDMA_CLEAR_SLVIF_WRONHOLD_ERR_INTSTAT                    (1 << 21)
#define XDMA_RSVD_DMAC_CHX_INTCLEARREG_22TO24(n)                 (((n) & 0x7) << 22)
#define XDMA_RSVD_DMAC_CHX_INTCLEARREG_22TO24_MASK               (0x7 << 22)
#define XDMA_RSVD_DMAC_CHX_INTCLEARREG_22TO24_SHIFT              (22)
#define XDMA_CLEAR_SLVIF_WRPARITY_ERR_INTSTAT                    (1 << 25)
#define XDMA_RSVD_DMAC_CHX_INTCLEARREG_26                        (1 << 26)
#define XDMA_CLEAR_CH_LOCK_CLEARED_INTSTAT                       (1 << 27)
#define XDMA_CLEAR_CH_SRC_SUSPENDED_INTSTAT                      (1 << 28)
#define XDMA_CLEAR_CH_SUSPENDED_INTSTAT                          (1 << 29)
#define XDMA_CLEAR_CH_DISABLED_INTSTAT                           (1 << 30)
#define XDMA_CLEAR_CH_ABORTED_INTSTAT                            (1 << 31)

// reg_19c
#define XDMA_CLEAR_ECC_PROT_CHMEM_CORRERR_INTSTAT                (1 << 0)
#define XDMA_CLEAR_ECC_PROT_CHMEM_UNCORRERR_INTSTAT              (1 << 1)
#define XDMA_CLEAR_ECC_PROT_UIDMEM_CORRERR_INTSTAT               (1 << 2)
#define XDMA_CLEAR_ECC_PROT_UIDMEM_UNCORRERR_INTSTAT             (1 << 3)

//reg_1a0
#define XDMA_CH_LLI_PORT_RD(n)                                   (((n) & 0x7) << 0)
#define XDMA_CH_LLI_PORT_RD_MASK                                 (0x7 << 0)
#define XDMA_CH_LLI_PORT_RD_SHIFT                                (0)

#define XDMA_CH_LLI_CACHE_RD(n)                                  (((n) & 0xF) << 3)
#define XDMA_CH_LLI_CACHE_RD_MASK                                (0xF << 3)
#define XDMA_CH_LLI_CACHE_RD_SHIFT                               (3)

#endif
