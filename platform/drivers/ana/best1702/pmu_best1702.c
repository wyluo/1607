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
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include CHIP_SPECIFIC_HDR(pmu_itn)
#include CHIP_SPECIFIC_HDR(rc)
#include CHIP_SPECIFIC_HDR(charger)
#include "analog.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_aud.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "usbphy.h"
#include "hal_psc.h"
#include "hal_bootmode.h"
#ifdef PMU_NTC_MONITOR
#ifndef NTC_MONITOR_USE_OSTIMER
#include "hwtimer_list.h"
#endif
#endif
#include "system_utils.h"
#ifdef COMPAT_1810P
#include "pmu_best1810p.h"
#endif
#ifdef COMPAT_1813
#include "pmu_best1813.h"
#endif
#ifdef COMPAT_1806P
#include "pmu_best1806p.h"
#endif

#define PMU_LDO_CALIB

// LDO soft start interval is about 1000 us
#define PMU_LDO_PU_STABLE_TIME_US           1800
#define PMU_DCDC_HW_RAMP_STABLE_TIME_US     200
#define PMU_DCDC_HW_RAMP_1_CLK_TIME_US      40
#define PMU_VANA_STABLE_TIME_US             10
#define PMU_VCORE_STABLE_TIME_US            10
#define PMU_BUCK_VEXT_PU_STABLE_TIME_US     200

// External 32.768KHz stable time(ms)
#define PMU_EXT_32K_STABLE_TIME             300
#define PMU_CLK_SWITCH_STABLE_TIME          1

/* 1810P REG END */
// 00   PMU_REG_METAL_ID
#define CHIPID_SHIFT                        4
#define CHIPID_MASK                         (0xFFF << CHIPID_SHIFT)
#define CHIPID(n)                           BITFIELD_VAL(CHIPID, n)
#define REVID_SHIFT                         0
#define REVID_MASK                          (0xF << REVID_SHIFT)
#define REVID(n)                            BITFIELD_VAL(REVID, n)
/* 1810P REG END */

#define PMU_LDO_VCORE_DEFAULT_VOLT_MV       ((pmu_type == PMU_CHIP_TYPE_1810P) ? 750 : 800)

#define MAX_DCDC1_VBIT_VAL                  (0xFF)
#define MAX_DCDC2_VBIT_VAL                  (0xFF)
#define MAX_DCDC3_VBIT_VAL                  (0xFF)
#define MAX_BUCK_VEXT_VBIT_VAL              (0xFF)
#define MAX_LDO_VSENSOR_VBIT_VAL            (0x1FF)
#define MAX_LDO_VIO_VBIT_VAL                (0x1FF)
#define MAX_LDO_VUSB_VBIT_VAL               (0x1FF)
#define MAX_LDO_VBAT2VCORE_VBIT_VAL         (0x3F)
#define MAX_LDO_VCORE_L_VBIT_VAL            (0xFF)
#define MAX_XTAL_32K_CAPBIT_VAL             (0x1FF)

// PMU_VMIN_SEARCH
#define PMU_VMIN_SET_REG_ADDR               PMU1806_REG_RTC_LOAD_MIN_SEC_EN
#define PMU_VMIN_VCORE_SET_DONE             (1 << 15)
#define PMU_VMIN_VCORE_SET_PLUS             (1 << 14)
#define PMU_VMIN_VCORE_SET_OFFSET_SHIFT     0
#define PMU_VMIN_VCORE_SET_OFFSET_MASK      (0x1F << PMU_VMIN_VCORE_SET_OFFSET_SHIFT)
#define PMU_VMIN_VCORE_SET_OFFSET(n)        BITFIELD_VAL(PMU_VMIN_VCORE_SET_OFFSET, n)
#define PMU_VMIN_VCORE_L_SET_PLUS           (1 << 13)
#define PMU_VMIN_VCORE_L_SET_OFFSET_SHIFT   5
#define PMU_VMIN_VCORE_L_SET_OFFSET_MASK    (0x1F << PMU_VMIN_VCORE_L_SET_OFFSET_SHIFT)
#define PMU_VMIN_VCORE_L_SET_OFFSET(n)      BITFIELD_VAL(PMU_VMIN_VCORE_L_SET_OFFSET, n)

/* EFUSE */
// REG_CP_WAFER_CTX_XY
#define PMU_EFUSE_CP_WAFER_CTX_X_SHIFT      0
#define PMU_EFUSE_CP_WAFER_CTX_X_MASK       (0x7F << PMU_EFUSE_CP_WAFER_CTX_X_SHIFT)
#define PMU_EFUSE_CP_WAFER_CTX_X(n)         BITFIELD_VAL(PMU_EFUSE_CP_WAFER_CTX_X, n)
#define PMU_EFUSE_CP_WAFER_CTX_Y_SHIFT      7
#define PMU_EFUSE_CP_WAFER_CTX_Y_MASK       (0x7F << PMU_EFUSE_CP_WAFER_CTX_Y_SHIFT)
#define PMU_EFUSE_CP_WAFER_CTX_Y(n)         BITFIELD_VAL(PMU_EFUSE_CP_WAFER_CTX_Y, n)

// REG_CP_WAFER_CTX_ID
#define PMU_EFUSE_CP_WAFER_CTX_ID_SHIFT     0
#define PMU_EFUSE_CP_WAFER_CTX_ID_MASK      (0x1F << PMU_EFUSE_CP_WAFER_CTX_ID_SHIFT)
#define PMU_EFUSE_CP_WAFER_CTX_ID(n)        BITFIELD_VAL(PMU_EFUSE_CP_WAFER_CTX_ID, n)

// PMU_EFUSE_PAGE_9
#define PMU_EFUSE_DCDC4_COMP_SHIFT          0
#define PMU_EFUSE_DCDC4_COMP_MASK           (0xF << PMU_EFUSE_DCDC4_COMP_SHIFT)
#define PMU_EFUSE_DCDC4_COMP(n)             BITFIELD_VAL(PMU_EFUSE_DCDC4_COMP, n)
#define PMU_EFUSE_DCDC4_COMP_SIGN           (1 << 4)
#define PMU_EFUSE_DCDC4_LP_COMP_SHIFT       5
#define PMU_EFUSE_DCDC4_LP_COMP_MASK        (0xF << PMU_EFUSE_DCDC4_LP_COMP_SHIFT)
#define PMU_EFUSE_DCDC4_LP_COMP(n)          BITFIELD_VAL(PMU_EFUSE_DCDC4_LP_COMP, n)
#define PMU_EFUSE_DCDC4_LP_COMP_SIGN        (1 << 9)
#define PMU_EFUSE_PMU_REVID_SHIFT           10
#define PMU_EFUSE_PMU_REVID_MASK            (0x7 << PMU_EFUSE_PMU_REVID_SHIFT)
#define PMU_EFUSE_PMU_REVID(n)              BITFIELD_VAL(PMU_EFUSE_PMU_REVID, n)

// PMU_EFUSE_PAGE_A
#define PMU_EFUSE_ITN_DIG_L_COMP_SHIFT      0
#define PMU_EFUSE_ITN_DIG_L_COMP_MASK       (0x3F << PMU_EFUSE_ITN_DIG_L_COMP_SHIFT)
#define PMU_EFUSE_ITN_DIG_L_COMP(n)         BITFIELD_VAL(PMU_EFUSE_ITN_DIG_L_COMP, n)
#define PMU_EFUSE_ITN_DIG_L_COMP_SIGN       (1 << 6)

// PMU_EFUSE_PAGE_GPADC_MV 0x11
#define PMU_EFUSE_VCORE_OFFSET_VCOMP_SHIFT  0
#define PMU_EFUSE_VCORE_OFFSET_VCOMP_MASK   (0x1F << PMU_EFUSE_VCORE_OFFSET_VCOMP_SHIFT)
#define PMU_EFUSE_VCORE_OFFSET_VCOMP(n)     BITFIELD_VAL(PMU_EFUSE_VCORE_OFFSET_VCOMP, n)
#define PMU_EFUSE_VANA_OFFSET_VCOMP_SHIFT   5
#define PMU_EFUSE_VANA_OFFSET_VCOMP_MASK    (0x1F << PMU_EFUSE_VANA_OFFSET_VCOMP_SHIFT)
#define PMU_EFUSE_VANA_OFFSET_VCOMP(n)      BITFIELD_VAL(PMU_EFUSE_VANA_OFFSET_VCOMP, n)
#define PMU_EFUSE_VHPPA_OFFSET_VCOMP_SHIFT  10
#define PMU_EFUSE_VHPPA_OFFSET_VCOMP_MASK   (0x1F << PMU_EFUSE_VHPPA_OFFSET_VCOMP_SHIFT)
#define PMU_EFUSE_VHPPA_OFFSET_VCOMP(n)     BITFIELD_VAL(PMU_EFUSE_VHPPA_OFFSET_VCOMP, n)

// PMU_EFUSE_PAGE_13
#define PMU_EFUSE_DCDC1_COMP_NEW_VALID      (1 << 0)
#define PMU_EFUSE_DCDC1_COMP_NEW_SHIFT      1
#define PMU_EFUSE_DCDC1_COMP_NEW_MASK       (0x1F << PMU_EFUSE_DCDC1_COMP_NEW_SHIFT)
#define PMU_EFUSE_DCDC1_COMP_NEW(n)         BITFIELD_VAL(PMU_EFUSE_DCDC1_COMP_NEW, n)
#define PMU_EFUSE_DCDC1_COMP_NEW_SIGN       (1 << 6)
#define PMU_EFUSE_DCDC1_LP_COMP_NEW_SHIFT   7
#define PMU_EFUSE_DCDC1_LP_COMP_NEW_MASK    (0x1F << PMU_EFUSE_DCDC1_LP_COMP_NEW_SHIFT)
#define PMU_EFUSE_DCDC1_LP_COMP_NEW(n)      BITFIELD_VAL(PMU_EFUSE_DCDC1_LP_COMP_NEW, n)
#define PMU_EFUSE_DCDC1_LP_COMP_NEW_SIGN    (1 << 12)

// PMU_EFUSE_PAGE_16
#define PMU_EFUSE_VIO_COMP_SHIFT            0
#define PMU_EFUSE_VIO_COMP_MASK             (0x1F << PMU_EFUSE_VIO_COMP_SHIFT)
#define PMU_EFUSE_VIO_COMP(n)               BITFIELD_VAL(PMU_EFUSE_VIO_COMP, n)
#define PMU_EFUSE_VIO_COMP_SIGN             (1 << 5)
#define PMU_EFUSE_VIO_LP_COMP_SHIFT         6
#define PMU_EFUSE_VIO_LP_COMP_MASK          (0x1F << PMU_EFUSE_VIO_LP_COMP_SHIFT)
#define PMU_EFUSE_VIO_LP_COMP(n)            BITFIELD_VAL(PMU_EFUSE_VIO_LP_COMP, n)
#define PMU_EFUSE_VIO_LP_COMP_SIGN          (1 << 11)

// PMU_EFUSE_PAGE_17
#define PMU_EFUSE_VEXT_OFFSET_VCOMP_SHIFT   0
#define PMU_EFUSE_VEXT_OFFSET_VCOMP_MASK    (0x1F << PMU_EFUSE_VEXT_OFFSET_VCOMP_SHIFT)
#define PMU_EFUSE_VEXT_OFFSET_VCOMP(n)      BITFIELD_VAL(PMU_EFUSE_VEXT_OFFSET_VCOMP, n)

// PMU_EFUSE_PAGE_18
#define PMU_EFUSE_VSENSOR_COMP_SHIFT        0
#define PMU_EFUSE_VSENSOR_COMP_MASK         (0x1F << PMU_EFUSE_VSENSOR_COMP_SHIFT)
#define PMU_EFUSE_VSENSOR_COMP(n)           BITFIELD_VAL(PMU_EFUSE_VSENSOR_COMP, n)
#define PMU_EFUSE_VSENSOR_COMP_SIGN         (1 << 5)
#define PMU_EFUSE_VUSB_COMP_SHIFT           6
#define PMU_EFUSE_VUSB_COMP_MASK            (0x1F << PMU_EFUSE_VUSB_COMP_SHIFT)
#define PMU_EFUSE_VUSB_COMP(n)              BITFIELD_VAL(PMU_EFUSE_VUSB_COMP, n)
#define PMU_EFUSE_VUSB_COMP_SIGN            (1 << 11)

// PMU_EFUSE_PAGE_19
#define PMU_EFUSE_VSENSOR_LP_COMP_SHIFT     0
#define PMU_EFUSE_VSENSOR_LP_COMP_MASK      (0x1F << PMU_EFUSE_VSENSOR_LP_COMP_SHIFT)
#define PMU_EFUSE_VSENSOR_LP_COMP(n)        BITFIELD_VAL(PMU_EFUSE_VSENSOR_LP_COMP, n)
#define PMU_EFUSE_VSENSOR_LP_COMP_SIGN      (1 << 5)
#define PMU_EFUSE_VUSB_LP_COMP_SHIFT        6
#define PMU_EFUSE_VUSB_LP_COMP_MASK         (0x1F << PMU_EFUSE_VUSB_LP_COMP_SHIFT)
#define PMU_EFUSE_VUSB_LP_COMP(n)           BITFIELD_VAL(PMU_EFUSE_VUSB_LP_COMP, n)
#define PMU_EFUSE_VUSB_LP_COMP_SIGN         (1 << 11)

// PMU_EFUSE_PAGE_1A
#define PMU_EFUSE_EXT_DIG_L_COMP_SHIFT      0
#define PMU_EFUSE_EXT_DIG_L_COMP_MASK       (0x3F << PMU_EFUSE_EXT_DIG_L_COMP_SHIFT)
#define PMU_EFUSE_EXT_DIG_L_COMP(n)         BITFIELD_VAL(PMU_EFUSE_EXT_DIG_L_COMP, n)
#define PMU_EFUSE_EXT_DIG_L_COMP_SIGN       (1 << 6)
#define PMU_EFUSE_EXT_DIG_L_LP_COMP_SHIFT   7
#define PMU_EFUSE_EXT_DIG_L_LP_COMP_MASK    (0x3F << PMU_EFUSE_EXT_DIG_L_LP_COMP_SHIFT)
#define PMU_EFUSE_EXT_DIG_L_LP_COMP(n)      BITFIELD_VAL(PMU_EFUSE_EXT_DIG_L_LP_COMP, n)
#define PMU_EFUSE_EXT_DIG_L_LP_COMP_SIGN    (1 << 13)
#define PMU_EFUSE_LPO_V2_CFG                (1 << 14)

// PMU_EFUSE_PAGE_32
#define PMU_EFUSE_TX_2_POINT_HV_L_LIMIT_SHIFT 5
#define PMU_EFUSE_TX_2_POINT_HV_L_LIMIT_MASK  (0x1F << PMU_EFUSE_TX_2_POINT_HV_L_LIMIT_SHIFT)
#define PMU_EFUSE_TX_2_POINT_HV_L_LIMIT(n)    BITFIELD_VAL(PMU_EFUSE_TX_2_POINT_HV_L_LIMIT, n)

// PMU_EFUSE_PAGE_33
#define PMU_EFUSE_TX_2_POINT_LV_H_LIMIT_SHIFT 0
#define PMU_EFUSE_TX_2_POINT_LV_H_LIMIT_MASK  (0x1F << PMU_EFUSE_TX_2_POINT_LV_H_LIMIT_SHIFT)
#define PMU_EFUSE_TX_2_POINT_LV_H_LIMIT(n)    BITFIELD_VAL(PMU_EFUSE_TX_2_POINT_LV_H_LIMIT, n)
#define PMU_EFUSE_TX_2_POINT_LV_L_LIMIT_SHIFT 5
#define PMU_EFUSE_TX_2_POINT_LV_L_LIMIT_MASK  (0x1F << PMU_EFUSE_TX_2_POINT_LV_L_LIMIT_SHIFT)
#define PMU_EFUSE_TX_2_POINT_LV_L_LIMIT(n)    BITFIELD_VAL(PMU_EFUSE_TX_2_POINT_LV_L_LIMIT, n)

// PMU_EFUSE_PAGE_35
#define PMU_EFUSE_VMIN_VALID                (1 << 4)

// PMU_EFUSE_PAGE_3D
#define PMU_EFUSE_VDIG_CODEC_COMP_SIGN      (1 << 3)
#define PMU_EFUSE_VDIG_CODEC_COMP_SHIFT     0
#define PMU_EFUSE_VDIG_CODEC_COMP_MASK      (0x7 << PMU_EFUSE_VDIG_CODEC_COMP_SHIFT)
#define PMU_EFUSE_VDIG_CODEC_COMP(n)        BITFIELD_VAL(PMU_EFUSE_VDIG_CODEC_COMP, n)

// PMU_EFUSE_PAGE_3E
#define PMU_EFUSE_BUCK_VANA_IS_GAIN_SHIFT    0
#define PMU_EFUSE_BUCK_VANA_IS_GAIN_MASK     (0x7 << PMU_EFUSE_BUCK_VANA_IS_GAIN_SHIFT)
#define PMU_EFUSE_BUCK_VANA_IS_GAIN(n)       BITFIELD_VAL(PMU_EFUSE_BUCK_VANA_IS_GAIN, n)
#define PMU_EFUSE_BUCK_VANA_BURST_THRESHOLD_SHIFT    3
#define PMU_EFUSE_BUCK_VANA_BURST_THRESHOLD_MASK     (0x1F << PMU_EFUSE_BUCK_VANA_BURST_THRESHOLD_SHIFT)
#define PMU_EFUSE_BUCK_VANA_BURST_THRESHOLD(n)       BITFIELD_VAL(PMU_EFUSE_BUCK_VANA_BURST_THRESHOLD, n)
#define PMU_EFUSE_BUCK_VANA_V_COMP_SHIFT    8
#define PMU_EFUSE_BUCK_VANA_V_COMP_MASK     (0x1F << PMU_EFUSE_BUCK_VANA_V_COMP_SHIFT)
#define PMU_EFUSE_BUCK_VANA_V_COMP(n)       BITFIELD_VAL(PMU_EFUSE_BUCK_VANA_V_COMP, n)
#define PMU_EFUSE_BUCK_VANA_V_SIGN          (1 << 13)

// PMU_EXT_EFUSE_PAGE_RESERVED_7
#define PMU_EXT_EFUSE_VOLTAGE_DETECT_EN     (1 << 0)
#define PMU_EXT_EFUSE_CURRENT_DETECT_EN     (1 << 1)
/* EFUSE END */

/* ITN_PMU */
// REG_017
#define ITNPMU_REG_LDO_VCORE_L_BYPASS_DR    (1 << 9)
#define ITNPMU_REG_LDO_VCORE_L_BYPASS       (1 << 8)
/* ITN_PMU END */

/* RF_REG */
// RF_291
#define REG_BT_BBPLL_DBL_X2_MODE            (1 << 0)

// RF_292
#define REG_BT_BBPLL_VRES_VCO_SHIFT         12
#define REG_BT_BBPLL_VRES_VCO_MASK          (0xF << REG_BT_BBPLL_VRES_VCO_SHIFT)
#define REG_BT_BBPLL_VRES_VCO(n)            BITFIELD_VAL(REG_BT_BBPLL_VRES_VCO, n)

// RF_293
#define REG_BT_BBPLL_SDM_FREQWORD_EN        (1 << 14)

// RF_29D
#define REG_BT_BBPLL_INT_DEC_SEL_SHIFT      0
#define REG_BT_BBPLL_INT_DEC_SEL_MASK       (0xF << REG_BT_BBPLL_INT_DEC_SEL_SHIFT)
#define REG_BT_BBPLL_INT_DEC_SEL(n)         BITFIELD_VAL(REG_BT_BBPLL_INT_DEC_SEL, n)

// RF_29D
#define REG_BT_BBPLL_CAL_240M_CNTNUM_SHIFT  0
#define REG_BT_BBPLL_CAL_240M_CNTNUM_MASK   (0x1FFF << REG_BT_BBPLL_CAL_240M_CNTNUM_SHIFT)
#define REG_BT_BBPLL_CAL_240M_CNTNUM(n)     BITFIELD_VAL(REG_BT_BBPLL_CAL_240M_CNTNUM, n)

// RF_29E
#define REG_BT_BBPLL_SDM_FREQWORD_32        (1 << 15)

// RF_2A8
#define REG_BT_BBPLL_DIVN_DSI_SHIFT         8
#define REG_BT_BBPLL_DIVN_DSI_MASK          (0xF << REG_BT_BBPLL_DIVN_DSI_SHIFT)
#define REG_BT_BBPLL_DIVN_DSI(n)            BITFIELD_VAL(REG_BT_BBPLL_DIVN_DSI, n)
#define REG_BT_BBPLL_DIVN_DIG_SHIFT         4
#define REG_BT_BBPLL_DIVN_DIG_MASK          (0xF << REG_BT_BBPLL_DIVN_DIG_SHIFT)
#define REG_BT_BBPLL_DIVN_DIG(n)            BITFIELD_VAL(REG_BT_BBPLL_DIVN_DIG, n)
#define REG_BT_BBPLL_DIVN_CODEC_SHIFT       0
#define REG_BT_BBPLL_DIVN_CODEC_MASK        (0xF << REG_BT_BBPLL_DIVN_CODEC_SHIFT)
#define REG_BT_BBPLL_DIVN_CODEC(n)          BITFIELD_VAL(REG_BT_BBPLL_DIVN_CODEC, n)

// RF_2B8
#define REG_BT_XTAL_MDLL_LPF_PRECH_BIAS_SHIFT  8
#define REG_BT_XTAL_MDLL_LPF_PRECH_BIAS_MASK   (0x7 << REG_BT_XTAL_MDLL_LPF_PRECH_BIAS_SHIFT)
#define REG_BT_XTAL_MDLL_LPF_PRECH_BIAS(n)     BITFIELD_VAL(REG_BT_XTAL_MDLL_LPF_PRECH_BIAS, n)
#define REG_BT_XTAL_MDLL_DLL_CORE_SWRC_SHIFT   0
#define REG_BT_XTAL_MDLL_DLL_CORE_SWRC_MASK    (0x7 << REG_BT_XTAL_MDLL_DLL_CORE_SWRC_SHIFT)
#define REG_BT_XTAL_MDLL_DLL_CORE_SWRC(n)      BITFIELD_VAL(REG_BT_XTAL_MDLL_DLL_CORE_SWRC, n)

// RF_2C3
#define REG_BT_BBPLL_DIV_DSI_BYPASS         (1 << 14)
#define REG_BT_BBPLL_DIV_DIG_BYPASS         (1 << 13)

// RF2_006
#define REG_PU_BT_XTAL_DLY_SHIFT            0
#define REG_PU_BT_XTAL_DLY_MASK             (0x3FF << REG_PU_BT_XTAL_DLY_SHIFT)
#define REG_PU_BT_XTAL_DLY(n)               BITFIELD_VAL(REG_PU_BT_XTAL_DLY, n)

//RF2_00C
#define REG_SEL_24M_CLK_PUOSC               (1 << 11)
#define REG_SEL_24M_CLK_PUOSC_DR            (1 << 10)


