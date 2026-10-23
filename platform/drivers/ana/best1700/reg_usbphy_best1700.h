/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __REG_USBPHY_BEST1700_H__
#define __REG_USBPHY_BEST1700_H__

#include "plat_types.h"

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
#define CFG_LINESTATE_CTL                   (1 << 7)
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
#define CFG_CHIRP_EN_DR                     (1 << 14)
#define CFG_EN_RHS_DR                       (1 << 15)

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
#define CFG_USB_SOF_REG_SEL                 (1 << 9)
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
#define CFG_USPENDM                         (1 << 8)
#define CFG_DISCON_DET_EN                   (1 << 9)
#define CFG_FS_EN_RFS_DR                    (1 << 10)
#define CFG_FS_EN_R15K_DR                   (1 << 11)
#define CFG_FS_TX_ON                        (1 << 12)
#define CFG_FS_EN_RFS                       (1 << 13)
#define CFG_FS_EN_R15K                      (1 << 14)
#define CFG_HS_HOST_LINESTATE_CTL           (1 << 15)

// REG_09
#define CFG_LS_EN_RLS                       (1 << 0)
#define CFG_LS_MODE                         (1 << 1)
#define CFG_MODE_LINESTATE                  (1 << 2)
#define CFG_TXSTART_DLY_SEL_SHIFT           3
#define CFG_TXSTART_DLY_SEL_MASK            (0x7 << CFG_TXSTART_DLY_SEL_SHIFT)
#define CFG_TXSTART_DLY_SEL(n)              BITFIELD_VAL(CFG_TXSTART_DLY_SEL, n)
#define CFG_DISCON_VLSET_SHIFT              6
#define CFG_DISCON_VLSET_MASK               (0xF << CFG_DISCON_VLSET_SHIFT)
#define CFG_DISCON_VLSET(n)                 BITFIELD_VAL(CFG_DISCON_VLSET, n)
#define CFG_DISCON_VHSET_SHIFT              10
#define CFG_DISCON_VHSET_MASK               (0xF << CFG_DISCON_VHSET_SHIFT)
#define CFG_DISCON_VHSET(n)                 BITFIELD_VAL(CFG_DISCON_VHSET, n)
#define CFG_USB_SOF_SEL                     (1 << 14)
#define CFG_BISTEN                          (1 << 15)

// REG_0A
#define CFG_DR_HOSTMODE                     (1 << 0)
#define CFG_DR_FSLS_SEL                     (1 << 1)
#define CFG_DR_SDATA                        (1 << 2)
#define CFG_DR_TERMSEL                      (1 << 3)
#define CFG_DR_XCVRSEL                      (1 << 4)
#define CFG_DR_SON                          (1 << 5)
#define CFG_DR_OPMODE                       (1 << 6)
#define CFG_DR_HS_TXEN                      (1 << 8)
#define CFG_DR_FSTXEN                       (1 << 9)
#define CFG_DR_FSTXD                        (1 << 10)
#define CFG_DR_FSTXDB                       (1 << 11)
#define CFG_FS_LS_SEL                       (1 << 12)
#define CFG_CLK480M_EDGE_SEL                (1 << 13)
#define CFG_FS_DM_DP_BYPASS                 (1 << 14)
#define CFG_USB_HOST_CHIRP_SEL              (1 << 15)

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
#define CFG_USB_HOST_DIS_EN                 (1 << 12)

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
#define CFG_RESETN_HSRXP                    (1 << 9)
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
#define I_USBPHY_RESERVE_SHIFT              8
#define I_USBPHY_RESERVE_MASK               (0xFF << I_USBPHY_RESERVE_SHIFT)
#define I_USBPHY_RESERVE(n)                 BITFIELD_VAL(I_USBPHY_RESERVE, n)

// REG_11
#define CFG_USB_1P8_PU                      (1 << 0)
#define CFG_USB_LDO_PU                      (1 << 1)
#define CFG_USB_LDO_PRECHARGE               (1 << 2)
#define CFG_USB_DVDD_PU                     (1 << 3)
#define CFG_USB_1P8_PU_DR                   (1 << 4)
#define CFG_USB_LDO_PU_DR                   (1 << 5)
#define CFG_USB_LDO_PRECHARGE_DR            (1 << 6)
#define CFG_USB_DVDD_PU_DR                  (1 << 7)
#define CFG_USB_LDO_EN                      (1 << 8)

// REG_12
#define CFG_EN_SETERR_RX_SHIFT              0
#define CFG_EN_SETERR_RX_MASK               (0xFFFF << CFG_EN_SETERR_RX_SHIFT)
#define CFG_EN_SETERR_RX(n)                 BITFIELD_VAL(CFG_EN_SETERR_RX, n)

