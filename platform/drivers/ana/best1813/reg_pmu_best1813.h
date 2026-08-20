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
#ifndef __REG_PMU_BEST1813_H__
#define __REG_PMU_BEST1813_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "pmu.h"
#include "plat_types.h"

enum PMU_REG_T {
    PMU_REG_METAL_ID            = EXTPMU_REG(0x00),
    PMU1803_REG_POWER_KEY_CFG   = EXTPMU_REG(0x02),
    PMU_REG_BIAS_CFG            = EXTPMU_REG(0x03),
    PMU_REG_CHARGER_CFG         = EXTPMU_REG(0x05),
    PMU_REG_ANA_CFG             = EXTPMU_REG(0x07),
    PMU_REG_DIG_CFG             = EXTPMU_REG(0x08),
    PMU_REG_IO_CFG              = EXTPMU_REG(0x09),
    PMU_REG_MEM_CFG             = EXTPMU_REG(0x0A),
    PMU_REG_GP_CFG              = EXTPMU_REG(0x0B),
    PMU_REG_USB_CFG             = EXTPMU_REG(0x0C),
    PMU_REG_BAT2DIG_CFG         = EXTPMU_REG(0x0D),
    PMU_REG_HPPA_LDO_EN         = EXTPMU_REG(0x0E),
    PMU_REG_DCDC_DIG_EN         = EXTPMU_REG(0x15),
    PMU_REG_BUCK_VREF_SEL_RC    = EXTPMU_REG(0x16),
    PMU_REG_THERM               = EXTPMU_REG(0x1E),
    PMU_REG_SAR_STABLE_SEL      = EXTPMU_REG(0x1F),
    PMU_REG_GPADC_EN_DR         = EXTPMU_REG(0x20),
    PMU_REG_PWR_SEL             = EXTPMU_REG(0x21),
    PMU_REG_SAR_VREF            = EXTPMU_REG(0x25),
    PMU_REG_INT_MASK            = EXTPMU_REG(0x26),
    PMU_REG_INT_EN              = EXTPMU_REG(0x27),
    PMU_REG_SENSOR_MSK          = EXTPMU_REG(0x2C),
    PMU_REG_INT_STATUS_2D       = EXTPMU_REG(0x2D),
    PMU_REG_RTC_DIV_1HZ         = EXTPMU_REG(0x37),
    PMU_REG_MIC_BIAS_E          = EXTPMU_REG(0x38),
    PMU_REG_MIC_LDO_EN          = EXTPMU_REG(0x39),
    PMU_REG_LED_CFG             = EXTPMU_REG(0x3A),
    PMU_REG_MIC_BIAS_A          = EXTPMU_REG(0x3B),
    PMU_REG_MIC_BIAS_B          = EXTPMU_REG(0x3C),
    PMU_REG_BUCK2ANA_CFG        = EXTPMU_REG(0x43),
    PMU_REG_SLEEP_CFG           = EXTPMU_REG(0x44),
    PMU_REG_DCDC_DIG_VOLT       = EXTPMU_REG(0x46),
    PMU_REG_DCDC_ANA_VOLT       = EXTPMU_REG(0x47),
    PMU_REG_DCDC_HPPA_VOLT      = EXTPMU_REG(0x48),
    PMU_REG_DCDC_ANA_EN         = EXTPMU_REG(0x4A),
    PMU_REG_DCDC_HPPA_EN        = EXTPMU_REG(0x4B),
    PMU_REG_PU_VSYS_DIV         = EXTPMU_REG(0x4C),
    PMU_REG_HW_DET_CFG          = EXTPMU_REG(0x4D),
    PMU_REG_POWER_OFF           = EXTPMU_REG(0x4F),
    PMU_REG_INT_STATUS          = EXTPMU_REG(0x52),
    PMU_REG_INT_MSKED_STATUS    = EXTPMU_REG(0x53),
    PMU_REG_CHARGER_STATUS      = EXTPMU_REG(0x5E),
    PMU_REG_VUSB_SW_CFG         = EXTPMU_REG(0x6B),
    PMU_REG_PWM_CLK_CFG         = EXTPMU_REG(0x10E),

    PMU1806_REG_VTOI_CFG        = EXTPMU_REG(0x50),
    PMU1806_REG_INT_CLR         = EXTPMU_REG(0x52),
    PMU1806_REG_DCDC_RAMP_EN    = EXTPMU_REG(0x101),
    PMU1806_REG_PWM2_TOGGLE     = EXTPMU_REG(0x103),
    PMU1806_REG_PWM3_TOGGLE     = EXTPMU_REG(0x104),
    PMU1806_REG_PWM2_ST1        = EXTPMU_REG(0x105),
    PMU1806_REG_PWM3_ST1        = EXTPMU_REG(0x106),
    PMU1806_REG_SUBCNT_DATA     = EXTPMU_REG(0x107),
    PMU1806_REG_PWM_BR_EN       = EXTPMU_REG(0x108),
    PMU1806_REG_PWM_EN          = EXTPMU_REG(0x109),
    PMU1806_REG_DIV_HW_RESET    = EXTPMU_REG(0x10A),
    PMU1806_REG_WDT_TIMER       = EXTPMU_REG(0x10B),
    PMU1806_REG_WDT_CFG         = EXTPMU_REG(0x10C),

    PMU1806_REG_AVDD25          = EXTPMU_REG(0x25),
    PMU1806_REG_1P8_SWITCH      = EXTPMU_REG(0x63),
    PMU1806_REG_ID_DET          = EXTPMU_REG(0x65),
    PMU1806_REG_SLEEP_CFG_RC    = EXTPMU_REG(0x70),
    PMU1806_REG_LDO_VOLT_RC_71  = EXTPMU_REG(0x71),
    PMU1806_REG_VCORE_VOLT_RC   = EXTPMU_REG(0x72),
    PMU1806_REG_USB_MEM_VOLT_RC = EXTPMU_REG(0x73),
    PMU1806_REG_DIG_VOLT_RC     = EXTPMU_REG(0x74),
    PMU1806_REG_ANA_VOLT_RC     = EXTPMU_REG(0x75),
    PMU1806_REG_HPPA_VOLT_RC    = EXTPMU_REG(0x76),

    PMU_REG_RESERVED_PMU        = EXTPMU_REG(0x102),
    REG_LDO_DIG_L_CFG           = EXTPMU_REG(0x115),
    PMU_REG_PU_LDO              = EXTPMU_REG(0x116),
    PMU_REG_LDO_VCORE_L         = EXTPMU_REG(0x11A),
    PMU1806_REG_MAIN_LPO        = EXTPMU_REG(0x11B),
    PMU1806_REG_SAR_MIC_BIAS_LP = EXTPMU_REG(0x122),
    PMU_REG_PWM4_EN             = EXTPMU_REG(0x123),
    PMU1805_REG_PWM4_TOGGLE     = EXTPMU_REG(0x124),
    PMU1805_REG_PWM4_ST1        = EXTPMU_REG(0x125),
    PMU1805_REG_SUBCNT_DATA     = EXTPMU_REG(0x126),
    PMU_REG_GPIO3_CONFIG        = EXTPMU_REG(0x127),

    PMU1806_REG_RTC_MATCH_MIN_SEC   = EXTPMU_REG(0x2F),
    PMU1806_REG_RTC_MATCH_HOURS     = EXTPMU_REG(0x30),
    PMU1806_REG_RTC_MATCH_DATAS     = EXTPMU_REG(0x31),
    PMU1806_REG_RTC_MATCH_YEARS     = EXTPMU_REG(0x32),

    PMU1806_REG_RTC_LOAD_MIN_SEC_EN = EXTPMU_REG(0x179),
    PMU1806_REG_RTC_LOAD_HOURS      = EXTPMU_REG(0x17A),
    PMU1806_REG_RTC_LOAD_DATAS_EN   = EXTPMU_REG(0x17B),
    PMU1806_REG_RTC_LOAD_YEARS      = EXTPMU_REG(0x17C),

    PMU1806_REG_RTC_GET_MIN_SEC     = EXTPMU_REG(0x17D),
    PMU1806_REG_RTC_GET_HOURS       = EXTPMU_REG(0x17E),
    PMU1806_REG_RTC_GET_DATAS       = EXTPMU_REG(0x17F),
    PMU1806_REG_RTC_GET_YEARS       = EXTPMU_REG(0x180),

    PMU1809_REG_LDO_VSENSOR_CFG     = EXTPMU_REG(0x08),
    PMU1809_REG_INTR_MSK            = EXTPMU_REG(0x2C),
    PMU1809_REG_INTR_MSKED          = EXTPMU_REG(0x2D),
    PMU_REG_LDO_VDIG_CODEC_VOLT     = EXTPMU_REG(0x49),
    PMU1809_REG_VBG_LP_CFG          = EXTPMU_REG(0x4D),
    PMU1809_REG_69                  = EXTPMU_REG(0x69),
    PMU1809_REG_MIC_BIASA_VCORE_CFG = EXTPMU_REG(0x74),
    PMU1809_REG_BUCK_VCORE_IS_GAIN  = EXTPMU_REG(0x7B),
    PMU1809_REG_BUCK_VANA_IS_GAIN   = EXTPMU_REG(0x7C),
    PMU1809_REG_BUCK_VHPPA_IS_GAIN  = EXTPMU_REG(0x7D),
    PMU1809_REG_LDO_VMEM_VCORE_RAMP_CFG = EXTPMU_REG(0x84),
    PMU1809_REG_LDO_VSENSOR_VOLT    = EXTPMU_REG(0x85),
    PMU1809_REG_LDO_VSENSOR_VOLT_LP = EXTPMU_REG(0x86),
    PMU1809_REG_LDO_VSENSOR_VOLT_RC = EXTPMU_REG(0x87),
    PMU1809_REG_LDO_VIO_VOLT        = EXTPMU_REG(0x88),
    PMU1809_REG_LDO_VIO_VOLT_LP     = EXTPMU_REG(0x89),
    PMU1809_REG_LDO_VUSB_VOLT       = EXTPMU_REG(0x8A),
    PMU1809_REG_LDO_VUSB_VOLT_LP    = EXTPMU_REG(0x8B),
    PMU1809_REG_VBG_VREF_CFG        = EXTPMU_REG(0x94),
    PMU_REG_RESERVED_ANA            = EXTPMU_REG(0x95),
    PMU1809_REG_LP_BIAS_CFG         = EXTPMU_REG(0x11F),
    PMU1809_REG_BUCK_VHPPA_CFG_129  = EXTPMU_REG(0x129),
    PMU1809_REG_BUCK_VHPPA_CFG_12A  = EXTPMU_REG(0x12A),
    PMU1809_REG_BUCK_VHPPA_CFG_12C  = EXTPMU_REG(0x12C),
    PMU_REG_BUCK_VHPPA_CFG_12D      = EXTPMU_REG(0x12D),
    PMU1809_REG_BUCK_VANA_CFG_130   = EXTPMU_REG(0x130),
    PMU1809_REG_BUCK_VANA_CFG_131   = EXTPMU_REG(0x131),
    PMU1809_REG_BUCK_VANA_CFG_132   = EXTPMU_REG(0x132),
    PMU1809_REG_BUCK_VANA_CFG_133   = EXTPMU_REG(0x133),
    PMU_REG_BUCK_VANA_CFG_134       = EXTPMU_REG(0x134),
    PMU1809_REG_BUCK_VANA_CFG_135   = EXTPMU_REG(0x135),
    PMU1809_REG_BUCK_VCORE_CFG_136  = EXTPMU_REG(0x136),
    PMU1809_REG_BUCK_VCORE_CFG_137  = EXTPMU_REG(0x137),
    PMU1809_REG_BUCK_VCORE_CFG_138  = EXTPMU_REG(0x138),
    PMU1809_REG_BUCK_VCORE_CFG_139  = EXTPMU_REG(0x139),
    PMU_REG_BUCK_VCORE_CFG_13A      = EXTPMU_REG(0x13A),
    PMU1809_REG_BUCK_VCORE_CFG_13B  = EXTPMU_REG(0x13B),
    PMU1809_REG_BG_REFRESH_CNT_MASK = EXTPMU_REG(0x164),
    PMU1809_REG_BUCK_VCORE_RAMP_CFG = EXTPMU_REG(0x174),
    PMU1809_REG_BUCK_VANA_RAMP_CFG  = EXTPMU_REG(0x175),
    PMU1809_REG_BUCK_VHPPA_RAMP_CFG = EXTPMU_REG(0x176),
    PMU1809_REG_RTC_CFG_178         = EXTPMU_REG(0x178),
    PMU_REG_LDO_VDIG_CODEC_CFG      = EXTPMU_REG(0x195),
    REG_NOT_RESET_197               = EXTPMU_REG(0x197),
    PMU1809_REG_FAST_RAMP_CFG       = EXTPMU_REG(0x198),
    PMU1809_REG_BOOT_SOURCE         = EXTPMU_REG(0x1BE),

    PMU_REG_VCORE_VANA_ABORT_CTX    = EXTPMU_REG(0x98),
    PMU_REG_VBAT2VCORE_VHPPA_ABORT_CTX = EXTPMU_REG(0x99),
    PMU_REG_ABORT_CLR               = EXTPMU_REG(0xA2),
    PMU_REG_VBAT2VCORE_OSCP_CFG     = EXTPMU_REG(0x141),
    PMU_REG_VCORE_L1_OSCP_CFG       = EXTPMU_REG(0x145),
    PMU_REG_VANA_OSCP_CFG           = EXTPMU_REG(0x149),
    PMU_REG_VIO_OSCP_CFG            = EXTPMU_REG(0x14D),
    PMU_REG_VMEM_OSCP_CFG           = EXTPMU_REG(0x151),
    PMU_REG_VUSB_OSCP_CFG           = EXTPMU_REG(0x155),
    PMU_REG_VMEM2_OSCP_CFG          = EXTPMU_REG(0x159),
    PMU_REG_VSENSOR_OSCP_CFG        = EXTPMU_REG(0x161),
    PMU_REG_BUCK_VCORE_OSCP_DB_CFG  = EXTPMU_REG(0x168),
    PMU_REG_BUCK_VCORE_OSCP_CFG     = EXTPMU_REG(0x169),
    PMU_REG_BUCK_VCORE_HW_MODE      = EXTPMU_REG(0x16A),
    PMU_REG_BUCK_VANA_OSCP_DB_CFG   = EXTPMU_REG(0x16C),
    PMU_REG_BUCK_VANA_OSCP_CFG      = EXTPMU_REG(0x16D),
    PMU_REG_BUCK_VANA_HW_MODE       = EXTPMU_REG(0x16E),
    PMU_REG_BUCK_VHPPA_OSCP_DB_CFG  = EXTPMU_REG(0x170),
    PMU_REG_BUCK_VHPPA_OSCP_CFG     = EXTPMU_REG(0x171),
    PMU_REG_BUCK_VHPPA_HW_MODE      = EXTPMU_REG(0x172),
    PMU_REG_OTP_OSCP_CFG            = EXTPMU_REG(0x1C3),

    ANA_REG_METAL_ID                = EXTANA_REG(0x0),
    ANA_REG_CAP_RESET               = EXTANA_REG(0x12),
    ANA_REG_377                     = EXTANA_REG(0x377),

    PMU_REG_MODULE_START            = PMU_REG_ANA_CFG,

#define PMU_REG_INT_CLR             PMU1806_REG_INT_CLR
#define PMU_REG_DCDC_RAMP_EN        PMU1806_REG_DCDC_RAMP_EN
#define PMU_REG_PWM2_TOGGLE         PMU1806_REG_PWM2_TOGGLE
#define PMU_REG_PWM3_TOGGLE         PMU1806_REG_PWM3_TOGGLE
#define PMU_REG_PWM2_ST1            PMU1806_REG_PWM2_ST1
#define PMU_REG_PWM3_ST1            PMU1806_REG_PWM3_ST1
#define PMU_REG_SUBCNT_DATA         PMU1806_REG_SUBCNT_DATA
#define PMU_REG_PWM_BR_EN           PMU1806_REG_PWM_BR_EN
#define PMU_REG_PWM_EN              PMU1806_REG_PWM_EN
#define PMU_REG_WDT_TIMER           PMU1806_REG_WDT_TIMER
#define PMU_REG_WDT_CFG             PMU1806_REG_WDT_CFG
#define PMU_REG_DIV_HW_RESET_CFG    PMU1806_REG_DIV_HW_RESET
#define PMU_REG_VIO_PULLDOWN        PMU_REG_HPPA_LDO_EN
#define PMU_REG_VUSB_PULLDOWN       PMU_REG_PU_VSYS_DIV
#define PMU_REG_VSENSOR_PULLDOWN    PMU1809_REG_LDO_VSENSOR_CFG
};

// 00   PMU_REG_METAL_ID
#define CHIPID_SHIFT                        4
#define CHIPID_MASK                         (0xFFF << CHIPID_SHIFT)
#define CHIPID(n)                           BITFIELD_VAL(CHIPID, n)
#define REVID_SHIFT                         0
#define REVID_MASK                          (0xF << REVID_SHIFT)
#define REVID(n)                            BITFIELD_VAL(REVID, n)

// 02   PMU_REG_POWER_KEY_CFG
#define REG_PU_VBAT_DIV                     (1 << 15)
#define PU_LPO_DR                           (1 << 14)
#define PU_LPO_REG                          (1 << 13)
#define POWERKEY_WAKEUP_OSC_EN              (1 << 12)
#define RTC_POWER_ON_EN                     (1 << 11)
#define PU_ALL_REG                          (1 << 10)
#define CLK_32K_SEL_SHIFT                   8
#define CLK_32K_SEL_MASK                    (0x3 << CLK_32K_SEL_SHIFT)
#define CLK_32K_SEL(n)                      BITFIELD_VAL(CLK_32K_SEL, n)
#define DEEPSLEEP_MODE_DIGI_DR              (1 << 7)
#define DEEPSLEEP_MODE_DIGI_REG             (1 << 6)
#define REG_VCORE_SSTIME_MODE_SHIFT         4
#define REG_VCORE_SSTIME_MODE_MASK          (0x3 << REG_VCORE_SSTIME_MODE_SHIFT)
#define REG_VCORE_SSTIME_MODE(n)            BITFIELD_VAL(REG_VCORE_SSTIME_MODE, n)
#define REG_LDO_SS_BIAS_EN_DR               (1 << 3)
#define REG_LDO_SS_BIAS_EN                  (1 << 2)
#define REG_LP_EN_VHPPA_DSLEEP              (1 << 1)
#define REG_LP_EN_VHPPA_NORMAL              (1 << 0)

// 03   PMU_REG_BIAS_CFG
#define REG_VSENSE_SEL_VMEM                 (1 << 15)
#define PU_LP_BIAS_LDO_DSLEEP               (1 << 14)
#define PU_LP_BIAS_LDO_DR                   (1 << 13)
#define PU_LP_BIAS_LDO_REG                  (1 << 12)
#define PU_BIAS_LDO_DR                      (1 << 11)
#define PU_BIAS_LDO_REG                     (1 << 10)
#define BG_VBG_SEL_DR                       (1 << 9)
#define BG_VBG_SEL_REG                      (1 << 8)
#define BG_CONSTANT_GM_BIAS_DR              (1 << 7)
#define BG_CONSTANT_GM_BIAS_REG             (1 << 6)
#define BG_CORE_EN_DR                       (1 << 5)
#define BG_CORE_EN_REG                      (1 << 4)
#define REG_PU_LDO_VANA_DR                  (1 << 3)
#define REG_PU_LDO_VANA                     (1 << 2)
#define BG_NOTCH_EN_DR                      (1 << 1)
#define BG_NOTCH_EN_REG                     (1 << 0)