// REG2_050
#define REG_XTAL_MAIN_ICORE_SEL_SHIFT       7
#define REG_XTAL_MAIN_ICORE_SEL_MASK        (0x1F << REG_XTAL_MAIN_ICORE_SEL_SHIFT)
#define REG_XTAL_MAIN_ICORE_SEL(n)          BITFIELD_VAL(REG_XTAL_MAIN_ICORE_SEL, n)
#define REG_XTAL_PULLDOWN_EN                (1 << 0)

// REG2_066
#define REG_XTAL_MAIN_CMOM_SHORT_EN         (1 << 8)

// RF_097
#define REG_BBPLL_PSTDIV_SEL_DIGCLK         (1 << 3)
/* RF_REG END */

/* ANA_REG */
// REG_081
#define REG_PD_SPI_SDO_PMU_SHIFT            0
#define REG_PD_SPI_SDO_PMU_MASK             (0x3 << REG_PD_SPI_SDO_PMU_SHIFT)
#define REG_PD_SPI_SDO_PMU(n)               BITFIELD_VAL(REG_PD_SPI_SDO_PMU, n)
/* ANA_REG END */

#define PMU_NTC_VOLT2TEMP_VTHREM_K          ((pmu_type == PMU_CHIP_TYPE_1810P) ? 385 : 377)

#define REG_CP_WAFER_CTX_XY                 PMU_EFUSE_PAGE_B
#define REG_CP_WAFER_CTX_ID                 PMU_EFUSE_PAGE_C

enum PMU_REG_T {
    // EXTPMU
    PMU_REG_METAL_ID            = EXTPMU_REG(0x00),
    PMU_REG_METAL_ID_V2         = EXTPMU_REG(0x01),
    PMU_REG_REV_ID_V2           = EXTPMU_REG(0x02),

    // ITNPMU
    PMU_REG_ITNPMU_00           = ITNPMU_REG(0x00),
    PMU_REG_ITNPMU_17           = ITNPMU_REG(0x17),

    // ANA
    PMU_REG_ANA_00              = ANA_REG(0x00),
    PMU_REG_ANA_81              = ANA_REG(0x81),

    // RF
    PMU_REG_RF_00               = RF_REG(0x00),
    PMU_REG_RF2_06              = RF2_REG(0x06),
    PMU_REG_RF2_0C              = RF2_REG(0x0C),
    PMU_REG_RF2_50              = RF2_REG(0x50),
    PMU_REG_RF2_66              = RF2_REG(0x66),
    PMU_REG_RF2_87              = RF2_REG(0x87),
    PMU_REG_RF2_88              = RF2_REG(0x88),
    PMU_REG_RF2_89              = RF2_REG(0x89),
    PMU_REG_RF2_8A              = RF2_REG(0x8A),
    PMU_REG_RF2_91              = RF2_REG(0x91),
    PMU_REG_RF2_92              = RF2_REG(0x92),
    PMU_REG_RF2_93              = RF2_REG(0x93),
    PMU_REG_RF2_97              = RF2_REG(0x97),
    PMU_REG_RF2_9C              = RF2_REG(0x9C),
    PMU_REG_RF2_9D              = RF2_REG(0x9D),
    PMU_REG_RF2_9E              = RF2_REG(0x9E),
    PMU_REG_RF2_9F              = RF2_REG(0x9F),
    PMU_REG_RF2_A0              = RF2_REG(0xA0),
    PMU_REG_RF2_A8              = RF2_REG(0xA8),
    PMU_REG_RF2_B8              = RF2_REG(0xB8),
    PMU_REG_RF2_C3              = RF2_REG(0xC3),

    // 1810p CHARGER
    PMU1810P_CHG_REG_00         = EXTCHG_REG(0x00),
};

enum PMU_VCORE_REQ_T {
    PMU_VCORE_FLASH_WRITE_ENABLED   = (1 << 0),
    PMU_VCORE_FLASH_FREQ_HIGH       = (1 << 1),
    PMU_VCORE_USB_HS_ENABLED        = (1 << 2),
    PMU_VCORE_SYS_FREQ_MEDIUM_LOW   = (1 << 3),
    PMU_VCORE_SYS_FREQ_MEDIUM       = (1 << 4),
    PMU_VCORE_SYS_FREQ_HIGH         = (1 << 5),
    PMU_VCORE_RS_FREQ_HIGH          = (1 << 6),
    PMU_VCORE_RS_ADC_FREQ_HIGH      = (1 << 7),
    PMU_VCORE_IIR_FREQ_HIGH         = (1 << 8),
    PMU_VCORE_IIR_EQ_FREQ_HIGH      = (1 << 9),
    PMU_VCORE_FIR_FREQ_HIGH         = (1 << 10),
    PMU_VCORE_PSRAM_FREQ_HIGH       = (1 << 11),
    PMU_VCORE_PSRAM_FREQ_MEDIUM     = (1 << 12),
    PMU_VCORE_AXI_FREQ_MEDIUM_LOW   = (1 << 13),
    PMU_VCORE_AXI_FREQ_MEDIUM       = (1 << 14),
    PMU_VCORE_AXI_FREQ_HIGH         = (1 << 15),
    PMU_VCORE_PMU_RESET             = (1 << 16),
    PMU_VCORE_BTC_FREQ_HIGH         = (1 << 21),
    PMU_VCORE_EFUSE_CTRL            = (1 << 22),
    PMU_VCORE_TEMPERATURE_LOW       = (1 << 23),
    PMU_VCORE_PSRAM1_FREQ_HIGH      = (1 << 24),
};

union BOOT_SETTINGS_T {
    struct {
        unsigned short usb_dld_dis      :1;
        unsigned short uart_dld_en      :1;
        unsigned short trace_en         :1;
        unsigned short pll_dis          :1;
        unsigned short uart_baud_div2   :1;
        unsigned short sec_freq_div2    :1;
        unsigned short crystal_freq     :2;
        unsigned short timeout_div      :2;
        unsigned short uart_connected   :1;
        unsigned short uart_1p8v        :1;
        unsigned short sec_eng_dis      :1;
        unsigned short sec_boot_struct  :1;
        unsigned short sec_check_ver    :1;
        unsigned short reserved         :1;
    };
    unsigned short reg;
};

#ifndef NO_EXT_PMU

#ifdef ANC_PROD_TEST
#define OPT_TYPE
#else
#define OPT_TYPE                        const
#endif

void hal_pmu_sleep_enable(unsigned char enable);

int hal_pmu_get_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short *efuse);

static void pmu_efuse_ctrl_config(int enable);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vcodec_mv = (uint16_t)(VCODEC_VOLT * 1000);

