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
#define PMU_DIRECT_SET_VCORE_STABLE_TIME_US 15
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
#define PMU_EFUSE_1806P_VCORE_IS_GAIN_SHIFT 7
#define PMU_EFUSE_1806P_VCORE_IS_GAIN_MASK  (0xF << PMU_EFUSE_1806P_VCORE_IS_GAIN_SHIFT)
#define PMU_EFUSE_1806P_VCORE_IS_GAIN(n)    BITFIELD_VAL(PMU_EFUSE_1806P_VCORE_IS_GAIN, n)
#define PMU_EFUSE_1806P_VANA_IS_GAIN_SHIFT  11
#define PMU_EFUSE_1806P_VANA_IS_GAIN_MASK   (0xF << PMU_EFUSE_1806P_VANA_IS_GAIN_SHIFT)
#define PMU_EFUSE_1806P_VANA_IS_GAIN(n)     BITFIELD_VAL(PMU_EFUSE_1806P_VANA_IS_GAIN, n)

// PMU_EFUSE_PAGE_C
#define PMU_EFUSE_REV_ID_SHIFT              11
#define PMU_EFUSE_REV_ID_MASK               (0xF << PMU_EFUSE_REV_ID_SHIFT)
#define PMU_EFUSE_REV_ID(n)                 BITFIELD_VAL(PMU_EFUSE_REV_ID, n)

// PMU_EFUSE_PAGE_GPADC_MV
// PMU_EFUSE_PAGE_11
#define PMU_EFUSE_BUCK_VEXT_OFFSET_VCOMP_SHIFT   0
#define PMU_EFUSE_BUCK_VEXT_OFFSET_VCOMP_MASK    (0x1F << PMU_EFUSE_BUCK_VEXT_OFFSET_VCOMP_SHIFT)
#define PMU_EFUSE_BUCK_VEXT_OFFSET_VCOMP(n)      BITFIELD_VAL(PMU_EFUSE_BUCK_VEXT_OFFSET_VCOMP, n)
#define PMU_EFUSE_BUCK_VHPPA_OFFSET_VCOMP_SHIFT  5
#define PMU_EFUSE_BUCK_VHPPA_OFFSET_VCOMP_MASK   (0x1F << PMU_EFUSE_BUCK_VHPPA_OFFSET_VCOMP_SHIFT)
#define PMU_EFUSE_BUCK_VHPPA_OFFSET_VCOMP(n)     BITFIELD_VAL(PMU_EFUSE_BUCK_VHPPA_OFFSET_VCOMP, n)
#define PMU_EFUSE_VDIG_CODEC_COMP_SIGN           (1 << 10)
#define PMU_EFUSE_VDIG_CODEC_COMP_SHIFT          11
#define PMU_EFUSE_VDIG_CODEC_COMP_MASK           (0x7 << PMU_EFUSE_VDIG_CODEC_COMP_SHIFT)
#define PMU_EFUSE_VDIG_CODEC_COMP(n)             BITFIELD_VAL(PMU_EFUSE_VDIG_CODEC_COMP, n)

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

// PMU_EFUSE_PAGE_14
#define PMU_EFUSE_VCORE_THRESHOLD_SHIFT     0
#define PMU_EFUSE_VCORE_THRESHOLD_MASK      (0x1F << PMU_EFUSE_VCORE_THRESHOLD_SHIFT)
#define PMU_EFUSE_VCORE_THRESHOLD(n)        BITFIELD_VAL(PMU_EFUSE_VCORE_THRESHOLD, n)
#define PMU_EFUSE_VANA_THRESHOLD_SHIFT      5
#define PMU_EFUSE_VANA_THRESHOLD_MASK       (0x1F << PMU_EFUSE_VANA_THRESHOLD_SHIFT)
#define PMU_EFUSE_VANA_THRESHOLD(n)         BITFIELD_VAL(PMU_EFUSE_VANA_THRESHOLD, n)

// PMU_EFUSE_PAGE_15
#define PMU_EFUSE_VMIN_MAP_SHIFT            0
#define PMU_EFUSE_VMIN_MAP_MASK             (0xF << PMU_EFUSE_VMIN_MAP_SHIFT)
#define PMU_EFUSE_VMIN_MAP(n)               BITFIELD_VAL(PMU_EFUSE_VMIN_MAP, n)
#define PMU_EFUSE_VMIN_LP                   (1 << 12)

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
#define PMU_EFUSE_LDO_VEXT2_COMP_SHIFT      0
#define PMU_EFUSE_LDO_VEXT2_COMP_MASK       (0x1F << PMU_EFUSE_LDO_VEXT2_COMP_SHIFT)
#define PMU_EFUSE_LDO_VEXT2_COMP(n)         BITFIELD_VAL(PMU_EFUSE_LDO_VEXT2_COMP, n)
#define PMU_EFUSE_LDO_VEXT2_COMP_SIGN       (1 << 5)
#define PMU_EFUSE_LDO_VEXT2_LP_COMP_SHIFT   6
#define PMU_EFUSE_LDO_VEXT2_LP_COMP_MASK    (0x1F << PMU_EFUSE_LDO_VEXT2_LP_COMP_SHIFT)
#define PMU_EFUSE_LDO_VEXT2_LP_COMP(n)      BITFIELD_VAL(PMU_EFUSE_LDO_VEXT2_LP_COMP, n)
#define PMU_EFUSE_LDO_VEXT2_LP_COMP_SIGN    (1 << 11)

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

// PMU_EXT_EFUSE_PAGE_5
#define PMU_EXT_EFUSE_REVID_SHIFT           0
#define PMU_EXT_EFUSE_REVID_MASK            (0xF << PMU_EXT_EFUSE_REVID_SHIFT)
#define PMU_EXT_EFUSE_REVID(n)              BITFIELD_VAL(PMU_EXT_EFUSE_REVID, n)

// PMU_EXT_EFUSE_PAGE_RESERVED_7
#define PMU_EXT_EFUSE_VOLTAGE_DETECT_EN     (1 << 0)
#define PMU_EXT_EFUSE_CURRENT_DETECT_EN     (1 << 1)
/* EFUSE END */

/* ITN_PMU */
// REG_017
#define ITNPMU_REG_LDO_VCORE_L_BYPASS_DR    (1 << 9)
#define ITNPMU_REG_LDO_VCORE_L_BYPASS       (1 << 8)
/* ITN_PMU END */

/* ANA_REG */
// REG_081
#define REG_CODEC_CLKMUX_PU_CLK_26M         (1 << 6)
#define REG_CODEC_CLKMUX_LOWF_IN            (1 << 8)
#define REG_CODEC_CLKMUX_CKSEL_4ANA_SHIFT   9
#define REG_CODEC_CLKMUX_CKSEL_4ANA_MASK    (0x7 << REG_CODEC_CLKMUX_CKSEL_4ANA_SHIFT)
#define REG_CODEC_CLKMUX_CKSEL_4ANA(n)      BITFIELD_VAL(REG_CODEC_CLKMUX_CKSEL_4ANA, n)
#define REG_CODEC_CLKMUX_CKSEL_4IOPMU_SHIFT 12
#define REG_CODEC_CLKMUX_CKSEL_4IOPMU_MASK  (0x7 << REG_CODEC_CLKMUX_CKSEL_4IOPMU_SHIFT)
#define REG_CODEC_CLKMUX_CKSEL_4IOPMU(n)    BITFIELD_VAL(REG_CODEC_CLKMUX_CKSEL_4IOPMU, n)

// REG_082
#define REG_CODEC_CLKMUX_PU_CK_4IOPMU_SHIFT 2
#define REG_CODEC_CLKMUX_PU_CK_4IOPMU_MASK  (0x3 << REG_CODEC_CLKMUX_PU_CK_4IOPMU_SHIFT)
#define REG_CODEC_CLKMUX_PU_CK_4IOPMU(n)    BITFIELD_VAL(REG_CODEC_CLKMUX_PU_CK_4IOPMU, n)
#define REG_CODEC_CLKMUX_CLK_26M_DIV_SHIFT  4
#define REG_CODEC_CLKMUX_CLK_26M_DIV_MASK   (0x3 << REG_CODEC_CLKMUX_CLK_26M_DIV_SHIFT)
#define REG_CODEC_CLKMUX_CLK_26M_DIV(n)     BITFIELD_VAL(REG_CODEC_CLKMUX_CLK_26M_DIV, n)

// REG_083
#define REG_IO_CODEC_BUFFER_CLK_26M_TX_EN_1 (1 << 0)
#define REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1_SHIFT 1
#define REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1_MASK (0xF << REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1_SHIFT)
#define REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1(n) BITFIELD_VAL(REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1, n)

/* ANA_REG END */

/* RF_REG */
// REG_1F7
#define REG_BT_DPD_5G_EN                    (1 << 0)

// REG_1F8
#define REG_BT_DPD_PU                       (1 << 10)
#define REG_BT_DPD_PU_LDO                   (1 << 11)
#define REG_BT_DPD_PU_MUX_LDO               (1 << 12)
/* RF_REG */

/* WFRF_REG */
// REG_09
#define REG_BT_XTAL_PRECHARGE_DIORC         (1 << 5)
#define REG_BT_XTAL_PRECHARGE_DIORC_DR      (1 << 6)

// REG_0C
#define REG_DIG_XTAL_MDLL_DAC_CLK_EN        (1 << 8)
#define REG_DIG_XTAL_MDLL_DAC_CLK_EN_DR     (1 << 9)

// REG_0F
#define REG_DIG_XTAL_MDLL_TOFST_N_SHIFT     0
#define REG_DIG_XTAL_MDLL_TOFST_N_MASK      (0x1F << REG_DIG_XTAL_MDLL_TOFST_N_SHIFT)
#define REG_DIG_XTAL_MDLL_TOFST_N(n)        BITFIELD_VAL(REG_DIG_XTAL_MDLL_TOFST_N, n)

// REG_012
#define REG_MDLL_DLPF_IDN_IN_SHIFT          0
#define REG_MDLL_DLPF_IDN_IN_MASK           (0x1F << REG_MDLL_DLPF_IDN_IN_SHIFT)
#define REG_MDLL_DLPF_IDN_IN(n)             BITFIELD_VAL(REG_MDLL_DLPF_IDN_IN, n)
#define REG_MDLL_DLPF_IDN_IN_DR             (1 << 5)
#define REG_MDLL_DLPF_INIT_SHIFT            6
#define REG_MDLL_DLPF_INIT_MASK             (0xFF << REG_MDLL_DLPF_INIT_SHIFT)
#define REG_MDLL_DLPF_INIT(n)               BITFIELD_VAL(REG_MDLL_DLPF_INIT, n)
#define REG_MDLL_DLPF_LEAD_INV              (1 << 14)

// REG_11
#define REG_MDLL_DLF_GAIN1_SHIFT            9
#define REG_MDLL_DLF_GAIN1_MASK             (0xF << REG_MDLL_DLF_GAIN1_SHIFT)
#define REG_MDLL_DLF_GAIN1(n)               BITFIELD_VAL(REG_MDLL_DLF_GAIN1, n)

// REG_015
#define REG_XTAL_ACBUF_DUTY_COMPSATION_EN   (1 << 7)
#define REG_XTAL_ACBUF_MAIN_DIV2_EN         (1 << 8)
#define REG_XTAL_ACBUF_MAIN_SEL_SHIFT       9
#define REG_XTAL_ACBUF_MAIN_SEL_MASK        (0x3 << REG_XTAL_ACBUF_MAIN_SEL_SHIFT)
#define REG_XTAL_ACBUF_MAIN_SEL(n)          BITFIELD_VAL(REG_XTAL_ACBUF_MAIN_SEL, n)
#define REG_XTAL_ACBUF_SCHMITT_EN           (1 << 11)
#define REG_XTAL_DLL_CAL_INIT_DELAY_SHIFT   12
#define REG_XTAL_DLL_CAL_INIT_DELAY_MASK    (0x3 << REG_XTAL_DLL_CAL_INIT_DELAY_SHIFT)
#define REG_XTAL_DLL_CAL_INIT_DELAY(n)      BITFIELD_VAL(REG_XTAL_DLL_CAL_INIT_DELAY, n)