// REG_13
#define USB_VDD_SWRC_SHIFT                  0
#define USB_VDD_SWRC_MASK                   (0x3 << USB_VDD_SWRC_SHIFT)
#define USB_VDD_SWRC(n)                     BITFIELD_VAL(USB_VDD_SWRC, n)
#define USB_ITUNE_SHIFT                     2
#define USB_ITUNE_MASK                      (0x7 << USB_ITUNE_SHIFT)
#define USB_ITUNE(n)                        BITFIELD_VAL(USB_ITUNE, n)
#define USB_ITUNE2_SHIFT                    5
#define USB_ITUNE2_MASK                     (0x7 << USB_ITUNE2_SHIFT)
#define USB_ITUNE2(n)                       BITFIELD_VAL(USB_ITUNE2, n)
#define USB_ITUNE3_SHIFT                    8
#define USB_ITUNE3_MASK                     (0x7 << USB_ITUNE3_SHIFT)
#define USB_ITUNE3(n)                       BITFIELD_VAL(USB_ITUNE3, n)
#define USB_ITUNE4_SHIFT                    11
#define USB_ITUNE4_MASK                     (0x7 << USB_ITUNE4_SHIFT)
#define USB_ITUNE4(n)                       BITFIELD_VAL(USB_ITUNE4, n)
#define USB_SWAP_PN                         (1 << 14)
#define USB_SQUELCH_BPS                     (1 << 15)

// REG_14
#define CFG_LDO_RES_SHIFT                   0
#define CFG_LDO_RES_MASK                    (0xF << CFG_LDO_RES_SHIFT)
#define CFG_LDO_RES(n)                      BITFIELD_VAL(CFG_LDO_RES, n)
#define CFG_USB_IBIAS_SEL_SHIFT             4
#define CFG_USB_IBIAS_SEL_MASK              (0x7 << CFG_USB_IBIAS_SEL_SHIFT)
#define CFG_USB_IBIAS_SEL(n)                BITFIELD_VAL(CFG_USB_IBIAS_SEL, n)
#define POWER_UP_SOFT_CNT_SHIFT             8
#define POWER_UP_SOFT_CNT_MASK              (0xF << POWER_UP_SOFT_CNT_SHIFT)
#define POWER_UP_SOFT_CNT(n)                BITFIELD_VAL(POWER_UP_SOFT_CNT, n)
#define POWER_UP_SOFT_CNT0_SHIFT            12
#define POWER_UP_SOFT_CNT0_MASK             (0xF << POWER_UP_SOFT_CNT0_SHIFT)
#define POWER_UP_SOFT_CNT0(n)               BITFIELD_VAL(POWER_UP_SOFT_CNT0, n)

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
#define USB_CCTRL_SHIFT                     14
#define USB_CCTRL_MASK                      (0x3 << USB_CCTRL_SHIFT)
#define USB_CCTRL(n)                        BITFIELD_VAL(USB_CCTRL, n)

// REG_17
#define CFG_USB_ISEL_VHL_SHIFT              0
#define CFG_USB_ISEL_VHL_MASK               (0x1F << CFG_USB_ISEL_VHL_SHIFT)
#define CFG_USB_ISEL_VHL(n)                 BITFIELD_VAL(CFG_USB_ISEL_VHL, n)
#define CFG_USB_ISEL_VHP_SHIFT              5
#define CFG_USB_ISEL_VHP_MASK               (0x1F << CFG_USB_ISEL_VHP_SHIFT)
#define CFG_USB_ISEL_VHP(n)                 BITFIELD_VAL(CFG_USB_ISEL_VHP, n)
#define CFG_USB_ISEL_VHM_SHIFT              10
#define CFG_USB_ISEL_VHM_MASK               (0x1F << CFG_USB_ISEL_VHM_SHIFT)
#define CFG_USB_ISEL_VHM(n)                 BITFIELD_VAL(CFG_USB_ISEL_VHM, n)
#define CFG_USB_BPS_HYT                     (1 << 15)

// REG_18
#define CHIP_ADDR_I2C_SHIFT                 0
#define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)
#define CFG_USB_SLEEP_MODE                  (1 << 7)
#define CFG_USB_ATST_SEL_SHIFT              8
#define CFG_USB_ATST_SEL_MASK               (0x7 << CFG_USB_ATST_SEL_SHIFT)
#define CFG_USB_ATST_SEL(n)                 BITFIELD_VAL(CFG_USB_ATST_SEL, n)
#define CFG_USB_ATST_EN                     (1 << 11)
#define CFG_USB_EN_BIAS                     (1 << 12)

// REG_19
#define USB_ACG_DONE                        (1 << 0)
#define USB_HS_DP_BUF                       (1 << 1)
#define USB_HS_OUT2                         (1 << 2)
#define USB_APS_SW                          (1 << 3)
#define USB_TERR_SHIFT                      4
#define USB_TERR_MASK                       (0xF << USB_TERR_SHIFT)
#define USB_TERR(n)                         BITFIELD_VAL(USB_TERR, n)
#define USB_TST_TLFY_SHIFT                  8
#define USB_TST_TLFY_MASK                   (0xFF << USB_TST_TLFY_SHIFT)
#define USB_TST_TLFY(n)                     BITFIELD_VAL(USB_TST_TLFY, n)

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
#define DEBUG_DATA_CLR                      (1 << 12)
#define DEBUG_ERR_CLR                       (1 << 13)
#define USB_HS_PS_CLR                       (1 << 14)

// REG_1B
#define CFG_HS_PDATA_SHIFT                  0
#define CFG_HS_PDATA_MASK                   (0xFF << CFG_HS_PDATA_SHIFT)
#define CFG_HS_PDATA(n)                     BITFIELD_VAL(CFG_HS_PDATA, n)
#define CFG_HS_P_ON_SHIFT                   8
#define CFG_HS_P_ON_MASK                    (0xFF << CFG_HS_P_ON_SHIFT)
#define CFG_HS_P_ON(n)                      BITFIELD_VAL(CFG_HS_P_ON, n)