static BOOT_DATA_LOC POSSIBLY_UNUSED uint16_t vana_mv = (uint16_t)(VANA_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vext_mv = (uint16_t)(VEXT_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vusb_mv = (uint16_t)(VUSB_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vio_mv = (uint16_t)(VIO_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vsensor_mv = (uint16_t)(VSENSOR_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vext2vsensor2_mv = (uint16_t)(VEXT2VSENSOR2_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vext2vsensor3_mv = (uint16_t)(VEXT2VSENSOR3_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vext2vsensor4_mv = (uint16_t)(VEXT2VSENSOR4_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vext2vsensor5_mv = (uint16_t)(VEXT2VSENSOR5_VOLT * 1000);

static OPT_TYPE POSSIBLY_UNUSED uint16_t vaon_mv = (uint16_t)(VAON_VOLT * 1000);

static enum PMU_CHIP_TYPE_T BOOT_BSS_LOC pmu_type;

static enum HAL_CHIP_METAL_ID_T POSSIBLY_UNUSED BOOT_BSS_LOC pmu_metal_id;

static enum PMU_POWER_MODE_T BOOT_BSS_LOC pmu_power_mode;

static enum PMU_VCORE_REQ_T BOOT_BSS_LOC pmu_vcore_req;

static POSSIBLY_UNUSED enum HAL_CMU_FREQ_T BOOT_BSS_LOC pmu_sys_freq[HAL_CMU_CPU_QTY];

// Move all the data/bss invovled in pmu_open() to .sram_data/.sram_bss,
// so that pmu_open() can be called at the end of BootInit(),
// for data/bss is initialized after BootInit().

static uint8_t ana_act_dcdc = 0;
static uint8_t ana_lp_dcdc = 0;

static uint8_t dig_lp_ldo = 0;
static uint8_t dig_lp_dcdc = 0;
#ifdef SPLIT_CORE_M_CORE_L
static uint8_t dig_lp_logic = 0;
#endif

#if defined(DCDC_VOLT_HW_RAMP_ONLY)
SRAM_BSS_LOC
#else
const
#endif
static bool dcdc_ramp_en = false;

static uint16_t SRAM_BSS_DEF(ramp_map);

static PMU_DIG_SET_VOLT_CALLBACK_T pmu_dig_set_volt_callback;

static bool shipment_en = false;

static bool BOOT_BSS_LOC pmu_vcm_on = false;

static enum PMU_BOOT_CAUSE_T BOOT_BSS_LOC pmu_boot_reason;

static bool BOOT_BSS_LOC pmu_boot_first_pwr_up;

static uint16_t vusb_user_map;
STATIC_ASSERT(sizeof(vusb_user_map) * 8 >= PMU_VUSB_USER_QTY, "vusb_user_map size too small");

static enum PMU_VUSB_SW1_USER_T vusb_sw1_user_map;

static enum PMU_VUSB_SW2_USER_T vusb_sw2_user_map;

static enum PMU_VIO_USER_T vio_user_map;

static enum PMU_VSENSOR_USER_T vsensor_user_map;

static enum PMU_VEXT_USER_T vext_user_map;

#ifdef COMPAT_1810P
static enum PMU_VEXT2VSENSOR2_USER_T vext2vsensor2_user_map;

static enum PMU_VEXT2VSENSOR3_USER_T vext2vsensor3_user_map;

static enum PMU_VEXT2VSENSOR4_USER_T vext2vsensor4_user_map;

static enum PMU_VEXT2VSENSOR5_USER_T vext2vsensor5_user_map;

static enum PMU_VAON_USER_T vaon_user_map;
#endif

static const struct PMU_DRV_BOOT_OPS_T BOOT_BSS_LOC *drv_boot_ops = NULL;

static const struct PMU_DRV_OPS_T BOOT_BSS_LOC *drv_ops = NULL;

static uint8_t BOOT_BSS_LOC vmin_map;

static uint8_t BOOT_BSS_LOC tx2p_lv_type, tx2p_hv_type;

static bool BOOT_BSS_LOC tx2p_hv_mode;

#ifdef CAPSENSOR_ENABLE
static uint8_t cap_cs;
#endif

#ifdef PMU_NTC_MONITOR
static struct PMU_NTC_MONITOR_CTX_T ntc_monitor_ctx[PMU_NTC_USER_QTY];
static struct PMU_NTC_CTX_T ntc_ctx;
static bool ntc_irq_busy = false;
static void pmu_ntc_monitor_init(void);
#ifdef NTC_MONITOR_USE_OSTIMER
static void pmu_ntc_monitor_ostimer_handler(void const *param);
osTimerDef(ntc_monitor_ostimer, pmu_ntc_monitor_ostimer_handler);
static osTimerId ntc_monitor_ostimer_id = NULL;
#else
static HWTIMER_ID ntc_monitor_timer = NULL;
#endif
#endif

#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
static void pmu_hppa_dcdc_to_ldo(void);
static void pmu_vcore_l_bypass_enable(bool en);
#ifdef PMU_FORCE_LP_MODE
static void pmu_bandgap_cfg_reset(void);
#endif
#endif

#ifdef PMU_CLK_USE_EXT_CRYSTAL
enum XTAL_32K_CALIB_STATE_T {
    XTAL_32K_CALIB_STATE_NULL,
    XTAL_32K_CALIB_STATE_CALIB,
    XTAL_32K_CALIB_STATE_SET,
    XTAL_32K_CALIB_STATE_ROLLBACK,
};

static enum XTAL_32K_CALIB_STATE_T xtal_32k_calib_state = XTAL_32K_CALIB_STATE_NULL;
static uint32_t xtal_32k_calib_time;
static float xtal_32k_calib_prev_hz;
static uint16_t xtal_32k_calib_prev_capbit;
static bool xtal_32k_calib_prev_valid = false;
static const uint32_t xtal_32k_calib_intvl_ms = 200;
static const uint32_t xtal_32k_calib_stable_ms = 300;
static uint32_t BOOT_BSS_LOC xtal_32k_init_stime;
static int BOOT_BSS_LOC xtal_32k_already_init;
#endif

#if defined(_AUTO_TEST_)
static bool at_skip_shutdown = false;

void pmu_at_skip_shutdown(bool enable)
{
    at_skip_shutdown = enable;
}
#endif

#ifdef RTC_CALENDAR
static void pmu_rtc_calendar_init(bool shutdown)
{
    if (drv_ops) {
        drv_ops->rtc_calendar_init(shutdown);
    }
}

int pmu_rtc_calendar_alarm_irq_handler_set(PMU_RTC_CALENDAR_IRQ_HANDLER_T handler)
{
    if (drv_ops) {
        return drv_ops->rtc_calendar_set_irq_handler(handler);
    }
    return -1;
}

int pmu_rtc_calendar_pwron_enable(bool en)
{
    if (drv_ops) {
        return drv_ops->rtc_calendar_poweron_enable(en);
    }
    return -1;
}

int pmu_rtc_calendar_alarm_clear(void)
{
    if (drv_ops) {
        return drv_ops->rtc_calendar_alarm_clear();
    }
    return -1;
}

int pmu_rtc_calendar_alarm_set(struct RTC_CALENDAR_FORMAT_T *alarm_set)
{
    if (drv_ops) {
        return drv_ops->rtc_calendar_set_alarm(alarm_set);
    }
    return -1;
}

int pmu_rtc_calendar_alarm_get(struct RTC_CALENDAR_FORMAT_T *alarm_get)
{
    if (drv_ops) {
        return drv_ops->rtc_calendar_get_alarm(alarm_get);
    }
    return -1;
}

int pmu_rtc_calendar_set(struct RTC_CALENDAR_FORMAT_T *calendar_set)
{
    if (drv_ops) {
        return drv_ops->rtc_calendar_set(calendar_set);
    }
    return -1;
}

int pmu_rtc_calendar_get(struct RTC_CALENDAR_FORMAT_T *calendar_get)
{
    if (drv_ops) {
        return drv_ops->rtc_calendar_get(calendar_get);
    }
    return -1;
}
#endif

int BOOT_TEXT_SRAM_LOC pmu_get_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short *efuse)
{
    int ret;

    pmu_efuse_ctrl_config(1);

    ret = hal_pmu_get_efuse(page, efuse);

    pmu_efuse_ctrl_config(0);

    return ret;
}

unsigned short pmu_reg_val_add(unsigned short val, int delta, unsigned short max)
{
    int result = val + delta;

    if (result > max) {
        result = max;
    } else if (result < 0) {
        result = 0;
    }

    return (unsigned short)result;
}

#ifdef PMU_LDO_CALIB
static int8_t pmu_ldo_dig_m_comp = 0;
static int8_t pmu_ldo_lp_m_comp = 0;
static int8_t pmu_ldo_dig_l_comp = 0;
static int8_t pmu_ldo_lp_dig_l_comp = 0;
static int8_t pmu_ldo_sensor_comp = 0;
static int8_t pmu_ldo_lp_sensor_comp = 0;
static int8_t pmu_ldo_usb_comp = 0;
static int8_t pmu_ldo_lp_usb_comp = 0;
static int8_t pmu_ldo_vio_comp = 0;
static int8_t pmu_ldo_lp_vio_comp = 0;

void pmu_get_ldo_dig_calib_value(void)
{
    uint16_t val;

    pmu_get_efuse(PMU_EFUSE_PAGE_16, &val);
    pmu_ldo_vio_comp = GET_BITFIELD(val, PMU_EFUSE_VIO_COMP);
    if (val & PMU_EFUSE_VIO_COMP_SIGN) {
        pmu_ldo_vio_comp = -pmu_ldo_vio_comp;
    }
    pmu_ldo_lp_vio_comp = GET_BITFIELD(val, PMU_EFUSE_VIO_LP_COMP);
    if (val & PMU_EFUSE_VIO_LP_COMP_SIGN) {
        pmu_ldo_lp_vio_comp = -pmu_ldo_lp_vio_comp;
    }

    pmu_get_efuse(PMU_EFUSE_PAGE_18, &val);
    pmu_ldo_sensor_comp = GET_BITFIELD(val, PMU_EFUSE_VSENSOR_COMP);
    if (val & PMU_EFUSE_VSENSOR_COMP_SIGN) {
        pmu_ldo_sensor_comp = -pmu_ldo_sensor_comp;
    }
    pmu_ldo_usb_comp = GET_BITFIELD(val, PMU_EFUSE_VUSB_COMP);
    if (val & PMU_EFUSE_VUSB_COMP_SIGN) {
        pmu_ldo_usb_comp = -pmu_ldo_usb_comp;
    }

    pmu_get_efuse(PMU_EFUSE_PAGE_19, &val);
    pmu_ldo_lp_sensor_comp = GET_BITFIELD(val, PMU_EFUSE_VSENSOR_LP_COMP);
    if (val & PMU_EFUSE_VSENSOR_LP_COMP_SIGN) {
        pmu_ldo_lp_sensor_comp = -pmu_ldo_lp_sensor_comp;
    }
    pmu_ldo_lp_usb_comp = GET_BITFIELD(val, PMU_EFUSE_VUSB_LP_COMP);
    if (val & PMU_EFUSE_VUSB_LP_COMP_SIGN) {
        pmu_ldo_lp_usb_comp = -pmu_ldo_lp_usb_comp;
    }

#ifdef SPLIT_CORE_M_CORE_L
#ifdef PMU_ITN_DIG_L_ON
    pmu_itn_get_ldo_dig_calib_value();
#endif
    pmu_get_efuse(PMU_EFUSE_PAGE_1A, &val);
    pmu_ldo_lp_dig_l_comp = GET_BITFIELD(val, PMU_EFUSE_EXT_DIG_L_LP_COMP);
    if (val & PMU_EFUSE_EXT_DIG_L_LP_COMP_SIGN) {
        pmu_ldo_lp_dig_l_comp = -pmu_ldo_lp_dig_l_comp;
    }
    pmu_ldo_dig_l_comp = GET_BITFIELD(val, PMU_EFUSE_EXT_DIG_L_COMP);
    if (val & PMU_EFUSE_EXT_DIG_L_COMP_SIGN) {
        pmu_ldo_dig_l_comp = -pmu_ldo_dig_l_comp;
    }
#endif

#ifdef FORCE_BIG_BANDGAP
    pmu_ldo_lp_m_comp = pmu_ldo_dig_m_comp;
    pmu_ldo_lp_sensor_comp = pmu_ldo_sensor_comp;
    pmu_ldo_lp_usb_comp = pmu_ldo_usb_comp;
    pmu_ldo_lp_dig_l_comp = pmu_ldo_dig_l_comp;
    pmu_ldo_lp_vio_comp = pmu_ldo_vio_comp;
#elif defined(PMU_FORCE_LP_MODE)
    pmu_ldo_dig_m_comp = pmu_ldo_lp_m_comp;
    pmu_ldo_sensor_comp = pmu_ldo_lp_sensor_comp;
    pmu_ldo_usb_comp = pmu_ldo_lp_usb_comp;
    pmu_ldo_dig_l_comp = pmu_ldo_lp_dig_l_comp;
    pmu_ldo_vio_comp = pmu_ldo_lp_vio_comp;
#endif
}
#endif

#ifdef PMU_DCDC_CALIB
union VOLT_COMP_T {
    struct VOLT_COMP_FIELD_T {
        uint16_t dcdc1_v: 5; //bit[4:0]: 0 ~ 31
        uint16_t dcdc1_f: 1; //bit[5]  : 1: negative, 0: positive;
        uint16_t dcdc2_v: 4; //bit[9:6]: 0 ~ 15
        uint16_t dcdc2_f: 1; //bit[10] :
        uint16_t dcdc3_v: 4; //bit[14:11]: 0 ~ 15
        uint16_t dcdc3_f: 1; //bit[15]
    } f;
    uint16_t v;
};

static int8_t pmu_dcdc_dig_comp = 0;
static int8_t pmu_dcdc_ana_comp = 0;
static int8_t pmu_dcdc_hppa_comp = 0;
static int8_t pmu_dcdc_classd_comp = 0;
static int8_t pmu_dcdc_vext_comp = 0;

static int8_t pmu_dig_lp_comp  = 0;
static int8_t pmu_ana_lp_comp  = 0;
static int8_t pmu_hppa_lp_comp = 0;
static int8_t pmu_classd_lp_comp = 0;
static int8_t pmu_vext_lp_comp = 0;

static POSSIBLY_UNUSED void pmu_get_dcdc_calib_value(void)
{
    union VOLT_COMP_T cv;
    uint16_t val;
    bool new_calib = false;

    pmu_get_efuse(PMU_EFUSE_PAGE_13, &val);
    new_calib = !!(val & PMU_EFUSE_DCDC1_COMP_NEW_VALID);
    if (new_calib) {
        pmu_dcdc_dig_comp = GET_BITFIELD(val, PMU_EFUSE_DCDC1_COMP_NEW);
        if (val & PMU_EFUSE_DCDC1_COMP_NEW_SIGN) {
            pmu_dcdc_dig_comp = -pmu_dcdc_dig_comp;
        }
        pmu_dig_lp_comp = GET_BITFIELD(val, PMU_EFUSE_DCDC1_LP_COMP_NEW);
        if (val & PMU_EFUSE_DCDC1_LP_COMP_NEW_SIGN) {
            pmu_dig_lp_comp = -pmu_dig_lp_comp;
        }
    }

    pmu_get_efuse(PMU_EFUSE_PAGE_7, &cv.v);
    if (!new_calib) {
        if (cv.f.dcdc1_f) { //digital
            pmu_dcdc_dig_comp = -(int8_t)(cv.f.dcdc1_v);
        } else {
            pmu_dcdc_dig_comp = (int8_t)(cv.f.dcdc1_v);
        }
    }
    if (cv.f.dcdc2_f) { //ana
        pmu_dcdc_ana_comp = -(int8_t)(cv.f.dcdc2_v);
    } else {
        pmu_dcdc_ana_comp = (int8_t)(cv.f.dcdc2_v);
    }
    if (cv.f.dcdc3_f) { //hppa
        pmu_dcdc_hppa_comp = -(int8_t)(cv.f.dcdc3_v);
    } else {
        pmu_dcdc_hppa_comp = (int8_t)(cv.f.dcdc3_v);
    }

    pmu_get_efuse(PMU_EFUSE_PAGE_8, &cv.v);
    if (!new_calib) {
        if (cv.f.dcdc1_f) { //digital
            pmu_dig_lp_comp = -(int8_t)(cv.f.dcdc1_v);
        } else {
            pmu_dig_lp_comp = (int8_t)(cv.f.dcdc1_v);
        }
    }
    if (cv.f.dcdc2_f) { //ana
        pmu_ana_lp_comp = -(int8_t)(cv.f.dcdc2_v);
    } else {
        pmu_ana_lp_comp = (int8_t)(cv.f.dcdc2_v);
    }
    if (cv.f.dcdc3_f) { //hppa
        pmu_hppa_lp_comp = -(int8_t)(cv.f.dcdc3_v);
    } else {
        pmu_hppa_lp_comp = (int8_t)(cv.f.dcdc3_v);
    }

    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_get_efuse(PMU_EFUSE_PAGE_9, &val);
        pmu_dcdc_vext_comp = GET_BITFIELD(val, PMU_EFUSE_DCDC4_COMP);
        if (val & PMU_EFUSE_DCDC4_COMP_SIGN) {
            pmu_dcdc_vext_comp = -pmu_dcdc_vext_comp;
        }
        pmu_vext_lp_comp = GET_BITFIELD(val, PMU_EFUSE_DCDC4_LP_COMP);
        if (val & PMU_EFUSE_DCDC4_LP_COMP_SIGN) {
            pmu_vext_lp_comp = -pmu_vext_lp_comp;
        }
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        pmu_get_efuse(PMU_EFUSE_PAGE_3E, &val);
        if (val) {
            pmu_ana_lp_comp = GET_BITFIELD(val, PMU_EFUSE_BUCK_VANA_V_COMP);
            if (val & PMU_EFUSE_BUCK_VANA_V_SIGN) {
                pmu_ana_lp_comp = -pmu_ana_lp_comp;
            }
            pmu_dcdc_ana_comp = pmu_ana_lp_comp;
        } else {
            // Old version chips
            pmu_1813_set_buck_vana_vref_sel_0p3(false);
        }
    }

#ifdef FORCE_BIG_BANDGAP
    pmu_dig_lp_comp  = pmu_dcdc_dig_comp;
    pmu_ana_lp_comp  = pmu_dcdc_ana_comp;
    pmu_hppa_lp_comp = pmu_dcdc_hppa_comp;
    pmu_classd_lp_comp = pmu_dcdc_classd_comp;
    pmu_vext_lp_comp = pmu_dcdc_vext_comp;
#elif defined(PMU_FORCE_LP_MODE)
    pmu_dcdc_dig_comp  = pmu_dig_lp_comp;
    pmu_dcdc_ana_comp  = pmu_ana_lp_comp;
    pmu_dcdc_hppa_comp = pmu_hppa_lp_comp;
    pmu_dcdc_classd_comp = pmu_classd_lp_comp;
    pmu_dcdc_vext_comp = pmu_vext_lp_comp;
#endif
}
#endif

#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU))
uint32_t BOOT_TEXT_FLASH_LOC read_hw_metal_id(void)
{
    uint16_t val;
    uint32_t metal_id;
    uint32_t chip_id;

    pmu_read(PMU_REG_METAL_ID, &val);

    chip_id = GET_BITFIELD(val, CHIPID);

    if (chip_id == 0x18D) {
        pmu_type = PMU_CHIP_TYPE_1813;
    } else if (chip_id == 0x18F) {
        pmu_read(PMU_REG_METAL_ID_V2, &val);
        if (val == 0x1050) {
            pmu_type = PMU_CHIP_TYPE_1810P;
        } else if (val == 0x650) {
            pmu_type = PMU_CHIP_TYPE_1806P;
        }
        pmu_read(PMU_REG_REV_ID_V2, &val);
    }

    pmu_metal_id = GET_BITFIELD(val, REVID);
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        hal_pmu_get_efuse(PMU_EFUSE_PAGE_9, &val);
        pmu_metal_id += GET_BITFIELD(val, PMU_EFUSE_PMU_REVID);
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_metal_id = HAL_CHIP_METAL_ID_1;
    }

    metal_id = hal_cmu_get_aon_revision_id();

    if (0) {
#ifdef COMPAT_1810P
    } else if (pmu_type == PMU_CHIP_TYPE_1810P) {
        drv_boot_ops = &pmu_1810p_drv_boot_ops;
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
        drv_ops = &pmu_1810p_drv_ops;
#endif
#endif
#ifdef COMPAT_1813
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        drv_boot_ops = &pmu_1813_drv_boot_ops;
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
        drv_ops = &pmu_1813_drv_ops;
#endif
#endif
#ifdef COMPAT_1806P
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        drv_boot_ops = &pmu_1806p_drv_boot_ops;
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
        drv_ops = &pmu_1806p_drv_ops;
#endif
#endif
    }

    // Package issue, 1702 pad_pmu_o_ext_saradc_clk short with GND
    // Default output is 1, output is 0 after clear bypass
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        hal_cmu_vad_saradc_clk_div_bypass_disable();
    }

    return metal_id;
}
#endif

static void BOOT_TEXT_FLASH_LOC pmu_boot_cause_init(void)
{
    union HAL_HW_BOOTMODE_T hw_bm;

    hw_bm = hal_hw_bootmode_get();

    if (hw_bm.watchdog) {
        pmu_boot_reason = PMU_BOOT_CAUSE_DIG_WDT;
    } else if (hw_bm.global) {
        pmu_boot_reason = PMU_BOOT_CAUSE_DIG_REBOOT;
    }

    if (drv_boot_ops) {
        drv_boot_ops->boot_cause_init(&pmu_boot_reason, &pmu_boot_first_pwr_up);
    }
}

enum PMU_BOOT_CAUSE_T pmu_boot_cause_get(void)
{
    return pmu_boot_reason;
}

bool pmu_boot_first_power_up(void)
{
    return pmu_boot_first_pwr_up;
}

void BOOT_TEXT_FLASH_LOC pmu_boot_init(void)
{
    uint16_t POSSIBLY_UNUSED val;

#ifdef NO_ISPI
    return;
#endif

#if defined(PROGRAMMER) && !defined(PROGRAMMER_INFLASH)
    if (usb_reopen) {
        // TODO: Init pmu/rf/ana settings that have no impact on USB (and sys freq)
        return;
    }
#endif

    // Init internal PMU
    pmu_itn_init();

    if (hal_get_chip_metal_id() == HAL_CHIP_METAL_ID_0 && vana_mv < 1100) {
        vana_mv = 1100;
    }

    if (drv_boot_ops) {
        struct PMU_MAIN_CTX_T ctx;

        ctx.vcodec_mv = vcodec_mv;
        ctx.vana_mv = vana_mv;
        ctx.vext_mv = vext_mv;
        ctx.ext_metal_id = pmu_metal_id;
        drv_boot_ops->get_main_ctx(&ctx);
    }

    pmu_boot_cause_init();

#ifdef PMU_ALREADY_INIT
    // Set vcore to the default state
    pmu_vcore_req |= PMU_VCORE_PMU_RESET;
#endif

    if (drv_boot_ops) {
        struct LPO_CAL_CFG_T cfg = {0, };

        if (pmu_type == PMU_CHIP_TYPE_1810P) {
            hal_pmu_get_efuse(PMU_EFUSE_PAGE_1A, &val);
            cfg.bias = (val & PMU_EFUSE_LPO_V2_CFG) ? 0xF : 0x8;
        }
        drv_boot_ops->boot_init(false, &cfg);
    }

#ifndef __WATCHER_DOG_RESET__
    pmu_wdt_stop();
#endif

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    if (drv_boot_ops) {
        drv_boot_ops->external_crystal_init(true, &xtal_32k_already_init);
        if (xtal_32k_already_init) {
            drv_boot_ops->clock_sel_ext32k(true);
        } else {
            xtal_32k_init_stime = hal_sys_timer_get();
        }
    }
#endif

    pmu_rf_ana_init();
}

#endif // !NO_EXT_PMU

uint16_t pmu_bbpll_get_ref(void)
{
    uint16_t val;
    uint16_t mult_coef;

    pmu_read(PMU_REG_RF2_91, &val);

    if (val & REG_BT_BBPLL_DBL_X2_MODE) {
        mult_coef = 2;
    } else {
        mult_coef = 1;
    }

    return mult_coef;
}

void BOOT_TEXT_FLASH_LOC pmu_bbpll_pll_update(uint64_t pll_cfg_val)
{
    uint16_t v[3];
    uint16_t val;

    v[0] = pll_cfg_val & 0xFFFF;
    v[1] = (pll_cfg_val >> 16) & 0xFFFF;
    v[2] = (pll_cfg_val >> 32) & 0x1;

    pmu_read(PMU_REG_RF2_93, &val);
    val &= ~REG_BT_BBPLL_SDM_FREQWORD_EN;
    pmu_write(PMU_REG_RF2_93, val);

    val = v[0];
    pmu_write(PMU_REG_RF2_9F, val);

    val = v[1];
    pmu_write(PMU_REG_RF2_A0, val);

    pmu_read(PMU_REG_RF2_9E, &val);
    if (v[2]) {
        val |= REG_BT_BBPLL_SDM_FREQWORD_32;
    } else {
        val &= ~REG_BT_BBPLL_SDM_FREQWORD_32;
    }
    pmu_write(PMU_REG_RF2_9E, val);

    pmu_read(PMU_REG_RF2_93, &val);
    val |= REG_BT_BBPLL_SDM_FREQWORD_EN;
    pmu_write(PMU_REG_RF2_93, val);
}

void pmu_bbpll_set_dig_div(uint32_t div)
{
}

void bbpll_set_ires(uint32_t ires)
{
}

void bbpll_auto_calib_ires(uint32_t codec_freq, uint32_t div)
{
}

#define CODEC_FREQ                  (48000 * 512)
#define PLL_DIV                     (16)
#define CRYSTAL                     (24000000)
#ifdef BBPLL_MHZ
#define BBPLL_FREQ                  (BBPLL_MHZ * 1000000)
#else
#define BBPLL_FREQ                  (CODEC_FREQ * PLL_DIV)
#endif
static void BOOT_TEXT_FLASH_LOC bbpll_init(void)
{
    uint16_t val, cnt_num;
    uint64_t PLL_cfg_val;
    uint32_t dsi_div;

    pmu_read(PMU_REG_RF2_91, &val);
    val &= ~REG_BT_BBPLL_DBL_X2_MODE;
    pmu_write(PMU_REG_RF2_91, val);

    PLL_cfg_val = ((uint64_t)(1 << 25) * BBPLL_FREQ + CRYSTAL / 2) / CRYSTAL;
    pmu_bbpll_pll_update(PLL_cfg_val);

    cnt_num = (BBPLL_FREQ + (CRYSTAL / 8)) / (CRYSTAL / 4);

    pmu_read(PMU_REG_RF2_9D, &val);
    val = SET_BITFIELD(val, REG_BT_BBPLL_CAL_240M_CNTNUM, cnt_num);
    pmu_write(PMU_REG_RF2_9D, val);

    pmu_read(PMU_REG_RF2_9C, &val);
    val = SET_BITFIELD(val, REG_BT_BBPLL_INT_DEC_SEL, 0x4);
    pmu_write(PMU_REG_RF2_9C, val);

    pmu_read(PMU_REG_RF2_92, &val);
    val = SET_BITFIELD(val, REG_BT_BBPLL_VRES_VCO, 0x8);
    pmu_write(PMU_REG_RF2_92, val);

#ifdef DSIPLL_MHZ
    dsi_div = ((BBPLL_FREQ / 1000000) + (DSIPLL_MHZ / 2))  / DSIPLL_MHZ;
    dsi_div = dsi_div > 0xF ? 0xF : dsi_div;
#else
    dsi_div = 2;
#endif

    pmu_read(PMU_REG_RF2_C3, &val);
#ifdef AUD_PLL_DOUBLE
    val |= REG_BT_BBPLL_DIV_DIG_BYPASS;
#endif
    if (dsi_div <= 1) {
        val |= REG_BT_BBPLL_DIV_DSI_BYPASS;
    }
    pmu_write(PMU_REG_RF2_C3, val);

    pmu_read(PMU_REG_RF2_A8, &val);
    val = SET_BITFIELD(val, REG_BT_BBPLL_DIVN_CODEC, 0x4);
    val = SET_BITFIELD(val, REG_BT_BBPLL_DIVN_DSI, dsi_div);
    val = SET_BITFIELD(val, REG_BT_BBPLL_DIVN_DIG, 0x2);
    pmu_write(PMU_REG_RF2_A8, val);
}

void BOOT_TEXT_FLASH_LOC pmu_rf_ana_init(void)
{
    uint16_t val;

#if (defined(PMU_FULL_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))) && !defined(PMU_ALREADY_INIT)
    // Reset RF
    pmu_write(PMU_REG_RF_00, 0xCAFE);
    pmu_write(PMU_REG_RF_00, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));

    // Reset ANA
    pmu_write(PMU_REG_ANA_00, 0xCAFE);
    pmu_write(PMU_REG_ANA_00, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));

    // Reset Charger
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_write(PMU1810P_CHG_REG_00, 0xCAFE);
        pmu_write(PMU1810P_CHG_REG_00, 0x5FEE);
        hal_sys_timer_delay(US_TO_TICKS(500));
    }
#endif

    // Ensure intf wt24m_cnt is smaller than dig wt24m_cnt.
    // If the dig clock is faster than the intf clock, it may crash, such as BTC wake-up.
    pmu_read(PMU_REG_RF2_06, &val);
    val = SET_BITFIELD(val, REG_PU_BT_XTAL_DLY, (LPU_TIMER_US(HAL_CMU_OSC_STABLE_TIME) - 7));
    pmu_write(PMU_REG_RF2_06, val);

    pmu_read(PMU_REG_RF2_50, &val);
    val = SET_BITFIELD(val, REG_XTAL_MAIN_ICORE_SEL, 0x8);
    val &= ~REG_XTAL_PULLDOWN_EN;
    pmu_write(PMU_REG_RF2_50, val);

    pmu_read(PMU_REG_RF2_66, &val);
    val |= REG_XTAL_MAIN_CMOM_SHORT_EN;
    pmu_write(PMU_REG_RF2_66, val);

    pmu_read(PMU_REG_RF2_0C, &val);
#ifndef XTAL_NORMAL_POWER_OFF
    // xtal power off quickly
    val &= ~(REG_SEL_24M_CLK_PUOSC_DR | REG_SEL_24M_CLK_PUOSC);
#else
    val = (val & ~REG_SEL_24M_CLK_PUOSC) | REG_SEL_24M_CLK_PUOSC_DR;
#endif
    pmu_write(PMU_REG_RF2_0C, val);

    // MDLL config
    pmu_read(PMU_REG_RF2_B8, &val);
    val = SET_BITFIELD(val, REG_BT_XTAL_MDLL_LPF_PRECH_BIAS, 0x4);
    val = SET_BITFIELD(val, REG_BT_XTAL_MDLL_DLL_CORE_SWRC, 0x4);
    pmu_write(PMU_REG_RF2_B8, val);

    bbpll_init();
#if defined(SYS_USE_USBPLL) || defined(DSI_USE_USBPLL) || defined(USB_HIGH_SPEED)
    usbpll_init();
#endif
}

BOOT_TEXT_FLASH_LOC
void pmu_usbpll_codec_clock_buf_config(int enable)
{
}

int pmu_get_security_value(union SECURITY_VALUE_T *val)
{
    int ret;

    val->reg = 0;

    ret = pmu_get_efuse(PMU_EFUSE_PAGE_SECURITY, &val->reg);
    if (ret) {
        // Error
        return ret;
    }

    return 0;
}

enum HAL_FLASH_ID_T pmu_get_boot_flash_ctrl_id(void)
{
#ifdef FLASH1_CTRL_BASE
    union SECURITY_VALUE_T security;

    pmu_get_security_value(&security);

    return (security.root.flash_id) ? HAL_FLASH_ID_1 : HAL_FLASH_ID_0;
#else
    return HAL_FLASH_ID_0;
#endif
}

#ifndef NO_EXT_PMU

static uint16_t BOOT_TEXT_SRAM_LOC pmu_vcore_l_mv_to_val(uint16_t mv)
{
#ifdef PMU_ITN_DIG_L_ON
    switch (mv) {
        case 900:
            return PMU_ITN_DIG_L_0_9V;
        case 875:
            return PMU_ITN_DIG_L_0_875V;
        case 850:
            return PMU_ITN_DIG_L_0_85V;
        case 825:
            return PMU_ITN_DIG_L_0_825V;
        case 800:
            return PMU_ITN_DIG_L_0_8V;
        case 775:
            return PMU_ITN_DIG_L_0_775V;
        case 750:
            return PMU_ITN_DIG_L_0_75V;
        case 725:
            return PMU_ITN_DIG_L_0_725V;
        case 700:
            return PMU_ITN_DIG_L_0_7V;
        case 675:
            return PMU_ITN_DIG_L_0_675V;
        case 650:
            return PMU_ITN_DIG_L_0_65V;
        case 625:
            return PMU_ITN_DIG_L_0_625V;
        case 620:
            return PMU_ITN_DIG_L_0_62V;
        case 600:
            return PMU_ITN_DIG_L_0_6V;
        case 580:
            return PMU_ITN_DIG_L_0_58V;
        case 575:
            return PMU_ITN_DIG_L_0_575V;
        case 550:
            return PMU_ITN_DIG_L_0_55V;
        case 525:
            return PMU_ITN_DIG_L_0_525V;
        case 500:
            return PMU_ITN_DIG_L_0_5V;
        default:
            ASSERT(false, "%s: Invalid volt! mv=%d", __func__, mv);
    }
#else
    if (drv_boot_ops) {
        return drv_boot_ops->logic_mv_to_val(mv);
    }
#endif

    // Can not reach here.
    return 0;
}

int BOOT_TEXT_SRAM_LOC pmu_ext_get_efuse(enum PMU_EXT_EFUSE_PAGE_T page, unsigned short *efuse)
{
    int ret = -3;

    *efuse = 0;

    if (drv_boot_ops) {
        ret = drv_boot_ops->get_ext_efuse(page, efuse);
    }

    return ret;
}

static void pmu_sys_ctrl(bool shutdown)
{
    uint32_t lock = int_lock();

    PMU_INFO_TRACE_IMM(0, "Start pmu %s", shutdown ? "shutdown" : "reboot");

#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
#ifdef RC_CLK_ENABLE
    hal_cmu_select_osc_clock(HAL_CMU_CLK_SEL_OSC_USER_SYS);
#endif
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_26M);
    pmu_vcore_req |= PMU_VCORE_PMU_RESET;
#ifdef SPLIT_CORE_M_CORE_L
    pmu_vcore_l_bypass_enable(true);
    hal_sys_timer_delay(MS_TO_TICKS(1));
#endif
#ifdef PMU_FORCE_LP_MODE
    pmu_bandgap_cfg_reset();
#endif
    pmu_hppa_dcdc_to_ldo();
    pmu_mode_change(PMU_POWER_MODE_LDO);
    hal_sys_timer_delay(MS_TO_TICKS(1));
#endif

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    if (drv_boot_ops) {
        if (xtal_32k_already_init) {
            drv_boot_ops->clock_sel_ext32k(false);
            hal_sys_timer_delay(MS_TO_TICKS(PMU_CLK_SWITCH_STABLE_TIME));
        }
    }
#endif

    // Reset PMU
    pmu_write(PMU_REG_METAL_ID, 0xCAFE);
    pmu_write(PMU_REG_METAL_ID, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));
    pmu_write(PMU_REG_ITNPMU_00, 0xCAFE);
    pmu_write(PMU_REG_ITNPMU_00, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));

    // Reset Charger
    // If remove reset charger before soft power off
    // Need consider recovery configurations that affect power consumption
    // e.g., acin_det_bias/acin_det_comp
    // if (pmu_type == PMU_CHIP_TYPE_1810P) {
    //     pmu_write(PMU1810P_CHG_REG_00, 0xCAFE);
    //     pmu_write(PMU1810P_CHG_REG_00, 0x5FEE);
    //     hal_sys_timer_delay(US_TO_TICKS(500));
    // }

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    if (drv_boot_ops) {
        if (xtal_32k_already_init) {
            drv_boot_ops->clock_sel_ext32k(true);
            hal_sys_timer_delay(MS_TO_TICKS(PMU_CLK_SWITCH_STABLE_TIME));
        }
    }
#endif

    if (shutdown) {
#if defined(_AUTO_TEST_)
        if (at_skip_shutdown) {
            hal_cmu_sys_reboot();
            return;
        }
#endif

#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
        if (
#if defined(CHG_OUT_PWRON) || defined(RTC_ENABLE) || defined(RTC_CALENDAR) || defined(PMU_CLK_USE_EXT_CRYSTAL)
            // lpo will be enabled
            true ||
#endif
            false) {
            pmu_wdt_stop();
        } else {
            pmu_wdt_config(3*1000, 3*1000);
            pmu_wdt_start();
        }
#endif
#ifdef RTC_CALENDAR
        pmu_rtc_calendar_init(true);
#endif
        if (drv_boot_ops) {
            drv_boot_ops->shutdown(shipment_en);
        }

        // If shutdown fail, do HW reset
        pmu_wdt_reboot();
    } else {
#if defined(PMU_FULL_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
        // CAUTION:
        // 1) Never reset RF because system or flash might be using X2/X4, which are off by default
        // 2) Never reset RF/ANA because system or flash might be using PLL, and the reset might cause clock glitch
        // TODO:
        // Restore BBPLL settings in RF
#endif
        // Enable vusb for usb download in ROM
        if (drv_boot_ops) {
            drv_boot_ops->boot_init_usb();
        }
    }

    while (1) {
        hal_cmu_sys_reboot();
        hal_sys_timer_delay(MS_TO_TICKS(50));
    }

    int_unlock(lock);
}

void pmu_shutdown(void)
{
    pmu_sys_ctrl(true);
}

void pmu_reboot(void)
{
    pmu_sys_ctrl(false);
}

void pmu_module_config(enum PMU_MODULE_T module,unsigned short is_manual,unsigned short ldo_on,unsigned short lp_mode,unsigned short dpmode)
{
    if (drv_ops) {
        drv_ops->module_config(module, is_manual, ldo_on, lp_mode, dpmode);
    }
}

#ifdef PMU_FORCE_LP_MODE
void pmu_module_force_lp_config(void)
{
    if (drv_ops) {
        drv_ops->module_force_lp_config();
    }
}
#endif