// REG_16
#define REG_XTAL_DLL_READY_MUX              (1 << 8)
#define REG_XTAL_DLL_READY_MUX_DR           (1 << 9)

// REG_1B
#define REG_XTAL_LDO_BYP_DIODE_RC_F         (1 << 9)
#define REG_XTAL_LDO_BYP_DIODE_RC_NBIAS     (1 << 10)
#define REG_XTAL_LDO_BYP_DIODE_RC_PBIAS     (1 << 11)

// REG_1C
#define REG_XTAL_LDO_VTUNE_CH22_SHIFT       0
#define REG_XTAL_LDO_VTUNE_CH22_MASK        (0x7 << REG_XTAL_LDO_VTUNE_CH22_SHIFT)
#define REG_XTAL_LDO_VTUNE_CH22(n)          BITFIELD_VAL(REG_XTAL_LDO_VTUNE_CH22, n)
#define REG_XTAL_LDO_VTUNE_CH46_SHIFT       3
#define REG_XTAL_LDO_VTUNE_CH46_MASK        (0x7 << REG_XTAL_LDO_VTUNE_CH46_SHIFT)
#define REG_XTAL_LDO_VTUNE_CH46(n)          BITFIELD_VAL(REG_XTAL_LDO_VTUNE_CH46, n)
#define REG_XTAL_LDO_VTUNE_CH70_SHIFT       6
#define REG_XTAL_LDO_VTUNE_CH70_MASK        (0x7 << REG_XTAL_LDO_VTUNE_CH70_SHIFT)
#define REG_XTAL_LDO_VTUNE_CH70(n)          BITFIELD_VAL(REG_XTAL_LDO_VTUNE_CH70, n)
#define REG_XTAL_LDO_VTUNE_OTHER_SHIFT      9
#define REG_XTAL_LDO_VTUNE_OTHER_MASK       (0x7 << REG_XTAL_LDO_VTUNE_OTHER_SHIFT)
#define REG_XTAL_LDO_VTUNE_OTHER(n)         BITFIELD_VAL(REG_XTAL_LDO_VTUNE_OTHER, n)
#define REG_XTAL_MAIN_BYP_CORE_RC_PB        (1 << 12)

// REG_01E
#define REG_XTAL_MAIN_ICORE_SEL_SHIFT       0
#define REG_XTAL_MAIN_ICORE_SEL_MASK        (0x1F << REG_XTAL_MAIN_ICORE_SEL_SHIFT)
#define REG_XTAL_MAIN_ICORE_SEL(n)          BITFIELD_VAL(REG_XTAL_MAIN_ICORE_SEL, n)
#define REG_XTAL_MAIN_IKICK_SEL_SHIFT       5
#define REG_XTAL_MAIN_IKICK_SEL_MASK        (0xF << REG_XTAL_MAIN_IKICK_SEL_SHIFT)
#define REG_XTAL_MAIN_IKICK_SEL(n)          BITFIELD_VAL(REG_XTAL_MAIN_IKICK_SEL, n)
#define REG_XTAL_MANAAC_EN                  (1 << 9)
#define REG_XTAL_MANKICK                    (1 << 10)
#define REG_XTAL_MANKICK_EN                 (1 << 11)
#define REG_XTAL_MDLL_BBPD_OFST_CAL_EN      (1 << 12)

// REG_1F
#define REG_XTAL_MDLL_DAC_CLK_SEL_SHIFT         0
#define REG_XTAL_MDLL_DAC_CLK_SEL_MASK          (0x3 << REG_XTAL_MDLL_DAC_CLK_SEL_SHIFT)
#define REG_XTAL_MDLL_DAC_CLK_SEL(n)            BITFIELD_VAL(REG_XTAL_MDLL_DAC_CLK_SEL, n)
#define REG_XTAL_MDLL_DAC_SWRC_SHIFT            2
#define REG_XTAL_MDLL_DAC_SWRC_MASK             (0x7 << REG_XTAL_MDLL_DAC_SWRC_SHIFT)
#define REG_XTAL_MDLL_DAC_SWRC(n)               BITFIELD_VAL(REG_XTAL_MDLL_DAC_SWRC, n)
#define REG_XTAL_MDLL_DLL_CORE_SWRC_SHIFT       7
#define REG_XTAL_MDLL_DLL_CORE_SWRC_MASK        (0x7 << REG_XTAL_MDLL_DLL_CORE_SWRC_SHIFT)
#define REG_XTAL_MDLL_DLL_CORE_SWRC(n)          BITFIELD_VAL(REG_XTAL_MDLL_DLL_CORE_SWRC, n)
#define REG_XTAL_MDLL_DLL_DIG_SWRC_SHIFT        10
#define REG_XTAL_MDLL_DLL_DIG_SWRC_MASK         (0x7 << REG_XTAL_MDLL_DLL_DIG_SWRC_SHIFT)
#define REG_XTAL_MDLL_DLL_DIG_SWRC(n)           BITFIELD_VAL(REG_XTAL_MDLL_DLL_DIG_SWRC, n)
#define REG_XTAL_MDLL_DLL_MULTI_SHIFT           13
#define REG_XTAL_MDLL_DLL_MULTI_MASK            (0x7 << REG_XTAL_MDLL_DLL_MULTI_SHIFT)
#define REG_XTAL_MDLL_DLL_MULTI(n)              BITFIELD_VAL(REG_XTAL_MDLL_DLL_MULTI, n)

// REG_021
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_SHIFT     0
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_MASK      (0x3 << REG_DIG_XTAL_MDLL_ADC_CLK_SEL_SHIFT)
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL(n)        BITFIELD_VAL(REG_DIG_XTAL_MDLL_ADC_CLK_SEL, n)
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_1M_SHIFT  2
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_1M_MASK   (0x3 << REG_DIG_XTAL_MDLL_ADC_CLK_SEL_1M_SHIFT)
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_1M(n)     BITFIELD_VAL(REG_DIG_XTAL_MDLL_ADC_CLK_SEL_1M, n)
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_2M_SHIFT  4
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_2M_MASK   (0x3 << REG_DIG_XTAL_MDLL_ADC_CLK_SEL_2M_SHIFT)
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_2M(n)     BITFIELD_VAL(REG_DIG_XTAL_MDLL_ADC_CLK_SEL_2M, n)
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_4M_SHIFT  6
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_4M_MASK   (0x3 << REG_DIG_XTAL_MDLL_ADC_CLK_SEL_4M_SHIFT)
#define REG_DIG_XTAL_MDLL_ADC_CLK_SEL_4M(n)     BITFIELD_VAL(REG_DIG_XTAL_MDLL_ADC_CLK_SEL_4M, n)

// REG_024
#define REG_BBPLL_CORE_C_LPF_SHIFT          11
#define REG_BBPLL_CORE_C_LPF_MASK           (0xF << REG_BBPLL_CORE_C_LPF_SHIFT)
#define REG_BBPLL_CORE_C_LPF(n)             BITFIELD_VAL(REG_BBPLL_CORE_C_LPF, n)

// REG_025
#define REG_BBPLL_CORE_DIV_MOD              (1 << 9)

// REG_026
#define REG_BBPLL_CORE_MSSF_C2_SHIFT        0
#define REG_BBPLL_CORE_MSSF_C2_MASK         (0x1F << REG_BBPLL_CORE_MSSF_C2_SHIFT)
#define REG_BBPLL_CORE_MSSF_C2(n)           BITFIELD_VAL(REG_BBPLL_CORE_MSSF_C2, n)
#define REG_BBPLL_CORE_R_LPF_SHIFT          12
#define REG_BBPLL_CORE_R_LPF_MASK           (0xF << REG_BBPLL_CORE_R_LPF_SHIFT)
#define REG_BBPLL_CORE_R_LPF(n)             BITFIELD_VAL(REG_BBPLL_CORE_R_LPF, n)

// REG_027
#define REG_BBPLL_CORE_R_LPF_2ND_SHIFT      0
#define REG_BBPLL_CORE_R_LPF_2ND_MASK       (0xF << REG_BBPLL_CORE_R_LPF_2ND_SHIFT)
#define REG_BBPLL_CORE_R_LPF_2ND(n)         BITFIELD_VAL(REG_BBPLL_CORE_R_LPF_2ND, n)
#define REG_BBPLL_CORE_SWRC_BUF_SHIFT       4
#define REG_BBPLL_CORE_SWRC_BUF_MASK        (0xF << REG_BBPLL_CORE_SWRC_BUF_SHIFT)
#define REG_BBPLL_CORE_SWRC_BUF(n)          BITFIELD_VAL(REG_BBPLL_CORE_SWRC_BUF, n)
#define REG_BBPLL_CORE_SWRC_LOGIC_SHIFT     8
#define REG_BBPLL_CORE_SWRC_LOGIC_MASK      (0xF << REG_BBPLL_CORE_SWRC_LOGIC_SHIFT)
#define REG_BBPLL_CORE_SWRC_LOGIC(n)        BITFIELD_VAL(REG_BBPLL_CORE_SWRC_LOGIC, n)

// REG_028
#define REG_BBPLL_CORE_SWRC_RING_SHIFT      0
#define REG_BBPLL_CORE_SWRC_RING_MASK       (0x1F << REG_BBPLL_CORE_SWRC_RING_SHIFT)
#define REG_BBPLL_CORE_SWRC_RING(n)         BITFIELD_VAL(REG_BBPLL_CORE_SWRC_RING, n)

// REG_029
#define REG_BBPLL_LDO_BYP_DIODE_RC_FB1      (1 << 7)
#define REG_BBPLL_LDO_BYP_DIODE_RC_FB2      (1 << 8)
#define REG_BBPLL_LDO_BYP_DIODE_RC_NBIAS    (1 << 9)
#define REG_BBPLL_LDO_BYP_DIODE_RC_PBIAS    (1 << 10)
#define REG_BBPLL_LDO_HP_EN                 (1 << 11)
#define REG_BBPLL_LDO_PRECHG                (1 << 12)
#define REG_BBPLL_LDO_PRECHG_DR             (1 << 13)

// REG_02A
#define REG_BBPLL_LDO_VOUT_SEL_SHIFT        0
#define REG_BBPLL_LDO_VOUT_SEL_MASK         (0x7 << REG_BBPLL_LDO_VOUT_SEL_SHIFT)
#define REG_BBPLL_LDO_VOUT_SEL(n)           BITFIELD_VAL(REG_BBPLL_LDO_VOUT_SEL, n)
#define REG_BBPLL_MULTIPLE_SHIFT            5
#define REG_BBPLL_MULTIPLE_MASK             (0xF << REG_BBPLL_MULTIPLE_SHIFT)
#define REG_BBPLL_MULTIPLE(n)               BITFIELD_VAL(REG_BBPLL_MULTIPLE, n)
#define REG_BBPLL_PU_BBPLL                  (1 << 10)
#define REG_BBPLL_PU_BBPLL_DR               (1 << 11)

// REG_32
#define REG_XTAL_DUTY_CAL_REPEAT            (1 << 0)
#define REG_XTAL_DUTY_CNT_NUM_SHIFT         1
#define REG_XTAL_DUTY_CNT_NUM_MASK          (0x1FF << REG_XTAL_DUTY_CNT_NUM_SHIFT)
#define REG_XTAL_DUTY_CNT_NUM(n)            BITFIELD_VAL(REG_XTAL_DUTY_CNT_NUM, n)
#define REG_XTAL_DUTY_MICRO_CAL_EN          (1 << 10)
#define REG_XTAL_DUTY_MICRO_CAL_SEL         (1 << 11)

// REG_33
#define REG_XTAL_DUTY_SEL_SHIFT             0
#define REG_XTAL_DUTY_SEL_MASK              (0x7F << REG_XTAL_DUTY_SEL_SHIFT)
#define REG_XTAL_DUTY_SEL(n)                BITFIELD_VAL(REG_XTAL_DUTY_SEL, n)
#define REG_XTAL_DUTY_SEL_DR                (1 << 7)
#define REG_XTAL_DUTY_SEL_MICRO_SHIFT       8
#define REG_XTAL_DUTY_SEL_MICRO_MASK        (0x7F << REG_XTAL_DUTY_SEL_MICRO_SHIFT)
#define REG_XTAL_DUTY_SEL_MICRO(n)          BITFIELD_VAL(REG_XTAL_DUTY_SEL_MICRO, n)
#define REG_XTAL_DUTY_SEL_MICRO_DR          (1 << 15)