// 05   PMU_REG_CHARGER_CFG
#define REG_PU_LDO_VRTC_RF_DSLEEP           (1 << 15)
#define REG_PU_LDO_VRTC_RF_DR               (1 << 14)
#define REG_PU_LDO_VRTC_RF_REG              (1 << 13)
#define REG_CHARGE_OUT_INTR_MSK             (1 << 12)
#define REG_CHARGE_IN_INTR_MSK              (1 << 11)
#define REG_AC_ON_OUT_EN                    (1 << 10)
#define REG_AC_ON_IN_EN                     (1 << 9)
#define REG_CHARGE_INTR_EN                  (1 << 8)
#define REG_AC_ON_DB_VALUE_SHIFT            0
#define REG_AC_ON_DB_VALUE_MASK             (0xFF << REG_AC_ON_DB_VALUE_SHIFT)
#define REG_AC_ON_DB_VALUE(n)               BITFIELD_VAL(REG_AC_ON_DB_VALUE, n)

// 07   PMU_REG_ANA_CFG
#define REG_LIGHT_LOAD_VANA_BUCK_LDO        (1 << 15)
#define REG_PULLDOWN_VANA_LDO               (1 << 14)
#define LP_EN_VANA_LDO_DSLEEP               (1 << 13)
#define LP_EN_VANA_LDO_DR                   (1 << 12)
#define LP_EN_VANA_LDO_REG                  (1 << 11)
#define REG_PU_LDO_VANA_DSLEEP              (1 << 10)
#define LDO_ANA_VBIT_DSLEEP_SHIFT           5
#define LDO_ANA_VBIT_DSLEEP_MASK            (0x1F << LDO_ANA_VBIT_DSLEEP_SHIFT)
#define LDO_ANA_VBIT_DSLEEP(n)              BITFIELD_VAL(LDO_ANA_VBIT_DSLEEP, n)
#define LDO_ANA_VBIT_NORMAL_SHIFT           0
#define LDO_ANA_VBIT_NORMAL_MASK            (0x1F << LDO_ANA_VBIT_NORMAL_SHIFT)
#define LDO_ANA_VBIT_NORMAL(n)              BITFIELD_VAL(LDO_ANA_VBIT_NORMAL, n)

// 09   PMU_REG_IO_CFG
#define LP_EN_VIO_LDO_DSLEEP                (1 << 15)
#define LP_EN_VIO_LDO_DR                    (1 << 14)
#define LP_EN_VIO_LDO_REG                   (1 << 13)
#define REG_PU_LDO_VIO_DSLEEP               (1 << 12)
#define REG_PU_LDO_VIO_DR                   (1 << 11)
#define REG_PU_LDO_VIO                      (1 << 10)

// REG_88
#define PMU1809_REG_LDO_VIO_VBIT_NORMAL_SHIFT       0
#define PMU1809_REG_LDO_VIO_VBIT_NORMAL_MASK        (0x1FF << PMU1809_REG_LDO_VIO_VBIT_NORMAL_SHIFT)
#define PMU1809_REG_LDO_VIO_VBIT_NORMAL(n)          BITFIELD_VAL(PMU1809_REG_LDO_VIO_VBIT_NORMAL, n)

// REG_89
#define PMU1809_REG_LDO_VIO_VBIT_DSLEEP_SHIFT       0
#define PMU1809_REG_LDO_VIO_VBIT_DSLEEP_MASK        (0x1FF << PMU1809_REG_LDO_VIO_VBIT_DSLEEP_SHIFT)
#define PMU1809_REG_LDO_VIO_VBIT_DSLEEP(n)          BITFIELD_VAL(PMU1809_REG_LDO_VIO_VBIT_DSLEEP, n)

// 0A   PMU_REG_MEM_CFG
#define LP_EN_VMEM_LDO_DSLEEP               (1 << 15)
#define LP_EN_VMEM_LDO_DR                   (1 << 14)
#define LP_EN_VMEM_LDO_REG                  (1 << 13)
#define REG_PU_LDO_VMEM_DSLEEP              (1 << 12)
#define REG_PU_LDO_VMEM_DR                  (1 << 11)
#define REG_PU_LDO_VMEM_REG                 (1 << 10)
#define LDO_VMEM_VBIT_NORMAL_SHIFT          5
#define LDO_VMEM_VBIT_NORMAL_MASK           (0x1F << LDO_VMEM_VBIT_NORMAL_SHIFT)
#define LDO_VMEM_VBIT_NORMAL(n)             BITFIELD_VAL(LDO_VMEM_VBIT_NORMAL, n)
#define LDO_VMEM_VBIT_DSLEEP_SHIFT          0
#define LDO_VMEM_VBIT_DSLEEP_MASK           (0x1F << LDO_VMEM_VBIT_DSLEEP_SHIFT)
#define LDO_VMEM_VBIT_DSLEEP(n)             BITFIELD_VAL(LDO_VMEM_VBIT_DSLEEP, n)

// 0C   PMU_REG_USB_CFG
#define PMU1809_LP_EN_VUSB_LDO_DSLEEP       (1 << 15)
#define PMU1809_LP_EN_VUSB_LDO_DR           (1 << 14)
#define PMU1809_LP_EN_VUSB_LDO_REG          (1 << 13)
#define PMU1809_PU_LDO_VUSB_DSLEEP          (1 << 12)
#define PMU1809_PU_LDO_VUSB_DR              (1 << 11)
#define PMU1809_PU_LDO_VUSB_REG             (1 << 10)

// 0E   PMU_REG_HPPA_LDO_EN
#define REG_PULLDOWN_VIO                    (1 << 3)
#define REG_LDO_VMEM_PULLDOWN               (1 << 2)

// REG_8A
#define PMU1809_LDO_VUSB_VBIT_NORMAL_SHIFT  0
#define PMU1809_LDO_VUSB_VBIT_NORMAL_MASK   (0x1FF << PMU1809_LDO_VUSB_VBIT_NORMAL_SHIFT)
#define PMU1809_LDO_VUSB_VBIT_NORMAL(n)     BITFIELD_VAL(PMU1809_LDO_VUSB_VBIT_NORMAL, n)

// REG_8B
#define PMU1809_LDO_VUSB_VBIT_DSLEEP_SHIFT  0
#define PMU1809_LDO_VUSB_VBIT_DSLEEP_MASK   (0x1FF << PMU1809_LDO_VUSB_VBIT_DSLEEP_SHIFT)
#define PMU1809_LDO_VUSB_VBIT_DSLEEP(n)     BITFIELD_VAL(PMU1809_LDO_VUSB_VBIT_DSLEEP, n)

// 0D   PMU_REG_BAT2DIG_CFG
#define LP_EN_VBAT2VCORE_LDO_DR             (1 << 15)
#define LP_EN_VBAT2VCORE_LDO                (1 << 14)
#define REG_PU_VBAT2VCORE_LDO_DR            (1 << 13)
#define REG_PU_VBAT2VCORE_LDO               (1 << 12)
#define LDO_VBAT2VCORE_VBIT_DSLEEP_SHIFT    6
#define LDO_VBAT2VCORE_VBIT_DSLEEP_MASK     (0x3F << LDO_VBAT2VCORE_VBIT_DSLEEP_SHIFT)
#define LDO_VBAT2VCORE_VBIT_DSLEEP(n)       BITFIELD_VAL(LDO_VBAT2VCORE_VBIT_DSLEEP, n)
#define LDO_VBAT2VCORE_VBIT_NORMAL_SHIFT    0
#define LDO_VBAT2VCORE_VBIT_NORMAL_MASK     (0x3F << LDO_VBAT2VCORE_VBIT_NORMAL_SHIFT)
#define LDO_VBAT2VCORE_VBIT_NORMAL(n)       BITFIELD_VAL(LDO_VBAT2VCORE_VBIT_NORMAL, n)

// REG_00E
#define TEST_MODE_SHIFT                     5
#define TEST_MODE_MASK                      (0x3 << TEST_MODE_SHIFT)
#define TEST_MODE(n)                        BITFIELD_VAL(TEST_MODE, n)

#define REG_LDO_VIO_PULLDOWN                (1 << 3)
#define REG_LDO_VMEM_PULLDOWN               (1 << 2)

#define RESETN_DB_EN                        (1 << 0)

// REG_16
#define REG_BUCK_VCORE_VREF_SEL_RC_SHIFT    4
#define REG_BUCK_VCORE_VREF_SEL_RC_MASK     (0x3 << REG_BUCK_VCORE_VREF_SEL_RC_SHIFT)
#define REG_BUCK_VCORE_VREF_SEL_RC(n)       BITFIELD_VAL(REG_BUCK_VCORE_VREF_SEL_RC, n)
#define REG_BUCK_VANA_VREF_SEL_RC_SHIFT     2
#define REG_BUCK_VANA_VREF_SEL_RC_MASK      (0x3 << REG_BUCK_VANA_VREF_SEL_RC_SHIFT)
#define REG_BUCK_VANA_VREF_SEL_RC(n)        BITFIELD_VAL(REG_BUCK_VANA_VREF_SEL_RC, n)
#define REG_BUCK_VHPPA_VREF_SEL_RC_SHIFT    0
#define REG_BUCK_VHPPA_VREF_SEL_RC_MASK     (0x3 << REG_BUCK_VHPPA_VREF_SEL_RC_SHIFT)
#define REG_BUCK_VHPPA_VREF_SEL_RC(n)       BITFIELD_VAL(REG_BUCK_VHPPA_VREF_SEL_RC, n)

// 1E   PMU_REG_THERM
#define REG_SS_VCORE_EN                     (1 << 15)
#define REG_PMU_VSEL2_SHIFT                 12
#define REG_PMU_VSEL2_MASK                  (0x7 << REG_PMU_VSEL2_SHIFT)
#define REG_PMU_VSEL2(n)                    BITFIELD_VAL(REG_PMU_VSEL2, n)
#define REG_GPADC_CLK_DIV_BYPASS            (1 << 12)
#define REG_GPADC_RESETN_DR                 (1 << 11)
#define REG_GPADC_RESETN                    (1 << 10)
#define SAR_PWR_BIT_SHIFT                   8
#define SAR_PWR_BIT_MASK                    (0x3 << SAR_PWR_BIT_SHIFT)
#define SAR_PWR_BIT(n)                      BITFIELD_VAL(SAR_PWR_BIT, n)
#define SAR_OP_IBIT_SHIFT                   5
#define SAR_OP_IBIT_MASK                    (0x7 << SAR_OP_IBIT_SHIFT)
#define SAR_OP_IBIT(n)                      BITFIELD_VAL(SAR_OP_IBIT, n)
#define SAR_THERM_GAIN_SHIFT                3
#define SAR_THERM_GAIN_MASK                 (0x3 << SAR_THERM_GAIN_SHIFT)
#define SAR_THERM_GAIN(n)                   BITFIELD_VAL(SAR_THERM_GAIN, n)
#define PMU1806_REG_PU_SAR_VREF_SW          (1 << 2)
#define PMU1803_SAR_VREF_BIT_SHIFT          0
#define PMU1803_SAR_VREF_BIT_MASK           (0x7 << PMU1803_SAR_VREF_BIT_SHIFT)
#define PMU1803_SAR_VREF_BIT(n)             BITFIELD_VAL(PMU1803_SAR_VREF_BIT, n)

// 1F   PMU_REG_SAR_STABLE_SEL
#define SAR_MODE_SEL                        (1 << 15)
#define KEY_DB_DSB                          (1 << 14)
#define KEY_INTERVAL_MODE                   (1 << 13)
#define GPADC_INTERVAL_MODE                 (1 << 12)
#define STATE_RESET                         (1 << 11)
#define SAR_ADC_MODE                        (1 << 10)
#define DELAY_BEFORE_SAMP_SHIFT             8
#define DELAY_BEFORE_SAMP_MASK              (0x3 << DELAY_BEFORE_SAMP_SHIFT)
#define DELAY_BEFORE_SAMP(n)                BITFIELD_VAL(DELAY_BEFORE_SAMP, n)
#define CONV_CLK_INV                        (1 << 7)
#define SAMP_CLK_INV                        (1 << 6)
#define TIME_SAMP_NEG                       (1 << 5)
#define TIME_SAMP_POS                       (1 << 4)
#define SAR_OUT_POLARITY                    (1 << 3)
#define TIMER_SAR_STABLE_SEL_SHIFT          0
#define TIMER_SAR_STABLE_SEL_MASK           (0x7 << TIMER_SAR_STABLE_SEL_SHIFT)
#define TIMER_SAR_STABLE_SEL(n)             BITFIELD_VAL(TIMER_SAR_STABLE_SEL, n)

// 20   PMU_REG_GPADC_EN_DR
#define REG_CLK_GPADC_DIV_VALUE_SHIFT       11
#define REG_CLK_GPADC_DIV_VALUE_MASK        (0x1F << REG_CLK_GPADC_DIV_VALUE_SHIFT)
#define REG_CLK_GPADC_DIV_VALUE(n)          BITFIELD_VAL(REG_CLK_GPADC_DIV_VALUE, n)
#define REG_KEY_IN_DR                       (1 << 10)
#define REG_KEY_IN_REG                      (1 << 9)
#define REG_GPADC_EN_DR                     (1 << 8)
#define REG_GPADC_EN_REG_SHIFT              0
#define REG_GPADC_EN_REG_MASK               (0xFF << REG_GPADC_EN_REG_SHIFT)
#define REG_GPADC_EN_REG(n)                 BITFIELD_VAL(REG_GPADC_EN_REG, n)

// 21   PMU_REG_PWR_SEL
#define REG_PMU_VSEL1_SHIFT                 13
#define REG_PMU_VSEL1_MASK                  (0x7 << REG_PMU_VSEL1_SHIFT)
#define REG_PMU_VSEL1(n)                    BITFIELD_VAL(REG_PMU_VSEL1, n)
#define REG_POWER_SEL_CNT_SHIFT             8
#define REG_POWER_SEL_CNT_MASK              (0x1F << REG_POWER_SEL_CNT_SHIFT)
#define REG_POWER_SEL_CNT(n)                BITFIELD_VAL(REG_POWER_SEL_CNT, n)
#define REG_PWR_SEL_DR                      (1 << 7)
#define REG_PWR_SEL                         (1 << 6)
#define CLK_BG_EN                           (1 << 5)
#define CLK_BG_DIV_VALUE_SHIFT              0
#define CLK_BG_DIV_VALUE_MASK               (0x1F << CLK_BG_DIV_VALUE_SHIFT)
#define CLK_BG_DIV_VALUE(n)                 BITFIELD_VAL(CLK_BG_DIV_VALUE, n)

// 25   PMU_REG_SAR_VREF
#define REG_PULL_DOWN_VBAT2VCORE            (1 << 15)
#define REG_SAR_REF_MODE_SEL                (1 << 14)
#define REG_CLK_GPADC_EN                    (1 << 13)
#define REG_DR_PU_SAR                       (1 << 12)
#define REG_PU_SAR                          (1 << 11)
#define REG_DR_TSC_SAR_BIT                  (1 << 10)
#define SAR_VREF_BIT_SHIFT                  0
#define SAR_VREF_BIT_MASK                   (0xF << SAR_VREF_BIT_SHIFT)
#define SAR_VREF_BIT(n)                     BITFIELD_VAL(SAR_VREF_BIT, n)

// 26   PMU_REG_INT_MASK
#define RESET_EN_VCORE_LOW                  (1 << 15)
#define RTC_INT1_MSK                        (1 << 14)
#define RTC_INT0_MSK                        (1 << 13)
#define KEY_ERR1_INTR_MSK                   (1 << 12)
#define KEY_ERR0_INTR_MSK                   (1 << 11)
#define KEY_PRESS_INTR_MSK                  (1 << 10)
#define KEY_RELEASE_INTR_MSK                (1 << 9)
#define SAMPLE_DONE_INTR_MSK                (1 << 8)
#define CHAN_DATA_INTR_MSK_SHIFT            0
#define CHAN_DATA_INTR_MSK_MASK             (0xFF << CHAN_DATA_INTR_MSK_SHIFT)
#define CHAN_DATA_INTR_MSK(n)               BITFIELD_VAL(CHAN_DATA_INTR_MSK, n)

// 27   PMU_REG_INT_EN
#define REG_BG_SLEEP_MSK                    (1 << 15)
#define RTC_INT_EN_1                        (1 << 14)
#define RTC_INT_EN_0                        (1 << 13)
#define KEY_ERR1_INTR_EN                    (1 << 12)
#define KEY_ERR0_INTR_EN                    (1 << 11)
#define KEY_PRESS_INTR_EN                   (1 << 10)
#define KEY_RELEASE_INTR_EN                 (1 << 9)
#define SAMPLE_DONE_INTR_EN                 (1 << 8)
#define CHAN_DATA_INTR_EN_SHIFT             0
#define CHAN_DATA_INTR_EN_MASK              (0xFF << CHAN_DATA_INTR_EN_SHIFT)
#define CHAN_DATA_INTR_EN(n)                BITFIELD_VAL(CHAN_DATA_INTR_EN, n)

// REG_2C
#define POWER_ABORT_INTR_MSK                (1 << 9)
#define CAP_SENSOR_INTR_MSK                 (1 << 8)
#define DIG_SENSOR_INTR_MSK                 (1 << 7)
#define DBG_COARSE_TUN_CODE_SHIFT           0
#define DBG_COARSE_TUN_CODE_MASK            (0x7F << DBG_COARSE_TUN_CODE_SHIFT)
#define DBG_COARSE_TUN_CODE(n)              BITFIELD_VAL(DBG_COARSE_TUN_CODE, n)

// REG_2D
#define LOW_TEMP_INTR_PMU                   (1 << 5)
#define POWER_ABORT_INTR_PMU                (1 << 4)
#define GPADC_INTR                          (1 << 3)
#define CAP_SENSOR_INTR_PMU                 (1 << 2)
#define DIG_SENSOR_INTR_PMU                 (1 << 1)
#define PMIC_INT_PMU                        (1 << 0)

// 2F   RTC_MATCH_MINUTES_SECONDS
#define RTC_MATCH_TIME_MIN_TENS_SHIFT       12
#define RTC_MATCH_TIME_MIN_TENS_MASK        (0x7 << RTC_MATCH_TIME_MIN_TENS_SHIFT)
#define RTC_MATCH_TIME_MIN_TENS(n)          BITFIELD_VAL(RTC_MATCH_TIME_MIN_TENS, n)
#define RTC_MATCH_TIME_MIN_UNITS_SHIFT      8
#define RTC_MATCH_TIME_MIN_UNITS_MASK       (0xF << RTC_MATCH_TIME_MIN_UNITS_SHIFT)
#define RTC_MATCH_TIME_MIN_UNITS(n)         BITFIELD_VAL(RTC_MATCH_TIME_MIN_UNITS, n)
#define RTC_MATCH_TIME_SEC_TENS_SHIFT       4
#define RTC_MATCH_TIME_SEC_TENS_MASK        (0x7 << RTC_MATCH_TIME_SEC_TENS_SHIFT)
#define RTC_MATCH_TIME_SEC_TENS(n)          BITFIELD_VAL(RTC_MATCH_TIME_SEC_TENS, n)
#define RTC_MATCH_TIME_SEC_UNITS_SHIFT      0
#define RTC_MATCH_TIME_SEC_UNITS_MASK       (0xF << RTC_MATCH_TIME_SEC_UNITS_SHIFT)
#define RTC_MATCH_TIME_SEC_UNITS(n)         BITFIELD_VAL(RTC_MATCH_TIME_SEC_UNITS, n)

