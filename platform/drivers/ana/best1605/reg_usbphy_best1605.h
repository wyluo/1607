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
#ifndef __REG_USBPHY_BEST1605_H__
#define __REG_USBPHY_BEST1605_H__

#include "plat_types.h"

enum USBPHY_REG_T {
    USBPHY_REG_00   = 0x00,
    USBPHY_REG_01,
    USBPHY_REG_02,
    USBPHY_REG_03,
    USBPHY_REG_04,
    USBPHY_REG_05,
    USBPHY_REG_06,
    USBPHY_REG_07,
    USBPHY_REG_08,
    USBPHY_REG_09,
    USBPHY_REG_0A,
    USBPHY_REG_0B,
    USBPHY_REG_0C,
    USBPHY_REG_0D,
    USBPHY_REG_0E,
    USBPHY_REG_0F,
    USBPHY_REG_10,
    USBPHY_REG_11,
    USBPHY_REG_12,
    USBPHY_REG_13,
    USBPHY_REG_14,
    USBPHY_REG_15,
    USBPHY_REG_16,
    USBPHY_REG_17,
    USBPHY_REG_18,
    USBPHY_REG_19,
    USBPHY_REG_1A,
    USBPHY_REG_1B,

    USBPHY_REG_20   = 0x20,
    USBPHY_REG_21,
    USBPHY_REG_22,
    USBPHY_REG_23,
    USBPHY_REG_24,
    USBPHY_REG_25,

    USBPHY_REG_30   = 0x30,
    USBPHY_REG_31,
    USBPHY_REG_32,
    USBPHY_REG_33,
    USBPHY_REG_34,
    USBPHY_REG_35,
    USBPHY_REG_36,
    USBPHY_REG_37,
    USBPHY_REG_38,
    USBPHY_REG_39,
    USBPHY_REG_3A,

    USBPHY_REG_41   = 0x41,
    USBPHY_REG_42,
    USBPHY_REG_43,
    USBPHY_REG_44,
    USBPHY_REG_45,

    USBPHY_REG_71   = 0x71,
    USBPHY_REG_85   = 0x85,
    USBPHY_REG_87   = 0x87,
    USBPHY_REG_88   = 0x88,
    USBPHY_REG_89   = 0x89,
    USBPHY_REG_8A   = 0x8A,
    USBPHY_REG_8B   = 0x8B,
    USBPHY_REG_90   = 0x90,
    USBPHY_REG_93   = 0x93,
    USBPHY_REG_95   = 0x95,
    USBPHY_REG_96   = 0x96,
    USBPHY_REG_9A   = 0x9A,
};

// REG_00
#define REVID_SHIFT                         0
#define REVID_MASK                          (0xF << REVID_SHIFT)
#define REVID(n)                            BITFIELD_VAL(REVID, n)
#define CHIPID_SHIFT                        4
#define CHIPID_MASK                         (0xFFF << CHIPID_SHIFT)
#define CHIPID(n)                           BITFIELD_VAL(CHIPID, n)

// REG_01
#define CFG_ANAPHY_RESETN                   (1 << 0)
#define CFG_CKCDR_EN                        (1 << 1)
#define CFG_CKPLL_EN                        (1 << 2)
#define CFG_EN_CLKMAC                       (1 << 3)
#define CFG_POL_CDRCLK                      (1 << 4)
#define CFG_RESETN_MAC                      (1 << 5)
#define CFG_RESETNCDR                       (1 << 6)
#define CFG_RESETNPLL                       (1 << 7)
#define CFG_BYPASS_CDR_ENDRESETN            (1 << 8)
#define CFG_INTR_EN_ALL                     (1 << 9)
#define CFG_LOW_SPEED_MODE                  (1 << 10)
#define CFG_POL_CLKPLL                      (1 << 11)
#define CFG_BYPASS_RDY                      (1 << 12)
#define CFG_MODE_HS_LINES_TX                (1 << 13)
#define CFG_MODE_FS_LINES_TX                (1 << 14)
#define CFG_ENUM_MODE                       (1 << 15)

// REG_02
#define CFG_TARGET_SYNC_TOUT_SHIFT          0
#define CFG_TARGET_SYNC_TOUT_MASK           (0xF << CFG_TARGET_SYNC_TOUT_SHIFT)
#define CFG_TARGET_SYNC_TOUT(n)             BITFIELD_VAL(CFG_TARGET_SYNC_TOUT, n)
#define CFG_BYPASS_SQL_VALID                (1 << 6)
#define CFG_EN_SYNCTOUT                     (1 << 7)
#define CFG_FORCERX                         (1 << 8)
#define CFG_RXRESET                         (1 << 9)
#define CFG_EBUF_THRD_SHIFT                 10
#define CFG_EBUF_THRD_MASK                  (0x1F << CFG_EBUF_THRD_SHIFT)
#define CFG_EBUF_THRD(n)                    BITFIELD_VAL(CFG_EBUF_THRD, n)
#define CFG_EOP_MODE_RX                     (1 << 15)

// REG_03
#define CFG_TARGET_TAIL_SHIFT               0
#define CFG_TARGET_TAIL_MASK                (0xFF << CFG_TARGET_TAIL_SHIFT)
#define CFG_TARGET_TAIL(n)                  BITFIELD_VAL(CFG_TARGET_TAIL, n)
#define CFG_TXPATTERN_SHIFT                 8
#define CFG_TXPATTERN_MASK                  (0xFF << CFG_TXPATTERN_SHIFT)
#define CFG_TXPATTERN(n)                    BITFIELD_VAL(CFG_TXPATTERN, n)