// REG_34
#define REG_XTAL_INCR_DIR_DUTY              (1 << 0)
#define REG_XTAL_INCR_DIR_MICRO             (1 << 1)
#define REG_XTAL_INCR_DIR_OFST              (1 << 2)
#define REG_XTAL_MICRO_CNT_NUM_SHIFT        3
#define REG_XTAL_MICRO_CNT_NUM_MASK         (0x1FF << REG_XTAL_MICRO_CNT_NUM_SHIFT)
#define REG_XTAL_MICRO_CNT_NUM(n)           BITFIELD_VAL(REG_XTAL_MICRO_CNT_NUM, n)
#define REG_XTAL_NEG_RESULT_EN              (1 << 12)
#define REG_XTAL_NEG_RESULT_POL             (1 << 13)
#define REG_XTAL_OFST_CAL_EN                (1 << 14)

// REG_35
#define REG_XTAL_OFST_CNT_NUM_SHIFT         0
#define REG_XTAL_OFST_CNT_NUM_MASK          (0x1FF << REG_XTAL_OFST_CNT_NUM_SHIFT)
#define REG_XTAL_OFST_CNT_NUM(n)            BITFIELD_VAL(REG_XTAL_OFST_CNT_NUM, n)
#define REG_XTAL_OFST_SEL_SHIFT             9
#define REG_XTAL_OFST_SEL_MASK              (0x3F << REG_XTAL_OFST_SEL_SHIFT)
#define REG_XTAL_OFST_SEL(n)                BITFIELD_VAL(REG_XTAL_OFST_SEL, n)
#define REG_XTAL_OFST_SEL_DR                (1 << 15)

// REG_36
#define REG_XTAL_POS_RESULT_EN              (1 << 0)
#define REG_XTAL_POS_RESULT_POL             (1 << 1)
#define REG_XTAL_WAIT_TIME_SHIFT            2
#define REG_XTAL_WAIT_TIME_MASK             (0x7F << REG_XTAL_WAIT_TIME_SHIFT)
#define REG_XTAL_WAIT_TIME(n)               BITFIELD_VAL(REG_XTAL_WAIT_TIME, n)
#define REG_XTAL_PRECHG_MAIN_RFB_DISABLE    (1 << 9)
#define REG_XTAL_PRECHG_MAIN_RFB_SET        (1 << 10)

// REG_38
#define REG_XTAL_CAL_DBG1_SHIFT             0
#define REG_XTAL_CAL_DBG1_MASK              (0xFFFF << REG_XTAL_CAL_DBG1_SHIFT)
#define REG_XTAL_CAL_DBG1(n)                BITFIELD_VAL(REG_XTAL_CAL_DBG1, n)

// REG_070
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22_SHIFT   3
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22_MASK    (0xF << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22(n)      BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22, n)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46_SHIFT   7
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46_MASK    (0xF << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46(n)      BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46, n)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70_SHIFT   11
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70_MASK    (0xF << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70(n)      BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70, n)

// REG_071
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER_SHIFT  0
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER_MASK   (0xF << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER(n)     BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER, n)
#define REG_XTAL_MDLL_REFX2_EN                      (1 << 5)
#define REG_XTAL_MDLL_VAR_BIT_SHIFT                 6
#define REG_XTAL_MDLL_VAR_BIT_MASK                  (0x7 << REG_XTAL_MDLL_VAR_BIT_SHIFT)
#define REG_XTAL_MDLL_VAR_BIT(n)                    BITFIELD_VAL(REG_XTAL_MDLL_VAR_BIT, n)

// REG_080
#define REG_SYSPLL_240M_CNTNUM_SHIFT        1
#define REG_SYSPLL_240M_CNTNUM_MASK         (0x1FFF << REG_SYSPLL_240M_CNTNUM_SHIFT)
#define REG_SYSPLL_240M_CNTNUM(n)           BITFIELD_VAL(REG_SYSPLL_240M_CNTNUM, n)

// REG_082
#define REG_SYSPLL_DITHER_BYPASS            (1 << 0)

// REG_083
#define REG_SYSPLL_DIV_INT_DR               (1 << 0)
#define REG_SYSPLL_DTC_CTL_SEL              (1 << 1)
#define REG_SYSPLL_INT_DEC_SEL_SHIFT        4
#define REG_SYSPLL_INT_DEC_SEL_MASK         (0x7 << REG_SYSPLL_INT_DEC_SEL_SHIFT)
#define REG_SYSPLL_INT_DEC_SEL(n)           BITFIELD_VAL(REG_SYSPLL_INT_DEC_SEL, n)

// REG_084
#define REG_SYSPLL_LPF_C1_EN_SHIFT          10
#define REG_SYSPLL_LPF_C1_EN_MASK           (0xF << REG_SYSPLL_LPF_C1_EN_SHIFT)
#define REG_SYSPLL_LPF_C1_EN(n)             BITFIELD_VAL(REG_SYSPLL_LPF_C1_EN, n)

// REG_085
#define REG_SYSPLL_LPF_PRECHARGE            (1 << 0)
#define REG_SYSPLL_LPF_PRECHARGE_DR         (1 << 1)
#define REG_SYSPLL_LPF_R1_EN_SHIFT          2
#define REG_SYSPLL_LPF_R1_EN_MASK           (0x3 << REG_SYSPLL_LPF_R1_EN_SHIFT)
#define REG_SYSPLL_LPF_R1_EN(n)             BITFIELD_VAL(REG_SYSPLL_LPF_R1_EN, n)
#define REG_SYSPLL_PDIV_DIVN_ADC_SHIFT      4
#define REG_SYSPLL_PDIV_DIVN_ADC_MASK       (0xF << REG_SYSPLL_PDIV_DIVN_ADC_SHIFT)
#define REG_SYSPLL_PDIV_DIVN_ADC(n)         BITFIELD_VAL(REG_SYSPLL_PDIV_DIVN_ADC, n)
#define REG_SYSPLL_PDIV_DIVN_AUX_SHIFT      8
#define REG_SYSPLL_PDIV_DIVN_AUX_MASK       (0xF << REG_SYSPLL_PDIV_DIVN_AUX_SHIFT)
#define REG_SYSPLL_PDIV_DIVN_AUX(n)         BITFIELD_VAL(REG_SYSPLL_PDIV_DIVN_AUX, n)
#define REG_SYSPLL_PDIV_DIVN_CORE_SHIFT     12
#define REG_SYSPLL_PDIV_DIVN_CORE_MASK      (0xF << REG_SYSPLL_PDIV_DIVN_CORE_SHIFT)
#define REG_SYSPLL_PDIV_DIVN_CORE(n)        BITFIELD_VAL(REG_SYSPLL_PDIV_DIVN_CORE, n)

// REG_086
#define REG_SYSPLL_PFD_FREF_SEL_SHIFT       12
#define REG_SYSPLL_PFD_FREF_SEL_MASK        (0x3 << REG_SYSPLL_PFD_FREF_SEL_SHIFT)
#define REG_SYSPLL_PFD_FREF_SEL(n)          BITFIELD_VAL(REG_SYSPLL_PFD_FREF_SEL, n)

// REG_087
#define REG_SYSPLL_PFD_FREF_SEL_DLY_SHIFT   0
#define REG_SYSPLL_PFD_FREF_SEL_DLY_MASK    (0x7 << REG_SYSPLL_PFD_FREF_SEL_DLY_SHIFT)
#define REG_SYSPLL_PFD_FREF_SEL_DLY(n)      BITFIELD_VAL(REG_SYSPLL_PFD_FREF_SEL_DLY, n)
#define REG_SYSPLL_PFD_VRES_SHIFT           5
#define REG_SYSPLL_PFD_VRES_MASK            (0xF << REG_SYSPLL_PFD_VRES_SHIFT)
#define REG_SYSPLL_PFD_VRES(n)              BITFIELD_VAL(REG_SYSPLL_PFD_VRES, n)
#define REG_SYSPLL_PRECHARGE_TIME_SHIFT     9
#define REG_SYSPLL_PRECHARGE_TIME_MASK      (0x3F << REG_SYSPLL_PRECHARGE_TIME_SHIFT)
#define REG_SYSPLL_PRECHARGE_TIME(n)        BITFIELD_VAL(REG_SYSPLL_PRECHARGE_TIME, n)

// REG_089
#define REG_SYSPLL_RST_DIVN_ADC_DR          (1 << 0)
#define REG_SYSPLL_RST_DIVN_AUX             (1 << 1)

// REG_96
#define REG_BT_RFPLL_RFVCO_ILDE             (1 << 0)
#define REG_BT_RFPLL_RFVCO_ILDE_DR          (1 << 1)
#define REG_WIFI_EPTA_GRANT                 (1 << 2)
#define REG_WIFI_EPTA_GRANT_BT              (1 << 3)
#define REG_WIFI_EPTA_GRANT_BT_DR           (1 << 4)
#define REG_WIFI_EPTA_GRANT_DR              (1 << 5)
#define REG_WIFI_RFPLL_RFVCO_ILDE           (1 << 6)
#define REG_WIFI_RFPLL_RFVCO_ILDE_DR        (1 << 7)
#define REG_WIFI_RFPLL_GRANT_DR             (1 << 8)
#define REG_WIFI_RFPLL_GRANT                (1 << 9)
#define REG_XTAL_CAPURE_SEL_DUTY            (1 << 10)
#define REG_XTAL_CAPURE_NUM_SHIFT           11
#define REG_XTAL_CAPURE_NUM_MASK            (0x7 << REG_XTAL_CAPURE_NUM_SHIFT)
#define REG_XTAL_CAPURE_NUM(n)              BITFIELD_VAL(REG_XTAL_CAPURE_NUM, n)
#define REG_BBPLL_CLK_MAC_EN                (1 << 14)

// REG_97
#define REG_XTAL_CAL_DBG3_SHIFT             0
#define REG_XTAL_CAL_DBG3_MASK              (0xFFFF << REG_XTAL_CAL_DBG3_SHIFT)
#define REG_XTAL_CAL_DBG3(n)                BITFIELD_VAL(REG_XTAL_CAL_DBG3, n)

// REG_98
#define REG_XTAL_CAL_DBG4_SHIFT             0
#define REG_XTAL_CAL_DBG4_MASK              (0xFFFF << REG_XTAL_CAL_DBG4_SHIFT)
#define REG_XTAL_CAL_DBG4(n)                BITFIELD_VAL(REG_XTAL_CAL_DBG4, n)

// REG_357
#define REG_WIFI_DPD_5G_EN                  (1 << 0)