// 30   RTC_MATCH_HOURS
#define RTC_MATCH_HOURS_TENS_SHIFT          4
#define RTC_MATCH_HOURS_TENS_MASK           (0x3 << RTC_MATCH_HOURS_TENS_SHIFT)
#define RTC_MATCH_HOURS_TENS(n)             BITFIELD_VAL(RTC_MATCH_HOURS_TENS, n)
#define RTC_MATCH_HOURS_UNITS_SHIFT         0
#define RTC_MATCH_HOURS_UNITS_MASK          (0xF << RTC_MATCH_HOURS_UNITS_SHIFT)
#define RTC_MATCH_HOURS_UNITS(n)            BITFIELD_VAL(RTC_MATCH_HOURS_UNITS, n)

// 31   RTC_MATCH_DATAS
#define RTC_MATCH_DATAS_WEEK_SHIFT          13
#define RTC_MATCH_DATAS_WEEK_MASK           (0x7 << RTC_MATCH_DATAS_WEEK_SHIFT)
#define RTC_MATCH_DATAS_WEEK(n)             BITFIELD_VAL(RTC_MATCH_DATAS_WEEK, n)
#define RTC_MATCH_DATAS_MONTH_TENS          (1 << 12)
#define RTC_MATCH_DATAS_MONTH_UNITS_SHIFT   8
#define RTC_MATCH_DATAS_MONTH_UNITS_MASK    (0xF << RTC_MATCH_DATAS_MONTH_UNITS_SHIFT)
#define RTC_MATCH_DATAS_MONTH_UNITS(n)      BITFIELD_VAL(RTC_MATCH_DATAS_MONTH_UNITS, n)
#define RTC_MATCH_DATAS_DAY_TENS_SHIFT      4
#define RTC_MATCH_DATAS_DAY_TENS_MASK       (0x3 << RTC_MATCH_DATAS_DAY_TENS_SHIFT)
#define RTC_MATCH_DATAS_DAY_TENS(n)         BITFIELD_VAL(RTC_MATCH_DATAS_DAY_TENS, n)
#define RTC_MATCH_DATAS_DAY_UNITS_SHIFT     0
#define RTC_MATCH_DATAS_DAY_UNITS_MASK      (0xF << RTC_MATCH_DATAS_DAY_UNITS_SHIFT)
#define RTC_MATCH_DATAS_DAY_UNITS(n)        BITFIELD_VAL(RTC_MATCH_DATAS_DAY_UNITS, n)

// 32   RTC_MATCH_YEARS
#define RTC_MATCH_YEARS_TENS_SHIFT          4
#define RTC_MATCH_YEARS_TENS_MASK           (0xF << RTC_MATCH_YEARS_TENS_SHIFT)
#define RTC_MATCH_YEARS_TENS(n)             BITFIELD_VAL(RTC_MATCH_YEARS_TENS, n)
#define RTC_MATCH_YEARS_UNITS_SHIFT         0
#define RTC_MATCH_YEARS_UNITS_MASK          (0xF << RTC_MATCH_YEARS_UNITS_SHIFT)
#define RTC_MATCH_YEARS_UNITS(n)            BITFIELD_VAL(RTC_MATCH_YEARS_UNITS, n)

// 38   PMU_REG_MIC_BIAS_E
#define REG_MIC_BIASE_CHANSEL_SHIFT         14
#define REG_MIC_BIASE_CHANSEL_MASK          (0x3 << REG_MIC_BIASE_CHANSEL_SHIFT)
#define REG_MIC_BIASE_CHANSEL(n)            BITFIELD_VAL(REG_MIC_BIASE_CHANSEL, n)
#define REG_MIC_BIASE_EN                    (1 << 13)
#define REG_MIC_BIASE_ENLPF                 (1 << 12)
#define REG_MIC_BIASE_LPFSEL_SHIFT          10
#define REG_MIC_BIASE_LPFSEL_MASK           (0x3 << REG_MIC_BIASE_LPFSEL_SHIFT)
#define REG_MIC_BIASE_LPFSEL(n)             BITFIELD_VAL(REG_MIC_BIASE_LPFSEL, n)
#define REG_MIC_BIASE_VSEL_SHIFT            5
#define REG_MIC_BIASE_VSEL_MASK             (0x1F << REG_MIC_BIASE_VSEL_SHIFT)
#define REG_MIC_BIASE_VSEL(n)               BITFIELD_VAL(REG_MIC_BIASE_VSEL, n)
#define REG_MIC_LDOE_RES_SHIFT              1
#define REG_MIC_LDOE_RES_MASK               (0xF << REG_MIC_LDOE_RES_SHIFT)
#define REG_MIC_LDOE_RES(n)                 BITFIELD_VAL(REG_MIC_LDOE_RES, n)
#define REG_MIC_LDOE_LOOPCTRL               (1 << 0)

// 39   PMU_REG_MIC_LDO_EN
#define PMU1806_REG_LED_IO1_AIO_EN          (1 << 15)
#define PMU1806_REG_LED_IO2_AIO_EN          (1 << 14)
#define PMU1806_REG_LED_IO1_RX_EN           (1 << 13)
#define PMU1806_REG_LED_IO2_RX_EN           (1 << 12)
#define PMU1806_REG_MIC_LDOA_EN             (1 << 11)
#define PMU1806_REG_MIC_LDOB_EN             (1 << 10)

#define REG_LED_IO1_AIO_EN                  PMU1806_REG_LED_IO1_AIO_EN
#define REG_LED_IO2_AIO_EN                  PMU1806_REG_LED_IO2_AIO_EN
#define REG_LED_IO1_RX_EN                   PMU1806_REG_LED_IO1_RX_EN
#define REG_LED_IO2_RX_EN                   PMU1806_REG_LED_IO2_RX_EN
#define REG_MIC_LDOA_EN                     PMU1806_REG_MIC_LDOA_EN
#define REG_MIC_LDOB_EN                     PMU1806_REG_MIC_LDOB_EN

// 3A   PMU_REG_LED_CFG
#define REG_LED_IO1_IBIT_SHIFT              14
#define REG_LED_IO1_IBIT_MASK               (0x3 << REG_LED_IO1_IBIT_SHIFT)
#define REG_LED_IO1_IBIT(n)                 BITFIELD_VAL(REG_LED_IO1_IBIT, n)
#define REG_LED_IO1_OENB                    (1 << 13)
#define REG_LED_IO1_PDEN                    (1 << 12)
#define REG_LED_IO1_PU                      (1 << 11)
#define REG_LED_IO1_PUEN                    (1 << 10)
#define REG_LED_IO1_SEL_SHIFT               8
#define REG_LED_IO1_SEL_MASK                (0x3 << REG_LED_IO1_SEL_SHIFT)
#define REG_LED_IO1_SEL(n)                  BITFIELD_VAL(REG_LED_IO1_SEL, n)
#define REG_LED_IO2_IBIT_SHIFT              6
#define REG_LED_IO2_IBIT_MASK               (0x3 << REG_LED_IO2_IBIT_SHIFT)
#define REG_LED_IO2_IBIT(n)                 BITFIELD_VAL(REG_LED_IO2_IBIT, n)
#define REG_LED_IO2_OENB                    (1 << 5)
#define REG_LED_IO2_PDEN                    (1 << 4)
#define REG_LED_IO2_PU                      (1 << 3)
#define REG_LED_IO2_PUEN                    (1 << 2)
#define REG_LED_IO2_SEL_SHIFT               0
#define REG_LED_IO2_SEL_MASK                (0x3 << REG_LED_IO2_SEL_SHIFT)
#define REG_LED_IO2_SEL(n)                  BITFIELD_VAL(REG_LED_IO2_SEL, n)

// 3B   PMU_REG_MIC_BIAS_A
#define REG_MIC_BIASA_CHANSEL_SHIFT         14
#define REG_MIC_BIASA_CHANSEL_MASK          (0x3 << REG_MIC_BIASA_CHANSEL_SHIFT)
#define REG_MIC_BIASA_CHANSEL(n)            BITFIELD_VAL(REG_MIC_BIASA_CHANSEL, n)
#define REG_MIC_BIASA_EN                    (1 << 13)
#define REG_MIC_BIASA_ENLPF                 (1 << 12)
#define REG_MIC_BIASA_LPFSEL_SHIFT          10
#define REG_MIC_BIASA_LPFSEL_MASK           (0x3 << REG_MIC_BIASA_LPFSEL_SHIFT)
#define REG_MIC_BIASA_LPFSEL(n)             BITFIELD_VAL(REG_MIC_BIASA_LPFSEL, n)
#define REG_MIC_BIASA_VSEL_SHIFT            5
#define REG_MIC_BIASA_VSEL_MASK             (0x1F << REG_MIC_BIASA_VSEL_SHIFT)
#define REG_MIC_BIASA_VSEL(n)               BITFIELD_VAL(REG_MIC_BIASA_VSEL, n)
#define REG_MIC_LDOA_RES_SHIFT              1
#define REG_MIC_LDOA_RES_MASK               (0xF << REG_MIC_LDOA_RES_SHIFT)
#define REG_MIC_LDOA_RES(n)                 BITFIELD_VAL(REG_MIC_LDOA_RES, n)
#define REG_MIC_LDOA_LOOPCTRL               (1 << 0)

// 3C   PMU_REG_MIC_BIAS_B
#define REG_MIC_BIASB_CHANSEL_SHIFT         14
#define REG_MIC_BIASB_CHANSEL_MASK          (0x3 << REG_MIC_BIASB_CHANSEL_SHIFT)
#define REG_MIC_BIASB_CHANSEL(n)            BITFIELD_VAL(REG_MIC_BIASB_CHANSEL, n)
#define REG_MIC_BIASB_EN                    (1 << 13)
#define REG_MIC_BIASB_ENLPF                 (1 << 12)
#define REG_MIC_BIASB_LPFSEL_SHIFT          10
#define REG_MIC_BIASB_LPFSEL_MASK           (0x3 << REG_MIC_BIASB_LPFSEL_SHIFT)
#define REG_MIC_BIASB_LPFSEL(n)             BITFIELD_VAL(REG_MIC_BIASB_LPFSEL, n)
#define REG_MIC_BIASB_VSEL_SHIFT            5
#define REG_MIC_BIASB_VSEL_MASK             (0x1F << REG_MIC_BIASB_VSEL_SHIFT)
#define REG_MIC_BIASB_VSEL(n)               BITFIELD_VAL(REG_MIC_BIASB_VSEL, n)
#define REG_MIC_LDOB_RES_SHIFT              1
#define REG_MIC_LDOB_RES_MASK               (0xF << REG_MIC_LDOB_RES_SHIFT)
#define REG_MIC_LDOB_RES(n)                 BITFIELD_VAL(REG_MIC_LDOB_RES, n)
#define REG_MIC_LDOB_LOOPCTRL               (1 << 0)

// REG_03D
#define REG_CLK_CAL_EN                      (1 << 15)
#define REG_RCOSC_48M_GOAL_CNT_MARK_16      (1 << 14)
#define REG_RCOSC_48M_POLAR_SEL             (1 << 13)
#define REG_RCOSC_48M_TUN_CODE_DR           (1 << 12)
#define REG_RCOSC_48M_CALIB_EN              (1 << 11)
#define REG_RCOSC_48M_LLC_SFT_RSTN          (1 << 10)
#define REG_RCOSC_48M_REF_DIV_NUM_SHIFT     0
#define REG_RCOSC_48M_REF_DIV_NUM_MASK      (0x3FF << REG_RCOSC_48M_REF_DIV_NUM_SHIFT)
#define REG_RCOSC_48M_REF_DIV_NUM(n)        BITFIELD_VAL(REG_RCOSC_48M_REF_DIV_NUM, n)

// REG_03E
#define REG_RCOSC_48M_GOAL_CNT_MARK_15_0_SHIFT 0
#define REG_RCOSC_48M_GOAL_CNT_MARK_15_0_MASK (0xFFFF << REG_RCOSC_48M_GOAL_CNT_MARK_15_0_SHIFT)
#define REG_RCOSC_48M_GOAL_CNT_MARK_15_0(n) BITFIELD_VAL(REG_RCOSC_48M_GOAL_CNT_MARK_15_0, n)

// REG_03F
#define REG_RCOSC_48M_EN_AGPIO_TEST         (1 << 13)

#define REG_RCOSC_48M_VOUT_SEL_SHIFT        9
#define REG_RCOSC_48M_VOUT_SEL_MASK         (0x7 << REG_RCOSC_48M_VOUT_SEL_SHIFT)
#define REG_RCOSC_48M_VOUT_SEL(n)           BITFIELD_VAL(REG_RCOSC_48M_VOUT_SEL, n)
#define REG_RCOSC_48M_PWR_BIT_SHIFT         6
#define REG_RCOSC_48M_PWR_BIT_MASK          (0x3 << REG_RCOSC_48M_PWR_BIT_SHIFT)
#define REG_RCOSC_48M_PWR_BIT(n)            BITFIELD_VAL(REG_RCOSC_48M_PWR_BIT, n)
#define REG_REF_DIV_SHIFT                   0
#define REG_REF_DIV_MASK                    (0x3F << REG_REF_DIV_SHIFT)
#define REG_REF_DIV(n)                      BITFIELD_VAL(REG_REF_DIV, n)

// REG_040
#define REG_RCOSC_48M_PU_LDO_DR             (1 << 15)
#define REG_RCOSC_48M_PU_LDO                (1 << 14)
#define REG_RCOSC_48M_EN_DR                 (1 << 13)
#define REG_RCOSC_48M_EN                    (1 << 12)


#define REG_RCOSC_48M_EN_CLK_INF_DIG        (1 << 9)

// REG_041
#define REG_RCOSC_48M_CALIB_GATE            (1 << 15)
#define REG_RCOSC_48M_TUN_CODE_FINE_DR      (1 << 14)
#define REG_RCOSC_48M_OSC_FR_SHIFT          11
#define REG_RCOSC_48M_OSC_FR_MASK           (0x3 << REG_RCOSC_48M_OSC_FR_SHIFT)
#define REG_RCOSC_48M_OSC_FR(n)             BITFIELD_VAL(REG_RCOSC_48M_OSC_FR, n)
#define REG_RCOSC_48M_TUN_CODE_FINE_SHIFT   6
#define REG_RCOSC_48M_TUN_CODE_FINE_MASK    (0x1F << REG_RCOSC_48M_TUN_CODE_FINE_SHIFT)
#define REG_RCOSC_48M_TUN_CODE_FINE(n)      BITFIELD_VAL(REG_RCOSC_48M_TUN_CODE_FINE, n)
#define REG_RCOSC_48M_TUN_CODE_SHIFT        0
#define REG_RCOSC_48M_TUN_CODE_MASK         (0x3F << REG_RCOSC_48M_TUN_CODE_SHIFT)
#define REG_RCOSC_48M_TUN_CODE(n)           BITFIELD_VAL(REG_RCOSC_48M_TUN_CODE, n)

// REG_042
#define REG_RCOSC_48M_CLK_INF_DIG           (1 << 9)
#define REG_RCOSC_48M_CLK_CALIB_DIG         (1 << 8)
#define REG_RCOSC_48M_LP_LDO_SHIFT          6
#define REG_RCOSC_48M_LP_LDO_MASK           (0x3 << REG_RCOSC_48M_LP_LDO_SHIFT)
#define REG_RCOSC_48M_LP_LDO(n)             BITFIELD_VAL(REG_RCOSC_48M_LP_LDO, n)
#define REG_RCOSC_48M_FREQ_SEL_SHIFT        3
#define REG_RCOSC_48M_FREQ_SEL_MASK         (0x7 << REG_RCOSC_48M_FREQ_SEL_SHIFT)
#define REG_RCOSC_48M_FREQ_SEL(n)           BITFIELD_VAL(REG_RCOSC_48M_FREQ_SEL, n)
#define REG_RCOSC_48M_EN_CLK_DLATCH         (1 << 2)
#define REG_RCOSC_48M_EN_CLK_CALIB_DIG      (1 << 1)
#define REG_RCOSC_48M_EN_CLK48M_TO_MUX      (1 << 0)

// 44   PMU_REG_SLEEP_CFG
#define POWERON_PRESS_EN                    (1 << 3)
#define POWERON_RELEASE_EN                  (1 << 4)
#define SLEEP_ALLOW                         (1 << 5)
#define AC_OUT_LDO_ON_EN_BIT7               (1 << 7)
#define AC_OUT_LDO_ON_EN_BIT14              (1 << 14)

#define AC_OUT_LDO_ON_EN                    AC_OUT_LDO_ON_EN_BIT7

// 46   PMU_REG_DCDC_DIG_VOLT
#define REG_DCDC1_VBIT_DSLEEP_SHIFT         8
#define REG_DCDC1_VBIT_DSLEEP_MASK          (0xFF << REG_DCDC1_VBIT_DSLEEP_SHIFT)
#define REG_DCDC1_VBIT_DSLEEP(n)            BITFIELD_VAL(REG_DCDC1_VBIT_DSLEEP, n)
#define REG_DCDC1_VBIT_NORMAL_SHIFT         0
#define REG_DCDC1_VBIT_NORMAL_MASK          (0xFF << REG_DCDC1_VBIT_NORMAL_SHIFT)
#define REG_DCDC1_VBIT_NORMAL(n)            BITFIELD_VAL(REG_DCDC1_VBIT_NORMAL, n)
#define MAX_DCDC1_VBIT_VAL                  (REG_DCDC1_VBIT_NORMAL_MASK >> REG_DCDC1_VBIT_NORMAL_SHIFT)

// 47   PMU_REG_DCDC_ANA_VOLT
#define REG_DCDC2_VBIT_DSLEEP_SHIFT         8
#define REG_DCDC2_VBIT_DSLEEP_MASK          (0xFF << REG_DCDC2_VBIT_DSLEEP_SHIFT)
#define REG_DCDC2_VBIT_DSLEEP(n)            BITFIELD_VAL(REG_DCDC2_VBIT_DSLEEP, n)
#define REG_DCDC2_VBIT_NORMAL_SHIFT         0
#define REG_DCDC2_VBIT_NORMAL_MASK          (0xFF << REG_DCDC2_VBIT_NORMAL_SHIFT)
#define REG_DCDC2_VBIT_NORMAL(n)            BITFIELD_VAL(REG_DCDC2_VBIT_NORMAL, n)
#define MAX_DCDC2_VBIT_VAL                  (REG_DCDC2_VBIT_NORMAL_MASK >> REG_DCDC2_VBIT_NORMAL_SHIFT)

// 48   PMU_REG_DCDC_HPPA_VOLT
#define REG_DCDC3_VBIT_DSLEEP_SHIFT         8
#define REG_DCDC3_VBIT_DSLEEP_MASK          (0xFF << REG_DCDC3_VBIT_DSLEEP_SHIFT)
#define REG_DCDC3_VBIT_DSLEEP(n)            BITFIELD_VAL(REG_DCDC3_VBIT_DSLEEP, n)
#define REG_DCDC3_VBIT_NORMAL_SHIFT         0
#define REG_DCDC3_VBIT_NORMAL_MASK          (0xFF << REG_DCDC3_VBIT_NORMAL_SHIFT)
#define REG_DCDC3_VBIT_NORMAL(n)            BITFIELD_VAL(REG_DCDC3_VBIT_NORMAL, n)
#define MAX_DCDC3_VBIT_VAL                  (REG_DCDC3_VBIT_NORMAL_MASK >> REG_DCDC3_VBIT_NORMAL_SHIFT)

// 4C
#define REG_LDO_VUSB_PULLDOWN               (1 << 14)
#define REG_PU_VSYS_DIV                     (1 << 13)