// REG_04
#define CFG_EN_HSTSOF                       (1 << 0)
#define CFG_FORCETX                         (1 << 1)
#define CFG_MODE_BITEN                      (1 << 2)
#define CFG_TXSTATE_RESET                   (1 << 3)
#define CFG_EMPTY_DLY_SEL_SHIFT             4
#define CFG_EMPTY_DLY_SEL_MASK              (0x7 << CFG_EMPTY_DLY_SEL_SHIFT)
#define CFG_EMPTY_DLY_SEL(n)                BITFIELD_VAL(CFG_EMPTY_DLY_SEL, n)
#define CFG_LINESTATE_CTL_REG               (1 << 7)
#define CFG_TP_SEL_SHIFT                    8
#define CFG_TP_SEL_MASK                     (0xFF << CFG_TP_SEL_SHIFT)
#define CFG_TP_SEL(n)                       BITFIELD_VAL(CFG_TP_SEL, n)

// REG_05
#define CFG_ADP_PRB                         (1 << 0)
#define CFG_ADP_SNS                         (1 << 1)
#define CFG_RID_A                           (1 << 2)
#define CFG_RID_B                           (1 << 3)
#define CFG_RID_C                           (1 << 4)
#define CFG_RID_FLOAT                       (1 << 5)
#define CFG_RID_GND                         (1 << 6)
#define CFG_UTMIOTG_AVALID                  (1 << 7)
#define CFG_UTMISRP_BVALID                  (1 << 8)
#define CFG_UTMIOTG_VBUSVALID               (1 << 9)
#define CFG_UTMISRP_SESSEND                 (1 << 10)
#define CFG_SEL_SYNCPATTERN_SHIFT           11
#define CFG_SEL_SYNCPATTERN_MASK            (0x7 << CFG_SEL_SYNCPATTERN_SHIFT)
#define CFG_SEL_SYNCPATTERN(n)              BITFIELD_VAL(CFG_SEL_SYNCPATTERN, n)
#define CFG_EN_SAMP                         (1 << 14)
#define CFG_USB_HOST_CHIRP_SEL              (1 << 15)

// REG_06
#define CFG_HS_SRC_SEL                      (1 << 0)
#define CFG_HS_TX_EN                        (1 << 1)
#define CFG_CHIRP_EN                        (1 << 2)
#define CFG_HS_MODE                         (1 << 3)
#define CFG_EN_RHS                          (1 << 4)
#define CFG_HS_DRV_SEL_SHIFT                5
#define CFG_HS_DRV_SEL_MASK                 (0xF << CFG_HS_DRV_SEL_SHIFT)
#define CFG_HS_DRV_SEL(n)                   BITFIELD_VAL(CFG_HS_DRV_SEL, n)
#define CFG_RHS_TRIM_SHIFT                  9
#define CFG_RHS_TRIM_MASK                   (0xF << CFG_RHS_TRIM_SHIFT)
#define CFG_RHS_TRIM(n)                     BITFIELD_VAL(CFG_RHS_TRIM, n)
#define CFG_HS_RCV_PU                       (1 << 13)
#define CFG_EN_HOLD_LAST                    (1 << 14)
#define CFG_EN_HS_S2P                       (1 << 15)

// REG_07
#define CFG_RST_INTP                        (1 << 0)
#define CFG_EN_ZPS                          (1 << 1)
#define CFG_RES_GN_SHIFT                    2
#define CFG_RES_GN_MASK                     (0xF << CFG_RES_GN_SHIFT)
#define CFG_RES_GN(n)                       BITFIELD_VAL(CFG_RES_GN, n)
#define CFG_ISEL_RCV_SHIFT                  6
#define CFG_ISEL_RCV_MASK                   (0x7 << CFG_ISEL_RCV_SHIFT)
#define CFG_ISEL_RCV(n)                     BITFIELD_VAL(CFG_ISEL_RCV, n)
#define CFG_ISEL_SQ_SHIFT                   9
#define CFG_ISEL_SQ_MASK                    (0x7 << CFG_ISEL_SQ_SHIFT)
#define CFG_ISEL_SQ(n)                      BITFIELD_VAL(CFG_ISEL_SQ, n)
#define CFG_INT_FLT_SHIFT                   12
#define CFG_INT_FLT_MASK                    (0x3 << CFG_INT_FLT_SHIFT)
#define CFG_INT_FLT(n)                      BITFIELD_VAL(CFG_INT_FLT, n)
#define CFG_PI_GN_SHIFT                     14
#define CFG_PI_GN_MASK                      (0x3 << CFG_PI_GN_SHIFT)
#define CFG_PI_GN(n)                        BITFIELD_VAL(CFG_PI_GN, n)

// REG_08
#define CFG_CDR_GN_SHIFT                    0
#define CFG_CDR_GN_MASK                     (0x3 << CFG_CDR_GN_SHIFT)
#define CFG_CDR_GN(n)                       BITFIELD_VAL(CFG_CDR_GN, n)
#define CFG_SEL_HS_GAIN                     (1 << 2)
#define CFG_SEL_TERR                        (1 << 3)
#define CFG_SEL_HS_LSTATE                   (1 << 4)
#define CFG_LOOP_BACK                       (1 << 5)
#define CFG_XCVR_SELECT                     (1 << 6)
#define CFG_XTERM_SELECT                    (1 << 7)
#define CFG_SUSPENDM                        (1 << 8)
#define CFG_DISCON_DET_EN                   (1 << 9)
#define CFG_DISCON_VTHSET_SHIFT             10
#define CFG_DISCON_VTHSET_MASK              (0x7 << CFG_DISCON_VTHSET_SHIFT)
#define CFG_DISCON_VTHSET(n)                BITFIELD_VAL(CFG_DISCON_VTHSET, n)
#define CFG_FS_TX_ON                        (1 << 13)
#define CFG_FS_EN_RFS                       (1 << 14)
#define CFG_FS_EN_R15K                      (1 << 15)