// REG_1C
#define RB_BISTERR_CAUSE_SHIFT              0
#define RB_BISTERR_CAUSE_MASK               (0x7 << RB_BISTERR_CAUSE_SHIFT)
#define RB_BISTERR_CAUSE(n)                 BITFIELD_VAL(RB_BISTERR_CAUSE, n)
#define RXEBUF_POP_PTR_SHIFT                3
#define RXEBUF_POP_PTR_MASK                 (0xF << RXEBUF_POP_PTR_SHIFT)
#define RXEBUF_POP_PTR(n)                   BITFIELD_VAL(RXEBUF_POP_PTR, n)
#define POP_OK                              (1 << 7)
#define UTMI_DATAIN_SHIFT                   8
#define UTMI_DATAIN_MASK                    (0xFF << UTMI_DATAIN_SHIFT)
#define UTMI_DATAIN(n)                      BITFIELD_VAL(UTMI_DATAIN, n)

// REG_1D
#define RX_DP_STATUS                        (1 << 0)
#define RX_DM_STATUS                        (1 << 1)
#define USB_SOF_INTR_O                      (1 << 2)
#define USBINSERT_INTR_O                    (1 << 3)
#define RX_PID_SHIFT                        8
#define RX_PID_MASK                         (0xFF << RX_PID_SHIFT)
#define RX_PID(n)                           BITFIELD_VAL(RX_PID, n)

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
#define USB_DISCON_DET_OUT                  (1 << 13)
#define USB_HS_PSQUELCH                     (1 << 14)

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

// REG_23
#define USB_HS_PDATA_SHIFT                  0
#define USB_HS_PDATA_MASK                   (0xFF << USB_HS_PDATA_SHIFT)
#define USB_HS_PDATA(n)                     BITFIELD_VAL(USB_HS_PDATA, n)
#define USB_HS_POUT_SHIFT                   8
#define USB_HS_POUT_MASK                    (0xFF << USB_HS_POUT_SHIFT)
#define USB_HS_POUT(n)                      BITFIELD_VAL(USB_HS_POUT, n)

// REG_24
#define RX_DATA_DEBUG0_SHIFT                0
#define RX_DATA_DEBUG0_MASK                 (0xFF << RX_DATA_DEBUG0_SHIFT)
#define RX_DATA_DEBUG0(n)                   BITFIELD_VAL(RX_DATA_DEBUG0, n)
#define RX_DATA_DEBUG1_SHIFT                8
#define RX_DATA_DEBUG1_MASK                 (0xFF << RX_DATA_DEBUG1_SHIFT)
#define RX_DATA_DEBUG1(n)                   BITFIELD_VAL(RX_DATA_DEBUG1, n)

// REG_25
#define RX_DATA_DEBUG2_SHIFT                0
#define RX_DATA_DEBUG2_MASK                 (0xFF << RX_DATA_DEBUG2_SHIFT)
#define RX_DATA_DEBUG2(n)                   BITFIELD_VAL(RX_DATA_DEBUG2, n)
#define RX_DATA_DEBUG3_SHIFT                8
#define RX_DATA_DEBUG3_MASK                 (0xFF << RX_DATA_DEBUG3_SHIFT)
#define RX_DATA_DEBUG3(n)                   BITFIELD_VAL(RX_DATA_DEBUG3, n)

// REG_26
#define RX_DATA_DEBUG4_SHIFT                0
#define RX_DATA_DEBUG4_MASK                 (0xFF << RX_DATA_DEBUG4_SHIFT)
#define RX_DATA_DEBUG4(n)                   BITFIELD_VAL(RX_DATA_DEBUG4, n)
#define RX_DATA_DEBUG5_SHIFT                8
#define RX_DATA_DEBUG5_MASK                 (0xFF << RX_DATA_DEBUG5_SHIFT)
#define RX_DATA_DEBUG5(n)                   BITFIELD_VAL(RX_DATA_DEBUG5, n)

// REG_27
#define CFG_TX_PN7_EN                       (1 << 0)
#define CFG_TX_PN_UPDATE                    (1 << 1)
#define CFG_TX_PN7_DATA_SHIFT               2
#define CFG_TX_PN7_DATA_MASK                (0x7F << CFG_TX_PN7_DATA_SHIFT)
#define CFG_TX_PN7_DATA(n)                  BITFIELD_VAL(CFG_TX_PN7_DATA, n)
#define CFG_RX_PN7_EN                       (1 << 9)
#define CFG_RX_PN_CLR                       (1 << 10)
#define CFG_TX_PN31_EN                      (1 << 11)
#define CFG_RX_PN31_EN                      (1 << 12)
#define CFG_USB_PRBS_MODE                   (1 << 13)

// REG_28
#define USB_SOF_NUM_SHIFT                   0
#define USB_SOF_NUM_MASK                    (0x3FFF << USB_SOF_NUM_SHIFT)
#define USB_SOF_NUM(n)                      BITFIELD_VAL(USB_SOF_NUM, n)