void pmu_module_set_volt(unsigned char module, unsigned short sleep_v,unsigned short normal_v)
{
    unsigned short rc_v = normal_v;

#ifdef PMU_LDO_CALIB
    if (module == PMU_BAT2DIG) {
        normal_v = pmu_reg_val_add(normal_v, pmu_ldo_dig_m_comp, MAX_LDO_VBAT2VCORE_VBIT_VAL);
        sleep_v = pmu_reg_val_add(sleep_v, pmu_ldo_lp_m_comp, MAX_LDO_VBAT2VCORE_VBIT_VAL);
        rc_v = pmu_reg_val_add(rc_v, pmu_ldo_lp_m_comp, MAX_LDO_VBAT2VCORE_VBIT_VAL);
    } else if (module == PMU_SENSOR) {
        normal_v = pmu_reg_val_add(normal_v, pmu_ldo_sensor_comp, MAX_LDO_VSENSOR_VBIT_VAL);
        sleep_v = pmu_reg_val_add(sleep_v, pmu_ldo_lp_sensor_comp, MAX_LDO_VSENSOR_VBIT_VAL);
        rc_v = pmu_reg_val_add(rc_v, pmu_ldo_lp_sensor_comp, MAX_LDO_VSENSOR_VBIT_VAL);
    } else if (module == PMU_USB) {
        normal_v = pmu_reg_val_add(normal_v, pmu_ldo_usb_comp, MAX_LDO_VUSB_VBIT_VAL);
        sleep_v = pmu_reg_val_add(sleep_v, pmu_ldo_lp_usb_comp, MAX_LDO_VUSB_VBIT_VAL);
        rc_v = pmu_reg_val_add(rc_v, pmu_ldo_lp_usb_comp, MAX_LDO_VUSB_VBIT_VAL);
    } else if (module == PMU_IO) {
        normal_v = pmu_reg_val_add(normal_v, pmu_ldo_vio_comp, MAX_LDO_VIO_VBIT_VAL);
        sleep_v = pmu_reg_val_add(sleep_v, pmu_ldo_lp_vio_comp, MAX_LDO_VIO_VBIT_VAL);
        rc_v = pmu_reg_val_add(rc_v, pmu_ldo_lp_vio_comp, MAX_LDO_VIO_VBIT_VAL);
    } else if (module == PMU_DIG_L) {
        normal_v = pmu_reg_val_add(normal_v, pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
        sleep_v = pmu_reg_val_add(sleep_v, pmu_ldo_lp_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
        rc_v = pmu_reg_val_add(rc_v, pmu_ldo_lp_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
    }
#endif

    if (drv_ops) {
        drv_ops->module_set_volt(module, normal_v, sleep_v, rc_v);
    }

#if defined(SPLIT_CORE_M_CORE_L) && !defined(PMU_ITN_DIG_L_ON)
    if (!dcdc_ramp_en && module == PMU_DIG_L) {
        if (normal_v > sleep_v || rc_v > sleep_v) {
            ramp_map |= PMU_RAMP_MAP_VCORE_L;
        } else {
            ramp_map &= ~PMU_RAMP_MAP_VCORE_L;
        }
    }
#endif
}

int pmu_module_get_volt(unsigned char module, unsigned short *sleep_vp,unsigned short *normal_vp)
{
    if (normal_vp) {
        *normal_vp = 0;
    }
    if (sleep_vp) {
        *sleep_vp = 0;
    }

    if (drv_ops) {
        drv_ops->module_get_volt(module, normal_vp, sleep_vp);
    }

#ifdef PMU_LDO_CALIB
    if (module == PMU_BAT2DIG) {
        if (normal_vp) {
            *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_ldo_dig_m_comp, MAX_LDO_VBAT2VCORE_VBIT_VAL);
        }
        if (sleep_vp) {
            *sleep_vp = pmu_reg_val_add(*sleep_vp, -pmu_ldo_lp_m_comp, MAX_LDO_VBAT2VCORE_VBIT_VAL);
        }
    } else if (module == PMU_SENSOR) {
        if (normal_vp) {
            *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_ldo_sensor_comp, MAX_LDO_VSENSOR_VBIT_VAL);
        }
        if (sleep_vp) {
            *sleep_vp = pmu_reg_val_add(*sleep_vp, -pmu_ldo_lp_sensor_comp, MAX_LDO_VSENSOR_VBIT_VAL);
        }
    } else if (module == PMU_USB) {
        if (normal_vp) {
            *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_ldo_usb_comp, MAX_LDO_VUSB_VBIT_VAL);
        }
        if (sleep_vp) {
            *sleep_vp = pmu_reg_val_add(*sleep_vp, -pmu_ldo_lp_usb_comp, MAX_LDO_VUSB_VBIT_VAL);
        }
    } else if (module == PMU_IO) {
        if (normal_vp) {
            *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_ldo_vio_comp, MAX_LDO_VIO_VBIT_VAL);
        }
        if (sleep_vp) {
            *sleep_vp = pmu_reg_val_add(*sleep_vp, -pmu_ldo_lp_vio_comp, MAX_LDO_VIO_VBIT_VAL);
        }
    } else if (module == PMU_DIG_L) {
        if (normal_vp) {
            *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_ldo_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
        }
        if (sleep_vp) {
            *sleep_vp = pmu_reg_val_add(*sleep_vp, -pmu_ldo_lp_dig_l_comp, MAX_LDO_VCORE_L_VBIT_VAL);
        }
    }
#endif

    return 0;
}

static void pmu_module_ramp_volt(unsigned char module, unsigned short sleep_v, unsigned short normal_v)
{
    uint16_t old_normal_v;
    uint16_t old_sleep_v;
    uint8_t ramp_step;

    pmu_module_get_volt(module, &old_sleep_v, &old_normal_v);

    if (module == PMU_IO || module == PMU_SENSOR || module == PMU_USB) {
        ramp_step = 10;
    } else {
        ramp_step = 2;
    }

    if (old_normal_v < normal_v) {
        while (old_normal_v < normal_v) {
            if (old_normal_v + ramp_step < normal_v) {
                old_normal_v += ramp_step;
            } else {
                old_normal_v = normal_v;
            }
            pmu_module_set_volt(module, sleep_v, old_normal_v);
        }
    } else if (old_normal_v != normal_v || old_sleep_v != sleep_v) {
        pmu_module_set_volt(module, sleep_v, normal_v);
    }
}

static void pmu_dcdc_ana_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    if (normal_vp) {
        *normal_vp = 0;
    }

    if (dsleep_vp) {
        *dsleep_vp = 0;
    }

    if (drv_ops) {
        drv_ops->dcdc_ana_get_volt(normal_vp, dsleep_vp);
    }

#ifdef PMU_DCDC_CALIB
    if (normal_vp) {
        *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_dcdc_ana_comp, MAX_DCDC2_VBIT_VAL);
    }
    if (dsleep_vp) {
        *dsleep_vp = pmu_reg_val_add(*dsleep_vp, -pmu_ana_lp_comp, MAX_DCDC2_VBIT_VAL);
    }
#endif
}

static void pmu_dcdc_ana_set_volt(unsigned short normal_v,unsigned short dsleep_v)
{
    unsigned short rc_v = normal_v;

#ifdef PMU_DCDC_CALIB
    normal_v = pmu_reg_val_add(normal_v, pmu_dcdc_ana_comp, MAX_DCDC2_VBIT_VAL);
    dsleep_v = pmu_reg_val_add(dsleep_v, pmu_ana_lp_comp, MAX_DCDC2_VBIT_VAL);
    rc_v = pmu_reg_val_add(rc_v, pmu_ana_lp_comp, MAX_DCDC2_VBIT_VAL);
#endif

    if (drv_ops) {
        drv_ops->dcdc_ana_set_volt(normal_v, dsleep_v, rc_v);
    }

    if (!dcdc_ramp_en) {
        if (normal_v > dsleep_v || rc_v > dsleep_v) {
            ramp_map |= PMU_RAMP_MAP_VANA;
        } else {
            ramp_map &= ~PMU_RAMP_MAP_VANA;
        }
    }
}

static void pmu_ana_set_volt(enum PMU_POWER_MODE_T mode)
{
    uint16_t old_act_dcdc;
    uint16_t old_lp_dcdc;
    uint16_t new_act_dcdc;

    new_act_dcdc = ana_act_dcdc;

    if (mode == PMU_POWER_MODE_ANA_DCDC || mode == PMU_POWER_MODE_DIG_DCDC) {
        pmu_dcdc_ana_get_volt(&old_act_dcdc, &old_lp_dcdc);
        if (old_act_dcdc < new_act_dcdc) {
            if (dcdc_ramp_en) {
                pmu_dcdc_ana_set_volt(new_act_dcdc, ana_lp_dcdc);
                hal_sys_timer_delay_us(PMU_DCDC_HW_RAMP_STABLE_TIME_US);
            } else {
                while (old_act_dcdc++ < new_act_dcdc) {
                    pmu_dcdc_ana_set_volt(old_act_dcdc, ana_lp_dcdc);
                }
                hal_sys_timer_delay_us(PMU_VANA_STABLE_TIME_US);
            }
        } else if (old_act_dcdc != new_act_dcdc || old_lp_dcdc != ana_lp_dcdc) {
            pmu_dcdc_ana_set_volt(new_act_dcdc, ana_lp_dcdc);
        }
    } else {
        pmu_dcdc_ana_set_volt(new_act_dcdc, ana_lp_dcdc);
    }
}

static void pmu_dcdc_dig_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    if (normal_vp) {
        *normal_vp = 0;
    }

    if (dsleep_vp) {
        *dsleep_vp = 0;
    }

    if (drv_ops) {
        drv_ops->dcdc_dig_get_volt(normal_vp, dsleep_vp);
    }

#ifdef PMU_DCDC_CALIB
    if (normal_vp) {
        *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_dcdc_dig_comp, MAX_DCDC1_VBIT_VAL);
    }
    if (dsleep_vp) {
        *dsleep_vp = pmu_reg_val_add(*dsleep_vp, -pmu_dig_lp_comp, MAX_DCDC1_VBIT_VAL);
    }
#endif
}

static void pmu_dcdc_dig_set_volt(unsigned short normal_v,unsigned short dsleep_v)
{
    unsigned short rc_v = normal_v;

#ifdef PMU_DCDC_CALIB
    normal_v = pmu_reg_val_add(normal_v, pmu_dcdc_dig_comp, MAX_DCDC1_VBIT_VAL);
    dsleep_v = pmu_reg_val_add(dsleep_v, pmu_dig_lp_comp, MAX_DCDC1_VBIT_VAL);
    rc_v = pmu_reg_val_add(rc_v, pmu_dig_lp_comp, MAX_DCDC1_VBIT_VAL);
#endif

    if (drv_ops) {
        drv_ops->dcdc_dig_set_volt(normal_v, dsleep_v, rc_v);
    }

    if (!dcdc_ramp_en) {
        if (normal_v > dsleep_v || rc_v > dsleep_v) {
            ramp_map |= PMU_RAMP_MAP_VCORE;
        } else {
            ramp_map &= ~PMU_RAMP_MAP_VCORE;
        }
    }
}

#ifdef MTEST_ENABLED
static void pmu_vcore_l_set_volt(unsigned short logic_volt, unsigned short logic_volt_lp);

bool pmu_dig_set_volt_value(uint16_t dcdc_volt_mv, uint16_t logic_volt_mv, uint16_t ldo_volt_mv)
{
    uint16_t dcdc_volt = 0, logic_volt = 0;
    uint16_t old_dcdc_volt;
//    uint16_t ldo_volt = 0;
    bool volt_inc = false;

    if (drv_boot_ops) {
        dcdc_volt = drv_boot_ops->dcdc_dig_mv_to_val(dcdc_volt_mv);
    }
    logic_volt = pmu_vcore_l_mv_to_val(logic_volt_mv);

    pmu_dcdc_dig_get_volt(&old_dcdc_volt, NULL);
    if (old_dcdc_volt < dcdc_volt) {
        volt_inc = true;
        while (old_dcdc_volt++ < dcdc_volt) {
            pmu_dcdc_dig_set_volt(old_dcdc_volt, dig_lp_dcdc);
        }
#ifdef SPLIT_CORE_M_CORE_L
        pmu_vcore_l_set_volt(logic_volt, dig_lp_logic);
#endif
    } else if (old_dcdc_volt != dcdc_volt) {
#ifdef SPLIT_CORE_M_CORE_L
        pmu_vcore_l_set_volt(logic_volt, dig_lp_logic);
#endif
        pmu_dcdc_dig_set_volt(dcdc_volt, dig_lp_dcdc);
    }

    if (volt_inc) {
        hal_sys_timer_delay_us(PMU_VCORE_STABLE_TIME_US);
    }

    return true;
}

int pmu_reg_test(void)
{
    return 0;
}
#endif /* MTEST_ENABLED */

static void BOOT_TEXT_SRAM_LOC pmu_dig_get_target_volt(uint16_t *ldo, uint16_t *dcdc, uint16_t *logic)
{
    uint16_t ldo_volt;
    uint16_t dcdc_volt;
    uint16_t logic_volt;

    if (0) {
    } else if (pmu_vcore_req & PMU_VCORE_PMU_RESET) {
        ldo_volt = PMU_LDO_VCORE_DEFAULT_VOLT_MV;
        dcdc_volt = 750;
        logic_volt = 700; /* vcore-l has been bypass */
    } else if (pmu_vcore_req & (PMU_VCORE_SYS_FREQ_HIGH | PMU_VCORE_AXI_FREQ_HIGH)) {
        // freq_mhz = 350M or 400M (AUD_PLL_DOUBLE)
        ldo_volt = 850;
        dcdc_volt = 850;
        logic_volt = 775;
    } else if (pmu_vcore_req & PMU_VCORE_EFUSE_CTRL) {
        ldo_volt = 800;
        dcdc_volt = 800;
        logic_volt = 750;
    } else if (pmu_vcore_req & (PMU_VCORE_FIR_FREQ_HIGH | PMU_VCORE_IIR_FREQ_HIGH | PMU_VCORE_IIR_EQ_FREQ_HIGH |
            PMU_VCORE_RS_FREQ_HIGH | PMU_VCORE_RS_ADC_FREQ_HIGH | PMU_VCORE_FLASH_FREQ_HIGH | PMU_VCORE_PSRAM_FREQ_HIGH |
            PMU_VCORE_PSRAM1_FREQ_HIGH | PMU_VCORE_USB_HS_ENABLED | PMU_VCORE_TEMPERATURE_LOW)) {
        ldo_volt = 700;
        dcdc_volt = 700;
        logic_volt = 650;
    } else if (pmu_vcore_req & (PMU_VCORE_AXI_FREQ_MEDIUM | PMU_VCORE_SYS_FREQ_MEDIUM |
            PMU_VCORE_FLASH_FREQ_HIGH | PMU_VCORE_FLASH_WRITE_ENABLED)) {
        if (vmin_map || tx2p_hv_type == 0x2) {
            ldo_volt = 700;
            dcdc_volt = 700;
            logic_volt = 650;
        } else {
            ldo_volt = 675;
            dcdc_volt = 675;
            if (tx2p_hv_type == 0x1) {
                logic_volt = 620;
            } else {
                logic_volt = 600;
            }
        }
    } else {
        // Common cases
        if (vmin_map) {
            ldo_volt = 700;
            dcdc_volt = 700;
            logic_volt = 580;
        } else {
            ldo_volt = 650;
            dcdc_volt = 650;
            if (tx2p_lv_type == 0x1) {
                logic_volt = 580;
            } else {
                logic_volt = 550;
            }
        }
    }

    if (logic_volt > 600) {
        tx2p_hv_mode = true;
    } else {
        tx2p_hv_mode = false;
    }

#ifdef PMU_VCORE_RISE_MV
    ldo_volt += (PMU_VCORE_RISE_MV / 25) * 25;
    dcdc_volt += (PMU_VCORE_RISE_MV / 25) * 25;
    logic_volt += (PMU_VCORE_RISE_MV / 25) * 25;
#endif

#if (defined(PROGRAMMER) || defined(__BES_OTA_MODE__)) && !defined(PMU_FULL_INIT)
    // Try to keep the same vcore voltage as ROM (hardware default)
    if (ldo_volt < PMU_LDO_VCORE_DEFAULT_VOLT_MV) {
        ldo_volt = PMU_LDO_VCORE_DEFAULT_VOLT_MV;
    }
#endif

#ifdef DIG_DCDC_MODE
    if (ldo_volt < PMU_LDO_VCORE_DEFAULT_VOLT_MV) {
        ldo_volt = PMU_LDO_VCORE_DEFAULT_VOLT_MV;
    }
#endif

    if (drv_boot_ops) {
        ldo_volt = drv_boot_ops->ldo_dig_mv_to_val(ldo_volt);
        dcdc_volt = drv_boot_ops->dcdc_dig_mv_to_val(dcdc_volt);
    }
    logic_volt = pmu_vcore_l_mv_to_val(logic_volt);

    if (ldo) {
        *ldo = ldo_volt;
    }
    if (dcdc) {
        *dcdc = dcdc_volt;
    }
    if (logic) {
        *logic = logic_volt;
    }
}

#ifdef SPLIT_CORE_M_CORE_L
static void pmu_vcore_l_get_volt(unsigned short *logic_volt, unsigned short *logic_volt_lp)
{
#ifdef PMU_ITN_DIG_L_ON
    pmu_itn_vcore_l_get_volt(logic_volt, logic_volt_lp);
#else
    pmu_module_get_volt(PMU_DIG_L, logic_volt_lp, logic_volt);
#endif
}

static void pmu_vcore_l_set_volt(unsigned short logic_volt, unsigned short logic_volt_lp)
{
#ifdef PMU_ITN_DIG_L_ON
    pmu_itn_vcore_l_set_volt(logic_volt, logic_volt_lp);
#else
    pmu_module_set_volt(PMU_DIG_L, logic_volt_lp, logic_volt);
#endif
}

static void POSSIBLY_UNUSED pmu_vcore_l_ramp_volt(unsigned short logic_volt, unsigned short logic_volt_lp)
{
#ifdef PMU_ITN_DIG_L_ON
    pmu_itn_vcore_l_ramp_volt(logic_volt, logic_volt_lp);
#else
    pmu_module_ramp_volt(PMU_DIG_L, logic_volt_lp, logic_volt);
#endif
}

static void POSSIBLY_UNUSED pmu_vcore_l_enable(void)
{
#ifdef PMU_ITN_DIG_L_ON
    pmu_itn_vcore_l_enable();
#else
    pmu_module_config(PMU_DIG_L,PMU_MANUAL_MODE,PMU_LDO_ON,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
#endif
}

void pmu_vcore_l_ramp_map_ctrl(int set)
{
#ifdef PMU_ITN_DIG_L_ON
    if (set) {
        ramp_map |= PMU_RAMP_MAP_VCORE_L;
    } else {
        ramp_map &= ~PMU_RAMP_MAP_VCORE_L;
    }
#endif
}
#endif

static void pmu_dig_set_volt(enum PMU_POWER_MODE_T mode)
{
    uint32_t lock;
    uint32_t delay_us;
    uint32_t delta_raw;
    uint16_t dcdc_volt, old_act_dcdc, old_lp_dcdc;
    uint16_t ldo_volt, old_act_ldo, old_lp_ldo;
    uint16_t logic_volt;
    bool volt_inc = false;
    uint8_t ramp_step = 8;
#ifdef SPLIT_CORE_M_CORE_L
    uint32_t delta_raw_logic = 0;
    uint16_t old_act_logic, old_lp_logic;
    uint8_t ramp_step_logic = 8;
    bool cfg_logic_done = false;
#endif

#ifdef NO_ISPI
    return;
#endif

    lock = int_lock();

    if (mode == PMU_POWER_MODE_NONE) {
        mode = pmu_power_mode;
    }

    pmu_dig_get_target_volt(&ldo_volt, &dcdc_volt, &logic_volt);

    pmu_module_get_volt(PMU_BAT2DIG, &old_lp_ldo, &old_act_ldo);
    pmu_dcdc_dig_get_volt(&old_act_dcdc, &old_lp_dcdc);
#ifdef SPLIT_CORE_M_CORE_L
    pmu_vcore_l_get_volt(&old_act_logic, &old_lp_logic);
#endif

    if (mode == PMU_POWER_MODE_DIG_DCDC) {
        if (old_act_dcdc < dcdc_volt) {
            volt_inc = true;
            if (dcdc_ramp_en) {
                pmu_dcdc_dig_set_volt(dcdc_volt, dig_lp_dcdc);
            } else {
                while (old_act_dcdc < dcdc_volt) {
                    if (old_act_dcdc + ramp_step < dcdc_volt) {
                        old_act_dcdc += ramp_step;
                    } else {
                        old_act_dcdc = dcdc_volt;
                    }
                    pmu_dcdc_dig_set_volt(old_act_dcdc, dig_lp_dcdc);
                }
            }
        } else if (old_act_dcdc != dcdc_volt || old_lp_dcdc != dig_lp_dcdc) {
            // In voltage reduction scenarios, lower vcore-l first, then reduce vcore-m.
#ifdef SPLIT_CORE_M_CORE_L
            if (old_act_logic != logic_volt) {
                pmu_vcore_l_set_volt(logic_volt, dig_lp_logic);
                cfg_logic_done = true;
            }
#endif
            pmu_dcdc_dig_set_volt(dcdc_volt, dig_lp_dcdc);
        }
        // Update the voltage of the other mode
        pmu_module_set_volt(PMU_BAT2DIG, dig_lp_ldo, ldo_volt);
    } else {
        if (old_act_ldo < ldo_volt) {
            volt_inc = true;
        }
        pmu_module_ramp_volt(PMU_BAT2DIG, dig_lp_ldo, ldo_volt);
        // Update the voltage of the other mode
        pmu_dcdc_dig_set_volt(dcdc_volt, dig_lp_dcdc);
    }

#ifdef SPLIT_CORE_M_CORE_L
    if (old_act_logic < logic_volt) {
        volt_inc = true;
        if (dcdc_ramp_en) {
            pmu_vcore_l_set_volt(logic_volt, dig_lp_logic);
        } else {
            while (old_act_logic < logic_volt) {
                if (old_act_logic + ramp_step_logic < logic_volt) {
                    old_act_logic += ramp_step_logic;
                } else {
                    old_act_logic = logic_volt;
                }
                pmu_vcore_l_set_volt(old_act_logic, dig_lp_logic);
            }
        }
    } else if ((old_act_logic != logic_volt || old_lp_logic != dig_lp_logic) && !cfg_logic_done) {
        pmu_vcore_l_set_volt(logic_volt, dig_lp_logic);
    }
#endif

    if (volt_inc) {
        if (dcdc_ramp_en) {
            if (mode != PMU_POWER_MODE_DIG_DCDC) {
                delay_us = PMU_VCORE_STABLE_TIME_US;
            } else {
                delta_raw = dcdc_volt - old_act_dcdc;
#ifdef SPLIT_CORE_M_CORE_L
                delta_raw_logic = logic_volt - old_act_logic;
                if (delta_raw < delta_raw_logic) {
                    delta_raw = delta_raw_logic;
                }
#endif
                // Ramp up 8 steps in one cycle.
                delay_us = (delta_raw + 4) / 8 * PMU_DCDC_HW_RAMP_1_CLK_TIME_US + 100;
            }
        } else {
            delay_us = PMU_VCORE_STABLE_TIME_US;
        }
        hal_sys_timer_delay_us(delay_us);
    }

    int_unlock(lock);

    if (pmu_dig_set_volt_callback) {
        pmu_dig_set_volt_callback(tx2p_hv_mode);
    }
}

static void pmu_ldo_mode_en(void)
{
    if (drv_ops) {
        drv_ops->ldo_mode_en(pmu_power_mode);
    }
}

static void pmu_dcdc_ana_mode_en(void)
{
    if (drv_ops) {
        drv_ops->dcdc_ana_mode_en(pmu_power_mode);
    }
}

static void pmu_dcdc_dual_mode_en(void)
{
    if (drv_ops) {
        drv_ops->dcdc_dual_mode_en(pmu_power_mode);
    }
}

void pmu_mode_change(enum PMU_POWER_MODE_T mode)
{
    uint32_t lock;

    if (pmu_power_mode == mode || mode == PMU_POWER_MODE_NONE) {
        return;
    }

    lock = int_lock();

    pmu_ana_set_volt(pmu_power_mode);
    pmu_dig_set_volt(pmu_power_mode);

    if (mode == PMU_POWER_MODE_ANA_DCDC) {
        pmu_dcdc_ana_mode_en();
    } else if (mode == PMU_POWER_MODE_DIG_DCDC) {
        pmu_dcdc_dual_mode_en();
    } else if (mode == PMU_POWER_MODE_LDO) {
        pmu_ldo_mode_en();
    }

    pmu_power_mode = mode;

    int_unlock(lock);
}

void pmu_sleep_en(unsigned char sleep_en)
{
    pmu_itn_sleep_en(sleep_en);

    hal_pmu_sleep_enable(sleep_en);

    if (drv_ops) {
        drv_ops->sleep_en(sleep_en);
    }
}

#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
static uint32_t pmu_vhppa_mv_to_val(bool ldo, uint16_t mv)
{
    if (drv_ops) {
        return drv_ops->vhppa_mv_to_val(ldo, mv);
    }
    return 0;
}

#ifndef VMEM_ON
static void POSSIBLY_UNUSED pmu_dcdc_hppa_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    if (normal_vp) {
        *normal_vp = 0;
    }

    if (dsleep_vp) {
        *dsleep_vp = 0;
    }

    if (drv_ops) {
        drv_ops->dcdc_hppa_get_volt(normal_vp, dsleep_vp);
    }

#ifdef PMU_DCDC_CALIB
    if (normal_vp) {
        *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_dcdc_hppa_comp, MAX_DCDC3_VBIT_VAL);
    }
    if (dsleep_vp) {
        *dsleep_vp = pmu_reg_val_add(*dsleep_vp, -pmu_hppa_lp_comp, MAX_DCDC3_VBIT_VAL);
    }