// REG_09
#define CFG_LS_EN_RLS                       (1 << 0)
#define CFG_LS_MODE                         (1 << 1)
#define CFG_ATEST_EN_REG                    (1 << 2)
#define CFG_ATEST_SELX_REG_SHIFT            3
#define CFG_ATEST_SELX_REG_MASK             (0x7 << CFG_ATEST_SELX_REG_SHIFT)
#define CFG_ATEST_SELX_REG(n)               BITFIELD_VAL(CFG_ATEST_SELX_REG, n)
#define CFG_DTESTEN1_REG                    (1 << 6)
#define CFG_DTESTEN2_REG                    (1 << 7)
#define CFG_DTEST_SEL_REG_SHIFT             8
#define CFG_DTEST_SEL_REG_MASK              (0x3 << CFG_DTEST_SEL_REG_SHIFT)
#define CFG_DTEST_SEL_REG(n)                BITFIELD_VAL(CFG_DTEST_SEL_REG, n)
#define CFG_ATEST_EN_DISCON_REG             (1 << 10)
#define CFG_ATEST_SELX_DISCON_REG           (1 << 11)
#define CFG_MODE_LINESTATE                  (1 << 12)
#define CFG_HS_HOST_LINESTATE_CTL           (1 << 13)
#define CFG_SOF_SEL                         (1 << 14) // 2007A only
#define CFG_BISTEN                          (1 << 15)


// REG_0A
#define CFG_DR_HOSTMODE                     (1 << 0)
#define CFG_DR_FSLS_SEL                     (1 << 1)
#define CFG_DR_SDATA                        (1 << 2)
#define CFG_DR_TERMSEL                      (1 << 3)
#define CFG_DR_XCVRSEL                      (1 << 4)
#define CFG_DR_SON                          (1 << 5)
#define CFG_DR_OPMODE                       (1 << 6)
#define RESERVED_9                          (1 << 7)
#define CFG_DR_HS_TXEN                      (1 << 8)
#define CFG_DR_FSTXEN                       (1 << 9)
#define CFG_DR_FSTXD                        (1 << 10)
#define CFG_DR_FSTXDB                       (1 << 11)
#define CFG_FS_LS_SEL                       (1 << 12)
#define CFG_CLK480M_EDGE_SEL                (1 << 13)
#define CFG_FS_DM_DP_BYPASS                 (1 << 14)
// REG_0A 2007A
#define CFG_SOF_REG_SEL                     (1 << 15)

// REG_0B
#define CFG_REG_HOSTMODE                    (1 << 0)
#define CFG_REG_FSLS_SEL                    (1 << 1)
#define CFG_REG_SDATA                       (1 << 2)
#define CFG_REG_TERM                        (1 << 3)
#define CFG_REG_XCVRSEL                     (1 << 4)
#define CFG_REG_SON                         (1 << 5)
#define CFG_REG_OPMODE_SHIFT                6
#define CFG_REG_OPMODE_MASK                 (0x3 << CFG_REG_OPMODE_SHIFT)
#define CFG_REG_OPMODE(n)                   BITFIELD_VAL(CFG_REG_OPMODE, n)
#define CFG_REG_HS_TXEN                     (1 << 8)
#define CFG_REG_FSTXEN                      (1 << 9)
#define CFG_REG_FSTXD                       (1 << 10)
#define CFG_REG_FSTXDB                      (1 << 11)
#define RESERVED_17_14_SHIFT                12
#define RESERVED_17_14_MASK                 (0xF << RESERVED_17_14_SHIFT)
#define RESERVED_17_14(n)                   BITFIELD_VAL(RESERVED_17_14, n)

// REG_0C
#define CFG_RXINTR_MSK_SHIFT                0
#define CFG_RXINTR_MSK_MASK                 (0xFFFF << CFG_RXINTR_MSK_SHIFT)
#define CFG_RXINTR_MSK(n)                   BITFIELD_VAL(CFG_RXINTR_MSK, n)

// REG_0D
#define CFG_HSHOST_DISC_MSK                 (1 << 0)
#define CFG_POL_CKSIE60                     (1 << 1)
#define CFG_RESETN_HSTXP                    (1 << 2)
#define CFG_CKSIE60_EN                      (1 << 3)
#define CFG_TXP_MODE                        (1 << 4)
#define CFG_CKOSC_EN                        (1 << 5)
#define CFG_POL_OSC                         (1 << 6)
#define CFG_CKPRE_EN                        (1 << 7)
#define CFG_RX_P_SEL                        (1 << 8)
#define CFG_RERESTN_HSRXP                   (1 << 9)
#define CFG_POL_RXP                         (1 << 10)
#define CFG_CKRXP_EN                        (1 << 11)
#define CFG_PEBUF_THRD_SHIFT                12
#define CFG_PEBUF_THRD_MASK                 (0xF << CFG_PEBUF_THRD_SHIFT)
#define CFG_PEBUF_THRD(n)                   BITFIELD_VAL(CFG_PEBUF_THRD, n)

// REG_0E
#define RB_RXERRSTATUS_RAW_SHIFT            0
#define RB_RXERRSTATUS_RAW_MASK             (0xFFFF << RB_RXERRSTATUS_RAW_SHIFT)
#define RB_RXERRSTATUS_RAW(n)               BITFIELD_VAL(RB_RXERRSTATUS_RAW, n)

// REG_0F
#define RB_RXERRSTATUS_MSKD_SHIFT           0
#define RB_RXERRSTATUS_MSKD_MASK            (0xFFFF << RB_RXERRSTATUS_MSKD_SHIFT)
#define RB_RXERRSTATUS_MSKD(n)              BITFIELD_VAL(RB_RXERRSTATUS_MSKD, n)