// REG_29
#define USB_SOF_DETECT_EN                   (1 << 0)
#define USB_SOF_INTR_MASK                   (1 << 1)
#define USB_SOF_INTR_CLR                    (1 << 2)
#define USB_SOF_FRM_NUM_CLR                 (1 << 3)
#define USB_SOF_TOGGLE_EN                   (1 << 4)
#define USB_SOF_HALT                        (1 << 5)

// REG_2A
#define USB_SOF_START_NUM_SHIFT             0
#define USB_SOF_START_NUM_MASK              (0x3FFF << USB_SOF_START_NUM_SHIFT)
#define USB_SOF_START_NUM(n)                BITFIELD_VAL(USB_SOF_START_NUM, n)

// REG_2B
#define USB_SOF_END_NUM_SHIFT               0
#define USB_SOF_END_NUM_MASK                (0x3FFF << USB_SOF_END_NUM_SHIFT)
#define USB_SOF_END_NUM(n)                  BITFIELD_VAL(USB_SOF_END_NUM, n)

// REG_2C
#define USB_SOF_CAL_COUNT_15_0_SHIFT        0
#define USB_SOF_CAL_COUNT_15_0_MASK         (0xFFFF << USB_SOF_CAL_COUNT_15_0_SHIFT)
#define USB_SOF_CAL_COUNT_15_0(n)           BITFIELD_VAL(USB_SOF_CAL_COUNT_15_0, n)

// REG_2D
#define USB_SOF_CAL_COUNT_27_16_SHIFT       0
#define USB_SOF_CAL_COUNT_27_16_MASK        (0xFFF << USB_SOF_CAL_COUNT_27_16_SHIFT)
#define USB_SOF_CAL_COUNT_27_16(n)          BITFIELD_VAL(USB_SOF_CAL_COUNT_27_16, n)
#define USB_SOF_INTR                        (1 << 15)

// REG_2E
#define USB_PN7_ERROR_SUM_SHIFT             0
#define USB_PN7_ERROR_SUM_MASK              (0xFFFF << USB_PN7_ERROR_SUM_SHIFT)
#define USB_PN7_ERROR_SUM(n)                BITFIELD_VAL(USB_PN7_ERROR_SUM, n)

// REG_2F
#define USB_PN31_ERROR_SUM_SHIFT            0
#define USB_PN31_ERROR_SUM_MASK             (0xFFFF << USB_PN31_ERROR_SUM_SHIFT)
#define USB_PN31_ERROR_SUM(n)               BITFIELD_VAL(USB_PN31_ERROR_SUM, n)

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
#define CFG_TX_PN31_DATA_15_0_SHIFT         0
#define CFG_TX_PN31_DATA_15_0_MASK          (0xFFFF << CFG_TX_PN31_DATA_15_0_SHIFT)
#define CFG_TX_PN31_DATA_15_0(n)            BITFIELD_VAL(CFG_TX_PN31_DATA_15_0, n)

// REG_35
#define CFG_TX_PN31_DATA_30_16_SHIFT        0
#define CFG_TX_PN31_DATA_30_16_MASK         (0x7FFF << CFG_TX_PN31_DATA_30_16_SHIFT)
#define CFG_TX_PN31_DATA_30_16(n)           BITFIELD_VAL(CFG_TX_PN31_DATA_30_16, n)

// REG_36
#define REG_USBPLL_LDO_VRES_SHIFT           0
#define REG_USBPLL_LDO_VRES_MASK            (0x7 << REG_USBPLL_LDO_VRES_SHIFT)
#define REG_USBPLL_LDO_VRES(n)              BITFIELD_VAL(REG_USBPLL_LDO_VRES, n)
#define REG_USBPLL_PFD_SWRC_SHIFT           3
#define REG_USBPLL_PFD_SWRC_MASK            (0x3 << REG_USBPLL_PFD_SWRC_SHIFT)
#define REG_USBPLL_PFD_SWRC(n)              BITFIELD_VAL(REG_USBPLL_PFD_SWRC, n)
#define REG_USBPLL_PFD_X2_EN                (1 << 5)
#define REG_USBPLL_PFD_FREF_SEL             (1 << 6)
#define REG_USBPLL_PFD_UPDLY_SHIFT          7
#define REG_USBPLL_PFD_UPDLY_MASK           (0x7 << REG_USBPLL_PFD_UPDLY_SHIFT)
#define REG_USBPLL_PFD_UPDLY(n)             BITFIELD_VAL(REG_USBPLL_PFD_UPDLY, n)
#define REG_USBPLL_PFD_DNDLY_SHIFT          10
#define REG_USBPLL_PFD_DNDLY_MASK           (0x7 << REG_USBPLL_PFD_DNDLY_SHIFT)
#define REG_USBPLL_PFD_DNDLY(n)             BITFIELD_VAL(REG_USBPLL_PFD_DNDLY, n)
#define REG_USBPLL_CP_SWRC_SHIFT            13
#define REG_USBPLL_CP_SWRC_MASK             (0x3 << REG_USBPLL_CP_SWRC_SHIFT)
#define REG_USBPLL_CP_SWRC(n)               BITFIELD_VAL(REG_USBPLL_CP_SWRC, n)
#define REG_USBPLL_CP_PU_OP                 (1 << 15)