// 4F   PMU_REG_POWER_OFF
#define SOFT_POWER_OFF                      (1 << 0)
#define HARDWARE_POWER_OFF_EN               (1 << 1)
#define AC_ON_EN                            (1 << 2)
#define RC_CAL_READY                        (1 << 3)
#define KEY_START                           (1 << 4)
#define GPADC_START                         (1 << 5)
#define EFUSE_READ_DONE                     (1 << 6)
#define EFUSE_READ_BUSY                     (1 << 7)
#define VBAT_OVP                            (1 << 8)
#define VCORE_LOW                           (1 << 9)
#define REG_LED_IO1_DATA_IN                 (1 << 10)
#define REG_LED_IO2_DATA_IN                 (1 << 11)
#define RD_EFUSE_REG                        (1 << 12)
#define REG_WDT_LOAD                        (1 << 13)

// 52   PMU_REG_INT_STATUS
#define RD_RES1                             (1 << 15)
#define RTC_INT_1                           (1 << 14)
#define RTC_INT_0                           (1 << 13)
#define KEY_ERR1_INTR                       (1 << 12)
#define KEY_ERR0_INTR                       (1 << 11)
#define KEY_PRESS_INTR                      (1 << 10)
#define KEY_RELEASE_INTR                    (1 << 9)
#define SAMPLE_PERIOD_DONE_INTR             (1 << 8)
#define CHAN_DATA_VALID_INTR_SHIFT          0
#define CHAN_DATA_VALID_INTR_MASK           (0xFF << CHAN_DATA_VALID_INTR_SHIFT)
#define CHAN_DATA_VALID_INTR(n)             BITFIELD_VAL(CHAN_DATA_VALID_INTR, n)

#define PMU1806_GPIO_INTR_MSKED             (1 << 15)

// 53   PMU_REG_INT_MSKED_STATUS
// 51   PMU_REG_INT_CLR
#define PMIC_CODEC_PWM                      (1 << 15)
#define RTC_INT1_MSKED                      (1 << 14)
#define RTC_INT0_MSKED                      (1 << 13)
#define KEY_ERR1_INTR_MSKED                 (1 << 12)
#define KEY_ERR0_INTR_MSKED                 (1 << 11)
#define KEY_PRESS_INTR_MSKED                (1 << 10)
#define KEY_RELEASE_INTR_MSKED              (1 << 9)
#define SAMPLE_DONE_INTR_MSKED              (1 << 8)
#define CHAN_DATA_INTR_MSKED_SHIFT          0
#define CHAN_DATA_INTR_MSKED_MASK           (0xFF << CHAN_DATA_INTR_MSKED_SHIFT)
#define CHAN_DATA_INTR_MSKED(n)             BITFIELD_VAL(CHAN_DATA_INTR_MSKED, n)

// 5E   PMU_REG_CHARGER_STATUS
#define DIG_PU_VHPPA                        (1 << 15)
#define DIG_PU_VRTC_RF                      (1 << 14)
#define DIG_PU_VCODEC                       (1 << 13)
#define DIG_PU_VUSB                         (1 << 12)
#define POWER_ON_RELEASE                    (1 << 11)
#define POWER_ON_PRESS                      (1 << 10)
#define POWER_ON                            (1 << 9)
#define DEEPSLEEP_MODE                      (1 << 8)
//#define PMU_LDO_ON                          (1 << 7)
#define PU_OSC_OUT                          (1 << 6)
#define UVLO_LV                             (1 << 5)
#define AC_ON_DET_OUT_MASKED                (1 << 4)
#define AC_ON_DET_IN_MASKED                 (1 << 3)
#define AC_ON                               (1 << 2)
#define AC_ON_DET_OUT                       (1 << 1)
#define AC_ON_DET_IN                        (1 << 0)

#define PMU1806_DIG_PU_VCORE_M              (1 << 15)
#define PMU1806_DIG_PU_VDPA_0P9             (1 << 13)

// 63   PMU1806_REG_1P8_SWITCH
#define REG_EN_SW1_1P8                      (1 << 15)
#define REG_EN_SW1_1P8_DR                   (1 << 14)
#define REG_EN_SW2_1P8                      (1 << 13)
#define REG_EN_SW2_1P8_DR                   (1 << 12)
#define REG_EN_SW3_1P8                      (1 << 11)
#define REG_EN_SW3_1P8_DR                   (1 << 10)
#define REG_EN_SW4_1P8                      (1 << 9)
#define REG_EN_SW4_1P8_DR                   (1 << 8)
#define REG_EN_SW1_1P8_PULL_DOWN_SHIFT      6
#define REG_EN_SW1_1P8_PULL_DOWN_MASK       (0x3 << REG_EN_SW1_1P8_PULL_DOWN_SHIFT)
#define REG_EN_SW1_1P8_PULL_DOWN(n)         BITFIELD_VAL(REG_EN_SW1_1P8_PULL_DOWN, n)
#define REG_EN_SW2_1P8_PULL_DOWN_SHIFT      4
#define REG_EN_SW2_1P8_PULL_DOWN_MASK       (0x3 << REG_EN_SW2_1P8_PULL_DOWN_SHIFT)
#define REG_EN_SW2_1P8_PULL_DOWN(n)         BITFIELD_VAL(REG_EN_SW2_1P8_PULL_DOWN, n)
#define REG_EN_SW3_1P8_PULL_DOWN_SHIFT      2
#define REG_EN_SW3_1P8_PULL_DOWN_MASK       (0x3 << REG_EN_SW3_1P8_PULL_DOWN_SHIFT)
#define REG_EN_SW3_1P8_PULL_DOWN(n)         BITFIELD_VAL(REG_EN_SW3_1P8_PULL_DOWN, n)
#define REG_EN_SW4_1P8_PULL_DOWN_SHIFT      0
#define REG_EN_SW4_1P8_PULL_DOWN_MASK       (0x3 << REG_EN_SW4_1P8_PULL_DOWN_SHIFT)
#define REG_EN_SW4_1P8_PULL_DOWN(n)         BITFIELD_VAL(REG_EN_SW4_1P8_PULL_DOWN, n)

// REG_6B
#define REG_EN_SW_VUSB33                    (1 << 15)
#define REG_EN_SW_VUSB33_DR                 (1 << 14)
#define REG_EN_SW_VUSB33_ISEL_SHIFT         4
#define REG_EN_SW_VUSB33_ISEL_MASK          (0xF << REG_EN_SW_VUSB33_ISEL_SHIFT)
#define REG_EN_SW_VUSB33_ISEL(n)            BITFIELD_VAL(REG_EN_SW_VUSB33_ISEL, n)
#define REG_EN_SW_VUSB33_PULL_DOWN_SHIFT    2
#define REG_EN_SW_VUSB33_PULL_DOWN_MASK     (0x3 << REG_EN_SW_VUSB33_PULL_DOWN_SHIFT)
#define REG_EN_SW_VUSB33_PULL_DOWN(n)       BITFIELD_VAL(REG_EN_SW_VUSB33_PULL_DOWN, n)


// 70   PMU1806_REG_SLEEP_CFG_RC
#define REG_VCORE_L1_RAMP_EN                (1 << 7)
#define REG_VCORE_M_RAMP_EN                 (1 << 6)
#define REG_RC_MASK1                        (1 << 5)
#define REG_OSC_MASK1                       (1 << 4)
#define RC_MODE2_EN                         (1 << 3)
#define RCSLEEP_MODE_DIGI_DR                (1 << 2)
#define RCSLEEP_MODE_DIGI_REG               (1 << 1)
#define RCSLEEP_ALLOW                       (1 << 0)

// 71
#define REG_LDO_ANA_VBIT_RC_SHIFT           0
#define REG_LDO_ANA_VBIT_RC_MASK            (0x1F << REG_LDO_ANA_VBIT_RC_SHIFT)
#define REG_LDO_ANA_VBIT_RC(n)              BITFIELD_VAL(REG_LDO_ANA_VBIT_RC, n)

// 73   PMU1806_REG_USB_MEM_VOLT_RC
#define REG_LDO_VMEM_VBIT_RC_SHIFT          0
#define REG_LDO_VMEM_VBIT_RC_MASK           (0x1F << REG_LDO_VMEM_VBIT_RC_SHIFT)
#define REG_LDO_VMEM_VBIT_RC(n)             BITFIELD_VAL(REG_LDO_VMEM_VBIT_RC, n)

// 74   PMU1806_REG_DIG_VOLT_RC
#define REG_DCDC1_BURST_MODE_SEL_RC         (1 << 12)
#define REG_DCDC1_VREF_SEL_RC_SHIFT         10
#define REG_DCDC1_VREF_SEL_RC_MASK          (0x3 << REG_DCDC1_VREF_SEL_RC_SHIFT)
#define REG_DCDC1_VREF_SEL_RC(n)            BITFIELD_VAL(REG_DCDC1_VREF_SEL_RC, n)
#define REG_DCDC1_ULP_MODE_RC               (1 << 9)
#define REG_DCDC1_PFM_SEL_RC                (1 << 8)
#define REG_DCDC1_VBIT_RC_SHIFT             0
#define REG_DCDC1_VBIT_RC_MASK              (0xFF << REG_DCDC1_VBIT_RC_SHIFT)
#define REG_DCDC1_VBIT_RC(n)                BITFIELD_VAL(REG_DCDC1_VBIT_RC, n)

// 75   PMU1806_REG_ANA_VOLT_RC
#define REG_DCDC2_BURST_MODE_SEL_RC         (1 << 12)
#define REG_DCDC2_VREF_SEL_RC_SHIFT         10
#define REG_DCDC2_VREF_SEL_RC_MASK          (0x3 << REG_DCDC2_VREF_SEL_RC_SHIFT)
#define REG_DCDC2_VREF_SEL_RC(n)            BITFIELD_VAL(REG_DCDC2_VREF_SEL_RC, n)
#define REG_DCDC2_ULP_MODE_RC               (1 << 9)
#define REG_DCDC2_PFM_SEL_RC                (1 << 8)
#define REG_DCDC2_VBIT_RC_SHIFT             0
#define REG_DCDC2_VBIT_RC_MASK              (0xFF << REG_DCDC2_VBIT_RC_SHIFT)
#define REG_DCDC2_VBIT_RC(n)                BITFIELD_VAL(REG_DCDC2_VBIT_RC, n)

// 76   PMU1806_REG_HPPA_VOLT_RC
#define REG_DCDC3_BURST_MODE_SEL_RC         (1 << 12)
#define REG_DCDC3_VREF_SEL_RC_SHIFT         10
#define REG_DCDC3_VREF_SEL_RC_MASK          (0x3 << REG_DCDC3_VREF_SEL_RC_SHIFT)
#define REG_DCDC3_VREF_SEL_RC(n)            BITFIELD_VAL(REG_DCDC3_VREF_SEL_RC, n)
#define REG_DCDC3_ULP_MODE_RC               (1 << 9)
#define REG_DCDC3_PFM_SEL_RC                (1 << 8)
#define REG_DCDC3_VBIT_RC_SHIFT             0
#define REG_DCDC3_VBIT_RC_MASK              (0xFF << REG_DCDC3_VBIT_RC_SHIFT)
#define REG_DCDC3_VBIT_RC(n)                BITFIELD_VAL(REG_DCDC3_VBIT_RC, n)

// REG_079
#define RC_SLEEP_MODE                       (1 << 10)
#define DBG_RCOSC_48M_FTRIM_FINE_SHIFT      5
#define DBG_RCOSC_48M_FTRIM_FINE_MASK       (0x1F << DBG_RCOSC_48M_FTRIM_FINE_SHIFT)
#define DBG_RCOSC_48M_FTRIM_FINE(n)         BITFIELD_VAL(DBG_RCOSC_48M_FTRIM_FINE, n)

#define DBG_RCOSC_48M_STATE_SHIFT           2
#define DBG_RCOSC_48M_STATE_MASK            (0x3 << DBG_RCOSC_48M_STATE_SHIFT)
#define DBG_RCOSC_48M_STATE(n)              BITFIELD_VAL(DBG_RCOSC_48M_STATE, n)
#define DBG_RCOSC_48M_TURN_DONE             (1 << 1)
#define DBG_RCOSC_48M_GOAL_CNT_16           (1 << 0)

// REG_94
#define BG_VBG_REFRESH_EN_REG               (1 << 9)
#define BG_VBG_REFRESH_EN_DR                (1 << 8)
#define BG_VREF_GEN_EN_REG                  (1 << 7)
#define BG_VREF_GEN_EN_DR                   (1 << 6)
#define BG_VREF_SEL_REG                     (1 << 5)
#define BG_VREF_SEL_DR                      (1 << 4)
#define BG_VREF_REFRESH_EN_REG              (1 << 3)
#define BG_VREF_REFRESH_EN_DR               (1 << 2)
#define BG_OTP_EN_REG                       (1 << 1)
#define BG_OTP_EN_DR                        (1 << 0)

// 101  PMU_REG_DCDC_RAMP_EN
#define REG_MIC_BIASA_IX2                   (1 << 15)
#define REG_MIC_BIASB_IX2                   (1 << 14)
#define REG_MIC_BIASC_IX2                   (1 << 13)
#define REG_MIC_BIASD_IX2                   (1 << 12)
#define REG_MIC_BIASE_IX2                   (1 << 11)
#define REG_PULLDOWN_VGP                    (1 << 10)
#define REG_PU_LDO_DIG_DSLEEP               (1 << 9)
#define LDO_VHPPA2VCODEC_BYPASS             (1 << 8)
#define LDO_VGP_LV_MODE                     (1 << 7)
#define IPTAT_EN                            (1 << 6)
#define REG_PU_AVDD25_ANA                   (1 << 5)
#define REG_DCDC1_RAMP_EN                   (1 << 4)
#define REG_DCDC2_RAMP_EN                   (1 << 3)
#define REG_DCDC3_RAMP_EN                   (1 << 2)
#define REG_PU_VMEM_DELAY_DR                (1 << 1)
#define REG_PU_VMEM_DELAY                   (1 << 0)

// 102  PMU_REG_RESERVED_PMU
#define PMU_REG_RESERVED_BIT7               (1 << 7)

/* led reg begin */
// 107  PMU_REG_SUBCNT_DATA
#define SUBCNT_DATA2_SHIFT                  8
#define SUBCNT_DATA2_MASK                   (0xFF << SUBCNT_DATA2_SHIFT)
#define SUBCNT_DATA2(n)                     BITFIELD_VAL(SUBCNT_DATA2, n)
#define SUBCNT_DATA3_SHIFT                  0
#define SUBCNT_DATA3_MASK                   (0xFF << SUBCNT_DATA3_SHIFT)
#define SUBCNT_DATA3(n)                     BITFIELD_VAL(SUBCNT_DATA3, n)

// 108  PMU_REG_PWM_BR_EN
#define TG_SUBCNT_D2_ST_SHIFT               9
#define TG_SUBCNT_D2_ST_MASK                (0x7F << TG_SUBCNT_D2_ST_SHIFT)
#define TG_SUBCNT_D2_ST(n)                  BITFIELD_VAL(TG_SUBCNT_D2_ST, n)
#define REG_PWM2_BR_EN                      (1 << 8)
#define TG_SUBCNT_D3_ST_SHIFT               1
#define TG_SUBCNT_D3_ST_MASK                (0x7F << TG_SUBCNT_D3_ST_SHIFT)
#define TG_SUBCNT_D3_ST(n)                  BITFIELD_VAL(TG_SUBCNT_D3_ST, n)
#define REG_PWM3_BR_EN                      (1 << 0)

// 109  PMU_REG_PWM_EN
#define REG_LED0_OUT                        (1 << 15)
#define REG_LED1_OUT                        (1 << 14)
#define PWM_SELECT_EN_SHIFT                 12
#define PWM_SELECT_EN_MASK                  (0x3 << PWM_SELECT_EN_SHIFT)
#define PWM_SELECT_EN(n)                    BITFIELD_VAL(PWM_SELECT_EN, n)
#define PWM_SELECT_INV_SHIFT                10
#define PWM_SELECT_INV_MASK                 (0x3 << PWM_SELECT_INV_SHIFT)
#define PWM_SELECT_INV(n)                   BITFIELD_VAL(PWM_SELECT_INV, n)
#define REG_CLK_PWM_DIV_SHIFT               5
#define REG_CLK_PWM_DIV_MASK                (0x1F << REG_CLK_PWM_DIV_SHIFT)
#define REG_CLK_PWM_DIV(n)                  BITFIELD_VAL(REG_CLK_PWM_DIV, n)

// 1803
#define PMU1803_REG_PWM_CLK_EN_LED2         (1 << 1)
#define PMU1803_REG_PWM_CLK_EN_LED1         (1 << 0)

// 1805 1806 1809
#define PMU_REG_PWM_CLK_EN_LED2             (1 << 15)
#define PMU_REG_PWM_CLK_EN_LED1             (1 << 14)

#define REG_PWM2_MIN_LIGHT_ED_SHIFT         PMU1806P_REG_MIN_LIGHT_ED_SHIFT
#define REG_PWM2_MIN_LIGHT_ED_MASK          PMU1806P_REG_CUT_OFF_ED_MASK
#define REG_PWM2_MIN_LIGHT_ED(n)            PMU1806P_REG_MIN_LIGHT_ED(n)
#define REG_PWM2_CUT_OFF_ED_SHIFT           PMU1806P_REG_CUT_OFF_ED_SHIFT
#define REG_PWM2_CUT_OFF_ED_MASK            PMU1806P_REG_CUT_OFF_ED_MASK
#define REG_PWM2_CUT_OFF_ED(n)              PMU1806P_REG_CUT_OFF_ED(n))
#define REG_PWM2_CUT_OFF_ST_SHIFT           PMU1806P_REG_PWM2_CUT_OFF_ST_SHIFT
#define REG_PWM2_CUT_OFF_ST_MASK            PMU1806P_REG_PWM2_CUT_OFF_ST_MASK
#define REG_PWM2_CUT_OFF_ST(n)              PMU1806P_REG_PWM2_CUT_OFF_ST(n)
#define SUBCNT_DATA2_OFF_SHIFT              PMU1806P_SUBCNT_DATA2_OFF_SHIFT
#define SUBCNT_DATA2_OFF_MASK               PMU1806P_SUBCNT_DATA2_OFF_MASK
#define SUBCNT_DATA2_OFF(n)                 PMU1806P_SUBCNT_DATA2_OFF
#define REG_PWM2_BR_ON_KEEP                 PMU1806P_REG_PWM2_BR_ON_KEEP
#define REG_PWM2_BR_OFF_KEEP                PMU1806P_REG_PWM2_BR_OFF_KEEP
/* led reg end */

// 10B  PMU_REG_WDT_TIMER
#define REG_WDT_TIMER_SHIFT                 0
#define REG_WDT_TIMER_MASK                  (0xFFFF << REG_WDT_TIMER_SHIFT)
#define REG_WDT_TIMER(n)                    BITFIELD_VAL(REG_WDT_TIMER, n)

// 10C  PMU_REG_WDT_CFG
#define REG_HW_RESET_TIME_SHIFT             10
#define REG_HW_RESET_TIME_MASK              (0x3F << REG_HW_RESET_TIME_SHIFT)
#define REG_HW_RESET_TIME(n)                BITFIELD_VAL(REG_HW_RESET_TIME, n)
#define REG_HW_RESET_EN                     (1 << 9)
#define REG_WDT_RESET_EN                    (1 << 8)
#define REG_WDT_EN                          (1 << 7)
#define BG_R_TEMP_SHIFT                     4
#define BG_R_TEMP_MASK                      (0x7 << BG_R_TEMP_SHIFT)
#define BG_R_TEMP(n)                        BITFIELD_VAL(BG_R_TEMP, n)
#define BG_TRIM_VBG_SHIFT                   1
#define BG_TRIM_VBG_MASK                    (0x7 << BG_TRIM_VBG_SHIFT)
#define BG_TRIM_VBG(n)                      BITFIELD_VAL(BG_TRIM_VBG, n)
#define SAR_PU_OVP                          (1 << 0)