// REG_358
#define REG_WIFI_DPD_PU                     (1 << 10)
#define REG_WIFI_DPD_PU_LDO                 (1 << 11)
#define REG_WIFI_DPD_PU_MUX_LDO             (1 << 12)
/* WFRF_REG */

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
    PMU_REG_ANA_82              = ANA_REG(0x82),
    PMU_REG_ANA_83              = ANA_REG(0x83),

    // RF
    PMU_REG_RF_00               = RF_REG(0x00),
    PMU_REG_RF1_F7              = RF1_REG(0xF7),
    PMU_REG_RF1_F8              = RF1_REG(0xF8),

    // WFRF
    PMU_REG_WFRF_00             = WFRF_REG(0x00),
    PMU_REG_WFRF_09             = WFRF_REG(0x09),
    PMU_REG_WFRF_0C             = WFRF_REG(0x0C),
    PMU_REG_WFRF_0F             = WFRF_REG(0x0F),
    PMU_REG_WFRF_11             = WFRF_REG(0x11),
    PMU_REG_WFRF_15             = WFRF_REG(0x15),
    PMU_REG_WFRF_16             = WFRF_REG(0x16),
    PMU_REG_WFRF_1B             = WFRF_REG(0x1B),
    PMU_REG_WFRF_1C             = WFRF_REG(0x1C),
    PMU_REG_WFRF_1E             = WFRF_REG(0x1E),
    PMU_REG_WFRF_1F             = WFRF_REG(0x1F),
    PMU_REG_WFRF_21             = WFRF_REG(0x21),
    PMU_REG_WFRF_24             = WFRF_REG(0x24),
    PMU_REG_WFRF_25             = WFRF_REG(0x25),
    PMU_REG_WFRF_26             = WFRF_REG(0x26),
    PMU_REG_WFRF_27             = WFRF_REG(0x27),
    PMU_REG_WFRF_28             = WFRF_REG(0x28),
    PMU_REG_WFRF_29             = WFRF_REG(0x29),
    PMU_REG_WFRF_2A             = WFRF_REG(0x2A),
    PMU_REG_WFRF_32             = WFRF_REG(0x32),
    PMU_REG_WFRF_33             = WFRF_REG(0x33),
    PMU_REG_WFRF_34             = WFRF_REG(0x34),
    PMU_REG_WFRF_35             = WFRF_REG(0x35),
    PMU_REG_WFRF_36             = WFRF_REG(0x36),
    PMU_REG_WFRF_38             = WFRF_REG(0x38),
    PMU_REG_WFRF_70             = WFRF_REG(0x70),
    PMU_REG_WFRF_71             = WFRF_REG(0x71),
    PMU_REG_WFRF_80             = WFRF_REG(0x80),
    PMU_REG_WFRF_82             = WFRF_REG(0x82),
    PMU_REG_WFRF_83             = WFRF_REG(0x83),
    PMU_REG_WFRF_84             = WFRF_REG(0x84),
    PMU_REG_WFRF_85             = WFRF_REG(0x85),
    PMU_REG_WFRF_86             = WFRF_REG(0x86),
    PMU_REG_WFRF_87             = WFRF_REG(0x87),
    PMU_REG_WFRF_89             = WFRF_REG(0x89),
    PMU_REG_WFRF_8A             = WFRF_REG(0x8A),
    PMU_REG_WFRF_8B             = WFRF_REG(0x8B),
    PMU_REG_WFRF_8C             = WFRF_REG(0x8C),
    PMU_REG_WFRF_96             = WFRF_REG(0x96),
    PMU_REG_WFRF_97             = WFRF_REG(0x97),
    PMU_REG_WFRF_98             = WFRF_REG(0x98),
    PMU_REG_WFRF_357            = WFRF_REG(0x357),
    PMU_REG_WFRF_358            = WFRF_REG(0x358),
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
    PMU_VCORE_IIR_FREQ_MEDIUM       = (1 << 9),
    PMU_VCORE_IIR_EQ_FREQ_HIGH      = (1 << 10),
    PMU_VCORE_IIR_EQ_FREQ_MEDIUM    = (1 << 11),
    PMU_VCORE_FIR_FREQ_HIGH         = (1 << 12),
    PMU_VCORE_PSRAM_FREQ_HIGH       = (1 << 13),
    PMU_VCORE_PSRAM_FREQ_MEDIUM     = (1 << 14),
    PMU_VCORE_AXI_FREQ_MEDIUM_LOW   = (1 << 15),
    PMU_VCORE_AXI_FREQ_MEDIUM       = (1 << 16),
    PMU_VCORE_AXI_FREQ_HIGH         = (1 << 17),
    PMU_VCORE_PMU_RESET             = (1 << 18),
    PMU_VCORE_EFUSE_CTRL            = (1 << 19),
    PMU_VCORE_TEMPERATURE_LOW       = (1 << 20),
    PMU_VCORE_PSRAM1_FREQ_HIGH      = (1 << 21),
    PMU_VCORE_WIFI_FREQ_MEDIUM      = (1 << 22),
    PMU_VCORE_WIFI_FREQ_HIGH        = (1 << 23),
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

static OPT_TYPE POSSIBLY_UNUSED uint16_t vana_mv = (uint16_t)(VANA_VOLT * 1000);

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

static uint8_t POSSIBLY_UNUSED dig_lp_ldo_low_temperature = 0;
static uint8_t POSSIBLY_UNUSED dig_lp_dcdc_low_temperature = 0;
static uint8_t POSSIBLY_UNUSED dig_lp_ldo_normal_temperature = 0;
static uint8_t POSSIBLY_UNUSED dig_lp_dcdc_normal_temperature = 0;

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

static uint8_t POSSIBLY_UNUSED BOOT_BSS_LOC vmin_lp_map;

static bool direct_set_vcore;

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
    uint32_t chip_id;
    uint32_t metal_id;
    uint32_t aon_rev_id;
    uint16_t val_efuse;
    uint16_t val;

    pmu_read(PMU_REG_METAL_ID, &val);
    chip_id = GET_BITFIELD(val, CHIPID);

    if (chip_id == 0x18D) {
        pmu_type = PMU_CHIP_TYPE_1813;
    } else if (chip_id == 0x18F) {
        pmu_type = PMU_CHIP_TYPE_1806P;
    }

    if (0) {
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

    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        if (pmu_ext_get_efuse(PMU_EXT_EFUSE_PAGE_5, &val) == 0) {
            pmu_metal_id = GET_BITFIELD(val, PMU_EXT_EFUSE_REVID);
        } else {
            pmu_metal_id = HAL_CHIP_METAL_ID_1;
        }
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        pmu_metal_id = GET_BITFIELD(val, REVID);
    }

    aon_rev_id = hal_cmu_get_aon_revision_id();
    pmu_get_efuse(PMU_EFUSE_PAGE_C, &val_efuse);
    metal_id = GET_BITFIELD(val_efuse, PMU_EFUSE_REV_ID);

    if (aon_rev_id >= HAL_CHIP_METAL_ID_1) {
        metal_id = aon_rev_id + metal_id;
    } else {
        metal_id = aon_rev_id;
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

        drv_boot_ops->boot_init(false, &cfg);
    }

#ifndef __WATCHER_DOG_RESET__
    pmu_wdt_stop();
#endif

#ifdef APSRAM_ENABLE
    if (0) {
#ifdef COMPAT_1813
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        pmu_1813p_vana_init_volt(vana_mv);
#endif
#ifdef COMPAT_1806P
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        pmu_1806p_vana_init_volt(vana_mv);
        if (vana_mv > 900) {
            pmu_1806p_vext2_ramp_volt(900, 900, 0);
            pmu_1806p_vext2_bypass_enable(false);
        }
#endif
    }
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

float pmu_syspll_get_ref(void)
{
    uint16_t val;
    float mult_coef;

    pmu_read(PMU_REG_WFRF_86, &val);

    if (GET_BITFIELD(val, REG_SYSPLL_PFD_FREF_SEL) == 3) {
        mult_coef = 2;
    } else if (GET_BITFIELD(val, REG_SYSPLL_PFD_FREF_SEL) == 0) {
        mult_coef = 0.5;
    } else {
        mult_coef = 1;
    }
    return mult_coef;
}

void BOOT_TEXT_FLASH_LOC pmu_syspll_pll_update(uint64_t pll_cfg_val)
{
    uint16_t v[3];
    uint16_t val;

    v[0] = pll_cfg_val & 0xFFFF;
    v[1] = (pll_cfg_val >> 16) & 0xFFFF;
    v[2] = (pll_cfg_val >> 32) & 0xFFFF;

    val = v[0];
    pmu_write(PMU_REG_WFRF_8A, val);

    val = v[1];
    pmu_write(PMU_REG_WFRF_8B, val);

    val = v[2];
    pmu_write(PMU_REG_WFRF_8C, val);
}