// REG_37
#define REG_USBPLL_CP_IUP_EN_SHIFT          0
#define REG_USBPLL_CP_IUP_EN_MASK           (0x7 << REG_USBPLL_CP_IUP_EN_SHIFT)
#define REG_USBPLL_CP_IUP_EN(n)             BITFIELD_VAL(REG_USBPLL_CP_IUP_EN, n)
#define REG_USBPLL_CP_IDN_EN_SHIFT          3
#define REG_USBPLL_CP_IDN_EN_MASK           (0x7 << REG_USBPLL_CP_IDN_EN_SHIFT)
#define REG_USBPLL_CP_IDN_EN(n)             BITFIELD_VAL(REG_USBPLL_CP_IDN_EN, n)
#define REG_USBPLL_CP_IOFST_EN_SHIFT        6
#define REG_USBPLL_CP_IOFST_EN_MASK         (0x7 << REG_USBPLL_CP_IOFST_EN_SHIFT)
#define REG_USBPLL_CP_IOFST_EN(n)           BITFIELD_VAL(REG_USBPLL_CP_IOFST_EN, n)
#define REG_USBPLL_CP_IC_VCOBIAS_EN_SHIFT   9
#define REG_USBPLL_CP_IC_VCOBIAS_EN_MASK    (0x7 << REG_USBPLL_CP_IC_VCOBIAS_EN_SHIFT)
#define REG_USBPLL_CP_IC_VCOBIAS_EN(n)      BITFIELD_VAL(REG_USBPLL_CP_IC_VCOBIAS_EN, n)

// REG_38
#define REG_USBPLL_LPF_SWRC_SHIFT           0
#define REG_USBPLL_LPF_SWRC_MASK            (0x3 << REG_USBPLL_LPF_SWRC_SHIFT)
#define REG_USBPLL_LPF_SWRC(n)              BITFIELD_VAL(REG_USBPLL_LPF_SWRC, n)
#define REG_USBPLL_LPF_NOTCH_BYP            (1 << 2)
#define REG_USBPLL_LPF_BW_SHIFT             3
#define REG_USBPLL_LPF_BW_MASK              (0x3 << REG_USBPLL_LPF_BW_SHIFT)
#define REG_USBPLL_LPF_BW(n)                BITFIELD_VAL(REG_USBPLL_LPF_BW, n)
#define REG_USBPLL_VCO_VRES_SHIFT           5
#define REG_USBPLL_VCO_VRES_MASK            (0x3F << REG_USBPLL_VCO_VRES_SHIFT)
#define REG_USBPLL_VCO_VRES(n)              BITFIELD_VAL(REG_USBPLL_VCO_VRES, n)

// REG_39
#define REG_USBPLL_VCO_BIAS_SHIFT           0
#define REG_USBPLL_VCO_BIAS_MASK            (0xF << REG_USBPLL_VCO_BIAS_SHIFT)
#define REG_USBPLL_VCO_BIAS(n)              BITFIELD_VAL(REG_USBPLL_VCO_BIAS, n)
#define REG_USBPLL_VCO_BIAS_RFLT_SHIFT      4
#define REG_USBPLL_VCO_BIAS_RFLT_MASK       (0xF << REG_USBPLL_VCO_BIAS_RFLT_SHIFT)
#define REG_USBPLL_VCO_BIAS_RFLT(n)         BITFIELD_VAL(REG_USBPLL_VCO_BIAS_RFLT, n)
#define REG_USBPLL_VCO_0_PU                 (1 << 8)
#define REG_USBPLL_VCO_1_PU                 (1 << 9)
#define REG_USBPLL_VCO_PATH_SEL             (1 << 10)

// REG_3A
#define REG_USBPLL_DIV_SWRC_SHIFT           0
#define REG_USBPLL_DIV_SWRC_MASK            (0x3 << REG_USBPLL_DIV_SWRC_SHIFT)
#define REG_USBPLL_DIV_SWRC(n)              BITFIELD_VAL(REG_USBPLL_DIV_SWRC, n)
#define REG_USBPLL_DIV_CAL_VCO_EN           (1 << 2)
#define REG_USBPLL_DIV_CK_SDM_SEL           (1 << 3)
#define REG_USBPLL_DIV_CK_SEL_SHIFT         4
#define REG_USBPLL_DIV_CK_SEL_MASK          (0x7 << REG_USBPLL_DIV_CK_SEL_SHIFT)
#define REG_USBPLL_DIV_CK_SEL(n)            BITFIELD_VAL(REG_USBPLL_DIV_CK_SEL, n)
#define REG_USBPLL_POSTDIVN_EN_USB          (1 << 7)
#define REG_USBPLL_PSTDIVN_AUX_RST_DR       (1 << 8)
#define REG_USBPLL_PSTDIVN_AUX_RST          (1 << 9)
#define REG_USBPLL_PSTDIVN_AUX_SHIFT        10
#define REG_USBPLL_PSTDIVN_AUX_MASK         (0xF << REG_USBPLL_PSTDIVN_AUX_SHIFT)
#define REG_USBPLL_PSTDIVN_AUX(n)           BITFIELD_VAL(REG_USBPLL_PSTDIVN_AUX, n)