// 10F  PMU_REG_USB_RET_LDO
#define REG_PU_VUSB_RET_LDO_DR              (1 << 11)
#define REG_PU_VUSB_RET_LDO                 (1 << 10)
#define REG_VBG_SEL_DLY_TIME_SHIFT          6
#define REG_VBG_SEL_DLY_TIME_MASK           (0xF << REG_VBG_SEL_DLY_TIME_SHIFT)
#define REG_VBG_SEL_DLY_TIME(n)             BITFIELD_VAL(REG_VBG_SEL_DLY_TIME, n)
#define STON_SW_DLY_CNT_ECO_SHIFT           2
#define STON_SW_DLY_CNT_ECO_MASK            (0xF << STON_SW_DLY_CNT_ECO_SHIFT)
#define STON_SW_DLY_CNT_ECO(n)              BITFIELD_VAL(STON_SW_DLY_CNT_ECO, n)
#define VBG_SEL_SLEEP_DLY_SEL               (1 << 1)
#define REG_COMMAND_RST_DIS                 (1 << 0)

// 115  REG_LDO_DIG_L_CFG
#define PMU1806_LP_EN_VCORE_L_LDO_DSLEEP    (1 << 14)
#define PMU1806_LP_EN_VCORE_L_LDO_DR        (1 << 13)
#define PMU1806_LP_EN_VCORE_L_LDO_REG       (1 << 12)
#define LDO_DIG_VBIT_L_DSLEEP_SHIFT         6
#define LDO_DIG_VBIT_L_DSLEEP_MASK          (0x3F << LDO_DIG_VBIT_L_DSLEEP_SHIFT)
#define LDO_DIG_VBIT_L_DSLEEP(n)            BITFIELD_VAL(LDO_DIG_VBIT_L_DSLEEP, n)
#define LDO_DIG_VBIT_L_NORMAL_SHIFT         0
#define LDO_DIG_VBIT_L_NORMAL_MASK          (0x3F << LDO_DIG_VBIT_L_NORMAL_SHIFT)
#define LDO_DIG_VBIT_L_NORMAL(n)            BITFIELD_VAL(LDO_DIG_VBIT_L_NORMAL, n)

// 116  PMU_REG_PU_LDO
#define REG_PU_LDO_DIG_L_DSLEEP             (1 << 15)
#define REG_PU_LDO_DIG_M_DSLEEP             (1 << 14)
#define REG_PU_LDO_DIG_L_DR                 (1 << 13)
#define REG_PU_LDO_DIG_L_REG                (1 << 12)
#define REG_PU_LDO_DIG_M_DR                 (1 << 11)
#define REG_PU_LDO_DIG_M_REG                (1 << 10)
#define REG_PU_VMEM_RET_LDO                 (1 << 9)
#define REG_PU_VMEM_RET_LDO_DR              (1 << 8)
#define REG_PU_VIO_RET_LDO                  (1 << 7)
#define REG_PU_VIO_RET_LDO_DR               (1 << 6)
#define REG_PU_VDCDC_RET_LDO                (1 << 5)
#define REG_PU_VDCDC_RET_LDO_DR             (1 << 4)
#define REG_PU_VCORE_L1_RET_LDO             (1 << 3)
#define REG_PU_VCORE_L1_RET_LDO_DR          (1 << 2)
#define REG_PU_VBAT2VCORE_RET_LDO           (1 << 1)
#define REG_PU_VBAT2VCORE_RET_LDO_DR        (1 << 0)

// 11B  PMU1806_REG_MAIN_LPO
#define REG_PU_MAIN_LPO_DR                  (1 << 1)
#define REG_PU_MAIN_LPO                     (1 << 0)

// 122 PMU1806_REG_SAR_MIC_BIAS_LP
#define REG_MICBIASB_LP_ENABLE              (1 << 11)
#define REG_MICBIASA_LP_ENABLE              (1 << 10)

// 123 PMU_REG_PWM4_EN
#define REG_REG_LED2_OUT                    (1 << 3)
#define REG_PWM4_SELECT_EN                  (1 << 2)
#define REG_PWM4_SELECT_INV                 (1 << 1)
#define REG_PWM4_CLK_EN                     (1 << 0)

// 126 PMU1805_REG_SUBCNT_DATA
#define SUBCNT_DATA4_SHIFT                  8
#define SUBCNT_DATA4_MASK                   (0xFF << SUBCNT_DATA4_SHIFT)
#define SUBCNT_DATA4(n)                     BITFIELD_VAL(SUBCNT_DATA4, n)
#define TG_SUBCNT_D4_ST_SHIFT               0
#define TG_SUBCNT_D4_ST_MASK                (0x7F << TG_SUBCNT_D4_ST_SHIFT)
#define TG_SUBCNT_D4_ST(n)                  BITFIELD_VAL(TG_SUBCNT_D4_ST, n)
#define REG_PWM4_BR_EN                      (1 << 0)

// 127 PMU_REG_GPIO3_CONFIG
#define REG_GPIO3_PU                         (1 << 8)
#define REG_GPIO3_VSEL_SHIFT                 6
#define REG_GPIO3_VSEL_MASK                  (0x3 << REG_GPIO3_VSEL_SHIFT)
#define REG_GPIO3_VSEL(n)                    BITFIELD_VAL(REG_GPIO3_VSEL, n)
#define REG_GPIO3_RX_EN                      (1 << 5)
#define REG_GPIO3_RPU                        (1 << 4)
#define REG_GPIO3_RPD                        (1 << 3)
#define REG_GPIO3_OENB                       (1 << 2)
#define REG_GPIO3_IBIT_SHIFT                 0
#define REG_GPIO3_IBIT_MASK                  (0x3 << REG_GPIO3_IBIT_SHIFT)
#define REG_GPIO3_IBIT(n)                    BITFIELD_VAL(REG_GPIO3_IBIT, n)

// 15D  PMU1806_REG_GPIO_DB_TARGET
#define REG_PMU_GPIO_L_DB_TARGET_SHIFT      0
#define REG_PMU_GPIO_L_DB_TARGET_MASK       (0xff << REG_PMU_GPIO_L_DB_TARGET_SHIFT)
#define REG_PMU_GPIO_L_DB_TARGET(n)         BITFIELD_VAL(REG_PMU_GPIO_L_DB_TARGET, n)
#define REG_PMU_GPIO_H_DB_TARGET_SHIFT      8
#define REG_PMU_GPIO_H_DB_TARGET_MASK       (0xff << REG_PMU_GPIO_H_DB_TARGET_SHIFT)
#define REG_PMU_GPIO_H_DB_TARGET(n)         BITFIELD_VAL(REG_PMU_GPIO_H_DB_TARGET, n)

// 179  RTC_LOAD_MINUTES_SECONDS
#define RTC_LOAD_TIME_MIN_TENS_SHIFT        12
#define RTC_LOAD_TIME_MIN_TENS_MASK         (0x7 << RTC_LOAD_TIME_MIN_TENS_SHIFT)
#define RTC_LOAD_TIME_MIN_TENS(n)           BITFIELD_VAL(RTC_LOAD_TIME_MIN_TENS, n)
#define RTC_LOAD_TIME_MIN_UNITS_SHIFT       8
#define RTC_LOAD_TIME_MIN_UNITS_MASK        (0xF << RTC_LOAD_TIME_MIN_UNITS_SHIFT)
#define RTC_LOAD_TIME_MIN_UNITS(n)          BITFIELD_VAL(RTC_LOAD_TIME_MIN_UNITS, n)
#define RTC_LOAD_TIME_SEC_TENS_SHIFT        4
#define RTC_LOAD_TIME_SEC_TENS_MASK         (0x7 << RTC_LOAD_TIME_SEC_TENS_SHIFT)
#define RTC_LOAD_TIME_SEC_TENS(n)           BITFIELD_VAL(RTC_LOAD_TIME_SEC_TENS, n)
#define RTC_LOAD_TIME_SEC_UNITS_SHIFT       0
#define RTC_LOAD_TIME_SEC_UNITS_MASK        (0xF << RTC_LOAD_TIME_SEC_UNITS_SHIFT)
#define RTC_LOAD_TIME_SEC_UNITS(n)          BITFIELD_VAL(RTC_LOAD_TIME_SEC_UNITS, n)

// 17A  RTC_LOAD_HOURS
#define RTC_LOAD_HOURS_TENS_SHIFT           4
#define RTC_LOAD_HOURS_TENS_MASK            (0x3 << RTC_LOAD_HOURS_TENS_SHIFT)
#define RTC_LOAD_HOURS_TENS(n)              BITFIELD_VAL(RTC_LOAD_HOURS_TENS, n)
#define RTC_LOAD_HOURS_UNITS_SHIFT          0
#define RTC_LOAD_HOURS_UNITS_MASK           (0xF << RTC_LOAD_HOURS_UNITS_SHIFT)
#define RTC_LOAD_HOURS_UNITS(n)             BITFIELD_VAL(RTC_LOAD_HOURS_UNITS, n)

// 17B  RTC_LOAD_DATAS
#define RTC_LOAD_DATAS_WEEK_SHIFT           13
#define RTC_LOAD_DATAS_WEEK_MASK            (0x7 << RTC_LOAD_DATAS_WEEK_SHIFT)
#define RTC_LOAD_DATAS_WEEK(n)              BITFIELD_VAL(RTC_LOAD_DATAS_WEEK, n)
#define RTC_LOAD_DATAS_MONTH_TENS           (1 << 12)
#define RTC_LOAD_DATAS_MONTH_UNITS_SHIFT    8
#define RTC_LOAD_DATAS_MONTH_UNITS_MASK     (0xF << RTC_LOAD_DATAS_MONTH_UNITS_SHIFT)
#define RTC_LOAD_DATAS_MONTH_UNITS(n)       BITFIELD_VAL(RTC_LOAD_DATAS_MONTH_UNITS, n)
#define RTC_LOAD_DATAS_DAY_TENS_SHIFT       4
#define RTC_LOAD_DATAS_DAY_TENS_MASK        (0x3 << RTC_LOAD_DATAS_DAY_TENS_SHIFT)
#define RTC_LOAD_DATAS_DAY_TENS(n)          BITFIELD_VAL(RTC_LOAD_DATAS_DAY_TENS, n)
#define RTC_LOAD_DATAS_DAY_UNITS_SHIFT      0
#define RTC_LOAD_DATAS_DAY_UNITS_MASK       (0xF << RTC_LOAD_DATAS_DAY_UNITS_SHIFT)
#define RTC_LOAD_DATAS_DAY_UNITS(n)         BITFIELD_VAL(RTC_LOAD_DATAS_DAY_UNITS, n)

// 17C  RTC_LOAD_YEARS
#define RTC_LOAD_YEARS_TENS_SHIFT           4
#define RTC_LOAD_YEARS_TENS_MASK            (0xF << RTC_LOAD_YEARS_TENS_SHIFT)
#define RTC_LOAD_YEARS_TENS(n)              BITFIELD_VAL(RTC_LOAD_YEARS_TENS, n)
#define RTC_LOAD_YEARS_UNITS_SHIFT          0
#define RTC_LOAD_YEARS_UNITS_MASK           (0xF << RTC_LOAD_YEARS_UNITS_SHIFT)
#define RTC_LOAD_YEARS_UNITS(n)             BITFIELD_VAL(RTC_LOAD_YEARS_UNITS, n)

// 17D  RTC_GET_MINUTES_SECONDS
#define RTC_GET_TIME_MIN_TENS_SHIFT         12
#define RTC_GET_TIME_MIN_TENS_MASK          (0x7 << RTC_GET_TIME_MIN_TENS_SHIFT)
#define RTC_GET_TIME_MIN_TENS(n)            BITFIELD_VAL(RTC_GET_TIME_MIN_TENS, n)
#define RTC_GET_TIME_MIN_UNITS_SHIFT        8
#define RTC_GET_TIME_MIN_UNITS_MASK         (0xF << RTC_GET_TIME_MIN_UNITS_SHIFT)
#define RTC_GET_TIME_MIN_UNITS(n)           BITFIELD_VAL(RTC_GET_TIME_MIN_UNITS, n)
#define RTC_GET_TIME_SEC_TENS_SHIFT         4
#define RTC_GET_TIME_SEC_TENS_MASK          (0x7 << RTC_GET_TIME_SEC_TENS_SHIFT)
#define RTC_GET_TIME_SEC_TENS(n)            BITFIELD_VAL(RTC_GET_TIME_SEC_TENS, n)
#define RTC_GET_TIME_SEC_UNITS_SHIFT        0
#define RTC_GET_TIME_SEC_UNITS_MASK         (0xF << RTC_GET_TIME_SEC_UNITS_SHIFT)
#define RTC_GET_TIME_SEC_UNITS(n)           BITFIELD_VAL(RTC_GET_TIME_SEC_UNITS, n)

// 17E  RTC_GET_HOURS
#define RTC_GET_HOURS_TENS_SHIFT            4
#define RTC_GET_HOURS_TENS_MASK             (0x3 << RTC_GET_HOURS_TENS_SHIFT)
#define RTC_GET_HOURS_TENS(n)               BITFIELD_VAL(RTC_GET_HOURS_TENS, n)
#define RTC_GET_HOURS_UNITS_SHIFT           0
#define RTC_GET_HOURS_UNITS_MASK            (0xF << RTC_GET_HOURS_UNITS_SHIFT)
#define RTC_GET_HOURS_UNITS(n)              BITFIELD_VAL(RTC_GET_HOURS_UNITS, n)

// 17F  RTC_GET_DATAS
#define RTC_GET_DATAS_WEEK_SHIFT            13
#define RTC_GET_DATAS_WEEK_MASK             (0x7 << RTC_GET_DATAS_WEEK_SHIFT)
#define RTC_GET_DATAS_WEEK(n)               BITFIELD_VAL(RTC_GET_DATAS_WEEK, n)
#define RTC_GET_DATAS_MONTH_TENS            (1 << 12)
#define RTC_GET_DATAS_MONTH_UNITS_SHIFT     8
#define RTC_GET_DATAS_MONTH_UNITS_MASK      (0xF << RTC_GET_DATAS_MONTH_UNITS_SHIFT)
#define RTC_GET_DATAS_MONTH_UNITS(n)        BITFIELD_VAL(RTC_GET_DATAS_MONTH_UNITS, n)
#define RTC_GET_DATAS_DAY_TENS_SHIFT        4
#define RTC_GET_DATAS_DAY_TENS_MASK         (0x3 << RTC_GET_DATAS_DAY_TENS_SHIFT)
#define RTC_GET_DATAS_DAY_TENS(n)           BITFIELD_VAL(RTC_GET_DATAS_DAY_TENS, n)
#define RTC_GET_DATAS_DAY_UNITS_SHIFT       0
#define RTC_GET_DATAS_DAY_UNITS_MASK        (0xF << RTC_GET_DATAS_DAY_UNITS_SHIFT)
#define RTC_GET_DATAS_DAY_UNITS(n)          BITFIELD_VAL(RTC_GET_DATAS_DAY_UNITS, n)

// 180  RTC_GET_YEARS
#define RTC_GET_YEARS_TENS_SHIFT            4
#define RTC_GET_YEARS_TENS_MASK             (0xF << RTC_GET_YEARS_TENS_SHIFT)
#define RTC_GET_YEARS_TENS(n)               BITFIELD_VAL(RTC_GET_YEARS_TENS, n)
#define RTC_GET_YEARS_UNITS_SHIFT           0
#define RTC_GET_YEARS_UNITS_MASK            (0xF << RTC_GET_YEARS_UNITS_SHIFT)
#define RTC_GET_YEARS_UNITS(n)              BITFIELD_VAL(RTC_GET_YEARS_UNITS, n)

/* 1809 1810 REG */
// REG_08
#define REG_DCDC_CLK_SE_EN                  (1 << 15)
#define EG_LP_EN_LDO_VSENSOR_DSLEEP         (1 << 14)
#define PMU1809_REG_LP_EN_LDO_VSENSOR_DR    (1 << 13)
#define PMU1809_REG_LP_EN_LDO_VSENSOR       (1 << 12)
#define PMU1809_REG_PU_LDO_VSENSOR_DSLEEP   (1 << 11)
#define PMU1809_REG_PU_LDO_VSENSOR_DR       (1 << 10)
#define PMU1809_REG_PU_LDO_VSENSOR          (1 << 9)
#define REG_LDO_PULLDOWN_VSENSOR            (1 << 8)
#define REG_LDO_VSENSOR_RAMP_EN             (1 << 0)

// REG_09
#define REG_LDO_VIO_RAMP_EN                 (1 << 0)

// REG_0C
#define REG_LDO_VUSB_RAMP_EN                (1 << 0)

// REG_10
#define REG_LDO_VMEM2_VBIT_NORMAL_SHIFT     8
#define REG_LDO_VMEM2_VBIT_NORMAL_MASK      (0xFF << REG_LDO_VMEM2_VBIT_NORMAL_SHIFT)
#define REG_LDO_VMEM2_VBIT_NORMAL(n)        BITFIELD_VAL(REG_LDO_VMEM2_VBIT_NORMAL, n)
#define REG_LDO_VMEM2_VBIT_DSLEEP_SHIFT     0
#define REG_LDO_VMEM2_VBIT_DSLEEP_MASK      (0xFF << REG_LDO_VMEM2_VBIT_DSLEEP_SHIFT)
#define REG_LDO_VMEM2_VBIT_DSLEEP(n)        BITFIELD_VAL(REG_LDO_VMEM2_VBIT_DSLEEP, n)

#define LDO_VMEM2_VBIT_NORMAL_SHIFT         REG_LDO_VMEM2_VBIT_NORMAL_SHIFT
#define LDO_VMEM2_VBIT_NORMAL_MASK          REG_LDO_VMEM2_VBIT_NORMAL_MASK
#define LDO_VMEM2_VBIT_NORMAL(n)            REG_LDO_VMEM2_VBIT_NORMAL(n)
#define LDO_VMEM2_VBIT_DSLEEP_SHIFT         REG_LDO_VMEM2_VBIT_DSLEEP_SHIFT
#define LDO_VMEM2_VBIT_DSLEEP_MASK          REG_LDO_VMEM2_VBIT_DSLEEP_MASK
#define LDO_VMEM2_VBIT_DSLEEP(n)            REG_LDO_VMEM2_VBIT_DSLEEP(n)

// REG_15
#define REG_UVLO_SEL_SHIFT                  14
#define REG_UVLO_SEL_MASK                   (0x3 << REG_UVLO_SEL_SHIFT)
#define REG_UVLO_SEL(n)                     BITFIELD_VAL(REG_UVLO_SEL, n)
#define REG_PU_LDO_DIG_DR                   (1 << 13)
#define REG_PU_LDO_DIG_REG                  (1 << 12)
#define REG_BUCK_VCORE_IX2_ERR_RC           (1 << 11) // 1806P 1810
#define REG_BUCK_VCORE_IX2_ERR_DSLEEP       (1 << 10) // 1806P 1810
#define REG_BUCK_VCORE_IX2_ERR_NORMAL       (1 << 9)  // 1806P 1810
#define REG_BUCK_VCORE_BURST_MODE_SEL_RC    (1 << 8)
#define REG_BUCK_VCORE_BURST_MODE_SEL_DSLEEP (1 << 7)
#define REG_BUCK_VCORE_BURST_MODE_SEL_NORMAL (1 << 6)
#define REG_BUCK_VCORE_VREF_SEL_DSLEEP_SHIFT 4
#define REG_BUCK_VCORE_VREF_SEL_DSLEEP_MASK (0x3 << REG_BUCK_VCORE_VREF_SEL_DSLEEP_SHIFT)
#define REG_BUCK_VCORE_VREF_SEL_DSLEEP(n)   BITFIELD_VAL(REG_BUCK_VCORE_VREF_SEL_DSLEEP, n)
#define REG_BUCK_VCORE_VREF_SEL_NORMAL_SHIFT 2
#define REG_BUCK_VCORE_VREF_SEL_NORMAL_MASK (0x3 << REG_BUCK_VCORE_VREF_SEL_NORMAL_SHIFT)
#define REG_BUCK_VCORE_VREF_SEL_NORMAL(n)   BITFIELD_VAL(REG_BUCK_VCORE_VREF_SEL_NORMAL, n)
#define REG_PU_BUCK_VCORE_DR                (1 << 1)
#define REG_PU_BUCK_VCORE                   (1 << 0)