// REG_10
#define RB_HSHOST_DISC_RAW                  (1 << 0)
#define RB_HSHOST_DISC_MSKED                (1 << 1)
// REG_10 2007A
#define USB_DISCON_DET_OUT                  (1 << 2)
#define DIG_USB_1P8_PU_FS                   (1 << 3)
#define DIG_USB_1P8_PU_HS                   (1 << 4)

// REG_11
#define CFG_USB_LDO_PU                      (1 << 0)
#define CFG_USB_FS_1P3_PU_DR                (1 << 1)
#define CFG_USB_FS_1P3_PU                   (1 << 2)
#define CFG_USB_3P3_PU_DR                   (1 << 3)
#define CFG_USB_1P3_PU_DR                   (1 << 4)
#define CFG_USB_LDO_PU_DR                   (1 << 5)
#define CFG_USB_LDO_PRECHARGE_DR            (1 << 6)
#define CFG_USB_3P3_PU_REG                  (1 << 7)
#define CFG_USB_1P3_PU_REG                  (1 << 8)
#define CFG_USB_LDO_PU_REG                  (1 << 9)
#define CFG_USB_LDO_PRECHARGE_REG           (1 << 10)
#define POWER_UP_SOFT_CNT_SHIFT             12
#define POWER_UP_SOFT_CNT_MASK              (0xF << POWER_UP_SOFT_CNT_SHIFT)
#define POWER_UP_SOFT_CNT(n)                BITFIELD_VAL(POWER_UP_SOFT_CNT, n)

// REG_12
#define CFG_EN_SETERR_RX_SHIFT              0
#define CFG_EN_SETERR_RX_MASK               (0xFFFF << CFG_EN_SETERR_RX_SHIFT)
#define CFG_EN_SETERR_RX(n)                 BITFIELD_VAL(CFG_EN_SETERR_RX, n)

// REG_13
#define CFG_TXSTART_DLY_SEL_SHIFT           0
#define CFG_TXSTART_DLY_SEL_MASK            (0x7 << CFG_TXSTART_DLY_SEL_SHIFT)
#define CFG_TXSTART_DLY_SEL(n)              BITFIELD_VAL(CFG_TXSTART_DLY_SEL, n)
#define CFG_USB_ISEL_SQH_SHIFT              3
#define CFG_USB_ISEL_SQH_MASK               (0xF << CFG_USB_ISEL_SQH_SHIFT)
#define CFG_USB_ISEL_SQH(n)                 BITFIELD_VAL(CFG_USB_ISEL_SQH, n)
#define CFG_USB_ISEL_SQL_SHIFT              7
#define CFG_USB_ISEL_SQL_MASK               (0xF << CFG_USB_ISEL_SQL_SHIFT)
#define CFG_USB_ISEL_SQL(n)                 BITFIELD_VAL(CFG_USB_ISEL_SQL, n)
#define CFG_USB_DISCON_DFILT_SEL_SHIFT      11
#define CFG_USB_DISCON_DFILT_SEL_MASK       (0x3 << CFG_USB_DISCON_DFILT_SEL_SHIFT)
#define CFG_USB_DISCON_DFILT_SEL(n)         BITFIELD_VAL(CFG_USB_DISCON_DFILT_SEL, n)
#define CFG_USB_DISCON_BYPASS_DFLT          (1 << 13)
#define CFG_FS_EN_R15K_DR                   (1 << 14)
#define CFG_FS_EN_RFS_DR                    (1 << 15)

// REG_14
#define CFG_USB_RES_SHIFT                   0
#define CFG_USB_RES_MASK                    (0xF << CFG_USB_RES_SHIFT)
#define CFG_USB_RES(n)                      BITFIELD_VAL(CFG_USB_RES, n)
#define CFG_USB_IBIAS_SEL_SHIFT             4
#define CFG_USB_IBIAS_SEL_MASK              (0x7 << CFG_USB_IBIAS_SEL_SHIFT)
#define CFG_USB_IBIAS_SEL(n)                BITFIELD_VAL(CFG_USB_IBIAS_SEL, n)
#define CFG_USB_RCSEL_SHIFT                 7
#define CFG_USB_RCSEL_MASK                  (0x7 << CFG_USB_RCSEL_SHIFT)
#define CFG_USB_RCSEL(n)                    BITFIELD_VAL(CFG_USB_RCSEL, n)
#define CFG_USB_RSEL_DISCON_SHIFT           10
#define CFG_USB_RSEL_DISCON_MASK            (0x3 << CFG_USB_RSEL_DISCON_SHIFT)
#define CFG_USB_RSEL_DISCON(n)              BITFIELD_VAL(CFG_USB_RSEL_DISCON, n)
#define CFG_USB_ISEL_DISCON_SHIFT           12
#define CFG_USB_ISEL_DISCON_MASK            (0xF << CFG_USB_ISEL_DISCON_SHIFT)
#define CFG_USB_ISEL_DISCON(n)              BITFIELD_VAL(CFG_USB_ISEL_DISCON, n)

// REG_16
#define USB_EMPHASIS_EN                     (1 << 0)
#define USB_EM_SEL_SHIFT                    1
#define USB_EM_SEL_MASK                     (0x7 << USB_EM_SEL_SHIFT)
#define USB_EM_SEL(n)                       BITFIELD_VAL(USB_EM_SEL, n)
#define USB_DCC_BPS                         (1 << 4)
#define USB_DCC_SEL_SHIFT                   5
#define USB_DCC_SEL_MASK                    (0xF << USB_DCC_SEL_SHIFT)
#define USB_DCC_SEL(n)                      BITFIELD_VAL(USB_DCC_SEL, n)
#define USB_CK60M_EN                        (1 << 9)
#define USB_CK480M_EN                       (1 << 10)
#define USB_CKIN4_EN                        (1 << 11)
#define USB_FS_RCV_PU                       (1 << 12)
#define USB_HS_TX_PU                        (1 << 13)
#define CFG_EN_RHS_DR                       (1 << 14)
#define CFG_CHIRP_EN_DR                     (1 << 15)