// REG_3B
#define REG_USBPLL_POSTDIVN_SWRC_SHIFT      0
#define REG_USBPLL_POSTDIVN_SWRC_MASK       (0x3 << REG_USBPLL_POSTDIVN_SWRC_SHIFT)
#define REG_USBPLL_POSTDIVN_SWRC(n)         BITFIELD_VAL(REG_USBPLL_POSTDIVN_SWRC, n)
#define REG_USBPLL_POSTDIVN_DIVBYPASS       (1 << 2)
#define REG_USBPLL_POSTDIVN_DSI_SHIFT       3
#define REG_USBPLL_POSTDIVN_DSI_MASK        (0xF << REG_USBPLL_POSTDIVN_DSI_SHIFT)
#define REG_USBPLL_POSTDIVN_DSI(n)          BITFIELD_VAL(REG_USBPLL_POSTDIVN_DSI, n)
#define REG_USBPLL_POSTDIVN_DSI_RST         (1 << 7)
#define REG_USBPLL_POSTDIVN_SYS_SHIFT       8
#define REG_USBPLL_POSTDIVN_SYS_MASK        (0xF << REG_USBPLL_POSTDIVN_SYS_SHIFT)
#define REG_USBPLL_POSTDIVN_SYS(n)          BITFIELD_VAL(REG_USBPLL_POSTDIVN_SYS, n)
#define REG_USBPLL_POSTDIVN_SYS_RST         (1 << 12)
#define REG_USB_BBPLL_EPTA_GRANT_BT_IN      (1 << 13)
#define REG_USB_BBPLL_SDM_FREQWORD_EN       (1 << 14)
#define REG_USB_BBPLL_SDM_FREQWORD_32       (1 << 15)

// REG_3C
#define REG_USB_BBPLL_SDM_FREQWORD_15_0_SHIFT 0
#define REG_USB_BBPLL_SDM_FREQWORD_15_0_MASK (0xFFFF << REG_USB_BBPLL_SDM_FREQWORD_15_0_SHIFT)
#define REG_USB_BBPLL_SDM_FREQWORD_15_0(n)  BITFIELD_VAL(REG_USB_BBPLL_SDM_FREQWORD_15_0, n)

// REG_3D
#define REG_USB_BBPLL_SDM_FREQWORD_31_16_SHIFT 0
#define REG_USB_BBPLL_SDM_FREQWORD_31_16_MASK (0xFFFF << REG_USB_BBPLL_SDM_FREQWORD_31_16_SHIFT)
#define REG_USB_BBPLL_SDM_FREQWORD_31_16(n) BITFIELD_VAL(REG_USB_BBPLL_SDM_FREQWORD_31_16, n)

// REG_3E
#define REG_USB_BBPLL_DIV_INT_SHIFT         0
#define REG_USB_BBPLL_DIV_INT_MASK          (0xFF << REG_USB_BBPLL_DIV_INT_SHIFT)
#define REG_USB_BBPLL_DIV_INT(n)            BITFIELD_VAL(REG_USB_BBPLL_DIV_INT, n)
#define DIG_USB_BBPLL_DIV_INTE_SHIFT        8
#define DIG_USB_BBPLL_DIV_INTE_MASK         (0x7F << DIG_USB_BBPLL_DIV_INTE_SHIFT)
#define DIG_USB_BBPLL_DIV_INTE(n)           BITFIELD_VAL(DIG_USB_BBPLL_DIV_INTE, n)

// REG_3F
#define REG_USB_BBPLL_CLK_FBC_EDGE          (1 << 0)
#define REG_USB_BBPLL_INT_DEC_SEL_SHIFT     1
#define REG_USB_BBPLL_INT_DEC_SEL_MASK      (0x7 << REG_USB_BBPLL_INT_DEC_SEL_SHIFT)
#define REG_USB_BBPLL_INT_DEC_SEL(n)        BITFIELD_VAL(REG_USB_BBPLL_INT_DEC_SEL, n)
#define REG_USB_BBPLL_DITHER_BYPASS         (1 << 4)
#define REG_USB_BBPLL_PRESCALER_DEL_SHIFT   5
#define REG_USB_BBPLL_PRESCALER_DEL_MASK    (0xF << REG_USB_BBPLL_PRESCALER_DEL_SHIFT)
#define REG_USB_BBPLL_PRESCALER_DEL(n)      BITFIELD_VAL(REG_USB_BBPLL_PRESCALER_DEL, n)
#define REG_USB_BBPLL_DIV_DR                (1 << 9)
#define REG_USB_BBPLL_DIV_FRAC_SHIFT        10
#define REG_USB_BBPLL_DIV_FRAC_MASK         (0x3 << REG_USB_BBPLL_DIV_FRAC_SHIFT)
#define REG_USB_BBPLL_DIV_FRAC(n)           BITFIELD_VAL(REG_USB_BBPLL_DIV_FRAC, n)
#define REG_USB_BBPLL_WAIT_TIME_SHIFT       12
#define REG_USB_BBPLL_WAIT_TIME_MASK        (0x7 << REG_USB_BBPLL_WAIT_TIME_SHIFT)
#define REG_USB_BBPLL_WAIT_TIME(n)          BITFIELD_VAL(REG_USB_BBPLL_WAIT_TIME, n)