// REG_43
#define PMU1809_SAR_BYPASS_IREF             (1 << 10)
#define PMU1809_SAR_INPUT_C_SEL             (1 << 9)
#define PMU1809_SAR_VREF_BIT_SHIFT          3
#define PMU1809_SAR_VREF_BIT_MASK           (0x3F << PMU1809_SAR_VREF_BIT_SHIFT)
#define PMU1809_SAR_VREF_BIT(n)             BITFIELD_VAL(PMU1809_SAR_VREF_BIT, n)
#define PMU1809_SAR_INPUT_R_SEL_SHIFT       0
#define PMU1809_SAR_INPUT_R_SEL_MASK        (0x7 << PMU1809_SAR_INPUT_R_SEL_SHIFT)
#define PMU1809_SAR_INPUT_R_SEL(n)          BITFIELD_VAL(PMU1809_SAR_INPUT_R_SEL, n)

// REG_49
#define BUCK_CLASSD_BURST_I_REVERSE_OUT     (1 << 8) // 1810
#define BUCK_VHPPA_BURST_I_REVERSE_OUT      (1 << 7) // 1810
#define BUCK_VANA_BURST_I_REVERSE_OUT       (1 << 6) // 1810
#define BUCK_VCORE_BURST_I_REVERSE_OUT      (1 << 5) // 1810
#define REG_LDO_VDIG_CODEC_RES_SEL_SHIFT    0
#define REG_LDO_VDIG_CODEC_RES_SEL_MASK     (0x1F << REG_LDO_VDIG_CODEC_RES_SEL_SHIFT)
#define REG_LDO_VDIG_CODEC_RES_SEL(n)       BITFIELD_VAL(REG_LDO_VDIG_CODEC_RES_SEL, n)
#define MAX_LDO_VDIG_CODEC_VBIT_VAL         (REG_LDO_VDIG_CODEC_RES_SEL_MASK >> REG_LDO_VDIG_CODEC_RES_SEL_SHIFT)

// REG_4A
#define REG_CLK_DCDC3_32K_EN                (1 << 14)
#define REG_CLK_DCDC2_32K_EN                (1 << 13)
#define REG_CLK_DCDC1_32K_EN                (1 << 12)
#define REG_BUCK_VANA_IX2_ERR_RC            (1 << 11) // 1806P 1810
#define REG_BUCK_VANA_IX2_ERR_DSLEEP        (1 << 10) // 1806P 1810
#define REG_BUCK_VANA_IX2_ERR_NORMAL        (1 << 9)  // 1806P 1810
#define REG_BUCK_VANA_BURST_MODE_SEL_RC     (1 << 8)
#define REG_BUCK_VANA_BURST_MODE_SEL_DSLEEP (1 << 7)
#define REG_BUCK_VANA_BURST_MODE_SEL_NORMAL (1 << 6)
#define REG_BUCK_VANA_VREF_SEL_DSLEEP_SHIFT 4
#define REG_BUCK_VANA_VREF_SEL_DSLEEP_MASK  (0x3 << REG_BUCK_VANA_VREF_SEL_DSLEEP_SHIFT)
#define REG_BUCK_VANA_VREF_SEL_DSLEEP(n)    BITFIELD_VAL(REG_BUCK_VANA_VREF_SEL_DSLEEP, n)
#define REG_BUCK_VANA_VREF_SEL_NORMAL_SHIFT 2
#define REG_BUCK_VANA_VREF_SEL_NORMAL_MASK  (0x3 << REG_BUCK_VANA_VREF_SEL_NORMAL_SHIFT)
#define REG_BUCK_VANA_VREF_SEL_NORMAL(n)    BITFIELD_VAL(REG_BUCK_VANA_VREF_SEL_NORMAL, n)
#define REG_PU_BUCK_VANA_DR                 (1 << 1)
#define REG_PU_BUCK_VANA                    (1 << 0)

// REG_4B
#define REG_BUCK_VHPPA_IX2_ERR_RC           (1 << 11) // 1810
#define REG_BUCK_VHPPA_IX2_ERR_DSLEEP       (1 << 10) // 1810
#define REG_BUCK_VHPPA_IX2_ERR_NORMAL       (1 << 9)  // 1810
#define REG_BUCK_VHPPA_BURST_MODE_SEL_RC    (1 << 8)
#define REG_BUCK_VHPPA_BURST_MODE_SEL_DSLEEP (1 << 7)
#define REG_BUCK_VHPPA_BURST_MODE_SEL_NORMAL (1 << 6)
#define REG_BUCK_VHPPA_VREF_SEL_DSLEEP_SHIFT 4
#define REG_BUCK_VHPPA_VREF_SEL_DSLEEP_MASK (0x3 << REG_BUCK_VHPPA_VREF_SEL_DSLEEP_SHIFT)
#define REG_BUCK_VHPPA_VREF_SEL_DSLEEP(n)   BITFIELD_VAL(REG_BUCK_VHPPA_VREF_SEL_DSLEEP, n)
#define REG_BUCK_VHPPA_VREF_SEL_NORMAL_SHIFT 2
#define REG_BUCK_VHPPA_VREF_SEL_NORMAL_MASK (0x3 << REG_BUCK_VHPPA_VREF_SEL_NORMAL_SHIFT)
#define REG_BUCK_VHPPA_VREF_SEL_NORMAL(n)   BITFIELD_VAL(REG_BUCK_VHPPA_VREF_SEL_NORMAL, n)
#define REG_PU_BUCK_VHPPA_DR                (1 << 1)
#define REG_PU_BUCK_VHPPA                   (1 << 0)

// REG_4D
#define LPO_ITRIM_SHIFT                     11
#define LPO_ITRIM_MASK                      (0xF << LPO_ITRIM_SHIFT)
#define LPO_ITRIM(n)                        BITFIELD_VAL(LPO_ITRIM, n)
#define LPO_EN_CLK_KICK                     (1 << 10)
#define PMU1809_REG_TRIM_VBG_AUX_SHIFT      4
#define PMU1809_REG_TRIM_VBG_AUX_MASK       (0x3F << PMU1809_REG_TRIM_VBG_AUX_SHIFT)
#define PMU1809_REG_TRIM_VBG_AUX(n)         BITFIELD_VAL(PMU1809_REG_TRIM_VBG_AUX, n)
#define LPO_RDIV_HALF                       (1 << 3)
#define VRTC1P1_SEL_SHIFT                   0
#define VRTC1P1_SEL_MASK                    (0x7 << VRTC1P1_SEL_SHIFT)
#define VRTC1P1_SEL(n)                      BITFIELD_VAL(VRTC1P1_SEL, n)
#define MAX_VBG_LP_VBIT                     (PMU1809_REG_TRIM_VBG_AUX_MASK >> PMU1809_REG_TRIM_VBG_AUX_SHIFT)
#define MAX_VRTC_VBIT                       (VRTC1P1_SEL_MASK >> VRTC1P1_SEL_SHIFT)

// REG_04E
#define REG_LPO_FTRIM_SHIFT                 0
#define REG_LPO_FTRIM_MASK                  (0x7F << REG_LPO_FTRIM_SHIFT)
#define REG_LPO_FTRIM(n)                    BITFIELD_VAL(REG_LPO_FTRIM, n)

// 50   PMU1806_REG_VTOI_CFG
#define BG_VTOI_EN_DR                       (1 << 13)
#define BG_VTOI_EN_REG                      (1 << 12)

// 65   PMU1806_REG_ID_DET
#define REG_PU_VCHRG_DIV                    (1 << 0)

// REG_69
#define REG_LDO_VANA_RAMP_EN                (1 << 10)
#define REG_LDO_VMEM2_RAMP_EN               (1 << 5)
#define REG_LDO_VMEM3_RAMP_EN               (1 << 0)

// REG_71
#define REG_LDO_VIO_VBIT_RC_SHIFT           5
#define REG_LDO_VIO_VBIT_RC_MASK            (0x1FF << REG_LDO_VIO_VBIT_RC_SHIFT)
#define REG_LDO_VIO_VBIT_RC(n)              BITFIELD_VAL(REG_LDO_VIO_VBIT_RC, n)

// REG_72
#define REG_LDO_VBAT2VCORE_VBIT_RC_SHIFT    8
#define REG_LDO_VBAT2VCORE_VBIT_RC_MASK     (0x3F << REG_LDO_VBAT2VCORE_VBIT_RC_SHIFT)
#define REG_LDO_VBAT2VCORE_VBIT_RC(n)       BITFIELD_VAL(REG_LDO_VBAT2VCORE_VBIT_RC, n)
#define REG_LDO_VCORE_L1_VBIT_RC_SHIFT      0
#define REG_LDO_VCORE_L1_VBIT_RC_MASK       (0xFF << REG_LDO_VCORE_L1_VBIT_RC_SHIFT)
#define REG_LDO_VCORE_L1_VBIT_RC(n)         BITFIELD_VAL(REG_LDO_VCORE_L1_VBIT_RC, n)

// REG_73
#define REG_LDO_VUSB_VBIT_RC_SHIFT          5
#define REG_LDO_VUSB_VBIT_RC_MASK           (0x1FF << REG_LDO_VUSB_VBIT_RC_SHIFT)
#define REG_LDO_VUSB_VBIT_RC(n)             BITFIELD_VAL(REG_LDO_VUSB_VBIT_RC, n)

// REG_74
#define PMU1809_REG_MIC_BIASA_VSEL_SHIFT    9
#define PMU1809_REG_MIC_BIASA_VSEL_MASK     (0x3F << PMU1809_REG_MIC_BIASA_VSEL_SHIFT)
#define PMU1809_REG_MIC_BIASA_VSEL(n)       BITFIELD_VAL(PMU1809_REG_MIC_BIASA_VSEL_MASK, n)
#define REG_BUCK_VCORE_DSLEEP_MSK           (1 << 8)
#define REG_BUCK_VCORE_VBIT_RC_SHIFT        0
#define REG_BUCK_VCORE_VBIT_RC_MASK         (0xFF << REG_BUCK_VCORE_VBIT_RC_SHIFT)
#define REG_BUCK_VCORE_VBIT_RC(n)           BITFIELD_VAL(REG_BUCK_VCORE_VBIT_RC, n)

// REG_75
#define PMU1809_REG_MIC_BIASB_VSEL_SHIFT    9
#define PMU1809_REG_MIC_BIASB_VSEL_MASK     (0x3F << PMU1809_REG_MIC_BIASB_VSEL_SHIFT)
#define PMU1809_REG_MIC_BIASB_VSEL(n)       BITFIELD_VAL(PMU1809_REG_MIC_BIASB_VSEL, n)
#define REG_BUCK_VANA_DSLEEP_MSK            (1 << 8)
#define REG_BUCK_VANA_VBIT_RC_SHIFT         0
#define REG_BUCK_VANA_VBIT_RC_MASK          (0xFF << REG_BUCK_VANA_VBIT_RC_SHIFT)
#define REG_BUCK_VANA_VBIT_RC(n)            BITFIELD_VAL(REG_BUCK_VANA_VBIT_RC, n)

// REG_7B
#define REG_BUCK_VCORE_IS_GAIN_NORMAL_SHIFT 6
#define REG_BUCK_VCORE_IS_GAIN_NORMAL_MASK  (0x7 << REG_BUCK_VCORE_IS_GAIN_NORMAL_SHIFT)
#define REG_BUCK_VCORE_IS_GAIN_NORMAL(n)    BITFIELD_VAL(REG_BUCK_VCORE_IS_GAIN_NORMAL, n)
#define REG_BUCK_VCORE_IS_GAIN_DSLEEP_SHIFT 3
#define REG_BUCK_VCORE_IS_GAIN_DSLEEP_MASK  (0x7 << REG_BUCK_VCORE_IS_GAIN_DSLEEP_SHIFT)
#define REG_BUCK_VCORE_IS_GAIN_DSLEEP(n)    BITFIELD_VAL(REG_BUCK_VCORE_IS_GAIN_DSLEEP, n)
#define REG_BUCK_VCORE_IS_GAIN_RC_SHIFT     0
#define REG_BUCK_VCORE_IS_GAIN_RC_MASK      (0x7 << REG_BUCK_VCORE_IS_GAIN_RC_SHIFT)
#define REG_BUCK_VCORE_IS_GAIN_RC(n)        BITFIELD_VAL(REG_BUCK_VCORE_IS_GAIN_RC, n)

// REG_7C
#define REG_BUCK_VANA_IS_GAIN_NORMAL_SHIFT  6
#define REG_BUCK_VANA_IS_GAIN_NORMAL_MASK   (0x7 << REG_BUCK_VANA_IS_GAIN_NORMAL_SHIFT)
#define REG_BUCK_VANA_IS_GAIN_NORMAL(n)     BITFIELD_VAL(REG_BUCK_VANA_IS_GAIN_NORMAL, n)
#define REG_BUCK_VANA_IS_GAIN_DSLEEP_SHIFT  3
#define REG_BUCK_VANA_IS_GAIN_DSLEEP_MASK   (0x7 << REG_BUCK_VANA_IS_GAIN_DSLEEP_SHIFT)
#define REG_BUCK_VANA_IS_GAIN_DSLEEP(n)     BITFIELD_VAL(REG_BUCK_VANA_IS_GAIN_DSLEEP, n)
#define REG_BUCK_VANA_IS_GAIN_RC_SHIFT      0
#define REG_BUCK_VANA_IS_GAIN_RC_MASK       (0x7 << REG_BUCK_VANA_IS_GAIN_RC_SHIFT)
#define REG_BUCK_VANA_IS_GAIN_RC(n)         BITFIELD_VAL(REG_BUCK_VANA_IS_GAIN_RC, n)

// REG_7D
#define REG_BUCK_VHPPA_IS_GAIN_NORMAL_SHIFT 6
#define REG_BUCK_VHPPA_IS_GAIN_NORMAL_MASK  (0x7 << REG_BUCK_VHPPA_IS_GAIN_NORMAL_SHIFT)
#define REG_BUCK_VHPPA_IS_GAIN_NORMAL(n)    BITFIELD_VAL(REG_BUCK_VHPPA_IS_GAIN_NORMAL, n)
#define REG_BUCK_VHPPA_IS_GAIN_DSLEEP_SHIFT 3
#define REG_BUCK_VHPPA_IS_GAIN_DSLEEP_MASK  (0x7 << REG_BUCK_VHPPA_IS_GAIN_DSLEEP_SHIFT)
#define REG_BUCK_VHPPA_IS_GAIN_DSLEEP(n)    BITFIELD_VAL(REG_BUCK_VHPPA_IS_GAIN_DSLEEP, n)
#define REG_BUCK_VHPPA_IS_GAIN_RC_SHIFT     0
#define REG_BUCK_VHPPA_IS_GAIN_RC_MASK      (0x7 << REG_BUCK_VHPPA_IS_GAIN_RC_SHIFT)
#define REG_BUCK_VHPPA_IS_GAIN_RC(n)        BITFIELD_VAL(REG_BUCK_VHPPA_IS_GAIN_RC, n)

// REG_84
#define REG_LDO_VBAT2VCORE_RAMP_EN          (1 << 10)
#define REG_LDO_VCORE_L1_RAMP_STEP_SHIFT    6
#define REG_LDO_VCORE_L1_RAMP_STEP_MASK     (0xF << REG_LDO_VCORE_L1_RAMP_STEP_SHIFT)
#define REG_LDO_VCORE_L1_RAMP_STEP(n)       BITFIELD_VAL(REG_LDO_VCORE_L1_RAMP_STEP, n)
#define REG_LDO_VCORE_L1_RAMP_EN            (1 << 5)
#define REG_LDO_VMEM_RAMP_EN                (1 << 0)

// REG_85
#define REG_LDO_VSENSOR_VBIT_NORMAL_SHIFT   0
#define REG_LDO_VSENSOR_VBIT_NORMAL_MASK    (0x1FF << REG_LDO_VSENSOR_VBIT_NORMAL_SHIFT)
#define REG_LDO_VSENSOR_VBIT_NORMAL(n)      BITFIELD_VAL(REG_LDO_VSENSOR_VBIT_NORMAL, n)

// REG_86
#define REG_LDO_VSENSOR_VBIT_DSLEEP_SHIFT   0
#define REG_LDO_VSENSOR_VBIT_DSLEEP_MASK    (0x1FF << REG_LDO_VSENSOR_VBIT_DSLEEP_SHIFT)
#define REG_LDO_VSENSOR_VBIT_DSLEEP(n)      BITFIELD_VAL(REG_LDO_VSENSOR_VBIT_DSLEEP, n)

// REG_87
#define REG_LDO_VSENSOR_VBIT_RC_SHIFT       0
#define REG_LDO_VSENSOR_VBIT_RC_MASK        (0x1FF << REG_LDO_VSENSOR_VBIT_RC_SHIFT)
#define REG_LDO_VSENSOR_VBIT_RC(n)          BITFIELD_VAL(REG_LDO_VSENSOR_VBIT_RC, n)

// REG_95
#define RESERVED_ANA_15_0_SHIFT             0
#define RESERVED_ANA_15_0_MASK              (0xFFFF << RESERVED_ANA_15_0_SHIFT)
#define RESERVED_ANA_15_0(n)                BITFIELD_VAL(RESERVED_ANA_15_0, n)

#define RESERVED_ANA_VDIG_CODEC_SW          (1 << 0)

// REG_115
#define REG_LDO_VCORE_L1_VBIT_DSLEEP_SHIFT  8
#define REG_LDO_VCORE_L1_VBIT_DSLEEP_MASK   (0xFF << REG_LDO_VCORE_L1_VBIT_DSLEEP_SHIFT)
#define REG_LDO_VCORE_L1_VBIT_DSLEEP(n)     BITFIELD_VAL(REG_LDO_VCORE_L1_VBIT_DSLEEP, n)
#define REG_LDO_VCORE_L1_VBIT_NORMAL_SHIFT  0
#define REG_LDO_VCORE_L1_VBIT_NORMAL_MASK   (0xFF << REG_LDO_VCORE_L1_VBIT_NORMAL_SHIFT)
#define REG_LDO_VCORE_L1_VBIT_NORMAL(n)     BITFIELD_VAL(REG_LDO_VCORE_L1_VBIT_NORMAL, n)

// REG_116
#define REG_PU_LDO_VCORE_L1_DSLEEP          (1 << 5)
#define REG_PU_LDO_VCORE_L1_DR              (1 << 4)
#define REG_PU_LDO_VCORE_L1                 (1 << 3)
#define REG_LP_EN_LDO_VCORE_L1_DSLEEP       (1 << 2)
#define REG_LP_EN_LDO_VCORE_L1_DR           (1 << 1)
#define REG_LP_EN_LDO_VCORE_L1              (1 << 0)