// REG_17
#define USB_RFS_DN_SEL_SHIFT                0
#define USB_RFS_DN_SEL_MASK                 (0x7 << USB_RFS_DN_SEL_SHIFT)
#define USB_RFS_DN_SEL(n)                   BITFIELD_VAL(USB_RFS_DN_SEL, n)
#define USB_RFS_UP_SEL_SHIFT                3
#define USB_RFS_UP_SEL_MASK                 (0x7 << USB_RFS_UP_SEL_SHIFT)
#define USB_RFS_UP_SEL(n)                   BITFIELD_VAL(USB_RFS_UP_SEL, n)
#define USB_FLT_RES_SHIFT                   6
#define USB_FLT_RES_MASK                    (0x3 << USB_FLT_RES_SHIFT)
#define USB_FLT_RES(n)                      BITFIELD_VAL(USB_FLT_RES, n)
#define USB_FLT_CAP_SHIFT                   8
#define USB_FLT_CAP_MASK                    (0x7 << USB_FLT_CAP_SHIFT)
#define USB_FLT_CAP(n)                      BITFIELD_VAL(USB_FLT_CAP, n)

// REG_18
#define CHIP_ADDR_I2C_SHIFT                 0
#define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)
#define USB_DTEST_TLF_SHIFT                 7
#define USB_DTEST_TLF_MASK                  (0x7F << USB_DTEST_TLF_SHIFT)
#define USB_DTEST_TLF(n)                    BITFIELD_VAL(USB_DTEST_TLF, n)

// REG_19
#define USB_SOF_INTR_O                      (1 << 0)
#define USBINSERT_INTR_O                    (1 << 1)
#define USB_DTEST_DIG_SHIFT                 2
#define USB_DTEST_DIG_MASK                  (0xF << USB_DTEST_DIG_SHIFT)
#define USB_DTEST_DIG(n)                    BITFIELD_VAL(USB_DTEST_DIG, n)
#define USB_DTEST_TERR_SHIFT                6
#define USB_DTEST_TERR_MASK                 (0xF << USB_DTEST_TERR_SHIFT)
#define USB_DTEST_TERR(n)                   BITFIELD_VAL(USB_DTEST_TERR, n)

// REG_1A
#define HS_TEST                             (1 << 0)
#define FS_TEST                             (1 << 1)
#define USBINSERT_DET_EN                    (1 << 2)
#define USBINSERT_INTR_EN                   (1 << 3)
#define INTR_CLR                            (1 << 4)
#define POL_USB_RX_DP                       (1 << 5)
#define POL_USB_RX_DM                       (1 << 6)
#define DEBOUNCE_EN                         (1 << 7)
#define NOLS_MODE                           (1 << 8)
#define USB_INSERT_INTR_MSK                 (1 << 9)
#define USB_DETECT_MODE_SEL                 (1 << 10)
#define PHY_TEST_GOON                       (1 << 11)

// REG_1B
#define CFG_HS_PDATA_SHIFT                  0
#define CFG_HS_PDATA_MASK                   (0xFF << CFG_HS_PDATA_SHIFT)
#define CFG_HS_PDATA(n)                     BITFIELD_VAL(CFG_HS_PDATA, n)
#define CFG_HS_P_ON_SHIFT                   8
#define CFG_HS_P_ON_MASK                    (0xFF << CFG_HS_P_ON_SHIFT)
#define CFG_HS_P_ON(n)                      BITFIELD_VAL(CFG_HS_P_ON, n)

// REG_1C
#define DEBUG_DATA_CLR                      (1 << 0)
#define DEBUG_ERR_CLR                       (1 << 1)
#define USB_HS_PS_CLR                       (1 << 2)

// REG_20
#define RB_BISTERR_CAUSE_SHIFT              0
#define RB_BISTERR_CAUSE_MASK               (0x7 << RB_BISTERR_CAUSE_SHIFT)
#define RB_BISTERR_CAUSE(n)                 BITFIELD_VAL(RB_BISTERR_CAUSE, n)
#define USB_POP_OK                          (1 << 3)
#define USB_RXBUF_POP_PTR_SHIFT             4
#define USB_RXBUF_POP_PTR_MASK              (0xF << USB_RXBUF_POP_PTR_SHIFT)
#define USB_RXBUF_POP_PTR(n)                BITFIELD_VAL(USB_RXBUF_POP_PTR, n)
#define USB_UTMI_DATA_SHIFT                 8
#define USB_UTMI_DATA_MASK                  (0xFF << USB_UTMI_DATA_SHIFT)
#define USB_UTMI_DATA(n)                    BITFIELD_VAL(USB_UTMI_DATA, n)

// REG_21
#define RB_BIST_FAIL                        (1 << 0)
#define RB_BIST_DONE                        (1 << 1)
#define RB_CHIRP_ON                         (1 << 2)
#define RB_ADP_SNS_EN                       (1 << 3)
#define RB_ADP_PRB_EN                       (1 << 4)
#define RB_ADP_DISCHRG                      (1 << 5)
#define RB_ADP_CHRG                         (1 << 6)
#define RB_UTMISRP_DISCHRGVBUS              (1 << 7)
#define RB_UTMISRP_CHRGVBUS                 (1 << 8)
#define RB_UTMIOTG_IDPULLUP                 (1 << 9)
#define RB_UTMIOTG_DPPULLDOWN               (1 << 10)
#define RB_UTMIOTG_DMPULLDOWN               (1 << 11)
#define RB_UTMIOTG_DRVVBUS                  (1 << 12)