// REG_40
#define REG_USB_BBPLL_CAL_EN_DR             (1 << 0)
#define REG_USB_BBPLL_CAL_EN                (1 << 1)
#define REG_USB_BBPLL_24M_CNTNUM_SHIFT      2
#define REG_USB_BBPLL_24M_CNTNUM_MASK       (0xFF << REG_USB_BBPLL_24M_CNTNUM_SHIFT)
#define REG_USB_BBPLL_24M_CNTNUM(n)         BITFIELD_VAL(REG_USB_BBPLL_24M_CNTNUM, n)
#define DIG_USB_BBPLL_CAPT_SHIFT            10
#define DIG_USB_BBPLL_CAPT_MASK             (0x3F << DIG_USB_BBPLL_CAPT_SHIFT)
#define DIG_USB_BBPLL_CAPT(n)               BITFIELD_VAL(DIG_USB_BBPLL_CAPT, n)

// REG_41
#define REG_USB_BBPLL_240M_CNTNUM_SHIFT     0
#define REG_USB_BBPLL_240M_CNTNUM_MASK      (0x1FFF << REG_USB_BBPLL_240M_CNTNUM_SHIFT)
#define REG_USB_BBPLL_240M_CNTNUM(n)        BITFIELD_VAL(REG_USB_BBPLL_240M_CNTNUM, n)

// REG_42
#define REG_USB_BBPLL_VCO_CAPBANK_DR        (1 << 0)
#define REG_USB_BBPLL_VCO_CAPBANK_SHIFT     1
#define REG_USB_BBPLL_VCO_CAPBANK_MASK      (0x3F << REG_USB_BBPLL_VCO_CAPBANK_SHIFT)
#define REG_USB_BBPLL_VCO_CAPBANK(n)        BITFIELD_VAL(REG_USB_BBPLL_VCO_CAPBANK, n)
#define REG_USB_BBPLL_EPTA_GRANT_BT_DR      (1 << 7)
#define REG_USB_BBPLL_EPTA_GRANT_BT         (1 << 8)
#define REG_USB_BBPLL_EPTA_GRANT_BT_INV_EN  (1 << 9)
#define REG_USB_BBPLL_WF_1MS_PULSE_ALWAYS_ON (1 << 10)
#define REG_USB_BBPLL_BT_1MS_PULSE_ALWAYS_ON (1 << 11)
#define REG_USB_BBPLL_WF_1MS_PULSE_MODE     (1 << 12)
#define REG_USB_BBPLL_PU_DR                 (1 << 13)
#define REG_USB_BBPLL_PU                    (1 << 14)
#define REG_USB_BBPLL_AFTER_BG2G4_EN        (1 << 15)

// REG_43
#define REG_USBPLL_TIMING_T1_SHIFT          0
#define REG_USBPLL_TIMING_T1_MASK           (0xFF << REG_USBPLL_TIMING_T1_SHIFT)
#define REG_USBPLL_TIMING_T1(n)             BITFIELD_VAL(REG_USBPLL_TIMING_T1, n)
#define REG_USBPLL_TIMING_T2_SHIFT          8
#define REG_USBPLL_TIMING_T2_MASK           (0xFF << REG_USBPLL_TIMING_T2_SHIFT)
#define REG_USBPLL_TIMING_T2(n)             BITFIELD_VAL(REG_USBPLL_TIMING_T2, n)

// REG_44
#define REG_USBPLL_TIMING_T3_SHIFT          0
#define REG_USBPLL_TIMING_T3_MASK           (0xFF << REG_USBPLL_TIMING_T3_SHIFT)
#define REG_USBPLL_TIMING_T3(n)             BITFIELD_VAL(REG_USBPLL_TIMING_T3, n)
#define REG_USBPLL_TIMING_T4_SHIFT          8
#define REG_USBPLL_TIMING_T4_MASK           (0xFF << REG_USBPLL_TIMING_T4_SHIFT)
#define REG_USBPLL_TIMING_T4(n)             BITFIELD_VAL(REG_USBPLL_TIMING_T4, n)

// REG_45
#define REG_USBPLL_TIMING_T5_SHIFT          0
#define REG_USBPLL_TIMING_T5_MASK           (0xFF << REG_USBPLL_TIMING_T5_SHIFT)
#define REG_USBPLL_TIMING_T5(n)             BITFIELD_VAL(REG_USBPLL_TIMING_T5, n)
#define REG_USB_BBPLL_UP_DELAY_CNT_SHIFT    8
#define REG_USB_BBPLL_UP_DELAY_CNT_MASK     (0xFF << REG_USB_BBPLL_UP_DELAY_CNT_SHIFT)
#define REG_USB_BBPLL_UP_DELAY_CNT(n)       BITFIELD_VAL(REG_USB_BBPLL_UP_DELAY_CNT, n)