// REG_11F
#define REG_LP_BIAS_SEL_LDO_NORMAL_SHIFT    11
#define REG_LP_BIAS_SEL_LDO_NORMAL_MASK     (0x1F << REG_LP_BIAS_SEL_LDO_NORMAL_SHIFT)
#define REG_LP_BIAS_SEL_LDO_NORMAL(n)       BITFIELD_VAL(REG_LP_BIAS_SEL_LDO_NORMAL, n)
#define REG_LP_BIAS_SEL_LDO_RC_SHIFT        6
#define REG_LP_BIAS_SEL_LDO_RC_MASK         (0x1F << REG_LP_BIAS_SEL_LDO_RC_SHIFT)
#define REG_LP_BIAS_SEL_LDO_RC(n)           BITFIELD_VAL(REG_LP_BIAS_SEL_LDO_RC, n)
#define REG_LP_BIAS_SEL_LDO_DSLEEP_SHIFT    1
#define REG_LP_BIAS_SEL_LDO_DSLEEP_MASK     (0x1F << REG_LP_BIAS_SEL_LDO_DSLEEP_SHIFT)
#define REG_LP_BIAS_SEL_LDO_DSLEEP(n)       BITFIELD_VAL(REG_LP_BIAS_SEL_LDO_DSLEEP, n)
#define REG_LP_BIAS_SEL_RAMP_EN             (1 << 0)

// REG_129
#define BUCK_VHPPA_BURST_VREF_SEL           (1 << 8)
#define BUCK_VHPPA_DIRECT_PFM_MODE          (1 << 7)
#define BUCK_VHPPA_DIRECT_ULP_MODE          (1 << 6)
#define BUCK_VHPPA_ICOMP_DC_HIGH            (1 << 5)
#define BUCK_VHPPA_IRCOMP_IX2               (1 << 4)
#define BUCK_VHPPA_PFM_MODE                 (1 << 3)
#define BUCK_VHPPA_PWR_OK_SEL               (1 << 2)
#define BUCK_VHPPA_REFRESH_MODE             (1 << 1)
#define BUCK_VHPPA_ANTI_RES_DISABLE         (1 << 0)

// REG_12C
#define BUCK_VHPPA_INTERNAL_FREQUENCY_SHIFT 13
#define BUCK_VHPPA_INTERNAL_FREQUENCY_MASK  (0x7 << BUCK_VHPPA_INTERNAL_FREQUENCY_SHIFT)
#define BUCK_VHPPA_INTERNAL_FREQUENCY(n)    BITFIELD_VAL(BUCK_VHPPA_INTERNAL_FREQUENCY, n)
#define BUCK_VHPPA_IX2_ERR                  (1 << 12)
#define BUCK_VHPPA_LOGIC_IR_CLK_EN          (1 << 11)
#define BUCK_VHPPA_LP_VCOMP                 (1 << 10)
#define BUCK_VHPPA_OFFSET_BIT_SHIFT         5
#define BUCK_VHPPA_OFFSET_BIT_MASK          (0x1F << BUCK_VHPPA_OFFSET_BIT_SHIFT)
#define BUCK_VHPPA_OFFSET_BIT(n)            BITFIELD_VAL(BUCK_VHPPA_OFFSET_BIT, n)
#define BUCK_VHPPA_OFFSET_CURRENT_EN        (1 << 4)
#define BUCK_VHPPA_PULLDOWN_EN              (1 << 3)
#define BUCK_VHPPA_SLOPE_EN_BURST           (1 << 2)
#define BUCK_VHPPA_SOFT_START_EN            (1 << 1)
#define BUCK_VHPPA_SYNC_DISABLE             (1 << 0)

// REG_12A
#define BUCK_VHPPA_BURST_THRESHOLD_SHIFT    10
#define BUCK_VHPPA_BURST_THRESHOLD_MASK     (0x1F << BUCK_VHPPA_BURST_THRESHOLD_SHIFT)
#define BUCK_VHPPA_BURST_THRESHOLD(n)       BITFIELD_VAL(BUCK_VHPPA_BURST_THRESHOLD, n)
#define BUCK_VHPPA_CAL_DETALV_SHIFT         4
#define BUCK_VHPPA_CAL_DETALV_MASK          (0x3F << BUCK_VHPPA_CAL_DETALV_SHIFT)
#define BUCK_VHPPA_CAL_DETALV(n)            BITFIELD_VAL(BUCK_VHPPA_CAL_DETALV, n)
#define BUCK_VHPPA_CAP_BIT_SHIFT            0
#define BUCK_VHPPA_CAP_BIT_MASK             (0xF << BUCK_VHPPA_CAP_BIT_SHIFT)
#define BUCK_VHPPA_CAP_BIT(n)               BITFIELD_VAL(BUCK_VHPPA_CAP_BIT, n)

// REG_12D
#define REG_BUCK_VHPPA_ULP_MODE_DSLEEP      (1 << 14) // 1810
#define REG_BUCK_VHPPA_ULP_MODE_RC          (1 << 13) // 1810
#define BUCK_VHPPA_TEST_MODE_EN             (1 << 12)
#define BUCK_VHPPA_TEST_PMOS                (1 << 11)
#define BUCK_VHPPA_TEST_POWERMOS            (1 << 10)
#define BUCK_VHPPA_ULP_MODE                 (1 << 9)
#define REG_BUCK_VHPPA_ULP_MODE_NORMAL      (1 << 9) // 1810
#define BUCK_VHPPA_VREF_SEL_SHIFT           6
#define BUCK_VHPPA_VREF_SEL_MASK            (0x3 << BUCK_VHPPA_VREF_SEL_SHIFT)
#define BUCK_VHPPA_VREF_SEL(n)              BITFIELD_VAL(BUCK_VHPPA_VREF_SEL, n)
#define BUCK_VHPPA_ZCD_CAP_BIT_SHIFT        1
#define BUCK_VHPPA_ZCD_CAP_BIT_MASK         (0xF << BUCK_VHPPA_ZCD_CAP_BIT_SHIFT)
#define BUCK_VHPPA_ZCD_CAP_BIT(n)           BITFIELD_VAL(BUCK_VHPPA_ZCD_CAP_BIT, n)
#define BUCK_VHPPA_DELTAV_X4                (1 << 0)

// REG_130
#define BUCK_VANA_BURST_VREF_SEL            (1 << 8)
#define BUCK_VANA_DIRECT_PFM_MODE           (1 << 7)
#define BUCK_VANA_DIRECT_ULP_MODE           (1 << 6)
#define BUCK_VANA_ICOMP_DC_HIGH             (1 << 5)
#define BUCK_VANA_IRCOMP_IX2                (1 << 4)
#define BUCK_VANA_PFM_MODE                  (1 << 3)
#define BUCK_VANA_PWR_OK_SEL                (1 << 2)
#define BUCK_VANA_REFRESH_MODE              (1 << 1)
#define BUCK_VANA_ANTI_RES_DISABLE          (1 << 0)

// REG_131
#define BUCK_VANA_BURST_THRESHOLD_SHIFT     10
#define BUCK_VANA_BURST_THRESHOLD_MASK      (0x1F << BUCK_VANA_BURST_THRESHOLD_SHIFT)
#define BUCK_VANA_BURST_THRESHOLD(n)        BITFIELD_VAL(BUCK_VANA_BURST_THRESHOLD, n)
#define BUCK_VANA_CAL_DETALV_SHIFT          4
#define BUCK_VANA_CAL_DETALV_MASK           (0x3F << BUCK_VANA_CAL_DETALV_SHIFT)
#define BUCK_VANA_CAL_DETALV(n)             BITFIELD_VAL(BUCK_VANA_CAL_DETALV, n)
#define BUCK_VANA_CAP_BIT_SHIFT             0
#define BUCK_VANA_CAP_BIT_MASK              (0xF << BUCK_VANA_CAP_BIT_SHIFT)
#define BUCK_VANA_CAP_BIT(n)                BITFIELD_VAL(BUCK_VANA_CAP_BIT, n)

// REG_136
#define BUCK_VCORE_BURST_VREF_SEL           (1 << 8)
#define BUCK_VCORE_DIRECT_PFM_MODE          (1 << 7)
#define BUCK_VCORE_DIRECT_ULP_MODE          (1 << 6)
#define BUCK_VCORE_ICOMP_DC_HIGH            (1 << 5)
#define BUCK_VCORE_IRCOMP_IX2               (1 << 4)
#define BUCK_VCORE_PFM_MODE                 (1 << 3)
#define BUCK_VCORE_PWR_OK_SEL               (1 << 2)
#define BUCK_VCORE_REFRESH_MODE             (1 << 1)
#define BUCK_VCORE_ANTI_RES_DISABLE         (1 << 0)

// REG_133
#define BUCK_VANA_INTERNAL_FREQUENCY_SHIFT  13
#define BUCK_VANA_INTERNAL_FREQUENCY_MASK   (0x7 << BUCK_VANA_INTERNAL_FREQUENCY_SHIFT)
#define BUCK_VANA_INTERNAL_FREQUENCY(n)     BITFIELD_VAL(BUCK_VANA_INTERNAL_FREQUENCY, n)
#define BUCK_VANA_IX2_ERR                   (1 << 12)
#define BUCK_VANA_LOGIC_IR_CLK_EN           (1 << 11)
#define BUCK_VANA_LP_VCOMP                  (1 << 10)
#define BUCK_VANA_OFFSET_BIT_SHIFT          5
#define BUCK_VANA_OFFSET_BIT_MASK           (0x1F << BUCK_VANA_OFFSET_BIT_SHIFT)
#define BUCK_VANA_OFFSET_BIT(n)             BITFIELD_VAL(BUCK_VANA_OFFSET_BIT, n)
#define BUCK_VANA_OFFSET_CURRENT_EN         (1 << 4)
#define BUCK_VANA_PULLDOWN_EN               (1 << 3)
#define BUCK_VANA_SLOPE_EN_BURST            (1 << 2)
#define BUCK_VANA_SOFT_START_EN             (1 << 1)
#define BUCK_VANA_SYNC_DISABLE              (1 << 0)

// REG_134
#define REG_BUCK_VANA_ULP_MODE_DSLEEP       (1 << 14) // 1810
#define REG_BUCK_VANA_ULP_MODE_RC           (1 << 13) // 1810
#define BUCK_VANA_TEST_MODE_EN              (1 << 12)
#define BUCK_VANA_TEST_PMOS                 (1 << 11)
#define BUCK_VANA_TEST_POWERMOS             (1 << 10)
#define BUCK_VANA_ULP_MODE                  (1 << 9)
#define REG_BUCK_VANA_ULP_MODE_NORMAL       (1 << 9) // 1810
#define BUCK_VANA_VREF_SEL_SHIFT            6
#define BUCK_VANA_VREF_SEL_MASK             (0x3 << BUCK_VANA_VREF_SEL_SHIFT)
#define BUCK_VANA_VREF_SEL(n)               BITFIELD_VAL(BUCK_VANA_VREF_SEL, n)
#define BUCK_VANA_ZCD_CAP_BIT_SHIFT         1
#define BUCK_VANA_ZCD_CAP_BIT_MASK          (0xF << BUCK_VANA_ZCD_CAP_BIT_SHIFT)
#define BUCK_VANA_ZCD_CAP_BIT(n)            BITFIELD_VAL(BUCK_VANA_ZCD_CAP_BIT, n)
#define BUCK_VANA_DELTAV_X4                 (1 << 0)

// REG_135
#define BUCK_VANA_REFRESH_CLK_SEL_SHIFT     13
#define BUCK_VANA_REFRESH_CLK_SEL_MASK      (0x3 << BUCK_VANA_REFRESH_CLK_SEL_SHIFT)
#define BUCK_VANA_REFRESH_CLK_SEL(n)        BITFIELD_VAL(BUCK_VANA_REFRESH_CLK_SEL, n)
#define BUCK_VANA_SLOPE_DOUBLE              (1 << 12)
#define BUCK_VANA_OFFSET_CAL_EN             (1 << 11)
#define BUCK_VANA_RESET_SLEEP_COUNTER       (1 << 10)
#define BUCK_VANA_RESET_ZCD                 (1 << 9)
#define BUCK_VANA_OC_DET_EN                 (1 << 8)
#define BUCK_VANA_RESERVED_SHIFT            0
#define BUCK_VANA_RESERVED_MASK             (0xFF << BUCK_VANA_RESERVED_SHIFT)
#define BUCK_VANA_RESERVED(n)               BITFIELD_VAL(BUCK_VANA_RESERVED, n)

// REG_137
#define BUCK_VCORE_BURST_THRESHOLD_SHIFT    10
#define BUCK_VCORE_BURST_THRESHOLD_MASK     (0x1F << BUCK_VCORE_BURST_THRESHOLD_SHIFT)
#define BUCK_VCORE_BURST_THRESHOLD(n)       BITFIELD_VAL(BUCK_VCORE_BURST_THRESHOLD, n)
#define BUCK_VCORE_CAL_DETALV_SHIFT         4
#define BUCK_VCORE_CAL_DETALV_MASK          (0x3F << BUCK_VCORE_CAL_DETALV_SHIFT)
#define BUCK_VCORE_CAL_DETALV(n)            BITFIELD_VAL(BUCK_VCORE_CAL_DETALV, n)
#define BUCK_VCORE_CAP_BIT_SHIFT            0
#define BUCK_VCORE_CAP_BIT_MASK             (0xF << BUCK_VCORE_CAP_BIT_SHIFT)
#define BUCK_VCORE_CAP_BIT(n)               BITFIELD_VAL(BUCK_VCORE_CAP_BIT, n)

// REG_139
#define BUCK_VCORE_INTERNAL_FREQUENCY_SHIFT 13
#define BUCK_VCORE_INTERNAL_FREQUENCY_MASK  (0x7 << BUCK_VCORE_INTERNAL_FREQUENCY_SHIFT)
#define BUCK_VCORE_INTERNAL_FREQUENCY(n)    BITFIELD_VAL(BUCK_VCORE_INTERNAL_FREQUENCY, n)
#define BUCK_VCORE_IX2_ERR                  (1 << 12)
#define BUCK_VCORE_LOGIC_IR_CLK_EN          (1 << 11)
#define BUCK_VCORE_LP_VCOMP                 (1 << 10)
#define BUCK_VCORE_OFFSET_BIT_SHIFT         5
#define BUCK_VCORE_OFFSET_BIT_MASK          (0x1F << BUCK_VCORE_OFFSET_BIT_SHIFT)
#define BUCK_VCORE_OFFSET_BIT(n)            BITFIELD_VAL(BUCK_VCORE_OFFSET_BIT, n)
#define BUCK_VCORE_OFFSET_CURRENT_EN        (1 << 4)
#define BUCK_VCORE_PULLDOWN_EN              (1 << 3)
#define BUCK_VCORE_SLOPE_EN_BURST           (1 << 2)
#define BUCK_VCORE_SOFT_START_EN            (1 << 1)
#define BUCK_VCORE_SYNC_DISABLE             (1 << 0)

// REG_13A
#define REG_BUCK_VCORE_ULP_MODE_RC          (1 << 13)

// REG_13B
#define BUCK_VCORE_REFRESH_CLK_SEL_SHIFT    13
#define BUCK_VCORE_REFRESH_CLK_SEL_MASK     (0x3 << BUCK_VCORE_REFRESH_CLK_SEL_SHIFT)
#define BUCK_VCORE_REFRESH_CLK_SEL(n)       BITFIELD_VAL(BUCK_VCORE_REFRESH_CLK_SEL, n)
#define BUCK_VCORE_SLOPE_DOUBLE             (1 << 12)
#define BUCK_VCORE_OFFSET_CAL_EN            (1 << 11)
#define BUCK_VCORE_RESET_SLEEP_COUNTER      (1 << 10)
#define BUCK_VCORE_RESET_ZCD                (1 << 9)
#define BUCK_VCORE_OC_DET_EN                (1 << 8)
#define BUCK_VCORE_RESERVED_SHIFT           0
#define BUCK_VCORE_RESERVED_MASK            (0xFF << BUCK_VCORE_RESERVED_SHIFT)
#define BUCK_VCORE_RESERVED(n)              BITFIELD_VAL(BUCK_VCORE_RESERVED, n)

// REG_A2
#define BUCK_VANA_ABORT_SOURCE_CLR          (1 << 15)
#define BUCK_VCORE_ABORT_SOURCE_CLR         (1 << 14)
#define VBAT2VCORE_ABORT_SOURCE_CLR         (1 << 13)
#define BUCK_VHPPA_ABORT_SOURCE_CLR         (1 << 12)
#define VCORE_L1_ABORT_SOURCE_CLR           (1 << 11)
#define VANA_ABORT_SOURCE_CLR               (1 << 10)
#define VIO_ABORT_SOURCE_CLR                (1 << 9)
#define VMEM_ABORT_SOURCE_CLR               (1 << 8)
#define VMEM2_ABORT_SOURCE_CLR              (1 << 7)
#define VUSB_ABORT_SOURCE_CLR               (1 << 6)

#define VSENSOR_ABORT_SOURCE_CLR            (1 << 4)
#define VBAT_ABORT_SOURCE_CLR               (1 << 3)
#define VRTC_ABORT_SOURCE_CLR               (1 << 2)
#define VDIG_CODEC_ABORT_SOURCE_CLR         (1 << 1)
#define AVDD25_INF_ABORT_SOURCE_CLR         (1 << 0)

// REG_98
#define BUCK_VANA_ABORT_SOURCE_SHIFT        12
#define BUCK_VANA_ABORT_SOURCE_MASK         (0xF << BUCK_VANA_ABORT_SOURCE_SHIFT)
#define BUCK_VANA_ABORT_SOURCE(n)           BITFIELD_VAL(BUCK_VANA_ABORT_SOURCE, n)
#define BUCK_VANA_REBOOT_CNT_SHIFT          8
#define BUCK_VANA_REBOOT_CNT_MASK           (0xF << BUCK_VANA_REBOOT_CNT_SHIFT)
#define BUCK_VANA_REBOOT_CNT(n)             BITFIELD_VAL(BUCK_VANA_REBOOT_CNT, n)
#define BUCK_VCORE_ABORT_SOURCE_SHIFT       4
#define BUCK_VCORE_ABORT_SOURCE_MASK        (0xF << BUCK_VCORE_ABORT_SOURCE_SHIFT)
#define BUCK_VCORE_ABORT_SOURCE(n)          BITFIELD_VAL(BUCK_VCORE_ABORT_SOURCE, n)
#define BUCK_VCORE_REBOOT_CNT_SHIFT         0
#define BUCK_VCORE_REBOOT_CNT_MASK          (0xF << BUCK_VCORE_REBOOT_CNT_SHIFT)
#define BUCK_VCORE_REBOOT_CNT(n)            BITFIELD_VAL(BUCK_VCORE_REBOOT_CNT, n)

// REG_99
#define VBAT2VCORE_ABORT_SOURCE_SHIFT       12
#define VBAT2VCORE_ABORT_SOURCE_MASK        (0xF << VBAT2VCORE_ABORT_SOURCE_SHIFT)
#define VBAT2VCORE_ABORT_SOURCE(n)          BITFIELD_VAL(VBAT2VCORE_ABORT_SOURCE, n)
#define VBAT2VCORE_REBOOT_CNT_SHIFT         8
#define VBAT2VCORE_REBOOT_CNT_MASK          (0xF << VBAT2VCORE_REBOOT_CNT_SHIFT)
#define VBAT2VCORE_REBOOT_CNT(n)            BITFIELD_VAL(VBAT2VCORE_REBOOT_CNT, n)
#define BUCK_VHPPA_ABORT_SOURCE_SHIFT       4
#define BUCK_VHPPA_ABORT_SOURCE_MASK        (0xF << BUCK_VHPPA_ABORT_SOURCE_SHIFT)
#define BUCK_VHPPA_ABORT_SOURCE(n)          BITFIELD_VAL(BUCK_VHPPA_ABORT_SOURCE, n)
#define BUCK_VHPPA_REBOOT_CNT_SHIFT         0
#define BUCK_VHPPA_REBOOT_CNT_MASK          (0xF << BUCK_VHPPA_REBOOT_CNT_SHIFT)
#define BUCK_VHPPA_REBOOT_CNT(n)            BITFIELD_VAL(BUCK_VHPPA_REBOOT_CNT, n)