#define CODEC_FREQ                  (48000 * 512)
#define PLL_DIV                     (16)
#define CRYSTAL                     (24000000)
#ifdef SYSPLL_MHZ
#define SYSPLL_FREQ                 (SYSPLL_MHZ * 1000000)
#else
#define SYSPLL_FREQ                 (CODEC_FREQ * PLL_DIV)
#endif
static void BOOT_TEXT_FLASH_LOC pmu_syspll_init(void)
{
    uint16_t val;
    uint64_t PLL_cfg_val;
    uint16_t cnt_num;

    pmu_read(PMU_REG_WFRF_82, &val);
    val |= REG_SYSPLL_DITHER_BYPASS;
    pmu_write(PMU_REG_WFRF_82, val);

    pmu_read(PMU_REG_WFRF_83, &val);
    val |= REG_SYSPLL_DTC_CTL_SEL;
    val = SET_BITFIELD(val, REG_SYSPLL_INT_DEC_SEL, 0x6);
    pmu_write(PMU_REG_WFRF_83, val);

    pmu_read(PMU_REG_WFRF_85, &val);
    val = SET_BITFIELD(val, REG_SYSPLL_LPF_R1_EN, 0x3);
    val = SET_BITFIELD(val, REG_SYSPLL_PDIV_DIVN_AUX, 0x4);
    val = SET_BITFIELD(val, REG_SYSPLL_PDIV_DIVN_CORE, 0x1);
    pmu_write(PMU_REG_WFRF_85, val);

    pmu_read(PMU_REG_WFRF_84, &val);
    val = SET_BITFIELD(val, REG_SYSPLL_LPF_C1_EN, 0x8);
    pmu_write(PMU_REG_WFRF_84, val);

    pmu_read(PMU_REG_WFRF_87, &val);
    val = SET_BITFIELD(val, REG_SYSPLL_PFD_FREF_SEL_DLY, 0x1);
    val = SET_BITFIELD(val, REG_SYSPLL_PFD_VRES, 0xF);
    val = SET_BITFIELD(val, REG_SYSPLL_PRECHARGE_TIME, 0x5);
    pmu_write(PMU_REG_WFRF_87, val);

    PLL_cfg_val = ((uint64_t)(1 << 25) * SYSPLL_FREQ + CRYSTAL) / (CRYSTAL * 2);
    pmu_syspll_pll_update(PLL_cfg_val);

    //if SYSPLL_FREQ >200M,set REG_SYSPLL_PFD_FREF_SEL=3,else set 2
    pmu_read(PMU_REG_WFRF_86, &val);
    val = SET_BITFIELD(val, REG_SYSPLL_PFD_FREF_SEL, 3);
    pmu_write(PMU_REG_WFRF_86, val);

    pmu_read(PMU_REG_WFRF_80, &val);
    cnt_num = (SYSPLL_FREQ / 1000000) / 3;
    val = SET_BITFIELD(val, REG_SYSPLL_240M_CNTNUM, cnt_num);
    pmu_write(PMU_REG_WFRF_80, val);

    pmu_read(PMU_REG_WFRF_89, &val);
    val |= REG_SYSPLL_RST_DIVN_ADC_DR | REG_SYSPLL_RST_DIVN_AUX;
    pmu_write(PMU_REG_WFRF_89, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_rf_bbpll_init(void)
{
    uint16_t val = 0;

    // pll_pre_set
    pmu_read(PMU_REG_WFRF_29, &val);
    val &= ~REG_BBPLL_LDO_BYP_DIODE_RC_FB1;
    val &= ~REG_BBPLL_LDO_BYP_DIODE_RC_FB2;
    val &= ~REG_BBPLL_LDO_BYP_DIODE_RC_NBIAS;
    val &= ~REG_BBPLL_LDO_BYP_DIODE_RC_PBIAS;
    val |= ~REG_BBPLL_LDO_HP_EN;
    val &= ~(REG_BBPLL_LDO_PRECHG | REG_BBPLL_LDO_PRECHG_DR);
    pmu_write(PMU_REG_WFRF_29, val);

    // low power
    pmu_read(PMU_REG_WFRF_2A, &val);
    val = SET_BITFIELD(val, REG_BBPLL_LDO_VOUT_SEL, 0x1);
    pmu_write(PMU_REG_WFRF_2A, val);

    pmu_read(PMU_REG_WFRF_27, &val);
    val = SET_BITFIELD(val, REG_BBPLL_CORE_R_LPF_2ND, 0x0);
    val = SET_BITFIELD(val, REG_BBPLL_CORE_SWRC_BUF, 0x2);
    val = SET_BITFIELD(val, REG_BBPLL_CORE_SWRC_LOGIC, 0x2);
    pmu_write(PMU_REG_WFRF_27, val);

    pmu_read(PMU_REG_WFRF_28, &val);
    val = SET_BITFIELD(val, REG_BBPLL_CORE_SWRC_RING, 0x4);
    pmu_write(PMU_REG_WFRF_28, val);

    pmu_read(PMU_REG_WFRF_26, &val);
    val = SET_BITFIELD(val, REG_BBPLL_CORE_MSSF_C2, 0x2);
    val = SET_BITFIELD(val, REG_BBPLL_CORE_R_LPF, 0x1);
    pmu_write(PMU_REG_WFRF_26, val);

    pmu_read(PMU_REG_WFRF_24, &val);
    val = SET_BITFIELD(val, REG_BBPLL_CORE_C_LPF, 0x4);
    pmu_write(PMU_REG_WFRF_24, val);

    // bbpll_240M
    pmu_read(PMU_REG_WFRF_25, &val);
    val |= REG_BBPLL_CORE_DIV_MOD;
    pmu_write(PMU_REG_WFRF_25, val);

    pmu_read(PMU_REG_WFRF_2A, &val);
    val = SET_BITFIELD(val, REG_BBPLL_MULTIPLE, 0x5);
    pmu_write(PMU_REG_WFRF_2A, val);

    // bbpll reset
    pmu_read(PMU_REG_WFRF_2A, &val);
    val |= REG_BBPLL_PU_BBPLL_DR;
    val &= ~REG_BBPLL_PU_BBPLL;
    pmu_write(PMU_REG_WFRF_2A, val);
    hal_sys_timer_delay(US_TO_TICKS(1000));
    pmu_read(PMU_REG_WFRF_2A, &val);
    val |= (REG_BBPLL_PU_BBPLL | REG_BBPLL_PU_BBPLL_DR);
    pmu_write(PMU_REG_WFRF_2A, val);
    pmu_read(PMU_REG_WFRF_2A, &val);
    val &= ~(REG_BBPLL_PU_BBPLL | REG_BBPLL_PU_BBPLL_DR);
    pmu_write(PMU_REG_WFRF_2A, val);
}

#ifndef MDLL_MHZ
#define MDLL_MHZ                   (192)
#endif

static void BOOT_TEXT_FLASH_LOC pmu_mdll_init(uint32_t freq)
{
    uint16_t val = 0;

    // mdll init
    pmu_read(PMU_REG_WFRF_1F, &val);
    val = SET_BITFIELD(val, REG_XTAL_MDLL_DLL_DIG_SWRC, 0x3);
    val = SET_BITFIELD(val, REG_XTAL_MDLL_DAC_SWRC, 0x3);
    pmu_write(PMU_REG_WFRF_1F, val);

    pmu_read(PMU_REG_WFRF_11, &val);
    val = SET_BITFIELD(val, REG_MDLL_DLF_GAIN1, 0x0);
    pmu_write(PMU_REG_WFRF_11, val);

    pmu_read(PMU_REG_WFRF_71, &val);
    val = SET_BITFIELD(val, REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER, 0x4);
    pmu_write(PMU_REG_WFRF_71, val);

    pmu_read(PMU_REG_WFRF_70, &val);
    val = SET_BITFIELD(val, REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22, 0x4);
    val = SET_BITFIELD(val, REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46, 0x4);
    val = SET_BITFIELD(val, REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70, 0x4);
    pmu_write(PMU_REG_WFRF_70, val);

    pmu_read(PMU_REG_WFRF_0F, &val);
    val = SET_BITFIELD(val, REG_DIG_XTAL_MDLL_TOFST_N, 0x1F);
    pmu_write(PMU_REG_WFRF_0F, val);

    // mdll clk freq config
    if (freq == 240000000) {
        // config 240M mdll for wifi only
        pmu_read(PMU_REG_WFRF_1F, &val);
        val = SET_BITFIELD(val, REG_XTAL_MDLL_DLL_CORE_SWRC, 0x3);
        val = SET_BITFIELD(val, REG_XTAL_MDLL_DLL_MULTI, 0x4);
        val = SET_BITFIELD(val, REG_XTAL_MDLL_DAC_CLK_SEL, 0x2);
        pmu_write(PMU_REG_WFRF_1F, val);

        pmu_read(PMU_REG_WFRF_71, &val);
        val |= REG_XTAL_MDLL_REFX2_EN;
        val = SET_BITFIELD(val, REG_XTAL_MDLL_VAR_BIT, 0x2);
        pmu_write(PMU_REG_WFRF_71, val);
    } else {
        // default config 192M mdll for bt only, bt wifi coex
        pmu_read(PMU_REG_WFRF_1F, &val);
        val = SET_BITFIELD(val, REG_XTAL_MDLL_DLL_CORE_SWRC, 0x1);
        val = SET_BITFIELD(val, REG_XTAL_MDLL_DLL_MULTI, 0x7);
        val = SET_BITFIELD(val, REG_XTAL_MDLL_DAC_CLK_SEL, 0x1);
        pmu_write(PMU_REG_WFRF_1F, val);

        pmu_read(PMU_REG_WFRF_71, &val);
        val &= ~REG_XTAL_MDLL_REFX2_EN;
        val = SET_BITFIELD(val, REG_XTAL_MDLL_VAR_BIT, 0x4);
        pmu_write(PMU_REG_WFRF_71, val);
    }

    // mdll clk reset
    pmu_read(PMU_REG_WFRF_16, &val);
    val |= REG_XTAL_DLL_READY_MUX_DR;
    val &= ~REG_XTAL_DLL_READY_MUX;
    pmu_write(PMU_REG_WFRF_16, val);
    hal_sys_timer_delay(US_TO_TICKS(1000));
    pmu_read(PMU_REG_WFRF_16, &val);
    val |= (REG_XTAL_DLL_READY_MUX | REG_XTAL_DLL_READY_MUX_DR);
    pmu_write(PMU_REG_WFRF_16, val);

    // bt adc use 96M mdll clk
    pmu_read(PMU_REG_WFRF_21, &val);
    val = SET_BITFIELD(val, REG_DIG_XTAL_MDLL_ADC_CLK_SEL, 0x1);
    val = SET_BITFIELD(val, REG_DIG_XTAL_MDLL_ADC_CLK_SEL_1M, 0x1);
    val = SET_BITFIELD(val, REG_DIG_XTAL_MDLL_ADC_CLK_SEL_2M, 0x1);
    val = SET_BITFIELD(val, REG_DIG_XTAL_MDLL_ADC_CLK_SEL_4M, 0x1);
    pmu_write(PMU_REG_WFRF_21, val);
}

// There are two IO_PMU paths, and which one to use depends on the package
// IO_PMU_0 controlled by ana_intf
// IO_PMU_1 controlled by dig_core
static void BOOT_TEXT_FLASH_LOC pmu_dcdc_clock_init(uint32_t iopmu_idx)
{
    uint16_t val;

    hal_cmu_dcdc_clock_init(iopmu_idx);

    if (iopmu_idx == 0) {
        pmu_read(PMU_REG_ANA_82, &val);
        val = SET_BITFIELD(val, REG_CODEC_CLKMUX_PU_CK_4IOPMU, 0x1);
        pmu_write(PMU_REG_ANA_82, val);

        pmu_read(PMU_REG_ANA_83, &val);
        val |= REG_IO_CODEC_BUFFER_CLK_26M_TX_EN_1;
        val = SET_BITFIELD(val, REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1, 0x2);
        pmu_write(PMU_REG_ANA_83, val);
    } else {
        pmu_read(PMU_REG_ANA_82, &val);
        val = SET_BITFIELD(val, REG_CODEC_CLKMUX_PU_CK_4IOPMU, 0x2);
        pmu_write(PMU_REG_ANA_82, val);
    }

    // ANA_INTF clkmux sel digcore(dcdc0) by default
    pmu_read(PMU_REG_ANA_81, &val);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CKSEL_4IOPMU, 0x4);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CKSEL_4ANA, 0x4);
    // Digcore clock gate
    val |= REG_CODEC_CLKMUX_PU_CLK_26M;
#ifdef PMU_LOW_POWER_CLOCK
    val |= REG_CODEC_CLKMUX_LOWF_IN;
#else
    val &= ~REG_CODEC_CLKMUX_LOWF_IN;
#endif
    pmu_write(PMU_REG_ANA_81, val);

    // Bypass ANA_INTF div
    pmu_read(PMU_REG_ANA_82, &val);
    val = SET_BITFIELD(val, REG_CODEC_CLKMUX_CLK_26M_DIV, 0x0);
    pmu_write(PMU_REG_ANA_82, val);
}

#ifndef NO_XTAL_DUTY_CYCLE_CAL
struct HXT_DUTY_CYCLE_CAL_RES_T {
    uint16_t duty_sel;
    uint16_t pos_cnt;
    uint16_t neg_cnt;
    uint16_t duty_cal_val;
};

static struct HXT_DUTY_CYCLE_CAL_RES_T BOOT_BSS_LOC hxt_cal_res_buf[2];

static void BOOT_TEXT_FLASH_LOC pmu_hxt_duty_cycle_calib(void)
{
    uint16_t val, diff, diff2;

    pmu_read(PMU_REG_WFRF_15, &val);
    val |= REG_XTAL_ACBUF_DUTY_COMPSATION_EN;
    pmu_write(PMU_REG_WFRF_15, val);

    pmu_read(PMU_REG_WFRF_36, &val);
    val |= REG_XTAL_POS_RESULT_EN;
    val &= ~REG_XTAL_POS_RESULT_POL;
    val = SET_BITFIELD(val, REG_XTAL_WAIT_TIME, 0x8);
    pmu_write(PMU_REG_WFRF_36, val);

    pmu_read(PMU_REG_WFRF_34, &val);
    val |= REG_XTAL_NEG_RESULT_EN;
    val &= ~REG_XTAL_NEG_RESULT_POL;
    val = SET_BITFIELD(val, REG_XTAL_MICRO_CNT_NUM, 0x14);
    val |= REG_XTAL_INCR_DIR_DUTY | REG_XTAL_INCR_DIR_MICRO | REG_XTAL_INCR_DIR_OFST;
    pmu_write(PMU_REG_WFRF_34, val);

    pmu_read(PMU_REG_WFRF_35, &val);
    val = SET_BITFIELD(val, REG_XTAL_OFST_CNT_NUM, 0x14);
    val = SET_BITFIELD(val, REG_XTAL_OFST_SEL, 0x0);
    val &= ~REG_XTAL_OFST_SEL_DR;
    pmu_write(PMU_REG_WFRF_35, val);

    pmu_read(PMU_REG_WFRF_96, &val);
    val |= REG_XTAL_CAPURE_SEL_DUTY;
    val = SET_BITFIELD(val, REG_XTAL_CAPURE_NUM, 0x0);
    pmu_write(PMU_REG_WFRF_96, val);

    pmu_read(PMU_REG_WFRF_32, &val);
    val = SET_BITFIELD(val, REG_XTAL_DUTY_CNT_NUM, 0x28);
    val &= ~(REG_XTAL_DUTY_MICRO_CAL_SEL | REG_XTAL_DUTY_MICRO_CAL_EN | REG_XTAL_DUTY_CAL_REPEAT);
    pmu_write(PMU_REG_WFRF_32, val);

    pmu_read(PMU_REG_WFRF_33, &val);
    val &= ~REG_XTAL_DUTY_SEL_DR;
    val = SET_BITFIELD(val, REG_XTAL_DUTY_SEL, 0x0);
    val &= ~REG_XTAL_DUTY_SEL_MICRO_DR;
    pmu_write(PMU_REG_WFRF_33, val);

    for (int i = 0; i < 2; i++) {
        pmu_read(PMU_REG_WFRF_34, &val);
        val &= ~REG_XTAL_OFST_CAL_EN;
        pmu_write(PMU_REG_WFRF_34, val);
        val |= REG_XTAL_OFST_CAL_EN;
        pmu_write(PMU_REG_WFRF_34, val);
        hal_sys_timer_delay_us(200);

        pmu_read(PMU_REG_WFRF_38, &val);
        hxt_cal_res_buf[i].duty_sel = GET_BITFIELD(val, REG_XTAL_CAL_DBG1) & 0x7F;

        pmu_read(PMU_REG_WFRF_97, &val);
        hxt_cal_res_buf[i].pos_cnt = GET_BITFIELD(val, REG_XTAL_CAL_DBG3) & 0x1FF;

        pmu_read(PMU_REG_WFRF_98, &val);
        hxt_cal_res_buf[i].neg_cnt = GET_BITFIELD(val, REG_XTAL_CAL_DBG4) & 0x1FF;

        if (i == 0) {
            hxt_cal_res_buf[i].duty_cal_val = hxt_cal_res_buf[i].duty_sel + (hxt_cal_res_buf[i].duty_sel & (1 << 0));

            pmu_read(PMU_REG_WFRF_33, &val);
            val = SET_BITFIELD(val, REG_XTAL_DUTY_SEL, (hxt_cal_res_buf[i].duty_cal_val));
            val |= REG_XTAL_DUTY_SEL_DR;
            pmu_write(PMU_REG_WFRF_33, val);
        }
    }

    diff = ABS(hxt_cal_res_buf[0].pos_cnt - hxt_cal_res_buf[0].neg_cnt);
    diff2 = ABS(hxt_cal_res_buf[1].pos_cnt - hxt_cal_res_buf[1].neg_cnt);

    if (hxt_cal_res_buf[0].duty_sel & (1 << 0)) {
        if (diff < diff2 ){
            hxt_cal_res_buf[1].duty_cal_val = hxt_cal_res_buf[0].duty_sel;
        } else {
            hxt_cal_res_buf[1].duty_cal_val = hxt_cal_res_buf[0].duty_sel + 1;
        }
    } else {
        if (diff < diff2 ){
            hxt_cal_res_buf[1].duty_cal_val = hxt_cal_res_buf[0].duty_sel + 1;
        } else {
            hxt_cal_res_buf[1].duty_cal_val = hxt_cal_res_buf[0].duty_sel;
        }
    }

    pmu_read(PMU_REG_WFRF_33, &val);
    val = SET_BITFIELD(val, REG_XTAL_DUTY_SEL, (hxt_cal_res_buf[1].duty_cal_val));
    val |= REG_XTAL_DUTY_SEL_DR;
    pmu_write(PMU_REG_WFRF_33, val);

    pmu_read(PMU_REG_WFRF_34, &val);
    val &= ~REG_XTAL_OFST_CAL_EN;
    pmu_write(PMU_REG_WFRF_34, val);
}
#endif