// REG_46
#define REG_USBPLL_LDO_PU_DR                (1 << 0)
#define REG_USBPLL_LDO_PU                   (1 << 1)
#define REG_USBPLL_LDO_PRECHARGE_DR         (1 << 2)
#define REG_USBPLL_LDO_PRECHARGE            (1 << 3)
#define REG_USBPLL_VCO_PU_DR                (1 << 4)
#define REG_USBPLL_VCO_PU                   (1 << 5)
#define REG_USBPLL_CP_PU_DR                 (1 << 6)
#define REG_USBPLL_CP_PU                    (1 << 7)
#define REG_USBPLL_LPF_PRECHARGE_DR         (1 << 8)
#define REG_USBPLL_LPF_PRECHARGE            (1 << 9)
#define REG_USBPLL_SDM_CLK_SEL_DR           (1 << 10)
#define REG_USBPLL_SDM_CLK_SEL              (1 << 11)
#define REG_USBPLL_DIV_PU_DR                (1 << 12)
#define REG_USBPLL_DIV_PU                   (1 << 13)
#define REG_USBPLL_PDIV_PU_DR               (1 << 14)
#define REG_USBPLL_PDIV_PU                  (1 << 15)

// REG_47
#define REG_USBPLL_PDIV_RST_DR              (1 << 0)
#define REG_USBPLL_PDIV_RST                 (1 << 1)
#define REG_USBPLL_PFD_PU_DR                (1 << 2)
#define REG_USBPLL_PFD_PU                   (1 << 3)
#define REG_USBPLL_RSTB_DR                  (1 << 4)
#define REG_USBPLL_RSTB                     (1 << 5)
#define REG_USBPLL_RSTB_SSC_DR              (1 << 6)
#define REG_USBPLL_RSTB_SSC                 (1 << 7)
#define REG_USBPLL_PIN_INT_DFT_SHIFT        8
#define REG_USBPLL_PIN_INT_DFT_MASK         (0xFF << REG_USBPLL_PIN_INT_DFT_SHIFT)
#define REG_USBPLL_PIN_INT_DFT(n)           BITFIELD_VAL(REG_USBPLL_PIN_INT_DFT, n)

// REG_48
#define REG_USBPLL_PFD_RST_DR               (1 << 0)
#define REG_USBPLL_PFD_RST                  (1 << 1)
#define REG_USBPLL_CP_PRECHARGE_DR          (1 << 2)
#define REG_USBPLL_CP_PRECHARGE             (1 << 3)
#define REG_USBPLL_LPF_PU_DR                (1 << 4)
#define REG_USBPLL_LPF_PU                   (1 << 5)
#define REG_USBPLL_VCO_PRECHARGE_DR         (1 << 6)
#define REG_USBPLL_VCO_PRECHARGE            (1 << 7)
#define REG_USBPLL_DIV_RST_DR               (1 << 8)
#define REG_USBPLL_DIV_RST                  (1 << 9)
#define REG_USBPLL_POSTDIV_PU_DR            (1 << 10)
#define REG_USBPLL_POSTDIV_PU               (1 << 11)
#define REG_USBPLL_PSTDIV_RSTN_ADC_DR       (1 << 12)
#define REG_USBPLL_PSTDIV_RSTN_ADC          (1 << 13)
#define REG_USBPLL_PSTDIV_CORE_RST_DR       (1 << 14)
#define REG_USBPLL_PSTDIV_CORE_RST          (1 << 15)

// REG_49
#define REG_USBPLL_PSTDIV_RSTN_DAC_DR       (1 << 0)
#define REG_USBPLL_PSTDIV_RSTN_DAC          (1 << 1)
#define REG_USBPLL_PSTDIV_WIFI_RST_DR       (1 << 2)
#define REG_USBPLL_PSTDIV_WIFI_RST          (1 << 3)
#define REG_USBPLL_SDM_RESETN_DR            (1 << 4)
#define REG_USBPLL_SDM_RESETN               (1 << 5)
#define REG_USBPLL_CAL_RESETN_DR            (1 << 6)
#define REG_USBPLL_CAL_RESETN               (1 << 7)
#define REG_USBPLL_CAPBANK_CAL_BYPASS       (1 << 8)
#define REG_USBPLL_PIN_INT_DFT_DR           (1 << 9)
#define REG_USBPLL_VCO_CAPBANK_DONE         (1 << 10)
#define REG_USBPLL_VCO_CAL_EN               (1 << 11)
#define REG_USBPLL_VCO_CNT_EN               (1 << 12)
#define REG_USBPLL_CST_SHIFT                13
#define REG_USBPLL_CST_MASK                 (0x7 << REG_USBPLL_CST_SHIFT)
#define REG_USBPLL_CST(n)                   BITFIELD_VAL(REG_USBPLL_CST, n)

// REG_4A
#define REG_USBPLL_PU_CNT_MAX_VALUE_SHIFT   0
#define REG_USBPLL_PU_CNT_MAX_VALUE_MASK    (0xFF << REG_USBPLL_PU_CNT_MAX_VALUE_SHIFT)
#define REG_USBPLL_PU_CNT_MAX_VALUE(n)      BITFIELD_VAL(REG_USBPLL_PU_CNT_MAX_VALUE, n)
#define REG_USBPLL_T1_DIV_RSTB_VALUE_SHIFT  8
#define REG_USBPLL_T1_DIV_RSTB_VALUE_MASK   (0x1F << REG_USBPLL_T1_DIV_RSTB_VALUE_SHIFT)
#define REG_USBPLL_T1_DIV_RSTB_VALUE(n)     BITFIELD_VAL(REG_USBPLL_T1_DIV_RSTB_VALUE, n)

#endif