#endif
}

static void POSSIBLY_UNUSED pmu_dcdc_hppa_set_volt(unsigned short normal_v,unsigned short dsleep_v)
{
    unsigned short rc_v = normal_v;

#ifdef PMU_DCDC_CALIB
    normal_v = pmu_reg_val_add(normal_v, pmu_dcdc_hppa_comp, MAX_DCDC3_VBIT_VAL);
    dsleep_v = pmu_reg_val_add(dsleep_v, pmu_hppa_lp_comp, MAX_DCDC3_VBIT_VAL);
    rc_v = pmu_reg_val_add(rc_v, pmu_hppa_lp_comp, MAX_DCDC3_VBIT_VAL);
#endif

    if (drv_ops) {
        drv_ops->dcdc_hppa_set_volt(normal_v, dsleep_v, rc_v);
    }

    if (!dcdc_ramp_en) {
        if (normal_v > dsleep_v || rc_v > dsleep_v) {
            ramp_map |= PMU_RAMP_MAP_VHPPA;
        } else {
            ramp_map &= ~PMU_RAMP_MAP_VHPPA;
        }
    }
}

static void pmu_dcdc_hppa_en(int enable)
{
    if (drv_ops) {
        drv_ops->dcdc_hppa_en(enable);
    }
}
#endif

static void pmu_hppa_dcdc_to_ldo(void)
{
    uint16_t vmem_v;

    vmem_v = pmu_vhppa_mv_to_val(true, 1800);
#ifdef VMEM_ON
    pmu_module_ramp_volt(PMU_MEM, vmem_v, vmem_v);
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
#else
    pmu_module_set_volt(PMU_MEM, vmem_v, vmem_v);
    pmu_module_config(PMU_MEM,PMU_MANUAL_MODE,PMU_LDO_ON,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
    pmu_dcdc_hppa_en(false);
#endif
}

static void POSSIBLY_UNUSED pmu_buck_vext_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    if (normal_vp) {
        *normal_vp = 0;
    }
    if (dsleep_vp) {
        *dsleep_vp = 0;
    }

    if (drv_ops) {
        drv_ops->buck_vext_get_volt(normal_vp, dsleep_vp);
    }

#ifdef PMU_DCDC_CALIB
    if (normal_vp) {
        *normal_vp = pmu_reg_val_add(*normal_vp, -pmu_dcdc_vext_comp, MAX_BUCK_VEXT_VBIT_VAL);
    }
    if (dsleep_vp) {
        *dsleep_vp = pmu_reg_val_add(*dsleep_vp, -pmu_vext_lp_comp, MAX_BUCK_VEXT_VBIT_VAL);
    }
#endif
}