static void BOOT_TEXT_FLASH_LOC pmu_hxt_init(void)
{
    uint16_t val;

    pmu_read(PMU_REG_WFRF_09, &val);
    val &= ~(REG_BT_XTAL_PRECHARGE_DIORC | REG_BT_XTAL_PRECHARGE_DIORC_DR);
    pmu_write(PMU_REG_WFRF_09, val);

    pmu_read(PMU_REG_WFRF_1B, &val);
    val &= ~(REG_XTAL_LDO_BYP_DIODE_RC_F | REG_XTAL_LDO_BYP_DIODE_RC_NBIAS | REG_XTAL_LDO_BYP_DIODE_RC_PBIAS);
    pmu_write(PMU_REG_WFRF_1B, val);

    pmu_read(PMU_REG_WFRF_1C, &val);
    val &= ~(REG_XTAL_MAIN_BYP_CORE_RC_PB);
    pmu_write(PMU_REG_WFRF_1C, val);

    pmu_read(PMU_REG_WFRF_15, &val);
    val |= REG_XTAL_ACBUF_SCHMITT_EN;
    pmu_write(PMU_REG_WFRF_15, val);

    // Improve crystal phase noise configuration
    pmu_read(PMU_REG_WFRF_1C, &val);
    val = SET_BITFIELD(val, REG_XTAL_LDO_VTUNE_OTHER, 0x5);
    val = SET_BITFIELD(val, REG_XTAL_LDO_VTUNE_CH22, 0x5);
    val = SET_BITFIELD(val, REG_XTAL_LDO_VTUNE_CH46, 0x5);
    val = SET_BITFIELD(val, REG_XTAL_LDO_VTUNE_CH70, 0x5);
    pmu_write(PMU_REG_WFRF_1C, val);

    pmu_read(PMU_REG_WFRF_1E, &val);
    val = SET_BITFIELD(val, REG_XTAL_MAIN_ICORE_SEL, 0xE);
    pmu_write(PMU_REG_WFRF_1E, val);

    pmu_read(PMU_REG_WFRF_15, &val);
    val = SET_BITFIELD(val, REG_XTAL_ACBUF_MAIN_SEL, 0x3);
    pmu_write(PMU_REG_WFRF_15, val);
}

void BOOT_TEXT_FLASH_LOC pmu_rf_ana_init(void)
{
#if (defined(PMU_FULL_INIT) || (!defined(FPGA) && !defined(PROGRAMMER))) && !defined(PMU_ALREADY_INIT)
    uint16_t val, xtal_div;

    // Save current xtal div
    pmu_read(PMU_REG_WFRF_15, &val);
    xtal_div = val & REG_XTAL_ACBUF_MAIN_DIV2_EN;

    // Reset WFRF
    pmu_write(PMU_REG_WFRF_00, 0xCAFE);
    pmu_write(PMU_REG_WFRF_00, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(1000));

    // Restore xtal div
    pmu_read(PMU_REG_WFRF_15, &val);
    val = (val & ~(REG_XTAL_ACBUF_MAIN_DIV2_EN)) | xtal_div;
    pmu_write(PMU_REG_WFRF_15, val);

    // Reset RF
    pmu_write(PMU_REG_RF_00, 0xCAFE);
    pmu_write(PMU_REG_RF_00, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));

    // Reset ANA
    pmu_write(PMU_REG_ANA_00, 0xCAFE);
    pmu_write(PMU_REG_ANA_00, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));
#endif

    pmu_hxt_init();

#ifndef NO_XTAL_DUTY_CYCLE_CAL
    // The VANA(VXTAL) voltage has already been set in pmu_boot_init.
#ifndef APSRAM_ENABLE
    // Set VANA(VXTAL) voltage before xtal duty cycle calib
    if (0) {
#ifdef COMPAT_1813
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        pmu_1813p_vana_init_volt(vana_mv);
#endif
#ifdef COMPAT_1806P
    } else if (pmu_type == PMU_CHIP_TYPE_1806P) {
        // Will set VEXT2 0.9V for VXTAL after pmu full init
        if (vana_mv > 900) {
            pmu_1806p_vana_init_volt(900);
        } else {
            pmu_1806p_vana_init_volt(vana_mv);
        }
#endif
    }
#endif
    pmu_hxt_duty_cycle_calib();
#endif

    pmu_rf_bbpll_init();

    pmu_mdll_init(MDLL_MHZ * 1000000);

    pmu_syspll_init();

    if (pmu_type == PMU_CHIP_TYPE_1813) {
        pmu_dcdc_clock_init(1);
    } else {
        pmu_dcdc_clock_init(0);
    }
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
        case 770:
            return PMU_ITN_DIG_L_0_77V;
        case 750:
            return PMU_ITN_DIG_L_0_75V;
        case 725:
            return PMU_ITN_DIG_L_0_725V;
        case 700:
            return PMU_ITN_DIG_L_0_7V;
        case 680:
            return PMU_ITN_DIG_L_0_68V;
        case 675:
            return PMU_ITN_DIG_L_0_675V;
        case 650:
            return PMU_ITN_DIG_L_0_65V;
        case 625:
            return PMU_ITN_DIG_L_0_625V;
        case 600:
            return PMU_ITN_DIG_L_0_6V;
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
    analog_aud_codec_close();
#ifdef RC_CLK_ENABLE
    hal_cmu_select_osc_clock(HAL_CMU_CLK_SEL_OSC_USER_SYS);