// REG_22
#define CFG_RESETNTX                        (1 << 0)
#define CFG_RESETNRX                        (1 << 1)
#define CFG_CKTX_EN                         (1 << 2)
#define CFG_CKRX_EN                         (1 << 3)
#define CFG_FORCE_TXCK                      (1 << 4)
#define CFG_FORCE_RXCK                      (1 << 5)
#define CFG_FORCE_CDRCK                     (1 << 6)
#define CFG_MODE_S_ON                       (1 << 7)
#define CFG_RESETNFRE                       (1 << 8)
#define CFG_RESETNOSC                       (1 << 9)
#define CFG_DIG_LOOP                        (1 << 10)
#define CFG_FORCE_CDRPCK                    (1 << 11)
#define CFG_DIG_SLOOP                       (1 << 12)

// REG_25
#define USB_STATUS_RX_DP                    (1 << 0)
#define USB_STATUS_RX_DM                    (1 << 1)

// REG_26
#define USB_PRBS_PN7_TX_EN                  (1 << 0)
#define USB_PRBS_PN31_TX_EN                 (1 << 1)
#define USB_PRBS_PN7_RX_EN                  (1 << 2)
#define USB_PRBS_PN31_RX_EN                 (1 << 3)
#define USB_PRBS_PNUPDATE_EN                (1 << 4)
#define USB_PRBS_PN_CLR                     (1 << 5)
#define USB_PRBS_MODE                       (1 << 6)

// REG_27
#define USB_PRBS_PN_DATA_15_0_SHIFT         0
#define USB_PRBS_PN_DATA_15_0_MASK          (0xFFFF << USB_PRBS_PN_DATA_15_0_SHIFT)
#define USB_PRBS_PN_DATA_15_0(n)            BITFIELD_VAL(USB_PRBS_PN_DATA_15_0, n)

// REG_28
#define USB_PRBS_PN_DATA_30_16_SHIFT        0
#define USB_PRBS_PN_DATA_30_16_MASK         (0x7FFF << USB_PRBS_PN_DATA_30_16_SHIFT)
#define USB_PRBS_PN_DATA_30_16(n)           BITFIELD_VAL(USB_PRBS_PN_DATA_30_16, n)

// REG_29
#define USB_PRBS_PN7_ERR_SHIFT              0
#define USB_PRBS_PN7_ERR_MASK               (0xFFFF << USB_PRBS_PN7_ERR_SHIFT)
#define USB_PRBS_PN7_ERR(n)                 BITFIELD_VAL(USB_PRBS_PN7_ERR, n)

// REG_2A
#define USB_PRBS_PN31_ERR_SHIFT             0
#define USB_PRBS_PN31_ERR_MASK              (0xFFFF << USB_PRBS_PN31_ERR_SHIFT)
#define USB_PRBS_PN31_ERR(n)                BITFIELD_VAL(USB_PRBS_PN31_ERR, n)

// REG_30
#define REV_REG30_SHIFT                     0
#define REV_REG30_MASK                      (0xFFFF << REV_REG30_SHIFT)
#define REV_REG30(n)                        BITFIELD_VAL(REV_REG30, n)

// REG_31
#define REV_REG31_SHIFT                     0
#define REV_REG31_MASK                      (0xFFFF << REV_REG31_SHIFT)
#define REV_REG31(n)                        BITFIELD_VAL(REV_REG31, n)

// REG_32
#define REV_REG32_SHIFT                     0
#define REV_REG32_MASK                      (0xFFFF << REV_REG32_SHIFT)
#define REV_REG32(n)                        BITFIELD_VAL(REV_REG32, n)

// REG_33
#define CFG_ANA_REV_SHIFT                   0
#define CFG_ANA_REV_MASK                    (0xFFFF << CFG_ANA_REV_SHIFT)
#define CFG_ANA_REV(n)                      BITFIELD_VAL(CFG_ANA_REV, n)

// REG_34
#define USB_HS_PDATA_SHIFT                  0
#define USB_HS_PDATA_MASK                   (0xFF << USB_HS_PDATA_SHIFT)
#define USB_HS_PDATA(n)                     BITFIELD_VAL(USB_HS_PDATA, n)
#define USB_HS_POUT_SHIFT                   8
#define USB_HS_POUT_MASK                    (0xFF << USB_HS_POUT_SHIFT)
#define USB_HS_POUT(n)                      BITFIELD_VAL(USB_HS_POUT, n)

// REG_35
#define RX_DATA_DEBUG0_SHIFT                0
#define RX_DATA_DEBUG0_MASK                 (0xFF << RX_DATA_DEBUG0_SHIFT)
#define RX_DATA_DEBUG0(n)                   BITFIELD_VAL(RX_DATA_DEBUG0, n)
#define RX_DATA_DEBUG1_SHIFT                8
#define RX_DATA_DEBUG1_MASK                 (0xFF << RX_DATA_DEBUG1_SHIFT)
#define RX_DATA_DEBUG1(n)                   BITFIELD_VAL(RX_DATA_DEBUG1, n)

// REG_36
#define RX_DATA_DEBUG2_SHIFT                0
#define RX_DATA_DEBUG2_MASK                 (0xFF << RX_DATA_DEBUG2_SHIFT)
#define RX_DATA_DEBUG2(n)                   BITFIELD_VAL(RX_DATA_DEBUG2, n)
#define RX_DATA_DEBUG3_SHIFT                8
#define RX_DATA_DEBUG3_MASK                 (0xFF << RX_DATA_DEBUG3_SHIFT)
#define RX_DATA_DEBUG3(n)                   BITFIELD_VAL(RX_DATA_DEBUG3, n)