static void POSSIBLY_UNUSED pmu_buck_vext_set_volt(unsigned short normal_v,unsigned short dsleep_v)
{
    unsigned short rc_v = normal_v;

#ifdef PMU_DCDC_CALIB
    normal_v = pmu_reg_val_add(normal_v, pmu_dcdc_vext_comp, MAX_BUCK_VEXT_VBIT_VAL);
    dsleep_v = pmu_reg_val_add(dsleep_v, pmu_vext_lp_comp, MAX_BUCK_VEXT_VBIT_VAL);
    rc_v = pmu_reg_val_add(rc_v, pmu_vext_lp_comp, MAX_BUCK_VEXT_VBIT_VAL);
#endif

    if (drv_ops) {
        drv_ops->buck_vext_set_volt(normal_v, dsleep_v, rc_v);
    }

    if (!dcdc_ramp_en) {
        if (normal_v > dsleep_v || rc_v > dsleep_v) {
            ramp_map |= PMU_RAMP_MAP_VEXT;
        } else {
            ramp_map &= ~PMU_RAMP_MAP_VEXT;
        }
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_dig_init_volt(void)
{
    uint16_t ldo_volt;

    pmu_dig_get_target_volt(&ldo_volt, NULL, NULL);

    if (drv_boot_ops) {
        drv_boot_ops->dig_init_volt(ldo_volt);
    }
}

int pmu_codec_volt_ramp_up(void)
{
#ifndef VMEM_ON
#endif
    return 0;
}

int pmu_codec_volt_ramp_down(void)
{
#ifndef VMEM_ON
#endif
    return 0;
}

#ifdef PMU_FORCE_LP_MODE
static void pmu_bandgap_cfg_reset(void)
{
    if (drv_ops) {
        drv_ops->bandgap_cfg_reset();
    }
}
#endif

#ifdef PMU_VMIN_SEARCH
#if defined(RTC_ENABLE) || defined(RTC_CALENDAR)
#error "PMU_VMIN_SEARCH will use RTC reg, please check it."
#endif

static void pmu_vmin_search_enable(void)
{
    uint16_t val;
    int8_t vmin_offset;

    TRACE(0, "%s reg_addr=0x%x", __func__, PMU_VMIN_SET_REG_ADDR);

    pmu_write(PMU_VMIN_SET_REG_ADDR, 0);

    while (1) {
        pmu_read(PMU_VMIN_SET_REG_ADDR, &val);
        if (val & PMU_VMIN_VCORE_SET_DONE) {
            break;
        }
    }

    if (val & PMU_VMIN_VCORE_SET_PLUS) {
        vmin_offset = GET_BITFIELD(val, PMU_VMIN_VCORE_SET_OFFSET);
    } else {
        vmin_offset = -GET_BITFIELD(val, PMU_VMIN_VCORE_SET_OFFSET);
    }

    pmu_dcdc_dig_comp += vmin_offset;

    TRACE(0, "%s vmin_offset%d pmu_dcdc_dig_comp=%d", __func__, vmin_offset, pmu_dcdc_dig_comp);
#ifdef SPLIT_CORE_M_CORE_L
    if (val & PMU_VMIN_VCORE_L_SET_PLUS) {
        vmin_offset = GET_BITFIELD(val, PMU_VMIN_VCORE_L_SET_OFFSET);
    } else {
        vmin_offset = -GET_BITFIELD(val, PMU_VMIN_VCORE_L_SET_OFFSET);
    }

    // TODO: check vcore_l use 1700 or 18xx
    pmu_ldo_dig_l_comp += vmin_offset;

    TRACE(0, "%s vmin_l_offset%d pmu_ldo_dig_l_comp=%d", __func__, vmin_offset, pmu_ldo_dig_l_comp);
#endif
}
#endif

static void BOOT_TEXT_FLASH_LOC pmu_config_irq(void)
{
    if (drv_ops) {
        drv_ops->config_irq();
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_config_dcdc(void)
{
    if (drv_ops) {
        uint16_t val_efuse;
        struct BUCK_CAL_CFG_T cfg = {0, };

        if (pmu_type == PMU_CHIP_TYPE_1810P) {
            pmu_get_efuse(PMU_EFUSE_PAGE_GPADC_MV, &val_efuse);
            cfg.vhppa_threshold = GET_BITFIELD(val_efuse, PMU_EFUSE_VHPPA_OFFSET_VCOMP);
            cfg.vana_threshold = GET_BITFIELD(val_efuse, PMU_EFUSE_VANA_OFFSET_VCOMP);
            cfg.vcore_threshold = GET_BITFIELD(val_efuse, PMU_EFUSE_VCORE_OFFSET_VCOMP);
            pmu_get_efuse(PMU_EFUSE_PAGE_17, &val_efuse);
            cfg.vext_threshold = GET_BITFIELD(val_efuse, PMU_EFUSE_VEXT_OFFSET_VCOMP);
        } else if (pmu_type == PMU_CHIP_TYPE_1813) {
            pmu_get_efuse(PMU_EFUSE_PAGE_3E, &val_efuse);
            cfg.vana_is_gain = GET_BITFIELD(val_efuse, PMU_EFUSE_BUCK_VANA_IS_GAIN);
            cfg.vana_threshold = GET_BITFIELD(val_efuse, PMU_EFUSE_BUCK_VANA_BURST_THRESHOLD);
        }

        drv_ops->config_dcdc(&cfg);
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_config_ldo(void)
{
    if (drv_ops) {
        drv_ops->config_ldo();
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_config_power_protect(void)
{
#ifdef COMPAT_1813
    if (pmu_type == PMU_CHIP_TYPE_1813) {
        pmu_1813_config_power_protect();
    }
#endif
}

static void BOOT_TEXT_FLASH_LOC pmu_config_load_sw(void)
{
    uint16_t val;
    int8_t POSSIBLY_UNUSED v_comp = 0;
    bool POSSIBLY_UNUSED v_comp_valid = false;

#ifdef PMU_VDIG_CODEC_ON
    if (pmu_type == PMU_CHIP_TYPE_1806P || pmu_type == PMU_CHIP_TYPE_1813) {
        pmu_get_efuse(PMU_EFUSE_PAGE_3D, &val);
        // bit[3:0]
        if (val & 0xF) {
            v_comp_valid = true;
            if (val & PMU_EFUSE_VDIG_CODEC_COMP_SIGN) {
                v_comp = -GET_BITFIELD(val, PMU_EFUSE_VDIG_CODEC_COMP);
            } else {
                v_comp = GET_BITFIELD(val, PMU_EFUSE_VDIG_CODEC_COMP);
            }
        }
    }
#endif

    if (false) {
#ifdef COMPAT_1806P
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        if (vana_mv > 1000) {
            pmu_1806p_vext2_ramp_volt(1000, 900, 0);
            pmu_1806p_vext2_bypass_enable(false);
        } else {
            pmu_1806p_vext2_bypass_enable(true);
        }
        // 1806p will enable VDIG_CODEC in pmu_boot_init() by default
        pmu_1806p_vdig_codec_ramp_volt(930, 0);
        // Level shift gpio
        pmu_1806p_gpio_set_io_bank_pull_select(2, HAL_IOMUX_PIN_NOPULL);
        pmu_1806p_gpio_set_io_bank_pull_select(3, HAL_IOMUX_PIN_NOPULL);
#endif
#ifdef COMPAT_1813
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
#ifdef PMU_VDIG_CODEC_ON
        if (v_comp_valid) {
            pmu_1813_vdig_codec_ramp_volt(750, v_comp);
            pmu_1813_vdig_codec_enable();
        }
#endif
#endif
    }

    if (drv_ops) {
        drv_ops->config_load_sw();
    }

    // ispi pulldown
    // 3'h3/2 2M; 3'h1 4M
    pmu_read(PMU_REG_ANA_81, &val);
    val = SET_BITFIELD(val, REG_PD_SPI_SDO_PMU, 0x1);
    pmu_write(PMU_REG_ANA_81, val);

    // pmic_uart_rx output hi to dig uart rx
    // Set dig uart rx pullup
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        hal_iomux_set_single_wire_default_config(1);
    } else {
        hal_iomux_set_single_wire_default_config(0);
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_config_gpadc(void)
{
    uint16_t efuse_val;

    // gpadc vref vbit config
    pmu_get_efuse(PMU_EFUSE_PAGE_E, &efuse_val);
    TRACE(2, "%s, efuse E : 0x%x", __func__, efuse_val);
    efuse_val &= 0x7F;

    if (drv_ops) {
        drv_ops->config_gpadc(efuse_val);
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_config_codec_vcm(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_vcm_on = true;
        analog_vcm_pmu_only(false);
    } else {
        pmu_vcm_on = false;
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_config_bandgap(void)
{
    if (drv_ops) {
        drv_ops->config_bandgap();
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_ana_dig_volt_init(void)
{
    if (drv_ops) {
        ana_act_dcdc = drv_ops->dcdc_ana_mv_to_val(vana_mv);
        ana_lp_dcdc = ana_act_dcdc;
    }
    if (drv_boot_ops) {
        dig_lp_ldo = drv_boot_ops->ldo_dig_mv_to_val(650);
        dig_lp_dcdc = drv_boot_ops->dcdc_dig_mv_to_val(650);
    }
#ifdef SPLIT_CORE_M_CORE_L
    dig_lp_logic = pmu_vcore_l_mv_to_val(500);
#endif
}

#if defined(ARM_CMSE)
STATIC_ASSERT(sizeof(((struct HAL_CMU_NS_BOOT_PARAM_T *)0)->pmu_vcore_req) == sizeof(pmu_vcore_req),
    "Bad pmu_vcore_req type");

void pmu_set_ns_vcore_req(struct HAL_CMU_NS_BOOT_PARAM_T *param)
{
    param->pmu_vcore_req = pmu_vcore_req;
}

#elif defined(ARM_CMNS)
BOOT_TEXT_FLASH_LOC
void pmu_get_ns_vcore_req(const struct HAL_CMU_NS_BOOT_PARAM_T *param)
{
    pmu_vcore_req = param->pmu_vcore_req;
}

#endif

static void BOOT_TEXT_FLASH_LOC pmu_variable_init(void)
{
    uint16_t val;

#ifdef PMU_DCDC_CALIB
    pmu_get_dcdc_calib_value();
#endif

#ifdef PMU_LDO_CALIB
    pmu_get_ldo_dig_calib_value();
#endif

#ifdef PMU_VMIN_SEARCH
    pmu_vmin_search_enable();
#endif

    // 1702+1813 supports two VANA VREF configurations, which are initialized in pmu_get_dcdc_calib_value().
    // Therefore, move pmu_ana_dig_volt_init() to a later position.
    pmu_ana_dig_volt_init();

    pmu_get_efuse(PMU_EFUSE_PAGE_35, &val);
    if (val & PMU_EFUSE_VMIN_VALID) {
        vmin_map = 1;
    }

#ifdef ARM_CMNS
    uint16_t normal_v;
    uint16_t sleep_v;

    // Init pmu_boot_reason, pmu_boot_first_pwr_up
    pmu_boot_cause_init();

#ifdef DIG_DCDC_MODE
    pmu_power_mode = PMU_POWER_MODE_DIG_DCDC;
#elif defined(ANA_DCDC_MODE)
    pmu_power_mode = PMU_POWER_MODE_ANA_DCDC;
#else // LDO_MODE
    pmu_power_mode = PMU_POWER_MODE_LDO;
#endif

    if (!dcdc_ramp_en) {
        // Init ramp_map
        pmu_dcdc_hppa_get_volt(&normal_v, &sleep_v);
        pmu_dcdc_hppa_set_volt(normal_v, sleep_v);

        pmu_dcdc_ana_get_volt(&normal_v, &sleep_v);
        pmu_dcdc_ana_set_volt(normal_v, sleep_v);

        pmu_dcdc_dig_get_volt(&normal_v, &sleep_v);
        pmu_dcdc_dig_set_volt(normal_v, sleep_v);

        if (pmu_type == PMU_CHIP_TYPE_1810P) {
            pmu_buck_vext_get_volt(&normal_v, &sleep_v);
            pmu_buck_vext_set_volt(normal_v, sleep_v);
        }

#ifdef SPLIT_CORE_M_CORE_L
        // Init vcore_l_need_ramp
        pmu_vcore_l_get_volt(&normal_v, &sleep_v);
        pmu_vcore_l_set_volt(normal_v, sleep_v);
#endif
    }

    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_vcm_on = true;
        analog_vcm_pmu_only(false);
    } else {
        pmu_vcm_on = false;
    }

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    if (drv_boot_ops) {
        drv_boot_ops->external_crystal_init(true, &xtal_32k_already_init);
    }
#endif
#endif // ARM_CMNS
}

static void BOOT_TEXT_FLASH_LOC pmu_info_print(void)
{
    TRACE(0, "%s:", __func__);
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        TRACE(0, "PMU_CHIP_TYPE_1810P, pmu_metal_id:%d", pmu_metal_id);
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        TRACE(0, "PMU_CHIP_TYPE_1813, pmu_metal_id:%d", pmu_metal_id);
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        TRACE(0, "PMU_CHIP_TYPE_1806P, pmu_metal_id:%d", pmu_metal_id);
    } else {
        ASSERT(false, "Invalid pmu_type:%d! pmu_metal_id:%d", pmu_type, pmu_metal_id);
    }
    TRACE(0, "%s: boot_reason:0x%x, first_power_on:%d", __func__, pmu_boot_reason, pmu_boot_first_pwr_up);
    TRACE(0, "%s: vcodec_mv:%d, vana_mv:%d", __func__, vcodec_mv, vana_mv);
    TRACE(0, "%s: vusb_mv:%d, vsensor_mv:%d, vio_mv:%d", __func__, vusb_mv, vsensor_mv, vio_mv);

#ifdef COMPAT_1810P
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        TRACE(0, "%s: vext_mv:%d", __func__, vext_mv);
        TRACE(0, "%s: vaon_mv:%d", __func__, vaon_mv);
        TRACE(0, "%s: vsensor2/3/4/5_mv:%d/%d/%d/%d", __func__,
            vext2vsensor2_mv, vext2vsensor3_mv, vext2vsensor4_mv, vext2vsensor5_mv);
        TRACE(0, "%s: vhppa_abort:0x%x", __func__, pmu_1810p_get_vhppa_abort_source());
    }
#endif

#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        TRACE(0, "%s: vext_mv:%d", __func__, vext_mv);
    }
#endif

#ifdef COMPAT_1813
    if (pmu_type == PMU_CHIP_TYPE_1813) {
#ifdef BUCK_OSCP_ENABLE
        TRACE(0, "%s: vcore_abort:0x%x", __func__, pmu_1813_get_vcore_abort_source());
        TRACE(0, "%s: vana_abort:0x%x", __func__, pmu_1813_get_vana_abort_source());
        TRACE(0, "%s: vhppa_abort:0x%x", __func__, pmu_1813_get_vhppa_abort_source());
#endif
    }
#endif

#ifdef PMU_DCDC_CALIB
    TRACE(0, "%s: normal/lp, vcore:%d/%d, vana:%d/%d, vcodec:%d/%d",
        __func__, pmu_dcdc_dig_comp, pmu_dig_lp_comp, pmu_dcdc_ana_comp, pmu_ana_lp_comp, pmu_dcdc_hppa_comp, pmu_hppa_lp_comp);
    TRACE(0, "%s: normal/lp, vclassd:%d/%d, vext:%d/%d",
        __func__, pmu_dcdc_classd_comp, pmu_classd_lp_comp, pmu_dcdc_vext_comp, pmu_vext_lp_comp);
#endif

#ifdef PMU_LDO_CALIB
    TRACE(0, "%s: normal/lp, vcore_m_ldo:%d/%d vsensor:%d/%d vusb:%d/%d vio:%d/%d",
        __func__, pmu_ldo_dig_m_comp, pmu_ldo_lp_m_comp, pmu_ldo_sensor_comp,
            pmu_ldo_lp_sensor_comp, pmu_ldo_usb_comp, pmu_ldo_lp_usb_comp,
            pmu_ldo_vio_comp, pmu_ldo_lp_vio_comp);
#ifdef SPLIT_CORE_M_CORE_L
#ifdef PMU_ITN_DIG_L_ON
    TRACE(0, "%s: normal=lp, int_vcore_l:%d", __func__, pmu_itn_vcore_l_get_volt_comp());
#endif
    TRACE(0, "%s: normal/lp, ext_vcore_l:%d/%d", __func__, pmu_ldo_dig_l_comp, pmu_ldo_lp_dig_l_comp);
#endif
#endif

#ifdef PMU_WAFER_PRINT
    uint16_t val;

    pmu_get_efuse(REG_CP_WAFER_CTX_ID, &val);
    TRACE(0, "wafer_ctx_print: wafer_ID=%d", GET_BITFIELD(val, PMU_EFUSE_CP_WAFER_CTX_ID));

    pmu_get_efuse(REG_CP_WAFER_CTX_XY, &val);
    TRACE(0, "wafer_ctx_print: wafer_X=%d, wafer_Y=%d",
        GET_BITFIELD(val, PMU_EFUSE_CP_WAFER_CTX_X), GET_BITFIELD(val, PMU_EFUSE_CP_WAFER_CTX_Y));
#endif

    TRACE(0, "%s: dcdc_ramp_en:%d", __func__, dcdc_ramp_en);
    TRACE(0, "%s: vmin_map:%d", __func__, vmin_map);

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    TRACE(0, "%s: xtal_32k_already_init:%d", __func__, xtal_32k_already_init);
#endif
}
#endif // defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))

static inline void pmu_reg_val_print(void)
{
    uint16_t reg, reg_s, reg_e, val;

    PMU_INFO_TRACE_IMM(0, "%s start", __func__);

    if (drv_ops) {
        drv_ops->reg_dump();
    }

    // Intpmu
    reg_s = 0x0;
    reg_e = 0x14;
    for (reg = reg_s; reg <= reg_e; reg++) {
        pmu_read(ITNPMU_REG(reg), &val);
        PMU_INFO_TRACE_IMM(0, "Itnpmu 0x%04X=0x%04X", reg, val);
    }

    PMU_INFO_TRACE_IMM(0, "%s done", __func__);
}

static POSSIBLY_UNUSED void pmu_vcore_l_bypass_enable(bool en)
{
    if (drv_ops) {
        drv_ops->vcore_l_bypass_cfg(en, false);
    }
    pmu_itn_vcore_l_bypass_enable(en);
}

int BOOT_TEXT_FLASH_LOC pmu_open(void)
{
#ifndef NO_PMU_SLEEP
    // Make sure AON_PMU sleep allow can be set when NO_ISPI=1
    pmu_sleep_en(true);
#endif

#ifdef NO_ISPI
    return 0;
#endif

#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
    uint16_t val;
    enum PMU_POWER_MODE_T mode;

    ASSERT(vcodec_mv == 1600 || vcodec_mv == 1650 || vcodec_mv == 1700 || vcodec_mv == 1750 || vcodec_mv == 1800 || vcodec_mv == 1900 || vcodec_mv == 1950,
        "Invalid vcodec cfg: vcodec_mv=%u", vcodec_mv);
    ASSERT(vana_mv == 950 || vana_mv == 970 || vana_mv == 1000 || vana_mv == 1100 || vana_mv == 1150 || vana_mv == 1200 || vana_mv == 1250 || vana_mv == 1300,
        "Invalid vana cfg: vana_mv=%u", vana_mv);

    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        ASSERT(vext_mv >= 1100, "Invalide vext cfg: vext_mv=%u", vext_mv);
        ASSERT(vext_mv >= (vext2vsensor2_mv + 100), "Invalid cfg: vext_mv=%u < vext2vsensor2_mv+100=%u",
            vext_mv, vext2vsensor2_mv + 100);
        ASSERT(vext_mv >= (vext2vsensor3_mv + 100), "Invalid cfg: vext_mv=%u < vext2vsensor3_mv+100=%u",
            vext_mv, vext2vsensor3_mv + 100);
        ASSERT(vext_mv >= (vext2vsensor4_mv + 100), "Invalid cfg: vext_mv=%u < vext2vsensor4_mv+100=%u",
            vext_mv, vext2vsensor4_mv + 100);
        ASSERT(vext_mv >= (vext2vsensor5_mv + 100), "Invalid cfg: vext_mv=%u < vext2vsensor5_mv+100=%u",
            vext_mv, vext2vsensor5_mv + 100);
    }

    ASSERT(drv_boot_ops != NULL, "%s: drv_boot_ops is NULL! pmu_type=%d", __func__, pmu_type);
    ASSERT(drv_ops != NULL, "%s: drv_ops is NULL! pmu_type=%d", __func__, pmu_type);

    pmu_variable_init();

    pmu_info_print();

    if (0) {
#ifdef COMPAT_1810P
    } else if (pmu_type == PMU_CHIP_TYPE_1810P) {
        hal_analogif_ext1_open();

        hal_iomux_set_analogif_ext2_spi(0);
#ifdef CAPSENSOR_ENABLE
        // cs0: cdc
        cap_cs = 0;
        hal_analogif_ext2_open(3, 0, 0);
#endif
        // cs1: vad
        hal_analogif_ext2_open(3, 1, 0);
#endif
#if defined(COMPAT_1813) && defined(CAPSENSOR_ENABLE)
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        hal_iomux_set_analogif_ext2_spi(1);
        // cs0: cdc
        cap_cs = 0;
        hal_analogif_ext2_open(3, 0, 1);
#endif
    }

#ifdef ARM_CMNS
    return 0;
#endif

    pmu_config_irq();

    pmu_config_dcdc();

    pmu_config_ldo();

    pmu_config_power_protect();

#ifdef COMPAT_1810P
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_buck_vhppa_oscp_enable();
    }
#endif

    // vmem and vhppa is shorted -- enable vhppa dcdc and disable vmem ldo
#ifdef VMEM_ON
    val = pmu_vhppa_mv_to_val(true, vcodec_mv);
    pmu_module_ramp_volt(PMU_MEM, val, val);
    pmu_module_config(PMU_MEM,PMU_MANUAL_MODE,PMU_LDO_ON,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);
#else
    val = pmu_vhppa_mv_to_val(false, vcodec_mv);
    pmu_dcdc_hppa_set_volt(val, val);
    pmu_dcdc_hppa_en(true);
    pmu_module_config(PMU_MEM,PMU_MANUAL_MODE,PMU_LDO_OFF,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_OFF);
#endif

#if 1//!defined(PROGRAMMER) || defined(MTEST_ENABLED)
    val = drv_ops->vusb_mv_to_val(vusb_mv);
#ifdef VUSB_ON
    pmu_module_ramp_volt(PMU_USB, val, val);
    pmu_module_config(PMU_USB, PMU_MANUAL_MODE, PMU_LDO_ON, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);

    // Avoid pmu_usb_config(PMU_USB_CONFIG_TYPE_NONE) close VUSB
    vusb_user_map |= PMU_VUSB_USER_USB_APP;
#else
    pmu_module_set_volt(PMU_USB, val, val);
    pmu_module_config(PMU_USB, PMU_MANUAL_MODE, PMU_LDO_OFF, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
#endif
    // Disable usbphy power, and vusb if possible
    pmu_usb_config(PMU_USB_CONFIG_TYPE_NONE);

    // Disable VUSB_SW2 by default.
    drv_ops->vusb_switch_enable(2, false);
#endif

#ifdef SPLIT_CORE_M_CORE_L
#ifdef PMU_ITN_DIG_L_ON
    pmu_itn_vcore_l_set_volt(PMU_ITN_DIG_L_0_7V, PMU_ITN_DIG_L_0_7V);
#endif
    // Enable ext pmu vcore-l first.
    // Let ext vcore-l volt higher than int vcore-l to ensure ext vcore-l startup.
    // Will set the correct vcore-l vbit in pmu_mode_change()
    if (drv_boot_ops) {
        val = drv_boot_ops->logic_mv_to_val(775);
        pmu_module_set_volt(PMU_DIG_L, val, val);
    }
    pmu_module_config(PMU_DIG_L,PMU_MANUAL_MODE,PMU_LDO_ON,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
    pmu_vcore_l_enable();
    // And than split vcore-m and vcore-l.
    pmu_vcore_l_bypass_enable(false);
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
#ifdef PMU_ITN_DIG_L_ON
    pmu_module_config(PMU_DIG_L,PMU_MANUAL_MODE,PMU_LDO_OFF,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);
#endif
#else // !SPLIT_CORE_M_CORE_L
    pmu_vcore_l_bypass_enable(true);
#endif

#ifdef DIG_DCDC_MODE
    mode = PMU_POWER_MODE_DIG_DCDC;
#elif defined(ANA_DCDC_MODE)
    mode = PMU_POWER_MODE_ANA_DCDC;
#else // LDO_MODE
    mode = PMU_POWER_MODE_LDO;
#endif

#ifdef PMU_ALREADY_INIT
    pmu_vcore_req &= ~PMU_VCORE_PMU_RESET;
#endif

    pmu_config_gpadc();

#ifdef PMU_NTC_MONITOR
    pmu_ntc_monitor_init();
    pmu_temperature_config(ntc_ctx.temperature);
#endif

    pmu_mode_change(mode);

    pmu_config_bandgap();

    pmu_config_load_sw();

    pmu_config_codec_vcm();

    val = drv_ops->vio_mv_to_val(vio_mv);
#ifdef VIO_ON
    pmu_module_ramp_volt(PMU_IO, val, val);
    pmu_module_config(PMU_IO, PMU_MANUAL_MODE, PMU_LDO_ON, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
#else
    pmu_module_set_volt(PMU_IO, val, val);
    pmu_module_config(PMU_IO, PMU_MANUAL_MODE, PMU_LDO_OFF, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
#endif

    val = drv_ops->vsensor_mv_to_val(vsensor_mv);
#ifdef VSENSOR_ON
    pmu_module_ramp_volt(PMU_SENSOR, val, val);
    pmu_module_config(PMU_SENSOR, PMU_MANUAL_MODE, PMU_LDO_ON, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
#else
    pmu_module_set_volt(PMU_SENSOR, val, val);
    pmu_module_config(PMU_SENSOR, PMU_MANUAL_MODE, PMU_LDO_OFF, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
#endif

    uint16_t mic_volt_mv;
#ifdef DIGMIC_HIGH_VOLT
    mic_volt_mv = 3300;
#else
    mic_volt_mv = 2200;
#endif
    pmu_codec_mic_bias_set_volt((AUD_VMIC_MAP_VMIC1 << MAX_VMIC_CH_NUM) - 1, mic_volt_mv);

    // Config VEXT
    if (false) {
#ifdef COMPAT_1806P
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        if (drv_ops) {
            val = drv_ops->buck_vext_mv_to_val(vext_mv);
            pmu_buck_vext_set_volt(val, val);
        }
#endif
#ifdef COMPAT_1810P
    } else if (pmu_type == PMU_CHIP_TYPE_1810P) {
        if (drv_ops) {
            val = drv_ops->buck_vext_mv_to_val(vext_mv);
            pmu_buck_vext_set_volt(val, val);

            val = pmu_1810p_vext2vsensor_mv_to_val(vext2vsensor2_mv);
            pmu_1810p_vext2vsensor_set_volt(PMU_VEXT2VSENSOR_ID_2, val);

            val = pmu_1810p_vext2vsensor_mv_to_val(vext2vsensor3_mv);
            pmu_1810p_vext2vsensor_set_volt(PMU_VEXT2VSENSOR_ID_3, val);

            val = pmu_1810p_vext2vsensor_mv_to_val(vext2vsensor4_mv);
            pmu_1810p_vext2vsensor_set_volt(PMU_VEXT2VSENSOR_ID_4, val);

            val = pmu_1810p_vext2vsensor_mv_to_val(vext2vsensor5_mv);
            pmu_1810p_vext2vsensor_set_volt(PMU_VEXT2VSENSOR_ID_5, val);

            val = pmu_1810p_vaon_mv_to_val(vaon_mv);
            // TODO:
            // Maybe need support voltage calibraion
            val += 2;
            pmu_1810p_vaon_set_volt(val, val, val);
#ifdef VAON_ON
            pmu_1810p_vaon_enable(true);
#else
            pmu_1810p_vaon_enable(false);
#endif
        }
#endif
    }

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    if (drv_boot_ops) {
        if (!xtal_32k_already_init) {
            while (hal_sys_timer_get() - xtal_32k_init_stime < MS_TO_TICKS(PMU_EXT_32K_STABLE_TIME));
            drv_boot_ops->clock_sel_ext32k(true);
            hal_sys_timer_delay(MS_TO_TICKS(PMU_CLK_SWITCH_STABLE_TIME));
            xtal_32k_already_init = true;
        }
    }
#else
    if (drv_boot_ops) {
        drv_boot_ops->external_crystal_init(false, NULL);
    }
#endif

#ifdef RTC_CALENDAR
    pmu_rtc_calendar_init(false);
#endif

#ifdef PMU_VIO_3V3_ENABLE
    pmu_vio_3v3(true);
#endif

#ifdef RC_CLK_ENABLE
    rc_clock_enable();
#endif

#ifdef COMPAT_1810P
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        charger_charge_open();
    }
#endif

#ifdef PMU_REG_CFG_DUMP
    pmu_reg_val_print();
#endif

#endif // PMU_INIT || (!FPGA && !PROGRAMMER)

    return 0;
}

enum PMU_CHIP_TYPE_T BOOT_TEXT_FLASH_LOC pmu_get_chip_type(void)
{
    return pmu_type;
}

enum HAL_CHIP_METAL_ID_T BOOT_TEXT_FLASH_LOC pmu_get_metal_id(void)
{
    return pmu_metal_id;
}

void pmu_big_bandgap_enable(enum PMU_BIG_BANDGAP_USER_T user, int enable)
{
#ifdef PMU_FORCE_LP_MODE
    if (pmu_power_mode == PMU_POWER_MODE_NONE) {
        return;
    }

    if (drv_ops) {
        drv_ops->big_bandgap_enable(user,enable);
    }
#endif
}

void pmu_sleep(void)
{
    if (!dcdc_ramp_en) {
        if (drv_ops) {
            drv_ops->sleep(ramp_map);
        }
    }

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
    if (ramp_map & PMU_RAMP_MAP_VCORE_L) {
        pmu_itn_sleep();
    }
#endif
}

void pmu_wakeup(void)
{
    if (!dcdc_ramp_en) {
        if (drv_ops) {
            drv_ops->wakeup(ramp_map);
        }
    }

#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
    if (ramp_map & PMU_RAMP_MAP_VCORE_L) {
        pmu_itn_wakeup();
    }
#endif
}

void pmu_codec_config(int enable)
{
}

void pmu_codec_hppa_enable(int enable)
{
}

uint32_t pmu_codec_mic_bias_remap(uint32_t map)
{
    return map;
}

void pmu_codec_mic_bias_noremap_enable(uint32_t map, int enable)
{
    if (0) {
#ifdef COMPAT_1810P
    } else if (pmu_type == PMU_CHIP_TYPE_1810P) {
        if (map & AUD_VMIC_MAP_VMIC1) {
            pmu_vext2vsensor2_enable(PMU_VEXT2VSENSOR2_USER_MIC_BIAS, enable);
        }
        if (map & AUD_VMIC_MAP_VMIC2) {
            pmu_vext2vsensor3_enable(PMU_VEXT2VSENSOR3_USER_MIC_BIAS, enable);
        }
#endif
    } else {
        if (drv_ops) {
            drv_ops->codec_mic_bias_noremap_enable(map, enable);
        }
    }
}

void pmu_codec_mic_bias_enable(uint32_t map, int enable)
{
    map = pmu_codec_mic_bias_remap(map);
    pmu_codec_mic_bias_noremap_enable(map, enable);
}

void pmu_codec_mic_bias_set_volt(uint32_t map, uint32_t mv)
{
    if (drv_ops) {
        drv_ops->codec_mic_bias_set_volt(map, mv);
    }
}

void pmu_codec_mic_bias_noremap_lowpower_mode(uint32_t map, int enable)
{
}

void pmu_codec_mic_bias_lowpower_mode(uint32_t map, int enable)
{
    map = pmu_codec_mic_bias_remap(map);
    pmu_codec_mic_bias_noremap_lowpower_mode(map, enable);
}

void pmu_codec_adc_pre_start(void)
{
}

void pmu_codec_adc_post_start(void (*delay_ms)(uint32_t))
{
}

void pmu_codec_dac_pre_start(void)
{
}

void pmu_codec_dac_post_start(void (*delay_ms)(uint32_t))
{
}

SRAM_TEXT_LOC void pmu_flash_write_config(void)
{
#ifdef FLASH_WRITE_AT_HIGH_VCORE
    uint32_t lock;

    if (pmu_vcore_req & PMU_VCORE_FLASH_WRITE_ENABLED) {
        return;
    }

    lock = int_lock();
    pmu_vcore_req |= PMU_VCORE_FLASH_WRITE_ENABLED;
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

SRAM_TEXT_LOC void pmu_flash_read_config(void)
{
#ifdef FLASH_WRITE_AT_HIGH_VCORE
    uint32_t lock;

    if ((pmu_vcore_req & PMU_VCORE_FLASH_WRITE_ENABLED) == 0) {
        return;
    }

    lock = int_lock();
    pmu_vcore_req &= ~PMU_VCORE_FLASH_WRITE_ENABLED;
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

void BOOT_TEXT_FLASH_LOC pmu_flash_freq_config(uint32_t freq)
{
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
    uint32_t lock;

    lock = int_lock();
    if (freq > 52000000) {
        pmu_vcore_req |= PMU_VCORE_FLASH_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_FLASH_FREQ_HIGH;
    }
    int_unlock(lock);

    if (pmu_power_mode == PMU_POWER_MODE_NONE) {
        // PMU not init yet
        pmu_dig_init_volt();
        return;
    }

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

void BOOT_TEXT_FLASH_LOC pmu_psram_freq_config(uint32_t freq)
{
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
    uint32_t lock;

    lock = int_lock();
    if (freq >= 160000000) {
        pmu_vcore_req |= PMU_VCORE_PSRAM_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_PSRAM_FREQ_HIGH;
    }
    int_unlock(lock);

    if (pmu_power_mode == PMU_POWER_MODE_NONE) {
        // PMU not init yet
        pmu_dig_init_volt();
        return;
    }

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

void BOOT_TEXT_FLASH_LOC pmu_apsram_freq_config(uint32_t freq)
{
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
    uint32_t lock;

    lock = int_lock();

    if (freq >= 208000000) {
        pmu_vcore_req |= PMU_VCORE_PSRAM1_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_PSRAM1_FREQ_HIGH;
    }
    int_unlock(lock);

    if (pmu_power_mode == PMU_POWER_MODE_NONE) {
        // PMU not init yet
        pmu_dig_init_volt();
        return;
    }

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

static void BOOT_TEXT_FLASH_LOC pmu_efuse_ctrl_config(int enable)
{
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER) && !defined(ROM_BUILD))
#ifdef PMU_ALREADY_INIT
    // vcore voltage has already been configured to the default state
    if (pmu_vcore_req & PMU_VCORE_PMU_RESET) {
        return;
    }
#endif

    uint32_t lock;

    lock = int_lock();
    if (enable) {
        pmu_vcore_req |= PMU_VCORE_EFUSE_CTRL;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_EFUSE_CTRL;
    }
    int_unlock(lock);

    if (pmu_power_mode == PMU_POWER_MODE_NONE) {
        // PMU not init yet
        // Use default LDO volt read efuse
        // pmu_dig_init_volt();
        return;
    }

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

void pmu_anc_config(int enable)
{
}

void pmu_fir_high_speed_config(int enable)
{
}

void pmu_fir_freq_config(uint32_t freq)
{

}

void pmu_iir_freq_config(uint32_t freq)
{
    uint32_t lock;

    lock = int_lock();
    if (freq > 48000000) {
        pmu_vcore_req |= PMU_VCORE_IIR_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_IIR_FREQ_HIGH;
    }
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
}

void pmu_iir_eq_freq_config(uint32_t freq)
{
    uint32_t lock;

    lock = int_lock();
    if (freq > 48000000) {
        pmu_vcore_req |= PMU_VCORE_IIR_EQ_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_IIR_EQ_FREQ_HIGH;
    }
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
}

void pmu_rs_freq_config(uint32_t freq)
{

}

void pmu_rs_adc_freq_config(uint32_t freq)
{

}

void BOOT_TEXT_SRAM_LOC pmu_subsys_freq_config(enum HAL_CMU_CPU_ID_T cpu_id, enum HAL_CMU_FREQ_T freq)
{
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
    uint32_t lock;

    pmu_sys_freq[cpu_id] = freq;
    lock = int_lock();
    pmu_sys_freq_config(pmu_sys_freq[HAL_CMU_CPU0]);
    int_unlock(lock);
#endif
}

void BOOT_TEXT_SRAM_LOC pmu_sys_freq_config(enum HAL_CMU_FREQ_T freq)
{
#if defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))
    uint32_t lock;
    enum PMU_VCORE_REQ_T old_req;
    bool update = false;
    int i = 0;

#ifdef ARM_CMSE
    ASSERT(!hal_cmu_ns_running(), "pmu_sys_freq_config: NS is running");
#endif
    pmu_sys_freq[HAL_CMU_CPU0] = freq;
    lock = int_lock();
    for (i = 0; i < HAL_CMU_CPU_QTY; i++) {
        if (freq < pmu_sys_freq[i]) {
            freq = pmu_sys_freq[i];
        }
    }

    old_req = pmu_vcore_req;
    pmu_vcore_req &= ~(PMU_VCORE_SYS_FREQ_HIGH | PMU_VCORE_SYS_FREQ_MEDIUM | PMU_VCORE_SYS_FREQ_MEDIUM_LOW);
    if (0) {
#ifdef AUD_PLL_DOUBLE
    } else if (freq > HAL_CMU_FREQ_208M) {
        pmu_vcore_req |= PMU_VCORE_SYS_FREQ_HIGH;
#endif
    } else if (freq > HAL_CMU_FREQ_104M) {
        pmu_vcore_req |= PMU_VCORE_SYS_FREQ_MEDIUM;
#ifdef OSC_26M_X4_AUD2BB
    } else if (freq >= HAL_CMU_FREQ_78M) {
        // The real freq is 104M
        pmu_vcore_req |= PMU_VCORE_SYS_FREQ_MEDIUM_LOW;
#else
    } else if (freq == HAL_CMU_FREQ_104M) {
        pmu_vcore_req |= PMU_VCORE_SYS_FREQ_MEDIUM_LOW;
#endif
    }
    if (old_req != pmu_vcore_req) {
        update = true;
    }
    int_unlock(lock);

    if (!update) {
        // Nothing changes
        return;
    }

    if (pmu_power_mode == PMU_POWER_MODE_NONE) {
        // PMU not init yet
        pmu_dig_init_volt();
        return;
    }

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

void pmu_axi_freq_config(enum HAL_CMU_AXI_FREQ_T freq)
{
    uint32_t lock;
    enum PMU_VCORE_REQ_T old_req;
    bool update = false;

    lock = int_lock();
    old_req = pmu_vcore_req;
    pmu_vcore_req &= ~(PMU_VCORE_AXI_FREQ_HIGH | PMU_VCORE_AXI_FREQ_MEDIUM | PMU_VCORE_AXI_FREQ_MEDIUM_LOW);
    if (0) {
#ifdef AUD_PLL_DOUBLE
    } else if (freq > HAL_CMU_AXI_FREQ_208M) {
        pmu_vcore_req |= PMU_VCORE_AXI_FREQ_HIGH;
#endif
    } else if (freq > HAL_CMU_AXI_FREQ_104M) {
        pmu_vcore_req |= PMU_VCORE_AXI_FREQ_MEDIUM;
#ifdef OSC_26M_X4_AUD2BB
    } else if (freq >= HAL_CMU_AXI_FREQ_78M) {
        // The real freq is 104M
        pmu_vcore_req |= PMU_VCORE_AXI_FREQ_MEDIUM_LOW;
#else
    } else if (freq == HAL_CMU_AXI_FREQ_104M) {
        pmu_vcore_req |= PMU_VCORE_AXI_FREQ_MEDIUM_LOW;
#endif
    }
    if (old_req != pmu_vcore_req) {
        update = true;
    }
    int_unlock(lock);

    if (!update) {
        // Nothing changes
        return;
    }

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
}

void pmu_btc_freq_config(uint32_t freq)
{
#if !defined(SIMU) && (defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER)))
    uint32_t lock;

    lock = int_lock();
    if (freq >= 96000000) {
        pmu_vcore_req |= PMU_VCORE_BTC_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_BTC_FREQ_HIGH;
    }
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
#endif
}

void pmu_temperature_config(int temperature)
{
#if !defined(SIMU) && (defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER)))
    uint32_t lock;
    enum PMU_VCORE_REQ_T old_req;
    bool update = false;

    lock = int_lock();
    old_req = pmu_vcore_req;
    if (temperature >= 10) {
        pmu_vcore_req &= ~PMU_VCORE_TEMPERATURE_LOW;
    } else if (temperature < 5) {
        pmu_vcore_req |= PMU_VCORE_TEMPERATURE_LOW;
    }
    if (old_req != pmu_vcore_req) {
        update = true;
    }
    int_unlock(lock);

    if (!update) {
        // Nothing changes
        return;
    }

    if (pmu_power_mode != PMU_POWER_MODE_NONE) {
        pmu_dig_set_volt(PMU_POWER_MODE_NONE);
    }
#endif
}

void pmu_high_performance_mode_enable(bool enable)
{
}

void pmu_usb_config(enum PMU_USB_CONFIG_TYPE_T type)
{
    uint32_t lock;

    if (type == PMU_USB_CONFIG_TYPE_NONE) {
        usbphy_ldo_config(false);
        pmu_ldo_vusb_sw1_disable(PMU_VUSB_SW1_USER_USBPHY);
    } else {
        usbphy_ldo_config(true);
        if (drv_ops) {
            pmu_ldo_vusb_sw1_enable(PMU_VUSB_SW1_USER_USBPHY);
        } else {
            // PMU not init yet
            // VUSB_SW1 default enabled
            if (drv_boot_ops) {
                drv_boot_ops->boot_init_usb();
            }
        }
    }

    lock = int_lock();

#ifdef USB_HIGH_SPEED
    if (type == PMU_USB_CONFIG_TYPE_NONE) {
        pmu_vcore_req &= ~PMU_VCORE_USB_HS_ENABLED;
    } else {
        pmu_vcore_req |= PMU_VCORE_USB_HS_ENABLED;
    }
#endif

    int_unlock(lock);

    if (pmu_power_mode != PMU_POWER_MODE_NONE) {
        // PMU has been inited
        pmu_dig_set_volt(PMU_POWER_MODE_NONE);
    }
}

void pmu_charger_init(void)
{
    if (drv_ops) {
        drv_ops->charger_init();
    }
}

void pmu_charger_set_irq_handler(PMU_CHARGER_IRQ_HANDLER_T handler)
{
    if (drv_ops) {
        drv_ops->charger_set_irq_handler(handler);
    }
}

void pmu_charger_plugin_config(void)
{
}

void pmu_charger_plugout_config(void)
{
}

enum PMU_CHARGER_STATUS_T pmu_charger_get_status(void)
{
    if (drv_ops) {
        return drv_ops->charger_get_status();
    }
    return PMU_CHARGER_PLUGOUT;
}

#if defined(RTC_ENABLE) && defined(RTC_CALENDAR)
#error "RTC_ENABLE and RTC_CALENDAR can not defined together!"
#endif

int pmu_pwrkey_set_irq(enum HAL_PWRKEY_IRQ_T type)
{
    if (drv_ops) {
        return drv_ops->pwrkey_set_irq(type);
    }
    return -1;
}
int hal_pwrkey_set_irq(enum HAL_PWRKEY_IRQ_T type) __attribute__((alias("pmu_pwrkey_set_irq")));

bool pmu_pwrkey_pressed(void)
{
    if (drv_ops) {
        return drv_ops->pwrkey_pressed();
    }
    return false;
}
bool hal_pwrkey_pressed(void) __attribute__((alias("pmu_pwrkey_pressed")));

enum HAL_PWRKEY_IRQ_T pmu_pwrkey_irq_value_to_state(uint16_t irq_status)
{
    if (drv_ops) {
        return drv_ops->pwrkey_irq_value_to_state(irq_status);
    }
    return HAL_PWRKEY_IRQ_NONE;
}

int pmu_set_irq_unified_handler(enum PMU_IRQ_TYPE_T type, PMU_IRQ_UNIFIED_HANDLER_T hdlr)
{
    if (drv_ops) {
        return drv_ops->set_irq_unified_handler(type, hdlr);
    }
    return -1;
}

void pmu_viorise_req(enum PMU_VIORISE_REQ_USER_T user, bool rise)
{
}

int pmu_debug_config_ana(uint16_t volt)
{
    return 0;
}

int pmu_debug_config_codec(uint16_t volt)
{
    return 0;
}

int pmu_debug_config_vcrystal(bool on)
{
    return 0;
}

int pmu_debug_config_audio_output(bool diff)
{
    return 0;
}

void pmu_debug_reliability_test(int stage)
{
}

void pmu_led_set_hiz(enum HAL_GPIO_PIN_T pin)
{
    if (drv_ops) {
        drv_ops->led_set_hiz(pin);
    }
}

void pmu_led_set_direction(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir)
{
    if (drv_ops) {
        drv_ops->led_set_direction(pin, dir);
    }
}

enum HAL_GPIO_DIR_T pmu_led_get_direction(enum HAL_GPIO_PIN_T pin)
{
    if (drv_ops) {
        return drv_ops->led_get_direction(pin);
    }
    return HAL_GPIO_DIR_IN;
}

void pmu_led_set_voltage_domains(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
    if (drv_ops) {
        drv_ops->led_set_voltage_domains(pin, volt);
    }
}

void pmu_led_set_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel)
{
    if (drv_ops) {
        drv_ops->led_set_pull_select(pin, pull_sel);
    }
}

void pmu_led_set_value(enum HAL_GPIO_PIN_T pin, int data)
{
    if (drv_ops) {
        drv_ops->led_set_value(pin, data);
    }
}

int pmu_led_get_value(enum HAL_GPIO_PIN_T pin)
{
    if (drv_ops) {
        return drv_ops->led_get_value(pin);
    }
    return 0;
}

void pmu_led_breathing_enable(enum HAL_IOMUX_PIN_T pin, const struct PMU_LED_BR_CFG_T *cfg)
{
    if (drv_ops) {
        drv_ops->led_breathing_enable(pin, cfg);
    }
}

void pmu_led_breathing_disable(enum HAL_IOMUX_PIN_T pin)
{
    if (drv_ops) {
        drv_ops->led_breathing_disable(pin);
    }
}

void BOOT_TEXT_SRAM_LOC pmu_wdt_set_irq_handler(PMU_WDT_IRQ_HANDLER_T handler)
{
}

int BOOT_TEXT_FLASH_LOC pmu_wdt_config(uint32_t irq_ms, uint32_t reset_ms)
{
    if (drv_boot_ops) {
        return drv_boot_ops->wdt_config(irq_ms, reset_ms);
    }

    return 2;
}

void BOOT_TEXT_SRAM_LOC pmu_wdt_start(void)
{
    if (drv_boot_ops) {
        return drv_boot_ops->wdt_start();
    }
}

void BOOT_TEXT_SRAM_LOC pmu_wdt_stop(void)
{
    if (drv_boot_ops) {
        drv_boot_ops->wdt_stop();
    }
}

void BOOT_TEXT_SRAM_LOC pmu_wdt_feed(void)
{
    if (drv_boot_ops) {
        drv_boot_ops->wdt_feed();
    }
}

int pmu_wdt_reboot(void)
{
    uint32_t lock;
    const uint16_t wdt_time_ms = 4;

    lock = int_lock();

    pmu_wdt_stop();
    pmu_wdt_config(wdt_time_ms / 2, wdt_time_ms / 2);
    pmu_wdt_start();
    hal_sys_timer_delay(MS_TO_TICKS(wdt_time_ms << 1));

    PMU_INFO_TRACE_IMM(0, "\nError: pmu wdt reboot failed!\n");

    int_unlock(lock);

    return 0;
}

int pmu_volt2temperature(const uint16_t volt)
{
    // TODO:
    static uint16_t room_temp_volt;
    static bool tempCalibrated = false;

    uint16_t room_temp_calib_val = 0;
    uint16_t efuse_value = 0;
    int temp_centigrade = 0;
    uint16_t room_temp_calib_val_default = 0;

    if (12 == pmu_get_gpadc_data_bits()) {
        room_temp_calib_val_default = 0xA75;
    } else {
        room_temp_calib_val_default = 0x55A0;
    }

    if (!tempCalibrated) {
        pmu_get_efuse(PMU_EFUSE_PAGE_F, &efuse_value);
        //Bit[11:0] records the ambient temperature when the chip is turned on
        if (pmu_type != PMU_CHIP_TYPE_1810P) {
            efuse_value &= 0xFFF;
        }
        room_temp_calib_val = (efuse_value > 0 ? efuse_value : room_temp_calib_val_default);

        room_temp_volt = hal_gpadc_adc2volt(room_temp_calib_val, HAL_GPADC_CHAN_0);

        tempCalibrated = true;

        TRACE(4, "%s efuse:%d, calib:%d, volt:%d", __func__, efuse_value, room_temp_calib_val, room_temp_volt);
    }

    temp_centigrade = (int)(((volt - room_temp_volt) * 100 + PMU_NTC_VOLT2TEMP_VTHREM_K / 2) / PMU_NTC_VOLT2TEMP_VTHREM_K + 25);
    TRACE(2, "%s Current temperatur:%d", __func__, temp_centigrade);

    return temp_centigrade;
}

#ifdef PMU_NTC_MONITOR
static void pmu_ntc_irq_handler(uint16_t raw, uint16_t volt)
{
    ntc_ctx.temperature = pmu_volt2temperature(volt);
    ntc_ctx.temperature_update_ms = TICKS_TO_MS(hal_sys_timer_get());

    ntc_irq_busy = false;
}

static int pmu_ntc_capture_start(void)
{
    int nRet = 0;
    uint32_t lock = 0;

    lock = int_lock();
    if (ntc_irq_busy) {
        nRet = -1;
        goto exit;
    }
    ntc_irq_busy = true;
    hal_gpadc_open(HAL_GPADC_CHAN_0, HAL_GPADC_ATP_ONESHOT, pmu_ntc_irq_handler);
exit:
    int_unlock(lock);

    return nRet;
}

#ifdef NTC_MONITOR_USE_OSTIMER
static void pmu_ntc_monitor_ostimer_handler(void const *param)
{
    pmu_ntc_capture_start();
    osTimerStart(ntc_monitor_ostimer_id, ntc_ctx.monitor_interval_ms);
}
#else
static void pmu_ntc_monitor_hwtimer_handler(void *param)
{
    pmu_ntc_capture_start();
    hwtimer_start(ntc_monitor_timer, MS_TO_TICKS(ntc_ctx.monitor_interval_ms));
}
#endif

static void pmu_setup_ntc_monitor_timer(void)
{
#ifdef NTC_MONITOR_USE_OSTIMER
    if (ntc_monitor_ostimer_id == NULL) {
        ntc_monitor_ostimer_id = osTimerCreate(osTimer(ntc_monitor_ostimer), osTimerPeriodic, NULL);
        ASSERT(ntc_monitor_ostimer_id, "%s fail!", __func__);
    }
#else
    if (ntc_monitor_timer == NULL) {
        ntc_monitor_timer = hwtimer_alloc(pmu_ntc_monitor_hwtimer_handler, 0);
        ASSERT(ntc_monitor_timer, "%s fail!", __func__);
    }
#endif
}

static void pmu_stop_ntc_monitor_timer(void)
{
#ifdef NTC_MONITOR_USE_OSTIMER
    osTimerStop(ntc_monitor_ostimer_id);
#else
    hwtimer_stop(ntc_monitor_timer);
#endif
}

static void pmu_start_ntc_monitor_timer(void)
{
#ifdef NTC_MONITOR_USE_OSTIMER
    osTimerStart(ntc_monitor_ostimer_id, ntc_ctx.monitor_interval_ms);
#else
    hwtimer_start(ntc_monitor_timer, MS_TO_TICKS(ntc_ctx.monitor_interval_ms));
#endif
}

static void pmu_ntc_monitor_init(void)
{
    uint32_t sum_val = 0;
    uint16_t volt, volt_min, volt_max;
    int i, valid_cnt, ret;

    valid_cnt = 0;

    hal_gpadc_open(HAL_GPADC_CHAN_0, HAL_GPADC_ATP_125US, NULL);

    for (i = 0; i < 5; i++) {
        ret = hal_gpadc_get_volt_blocked(HAL_GPADC_CHAN_0, &volt);
        if (ret) {
            sum_val += volt;
            valid_cnt++;
        }
        if (i == 0) {
            volt_min = volt;
            volt_max = volt;
        } else {
            if (volt < volt_min) {
                volt_min = volt;
            }
            if (volt > volt_max) {
                volt_max = volt;
            }
        }
    }

    hal_gpadc_close(HAL_GPADC_CHAN_0);

    ASSERT(valid_cnt, "%s: fail! Invalid gpadc read!", __func__);

    if (valid_cnt >= 3) {
        volt = (sum_val - (volt_max + volt_min)) / (valid_cnt - 2);
    } else {
        volt = sum_val / valid_cnt;
    }

    ntc_ctx.temperature = pmu_volt2temperature(volt);
    ntc_ctx.temperature_update_ms = TICKS_TO_MS(hal_sys_timer_get());
    ntc_ctx.monitor_interval_ms = 0;

    pmu_setup_ntc_monitor_timer();
}

int pmu_ntc_monitor_register(enum PMU_NTC_USER_T user, struct PMU_NTC_MONITOR_CTX_T *ctx)
{
    uint32_t lock;
    uint32_t min_interval_ms = UINT32_MAX;

    if (user >= PMU_NTC_USER_QTY) {
        return -1;
    }

    if (ctx->enable && ctx->interval_ms < 5) {
        return -2;
    }

    lock = int_lock();

    ntc_monitor_ctx[user].interval_ms = ctx->interval_ms;
    ntc_monitor_ctx[user].enable = ctx->enable;

    for (int i = 0; i < PMU_NTC_USER_QTY; i++) {
        if (ntc_monitor_ctx[i].enable && ntc_monitor_ctx[i].interval_ms > 0) {
            if (ntc_monitor_ctx[i].interval_ms < min_interval_ms) {
                min_interval_ms = ntc_monitor_ctx[i].interval_ms;
            }
        }
    }

    if (min_interval_ms == UINT32_MAX) {
        ntc_ctx.monitor_interval_ms = 0;
        hal_gpadc_close(HAL_GPADC_CHAN_0);
        pmu_stop_ntc_monitor_timer();
        ntc_irq_busy = false;
    } else {
        ntc_ctx.monitor_interval_ms = min_interval_ms;
    }

    int_unlock(lock);

    // Update ntc_ctx once if ntc not in work
    if (!ntc_irq_busy && ntc_ctx.monitor_interval_ms > 0) {
        pmu_start_ntc_monitor_timer();
    }

    return 0;
}

int pmu_ntc_monitor_deregister(enum PMU_NTC_USER_T user)
{
    struct PMU_NTC_MONITOR_CTX_T ctx = {0, false};

    return pmu_ntc_monitor_register(user, &ctx);
}

int pmu_ntc_ctx_get(struct PMU_NTC_CTX_T *ctx)
{
    int ret = 0;

    ctx->temperature = ntc_ctx.temperature;
    ctx->temperature_update_ms = ntc_ctx.temperature_update_ms;
    ctx->monitor_interval_ms = ntc_ctx.monitor_interval_ms;

    // ntc_monitor_timer has been disabled
    // maybe ntc_ctx is invalid
    if (ntc_ctx.monitor_interval_ms == 0) {
        ret = -1;
    }

    return ret;
}
#endif // PMU_NTC_MONITOR
#endif // !NO_EXT_PMU

void pmu_uart_enable(void)
{
#ifdef SINGLE_WIRE_UART_PMU
    if (drv_boot_ops) {
        drv_boot_ops->uart_enable();
    }
#endif
}

int pmu_get_gpadc_data_bits(void)
{
    if (drv_ops) {
        return drv_ops->get_gpadc_data_bits();
    }
    return 12;
}

bool pmu_codec_vcm_on(void)
{
    return pmu_vcm_on;
}

void pmu_codec_vcm_enable(bool en)
{
    if (!pmu_vcm_on) {
        return;
    }

    if (drv_ops) {
        drv_ops->codec_vcm_enable(en);
    }
}

void pmu_codec_vcm_enable_lpf(bool en)
{
    if (!pmu_vcm_on) {
        return;
    }

    if (drv_ops) {
        drv_ops->codec_vcm_enable_lpf(en);
    }
}

void pmu_codec_lp_vcm(bool en)
{
    if (!pmu_vcm_on) {
        return;
    }

    if (drv_ops) {
        drv_ops->codec_lp_vcm(en);
    }
}

void pmu_codec_set_vcm_low_vcm_lp(uint16_t v)
{
    if (!pmu_vcm_on) {
        return;
    }

    if (drv_ops) {
        drv_ops->codec_set_vcm_low_vcm_lp(v);
    }
}

void pmu_codec_set_vcm_low_vcm_lpf(uint16_t v)
{
    if (!pmu_vcm_on) {
        return;
    }

    if (drv_ops) {
        drv_ops->codec_set_vcm_low_vcm_lpf(v);
    }
}

void pmu_codec_set_vcm_low_vcm(uint16_t v)
{
    if (!pmu_vcm_on) {
        return;
    }

    if (drv_ops) {
        drv_ops->codec_set_vcm_low_vcm(v);
    }
}

#ifdef PMU_CLK_USE_EXT_CRYSTAL
void pmu_external_crystal_enable(void)
{
    if (drv_boot_ops) {
        drv_boot_ops->clock_sel_ext32k(true);
    }
}

void pmu_external_crystal_clkout_enable(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin)
{
    if (drv_ops) {
        drv_ops->external_crystal_clkout_enable(pin);
    }
}

void pmu_external_crystal_clkout_disable(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin)
{
    if (drv_ops) {
        drv_ops->external_crystal_clkout_disable(pin);
    }
}

void pmu_external_crystal_capbit_set(uint32_t capbit)
{
    if (drv_ops) {
        drv_ops->external_crystal_capbit_set(capbit);
    }
}

void pmu_external_crystal_capbit_get(uint32_t *p_capbit)
{
    *p_capbit = 0;

    if (drv_ops) {
        drv_ops->external_crystal_capbit_get(p_capbit);
    }
}

int pmu_external_crystal_calib(uint32_t *p_wait_ms)
{
    uint32_t time;
    int ret;
    float hz;
    uint32_t capbit;

    TRACE(0, "%s: cur_state=%d", __func__, xtal_32k_calib_state);

    *p_wait_ms = 0;
    ret = -100;

    if (xtal_32k_calib_state == XTAL_32K_CALIB_STATE_NULL) {
_null_start:
        xtal_32k_calib_prev_valid = false;
_calib_start:
        hal_sys_timer_calib_start();
        hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_PMU);
        xtal_32k_calib_state = XTAL_32K_CALIB_STATE_CALIB;
        xtal_32k_calib_time = hal_sys_timer_get();
        *p_wait_ms = xtal_32k_calib_intvl_ms;
        ret = 1;
        goto _exit;
    } else if (xtal_32k_calib_state == XTAL_32K_CALIB_STATE_CALIB) {
        time = hal_sys_timer_get();
        time = TICKS_TO_MS(time - xtal_32k_calib_time);
        if (time < xtal_32k_calib_intvl_ms) {
            *p_wait_ms = xtal_32k_calib_intvl_ms - time;
            ret = 2;
            goto _exit;
        }
        ret = hal_sys_timer_calib_end();
        hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_PMU);
        if (ret) {
            TRACE(0, "%s: calib_end failed with %d", __func__, ret);
            xtal_32k_calib_state = XTAL_32K_CALIB_STATE_NULL;
            ret = -1;
            goto _exit;
        }
        hz = hal_sys_timer_systick_hz_float();
        pmu_external_crystal_capbit_get(&capbit);
        if (xtal_32k_calib_prev_valid) {
            TRACE(0, "%s: hz=%u.%02u capbit=0x%X prev=%u.%02u prev_capbit=0x%X",
                __func__,
                (unsigned)hz, ((unsigned)(hz * 100) - ((unsigned)hz * 100)),
                capbit,
                (unsigned)xtal_32k_calib_prev_hz, ((unsigned)(xtal_32k_calib_prev_hz * 100) - ((unsigned)xtal_32k_calib_prev_hz * 100)),
                xtal_32k_calib_prev_capbit);
        } else {
            TRACE(0, "%s: hz=%u.%02u", __func__, (unsigned)hz, ((unsigned)(hz * 100) - ((unsigned)hz * 100)));
        }
        if (ABS(hz - CONFIG_SYSTICK_HZ_NOMINAL) < 0.1) {
            // Calib result OK
            TRACE(0, "%s: Calib result OK", __func__);
            xtal_32k_calib_state = XTAL_32K_CALIB_STATE_NULL;
            ret = 0;
            goto _exit;
        } else if (xtal_32k_calib_prev_valid) {
            // If no better result
            if (hz < CONFIG_SYSTICK_HZ_NOMINAL && CONFIG_SYSTICK_HZ_NOMINAL < xtal_32k_calib_prev_hz) {
                if (CONFIG_SYSTICK_HZ_NOMINAL - hz <= xtal_32k_calib_prev_hz - CONFIG_SYSTICK_HZ_NOMINAL) {
                    TRACE(0, "%s: Calib no better result: Select cur", __func__);
                    xtal_32k_calib_state = XTAL_32K_CALIB_STATE_NULL;
                    ret = 0;
                    goto _exit;
                } else {
                    TRACE(0, "%s: Calib no better result: Select prev", __func__);
                    pmu_external_crystal_capbit_set(xtal_32k_calib_prev_capbit);
                    xtal_32k_calib_state = XTAL_32K_CALIB_STATE_ROLLBACK;
                    xtal_32k_calib_time = hal_sys_timer_get();
                    ret = 0;
                    goto _exit;
                }
            } else if (xtal_32k_calib_prev_hz < CONFIG_SYSTICK_HZ_NOMINAL && CONFIG_SYSTICK_HZ_NOMINAL < hz) {
                if (hz - CONFIG_SYSTICK_HZ_NOMINAL <= CONFIG_SYSTICK_HZ_NOMINAL - xtal_32k_calib_prev_hz) {
                    TRACE(0, "%s: Calib no better result: Select cur", __func__);
                    xtal_32k_calib_state = XTAL_32K_CALIB_STATE_NULL;
                    ret = 0;
                    goto _exit;
                } else {
                    TRACE(0, "%s: Calib no better result: Select prev", __func__);
                    pmu_external_crystal_capbit_set(xtal_32k_calib_prev_capbit);
                    xtal_32k_calib_state = XTAL_32K_CALIB_STATE_ROLLBACK;
                    xtal_32k_calib_time = hal_sys_timer_get();
                    ret = 0;
                    goto _exit;
                }

            }
        }
        // Save as previous values
        xtal_32k_calib_prev_hz = hz;
        xtal_32k_calib_prev_capbit = capbit;
        xtal_32k_calib_prev_valid = true;
        if (hz > CONFIG_SYSTICK_HZ_NOMINAL) {
            if (capbit >= (MAX_XTAL_32K_CAPBIT_VAL)) {
                TRACE(0, "%s: capbit too large: 0x%X", __func__, capbit);
                xtal_32k_calib_state = XTAL_32K_CALIB_STATE_NULL;
                ret = -2;
                goto _exit;
            }
            capbit += 0x10;
            if (capbit > (MAX_XTAL_32K_CAPBIT_VAL)) {
                capbit = (MAX_XTAL_32K_CAPBIT_VAL);
            }
        } else {
            if (capbit <= 1) {
                TRACE(0, "%s: capbit too small: 0x%X", __func__, capbit);
                xtal_32k_calib_state = XTAL_32K_CALIB_STATE_NULL;
                ret = -3;
                goto _exit;
            }
            if (capbit > 0x10) {
                capbit -= 0x10;
            } else {
                capbit = 1;
            }
        }
        TRACE(0, "%s: Set capbit=0x%X", __func__, capbit);
        pmu_external_crystal_capbit_set(capbit);
        xtal_32k_calib_state = XTAL_32K_CALIB_STATE_SET;
        xtal_32k_calib_time = hal_sys_timer_get();
        *p_wait_ms = xtal_32k_calib_stable_ms;
        ret = 3;
        goto _exit;
    } else if (xtal_32k_calib_state == XTAL_32K_CALIB_STATE_SET) {
        time = hal_sys_timer_get();
        time = TICKS_TO_MS(time - xtal_32k_calib_time);
        if (time < xtal_32k_calib_stable_ms) {
            *p_wait_ms = xtal_32k_calib_stable_ms - time;
            ret = 4;
            goto _exit;
        }
        goto _calib_start;
    } else if (xtal_32k_calib_state == XTAL_32K_CALIB_STATE_ROLLBACK) {
        time = hal_sys_timer_get();
        time = TICKS_TO_MS(time - xtal_32k_calib_time);
        if (time < xtal_32k_calib_stable_ms) {
            *p_wait_ms = xtal_32k_calib_stable_ms - time;
            ret = 5;
            goto _exit;
        }
        goto _null_start;
    } else {
        ASSERT(false, "%s: Bad xtal_32k_calib_state=%d", __func__, xtal_32k_calib_state);
    }

_exit:
    TRACE(0, "%s: ret=%d next_state=%d", __func__, ret, xtal_32k_calib_state);
    return ret;
}
#endif

void pmu_rf_xtal_24m_output_buf_enable(int enable)
{
}

void pmu_sar_adc_vref_enable(void)
{
    if (drv_ops) {
        drv_ops->sar_adc_vref_enable();
    }
}

void pmu_sar_adc_vref_disable(void)
{
    if (drv_ops) {
        drv_ops->sar_adc_vref_disable();
    }
}

int pmu_gpadc_div_ctrl(enum HAL_GPADC_CHAN_T channel, int enable)
{
    int ret = 0;

    if (drv_ops) {
        ret = drv_ops->gpadc_div_ctrl(channel, enable);
    }

    return ret;
}

int pmu_gpadc_clear_chan_irq(unsigned short irq)
{
    return 1;
}

int pmu_gpadc_enable_chan(int ch, int enable)
{
    return 1;
}

int pmu_sar_input_buf_enable(int enable)
{
    if (drv_ops) {
        return drv_ops->sar_input_buf_enable(enable);
    }
    return 0;
}

static bool pmu_ldo_vusb_enable_internal(enum PMU_VUSB_USER_T user)
{
    uint32_t lock;
    bool need_delay = false;

    lock = int_lock();
    if (vusb_user_map == 0) {
        if (drv_ops) {
            drv_ops->vusb_enable(true);
            if (!(user == PMU_VUSB_USER_SW1 || user == PMU_VUSB_USER_SW2)) {
                need_delay = true;
            }
        }
    }
    vusb_user_map |= (1U << user);
    int_unlock(lock);

    return need_delay;
}

static void pmu_ldo_vusb_disable_internal(enum PMU_VUSB_USER_T user)
{
    uint32_t lock;

    lock = int_lock();
    vusb_user_map &= ~(1U << user);
    if (vusb_user_map == 0) {
        if (drv_ops) {
            drv_ops->vusb_enable(false);
        }
    }
    int_unlock(lock);
}

void pmu_ldo_vusb_enable(enum PMU_VUSB_USER_T user)
{
    ASSERT(user != PMU_VUSB_USER_SW1, "%s: Call pmu_ldo_vusb_sw1_enable()!", __func__);
    ASSERT(user != PMU_VUSB_USER_SW2, "%s: Call pmu_ldo_vusb_sw2_enable()!", __func__);
    ASSERT(user < PMU_VUSB_USER_QTY, "%s: Invalid user %d", __func__, user);

    if (pmu_ldo_vusb_enable_internal(user)) {
        osDelay((PMU_LDO_PU_STABLE_TIME_US + 1000 - 1) / 1000);
    }
}

void pmu_ldo_vusb_disable(enum PMU_VUSB_USER_T user)
{
    ASSERT(user != PMU_VUSB_USER_SW1, "%s: Call pmu_ldo_vusb_sw1_disable()!", __func__);
    ASSERT(user != PMU_VUSB_USER_SW2, "%s: Call pmu_ldo_vusb_sw2_disable()!", __func__);
    ASSERT(user < PMU_VUSB_USER_QTY, "%s: Invalid user %d", __func__, user);

    pmu_ldo_vusb_disable_internal(user);
}

void pmu_ldo_vusb_sw1_enable(enum PMU_VUSB_SW1_USER_T user)
{
    uint32_t lock;
    uint8_t need_delay = 0;

    lock = int_lock();
    if (vusb_sw1_user_map == 0) {
        if (drv_ops) {
            if (pmu_ldo_vusb_enable_internal(PMU_VUSB_USER_SW1)) {
                need_delay |= (1 << 0);
            }
            drv_ops->vusb_switch_enable(1, true);
            need_delay |= (1 << 1);
        }
    }
    vusb_sw1_user_map |= user;
    int_unlock(lock);

    if (need_delay) {
        osDelay((PMU_LDO_PU_STABLE_TIME_US + 1000 - 1) / 1000);
    }
}

void pmu_ldo_vusb_sw1_disable(enum PMU_VUSB_SW1_USER_T user)
{
    uint32_t lock;

    lock = int_lock();
    vusb_sw1_user_map &= ~user;
    if (vusb_sw1_user_map == 0) {
        if (drv_ops) {
            drv_ops->vusb_switch_enable(1, false);
            pmu_ldo_vusb_disable_internal(PMU_VUSB_USER_SW1);
        }
    }
    int_unlock(lock);
}

void pmu_ldo_vusb_sw2_enable(enum PMU_VUSB_SW2_USER_T user)
{
    uint32_t lock;
    uint8_t need_delay = 0;

    if (pmu_type == PMU_CHIP_TYPE_1813) {
        return;
    }

    lock = int_lock();
    if (vusb_sw2_user_map == 0) {
        if (drv_ops) {
            if (pmu_ldo_vusb_enable_internal(PMU_VUSB_USER_SW2)) {
                need_delay |= (1 << 0);
            }
            drv_ops->vusb_switch_enable(2, true);
            need_delay |= (1 << 1);
        }
    }
    vusb_sw2_user_map |= user;
    int_unlock(lock);

    if (need_delay) {
        osDelay((PMU_LDO_PU_STABLE_TIME_US + 1000 - 1) / 1000);
    }
}

void pmu_ldo_vusb_sw2_disable(enum PMU_VUSB_SW2_USER_T user)
{
    uint32_t lock;

    if (pmu_type == PMU_CHIP_TYPE_1813) {
        return;
    }

    lock = int_lock();
    vusb_sw2_user_map &= ~user;
    if (vusb_sw2_user_map == 0) {
        if (drv_ops) {
            drv_ops->vusb_switch_enable(2, false);
            pmu_ldo_vusb_disable_internal(PMU_VUSB_USER_SW2);
        }
    }
    int_unlock(lock);
}

void pmu_ldo_vio_enable(enum PMU_VIO_USER_T user)
{
    uint32_t lock;
    bool need_delay = false;

    lock = int_lock();
    if (vio_user_map == 0) {
        if (drv_ops) {
            drv_ops->vio_enable(true);
            need_delay = true;
        }
    }
    vio_user_map |= user;
    int_unlock(lock);

    if (need_delay) {
        osDelay((PMU_LDO_PU_STABLE_TIME_US + 1000 - 1) / 1000);
    }
}

void pmu_ldo_vio_disable(enum PMU_VIO_USER_T user)
{
    uint32_t lock;

    lock = int_lock();
    if (vio_user_map == user) {
        if (drv_ops) {
            drv_ops->vio_enable(false);
        }
    }
    vio_user_map &= ~user;
    int_unlock(lock);
}

void pmu_ldo_vsensor_enable(enum PMU_VSENSOR_USER_T user)
{
    uint32_t lock;
    bool need_delay = false;

    lock = int_lock();
    if (vsensor_user_map == 0) {
        if (drv_ops) {
            drv_ops->vsensor_enable(true);
            need_delay = true;
        }
    }
    vsensor_user_map |= user;
    int_unlock(lock);

    if (need_delay) {
        osDelay((PMU_LDO_PU_STABLE_TIME_US + 1000 - 1) / 1000);
    }
}

void pmu_ldo_vsensor_disable(enum PMU_VSENSOR_USER_T user)
{
    uint32_t lock;

    lock = int_lock();
    if (vsensor_user_map == user) {
        if (drv_ops) {
            drv_ops->vsensor_enable(false);
        }
    }
    vsensor_user_map &= ~user;
    int_unlock(lock);
}

#ifdef COMPAT_1810P
void pmu_ldo_vaon_enable(enum PMU_VAON_USER_T user)
{
    uint32_t lock;
    bool need_delay = false;

    if (pmu_type != PMU_CHIP_TYPE_1810P) {
        return;
    }

    lock = int_lock();
    if (vaon_user_map == 0) {
        pmu_1810p_vaon_enable(true);
        need_delay = true;
    }
    vaon_user_map |= user;
    int_unlock(lock);

    if (need_delay) {
        osDelay((PMU_LDO_PU_STABLE_TIME_US + 1000 - 1) / 1000);
    }
}

void pmu_ldo_vaon_disable(enum PMU_VAON_USER_T user)
{
    uint32_t lock;

    if (pmu_type != PMU_CHIP_TYPE_1810P) {
        return;
    }

    lock = int_lock();
    if (vaon_user_map == user) {
        pmu_1810p_vaon_enable(false);
    }
    vaon_user_map &= ~user;
    int_unlock(lock);
}
#endif

void pmu_power_key_hw_reset_enable(uint8_t seconds)
{
    if (drv_ops) {
        drv_ops->pwrkey_hw_reset_enable(seconds);
    }
}

void pmu_power_key_hw_reset_disable(void)
{
    if (drv_ops) {
        drv_ops->pwrkey_hw_reset_disable();
    }
}

int pmu_wdt_load_test(void)
{
    if (drv_ops) {
        return drv_ops->wdt_load_test();
    }
    return 2;
}

void pmu_mip_power_config(bool on)
{
#ifdef CHIP_HAS_MIP
    static bool enabled = false;

    if (on) {
        if (enabled)
            return;
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_MIP, true);
        hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_MIP);
        pmu_module_ramp_volt(PMU_SENSOR, PMU_SENSOR_3_3V, PMU_SENSOR_3_3V);
        pmu_ldo_vsensor_enable(PMU_VSENSOR_USER_MIP);
        enabled = true;
    } else {
        if (!enabled)
            return;
        pmu_ldo_vsensor_disable(PMU_VSENSOR_USER_MIP);
        hal_cmu_dcdc_clock_disable(HAL_CMU_DCDC_CLOCK_USER_MIP);
        analog_aon_pu_osc_enable(ANA_AON_PU_OSC_USER_MIP, false);
        enabled = false;
    }
#endif
}

int32_t pmu_read_temperature(void)
{
    return 25;
}

void pmu_buck_vext_enable(enum PMU_VEXT_USER_T user, bool wait_stable)
{
    uint32_t lock;
    bool need_delay = false;

    if (!(pmu_type == PMU_CHIP_TYPE_1806P || pmu_type == PMU_CHIP_TYPE_1810P)) {
        return;
    }

    lock = int_lock();
    if (vext_user_map == 0) {
        if (drv_ops) {
            need_delay = wait_stable;
            drv_ops->buck_vext_enable(true);
        }
    }
    vext_user_map |= user;
    int_unlock(lock);

    if (need_delay) {
        hal_sys_timer_delay_us(PMU_BUCK_VEXT_PU_STABLE_TIME_US);
    }
}

void pmu_buck_vext_disable(enum PMU_VEXT_USER_T user)
{
    uint32_t lock;

    if (!(pmu_type == PMU_CHIP_TYPE_1806P || pmu_type == PMU_CHIP_TYPE_1810P)) {
        return;
    }

    lock = int_lock();
    vext_user_map &= ~user;
    if (vext_user_map == 0) {
        if (drv_ops) {
            drv_ops->buck_vext_enable(false);
        }
    }
    int_unlock(lock);
}

#ifdef RC_FAST_WAKEUP
void pmu_fast_wakeup_enable(void)
{
    if (drv_ops) {
        drv_ops->fast_wakeup_enable();
    }
#if defined(SPLIT_CORE_M_CORE_L) && defined(PMU_ITN_DIG_L_ON)
    pmu_itn_fast_wakeup_enable();
#endif
}
#endif

int pmu_capsensor_set_irq_handler(PMU_CAP_IRQ_HANDLER_T handler)
{
    if (drv_ops) {
        return drv_ops->capsensor_set_irq_handler(handler);
    }
    return -1;
}

POSSIBLY_UNUSED
static void pmu_pressure_irq_handler(uint16_t irq_status)
{
}

int pmu_pressure_set_irq_handler(PMU_PRESSURE_IRQ_HANDLER_T handler)
{
    return 0;
}

enum HAL_GPIO_DIR_T pmu_gpio_pin_get_dir(enum HAL_GPIO_PIN_T pin)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        return pmu_1806p_gpio_pin_get_dir(pin);
    }
#endif
    return HAL_GPIO_DIR_IN;
}

void pmu_gpio_pin_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_1806p_gpio_pin_dir(pin, dir);
    }
#endif
}

void pmu_gpio_pin_set_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir, uint8_t val_for_out)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_1806p_gpio_pin_set_dir(pin, dir, val_for_out);
    }
#endif
}

void pmu_gpio_pin_set(enum HAL_GPIO_PIN_T pin)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_1806p_gpio_pin_set(pin);
    }
#endif
}

void pmu_gpio_pin_clr(enum HAL_GPIO_PIN_T pin)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_1806p_gpio_pin_clr(pin);
    }
#endif
}

uint8_t pmu_gpio_pin_get_input_val(enum HAL_GPIO_PIN_T pin)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        return pmu_1806p_gpio_pin_get_input_val(pin);
    }
#endif
    return 0xFF;
}