#endif
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_26M);
    pmu_vcore_req |= PMU_VCORE_PMU_RESET;
    direct_set_vcore = false;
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
    } else if (pmu_vcore_req & (PMU_VCORE_SYS_FREQ_HIGH | PMU_VCORE_AXI_FREQ_HIGH | PMU_VCORE_RS_FREQ_HIGH |
        PMU_VCORE_RS_ADC_FREQ_HIGH | PMU_VCORE_IIR_FREQ_HIGH | PMU_VCORE_IIR_EQ_FREQ_HIGH | PMU_VCORE_WIFI_FREQ_HIGH)) {
        // freq_mhz = 350M or 400M (AUD_PLL_DOUBLE)
        ldo_volt = 950;
        dcdc_volt = 950;
        logic_volt = 900;
    } else if (pmu_vcore_req & (PMU_VCORE_AXI_FREQ_MEDIUM | PMU_VCORE_SYS_FREQ_MEDIUM | PMU_VCORE_FLASH_FREQ_HIGH |
        PMU_VCORE_FLASH_WRITE_ENABLED | PMU_VCORE_PSRAM_FREQ_HIGH | PMU_VCORE_PSRAM1_FREQ_HIGH |
        PMU_VCORE_IIR_FREQ_MEDIUM | PMU_VCORE_IIR_EQ_FREQ_MEDIUM | PMU_VCORE_USB_HS_ENABLED |
        PMU_VCORE_TEMPERATURE_LOW | PMU_VCORE_EFUSE_CTRL)) {
#ifdef SPLIT_CORE_M_CORE_L
        ldo_volt = 820;
        dcdc_volt = 820;
        logic_volt = 770;
#else
        ldo_volt = 770;
        dcdc_volt = 770;
        logic_volt = 770;
        dcdc_volt += vmin_map * 30;
#endif
    } else if (pmu_vcore_req & PMU_VCORE_WIFI_FREQ_MEDIUM) {
#ifdef SPLIT_CORE_M_CORE_L
        ldo_volt = 750;
        dcdc_volt = 750;
        logic_volt = 700;
#else
        ldo_volt = 700;
        dcdc_volt = 700;
        logic_volt = 700;
        dcdc_volt += vmin_map * 30;
#endif
    } else if (pmu_vcore_req & (PMU_VCORE_AXI_FREQ_MEDIUM_LOW | PMU_VCORE_SYS_FREQ_MEDIUM_LOW)) {
#ifdef SPLIT_CORE_M_CORE_L
        ldo_volt = 730;
        dcdc_volt = 730;
        logic_volt = 680;
#else
        ldo_volt = 680;
        dcdc_volt = 680;
        logic_volt = 680;
        dcdc_volt += vmin_map * 30;
#endif
    } else {
        // Common cases
#ifdef SPLIT_CORE_M_CORE_L
        ldo_volt = 700;
        dcdc_volt = 700;
        logic_volt = 650;
#else
        ldo_volt = 650;
        dcdc_volt = 650;
        logic_volt = 650;
        dcdc_volt += vmin_map * 30;
#endif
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
    if (mode == PMU_POWER_MODE_DIG_DCDC && !dcdc_ramp_en && direct_set_vcore) {
        pmu_dcdc_dig_set_volt(dcdc_volt, dig_lp_dcdc);
        hal_sys_timer_delay_us(PMU_DIRECT_SET_VCORE_STABLE_TIME_US);
        goto _exit;
    }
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

_exit:
    int_unlock(lock);

    if (pmu_dig_set_volt_callback) {
        uint16_t vcore_m, vcore_l;

        pmu_dig_get_target_volt(NULL, &vcore_m, &vcore_l);
        pmu_dig_set_volt_callback(vcore_m, vcore_l);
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
    uint16_t val;

    if (drv_ops) {
        struct BUCK_CAL_CFG_T cfg = {0, };

        if (pmu_type == PMU_CHIP_TYPE_1806P) {
            pmu_get_efuse(PMU_EFUSE_PAGE_14, &val);
            cfg.vcore_threshold = GET_BITFIELD(val, PMU_EFUSE_VCORE_THRESHOLD);
            cfg.vana_threshold = GET_BITFIELD(val, PMU_EFUSE_VANA_THRESHOLD);

            pmu_get_efuse(PMU_EFUSE_PAGE_GPADC_MV, &val);
            cfg.vhppa_threshold = GET_BITFIELD(val, PMU_EFUSE_BUCK_VHPPA_OFFSET_VCOMP);
            cfg.vext_threshold = GET_BITFIELD(val, PMU_EFUSE_BUCK_VEXT_OFFSET_VCOMP);

            if (pmu_metal_id > HAL_CHIP_METAL_ID_1) {
                pmu_get_efuse(PMU_EFUSE_PAGE_A, &val);
                cfg.vcore_is_gain = GET_BITFIELD(val, PMU_EFUSE_1806P_VCORE_IS_GAIN);
                cfg.vana_is_gain = GET_BITFIELD(val, PMU_EFUSE_1806P_VANA_IS_GAIN);
            }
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
}

static void BOOT_TEXT_FLASH_LOC pmu_config_load_sw(void)
{
    uint16_t val;

#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        if (vana_mv > 900) {
            int8_t vext2_comp;
            pmu_get_efuse(PMU_EFUSE_PAGE_17, &val);
            vext2_comp = GET_BITFIELD(val, PMU_EFUSE_LDO_VEXT2_LP_COMP);
            if (val & PMU_EFUSE_LDO_VEXT2_LP_COMP_SIGN) {
                vext2_comp = -vext2_comp;
            }

            pmu_1806p_vext2_ramp_volt(900, 900, vext2_comp);
            pmu_1806p_vext2_bypass_enable(false);
        } else {
            pmu_1806p_vext2_bypass_enable(true);
        }
#ifdef MTEST_ENABLE
        pmu_1806p_vdig_codec_ramp_volt(910, 0);
#else
        pmu_1806p_vdig_codec_ramp_volt(930, 0);
#endif
        // Level shift gpio
        pmu_1806p_gpio_set_io_bank_pull_select(1, HAL_IOMUX_PIN_NOPULL);
        pmu_1806p_gpio_set_io_bank_pull_select(2, HAL_IOMUX_PIN_NOPULL);
    }
#endif

    if (drv_ops) {
        drv_ops->config_load_sw();
    }

    // pmic_uart_rx output hi to dig uart rx
    // Set dig uart rx pullup
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        hal_iomux_set_single_wire_default_config(1);
    } else {
        hal_iomux_set_single_wire_default_config(0);
    }

    pmu_read(PMU_REG_RF1_F7, &val);
    val &= ~REG_BT_DPD_5G_EN;
    pmu_write(PMU_REG_RF1_F7, val);

    pmu_read(PMU_REG_RF1_F8, &val);
    val &= ~(REG_BT_DPD_PU | REG_BT_DPD_PU_LDO | REG_BT_DPD_PU_MUX_LDO);
    pmu_write(PMU_REG_RF1_F8, val);

    pmu_read(PMU_REG_WFRF_357, &val);
    val &= ~REG_WIFI_DPD_5G_EN;
    pmu_write(PMU_REG_WFRF_357, val);

    pmu_read(PMU_REG_WFRF_358, &val);
    val &= ~(REG_WIFI_DPD_PU | REG_WIFI_DPD_PU_LDO | REG_WIFI_DPD_PU_MUX_LDO);
    pmu_write(PMU_REG_WFRF_358, val);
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
#ifndef SPLIT_CORE_M_CORE_L
    uint16_t val;

    pmu_get_efuse(PMU_EFUSE_PAGE_15, &val);
    vmin_map = GET_BITFIELD(val, PMU_EFUSE_VMIN_MAP);
    vmin_map = vmin_map > 3 ? 3 : vmin_map;
    vmin_lp_map = !!(val & PMU_EFUSE_VMIN_LP);
#endif

    if (drv_ops) {
        ana_act_dcdc = drv_ops->dcdc_ana_mv_to_val(vana_mv);
        ana_lp_dcdc = ana_act_dcdc;
    }
    if (drv_boot_ops) {
        if (vmin_lp_map) {
            dig_lp_ldo = drv_boot_ops->ldo_dig_mv_to_val(700);
            dig_lp_dcdc = drv_boot_ops->dcdc_dig_mv_to_val(700);
            dig_lp_ldo_normal_temperature = dig_lp_ldo;
            dig_lp_dcdc_normal_temperature = dig_lp_dcdc;
            dig_lp_ldo_low_temperature = drv_boot_ops->ldo_dig_mv_to_val(750);
            dig_lp_dcdc_low_temperature = drv_boot_ops->dcdc_dig_mv_to_val(750);
        } else {
            dig_lp_ldo = drv_boot_ops->ldo_dig_mv_to_val(650);
            dig_lp_dcdc = drv_boot_ops->dcdc_dig_mv_to_val(650);
            dig_lp_ldo_normal_temperature = dig_lp_ldo;
            dig_lp_dcdc_normal_temperature = dig_lp_dcdc;
            dig_lp_ldo_low_temperature = drv_boot_ops->ldo_dig_mv_to_val(700);
            dig_lp_dcdc_low_temperature = drv_boot_ops->dcdc_dig_mv_to_val(700);
        }
    }
#ifdef SPLIT_CORE_M_CORE_L
    dig_lp_logic = pmu_vcore_l_mv_to_val(600);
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
    uint16_t POSSIBLY_UNUSED val;

    pmu_ana_dig_volt_init();

#ifdef PMU_DCDC_CALIB
    pmu_get_dcdc_calib_value();
#endif

#ifdef PMU_LDO_CALIB
    pmu_get_ldo_dig_calib_value();
#endif

#ifdef PMU_VMIN_SEARCH
    pmu_vmin_search_enable();
#endif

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
    }
#endif

#ifdef COMPAT_1806P
    if (pmu_type == PMU_CHIP_TYPE_1806P) {
        TRACE(0, "%s: vext_mv:%d", __func__, vext_mv);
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

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    TRACE(0, "%s: xtal_32k_already_init:%d", __func__, xtal_32k_already_init);
#endif

#ifndef NO_XTAL_DUTY_CYCLE_CAL
    for (int i = 0; i < ARRAY_SIZE(hxt_cal_res_buf); i++) {
        TRACE(0, "%s: i=%d duty_sel=%d pos/neg_cnt=%d/%d duty_cal_val=%d", __func__, i,
            hxt_cal_res_buf[i].duty_sel, hxt_cal_res_buf[i].pos_cnt, hxt_cal_res_buf[i].neg_cnt, hxt_cal_res_buf[i].duty_cal_val);
    }
#endif
    TRACE(0, "%s: vmin_map:%d vmin_lp_map:%d", __func__, vmin_map, vmin_lp_map);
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

    ASSERT(drv_ops != NULL, "%s: drv_ops is NULL! pmu_type=%d", __func__, pmu_type);

    ASSERT(vcodec_mv == 1600 || vcodec_mv == 1650 || vcodec_mv == 1700 || vcodec_mv == 1750 || vcodec_mv == 1800 ||
        vcodec_mv == 1900 || vcodec_mv == 1950,
        "Invalid vcodec cfg: vcodec_mv=%u", vcodec_mv);
    ASSERT(vana_mv == 900 || vana_mv == 950 || vana_mv == 970 || vana_mv == 1000 || vana_mv == 1050 || vana_mv == 1100 || vana_mv == 1150 ||
        vana_mv == 1200 || vana_mv == 1250 || vana_mv == 1300,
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
        hal_iomux_set_analogif_ext2_spi();
        // cs0: cdc
        cap_cs = 0;
        hal_analogif_ext2_open(1, 0, 1);
#endif
    }

#ifdef ARM_CMNS
#ifdef PMU_NTC_MONITOR
    pmu_ntc_monitor_init();
    pmu_temperature_config(ntc_ctx.temperature);
#endif

    return 0;
#endif

    pmu_config_irq();

    pmu_config_dcdc();

    pmu_config_ldo();

    pmu_config_power_protect();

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

    // VUSB_SW1 always on for package issue
    if (pmu_type == PMU_CHIP_TYPE_1813) {
        drv_ops->vusb_switch_enable(1, true);
    }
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
#ifdef VPMUIO_USE_VIO
    vio_user_map |= PMU_VIO_USER_VPMUIO;
#endif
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
    pmu_vcore_req &= ~(PMU_VCORE_IIR_FREQ_HIGH | PMU_VCORE_IIR_FREQ_MEDIUM);
    if (freq >= 72000000) {
        pmu_vcore_req |= PMU_VCORE_IIR_FREQ_HIGH;
    } else if (freq > 48000000) {
        pmu_vcore_req |= PMU_VCORE_IIR_FREQ_MEDIUM;
    }
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
}

void pmu_iir_eq_freq_config(uint32_t freq)
{
    uint32_t lock;

    lock = int_lock();
    pmu_vcore_req &= ~(PMU_VCORE_IIR_EQ_FREQ_HIGH | PMU_VCORE_IIR_EQ_FREQ_MEDIUM);
    if (freq >= 72000000) {
        pmu_vcore_req |= PMU_VCORE_IIR_EQ_FREQ_HIGH;
    } else if (freq > 48000000) {
        pmu_vcore_req |= PMU_VCORE_IIR_EQ_FREQ_MEDIUM;
    }
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
}

void pmu_rs_freq_config(uint32_t freq)
{
    uint32_t lock;

    lock = int_lock();
    if (freq >= 72000000) {
        pmu_vcore_req |= PMU_VCORE_RS_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_RS_FREQ_HIGH;
    }
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
}

void pmu_rs_adc_freq_config(uint32_t freq)
{
    uint32_t lock;

    lock = int_lock();
    if (freq >= 72000000) {
        pmu_vcore_req |= PMU_VCORE_RS_ADC_FREQ_HIGH;
    } else {
        pmu_vcore_req &= ~PMU_VCORE_RS_ADC_FREQ_HIGH;
    }
    int_unlock(lock);

    pmu_dig_set_volt(PMU_POWER_MODE_NONE);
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
        dig_lp_dcdc = dig_lp_dcdc_normal_temperature;
        dig_lp_ldo = dig_lp_ldo_normal_temperature;
    } else if (temperature < 5) {
        pmu_vcore_req |= PMU_VCORE_TEMPERATURE_LOW;
        dig_lp_dcdc = dig_lp_dcdc_low_temperature;
        dig_lp_ldo = dig_lp_ldo_low_temperature;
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
#endif
}