// REG_37
#define RX_DATA_DEBUG4_SHIFT                0
#define RX_DATA_DEBUG4_MASK                 (0xFF << RX_DATA_DEBUG4_SHIFT)
#define RX_DATA_DEBUG4(n)                   BITFIELD_VAL(RX_DATA_DEBUG4, n)
#define RX_DATA_DEBUG5_SHIFT                8
#define RX_DATA_DEBUG5_MASK                 (0xFF << RX_DATA_DEBUG5_SHIFT)
#define RX_DATA_DEBUG5(n)                   BITFIELD_VAL(RX_DATA_DEBUG5, n)

// REG_40
#define USB_SOF_NUM_SHIFT                   0
#define USB_SOF_NUM_MASK                    (0x3FFF << USB_SOF_NUM_SHIFT)
#define USB_SOF_NUM(n)                      BITFIELD_VAL(USB_SOF_NUM, n)
// REG_40 2007B
#define USB_SOF_NUM_B_SHIFT                 0
#define USB_SOF_NUM_B_MASK                  (0xFFFF << USB_SOF_NUM_B_SHIFT)
#define USB_SOF_NUM_B(n)                    BITFIELD_VAL(USB_SOF_NUM_B, n)

// REG_41
#define USB_SOF_DETECT_EN                   (1 << 0)
#define USB_SOF_INTR_MASK                   (1 << 1)
#define USB_SOF_INTR_CLR                    (1 << 2)
#define USB_SOF_FRM_NUM_CLR                 (1 << 3)
#define USB_SOF_TOGGLE_EN                   (1 << 4)
#define USB_SOF_HALT                        (1 << 5)

// REG_42
#define USB_SOF_START_NUM_SHIFT             0
#define USB_SOF_START_NUM_MASK              (0x3FFF << USB_SOF_START_NUM_SHIFT)
#define USB_SOF_START_NUM(n)                BITFIELD_VAL(USB_SOF_START_NUM, n)

// REG_43
#define USB_SOF_END_NUM_SHIFT               0
#define USB_SOF_END_NUM_MASK                (0x3FFF << USB_SOF_END_NUM_SHIFT)
#define USB_SOF_END_NUM(n)                  BITFIELD_VAL(USB_SOF_END_NUM, n)

// REG_44
#define USB_SOF_CAL_COUNT_15_0_SHIFT        0
#define USB_SOF_CAL_COUNT_15_0_MASK         (0xFFFF << USB_SOF_CAL_COUNT_15_0_SHIFT)
#define USB_SOF_CAL_COUNT_15_0(n)           BITFIELD_VAL(USB_SOF_CAL_COUNT_15_0, n)

// REG_45
#define USB_SOF_CAL_COUNT_27_16_SHIFT       0
#define USB_SOF_CAL_COUNT_27_16_MASK        (0xFFF << USB_SOF_CAL_COUNT_27_16_SHIFT)
#define USB_SOF_CAL_COUNT_27_16(n)          BITFIELD_VAL(USB_SOF_CAL_COUNT_27_16, n)
#define USB_SOF_INTR                        (1 << 15)

// REG_071
#define AON_DBG_REGB_SHIFT                  0
#define AON_DBG_REGB_MASK                   (0xFFFF << AON_DBG_REGB_SHIFT)
#define AON_DBG_REGB(n)                     BITFIELD_VAL(AON_DBG_REGB, n)

#define REG_DIG_USBPLL_VCO_IRES_SHIFT       3
#define REG_DIG_USBPLL_VCO_IRES_MASK        (0x1F << REG_DIG_USBPLL_VCO_IRES_SHIFT)
#define REG_DIG_USBPLL_VCO_IRES(n)          BITFIELD_VAL(REG_DIG_USBPLL_VCO_IRES, n)

#define REG_ITN_USBPLL_VCO_CAPBANK_DONE     (1 << 10)
#define REG_USBPLL_LOCK_BREAK               (1 << 11)
#define REG_USBPLL_LOCK                     (1 << 12)

// REG_85
#define REG_BT_VCO_CAPBANK_DR               (1 << 0)
#define REG_BT_VCO_CAPBANK_SHIFT            1
#define REG_BT_VCO_CAPBANK_MASK             (0x1F << REG_BT_VCO_CAPBANK_SHIFT)
#define REG_BT_VCO_CAPBANK(n)               BITFIELD_VAL(REG_BT_VCO_CAPBANK, n)

// REG_87
#define REG_USBPLL_DIV_DR                   (1 << 0)
#define REG_USBPLL_DIV_FRAC_SHIFT           1
#define REG_USBPLL_DIV_FRAC_MASK            (0x3 << REG_USBPLL_DIV_FRAC_SHIFT)
#define REG_USBPLL_DIV_FRAC(n)              BITFIELD_VAL(REG_USBPLL_DIV_FRAC, n)
#define REG_USBPLL_DIV_INT_SHIFT            3
#define REG_USBPLL_DIV_INT_MASK             (0xFF << REG_USBPLL_DIV_INT_SHIFT)
#define REG_USBPLL_DIV_INT(n)               BITFIELD_VAL(REG_USBPLL_DIV_INT, n)
#define REG_USBPLL_SDM_FREQWORD_EN          (1 << 11)

// REG_88
#define REG_USBPLL_SDM_FREQWORD_15_0_SHIFT  0
#define REG_USBPLL_SDM_FREQWORD_15_0_MASK   (0xFFFF << REG_USBPLL_SDM_FREQWORD_15_0_SHIFT)
#define REG_USBPLL_SDM_FREQWORD_15_0(n)     BITFIELD_VAL(REG_USBPLL_SDM_FREQWORD_15_0, n)