uint8_t pmu_gpio_pin_get_output_val(enum HAL_GPIO_PIN_T pin)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        return pmu_1806p_gpio_pin_get_output_val(pin);
    }
#endif
    return 0xFF;
}

uint8_t pmu_gpio_setup_irq(enum HAL_GPIO_PIN_T pin, const struct HAL_GPIO_IRQ_CFG_T *cfg)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        return pmu_1806p_gpio_setup_irq(pin, cfg);
    }
#endif
    return 0xFF;
}

enum HAL_GPIO_BOTH_EDGE_IRQ_TYPE_T pmu_gpio_both_edge_irq_type_get(enum HAL_GPIO_PIN_T pin)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        return pmu_1806p_gpio_both_edge_irq_type_get(pin);
    }
#endif
    return HAL_GPIO_BOTH_EDGE_IRQ_TYPE_NONE;
}

uint32_t pmu_gpio_set_io_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        return pmu_1806p_gpio_set_io_pull_select(pin, pull_sel);
    }
#endif
    return 0xFF;
}

uint32_t pmu_gpio_set_io_drv(enum HAL_IOMUX_PIN_T pin, uint32_t val)
{
#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        return pmu_1806p_gpio_set_io_drv(pin, val);
    }
#endif
    return 0xFF;
}