void pmu_wifi_freq_config(uint32_t freq)
{
#if !defined(SIMU) && (defined(PMU_INIT) || (!defined(FPGA) && !defined(PROGRAMMER)))
    uint32_t lock;
    enum PMU_VCORE_REQ_T old_req;
    bool update = false;

    lock = int_lock();
    old_req = pmu_vcore_req;
    pmu_vcore_req &= ~(PMU_VCORE_WIFI_FREQ_HIGH | PMU_VCORE_WIFI_FREQ_MEDIUM);
    if (freq > 80000000) {
        pmu_vcore_req |= PMU_VCORE_WIFI_FREQ_HIGH;
    } else if (freq > 0) {
        pmu_vcore_req |= PMU_VCORE_WIFI_FREQ_MEDIUM;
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

#ifdef NTC_MONITOR_USE_OSTIMER
    if (ntc_monitor_ostimer_id == NULL) {
        ntc_monitor_ostimer_id = osTimerCreate(osTimer(ntc_monitor_ostimer), osTimerPeriodic, NULL);
        if (ntc_monitor_ostimer_id == NULL) {
            return -3;
        }
    }
#else
    if (ntc_monitor_timer == NULL) {
        ntc_monitor_timer = hwtimer_alloc(pmu_ntc_monitor_hwtimer_handler, 0);
        if (ntc_monitor_timer == NULL) {
            return -3;
        }
    }
#endif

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
    rc_2m_clock_enable(RC_2M_CLOCK_USER_PMU_FAST_WAKEUP);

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
            pmu_1810p_vext2##v##_enable(enable); \
        } \
        vext2##v##_user_map |= user; \
    } else { \
        vext2##v##_user_map &= ~user; \
        if (vext2##v##_user_map == 0) { \
            pmu_1810p_vext2##v##_enable(enable); \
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
}

void pmu_pogo_ac_present_init(void)
{
}

void pmu_pogo_standby_set_irq_handler(PMU_POGO_STANDBY_IRQ_HANDLER_T handler)
{
}

void pmu_pogo_standby_init(void)
{
}

void pmu_pogo_over_charger_set_irq_handler(PMU_POGO_OVER_CHARGER_IRQ_HANDLER_T handler)
{
}

void pmu_pogo_over_charger_init(void)
{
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

void pmu_wifi_init(void)
{
}

void pmu_wifi_deinit(void)
{
}

/***************************************************************************
* Connect map
*
* {HAL_GPIO_PIN_P4_0, HAL_GPIO_PIN_PMU_P2_2, HAL_GPIO_PIN_PMU_P0_2}, // spi1
* {HAL_GPIO_PIN_P4_1, HAL_GPIO_PIN_PMU_P2_3, HAL_GPIO_PIN_PMU_P0_3},
* {HAL_GPIO_PIN_P4_2, HAL_GPIO_PIN_PMU_P2_0, HAL_GPIO_PIN_PMU_P0_0},
* {HAL_GPIO_PIN_P4_3, HAL_GPIO_PIN_PMU_P2_1, HAL_GPIO_PIN_PMU_P0_1},
* {HAL_GPIO_PIN_P4_4, HAL_GPIO_PIN_PMU_P2_5, HAL_GPIO_PIN_PMU_P0_5}, // (i2c_sw5) i2c1
* {HAL_GPIO_PIN_P4_5, HAL_GPIO_PIN_PMU_P2_6, HAL_GPIO_PIN_PMU_P0_6}, // (i2c_sw6) i2c1
* {HAL_GPIO_PIN_P5_2, HAL_GPIO_PIN_PMU_P2_7, HAL_GPIO_PIN_PMU_P0_7}, // (i2c_sw7) i2c3
* {HAL_GPIO_PIN_P5_3, HAL_GPIO_PIN_PMU_P2_4, HAL_GPIO_PIN_PMU_P0_4}, // (i2c_sw4) i2c3
* {HAL_GPIO_PIN_P6_0, HAL_GPIO_PIN_PMU_P1_2, HAL_GPIO_PIN_PMU_P3_2}, // i2s1
* {HAL_GPIO_PIN_P6_1, HAL_GPIO_PIN_PMU_P1_3, HAL_GPIO_PIN_PMU_P3_3},
* {HAL_GPIO_PIN_P6_2, HAL_GPIO_PIN_PMU_P1_7, HAL_GPIO_PIN_PMU_P3_7},
* {HAL_GPIO_PIN_P6_3, HAL_GPIO_PIN_PMU_P1_6, HAL_GPIO_PIN_PMU_P3_6},
* {HAL_GPIO_PIN_P7_0, HAL_GPIO_PIN_PMU_P1_4, HAL_GPIO_PIN_PMU_P3_4},
* {HAL_GPIO_PIN_P7_1, HAL_GPIO_PIN_PMU_P1_5, HAL_GPIO_PIN_PMU_P3_5},
* {HAL_GPIO_PIN_P7_2, HAL_GPIO_PIN_PMU_P1_0, HAL_GPIO_PIN_PMU_P3_0}, // uart3
* {HAL_GPIO_PIN_P7_3, HAL_GPIO_PIN_PMU_P1_1, HAL_GPIO_PIN_PMU_P3_1},
*
****************************************************************************/

int pmu_gpio_lvshift_enable(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir)
{
#ifdef COMPAT_1806P
    enum HAL_GPIO_PIN_T pin_lvshift;
    uint32_t lock;
    bool i2c_pin = false;

    if (pmu_type != PMU_CHIP_TYPE_1806P) {
        return -1;
    }

    if (pin >= HAL_GPIO_PIN_PMU_P1_0 && pin <= HAL_GPIO_PIN_PMU_P2_7) {
        return -2;
    }

    lock = int_lock();

    if (pin >= HAL_GPIO_PIN_PMU_P0_4 && pin <= HAL_GPIO_PIN_PMU_P0_7) {
        i2c_pin = true;
    }

    if (pin >= HAL_GPIO_PIN_PMU_P3_0) {
        pin_lvshift = (pin - HAL_GPIO_PIN_PMU_P2_0) + HAL_GPIO_PIN_PMU_P0_0;
    } else {
        pin_lvshift = (pin - HAL_GPIO_PIN_PMU_P0_0) + HAL_GPIO_PIN_PMU_P2_0;
    }

    pmu_1806p_gpio_set_io_pull_select((enum HAL_IOMUX_PIN_T)pin_lvshift, HAL_IOMUX_PIN_NOPULL);
    pmu_1806p_gpio_set_io_pull_select((enum HAL_IOMUX_PIN_T)pin, HAL_IOMUX_PIN_NOPULL);

    if (i2c_pin) {
        pmu_1806p_gpio_pin_set_dir(pin_lvshift, HAL_GPIO_DIR_IN, 0);
        pmu_1806p_gpio_pin_set_dir(pin, HAL_GPIO_DIR_IN, 0);
        pmu_1806p_gpio_set_i2c_sw(pin, true);
    } else {
        pmu_1806p_gpio_pin_set_dir(pin_lvshift, !dir, 0);
        pmu_1806p_gpio_pin_set_dir(pin, dir, 0);
        pmu_1806p_gpio_set_connect_function(pin, true);
    }

    int_unlock(lock);
#endif
    return 0;
}

int pmu_gpio_lvshift_disable(enum HAL_GPIO_PIN_T pin)
{
#ifdef COMPAT_1806P
    enum HAL_GPIO_PIN_T pin_lvshift;
    uint32_t lock;
    bool i2c_pin = false;

    if (pmu_type != PMU_CHIP_TYPE_1806P) {
        return -1;
    }

    if (pin >= HAL_GPIO_PIN_PMU_P1_0 && pin <= HAL_GPIO_PIN_PMU_P2_7) {
        return -2;
    }

    lock = int_lock();

    if (pin >= HAL_GPIO_PIN_PMU_P0_4 && pin <= HAL_GPIO_PIN_PMU_P0_7) {
        i2c_pin = true;
    }

    if (pin >= HAL_GPIO_PIN_PMU_P3_0) {
        pin_lvshift = (pin - HAL_GPIO_PIN_PMU_P2_0) + HAL_GPIO_PIN_PMU_P0_0;
    } else {
        pin_lvshift = (pin - HAL_GPIO_PIN_PMU_P0_0) + HAL_GPIO_PIN_PMU_P2_0;
    }

    // Disable connect function or i2c_sw
    if (i2c_pin) {
        pmu_1806p_gpio_set_i2c_sw(pin, false);
    } else {
        pmu_1806p_gpio_set_connect_function(pin, false);
    }

    pmu_1806p_gpio_set_io_pull_select((enum HAL_IOMUX_PIN_T)pin_lvshift, HAL_IOMUX_PIN_NOPULL);
    if (i2c_pin) {
        // Both the PINs of the 1607 and 1806P require external pull-up for I2C
        pmu_1806p_gpio_set_io_pull_select((enum HAL_IOMUX_PIN_T)pin, HAL_IOMUX_PIN_NOPULL);
    } else {
        // Resume pull down
        pmu_1806p_gpio_set_io_pull_select((enum HAL_IOMUX_PIN_T)pin, HAL_IOMUX_PIN_PULLDOWN_ENABLE);
    }

    pmu_1806p_gpio_pin_set_dir(pin_lvshift, HAL_GPIO_DIR_IN, 0);
    pmu_1806p_gpio_pin_set_dir(pin, HAL_GPIO_DIR_IN, 0);

    int_unlock(lock);
#endif
    return 0;
}

#ifdef PMU_WIFI_BUILD
static bool wifi_rf_inited = false;
#endif

void pmu_wifi_rf_power_config(void)
{
#ifdef PMU_WIFI_BUILD
    if (wifi_rf_inited) {
        return;
    }

    pmu_ldo_vusb_enable(PMU_VUSB_USER_WIFI);
    pmu_ldo_vusb_sw1_enable(PMU_VUSB_SW1_USER_WIFI_RF_PA_BIAS);

#if (1 == WIFI_RF_SW_IO_SELECT)   //BES_2730YP_EVB_V1.0
    pmu_ldo_vsensor_enable(PMU_VSENSOR_USER_WIFI_RF);
#elif (2 == WIFI_RF_SW_IO_SELECT) //BES_2730W_EVB_5G_V1.0
    pmu_ldo_vusb_sw2_enable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (3 == WIFI_RF_SW_IO_SELECT) //VIVO TWS EVB
    pmu_ldo_vsensor_enable(PMU_VSENSOR_USER_WIFI_RF);
#elif (4 == WIFI_RF_SW_IO_SELECT) //BES_2730YP_EVB_V1.1
    hal_iomux_set_pu_osc_func(HAL_IOMUX_PIN_P0_5, true);
#elif ((5 == WIFI_RF_SW_IO_SELECT) || (6 == WIFI_RF_SW_IO_SELECT) || (7 == WIFI_RF_SW_IO_SELECT)) //BES_2730W_EVB_5G_V1.0
    pmu_ldo_vusb_sw2_enable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (8 == WIFI_RF_SW_IO_SELECT) //BES_2720WA_EVB_V1.0
    pmu_ldo_vusb_sw2_enable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (9 == WIFI_RF_SW_IO_SELECT) //GOOGLE_EVB_V1.0
    pmu_ldo_vusb_sw2_enable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (10 == WIFI_RF_SW_IO_SELECT)  //For xingweidianzi evb
    /*Pull GPIO01 low to disable power supply*/
#elif (11 == WIFI_RF_SW_IO_SELECT)
    pmu_ldo_vusb_sw2_enable(PMU_VUSB_SW2_USER_WIFI_FEM);
#else
#error "Unsupported WIFI_RF_SW_IO_SELECT"
#endif

    wifi_rf_inited = true;
#endif
}

void pmu_wifi_rf_power_deconfig(void)
{
#ifdef PMU_WIFI_BUILD
    if (!wifi_rf_inited) {
        return;
    }

    pmu_ldo_vusb_disable(PMU_VUSB_USER_WIFI);
    pmu_ldo_vusb_sw1_disable(PMU_VUSB_SW1_USER_WIFI_RF_PA_BIAS);

#if (1 == WIFI_RF_SW_IO_SELECT)   //BES_2730YP_EVB_V1.0
    pmu_ldo_vsensor_disable(PMU_VSENSOR_USER_WIFI_RF);
#elif (2 == WIFI_RF_SW_IO_SELECT) //BES_2730W_EVB_5G_V1.0
    pmu_ldo_vusb_sw2_disable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (3 == WIFI_RF_SW_IO_SELECT) //VIVO TWS EVB
    pmu_ldo_vsensor_disable(PMU_VSENSOR_USER_WIFI_RF);
#elif (4 == WIFI_RF_SW_IO_SELECT) //BES_2730YP_EVB_V1.1
    hal_iomux_set_pu_osc_func(HAL_IOMUX_PIN_P0_5, false);
#elif ((5 == WIFI_RF_SW_IO_SELECT) || (6 == WIFI_RF_SW_IO_SELECT) || (7 == WIFI_RF_SW_IO_SELECT)) //BES_2730W_EVB_5G_V1.0
    pmu_ldo_vusb_sw2_disable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (8 == WIFI_RF_SW_IO_SELECT) //BES_2720WA_EVB_V1.0
    pmu_ldo_vusb_sw2_disable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (9 == WIFI_RF_SW_IO_SELECT) //GOOGLE_EVB_V1.0
    pmu_ldo_vusb_sw2_disable(PMU_VUSB_SW2_USER_WIFI_FEM);
#elif (10 == WIFI_RF_SW_IO_SELECT) //For xingweidianzi evb
    /*Pull GPIO01 high to enable power supply*/
#elif (11 == WIFI_RF_SW_IO_SELECT)
    pmu_ldo_vusb_sw2_disable(PMU_VUSB_SW2_USER_WIFI_FEM);
#else
#error "Unsupported WIFI_RF_SW_IO_SELECT"
#endif

    wifi_rf_inited = false;
#endif
}

void pmu_direct_set_vcore_mode_enable(int enable)
{
    if (enable) {
        direct_set_vcore = true;
    } else {
        direct_set_vcore = false;
    }
}