// REG_141
#define REG_VBAT2VCORE_OSCP_FUNC_EN         (1 << 2)
#define REG_VBAT2VCORE_OCP_EN_DR            (1 << 1)
#define REG_VBAT2VCORE_OCP_EN_REG           (1 << 0)

// REG_145
#define REG_VCORE_L1_OSCP_FUNC_EN           (1 << 2)
#define REG_VCORE_L1_OCP_EN_DR              (1 << 1)
#define REG_VCORE_L1_OCP_EN_REG             (1 << 0)

// REG_149
#define REG_VANA_OSCP_FUNC_EN               (1 << 2)
#define REG_VANA_OCP_EN_DR                  (1 << 1)
#define REG_VANA_OCP_EN_REG                 (1 << 0)

// REG_14D
#define REG_VIO_OSCP_FUNC_EN                (1 << 2)
#define REG_VIO_OCP_EN_DR                   (1 << 1)
#define REG_VIO_OCP_EN_REG                  (1 << 0)

// REG_151
#define REG_VMEM_OSCP_FUNC_EN               (1 << 2)
#define REG_VMEM_OCP_EN_DR                  (1 << 1)
#define REG_VMEM_OCP_EN_REG                 (1 << 0)

// REG_155
#define REG_VUSB_OSCP_FUNC_EN               (1 << 2)
#define REG_VUSB_OCP_EN_DR                  (1 << 1)
#define REG_VUSB_OCP_EN_REG                 (1 << 0)

// REG_159
#define REG_VMEM2_OSCP_FUNC_EN              (1 << 2)
#define REG_VMEM2_OCP_EN_DR                 (1 << 1)
#define REG_VMEM2_OCP_EN_REG                (1 << 0)

// REG_161
#define REG_VSENSOR_OSCP_FUNC_EN            (1 << 2)
#define REG_VSENSOR_OCP_EN_DR               (1 << 1)
#define REG_VSENSOR_OCP_EN_REG              (1 << 0)

// REG_168
#define REG_BUCK_VCORE_DET_TIME_SHIFT       10
#define REG_BUCK_VCORE_DET_TIME_MASK        (0x1F << REG_BUCK_VCORE_DET_TIME_SHIFT)
#define REG_BUCK_VCORE_DET_TIME(n)          BITFIELD_VAL(REG_BUCK_VCORE_DET_TIME, n)

// REG_169
#define REG_BUCK_VCORE_OSCP_FUNC_EN         (1 << 2)
#define REG_BUCK_VCORE_OCP_EN_DR            (1 << 1)
#define REG_BUCK_VCORE_OCP_EN_REG           (1 << 0)

// REG_16A
#define REG_BUCK_VCORE_HANDLE_SEL_PMU_OFF   (1 << 1)
#define REG_BUCK_VCORE_HW_MODE              (1 << 0)

// REG_16C
#define REG_BUCK_VANA_DET_TIME_SHIFT        10
#define REG_BUCK_VANA_DET_TIME_MASK         (0x1F << REG_BUCK_VANA_DET_TIME_SHIFT)
#define REG_BUCK_VANA_DET_TIME(n)           BITFIELD_VAL(REG_BUCK_VANA_DET_TIME, n)

// REG_16D
#define REG_BUCK_VANA_OSCP_FUNC_EN          (1 << 2)
#define REG_BUCK_VANA_OCP_EN_DR             (1 << 1)
#define REG_BUCK_VANA_OCP_EN_REG            (1 << 0)

// REG_16E
#define REG_BUCK_VANA_HANDLE_SEL_PMU_OFF    (1 << 1)
#define REG_BUCK_VANA_HW_MODE               (1 << 0)

// REG_170
#define REG_BUCK_VHPPA_DET_TIME_SHIFT       10
#define REG_BUCK_VHPPA_DET_TIME_MASK        (0x1F << REG_BUCK_VHPPA_DET_TIME_SHIFT)
#define REG_BUCK_VHPPA_DET_TIME(n)          BITFIELD_VAL(REG_BUCK_VHPPA_DET_TIME, n)

// REG_171
#define REG_BUCK_VHPPA_OSCP_FUNC_EN         (1 << 2)
#define REG_BUCK_VHPPA_OCP_EN_DR            (1 << 1)
#define REG_BUCK_VHPPA_OCP_EN_REG           (1 << 0)

// REG_172
#define REG_BUCK_VHPPA_HANDLE_SEL_PMU_OFF   (1 << 1)
#define REG_BUCK_VHPPA_HW_MODE              (1 << 0)

// REG_1C3
#define REG_OTP_OSCP_FUNC_EN                (1 << 2)

// REG_178
#define REG_CLK_RTC_SEL_XO                  (1 << 1)
#define RTC_TIME_LOAD                       (1 << 0)

// REG_197
#define REG_NOT_RESET_SHIFT                 9
#define REG_NOT_RESET_MASK                  (0x7F << REG_NOT_RESET_SHIFT)
#define REG_NOT_RESET(n)                    BITFIELD_VAL(REG_NOT_RESET, n)
#define REG_CLK_RAMP_BIAS_DIV_SHIFT         0
#define REG_CLK_RAMP_BIAS_DIV_MASK          (0x1F << REG_CLK_RAMP_BIAS_DIV_SHIFT)
#define REG_CLK_RAMP_BIAS_DIV(n)            BITFIELD_VAL(REG_CLK_RAMP_BIAS_DIV, n)

#define REG_NOT_RESET_CHIP_PWR_ON           (1 << 8)

// REG_1BE
#define ABORT_SOURCE_CLR                    (1 << 7)
#define PMU_LDO_ON_SOURCE_CLR               (1 << 6)
#define ABORT_SOURCE_SHIFT                  3
#define ABORT_SOURCE_MASK                   (0x7 << ABORT_SOURCE_SHIFT)
#define ABORT_SOURCE(n)                     BITFIELD_VAL(ABORT_SOURCE, n)
#define PMU_LDO_ON_SOURCE_SHIFT             0
#define PMU_LDO_ON_SOURCE_MASK              (0x7 << PMU_LDO_ON_SOURCE_SHIFT)
#define PMU_LDO_ON_SOURCE(n)                BITFIELD_VAL(PMU_LDO_ON_SOURCE, n)

// REG_164
#define SLEEP_AUTO_REFRESH_MSK              (1 << 13)
#define REG_REFRESH_MODE_EN                 (1 << 12)
#define REG_REFRESH_CYCLE_CNT_SHIFT         0
#define REG_REFRESH_CYCLE_CNT_MASK          (0xFFF << REG_REFRESH_CYCLE_CNT_SHIFT)
#define REG_REFRESH_CYCLE_CNT(n)            BITFIELD_VAL(REG_REFRESH_CYCLE_CNT, n)

// REG_174
#define REG_BUCK_VCORE_RAMP_EN              (1 << 6)

// REG_175
#define REG_BUCK_VANA_RAMP_EN               (1 << 6)

// REG_176
#define REG_BUCK_VHPPA_RAMP_EN              (1 << 6)

// REG_198
#define REG_RAMP_FAST_EN_DR                 (1 << 1)
#define REG_RAMP_FAST_EN                    (1 << 0)

// REG_021
#define REG_LP_MODE_RTC_DR                  (1 << 8)
#define REG_LP_MODE_RTC_SEL                 (1 << 7)
#define REG_LP_MODE_RTC                     (1 << 6)

// REG_11A
#define REG_LDO_VCORE_L1_BYPASS             (1 << 2)

// REG_195
#define REG_LDO_VDIG_CODEC_EN_DR            (1 << 5)
#define REG_LDO_VDIG_CODEC_EN               (1 << 4)
#define REG_LDO_VDIG_CODEC_BYPASS           (1 << 3)
#define REG_LDO_VDIG_CODEC_CAPLESS          (1 << 2)
#define REG_LDO_VDIG_CODEC_EN_ISENSE        (1 << 1)
#define REG_LDO_VDIG_CODEC_EN_TRAN_ENHANCE  (1 << 0)

/* PMU_MOD_CFG_VAL */
#define REG_LDO_VANA_PU_DR                  REG_PU_LDO_VANA_DR
#define REG_LDO_VANA_PU_REG                 REG_PU_LDO_VANA
#define REG_LDO_VANA_LP_EN_DR               LP_EN_VANA_LDO_DR
#define REG_LDO_VANA_LP_EN_REG              LP_EN_VANA_LDO_REG
#define REG_LDO_VANA_PU_DSLEEP              REG_PU_LDO_VANA_DSLEEP
#define REG_LDO_VANA_VBIT_DSLEEP_SHIFT      LDO_ANA_VBIT_DSLEEP_SHIFT
#define REG_LDO_VANA_VBIT_DSLEEP_MASK       LDO_ANA_VBIT_DSLEEP_MASK
#define REG_LDO_VANA_VBIT_NORMAL_SHIFT      LDO_ANA_VBIT_NORMAL_SHIFT
#define REG_LDO_VANA_VBIT_NORMAL_MASK       LDO_ANA_VBIT_NORMAL_MASK
#define REG_LDO_VANA_VBIT_RC_SHIFT          REG_LDO_ANA_VBIT_RC_SHIFT
#define REG_LDO_VANA_VBIT_RC_MASK           REG_LDO_ANA_VBIT_RC_MASK

#define REG_LDO_VSENSOR_PU_DR               PMU1809_REG_PU_LDO_VSENSOR_DR
#define REG_LDO_VSENSOR_PU_REG              PMU1809_REG_PU_LDO_VSENSOR
#define REG_LDO_VSENSOR_LP_EN_DR            PMU1809_REG_LP_EN_LDO_VSENSOR_DR
#define REG_LDO_VSENSOR_LP_EN_REG           PMU1809_REG_LP_EN_LDO_VSENSOR
#define REG_LDO_VSENSOR_PU_DSLEEP           PMU1809_REG_PU_LDO_VSENSOR_DSLEEP
// #define REG_LDO_VSENSOR_VBIT_DSLEEP_SHIFT      REG_LDO_VSENSOR_VBIT_DSLEEP_SHIFT
// #define REG_LDO_VSENSOR_VBIT_DSLEEP_MASK       REG_LDO_VSENSOR_VBIT_DSLEEP_MASK
// #define REG_LDO_VSENSOR_VBIT_NORMAL_SHIFT      REG_LDO_VSENSOR_VBIT_NORMAL_SHIFT
// #define REG_LDO_VSENSOR_VBIT_NORMAL_MASK       REG_LDO_VSENSOR_VBIT_NORMAL_MASK
// #define REG_LDO_VSENSOR_VBIT_RC_SHIFT          REG_LDO_VSENSOR_VBIT_RC_SHIFT
// #define REG_LDO_VSENSOR_VBIT_RC_MASK           REG_LDO_VSENSOR_VBIT_RC_MASK
#define MAX_LDO_VSENSOR_VBIT                (REG_LDO_VSENSOR_VBIT_NORMAL_MASK >> REG_LDO_VSENSOR_VBIT_NORMAL_SHIFT)

#define REG_LDO_VIO_PU_DR                   REG_PU_LDO_VIO_DR
#define REG_LDO_VIO_PU_REG                  REG_PU_LDO_VIO
#define REG_LDO_VIO_LP_EN_DR                LP_EN_VIO_LDO_DR
#define REG_LDO_VIO_LP_EN_REG               LP_EN_VIO_LDO_REG
#define REG_LDO_VIO_PU_DSLEEP               REG_PU_LDO_VIO_DSLEEP
#define REG_LDO_VIO_VBIT_DSLEEP_SHIFT       PMU1809_REG_LDO_VIO_VBIT_DSLEEP_SHIFT
#define REG_LDO_VIO_VBIT_DSLEEP_MASK        PMU1809_REG_LDO_VIO_VBIT_DSLEEP_MASK
#define REG_LDO_VIO_VBIT_NORMAL_SHIFT       PMU1809_REG_LDO_VIO_VBIT_NORMAL_SHIFT
#define REG_LDO_VIO_VBIT_NORMAL_MASK        PMU1809_REG_LDO_VIO_VBIT_NORMAL_MASK
// #define REG_LDO_VIO_VBIT_RC_SHIFT           REG_LDO_VIO_VBIT_RC_SHIFT
// #define REG_LDO_VIO_VBIT_RC_MASK            REG_LDO_VIO_VBIT_RC_MASK
#define MAX_LDO_VIO_VBIT                    (REG_LDO_VIO_VBIT_NORMAL_MASK >> REG_LDO_VIO_VBIT_NORMAL_SHIFT)

#define REG_LDO_VMEM_PU_DR                  REG_PU_LDO_VMEM_DR
#define REG_LDO_VMEM_PU_REG                 REG_PU_LDO_VMEM_REG
#define REG_LDO_VMEM_LP_EN_DR               LP_EN_VMEM_LDO_DR
#define REG_LDO_VMEM_LP_EN_REG              LP_EN_VMEM_LDO_REG
#define REG_LDO_VMEM_PU_DSLEEP              REG_PU_LDO_VMEM_DSLEEP
#define REG_LDO_VMEM_VBIT_DSLEEP_SHIFT      LDO_VMEM_VBIT_DSLEEP_SHIFT
#define REG_LDO_VMEM_VBIT_DSLEEP_MASK       LDO_VMEM_VBIT_DSLEEP_MASK
#define REG_LDO_VMEM_VBIT_NORMAL_SHIFT      LDO_VMEM_VBIT_NORMAL_SHIFT
#define REG_LDO_VMEM_VBIT_NORMAL_MASK       LDO_VMEM_VBIT_NORMAL_MASK
// #define REG_LDO_VMEM_VBIT_RC_SHIFT          REG_LDO_VMEM_VBIT_RC_SHIFT
// #define REG_LDO_VMEM_VBIT_RC_MASK           REG_LDO_VMEM_VBIT_RC_MASK

#define REG_LDO_VUSB_PU_DR                  PMU1809_PU_LDO_VUSB_DR
#define REG_LDO_VUSB_PU_REG                 PMU1809_PU_LDO_VUSB_REG
#define REG_LDO_VUSB_LP_EN_DR               PMU1809_LP_EN_VUSB_LDO_DR
#define REG_LDO_VUSB_LP_EN_REG              PMU1809_LP_EN_VUSB_LDO_REG
#define REG_LDO_VUSB_PU_DSLEEP              PMU1809_PU_LDO_VUSB_DSLEEP
#define REG_LDO_VUSB_VBIT_DSLEEP_SHIFT      PMU1809_LDO_VUSB_VBIT_DSLEEP_SHIFT
#define REG_LDO_VUSB_VBIT_DSLEEP_MASK       PMU1809_LDO_VUSB_VBIT_DSLEEP_MASK
#define REG_LDO_VUSB_VBIT_NORMAL_SHIFT      PMU1809_LDO_VUSB_VBIT_NORMAL_SHIFT
#define REG_LDO_VUSB_VBIT_NORMAL_MASK       PMU1809_LDO_VUSB_VBIT_NORMAL_MASK
// #define REG_LDO_VUSB_VBIT_RC_SHIFT          REG_LDO_VUSB_VBIT_RC_SHIFT
// #define REG_LDO_VUSB_VBIT_RC_MASK           REG_LDO_VUSB_VBIT_RC_MASK
#define MAX_LDO_VUSB_VBIT                   (REG_LDO_VUSB_VBIT_NORMAL_MASK >> REG_LDO_VUSB_VBIT_NORMAL_SHIFT)

#define REG_LDO_VBAT2VCORE_PU_DR             REG_PU_VBAT2VCORE_LDO_DR
#define REG_LDO_VBAT2VCORE_PU_REG            REG_PU_VBAT2VCORE_LDO
#define REG_LDO_VBAT2VCORE_LP_EN_DR          LP_EN_VBAT2VCORE_LDO_DR
#define REG_LDO_VBAT2VCORE_LP_EN_REG         LP_EN_VBAT2VCORE_LDO
#define REG_LDO_VBAT2VCORE_PU_DSLEEP         0 // Real bit is in REG_101 -- but we never change the default value
#define REG_LDO_VBAT2VCORE_VBIT_DSLEEP_SHIFT LDO_VBAT2VCORE_VBIT_DSLEEP_SHIFT
#define REG_LDO_VBAT2VCORE_VBIT_DSLEEP_MASK  LDO_VBAT2VCORE_VBIT_DSLEEP_MASK
#define REG_LDO_VBAT2VCORE_VBIT_NORMAL_SHIFT LDO_VBAT2VCORE_VBIT_NORMAL_SHIFT
#define REG_LDO_VBAT2VCORE_VBIT_NORMAL_MASK  LDO_VBAT2VCORE_VBIT_NORMAL_MASK
// #define REG_LDO_VBAT2VCORE_VBIT_RC_SHIFT          REG_LDO_VBAT2VCORE_VBIT_RC_SHIFT
// #define REG_LDO_VBAT2VCORE_VBIT_RC_MASK           REG_LDO_VBAT2VCORE_VBIT_RC
#define MAX_LDO_VBAT2VCORE_VBIT              (REG_LDO_VBAT2VCORE_VBIT_NORMAL_MASK >> REG_LDO_VBAT2VCORE_VBIT_NORMAL_SHIFT)

#define REG_LDO_VCORE_L_PU_DR               REG_PU_LDO_VCORE_L1_DR
#define REG_LDO_VCORE_L_PU_REG              REG_PU_LDO_VCORE_L1
#define REG_LDO_VCORE_L_LP_EN_DR            REG_LP_EN_LDO_VCORE_L1_DR
#define REG_LDO_VCORE_L_LP_EN_REG           REG_LP_EN_LDO_VCORE_L1
#define REG_LDO_VCORE_L_PU_DSLEEP           REG_PU_LDO_VCORE_L1_DSLEEP
#define REG_LDO_VCORE_L_VBIT_DSLEEP_SHIFT   REG_LDO_VCORE_L1_VBIT_DSLEEP_SHIFT
#define REG_LDO_VCORE_L_VBIT_DSLEEP_MASK    REG_LDO_VCORE_L1_VBIT_DSLEEP_MASK
#define REG_LDO_VCORE_L_VBIT_NORMAL_SHIFT   REG_LDO_VCORE_L1_VBIT_NORMAL_SHIFT
#define REG_LDO_VCORE_L_VBIT_NORMAL_MASK    REG_LDO_VCORE_L1_VBIT_NORMAL_MASK
#define REG_LDO_VCORE_L_VBIT_RC_SHIFT       REG_LDO_VCORE_L1_VBIT_RC_SHIFT
#define REG_LDO_VCORE_L_VBIT_RC_MASK        REG_LDO_VCORE_L1_VBIT_RC_MASK
#define MAX_LDO_VCORE_L_VBIT                (REG_LDO_VCORE_L_VBIT_NORMAL_MASK >> REG_LDO_VCORE_L_VBIT_NORMAL_SHIFT)
/* PMU_MOD_CFG_VAL END */

/* EXTANA_REG END */
// REG_012
#define SOFT_RESETN_CAPSENSOR_REG           (1 << 15)
#define SOFT_RESETN_CAPSENSOR               (1 << 14)

// REG_377
#define REG_I2S_TX_EN_33_LV                 (1 << 6)
/* EXTANA_REG END */

#ifdef __cplusplus
}
#endif

#endif