void pmu_set_dig_set_volt_callback(PMU_DIG_SET_VOLT_CALLBACK_T cb)
{
    pmu_dig_set_volt_callback = cb;
    if (cb) {
        pmu_dig_set_volt(PMU_POWER_MODE_NONE);
    }
}

void pmu_shipment_mode_enable(bool en)
{
    shipment_en = en;
}

void pmu_psc_codec_enable(void)
{
    if (0) {
#ifdef COMPAT_1810P
    } else if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_codec_enable(true);
#endif
#ifdef COMPAT_1806P
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_1806p_psc_codec_enable(true);
#endif
    }
}

void pmu_psc_codec_disable(void)
{
    if (0) {
#ifdef COMPAT_1810P
    } else if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_codec_enable(false);
#endif
#ifdef COMPAT_1806P
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_1806p_psc_codec_enable(false);
#endif
    }
}

#ifdef COMPAT_1810P
void pmu_psc_capsensor_enable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_capsensor_enable(true);
    }
}

void pmu_psc_capsensor_disable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_capsensor_enable(false);
    }
}

void pmu_psc_fuel_gauge_enable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_fuel_gauge_enable(true);
    }
}

void pmu_psc_fuel_gauge_disable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_fuel_gauge_enable(false);
    }
}

void pmu_psc_pwm_enable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_pwm_enable(true);
    }
}

void pmu_psc_pwm_disable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_pwm_enable(false);
    }
}

void pmu_psc_sdio_enable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_sdio_enable(true);
    }
}

void pmu_psc_sdio_disable(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_psc_sdio_enable(false);
    }
}

// Skip BUCK_VEXT stable wait, LDO_VEXT2VSENSOR stable time enough
#define VEXT2VSENSOR_ENABLE_FUNC(v, V) \
void pmu_vext2##v##_enable(enum PMU_VEXT2##V##_USER_T user, int enable) \
{ \
    uint32_t lock; \
    bool need_delay = false; \
    if (!(pmu_type == PMU_CHIP_TYPE_1810P)) { \
        return; \
    } \
    lock = int_lock(); \
    if (enable) { \
        if (vext2##v##_user_map == 0) { \
            need_delay = true; \
            pmu_buck_vext_enable(PMU_VEXT_USER_##V, false); \
            if (pmu_type == PMU_CHIP_TYPE_1810P) { \
                pmu_1810p_vext2##v##_enable(enable); \
            } \
        } \
        vext2##v##_user_map |= user; \
    } else { \
        vext2##v##_user_map &= ~user; \
        if (vext2##v##_user_map == 0) { \
            if (pmu_type == PMU_CHIP_TYPE_1810P) { \
                pmu_1810p_vext2##v##_enable(enable); \
            } \
            pmu_buck_vext_disable(PMU_VEXT_USER_##V); \
        } \
    } \
    int_unlock(lock); \
    if (need_delay) { \
        osDelay((PMU_LDO_PU_STABLE_TIME_US + 1000 - 1) / 1000); \
    } \
}

VEXT2VSENSOR_ENABLE_FUNC(vsensor2, VSENSOR2);
VEXT2VSENSOR_ENABLE_FUNC(vsensor3, VSENSOR3);
VEXT2VSENSOR_ENABLE_FUNC(vsensor4, VSENSOR4);
VEXT2VSENSOR_ENABLE_FUNC(vsensor5, VSENSOR5);

void pmu_pogo_ac_present_set_irq_handler(PMU_POGO_AC_PRESENT_IRQ_HANDLER_T handler)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_pogo_ac_present_set_irq_handler(handler);
    }
}

void pmu_pogo_ac_present_init(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_pogo_ac_present_init();
        charger_pogo_comp_enable(CHARGER_POGO_COMP_USER_AC_PRESENT, true);
    }
}

void pmu_pogo_standby_set_irq_handler(PMU_POGO_STANDBY_IRQ_HANDLER_T handler)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_pogo_standby_set_irq_handler(handler);
    }
}

void pmu_pogo_standby_init(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_pogo_standby_init();
        charger_pogo_comp_enable(CHARGER_POGO_COMP_USER_STBY2PLUGOUT, true);
    }
}

void pmu_pogo_over_charger_set_irq_handler(PMU_POGO_OVER_CHARGER_IRQ_HANDLER_T handler)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_pogo_over_charger_set_irq_handler(handler);
    }
}

void pmu_pogo_over_charger_init(void)
{
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        pmu_1810p_pogo_over_charger_init();
        charger_pogo_comp_enable(CHARGER_POGO_COMP_USER_CHRG2PLUGOUT, true);
    }
}
#endif

#ifdef CAPSENSOR_ENABLE
void pmu_cap_reg_read(unsigned short reg, unsigned short *val)
{
    reg = (reg & 0x3FF) | (cap_cs << 12);

    hal_analogif_ext2_reg_read(reg, val);
}

void pmu_cap_reg_write(unsigned short reg, unsigned short val)
{
    reg = (reg & 0x3FF) | (cap_cs << 12);

    hal_analogif_ext2_reg_write(reg, val);
}
#endif

#ifdef GPADC_CUSTOM_RAW2VOLT
int pmu_gpadc_adc2volt(uint16_t gpadcVal, enum HAL_GPADC_CHAN_T channel, int32_t *voltage)
{
#if defined(__FPU_USED) && (__FPU_USED == 1)
typedef float ADC_COEF_T;
#define ADC_CALC_FACTOR                     1
#else
typedef int32_t ADC_COEF_T;
#define ADC_CALC_FACTOR                     1000
#endif

    static ADC_COEF_T slope = 0;
    static ADC_COEF_T intcpt = 0;
    static bool got_efuse = false;
    static bool calibed = false;

    if (!(pmu_type == PMU_CHIP_TYPE_1813 && channel == HAL_GPADC_CHAN_5)) {
        return -1;
    }

    if (got_efuse && !calibed) {
        return -2;
    }

    if (!got_efuse) {
        uint16_t efuse_lv, efuse_hv;
        ADC_COEF_T y1, y2, x1, x2;

        y1 = (ADC_COEF_T)640;
        y2 = (ADC_COEF_T)840;

        pmu_get_efuse(PMU_EFUSE_PAGE_3B, &efuse_lv);
        pmu_get_efuse(PMU_EFUSE_PAGE_3C, &efuse_hv);
        got_efuse = true;
        TRACE(0, "%s efuse:%d/%d", __func__, efuse_lv, efuse_hv);

        if (efuse_lv && efuse_hv) {
            calibed = true;
        }

        if (!calibed) {
            return -2;
        }

        x1 = (ADC_COEF_T)efuse_lv;
        x2 = (ADC_COEF_T)efuse_hv;

        slope = (y2 - y1) * ADC_CALC_FACTOR / (x2 - x1);
        intcpt = ((y1 * x2) - (x1 * y2)) / ((x2 - x1));
    }

    *voltage = (int32_t)(((slope * gpadcVal) / ADC_CALC_FACTOR) + intcpt);
    *voltage = (*voltage < 0) ? 0 : *voltage;

    return 0;
}
#endif

void pmu_bt_tx2p_init(void)
{
    uint16_t val;

    if (vmin_map == 0) {
        pmu_get_efuse(PMU_EFUSE_PAGE_33, &val);
        // LV low limit higher than 0.52V
        if (GET_BITFIELD(val, PMU_EFUSE_TX_2_POINT_LV_L_LIMIT) < 16) {
            tx2p_lv_type = 1;
        }
        // LV high limit lower than 0.64V
        if (GET_BITFIELD(val, PMU_EFUSE_TX_2_POINT_LV_H_LIMIT) > 4) {
            pmu_get_efuse(PMU_EFUSE_PAGE_32, &val);
            // HV low limit lower than 0.59V
            if (GET_BITFIELD(val, PMU_EFUSE_TX_2_POINT_HV_L_LIMIT) >= 13) {
                tx2p_hv_type = 1;
            } else {
                tx2p_hv_type = 2;
            }
        }
        TRACE(0, "%s: tx2p_lv_type:%d tx2p_hv_type:%d", __func__, tx2p_lv_type, tx2p_hv_type);
    }
}