// REG_89
#define REG_USBPLL_SDM_FREQWORD_31_16_SHIFT 0
#define REG_USBPLL_SDM_FREQWORD_31_16_MASK  (0xFFFF << REG_USBPLL_SDM_FREQWORD_31_16_SHIFT)
#define REG_USBPLL_SDM_FREQWORD_31_16(n)    BITFIELD_VAL(REG_USBPLL_SDM_FREQWORD_31_16, n)

// REG_8A
#define REG_USBPLL_SDM_FREQWORD_32          (1 << 0)
#define REG_USBPLL_PU_DR                    (1 << 1)
#define REG_USBPLL_PU                       (1 << 2)

// REG_8B
#define REG_USBPLL_WAIT_T1_VALUE_SHIFT      0
#define REG_USBPLL_WAIT_T1_VALUE_MASK       (0xFF << REG_USBPLL_WAIT_T1_VALUE_SHIFT)
#define REG_USBPLL_WAIT_T1_VALUE(n)         BITFIELD_VAL(REG_USBPLL_WAIT_T1_VALUE, n)
#define REG_USBPLL_WAIT_T2_VALUE_SHIFT      8
#define REG_USBPLL_WAIT_T2_VALUE_MASK       (0xFF << REG_USBPLL_WAIT_T2_VALUE_SHIFT)
#define REG_USBPLL_WAIT_T2_VALUE(n)         BITFIELD_VAL(REG_USBPLL_WAIT_T2_VALUE, n)

// REG_90
#define REG_USBPLL_240M_CNTNUM_SHIFT        0
#define REG_USBPLL_240M_CNTNUM_MASK         (0x1FFF << REG_USBPLL_240M_CNTNUM_SHIFT)
#define REG_USBPLL_240M_CNTNUM(n)           BITFIELD_VAL(REG_USBPLL_240M_CNTNUM, n)

// REG_93
#define REG_USBPLL_LDO_VRES_SHIFT           0
#define REG_USBPLL_LDO_VRES_MASK            (0x7 << REG_USBPLL_LDO_VRES_SHIFT)
#define REG_USBPLL_LDO_VRES(n)              BITFIELD_VAL(REG_USBPLL_LDO_VRES, n)
#define REG_USBPLL_PFD_SWRC_SHIFT           3
#define REG_USBPLL_PFD_SWRC_MASK            (0x3 << REG_USBPLL_PFD_SWRC_SHIFT)
#define REG_USBPLL_PFD_SWRC(n)              BITFIELD_VAL(REG_USBPLL_PFD_SWRC, n)
#define REG_USBPLL_PFD_UPDLY_SHIFT          5
#define REG_USBPLL_PFD_UPDLY_MASK           (0x7 << REG_USBPLL_PFD_UPDLY_SHIFT)
#define REG_USBPLL_PFD_UPDLY(n)             BITFIELD_VAL(REG_USBPLL_PFD_UPDLY, n)
#define REG_USBPLL_PFD_DNDLY_SHIFT          8
#define REG_USBPLL_PFD_DNDLY_MASK           (0x7 << REG_USBPLL_PFD_DNDLY_SHIFT)
#define REG_USBPLL_PFD_DNDLY(n)             BITFIELD_VAL(REG_USBPLL_PFD_DNDLY, n)
#define REG_USBPLL_CP_AVDD_SEL              (1 << 11)
#define REG_USBPLL_CP_SWRC_SHIFT            12
#define REG_USBPLL_CP_SWRC_MASK             (0x3 << REG_USBPLL_CP_SWRC_SHIFT)
#define REG_USBPLL_CP_SWRC(n)               BITFIELD_VAL(REG_USBPLL_CP_SWRC, n)

// REG_95
#define REG_USBPLL_LPF_BYPAS_NOTCH          (1 << 0)
#define REG_USBPLL_RSTB_BREAK_DR            (1 << 1)
#define REG_USBPLL_RSTB_BREAK               (1 << 2)
#define REG_USBPLL_RSTB_BREAK_VALUE_SHIFT   3
#define REG_USBPLL_RSTB_BREAK_VALUE_MASK    (0x3F << REG_USBPLL_RSTB_BREAK_VALUE_SHIFT)
#define REG_USBPLL_RSTB_BREAK_VALUE(n)      BITFIELD_VAL(REG_USBPLL_RSTB_BREAK_VALUE, n)
#define REG_USBPLL_MANUAL_OFST_ENB          (1 << 9)
#define USBPLL_LOCK                         (1 << 10)
#define USBPLL_LOCK_BREAK                   (1 << 11)

// REG_96
#define REG_USBPLL_DIV_SWRC_SHIFT           7
#define REG_USBPLL_DIV_SWRC_MASK            (0x3 << REG_USBPLL_DIV_SWRC_SHIFT)
#define REG_USBPLL_DIV_SWRC(n)              BITFIELD_VAL(REG_USBPLL_DIV_SWRC, n)

// REG_9A
#define REG_USBPLL_DIV_CKFB_SEL_SHIFT       0
#define REG_USBPLL_DIV_CKFB_SEL_MASK        (0x7 << REG_USBPLL_DIV_CKFB_SEL_SHIFT)
#define REG_USBPLL_DIV_CKFB_SEL(n)          BITFIELD_VAL(REG_USBPLL_DIV_CKFB_SEL, n)
#define REG_USBPLL_PSTDIV_EN_USB_CLK        (1 << 3)
#define REG_USBPLL_PSTDIV_EN_DIG_CLK        (1 << 4)
#define REG_USBPLL_PSTDIV_EN_DSI_CLK        (1 << 5)
#define REG_USBPLL_PSTDIV_SEL_DIGCLK        (1 << 6)

#endif
