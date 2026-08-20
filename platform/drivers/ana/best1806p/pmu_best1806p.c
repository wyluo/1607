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
#include "pmu.h"
#include "analog.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_aud.h"
#include "hal_chipid.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "reg_pmu_best1806p.h"

#define PMU_LED_VIA_PWM

#define PMU_DCDC_HW_RAMP_STEP           8
#define PMU_LDO_PU_STABLE_TIME_US       1800
#define PMU_DCDC_PU_STABLE_TIME_US      1000
#define PMU_BIG_BG_STABLE_TIME_US       200
#define PMU_PSC_STABLE_TIME_US          160
#define PMU_VANA_STABLE_TIME_US         10

#define PMU_RAMP_CTRL_MASKED            ((PMU_RAMP_MAP_VCLASSD - 1) | PMU_RAMP_MAP_VCORE_L)

// External 32.768KHz stable time(ms)
#define PMU_EXT_32K_STABLE_TIME         300
#define PMU_EXT_32K_CLK_OUT_STABLE_TIME 1
#define PMU_CLK_SWITCH_STABLE_TIME      1
#define PMU_EXT_32K_CAPBIT_DEFAULT      0xEB

#define PMU_VMEM_1_95V                  0x10
#define PMU_VMEM_1_9V                   0xF
#define PMU_VMEM_1_8V                   0xC
#define PMU_VMEM_1_75V                  0xB
#define PMU_VMEM_1_7V                   0xA
#define PMU_VMEM_1_65V                  0x9
#define PMU_VMEM_1_6V                   0x8
#define PMU_VMEM_DEFAULT                0xC

#define PMU_DCDC_HPPA_2_1V              0xC8
#define PMU_DCDC_HPPA_2_0V              0xBB
#define PMU_DCDC_HPPA_1_95V             0xB4
#define PMU_DCDC_HPPA_1_9V              0xAE
#define PMU_DCDC_HPPA_1_8V              0xA0
#define PMU_DCDC_HPPA_1_75V             0x9A
#define PMU_DCDC_HPPA_1_725V            0x96
#define PMU_DCDC_HPPA_1_7V              0x93
#define PMU_DCDC_HPPA_1_65V             0x8C
#define PMU_DCDC_HPPA_1_6V              0x86
#define PMU_DCDC_HPPA_1_55V             0x7F
#define PMU_DCDC_HPPA_1_5V              0x78
#define PMU_DCDC_HPPA_1_45V             0x72
#define PMU_DCDC_HPPA_1_4V              0x6B
#define PMU_DCDC_HPPA_1_35V             0x64

#define PMU_LDO_ANA_1_25V               0x7
#define PMU_LDO_ANA_1_2V                0x6
#define PMU_LDO_ANA_1_15V               0x5
#define PMU_LDO_ANA_1_1V                0x4 // default
#define PMU_LDO_ANA_1_0V                0x2
#define PMU_LDO_ANA_0_9V                0x0

// 3.75mV/step
#define PMU_DCDC_ANA_1_3V               0xBB
#define PMU_DCDC_ANA_1_25V              0xAE
#define PMU_DCDC_ANA_1_2V               0xA0
#define PMU_DCDC_ANA_1_15V              0x92
#define PMU_DCDC_ANA_1_1V               0x84
#define PMU_DCDC_ANA_1_05V              0x76
#define PMU_DCDC_ANA_1_0V               0x68
#define PMU_DCDC_ANA_0_97V              0x61
#define PMU_DCDC_ANA_0_95V              0x5C
#define PMU_DCDC_ANA_0_9V               0x4F

/* 0.3V + 0.02V * Vbit */
#define PMU_VDIG_1_02V                  0x24
#define PMU_VDIG_1_0V                   0x23
#define PMU_VDIG_0_98V                  0x22
#define PMU_VDIG_0_96V                  0x21
#define PMU_VDIG_0_94V                  0x20
#define PMU_VDIG_0_92V                  0x1F
#define PMU_VDIG_0_9V                   0x1E
#define PMU_VDIG_0_88V                  0x1D
#define PMU_VDIG_0_86V                  0x1C
#define PMU_VDIG_0_84V                  0x1B
#define PMU_VDIG_0_82V                  0x1A
#define PMU_VDIG_0_8V                   0x19
#define PMU_VDIG_0_78V                  0x18
#define PMU_VDIG_0_76V                  0x17
#define PMU_VDIG_0_74V                  0x16
#define PMU_VDIG_0_72V                  0x15
#define PMU_VDIG_0_7V                   0x14
#define PMU_VDIG_0_68V                  0x13
#define PMU_VDIG_0_66V                  0x12
#define PMU_VDIG_0_64V                  0x11
#define PMU_VDIG_0_62V                  0x10
#define PMU_VDIG_0_6V                   0xF
#define PMU_VDIG_0_58V                  0xE
#define PMU_VDIG_0_56V                  0xD
#define PMU_VDIG_0_54V                  0xC
#define PMU_VDIG_0_52V                  0xB
#define PMU_VDIG_0_5V                   0xA
#define PMU_VDIG_DEFAULT                0x19

#define PMU_DCDC_DIG_0_95V              0xAD
#define PMU_DCDC_DIG_0_9V               0x9F
#define PMU_DCDC_DIG_0_89V              0x9D
#define PMU_DCDC_DIG_0_87V              0x97
#define PMU_DCDC_DIG_0_86V              0x94
#define PMU_DCDC_DIG_0_85V              0x91
#define PMU_DCDC_DIG_0_84V              0x8E
#define PMU_DCDC_DIG_0_83V              0x8C
#define PMU_DCDC_DIG_0_82V              0x89
#define PMU_DCDC_DIG_0_8V               0x83
#define PMU_DCDC_DIG_0_79V              0x80
#define PMU_DCDC_DIG_0_775V             0x7C
#define PMU_DCDC_DIG_0_77V              0x7A
#define PMU_DCDC_DIG_0_76V              0x78
#define PMU_DCDC_DIG_0_75V              0x75
#define PMU_DCDC_DIG_0_74V              0x73
#define PMU_DCDC_DIG_0_73V              0x70
#define PMU_DCDC_DIG_0_725V             0x6E
#define PMU_DCDC_DIG_0_72V              0x6D
#define PMU_DCDC_DIG_0_71V              0x6B
#define PMU_DCDC_DIG_0_7V               0x68
#define PMU_DCDC_DIG_0_68V              0x63
#define PMU_DCDC_DIG_0_675V             0x61
#define PMU_DCDC_DIG_0_65V              0x5A
#define PMU_DCDC_DIG_0_625V             0x53
#define PMU_DCDC_DIG_0_6V               0x4C
#define PMU_DCDC_DIG_0_575V             0x45
#define PMU_DCDC_DIG_0_55V              0x3E
#define PMU_DCDC_DIG_DEFAULT            0x84

#define PMU_EXT_DIG_L_0_9V              0xCE
#define PMU_EXT_DIG_L_0_875V            0xC5
#define PMU_EXT_DIG_L_0_85V             0xBC
#define PMU_EXT_DIG_L_0_825V            0xB4
#define PMU_EXT_DIG_L_0_8V              0xAB
#define PMU_EXT_DIG_L_0_775V            0xA3
#define PMU_EXT_DIG_L_0_77V             0xA1
#define PMU_EXT_DIG_L_0_75V             0x9A
#define PMU_EXT_DIG_L_0_725V            0x91
#define PMU_EXT_DIG_L_0_7V              0x89
#define PMU_EXT_DIG_L_0_68V             0x82
#define PMU_EXT_DIG_L_0_675V            0x80
#define PMU_EXT_DIG_L_0_65V             0x77
#define PMU_EXT_DIG_L_0_63V             0x71
#define PMU_EXT_DIG_L_0_625V            0x6F
#define PMU_EXT_DIG_L_0_6V              0x66
#define PMU_EXT_DIG_L_0_58V             0x60
#define PMU_EXT_DIG_L_0_575V            0x5E
#define PMU_EXT_DIG_L_0_55V             0x55
#define PMU_EXT_DIG_L_0_525V            0x4C
#define PMU_EXT_DIG_L_0_5V              0x44
#define PMU_EXT_DIG_L_DEFAULT           0x96

// Target 3.3V
// Step 4.7mV
// The voltage corresponding to the step from 0xFF to 0x100 is 50 mV.
#define PMU_USB_3_4V                    0x1C5
#define PMU_USB_3_3V                    0x1B0
#define PMU_USB_3_2V                    0x19B
#define PMU_USB_3_1V                    0x185
#define PMU_USB_3_0V                    0x170
#define PMU_USB_2_9V                    0x15B
#define PMU_USB_2_8V                    0x146
#define PMU_USB_2_7V                    0x130
#define PMU_USB_2_6V                    0x11B
#define PMU_USB_2_5V                    0x106
#define PMU_USB_2_4V                    (0xF1 - 9)
#define PMU_USB_2_3V                    (0xDB - 9)
#define PMU_USB_2_2V                    (0xC6 - 9)
#define PMU_USB_2_1V                    (0xB1 - 9)
#define PMU_USB_2_0V                    (0x9B - 9)
#define PMU_USB_1_9V                    (0x86 - 9)
#define PMU_USB_1_8V                    (0x71 - 9)
#define PMU_USB_1_7V                    (0x5C - 9)

#define PMU_IO_3_3V                     0x1B6
#define PMU_IO_3_2V                     0x1A0
#define PMU_IO_3_1V                     0x18A
#define PMU_IO_3_0V                     0x174
#define PMU_IO_2_9V                     0x15F
#define PMU_IO_2_8V                     0x14A
#define PMU_IO_2_7V                     0x135
#define PMU_IO_2_6V                     0x120
#define PMU_IO_2_5V                     0x10B
#define PMU_IO_2_4V                     0xF6
#define PMU_IO_2_3V                     0xE1
#define PMU_IO_2_2V                     0xCC
#define PMU_IO_2_1V                     0xB7
#define PMU_IO_2_0V                     0xA2
#define PMU_IO_1_9V                     0x8D
#define PMU_IO_1_8V                     0x78
#define PMU_IO_1_7V                     0x63

// Target 1.8V
// Step 4.7mV
// The voltage corresponding to the step from 0xFF to 0x100 is 50 mV.
#define PMU_SENSOR_3_3V                 (0x1BC - 9)
#define PMU_SENSOR_3_2V                 (0x1A7 - 9)
#define PMU_SENSOR_3_1V                 (0x192 - 9)
#define PMU_SENSOR_3_0V                 (0x17C - 9)
#define PMU_SENSOR_2_9V                 (0x167 - 9)
#define PMU_SENSOR_2_8V                 (0x152 - 9)
#define PMU_SENSOR_2_7V                 (0x13C - 9)
#define PMU_SENSOR_2_6V                 (0x127 - 9)
#define PMU_SENSOR_2_5V                 (0x112 - 9)
#define PMU_SENSOR_2_4V                 0xFD
#define PMU_SENSOR_2_3V                 0xE7
#define PMU_SENSOR_2_2V                 0xD2
#define PMU_SENSOR_2_1V                 0xBD
#define PMU_SENSOR_2_0V                 0xA8
#define PMU_SENSOR_1_9V                 0x92
#define PMU_SENSOR_1_8V                 0x7D
#define PMU_SENSOR_1_7V                 0x68

#define PMU_VMIC_3_3V                   0x3F
#define PMU_VMIC_2_6V                   0x2E
#define PMU_VMIC_2_0V                   0x1A
#define PMU_VMIC_1_6V                   0xC
#define PMU_VMIC_VBIT_MAX               0x3F

#define PMU_VMIC_RES_3_3V               0xF

#define PMU_BUCK_VEXT_1_9V              0xA8
#define PMU_BUCK_VEXT_1_8V              0x9A
#define PMU_BUCK_VEXT_1_7V              0x8F
#define PMU_BUCK_VEXT_1_6V              0x81
#define PMU_BUCK_VEXT_1_5V              0x74
#define PMU_BUCK_VEXT_1_4V              0x67
#define PMU_BUCK_VEXT_1_35V             0x60
#define PMU_BUCK_VEXT_1_3V              0x59
#define PMU_BUCK_VEXT_1_2V              0xE2
#define PMU_BUCK_VEXT_1_1V              0xC9
#define PMU_BUCK_VEXT_1_0V              0xB0
#define PMU_BUCK_VEXT_0_9V              0x97
#define PMU_BUCK_VEXT_0_8V              0x7E
#define PMU_BUCK_VEXT_0_7V              0x65

// 3.85mV
#define PMU_LDO_VEXT2_1_12V             0x86
#define PMU_LDO_VEXT2_1_1V              0x81
#define PMU_LDO_VEXT2_1_0V              0x67
#define PMU_LDO_VEXT2_0_9V              0x4D

#define PMU_LDO_VRTC_1_1V               0x7
#define PMU_LDO_VRTC_1_0V               0x5
#define PMU_LDO_VRTC_0_95V              0x4
#define PMU_LDO_VRTC_0_85V              0x2

#define PMU_LDO_VSRAM_1_1V              0x19
#define PMU_LDO_VSRAM_1_0V              0x14

#define PMU_LDO_VDIG_CODEC_0_93V        0x10
#define PMU_LDO_VDIG_CODEC_0_91V        0xF

#ifdef MTEST_ENABLED
#define PMU_LDO_VDIG_CODEC_ACT_VOLT     PMU_LDO_VDIG_CODEC_0_91V
#define PMU_LDO_VRTC_ACT_VOLT           PMU_LDO_VRTC_0_95V
#else
#define PMU_LDO_VDIG_CODEC_ACT_VOLT     PMU_LDO_VDIG_CODEC_0_93V
#define PMU_LDO_VRTC_ACT_VOLT           PMU_LDO_VRTC_1_0V
#endif

enum PMU_PSC_ANA_INTF_USER_T {
    PMU_PSC_ANA_INTF_USER_CODEC         = (1 << 0),
    PMU_PSC_ANA_INTF_USER_MIP           = (1 << 1),
};

struct PMU_MODULE_CFG_T {
    unsigned short pu_dr;
    unsigned short pu;
    unsigned short lp_en_dr;
    unsigned short lp_en;
    unsigned short pu_dsleep;
    unsigned short vbit_dsleep_mask;
    unsigned short vbit_dsleep_shift;
    unsigned short vbit_normal_mask;
    unsigned short vbit_normal_shift;
    unsigned short vbit_rc_mask;
    unsigned short vbit_rc_shift;
};

#define PMU_MOD_CFG_VAL(m)              { \
    REG_LDO_V##m##_PU_DR, REG_LDO_V##m##_PU_REG, \
    REG_LDO_V##m##_LP_EN_DR, REG_LDO_V##m##_LP_EN_REG, \
    REG_LDO_V##m##_PU_DSLEEP, \
    REG_LDO_V##m##_VBIT_DSLEEP_MASK, REG_LDO_V##m##_VBIT_DSLEEP_SHIFT, \
    REG_LDO_V##m##_VBIT_NORMAL_MASK, REG_LDO_V##m##_VBIT_NORMAL_SHIFT, \
    REG_LDO_V##m##_VBIT_RC_MASK, REG_LDO_V##m##_VBIT_RC_SHIFT }

static const struct PMU_MODULE_CFG_T pmu_module_cfg[PMU_MODULE_QTY] = {
    PMU_MOD_CFG_VAL(ANA),
    PMU_MOD_CFG_VAL(SENSOR),
    PMU_MOD_CFG_VAL(IO),
    PMU_MOD_CFG_VAL(MEM),
    PMU_MOD_CFG_VAL(USB),
    PMU_MOD_CFG_VAL(BAT2VCORE),
    PMU_MOD_CFG_VAL(CORE_L),
};

static uint16_t BOOT_BSS_LOC vcodec_mv;

static uint16_t BOOT_BSS_LOC vana_mv;

static uint16_t BOOT_BSS_LOC vext_mv;

static enum HAL_CHIP_METAL_ID_T BOOT_BSS_LOC pmu_metal_id;

static const bool vio_pulldown =
#ifdef NO_VIO_PULLDOWN
    false;
#else
    true;
#endif

static const bool vusb_pulldown =
#ifdef NO_VUSB_PULLDOWN
    false;
#else
    true;
#endif

static const bool vsensor_pulldown =
#ifdef NO_VSENSOR_PULLDOWN
    false;
#else
    true;
#endif

#ifdef PMU_FORCE_LP_MODE
static enum PMU_BIG_BANDGAP_USER_T big_bandgap_user_map;
static void pmu_ext_module_force_lp_config(void);
#endif

static PMU_CHARGER_IRQ_HANDLER_T charger_irq_handler;

static PMU_IRQ_UNIFIED_HANDLER_T pmu_irq_hdlrs[PMU_IRQ_TYPE_QTY];

static HAL_GPIO_PIN_IRQ_HANDLER pmu_gpio_irq_handler[HAL_GPIO_PIN_PMU_P5_0 - HAL_GPIO_PIN_PMU_P0_0];

static enum HAL_GPIO_BOTH_EDGE_IRQ_TYPE_T pmu_gpio_both_edge_irq_type[HAL_GPIO_PIN_PMU_P5_0 - HAL_GPIO_PIN_PMU_P0_0];

static uint8_t pmu_ana_intf_user_map;

static uint16_t BOOT_TEXT_SRAM_LOC pmu_ext_ldo_dig_mv_to_val(uint16_t mv)
{
    switch (mv) {
        case 950:
            return PMU_VDIG_0_96V;
        case 900:
            return PMU_VDIG_0_9V;
        case 890:
            return PMU_VDIG_0_9V;
        case 870:
            return PMU_VDIG_0_88V;
        case 850:
            return PMU_VDIG_0_86V;
        case 840:
            return PMU_VDIG_0_84V;
        case 820:
            return PMU_VDIG_0_82V;
        case 800:
            return PMU_VDIG_0_8V;
        case 790:
            return PMU_VDIG_0_8V;
        case 780:
        case 775:
        case 770:
            return PMU_VDIG_0_78V;
        case 750:
            return PMU_VDIG_0_76V;
        case 740:
        case 730:
        case 725:
            return PMU_VDIG_0_74V;
        case 720:
            return PMU_VDIG_0_72V;
        case 700:
            return PMU_VDIG_0_7V;
        case 680:
        case 675:
            return PMU_VDIG_0_68V;
        case 650:
            return PMU_VDIG_0_66V;
        case 625:
            return PMU_VDIG_0_64V;
        case 600:
            return PMU_VDIG_0_6V;
        case 575:
            return PMU_VDIG_0_58V;
        case 550:
            return PMU_VDIG_0_56V;
        default:
            ASSERT(false, "%s: Invalid volt! mv=%d", __func__, mv);
    }
}

static uint16_t BOOT_TEXT_SRAM_LOC pmu_ext_dcdc_dig_mv_to_val(uint16_t mv)
{
    switch (mv) {
        case 950:
            return PMU_DCDC_DIG_0_95V;
        case 900:
            return PMU_DCDC_DIG_0_9V;
        case 890:
            return PMU_DCDC_DIG_0_89V;
        case 870:
            return PMU_DCDC_DIG_0_87V;
        case 860:
            return PMU_DCDC_DIG_0_86V;
        case 850:
            return PMU_DCDC_DIG_0_85V;
        case 840:
            return PMU_DCDC_DIG_0_84V;
        case 830:
            return PMU_DCDC_DIG_0_83V;
        case 820:
            return PMU_DCDC_DIG_0_82V;
        case 800:
            return PMU_DCDC_DIG_0_8V;
        case 790:
            return PMU_DCDC_DIG_0_79V;
        case 775:
            return PMU_DCDC_DIG_0_775V;
        case 770:
            return PMU_DCDC_DIG_0_77V;
        case 760:
            return PMU_DCDC_DIG_0_76V;
        case 750:
            return PMU_DCDC_DIG_0_75V;
        case 740:
            return PMU_DCDC_DIG_0_74V;
        case 730:
            return PMU_DCDC_DIG_0_73V;
        case 725:
            return PMU_DCDC_DIG_0_725V;
        case 720:
            return PMU_DCDC_DIG_0_72V;
        case 710:
            return PMU_DCDC_DIG_0_71V;
        case 700:
            return PMU_DCDC_DIG_0_7V;
        case 680:
            return PMU_DCDC_DIG_0_68V;
        case 675:
            return PMU_DCDC_DIG_0_675V;
        case 650:
            return PMU_DCDC_DIG_0_65V;
        case 625:
            return PMU_DCDC_DIG_0_625V;
        case 600:
            return PMU_DCDC_DIG_0_6V;
        case 575:
            return PMU_DCDC_DIG_0_575V;
        case 550:
            return PMU_DCDC_DIG_0_55V;
        default:
            ASSERT(false, "%s: Invalid volt! mv=%d", __func__, mv);
    }
}

static uint16_t BOOT_TEXT_SRAM_LOC pmu_ext_logic_mv_to_val(uint16_t mv)
{
    switch (mv) {
        case 900:
            return PMU_EXT_DIG_L_0_9V;
        case 875:
            return PMU_EXT_DIG_L_0_875V;
        case 850:
            return PMU_EXT_DIG_L_0_85V;
        case 825:
            return PMU_EXT_DIG_L_0_825V;
        case 800:
            return PMU_EXT_DIG_L_0_8V;
        case 775:
            return PMU_EXT_DIG_L_0_775V;
        case 770:
            return PMU_EXT_DIG_L_0_77V;
        case 750:
            return PMU_EXT_DIG_L_0_75V;
        case 725:
            return PMU_EXT_DIG_L_0_725V;
        case 700:
            return PMU_EXT_DIG_L_0_7V;
        case 680:
            return PMU_EXT_DIG_L_0_68V;
        case 675:
            return PMU_EXT_DIG_L_0_675V;
        case 650:
            return PMU_EXT_DIG_L_0_65V;
        case 630:
            return PMU_EXT_DIG_L_0_63V;
        case 625:
            return PMU_EXT_DIG_L_0_625V;
        case 600:
            return PMU_EXT_DIG_L_0_6V;
        case 580:
            return PMU_EXT_DIG_L_0_58V;
        case 575:
            return PMU_EXT_DIG_L_0_575V;
        case 550:
            return PMU_EXT_DIG_L_0_55V;
        case 525:
            return PMU_EXT_DIG_L_0_525V;
        case 500:
            return PMU_EXT_DIG_L_0_5V;
        default:
            ASSERT(false, "%s: Invalid volt! mv=%d", __func__, mv);
    }
}

static uint16_t BOOT_TEXT_FLASH_LOC pmu_ext_dcdc_ana_mv_to_val(uint16_t mv)
{
    uint16_t val;

    if (mv == 1300) {
        val = PMU_DCDC_ANA_1_3V;
    } else if (mv == 1250) {
        val = PMU_DCDC_ANA_1_25V;
    } else if (mv == 1200) {
        val = PMU_DCDC_ANA_1_2V;
    } else if (mv == 1100) {
        val = PMU_DCDC_ANA_1_1V;
    } else if (mv == 1000) {
        val = PMU_DCDC_ANA_1_0V;
    } else if (mv == 970) {
        val = PMU_DCDC_ANA_0_97V;
    } else if (mv == 950) {
        val = PMU_DCDC_ANA_0_95V;
    } else if (mv == 900) {
        val = PMU_DCDC_ANA_0_9V;
    } else {
        val = PMU_DCDC_ANA_1_15V;
    }

    return val;
}

static uint16_t pmu_ext_vhppa_mv_to_val(bool ldo, uint16_t mv)
{
    uint16_t val;

    if (ldo) {
        if (mv == 1600) {
            val = PMU_VMEM_1_6V;
        } else if (mv == 1650) {
            val = PMU_VMEM_1_65V;
        } else if (mv == 1700) {
            val = PMU_VMEM_1_7V;
        } else if (mv == 1750) {
            val = PMU_VMEM_1_75V;
        } else if (mv == 1900) {
            val = PMU_VMEM_1_9V;
        } else if (mv >= 1950) {
            val = PMU_VMEM_1_95V;
        } else {
            val = PMU_VMEM_1_8V;
        }
    } else {
        if (mv == 1600) {
            val = PMU_DCDC_HPPA_1_6V;
        } else if (mv == 1650) {
            val = PMU_DCDC_HPPA_1_65V;
        } else if (mv == 1700) {
            val = PMU_DCDC_HPPA_1_7V;
        } else if (mv == 1750) {
            val = PMU_DCDC_HPPA_1_75V;
        } else if (mv == 1900) {
            val = PMU_DCDC_HPPA_1_9V;
        } else if (mv >= 1950) {
            val = PMU_DCDC_HPPA_1_95V;
        } else {
            val = PMU_DCDC_HPPA_1_8V;
        }
    }

    return val;
}

static uint16_t pmu_ext_vusb_mv_to_val(uint16_t mv)
{
    uint16_t val = 0;

    if (mv == 3400) {
        val = PMU_USB_3_4V;
    } else if (mv == 3300) {
        val = PMU_USB_3_3V;
    } else if (mv == 3200) {
        val = PMU_USB_3_2V;
    } else if (mv == 3100) {
        val = PMU_USB_3_1V;
    } else if (mv == 3000) {
        val = PMU_USB_3_0V;
    } else if (mv == 2900) {
        val = PMU_USB_2_9V;
    } else if (mv == 2800) {
        val = PMU_USB_2_8V;
    } else if (mv == 2700) {
        val = PMU_USB_2_7V;
    } else if (mv == 2600) {
        val = PMU_USB_2_6V;
    } else if (mv == 2500) {
        val = PMU_USB_2_5V;
    } else if (mv == 2400) {
        val = PMU_USB_2_4V;
    } else if (mv == 2300) {
        val = PMU_USB_2_3V;
    } else if (mv == 2200) {
        val = PMU_USB_2_2V;
    } else if (mv == 2100) {
        val = PMU_USB_2_1V;
    } else if (mv == 2000) {
        val = PMU_USB_2_0V;
    } else if (mv == 1900) {
        val = PMU_USB_1_9V;
    } else if (mv == 1800) {
        val = PMU_USB_1_8V;
    } else if (mv == 1700) {
        val = PMU_USB_1_7V;
    } else {
        ASSERT(false, "%s: Invalid volt, mv=%d", __func__, mv);
    }

    return val;
}

static uint16_t pmu_ext_vio_mv_to_val(uint16_t mv)
{
    uint16_t val = 0;

    if (mv == 3300) {
        val = PMU_IO_3_3V;
    } else if (mv == 3200) {
        val = PMU_IO_3_2V;
    } else if (mv == 3100) {
        val = PMU_IO_3_1V;
    } else if (mv == 3000) {
        val = PMU_IO_3_0V;
    } else if (mv == 2900) {
        val = PMU_IO_2_9V;
    } else if (mv == 2800) {
        val = PMU_IO_2_8V;
    } else if (mv == 2700) {
        val = PMU_IO_2_7V;
    } else if (mv == 2600) {
        val = PMU_IO_2_6V;
    } else if (mv == 2500) {
        val = PMU_IO_2_5V;
    } else if (mv == 2400) {
        val = PMU_IO_2_4V;
    } else if (mv == 2300) {
        val = PMU_IO_2_3V;
    } else if (mv == 2200) {
        val = PMU_IO_2_2V;
    } else if (mv == 2100) {
        val = PMU_IO_2_1V;
    } else if (mv == 2000) {
        val = PMU_IO_2_0V;
    } else if (mv == 1900) {
        val = PMU_IO_1_9V;
    } else if (mv == 1800) {
        val = PMU_IO_1_8V;
    } else if (mv == 1700) {
        val = PMU_IO_1_7V;
    } else {
        ASSERT(false, "%s: Invalid volt, mv=%d", __func__, mv);
    }

    return val;
}

static uint16_t pmu_ext_vsensor_mv_to_val(uint16_t mv)
{
    uint16_t val = 0;

    if (mv == 3300) {
        val = PMU_SENSOR_3_3V;
    } else if (mv == 3200) {
        val = PMU_SENSOR_3_2V;
    } else if (mv == 3100) {
        val = PMU_SENSOR_3_1V;
    } else if (mv == 3000) {
        val = PMU_SENSOR_3_0V;
    } else if (mv == 2900) {
        val = PMU_SENSOR_2_9V;
    } else if (mv == 2800) {
        val = PMU_SENSOR_2_8V;
    } else if (mv == 2700) {
        val = PMU_SENSOR_2_7V;
    } else if (mv == 2600) {
        val = PMU_SENSOR_2_6V;
    } else if (mv == 2500) {
        val = PMU_SENSOR_2_5V;
    } else if (mv == 2400) {
        val = PMU_SENSOR_2_4V;
    } else if (mv == 2300) {
        val = PMU_SENSOR_2_3V;
    } else if (mv == 2200) {
        val = PMU_SENSOR_2_2V;
    } else if (mv == 2100) {
        val = PMU_SENSOR_2_1V;
    } else if (mv == 2000) {
        val = PMU_SENSOR_2_0V;
    } else if (mv == 1900) {
        val = PMU_SENSOR_1_9V;
    } else if (mv == 1800) {
        val = PMU_SENSOR_1_8V;
    } else if (mv == 1700) {
        val = PMU_SENSOR_1_7V;
    } else {
        ASSERT(false, "%s: Invalid volt, mv=%d", __func__, mv);
    }

    return val;
}

static uint16_t pmu_ext_buck_vext_mv_to_val(uint16_t mv)
{
    uint16_t val = 0;

    if (mv == 1900) {
        val = PMU_BUCK_VEXT_1_9V;
    } else if (mv == 1800) {
        val = PMU_BUCK_VEXT_1_8V;
    } else if (mv == 1700) {
        val = PMU_BUCK_VEXT_1_7V;
    } else if (mv == 1600) {
        val = PMU_BUCK_VEXT_1_6V;
    } else if (mv == 1500) {
        val = PMU_BUCK_VEXT_1_5V;
    } else if (mv == 1400) {
        val = PMU_BUCK_VEXT_1_4V;
    } else if (mv == 1350) {
        val = PMU_BUCK_VEXT_1_35V;
    } else if (mv == 1300) {
        val = PMU_BUCK_VEXT_1_3V;
    } else if (mv == 1200) {
        val = PMU_BUCK_VEXT_1_2V;
    } else if (mv == 1100) {
        val = PMU_BUCK_VEXT_1_1V;
    } else if (mv == 1000) {
        val = PMU_BUCK_VEXT_1_0V;
    } else if (mv == 900) {
        val = PMU_BUCK_VEXT_0_9V;
    } else if (mv == 800) {
        val = PMU_BUCK_VEXT_0_8V;
    } else if (mv == 700) {
        val = PMU_BUCK_VEXT_0_7V;
    } else {
        ASSERT(false, "%s: Invalid volt, mv=%d", __func__, mv);
    }

    return val;
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_boot_cause_init(enum PMU_BOOT_CAUSE_T *cause, bool *first_pwr_up)
{
    uint16_t val;
    uint16_t val_reason;

    if (*cause == PMU_BOOT_CAUSE_NULL) {
        pmu_read(PMU1809_REG_BOOT_SOURCE, &val);
        val_reason = GET_BITFIELD(val, ABORT_SOURCE);
        if (val_reason) {
            if (val_reason == 1) {
                *cause = PMU_BOOT_CAUSE_PMU_WDT;
            } else if (val_reason == 2) {
                *cause = PMU_BOOT_CAUSE_LONG_PRESS;
            } else if (val_reason == 3) {
                *cause = PMU_BOOT_CAUSE_VCHG_COMMAND;
            } else if (val_reason == 4) {
                *cause = PMU_BOOT_CAUSE_RESET_KEY;
            }
        } else {
            val_reason = GET_BITFIELD(val, PMU_LDO_ON_SOURCE);
            if (val_reason == 1) {
                *cause = PMU_BOOT_CAUSE_POWER_KEY;
            } else if (val_reason == 2) {
                *cause = PMU_BOOT_CAUSE_RTC;
            } else if (val_reason == 3) {
                *cause = PMU_BOOT_CAUSE_AC_IN;
            } else if (val_reason == 4) {
                *cause = PMU_BOOT_CAUSE_AC_OUT;
            }
        }
#if !(defined(OTA_BOOT_IMAGE) || defined(ARM_CMSE))
        val = ABORT_SOURCE_CLR | PMU_LDO_ON_SOURCE_CLR;
        pmu_write(PMU1809_REG_BOOT_SOURCE, val);
        hal_sys_timer_delay(1);
        pmu_write(PMU1809_REG_BOOT_SOURCE, val);
#endif
    }

    pmu_read(PMU1809_REG_NOT_RESET, &val);
    if ((val & REG_NOT_RESET_CHIP_PWR_ON) == 0) {
        *first_pwr_up = true;
    }
#if !(defined(OTA_BOOT_IMAGE) || defined(ARM_CMSE))
    val |= REG_NOT_RESET_CHIP_PWR_ON;
    pmu_write(PMU1809_REG_NOT_RESET, val);
#endif
}

static int BOOT_TEXT_SRAM_LOC pmu_ext_get_ext_efuse(unsigned short page, unsigned short *efuse)
{
    int ret;

    ret = -1;
    *efuse = 0;

    if (page < 8) {
        ret = 0;
        pmu_read((PMU1809_REG_EFUSE_VAL_START + page), efuse);
    }

    return ret;
}

static void BOOT_TEXT_SRAM_LOC pmu_ext_wdt_stop(void)
{
    uint16_t val;

    pmu_read(PMU_REG_WDT_CFG, &val);
    val &= ~(REG_WDT_RESET_EN | REG_WDT_EN);
    pmu_write(PMU_REG_WDT_CFG, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_boot_init(int usb_reopen, struct LPO_CAL_CFG_T *lpo_cfg)
{
    uint16_t val;

#ifdef PMU_CLK_USE_EXT_CRYSTAL
    // PMU clock sel LPO
    pmu_read(PMU_REG_POWER_KEY_CFG, &val);
    val = SET_BITFIELD(val, CLK_32K_SEL, 0x0);
    pmu_write(PMU_REG_POWER_KEY_CFG, val);
    hal_sys_timer_delay(MS_TO_TICKS(PMU_CLK_SWITCH_STABLE_TIME));
#ifdef POWER_OFF_KEEP_EXT32_CLKOUT
    if (pmu_metal_id > HAL_CHIP_METAL_ID_0) {
        pmu_read(PMU1806_REG_XO_32K_ISEL, &val);
        val &= ~REG_XO_32K_PWR_SEL;
        pmu_write(PMU1806_REG_XO_32K_ISEL, val);
    }
#endif
#endif

#ifdef PMU_ALREADY_INIT
    pmu_read(PMU_REG_BAT2DIG_CFG, &val);
    val |= REG_PU_VBAT2VCORE_LDO | REG_PU_VBAT2VCORE_LDO_DR | LP_EN_VBAT2VCORE_LDO | LP_EN_VBAT2VCORE_LDO_DR;
    val = SET_BITFIELD(val, LDO_VBAT2VCORE_VBIT_NORMAL, PMU_VDIG_DEFAULT);
    pmu_write(PMU_REG_BAT2DIG_CFG, val);
    hal_sys_timer_delay(MS_TO_TICKS(2));
#else
    // Reset PMU (to recover from a possible insane state, e.g., ESD reset)
    pmu_write(PMU_REG_METAL_ID, 0xCAFE);
    pmu_write(PMU_REG_METAL_ID, 0x5FEE);
    hal_sys_timer_delay(US_TO_TICKS(500));
#endif

    // Disable LDO module hw ramp_en by default part1 (vcore/vana/vmem)
    pmu_read(PMU1809_REG_69, &val);
    val &= ~(REG_LDO_VANA_RAMP_EN | REG_LDO_VMEM2_RAMP_EN | REG_LDO_VMEM3_RAMP_EN);
    pmu_write(PMU1809_REG_69, val);

    pmu_read(PMU1809_REG_LDO_VMEM_VCORE_RAMP_CFG, &val);
    val &= ~(REG_LDO_VBAT2VCORE_RAMP_EN | REG_LDO_VCORE_L1_RAMP_EN | REG_LDO_VMEM_RAMP_EN);
    pmu_write(PMU1809_REG_LDO_VMEM_VCORE_RAMP_CFG, val);

    // VANA power for VEXT2, VDIG_CODEC, VSRAM
    // VEXT2, VDIG_CODEC, VSRAM need to be below 1.1V
    if (vana_mv > 1100) {
        // Split VSRAM and VANA
        pmu_read(PMU1806P_REG_VSRAM_CFG, &val);
        val |= REG_LDO_VSRAM_EN | REG_LDO_VSRAM_EN_DR;
        val = SET_BITFIELD(val, REG_LDO_VSRAM_RES_SEL, PMU_LDO_VSRAM_1_1V);
        pmu_write(PMU1806P_REG_VSRAM_CFG, val);
        hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
        val &= ~REG_LDO_VSRAM_BYPASS;
        pmu_write(PMU1806P_REG_VSRAM_CFG, val);
    }

    // Split VDIG_CODEC and VANA
    // VDIG_CODEC power for ANA_INTF logic
    // Optimize ANA_INTF logic current
    pmu_read(PMU_REG_LDO_VDIG_CODEC_VOLT, &val);
    val = SET_BITFIELD(val, REG_LDO_VDIG_CODEC_RES_SEL, PMU_LDO_VDIG_CODEC_ACT_VOLT);
    pmu_write(PMU_REG_LDO_VDIG_CODEC_VOLT, val);

    pmu_read(PMU_REG_LDO_VDIG_CODEC_CFG, &val);
    val |= REG_LDO_VDIG_CODEC_EN_DR | REG_LDO_VDIG_CODEC_EN;
    pmu_write(PMU_REG_LDO_VDIG_CODEC_CFG, val);
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
    val &= ~REG_LDO_VDIG_CODEC_BYPASS;
    pmu_write(PMU_REG_LDO_VDIG_CODEC_CFG, val);

    // Set VRTC 1V
    pmu_read(PMU1806P_REG_VRTC_CFG_17, &val);
    val &= ~REG_LDO_VRTC_RAMP_EN;
    pmu_write(PMU1806P_REG_VRTC_CFG_17, val);
    val = SET_BITFIELD(val, REG_LDO_VRTC_VBIT_NORMAL, PMU_LDO_VRTC_ACT_VOLT);
    val = SET_BITFIELD(val, REG_LDO_VRTC_VBIT_RC, PMU_LDO_VRTC_ACT_VOLT);
    pmu_write(PMU1806P_REG_VRTC_CFG_17, val);
    hal_sys_timer_delay_us(200);
    val |= REG_LDO_VRTC_RAMP_EN;
    pmu_write(PMU1806P_REG_VRTC_CFG_17, val);

#if defined(PSRAM_1V2_ENABLE) || defined(FLASH_1V2_ENABLE)
    // Ramp up VANA voltage before psram init and flash init
    pmu_read(PMU_REG_ANA_CFG, &val);
    val = SET_BITFIELD(val, LDO_ANA_VBIT_NORMAL, PMU_LDO_ANA_1_25V);
    val = SET_BITFIELD(val, LDO_ANA_VBIT_DSLEEP, PMU_LDO_ANA_1_25V);
    pmu_write(PMU_REG_ANA_CFG, val);

    pmu_read(PMU1806_REG_LDO_VOLT_RC_71, &val);
    val = SET_BITFIELD(val, REG_LDO_ANA_VBIT_RC, PMU_LDO_ANA_1_25V);
    pmu_write(PMU1806_REG_LDO_VOLT_RC_71, val);

    hal_sys_timer_delay_us(PMU_VANA_STABLE_TIME_US);
#endif

    // Optimize LPO current
    pmu_read(PMU1806P_REG_VBG_LPO_CFG, &val);
    val |= REG_LPO_IBIAS_HALF;
    pmu_write(PMU1806P_REG_VBG_LPO_CFG, val);

    // Optimize VRTC current
    pmu_read(PMU1806P_REG_CLK_BG_LP_RTC_CFG, &val);
    val |= REG_LP_MODE_RTC_DR | REG_LP_MODE_RTC_SEL | REG_LP_MODE_RTC;
    pmu_write(PMU1806P_REG_CLK_BG_LP_RTC_CFG, val);
}

static void BOOT_TEXT_SRAM_LOC pmu_ext_dig_init_volt(uint16_t volt)
{
    uint16_t val;

    pmu_read(PMU_REG_BAT2DIG_CFG, &val);
    if (GET_BITFIELD(val, LDO_VBAT2VCORE_VBIT_NORMAL) < volt) {
        val = SET_BITFIELD(val, LDO_VBAT2VCORE_VBIT_NORMAL, volt);
        pmu_write(PMU_REG_BAT2DIG_CFG, val);
    }
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_config_irq(void)
{
    uint16_t val;

    // Disable abort irq mask by default
    pmu_read(PMU1809_REG_INTR_MSK, &val);
    val &= ~POWER_ABORT_INTR_MSK;
    pmu_write(PMU1809_REG_INTR_MSK, val);

    // Disable and clear all PMU irqs by default
    pmu_write(PMU_REG_INT_MASK, 0);
    pmu_write(PMU_REG_INT_EN, 0);
    // PMU irqs cannot be cleared by PMU soft reset
    pmu_read(PMU_REG_CHARGER_STATUS, &val);
    pmu_write(PMU_REG_CHARGER_STATUS, val);
    pmu_read(PMU_REG_INT_STATUS, &val);
    pmu_write(PMU_REG_INT_CLR, val);

    // Clear GPIO irq mask
    pmu_write(PMU1806P_REG_GPIO_P0_INTR_MSK, 0x0);
    pmu_write(PMU1806P_REG_GPIO_P1_INTR_MSK, 0x0);
    pmu_write(PMU1806P_REG_GPIO_P2_INTR_MSK, 0x0);
    pmu_write(PMU1806P_REG_GPIO_P3_INTR_MSK, 0x0);
    pmu_write(PMU1806P_ANA_REG_GPIO_P4_INTR_MSK, 0x0);

    // Clear GPIO irq en
    pmu_read(PMU1806P_REG_GPIO_P0_INTR_EN_DB, &val);
    val = SET_BITFIELD(val, REG_GPIO_P0_INTR_EN, 0x0);
    pmu_write(PMU1806P_REG_GPIO_P0_INTR_EN_DB, val);

    pmu_read(PMU1806P_REG_GPIO_P1_INTR_EN_DB, &val);
    val = SET_BITFIELD(val, REG_GPIO_P1_INTR_EN, 0x0);
    pmu_write(PMU1806P_REG_GPIO_P1_INTR_EN_DB, val);

    pmu_read(PMU1806P_REG_GPIO_P2_INTR_EN_DB, &val);
    val = SET_BITFIELD(val, REG_GPIO_P2_INTR_EN, 0x0);
    pmu_write(PMU1806P_REG_GPIO_P2_INTR_EN_DB, val);

    pmu_read(PMU1806P_REG_GPIO_P3_INTR_EN_DB, &val);
    val = SET_BITFIELD(val, REG_GPIO_P3_INTR_EN, 0x0);
    pmu_write(PMU1806P_REG_GPIO_P3_INTR_EN_DB, val);

    pmu_read(PMU1806P_ANA_REG_GPIO_P4_INTR_EN_DB, &val);
    val = SET_BITFIELD(val, REG_GPIO_P4_INTR_EN, 0x0);
    pmu_write(PMU1806P_ANA_REG_GPIO_P4_INTR_EN_DB, val);

    // Clear GPIO irq
    pmu_write(PMU1806P_REG_GPIO_P0_INTR_CLR, 0xFFFF);
    pmu_write(PMU1806P_REG_GPIO_P1_INTR_CLR, 0xFFFF);
    pmu_write(PMU1806P_REG_GPIO_P2_INTR_CLR, 0xFFFF);
    pmu_write(PMU1806P_REG_GPIO_P3_INTR_CLR, 0xFFFF);
    pmu_write(PMU1806P_ANA_REG_GPIO_P4_INTR_CLR, 0xFFFF);

    pmu_read(PMU_REG_POWER_KEY_CFG, &val);
    // Allow PMU to sleep when power key is pressed
    val &= ~POWERKEY_WAKEUP_OSC_EN;
    // Increase big bandgap startup time (stable time)
    val = SET_BITFIELD(val, REG_VCORE_SSTIME_MODE, 2);
    pmu_write(PMU_REG_POWER_KEY_CFG, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_config_dcdc(struct BUCK_CAL_CFG_T *buck_cfg)
{
    uint16_t val;

    // Init ramp config
    // Disable fast ramp by default.
    pmu_read(PMU1809_REG_FAST_RAMP_CFG, &val);
    val = (val & ~REG_RAMP_FAST_EN) | REG_RAMP_FAST_EN_DR;
    pmu_write(PMU1809_REG_FAST_RAMP_CFG, val);

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, &val);
    val &= ~PMU1806P_REG_BUCK_VHPPA_RAMP_EN;
    val = SET_BITFIELD(val, PMU1806P_REG_BUCK_VHPPA_RAMP_STEP, (PMU_DCDC_HW_RAMP_STEP / 2));
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, val);

    pmu_read(PMU1809_REG_BUCK_VANA_RAMP_CFG, &val);
    val &= ~REG_BUCK_VANA_RAMP_EN;
    val = SET_BITFIELD(val, PMU1806P_REG_BUCK_VANA_RAMP_STEP, PMU_DCDC_HW_RAMP_STEP);
    pmu_write(PMU1809_REG_BUCK_VANA_RAMP_CFG, val);

    pmu_read(PMU1809_REG_BUCK_VCORE_RAMP_CFG, &val);
    val &= ~REG_BUCK_VCORE_RAMP_EN;
    val = SET_BITFIELD(val, PMU1806P_REG_BUCK_VCORE_RAMP_STEP, PMU_DCDC_HW_RAMP_STEP);
    pmu_write(PMU1809_REG_BUCK_VCORE_RAMP_CFG, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D5, &val);
    val &= ~REG_BUCK_VEXT_RAMP_EN;
    val = SET_BITFIELD(val, REG_BUCK_VEXT_RAMP_STEP, PMU_DCDC_HW_RAMP_STEP);
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D5, val);

    if (pmu_metal_id == HAL_CHIP_METAL_ID_1) {
        hal_cmu_dcdc_clock_enable(HAL_CMU_DCDC_CLOCK_USER_DCDC);

        pmu_read(PMU1806P_REG_45, &val);
        val |= REG_CLK_DCDC1_EN | REG_CLK_DCDC2_EN;
        // Set dcdc clock 1.5M, div=n+1
#ifdef PMU_LOW_POWER_CLOCK
        // pmu_clock 3M
        val = SET_BITFIELD(val, REG_CLK_DCDC_DIV, 0x1);
#else
        // pmu_clock 6M
        val = SET_BITFIELD(val, REG_CLK_DCDC_DIV, 0x3);
#endif
        pmu_write(PMU1806P_REG_45, val);

        pmu_read(PMU1809_REG_BUCK_VANA_CFG_130, &val);
        val &= ~BUCK_VANA_BURST_VREF_SEL;
        pmu_write(PMU1809_REG_BUCK_VANA_CFG_130, val);

        pmu_read(PMU1809_REG_BUCK_VCORE_CFG_136, &val);
        val &= ~BUCK_VCORE_BURST_VREF_SEL;
        pmu_write(PMU1809_REG_BUCK_VCORE_CFG_136, val);

        pmu_read(PMU1809_REG_BUCK_VANA_CFG_133, &val);
        val &= ~BUCK_VANA_SYNC_DISABLE;
        pmu_write(PMU1809_REG_BUCK_VANA_CFG_133, val);

        pmu_read(PMU1809_REG_BUCK_VCORE_CFG_139, &val);
        val &= ~BUCK_VCORE_SYNC_DISABLE;
        pmu_write(PMU1809_REG_BUCK_VCORE_CFG_139, val);

        pmu_read(PMU1809_REG_BUCK_VCORE_IS_GAIN, &val);
        val = SET_BITFIELD(val, REG_BUCK_VCORE_IS_GAIN_NORMAL, 0x0);
        val = SET_BITFIELD(val, REG_BUCK_VCORE_IS_GAIN_RC, 0x0);
        val = SET_BITFIELD(val, REG_BUCK_VCORE_IS_GAIN_DSLEEP, 0x0);
        pmu_write(PMU1809_REG_BUCK_VCORE_IS_GAIN, val);

        pmu_read(PMU1809_REG_BUCK_VANA_IS_GAIN, &val);
        val = SET_BITFIELD(val, REG_BUCK_VANA_IS_GAIN_NORMAL, 0x0);
        val = SET_BITFIELD(val, REG_BUCK_VANA_IS_GAIN_RC, 0x0);
        val = SET_BITFIELD(val, REG_BUCK_VANA_IS_GAIN_DSLEEP, 0x0);
        pmu_write(PMU1809_REG_BUCK_VANA_IS_GAIN, val);
    } else {
        uint16_t is_gain;

        if (buck_cfg->vcore_is_gain) {
            pmu_read(PMU1809_REG_BUCK_VCORE_CFG_136, &val);
            if ((buck_cfg->vcore_is_gain) & (1 << 3)) {
                val |= BUCK_VCORE_IS_GAIN_ALON;
            } else {
                val &= ~BUCK_VCORE_IS_GAIN_ALON;
            }
            pmu_write(PMU1809_REG_BUCK_VCORE_CFG_136, val);
            is_gain = (buck_cfg->vcore_is_gain) & ~(1 << 3);
        } else {
            is_gain = 0x1;
        }
        pmu_read(PMU1809_REG_BUCK_VCORE_IS_GAIN, &val);
        val = SET_BITFIELD(val, REG_BUCK_VCORE_IS_GAIN_NORMAL, is_gain);
        val = SET_BITFIELD(val, REG_BUCK_VCORE_IS_GAIN_RC, is_gain);
        val = SET_BITFIELD(val, REG_BUCK_VCORE_IS_GAIN_DSLEEP, is_gain);
        pmu_write(PMU1809_REG_BUCK_VCORE_IS_GAIN, val);

        if (buck_cfg->vana_is_gain) {
            pmu_read(PMU1809_REG_BUCK_VANA_CFG_130, &val);
            if ((buck_cfg->vana_is_gain) & (1 << 3)) {
                val |= BUCK_VANA_IS_GAIN_ALON;
            } else {
                val &= ~BUCK_VANA_IS_GAIN_ALON;
            }
            pmu_write(PMU1809_REG_BUCK_VANA_CFG_130, val);
            is_gain = (buck_cfg->vana_is_gain) & ~(1 << 3);
        } else {
            is_gain = 0x1;
        }
        pmu_read(PMU1809_REG_BUCK_VANA_IS_GAIN, &val);
        val = SET_BITFIELD(val, REG_BUCK_VANA_IS_GAIN_NORMAL, is_gain);
        val = SET_BITFIELD(val, REG_BUCK_VANA_IS_GAIN_RC, is_gain);
        val = SET_BITFIELD(val, REG_BUCK_VANA_IS_GAIN_DSLEEP, is_gain);
        pmu_write(PMU1809_REG_BUCK_VANA_IS_GAIN, val);
    }

    pmu_read(PMU1809_REG_BUCK_VCORE_CFG_137, &val);
    if (buck_cfg->vcore_threshold) {
        val = SET_BITFIELD(val, BUCK_VCORE_BURST_THRESHOLD, buck_cfg->vcore_threshold);
    } else {
        val = SET_BITFIELD(val, BUCK_VCORE_BURST_THRESHOLD, 0x1C);
    }
    pmu_write(PMU1809_REG_BUCK_VCORE_CFG_137, val);

    pmu_read(PMU1809_REG_BUCK_VANA_CFG_131, &val);
    if (buck_cfg->vana_threshold) {
        val = SET_BITFIELD(val, BUCK_VANA_BURST_THRESHOLD, buck_cfg->vana_threshold);
    } else {
        val = SET_BITFIELD(val, BUCK_VANA_BURST_THRESHOLD, 0x1C);
    }
    pmu_write(PMU1809_REG_BUCK_VANA_CFG_131, val);

    pmu_read(PMU1809_REG_BUCK_VCORE_CFG_136, &val);
    val &= ~BUCK_VCORE_PWR_OK_SEL;
    pmu_write(PMU1809_REG_BUCK_VCORE_CFG_136, val);

    pmu_read(PMU1809_REG_BUCK_VANA_CFG_130, &val);
    val &= ~BUCK_VANA_PWR_OK_SEL;
    pmu_write(PMU1809_REG_BUCK_VANA_CFG_130, val);

    pmu_read(PMU_REG_DCDC_ANA_EN, &val);
    val = (val & ~REG_BUCK_VANA_IX2_ERR_DSLEEP) | REG_BUCK_VANA_IX2_ERR_RC |
    REG_BUCK_VANA_IX2_ERR_NORMAL;
    pmu_write(PMU_REG_DCDC_ANA_EN, val);

    pmu_read(PMU_REG_DCDC_DIG_EN, &val);
    val = (val & ~REG_BUCK_VCORE_IX2_ERR_DSLEEP) | REG_BUCK_VCORE_IX2_ERR_RC |
    REG_BUCK_VCORE_IX2_ERR_NORMAL;
    pmu_write(PMU_REG_DCDC_DIG_EN, val);

    pmu_read(PMU_REG_BUCK_VANA_CFG_134, &val);
    val &= ~REG_BUCK_VANA_ULP_MODE_RC;
    pmu_write(PMU_REG_BUCK_VANA_CFG_134, val);

    pmu_read(PMU_REG_BUCK_VCORE_CFG_13A, &val);
    val &= ~REG_BUCK_VCORE_ULP_MODE_RC;
    pmu_write(PMU_REG_BUCK_VCORE_CFG_13A, val);

    pmu_read(PMU1809_REG_BUCK_VCORE_CFG_138, &val);
    val = SET_BITFIELD(val, BUCK_VCORE_COUNTER_SEL, 0x1);
    pmu_write(PMU1809_REG_BUCK_VCORE_CFG_138, val);

    pmu_read(PMU1809_REG_BUCK_VANA_CFG_132, &val);
    val = SET_BITFIELD(val, BUCK_VANA_COUNTER_SEL, 0x1);
    pmu_write(PMU1809_REG_BUCK_VANA_CFG_132, val);

    if (buck_cfg->vhppa_threshold) {
        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1E3, &val);
        val = SET_BITFIELD(val, REG_BUCK_VHPPA_OFFSET_VCOMP, buck_cfg->vhppa_threshold);
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1E3, val);
    }

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1E1, &val);
    val = SET_BITFIELD(val, REG_BUCK_VHPPA_REFRESH_32K_DIV, 0x0);
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1E1, val);

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, &val);
    val |= REG_BUCK_VHPPA_FORCE_ULP_RES_NORMAL;
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, val);

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_RC, &val);
    val |= REG_BUCK_VHPPA_FORCE_ULP_RES_RC;
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_RC, val);

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_LP, &val);
    val |= REG_BUCK_VHPPA_FORCE_ULP_RES_DSLEEP;
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_LP, val);

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1EA, &val);
    val &= ~REG_BUCK_VHPPA_FORCE_VCOMP_1U_DSLEEP;
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1EA, val);

    pmu_read(PMU1806P_REG_BUCK_VANA_CLK_CFG, &val);
    val |= REG_CLK_VHPPA_32K_EN;
    pmu_write(PMU1806P_REG_BUCK_VANA_CLK_CFG, val);

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1E4, &val);
    val |= REG_BUCK_VHPPA_RESERVED_BIT0;
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1E4, val);

    if (buck_cfg->vext_threshold) {
        pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D3, &val);
        val = SET_BITFIELD(val, REG_BUCK_VEXT_OFFSET_VCOMP, buck_cfg->vext_threshold);
        pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D3, val);
    }

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D1, &val);
    val = SET_BITFIELD(val, REG_BUCK_VEXT_REFRESH_32K_DIV, 0x0);
    if (vext_mv > 1200) {
    val |= REG_BUCK_VEXT_VREF_SEL_NORMAL;
    } else {
    val &= ~REG_BUCK_VEXT_VREF_SEL_NORMAL;
    }
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D1, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_ACT, &val);
    val |= REG_BUCK_VEXT_FORCE_ULP_RES_NORMAL;
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_ACT, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_RC, &val);
    val |= REG_BUCK_VEXT_FORCE_ULP_RES_RC;
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_RC, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_LP, &val);
    val |= REG_BUCK_VEXT_FORCE_ULP_RES_DSLEEP;
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_LP, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1DA, &val);
    val &= ~REG_BUCK_VEXT_FORCE_VCOMP_1U_DSLEEP;
    if (vext_mv > 1200) {
    val |= REG_BUCK_VEXT_VREF_SEL_DSLEEP | REG_BUCK_VEXT_VREF_SEL_RC;
    } else {
    val &= ~(REG_BUCK_VEXT_VREF_SEL_DSLEEP | REG_BUCK_VEXT_VREF_SEL_RC);
    }
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1DA, val);

    pmu_read(PMU1806P_REG_48, &val);
    val &= ~(BUCK_VCORE_DIV_VFB_RES_X2 | REG_BUCK_VCORE_VBIT_NORMAL_8 | REG_BUCK_VCORE_VBIT_RC_8 | REG_BUCK_VCORE_VBIT_DSLEEP_8);
    pmu_write(PMU1806P_REG_48, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D2, &val);
    val |= REG_BUCK_VEXT_CLK_32K_EN;
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D2, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D4, &val);
    val |= REG_BUCK_VEXT_RESERVED_BIT0;
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D4, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_config_ldo(void)
{
    uint16_t val;

    // Disable LDO module hw ramp_en by default part2 (others LDO module)
    pmu_read(PMU1809_REG_LDO_VSENSOR_CFG, &val);
#ifdef VSENSOR_SLEEP_OFF
    val |= REG_LDO_VSENSOR_RAMP_EN;
    val = SET_BITFIELD(val, REG_LDO_VSENSOR_RAMP_STEP, 0xF);
#else
    val &= ~REG_LDO_VSENSOR_RAMP_EN;
#endif
    pmu_write(PMU1809_REG_LDO_VSENSOR_CFG, val);

    pmu_read(PMU_REG_IO_CFG, &val);
#ifdef VIO_SLEEP_OFF
    val |= REG_LDO_VIO_RAMP_EN;
    val = SET_BITFIELD(val, REG_LDO_VIO_RAMP_STEP, 0xF);
#else
    val &= ~REG_LDO_VIO_RAMP_EN;
#endif
    pmu_write(PMU_REG_IO_CFG, val);

    pmu_read(PMU_REG_USB_CFG, &val);
#ifdef VUSB_SLEEP_OFF
    val |= REG_LDO_VUSB_RAMP_EN;
    val = SET_BITFIELD(val, REG_LDO_VUSB_RAMP_STEP, 0xF);
#else
    val &= ~REG_LDO_VUSB_RAMP_EN;
#endif
    pmu_write(PMU_REG_USB_CFG, val);

    pmu_read(PMU1809_REG_LP_BIAS_CFG, &val);
    val = SET_BITFIELD(val, REG_LP_BIAS_SEL_LDO_DSLEEP, 0x0);
    pmu_write(PMU1809_REG_LP_BIAS_CFG, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_config_load_sw(void)
{
    uint16_t val;

    // Power up avdd_codec_1p8
    pmu_read(PMU1806_REG_1P8_SWITCH, &val);
    val |= REG_EN_SW4_1P8 | REG_EN_SW4_1P8_DR;
    pmu_write(PMU1806_REG_1P8_SWITCH, val);

    // Optimize current for vext2 and vcore_l1 on vbat
    pmu_read(PMU1806P_REG_RESERVED_95, &val);
#if defined(SPLIT_CORE_M_CORE_L) && !defined(PMU_ITN_DIG_L_ON)
    val &= ~REG_RESERVED_LDO_VCORE_L1_PWR_CTRL;
#endif
    val &= ~REG_RESERVED_LDO_VEXT2_PWR_CTRL;
    pmu_write(PMU1806P_REG_RESERVED_95, val);

#ifndef PMU_ALREADY_INIT
    pmu_read(PMU1806P_ANA_REG_19, &val);
    val &= ~REG_ISO_EN_ANA_INF_DR;
    pmu_write(PMU1806P_ANA_REG_19, val);

    pmu_read(PMU1806P_ANA_REG_1A, &val);
    val &= ~(REG_PSW_EN_DR | REG_RESET_ASSERT_DR);
    pmu_write(PMU1806P_ANA_REG_1A, val);

    pmu_read(PMU1806P_ANA_REG_69, &val);
    val &= ~(REG_PSW_EN_MEM_DR | REG_RESET_ASSERT_MEM_DR);
    pmu_write(PMU1806P_ANA_REG_69, val);

    pmu_read(PMU1806P_ANA_REG_68, &val);
    val &= ~REG_ISO_EN_MEM_DR;
    pmu_write(PMU1806P_ANA_REG_68, val);

    // MIP power down
    val &= ~REG_POWERUP_MEM;
    pmu_write(PMU1806P_ANA_REG_68, val);

    pmu_read(PMU1806P_ANA_REG_18, &val);
    val &= ~REG_ISO_EN_DR;
    pmu_write(PMU1806P_ANA_REG_18, val);

    // ANA logic power down
    val &= ~REG_POWERUP;
    pmu_write(PMU1806P_ANA_REG_18, val);
#endif

    pmu_read(PMU_REG_RESERVED_ANA, &val);
    val |= RESERVED_ANA_VDIG_CODEC_SW;
    pmu_write(PMU_REG_RESERVED_ANA, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_sar_adc_vref_sw_pu(bool pu)
{
    uint16_t val;

    pmu_read(PMU_REG_THERM, &val);
    if (pu) {
        val &= ~PMU1806_REG_PU_SAR_VREF_SW;
    } else {
        val |= PMU1806_REG_PU_SAR_VREF_SW;
    }
    pmu_write(PMU_REG_THERM, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_config_gpadc(uint16_t gpadc_vref_volt)
{
    uint16_t val;

    // Reset SAR
    pmu_read(PMU_REG_THERM, &val);
    val = (val & ~REG_GPADC_RESETN) | REG_GPADC_RESETN_DR;
    pmu_write(PMU_REG_THERM, val);
    hal_sys_timer_delay(US_TO_TICKS(100));
    val &= ~(REG_GPADC_RESETN | REG_GPADC_RESETN_DR);
    pmu_write(PMU_REG_THERM, val);

    // Disable gpadc vref output by default
    pmu_ext_sar_adc_vref_sw_pu(false);

    pmu_read(PMU_REG_BUCK2ANA_CFG, &val);
    if (gpadc_vref_volt) {
        val = SET_BITFIELD(val, PMU1809_SAR_VREF_BIT, gpadc_vref_volt);
    } else {
        val = SET_BITFIELD(val, PMU1809_SAR_VREF_BIT, 0x1E);
    }
    pmu_write(PMU_REG_BUCK2ANA_CFG, val);

    pmu_read(PMU_REG_BUCK2ANA_CFG, &val);
    val = SET_BITFIELD(val, PMU1809_SAR_INPUT_R_SEL, 0x1);
    val |= PMU1809_SAR_INPUT_C_SEL;
    pmu_write(PMU_REG_BUCK2ANA_CFG, val);

    pmu_read(PMU_REG_SAR_STABLE_SEL, &val);
    val = SET_BITFIELD(val, DELAY_BEFORE_SAMP, 0x3);
    pmu_write(PMU_REG_SAR_STABLE_SEL, val);

    // 100k
    pmu_read(PMU_REG_GPADC_EN_DR, &val);
#ifdef PMU_LOW_POWER_CLOCK
    val = SET_BITFIELD(val, REG_CLK_GPADC_DIV_VALUE, 0x1);
#else
    val = SET_BITFIELD(val, REG_CLK_GPADC_DIV_VALUE, 0x4);
#endif
    pmu_write(PMU_REG_GPADC_EN_DR, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_config_bandgap(void)
{
    uint16_t val;

#ifdef PMU_FORCE_LP_MODE
    // Force LP mode
    pmu_ext_module_force_lp_config();

    // VMIC LP mode
    pmu_read(PMU1806_REG_SAR_MIC_BIAS_LP, &val);
    val |= REG_MICBIASB_LP_ENABLE | REG_MICBIASA_LP_ENABLE;
    pmu_write(PMU1806_REG_SAR_MIC_BIAS_LP, val);
    hal_sys_timer_delay(MS_TO_TICKS(1));

    // Switch to lp bandgap
    pmu_read(PMU_REG_BIAS_CFG, &val);
    val = (val & ~BG_VBG_SEL_REG) | BG_VBG_SEL_DR;
    pmu_write(PMU_REG_BIAS_CFG, val);
    hal_sys_timer_delay(MS_TO_TICKS(1));

    // Disable lp bandgap
    val = (val & ~(PU_BIAS_LDO_REG | BG_CONSTANT_GM_BIAS_REG | BG_CORE_EN_REG | BG_NOTCH_EN_REG)) |
        PU_BIAS_LDO_DR | BG_CONSTANT_GM_BIAS_DR | BG_CORE_EN_DR | BG_NOTCH_EN_DR;
    pmu_write(PMU_REG_BIAS_CFG, val);

    pmu_read(PMU1806_REG_VTOI_CFG, &val);
    val = (val & ~BG_VTOI_EN_REG) | BG_VTOI_EN_DR;
    pmu_write(PMU1806_REG_VTOI_CFG, val);

    pmu_read(PMU1809_REG_VBG_VREF_CFG, &val);
    val = (val & ~(BG_VREF_SEL_REG | BG_VREF_GEN_EN_REG)) | BG_VREF_SEL_DR | BG_VREF_GEN_EN_DR;
    pmu_write(PMU1809_REG_VBG_VREF_CFG, val);
#elif defined(FORCE_BIG_BANDGAP)
    uint16_t val_vtoi;

    // Always use normal bandgap
    pmu_read(PMU_REG_INT_EN, &val);
    val |= REG_BG_SLEEP_MSK;
    pmu_write(PMU_REG_INT_EN, val);
    pmu_read(PMU_REG_BIAS_CFG, &val);
    val |= BG_CONSTANT_GM_BIAS_DR | BG_CONSTANT_GM_BIAS_REG;
    val |= BG_CORE_EN_DR | BG_CORE_EN_REG;
    pmu_write(PMU_REG_BIAS_CFG, val);

    pmu_read(PMU1806_REG_VTOI_CFG, &val_vtoi);
    val_vtoi |= BG_VTOI_EN_DR | BG_VTOI_EN_REG;
    pmu_write(PMU1806_REG_VTOI_CFG, val_vtoi);

    hal_sys_timer_delay_us(20);
    val |= BG_VBG_SEL_DR | BG_VBG_SEL_REG;
    pmu_write(PMU_REG_BIAS_CFG, val);
#else
    // Allow low power bandgap
    // sleep and rc mode use lp bandgap, osc mode use normal bandgap
    pmu_read(PMU_REG_BIAS_CFG, &val);
    val &= ~BG_VBG_SEL_DR;
    pmu_write(PMU_REG_BIAS_CFG, val);

    pmu_read(PMU1809_REG_BG_REFRESH_CNT_MASK, &val);
    val = SET_BITFIELD(val, REG_REFRESH_CYCLE_CNT, 0xFFF);
    pmu_write(PMU1809_REG_BG_REFRESH_CNT_MASK, val);
#endif
}

static void pmu_ext_general_irq_handler(void)
{
    uint32_t lock;
    uint16_t val;
    bool pwrkey, charger, gpadc, rtc, mip, gpio;

    pwrkey = false;
    charger = false;
    gpadc = false;
    rtc = false;
    mip = false;
    gpio = false;

    lock = int_lock();
    pmu_read(PMU_REG_CHARGER_STATUS, &val);
    if (val & (POWER_ON_PRESS | POWER_ON_RELEASE)) {
        pwrkey = true;
    }
    if (val & (AC_ON_DET_OUT_MASKED | AC_ON_DET_IN_MASKED)) {
        charger = true;
    }
    if (pwrkey || charger) {
        pmu_write(PMU_REG_CHARGER_STATUS, val);
    }
    int_unlock(lock);

    if (pwrkey) {
        if (pmu_irq_hdlrs[PMU_IRQ_TYPE_PWRKEY]) {
            pmu_irq_hdlrs[PMU_IRQ_TYPE_PWRKEY](val);
        }
    }
    if (charger) {
        if (pmu_irq_hdlrs[PMU_IRQ_TYPE_CHARGER]) {
            pmu_irq_hdlrs[PMU_IRQ_TYPE_CHARGER](val);
        }
    }

    lock = int_lock();
    pmu_read(PMU_REG_INT_MSKED_STATUS, &val);
    if (val & (KEY_ERR1_INTR_MSKED | KEY_ERR0_INTR_MSKED | KEY_PRESS_INTR_MSKED | KEY_RELEASE_INTR_MSKED |
            SAMPLE_DONE_INTR_MSKED | CHAN_DATA_INTR_MSKED_MASK)) {
        gpadc = true;
    }
    if (val & (RTC_INT1_MSKED | RTC_INT0_MSKED)) {
        rtc = true;
    }
    if (gpadc || rtc) {
        pmu_write(PMU_REG_INT_CLR, val);
    }
    int_unlock(lock);

    if (gpadc) {
        if (pmu_irq_hdlrs[PMU_IRQ_TYPE_GPADC]) {
            pmu_irq_hdlrs[PMU_IRQ_TYPE_GPADC](val);
        }
    }
    if (rtc) {
        if (pmu_irq_hdlrs[PMU_IRQ_TYPE_RTC]) {
            pmu_irq_hdlrs[PMU_IRQ_TYPE_RTC](val);
        }
    }

    lock = int_lock();
    pmu_read(PMU1809_REG_INTR_MSKED, &val);
    if (val & EXT_INTR_PMU) {
        mip = true;
    }
    if (val & (GPIO_60_INTR_PMU | GPIO_60_NEDG_INTR_PMU)) {
        gpio = true;
    }
    if (pmu_metal_id > HAL_CHIP_METAL_ID_1) {
        uint16_t val2;

        pmu_read(PMU1806P_ANA_REG_GPIO_P4_INTR_MSKED, &val2);
        if (val2) {
            gpio = true;
        }
    }
    int_unlock(lock);

    if (mip) {
        if (pmu_irq_hdlrs[PMU_IRQ_TYPE_MIP]) {
            pmu_irq_hdlrs[PMU_IRQ_TYPE_MIP](val);
        }
    }
    if (gpio) {
        if (pmu_irq_hdlrs[PMU_IRQ_TYPE_GPIO]) {
            pmu_irq_hdlrs[PMU_IRQ_TYPE_GPIO](val);
        }
    }
}

static int pmu_ext_set_irq_unified_handler(enum PMU_IRQ_TYPE_T type, PMU_IRQ_UNIFIED_HANDLER_T hdlr)
{
    bool update;
    uint32_t lock;
    int i;

    if (type >= PMU_IRQ_TYPE_QTY) {
        return 1;
    }

    update = false;

    lock = int_lock();

    for (i = 0; i < PMU_IRQ_TYPE_QTY; i++) {
        if (pmu_irq_hdlrs[i]) {
            break;
        }
    }

    pmu_irq_hdlrs[type] = hdlr;

    if (hdlr) {
        update = (i >= PMU_IRQ_TYPE_QTY);
    } else {
        if (i == type) {
            for (; i < PMU_IRQ_TYPE_QTY; i++) {
                if (pmu_irq_hdlrs[i]) {
                    break;
                }
            }
            update = (i >= PMU_IRQ_TYPE_QTY);
        }
    }

    if (update) {
        if (hdlr) {
            NVIC_SetVector(PMU_IRQn, (uint32_t)pmu_ext_general_irq_handler);
            NVIC_SetPriority(PMU_IRQn, IRQ_PRIORITY_BELOWNORMAL);
            NVIC_ClearPendingIRQ(PMU_IRQn);
            NVIC_EnableIRQ(PMU_IRQn);
        } else {
            NVIC_DisableIRQ(PMU_IRQn);
        }
    }

    int_unlock(lock);

    return 0;
}

static inline uint16_t pmu_ext_get_module_addr(enum PMU_MODULE_T module)
{
    if (module <= PMU_MEM) {
        return (uint16_t)PMU_REG_MODULE_START + (uint16_t)module;
    } else if (module <= PMU_BAT2DIG) {
        return (uint16_t)PMU_REG_USB_CFG + (uint16_t)(module - PMU_USB);
    } else if (module == PMU_DIG_L) {
        return PMU_REG_PU_LDO;
    } else {
        ASSERT(false, "%s: Bad module! module=%d", __func__, module);
    }
}

#ifdef RC_CLK_ENABLE
static inline uint16_t pmu_ext_get_module_rc_volt_addr(enum PMU_MODULE_T module)
{
     if (module == PMU_IO || module == PMU_ANA) {
        return PMU1806_REG_LDO_VOLT_RC_71;
    } else if (module == PMU_BAT2DIG || module == PMU_DIG_L) {
        return PMU1806_REG_VCORE_VOLT_RC;
    } else if (module == PMU_USB || module == PMU_MEM) {
        return PMU1806_REG_USB_MEM_VOLT_RC;
    } else if (module == PMU_SENSOR) {
        return PMU1809_REG_LDO_VSENSOR_VOLT_RC;
    } else {
        ASSERT(false, "%s: Bad module! module=%d", __func__, module);
    }
}
#endif

static void pmu_ext_module_get_volt(unsigned char module, unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    unsigned short val;
    unsigned short module_address;
    unsigned short module_address_lp = 0;
    const struct PMU_MODULE_CFG_T *module_cfg_p = &pmu_module_cfg[(enum PMU_MODULE_T)module];

    if (module == PMU_ANA || module == PMU_MEM || module == PMU_BAT2DIG) {
        module_address = pmu_ext_get_module_addr((enum PMU_MODULE_T)module);
    } else if (module == PMU_DIG_L) {
        module_address = REG_LDO_DIG_L_CFG;
    } else if (module == PMU_IO) {
        module_address = PMU1809_REG_LDO_VIO_VOLT;
        module_address_lp = PMU1809_REG_LDO_VIO_VOLT_LP;
    } else if (module == PMU_SENSOR) {
        module_address = PMU1809_REG_LDO_VSENSOR_VOLT;
        module_address_lp = PMU1809_REG_LDO_VSENSOR_VOLT_LP;
    } else if (module == PMU_USB) {
        module_address = PMU1809_REG_LDO_VUSB_VOLT;
        module_address_lp = PMU1809_REG_LDO_VUSB_VOLT_LP;
    } else {
        ASSERT(false, "%s: Bad module! module=%d", __func__, module);
    }

    if (module_address_lp) {
        pmu_read(module_address, &val);
        if (normal_vp) {
            *normal_vp = (val & module_cfg_p->vbit_normal_mask) >> module_cfg_p->vbit_normal_shift;
        }
        pmu_read(module_address_lp, &val);
        if (dsleep_vp) {
            *dsleep_vp = (val & module_cfg_p->vbit_dsleep_mask) >> module_cfg_p->vbit_dsleep_shift;
        }
    } else {
        pmu_read(module_address, &val);
        if (normal_vp) {
            *normal_vp = (val & module_cfg_p->vbit_normal_mask) >> module_cfg_p->vbit_normal_shift;
        }
        if (dsleep_vp) {
            *dsleep_vp = (val & module_cfg_p->vbit_dsleep_mask) >> module_cfg_p->vbit_dsleep_shift;
        }
    }
}

static void pmu_ext_module_set_volt(unsigned char module, unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v)
{
    unsigned short val;
    unsigned short module_address;
    unsigned short module_address_lp = 0;
    const struct PMU_MODULE_CFG_T *module_cfg_p = &pmu_module_cfg[(enum PMU_MODULE_T)module];

    if (module == PMU_ANA || module == PMU_MEM || module == PMU_BAT2DIG) {
        module_address = pmu_ext_get_module_addr((enum PMU_MODULE_T)module);
    } else if (module == PMU_DIG_L) {
        module_address = REG_LDO_DIG_L_CFG;
    } else if (module == PMU_IO) {
        module_address = PMU1809_REG_LDO_VIO_VOLT;
        module_address_lp = PMU1809_REG_LDO_VIO_VOLT_LP;
    } else if (module == PMU_SENSOR) {
        module_address = PMU1809_REG_LDO_VSENSOR_VOLT;
        module_address_lp = PMU1809_REG_LDO_VSENSOR_VOLT_LP;
    } else if (module == PMU_USB) {
        module_address = PMU1809_REG_LDO_VUSB_VOLT;
        module_address_lp = PMU1809_REG_LDO_VUSB_VOLT_LP;
    } else {
        ASSERT(false, "%s: Bad module! module=%d", __func__, module);
    }

    if (false
#ifdef VSENSOR_SLEEP_OFF
        || module == PMU_SENSOR
#endif
#ifdef VUSB_SLEEP_OFF
        || module == PMU_USB
#endif
#ifdef VIO_SLEEP_OFF
        || module == PMU_IO
#endif
    ) {
        // Ensure hw ramp work
        dsleep_v = 0;
    }

    if (module_address_lp) {
        pmu_read(module_address, &val);
        val &= ~module_cfg_p->vbit_normal_mask;
        val |= (normal_v << module_cfg_p->vbit_normal_shift) & module_cfg_p->vbit_normal_mask;
        pmu_write(module_address, val);

        pmu_read(module_address_lp, &val);
        val &= ~module_cfg_p->vbit_dsleep_mask;
        val |= (dsleep_v << module_cfg_p->vbit_dsleep_shift) & module_cfg_p->vbit_dsleep_mask;
        pmu_write(module_address_lp, val);
    } else {
        pmu_read(module_address, &val);
        val &= ~module_cfg_p->vbit_normal_mask;
        val |= (normal_v << module_cfg_p->vbit_normal_shift) & module_cfg_p->vbit_normal_mask;
        val &= ~module_cfg_p->vbit_dsleep_mask;
        val |= (dsleep_v << module_cfg_p->vbit_dsleep_shift) & module_cfg_p->vbit_dsleep_mask;
        pmu_write(module_address, val);
    }

#ifdef RC_CLK_ENABLE
    module_address = pmu_ext_get_module_rc_volt_addr((enum PMU_MODULE_T)module);

    pmu_read(module_address, &val);
    val &= ~module_cfg_p->vbit_rc_mask;
    val |= (rc_v << module_cfg_p->vbit_rc_shift) & module_cfg_p->vbit_rc_mask;
    pmu_write(module_address, val);
#endif
}

static void pmu_ext_module_config(unsigned char module, unsigned short is_manual, unsigned short ldo_on,
                                    unsigned short lp_mode, unsigned short dpmode)
{
    unsigned short val;
    unsigned short module_address;
    const struct PMU_MODULE_CFG_T *module_cfg_p = &pmu_module_cfg[(enum PMU_MODULE_T)module];

    if (ldo_on) {
        if (module == PMU_IO && vio_pulldown) {
            pmu_read(PMU_REG_VIO_PULLDOWN, &val);
            val &= ~REG_LDO_VIO_PULLDOWN;
            pmu_write(PMU_REG_VIO_PULLDOWN, val);
        } else if (module == PMU_USB && vusb_pulldown) {
            pmu_read(PMU_REG_VUSB_PULLDOWN, &val);
            val &= ~REG_LDO_VUSB_PULLDOWN;
            pmu_write(PMU_REG_VUSB_PULLDOWN, val);
        } else if (module == PMU_SENSOR && vsensor_pulldown) {
            pmu_read(PMU_REG_VSENSOR_PULLDOWN, &val);
            val &= ~REG_LDO_PULLDOWN_VSENSOR;
            pmu_write(PMU_REG_VSENSOR_PULLDOWN, val);
        }
    }

    if (module == PMU_ANA) {
        module_address = PMU_REG_BIAS_CFG;
    } else {
        module_address = pmu_ext_get_module_addr((enum PMU_MODULE_T)module);
    }

    pmu_read(module_address, &val);
    if (is_manual) {
        val |= module_cfg_p->pu_dr;
    } else {
        val &= ~module_cfg_p->pu_dr;
    }
    if (ldo_on) {
        val |= module_cfg_p->pu;
    } else {
        val &= ~module_cfg_p->pu;
    }
    pmu_write(module_address, val);

    if (module == PMU_ANA) {
        module_address = pmu_ext_get_module_addr((enum PMU_MODULE_T)module);
        pmu_read(module_address, &val);
    }

    val |= module_cfg_p->lp_en_dr | module_cfg_p->lp_en;

    if (dpmode) {
        val |= module_cfg_p->pu_dsleep;
    } else {
        val &= ~module_cfg_p->pu_dsleep;
    }

    if (false
#ifdef VSENSOR_SLEEP_OFF
        || module == PMU_SENSOR
#endif
#ifdef VUSB_SLEEP_OFF
        || module == PMU_USB
#endif
#ifdef VIO_SLEEP_OFF
        || module == PMU_IO
#endif
    ) {
        if (ldo_on) {
            val &= ~(module_cfg_p->pu_dr | module_cfg_p->pu_dsleep);
        }
    }
    pmu_write(module_address, val);

    if (!ldo_on) {
        if (module == PMU_IO && vio_pulldown) {
            pmu_read(PMU_REG_VIO_PULLDOWN, &val);
            val |= REG_LDO_VIO_PULLDOWN;
            pmu_write(PMU_REG_VIO_PULLDOWN, val);
        } else if (module == PMU_USB && vusb_pulldown) {
            pmu_read(PMU_REG_VUSB_PULLDOWN, &val);
            val |= REG_LDO_VUSB_PULLDOWN;
            pmu_write(PMU_REG_VUSB_PULLDOWN, val);
        } else if (module == PMU_SENSOR && vsensor_pulldown) {
            pmu_read(PMU_REG_VSENSOR_PULLDOWN, &val);
            val |= REG_LDO_PULLDOWN_VSENSOR;
            pmu_write(PMU_REG_VSENSOR_PULLDOWN, val);
        }
    }
}

#ifdef PMU_FORCE_LP_MODE
static void pmu_ext_module_force_lp_config(void)
{
    uint16_t val, tmp;
    uint16_t module_address;
    enum PMU_MODULE_T module;
    bool ldo_on;
    const struct PMU_MODULE_CFG_T *module_cfg_p;

    for (module = 0; module < PMU_MODULE_QTY; module++) {
        module_cfg_p = &pmu_module_cfg[(enum PMU_MODULE_T)module];
        module_address = pmu_ext_get_module_addr((enum PMU_MODULE_T)module);

        pmu_read(module_address, &val);
        if (module == PMU_ANA) {
            pmu_read(PMU_REG_BIAS_CFG, &tmp);
            ldo_on = !!(tmp & module_cfg_p->pu);
        } else {
            ldo_on = !!(val & module_cfg_p->pu);
        }

        val |= module_cfg_p->lp_en_dr;
        if (ldo_on) {
            val |= module_cfg_p->lp_en;
        } else {
            val &= ~module_cfg_p->lp_en;
        }
        pmu_write(module_address, val);

        if (module == PMU_DIG_L && ldo_on) {
            hal_sys_timer_delay_us(100);
        }
    }
}

static void pmu_ext_big_bandgap_enable(enum PMU_BIG_BANDGAP_USER_T user, int enable)
{
    uint16_t val, val_vtoi;

    bool update = false;

    if (enable) {
        if (big_bandgap_user_map == 0) {
            update = true;
        }
        big_bandgap_user_map |= user;
    } else {
        if (big_bandgap_user_map & user) {
            big_bandgap_user_map &= ~user;
            if (big_bandgap_user_map == 0) {
                update = true;
            }
        }
    }

    if (!update) {
        return;
    }

    pmu_read(PMU_REG_BIAS_CFG, &val);
    val |= BG_CONSTANT_GM_BIAS_DR | BG_CORE_EN_DR;
    pmu_read(PMU1806_REG_VTOI_CFG, &val_vtoi);
    val_vtoi |= BG_VTOI_EN_DR;
    if (enable) {
        val |= BG_CONSTANT_GM_BIAS_REG | BG_CORE_EN_REG;
        val_vtoi |= BG_VTOI_EN_REG;
    } else {
        val &= ~(BG_CONSTANT_GM_BIAS_REG | BG_CORE_EN_REG);
        val_vtoi &= ~BG_VTOI_EN_REG;
    }
    pmu_write(PMU_REG_BIAS_CFG, val);
    pmu_write(PMU1806_REG_VTOI_CFG, val_vtoi);
    if (enable) {
        hal_sys_timer_delay_us(PMU_BIG_BG_STABLE_TIME_US);
    }
}

static void pmu_ext_bandgap_cfg_reset(void)
{
    uint16_t val;
    uint16_t val_vtoi;
    uint16_t val_vref;

    pmu_read(PMU_REG_BIAS_CFG, &val);
    val |= PU_BIAS_LDO_DR | BG_CONSTANT_GM_BIAS_DR | BG_CORE_EN_DR | BG_NOTCH_EN_DR | BG_VBG_SEL_DR |
        PU_BIAS_LDO_REG | BG_CONSTANT_GM_BIAS_REG | BG_CORE_EN_REG | BG_NOTCH_EN_REG;
    pmu_write(PMU_REG_BIAS_CFG, val);

    pmu_read(PMU1806_REG_VTOI_CFG, &val_vtoi);
    val_vtoi |= BG_VTOI_EN_DR | BG_VTOI_EN_REG;
    pmu_write(PMU1806_REG_VTOI_CFG, val_vtoi);

    pmu_read(PMU1809_REG_VBG_VREF_CFG, &val_vref);
    val_vref &= ~(BG_VREF_SEL_DR | BG_VREF_GEN_EN_DR);
    pmu_write(PMU1809_REG_VBG_VREF_CFG, val_vref);

    hal_sys_timer_delay_us(PMU_BIG_BG_STABLE_TIME_US);

    val |= BG_VBG_SEL_REG;
    pmu_write(PMU_REG_BIAS_CFG, val);
}
#endif

static void pmu_ext_ldo_mode_en(enum PMU_POWER_MODE_T mode)
{
    unsigned short val;

    // Enable vana ldo
    pmu_ext_module_config(PMU_ANA,PMU_AUTO_MODE,PMU_LDO_ON,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);
    // Enable vcore ldo
    pmu_ext_module_config(PMU_BAT2DIG,PMU_AUTO_MODE,PMU_LDO_ON,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);

    // Setup 1809 VBAT2VCORE need more time
    hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US << 1);

    // Disable vcore dcdc
    pmu_read(PMU_REG_DCDC_DIG_EN, &val);
    val = (val & ~REG_PU_BUCK_VCORE) | REG_PU_BUCK_VCORE_DR;
    pmu_write(PMU_REG_DCDC_DIG_EN, val);

    // Disable vana dcdc
    pmu_read(PMU_REG_DCDC_ANA_EN, &val);
    val = (val & ~REG_PU_BUCK_VANA) | REG_PU_BUCK_VANA_DR;
    pmu_write(PMU_REG_DCDC_ANA_EN, val);
}

static void pmu_ext_dcdc_ana_mode_en(enum PMU_POWER_MODE_T mode)
{
    unsigned short val;

    if (mode == PMU_POWER_MODE_DIG_DCDC) {
        // Enable vcore ldo
        pmu_ext_module_config(PMU_BAT2DIG,PMU_AUTO_MODE,PMU_LDO_ON,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_ON);
        hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);

        // Disable vcore dcdc
        pmu_read(PMU_REG_DCDC_DIG_EN, &val);
        val = (val & ~REG_PU_BUCK_VCORE) | REG_PU_BUCK_VCORE_DR;
        pmu_write(PMU_REG_DCDC_DIG_EN, val);
    } else {
        // Enable vana dcdc
        pmu_read(PMU_REG_DCDC_ANA_EN, &val);
        val |= REG_PU_BUCK_VANA_DR | REG_PU_BUCK_VANA;
        pmu_write(PMU_REG_DCDC_ANA_EN, val);
        hal_sys_timer_delay_us(PMU_DCDC_PU_STABLE_TIME_US);

        // Disable vana ldo
        pmu_ext_module_config(PMU_ANA,PMU_MANUAL_MODE,PMU_LDO_OFF,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_OFF);
    }
}

static void pmu_ext_vcore_l_bypass_cfg(bool bypass, bool auto_mode)
{
    uint16_t val;

    pmu_read(PMU_REG_LDO_VCORE_L, &val);
    if (bypass) {
        if (auto_mode) {
            val = (val & ~REG_LDO_VCORE_L1_BYPASS_DR) | REG_LDO_VCORE_L1_BYPASS_SEL | REG_LDO_VCORE_L1_BYPASS;
        } else {
            val = (val & ~REG_LDO_VCORE_L1_BYPASS_SEL) | REG_LDO_VCORE_L1_BYPASS | REG_LDO_VCORE_L1_BYPASS_DR;
        }
    } else {
        val = (val & ~(REG_LDO_VCORE_L1_BYPASS_SEL | REG_LDO_VCORE_L1_BYPASS)) | REG_LDO_VCORE_L1_BYPASS_DR;
    }
    pmu_write(PMU_REG_LDO_VCORE_L, val);
}

static void pmu_ext_dcdc_dual_mode_en(enum PMU_POWER_MODE_T mode)
{
    unsigned short val;

    // Enable vana dcdc
    pmu_read(PMU_REG_DCDC_ANA_EN, &val);
    val |= REG_PU_BUCK_VANA_DR | REG_PU_BUCK_VANA;
    pmu_write(PMU_REG_DCDC_ANA_EN, val);

    // Enable vcore dcdc
    pmu_read(PMU_REG_DCDC_DIG_EN, &val);
    val |= REG_PU_BUCK_VCORE_DR | REG_PU_BUCK_VCORE;
    pmu_write(PMU_REG_DCDC_DIG_EN, val);

    hal_sys_timer_delay_us(PMU_DCDC_PU_STABLE_TIME_US);

    // Disable vana ldo
    pmu_ext_module_config(PMU_ANA,PMU_MANUAL_MODE,PMU_LDO_OFF,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_OFF);
    // Disable vcore ldo
    pmu_ext_module_config(PMU_BAT2DIG,PMU_MANUAL_MODE,PMU_LDO_OFF,PMU_LP_MODE_ON,PMU_DSLEEP_MODE_OFF);
}

static void pmu_ext_dcdc_hppa_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    unsigned short val;

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, &val);
    if (normal_vp) {
        *normal_vp = GET_BITFIELD(val, REG_BUCK_VHPPA_VBIT_NORMAL);
    }
    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_LP, &val);
    if (dsleep_vp) {
        *dsleep_vp = GET_BITFIELD(val, REG_BUCK_VHPPA_VBIT_DSLEEP);
    }
}

static void pmu_ext_dcdc_hppa_set_volt(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v)
{
    unsigned short val;

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, &val);
    val = SET_BITFIELD(val, REG_BUCK_VHPPA_VBIT_NORMAL, normal_v);
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, val);

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_LP, &val);
    val = SET_BITFIELD(val, REG_BUCK_VHPPA_VBIT_DSLEEP, dsleep_v);
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_LP, val);

#ifdef RC_CLK_ENABLE
    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_RC, &val);
    val = SET_BITFIELD(val, REG_BUCK_VHPPA_VBIT_RC, rc_v);
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_RC, val);
#endif
}

static void pmu_ext_dcdc_hppa_en(int enable)
{
    uint16_t val;

    pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, &val);
    val |= PMU1806P_REG_PU_BUCK_VHPPA_DR;
    if (enable) {
        val |= PMU1806P_REG_PU_BUCK_VHPPA;
    } else {
        val &= ~PMU1806P_REG_PU_BUCK_VHPPA;
    }
    pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, val);

    if (enable) {
        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, &val);
        val |= REG_BUCK_VHPPA_VCOMP_VSEL_NORMAL;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, val);

        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_LP, &val);
        val |= REG_BUCK_VHPPA_VCOMP_VSEL_DSLEEP;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_LP, val);

        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_RC, &val);
        val |= REG_BUCK_VHPPA_VCOMP_VSEL_RC;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_RC, val);
    } else {
        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, &val);
        val &= ~REG_BUCK_VHPPA_VCOMP_VSEL_NORMAL;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_ACT, val);

        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_LP, &val);
        val &= ~REG_BUCK_VHPPA_VCOMP_VSEL_DSLEEP;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_LP, val);

        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_RC, &val);
        val &= ~REG_BUCK_VHPPA_VCOMP_VSEL_RC;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_RC, val);
    }

    if (enable) {
        hal_sys_timer_delay_us(PMU_DCDC_PU_STABLE_TIME_US);
    }
}

static void pmu_ext_dcdc_ana_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    unsigned short val;

    pmu_read(PMU_REG_DCDC_ANA_VOLT, &val);
    if (normal_vp) {
        *normal_vp = GET_BITFIELD(val, REG_DCDC2_VBIT_NORMAL);
    }
    if (dsleep_vp) {
        *dsleep_vp = GET_BITFIELD(val, REG_DCDC2_VBIT_DSLEEP);
    }
}

static void pmu_ext_dcdc_ana_set_volt(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v)
{
    unsigned short val;

    pmu_read(PMU_REG_DCDC_ANA_VOLT, &val);
    val = SET_BITFIELD(val, REG_DCDC2_VBIT_NORMAL, normal_v);
    val = SET_BITFIELD(val, REG_DCDC2_VBIT_DSLEEP, dsleep_v);
    pmu_write(PMU_REG_DCDC_ANA_VOLT, val);

#ifdef RC_CLK_ENABLE
    pmu_read(PMU1806_REG_ANA_VOLT_RC, &val);
    val = SET_BITFIELD(val, REG_DCDC2_VBIT_RC, rc_v);
    pmu_write(PMU1806_REG_ANA_VOLT_RC, val);
#endif
}

static void pmu_ext_dcdc_dig_set_volt(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v)
{
    unsigned short val;

    val = 0;
    val = SET_BITFIELD(val, REG_DCDC1_VBIT_NORMAL, normal_v);
    val = SET_BITFIELD(val, REG_DCDC1_VBIT_DSLEEP, dsleep_v);
    pmu_write(PMU_REG_DCDC_DIG_VOLT, val);

#ifdef RC_CLK_ENABLE
    pmu_read(PMU1806_REG_DIG_VOLT_RC, &val);
    val = SET_BITFIELD(val, REG_DCDC1_VBIT_RC, rc_v);
    pmu_write(PMU1806_REG_DIG_VOLT_RC, val);
#endif
}

static void pmu_ext_dcdc_dig_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    unsigned short val;

    pmu_read(PMU_REG_DCDC_DIG_VOLT, &val);
    if (normal_vp) {
        *normal_vp = GET_BITFIELD(val, REG_DCDC1_VBIT_NORMAL);
    }
    if (dsleep_vp) {
        *dsleep_vp = GET_BITFIELD(val, REG_DCDC1_VBIT_DSLEEP);
    }
}

static void pmu_ext_buck_vext_set_volt(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v)
{
    unsigned short val;

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_ACT, &val);
    val = SET_BITFIELD(val, REG_BUCK_VEXT_VBIT_NORMAL, normal_v);
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_ACT, val);

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_LP, &val);
    val = SET_BITFIELD(val, REG_BUCK_VEXT_VBIT_DSLEEP, dsleep_v);
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_LP, val);

#ifdef RC_CLK_ENABLE
    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_RC, &val);
    val = SET_BITFIELD(val, REG_BUCK_VEXT_VBIT_RC, rc_v);
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_RC, val);
#endif
}

static void pmu_ext_buck_vext_get_volt(unsigned short *normal_vp, unsigned short *dsleep_vp)
{
    unsigned short val;

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_ACT, &val);
    if (normal_vp) {
        *normal_vp = GET_BITFIELD(val, REG_BUCK_VEXT_VBIT_NORMAL);
    }
    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_LP, &val);
    if (dsleep_vp) {
        *dsleep_vp = GET_BITFIELD(val, REG_BUCK_VEXT_VBIT_DSLEEP);
    }
}

static void pmu_ext_sleep_en(unsigned char sleep_en)
{
    unsigned short val;

    pmu_read(PMU_REG_SLEEP_CFG, &val);
    if (sleep_en) {
        val |= SLEEP_ALLOW;
    } else {
        val &= ~SLEEP_ALLOW;
    }
    pmu_write(PMU_REG_SLEEP_CFG, val);

    pmu_read(PMU1806_REG_SLEEP_CFG_RC, &val);
    if (sleep_en) {
        val |= RCSLEEP_ALLOW;
    } else {
        val &= ~RCSLEEP_ALLOW;
    }
    pmu_write(PMU1806_REG_SLEEP_CFG_RC, val);
}

static void pmu_ext_sleep(uint16_t ramp_map)
{
    uint16_t val;

    if (ramp_map & PMU_RAMP_MAP_VCORE) {
        pmu_read(PMU1809_REG_BUCK_VCORE_RAMP_CFG, &val);
        val |= REG_BUCK_VCORE_RAMP_EN;
        pmu_write(PMU1809_REG_BUCK_VCORE_RAMP_CFG, val);
    }

    if (ramp_map & PMU_RAMP_MAP_VANA) {
        pmu_read(PMU1809_REG_BUCK_VANA_RAMP_CFG, &val);
        val |= REG_BUCK_VANA_RAMP_EN;
        pmu_write(PMU1809_REG_BUCK_VANA_RAMP_CFG, val);
    }

    if (ramp_map & PMU_RAMP_MAP_VHPPA) {
        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, &val);
        val |= PMU1806P_REG_BUCK_VHPPA_RAMP_EN;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, val);
    }

    if (ramp_map & RAMP_MAP_BUCK_VEXT) {
        pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D5, &val);
        val |= REG_BUCK_VEXT_RAMP_EN;
        pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D5, val);
    }

#if defined(SPLIT_CORE_M_CORE_L) && !defined(PMU_ITN_DIG_L_ON)
    if (ramp_map & PMU_RAMP_MAP_VCORE_L) {
        pmu_read(PMU1809_REG_LDO_VMEM_VCORE_RAMP_CFG, &val);
        val |= REG_LDO_VCORE_L1_RAMP_EN;
        pmu_write(PMU1809_REG_LDO_VMEM_VCORE_RAMP_CFG, val);
    }
#endif
}

static void pmu_ext_wakeup(uint16_t ramp_map)
{
    uint16_t val;

    if (ramp_map & PMU_RAMP_MAP_VCORE) {
        pmu_read(PMU1809_REG_BUCK_VCORE_RAMP_CFG, &val);
        val &= ~REG_BUCK_VCORE_RAMP_EN;
        pmu_write(PMU1809_REG_BUCK_VCORE_RAMP_CFG, val);
    }

    if (ramp_map & PMU_RAMP_MAP_VANA) {
        pmu_read(PMU1809_REG_BUCK_VANA_RAMP_CFG, &val);
        val &= ~REG_BUCK_VANA_RAMP_EN;
        pmu_write(PMU1809_REG_BUCK_VANA_RAMP_CFG, val);
    }

    if (ramp_map & PMU_RAMP_MAP_VHPPA) {
        pmu_read(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, &val);
        val &= ~PMU1806P_REG_BUCK_VHPPA_RAMP_EN;
        pmu_write(PMU1806P_REG_BUCK_VHPPA_CFG_1E5, val);
    }

    if (ramp_map & RAMP_MAP_BUCK_VEXT) {
        pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D5, &val);
        val &= ~REG_BUCK_VEXT_RAMP_EN;
        pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D5, val);
    }

#if defined(SPLIT_CORE_M_CORE_L) && !defined(PMU_ITN_DIG_L_ON)
    if (ramp_map & PMU_RAMP_MAP_VCORE_L) {
        pmu_read(PMU1809_REG_LDO_VMEM_VCORE_RAMP_CFG, &val);
        val &= ~REG_LDO_VCORE_L1_RAMP_EN;
        pmu_write(PMU1809_REG_LDO_VMEM_VCORE_RAMP_CFG, val);
    }
#endif
}

static void pmu_ext_charger_init(void)
{
    unsigned short readval_cfg;
    uint32_t lock;

    lock = int_lock();
    pmu_read(PMU_REG_CHARGER_CFG, &readval_cfg);
    readval_cfg &= ~(REG_CHARGE_IN_INTR_MSK | REG_CHARGE_OUT_INTR_MSK |
        REG_AC_ON_OUT_EN | REG_AC_ON_IN_EN | REG_CHARGE_INTR_EN);
    pmu_write(PMU_REG_CHARGER_CFG ,readval_cfg);
    int_unlock(lock);

    // PMU irqs cannot be cleared by PMU soft reset
    pmu_read(PMU_REG_CHARGER_STATUS, &readval_cfg);
    pmu_write(PMU_REG_CHARGER_STATUS, readval_cfg);
    pmu_read(PMU_REG_INT_STATUS, &readval_cfg);
    pmu_write(PMU_REG_INT_CLR, readval_cfg);

    hal_sys_timer_delay(MS_TO_TICKS(1));

    lock = int_lock();
    pmu_read(PMU_REG_CHARGER_CFG, &readval_cfg);
    readval_cfg |= REG_AC_ON_OUT_EN | REG_AC_ON_IN_EN | REG_CHARGE_INTR_EN;
    readval_cfg = SET_BITFIELD(readval_cfg, REG_AC_ON_DB_VALUE, 8);
    pmu_write(PMU_REG_CHARGER_CFG ,readval_cfg);
    int_unlock(lock);
}

static enum PMU_CHARGER_STATUS_T pmu_ext_charger_get_status(void)
{
    unsigned short readval;
    enum PMU_CHARGER_STATUS_T status;

    pmu_read(PMU_REG_CHARGER_STATUS, &readval);
    if (readval & AC_ON)
        status = PMU_CHARGER_PLUGIN;
    else
        status = PMU_CHARGER_PLUGOUT;

    return status;
}

static void pmu_ext_charger_irq_handler(uint16_t irq_status)
{
    enum PMU_CHARGER_STATUS_T status = PMU_CHARGER_UNKNOWN;

    PMU_DEBUG_TRACE(3,"%s REG_%02X=0x%04X", __func__, PMU_REG_CHARGER_STATUS, irq_status);

    if ((irq_status & (AC_ON_DET_IN_MASKED | AC_ON_DET_OUT_MASKED)) == 0){
        PMU_DEBUG_TRACE(1,"%s SKIP", __func__);
        return;
    } else if ((irq_status & (AC_ON_DET_IN_MASKED | AC_ON_DET_OUT_MASKED)) ==
            (AC_ON_DET_IN_MASKED | AC_ON_DET_OUT_MASKED)) {
        PMU_DEBUG_TRACE(1,"%s DITHERING", __func__);
        hal_sys_timer_delay(2);
    } else {
        PMU_DEBUG_TRACE(1,"%s NORMAL", __func__);
    }

    status = pmu_ext_charger_get_status();

    if (charger_irq_handler) {
        charger_irq_handler(status);
    }
}

static void pmu_ext_charger_set_irq_handler(PMU_CHARGER_IRQ_HANDLER_T handler)
{
    uint32_t lock;
    uint16_t val;

    charger_irq_handler = handler;

    lock = int_lock();
    pmu_read(PMU_REG_CHARGER_CFG, &val);
    if (handler) {
        val |= REG_CHARGE_IN_INTR_MSK | REG_CHARGE_OUT_INTR_MSK;
    } else {
        val &= ~(REG_CHARGE_IN_INTR_MSK | REG_CHARGE_OUT_INTR_MSK);
    }
    pmu_write(PMU_REG_CHARGER_CFG, val);
    pmu_ext_set_irq_unified_handler(PMU_IRQ_TYPE_CHARGER, handler ? pmu_ext_charger_irq_handler : NULL);
    int_unlock(lock);
}

static int pmu_ext_capsensor_set_irq_handler(PMU_CAP_IRQ_HANDLER_T handler)
{
    return 0;
}

static int pmu_ext_pwrkey_set_irq(enum HAL_PWRKEY_IRQ_T type)
{
    uint16_t val;
    uint16_t int_en;

    if (type == HAL_PWRKEY_IRQ_NONE) {
        // Clear existing IRQs
        pmu_write(PMU_REG_CHARGER_STATUS, (POWER_ON_PRESS | POWER_ON_RELEASE));
        // Disable future IRQs
        int_en = 0;
    } else if (type == HAL_PWRKEY_IRQ_FALLING_EDGE) {
        int_en = POWERON_PRESS_EN;
    } else if (type == HAL_PWRKEY_IRQ_RISING_EDGE) {
        int_en = POWERON_RELEASE_EN;
    } else if (type == HAL_PWRKEY_IRQ_BOTH_EDGE) {
        int_en = POWERON_PRESS_EN | POWERON_RELEASE_EN;
    } else {
        return 1;
    }

    pmu_read(PMU_REG_SLEEP_CFG, &val);
    val = (val & ~(POWERON_PRESS_EN | POWERON_RELEASE_EN)) | int_en;
    pmu_write(PMU_REG_SLEEP_CFG, val);

    return 0;
}

static bool pmu_ext_pwrkey_pressed(void)
{
    uint16_t val;

    pmu_read(PMU_REG_CHARGER_STATUS, &val);

    return !!(val & POWER_ON);
}

static enum HAL_PWRKEY_IRQ_T pmu_ext_pwrkey_irq_value_to_state(uint16_t irq_status)
{
    enum HAL_PWRKEY_IRQ_T state = HAL_PWRKEY_IRQ_NONE;

    if (irq_status & POWER_ON_PRESS) {
        state |= HAL_PWRKEY_IRQ_FALLING_EDGE;
    }

    if (irq_status & POWER_ON_RELEASE) {
        state |= HAL_PWRKEY_IRQ_RISING_EDGE;
    }

    return state;
}

static void pmu_ext_pwrkey_hw_reset_enable(uint8_t seconds)
{
    uint16_t val;
    uint32_t lock;
    const int sample_clk_freq_hz = 4;

    seconds *= sample_clk_freq_hz;
    if (seconds > 60) {
        seconds = 60;
    }

#ifdef SIMU
    pmu_write(PMU_REG_DIV_HW_RESET_CFG, 32 / sample_clk_freq_hz - 2);
#else
    pmu_write(PMU_REG_DIV_HW_RESET_CFG, CONFIG_SYSTICK_HZ / sample_clk_freq_hz * 2 - 2);
#endif

    lock = int_lock();
    pmu_read(PMU_REG_WDT_CFG, &val);
    val = SET_BITFIELD(val, REG_HW_RESET_TIME, seconds) | REG_HW_RESET_EN;
    pmu_write(PMU_REG_WDT_CFG, val);
    int_unlock(lock);
}

static void pmu_ext_pwrkey_hw_reset_disable(void)
{
    uint16_t val;

    pmu_read(PMU_REG_WDT_CFG, &val);
    val &= ~REG_HW_RESET_EN;
    pmu_write(PMU_REG_WDT_CFG, val);
}

static void pmu_ext_codec_mic_bias_noremap_enable(uint32_t map, int enable)
{
    uint16_t val;
    int i;
    enum PMU_REG_T bias_reg;
    uint16_t ldo_en;
    uint16_t ldo_mask;
    uint8_t vmic_num;

    vmic_num = MAX_VMIC_CH_NUM;

    ldo_en = 0;
    ldo_mask = 0;
    for (i = 0; i < vmic_num; i++) {
        if ((map & (AUD_VMIC_MAP_VMIC1 << i)) == 0) {
            continue;
        }
        bias_reg = (enum PMU_REG_T)(PMU_REG_MIC_BIAS_A + i);
        pmu_read(bias_reg, &val);
        if (enable) {
            ldo_en |= (REG_MIC_LDOA_EN >> i);
            val |= REG_MIC_BIASA_EN;
        } else {
            ldo_mask |= (REG_MIC_LDOA_EN >> i);
            val &= ~REG_MIC_BIASA_EN;
        }
        pmu_write(bias_reg, val);
    }
    if (ldo_en || ldo_mask) {
        pmu_read(PMU_REG_MIC_LDO_EN, &val);
        val = (val & ~ldo_mask) | ldo_en;
        pmu_write(PMU_REG_MIC_LDO_EN, val);
    }
}

static void pmu_ext_codec_mic_bias_set_volt(uint32_t map, uint32_t mv)
{
    uint16_t val;
    int i;
    enum PMU_REG_T bias_reg;
    uint8_t volt;
    uint8_t res;
    uint8_t vmic_num;
    uint8_t step;

    map = pmu_codec_mic_bias_remap(map);

    vmic_num = MAX_VMIC_CH_NUM;

    step = 30;

    if (mv < 1600 + step / 2) {
        volt = PMU_VMIC_1_6V;
    } else {
        volt = (mv - 1600 + step / 2) / step + PMU_VMIC_1_6V;
    }

    if (vcodec_mv < 1800) {
        volt += 3;
    }

    if (volt > PMU_VMIC_VBIT_MAX) {
        volt = PMU_VMIC_VBIT_MAX;
    }

    res = PMU_VMIC_RES_3_3V;

    for (i = 0; i < vmic_num; i++) {
        if ((map & (AUD_VMIC_MAP_VMIC1 << i)) == 0) {
            continue;
        }
        bias_reg = (enum PMU_REG_T)(PMU_REG_MIC_BIAS_A + i);
        static uint8_t cfg_ldo_res = 0;

        if ((cfg_ldo_res & (1 << i)) == 0) {
            pmu_read(bias_reg, &val);
            val = SET_BITFIELD(val, REG_MIC_LDOA_RES, res);
            pmu_write(bias_reg, val);
            cfg_ldo_res |= (1 << i);
        }

        bias_reg = (enum PMU_REG_T)(PMU1809_REG_MIC_BIASA_VCORE_CFG + i);
        pmu_read(bias_reg, &val);
        val = SET_BITFIELD(val, PMU1809_REG_MIC_BIASA_VSEL, volt);
        pmu_write(bias_reg, val);
    }
}

static void pmu_ext_led_set_hiz(enum HAL_GPIO_PIN_T pin)
{
    uint16_t val1, val2;
    uint32_t lock;

    if (pin == HAL_GPIO_PIN_LED1 || pin == HAL_GPIO_PIN_LED2) {
        lock = int_lock();
        pmu_read(PMU_REG_MIC_LDO_EN, &val1);
        pmu_read(PMU_REG_LED_CFG, &val2);
        if (pin == HAL_GPIO_PIN_LED1) {
            val1 &= ~REG_LED_IO1_RX_EN;
            val2 = (val2 | REG_LED_IO1_PU | REG_LED_IO1_OENB) & ~(REG_LED_IO1_PUEN | REG_LED_IO1_PDEN);
        } else {
            val1 &= ~REG_LED_IO2_RX_EN;
            val2 = (val2 | REG_LED_IO2_PU | REG_LED_IO2_OENB) & ~(REG_LED_IO2_PUEN | REG_LED_IO2_PDEN);
        }
        pmu_write(PMU_REG_MIC_LDO_EN, val1);
        pmu_write(PMU_REG_LED_CFG, val2);
        int_unlock(lock);
    } else if (pin == HAL_GPIO_PIN_LED3) {
        lock = int_lock();
        pmu_read(PMU_REG_GPIO3_CONFIG, &val1);
        val1 &= ~REG_GPIO3_RX_EN;
        val1 = (val1 | REG_GPIO3_PU | REG_GPIO3_OENB) & ~(REG_GPIO3_RPU | REG_GPIO3_RPD);
        pmu_write(PMU_REG_GPIO3_CONFIG, val1);
        int_unlock(lock);
    }
}

static void pmu_ext_led_set_direction(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir)
{
    uint16_t val;
    uint16_t val_rx;
    uint32_t lock;

    if (pin == HAL_GPIO_PIN_LED1 || pin == HAL_GPIO_PIN_LED2) {
        lock = int_lock();
        pmu_read(PMU_REG_LED_CFG, &val);
        pmu_read(PMU_REG_MIC_LDO_EN, &val_rx);
        if (pin == HAL_GPIO_PIN_LED1) {
            val |= REG_LED_IO1_PU;
            if (dir == HAL_GPIO_DIR_IN) {
                val |= REG_LED_IO1_OENB;
                val_rx |= REG_LED_IO1_RX_EN;
            } else {
                val &= ~REG_LED_IO1_OENB;
                val_rx &= ~REG_LED_IO1_RX_EN;
            }
        } else {
            val |= REG_LED_IO2_PU;
            if (dir == HAL_GPIO_DIR_IN) {
                val |= REG_LED_IO2_OENB;
                val_rx |= REG_LED_IO2_RX_EN;
            } else {
                val &= ~REG_LED_IO2_OENB;
                val_rx &= ~REG_LED_IO2_RX_EN;
            }
        }
        pmu_write(PMU_REG_LED_CFG, val);
        pmu_write(PMU_REG_MIC_LDO_EN, val_rx);;
        int_unlock(lock);
    } else if (pin == HAL_GPIO_PIN_LED3) {
        lock = int_lock();
        pmu_read(PMU_REG_GPIO3_CONFIG, &val);
        val |= REG_GPIO3_PU;
        if (dir == HAL_GPIO_DIR_IN) {
            val |= REG_GPIO3_OENB | REG_GPIO3_RX_EN;
        } else {
            val &= ~(REG_GPIO3_OENB | REG_GPIO3_RX_EN);
        }
        pmu_write(PMU_REG_GPIO3_CONFIG, val);
        int_unlock(lock);
    }
}

static enum HAL_GPIO_DIR_T pmu_ext_led_get_direction(enum HAL_GPIO_PIN_T pin)
{
    uint16_t val;

    if (pin == HAL_GPIO_PIN_LED1 || pin == HAL_GPIO_PIN_LED2) {
        pmu_read(PMU_REG_LED_CFG, &val);
        if (pin == HAL_GPIO_PIN_LED1) {
            return (val & REG_LED_IO1_OENB) ? HAL_GPIO_DIR_IN : HAL_GPIO_DIR_OUT;
        } else {
            return (val & REG_LED_IO2_OENB) ? HAL_GPIO_DIR_IN : HAL_GPIO_DIR_OUT;
        }
    } else if (pin == HAL_GPIO_PIN_LED3) {
        pmu_read(PMU_REG_GPIO3_CONFIG, &val);
        return (val & REG_GPIO3_OENB) ? HAL_GPIO_DIR_IN : HAL_GPIO_DIR_OUT;
    } else {
        return HAL_GPIO_DIR_IN;
    }
}

static void pmu_ext_led_set_voltage_domains(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
    enum PMU_LED_VOLT_T {
        PMU_LED_VOLT_VBAT,
        PMU_LED_VOLT_VMEM,
        PMU_LED_VOLT_VIO,
    };
    enum PMU_LED_VOLT_T sel;
    uint16_t val;
    uint32_t lock;

    if (volt == HAL_IOMUX_PIN_VOLTAGE_VIO) {
        sel = PMU_LED_VOLT_VIO;
    } else if (volt == HAL_IOMUX_PIN_VOLTAGE_MEM) {
        sel = PMU_LED_VOLT_VMEM;
    } else {
        sel = PMU_LED_VOLT_VBAT;
    }

    if (pin == HAL_IOMUX_PIN_LED1 || pin == HAL_IOMUX_PIN_LED2) {
        lock = int_lock();
        pmu_read(PMU_REG_LED_CFG, &val);
        if (pin == HAL_IOMUX_PIN_LED1) {
            val = SET_BITFIELD(val, REG_LED_IO1_SEL, sel);
        } else {
            val = SET_BITFIELD(val, REG_LED_IO2_SEL, sel);
        }
        pmu_write(PMU_REG_LED_CFG, val);
        int_unlock(lock);
    } else if (pin == HAL_IOMUX_PIN_LED3) {
        lock = int_lock();
        pmu_read(PMU_REG_GPIO3_CONFIG, &val);
        val = SET_BITFIELD(val, REG_GPIO3_VSEL, sel);
        pmu_write(PMU_REG_GPIO3_CONFIG, val);
        int_unlock(lock);
    }
}

static void pmu_ext_led_set_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel)
{
    uint16_t val;
    uint32_t lock;

    if (pin == HAL_IOMUX_PIN_LED1 || pin == HAL_IOMUX_PIN_LED2) {
        lock = int_lock();
        pmu_read(PMU_REG_LED_CFG, &val);
        if (pin == HAL_IOMUX_PIN_LED1) {
            val &= ~(REG_LED_IO1_PDEN | REG_LED_IO1_PUEN);
            if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
                val |= REG_LED_IO1_PUEN;
            } else if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
                val |= REG_LED_IO1_PDEN;
            }
        } else {
            val &= ~(REG_LED_IO2_PDEN | REG_LED_IO2_PUEN);
            if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
                val |= REG_LED_IO2_PUEN;
            } else if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
                val |= REG_LED_IO2_PDEN;
            }
        }
        pmu_write(PMU_REG_LED_CFG, val);
        int_unlock(lock);
    } else if (pin == HAL_IOMUX_PIN_LED3) {
        lock = int_lock();
        pmu_read(PMU_REG_GPIO3_CONFIG, &val);
        val &= ~(REG_GPIO3_RPD | REG_GPIO3_RPU);
        if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
            val |= REG_GPIO3_RPU;
        } else if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
            val |= REG_GPIO3_RPD;
        }
        int_unlock(lock);
    }
}

static void pmu_ext_led_set_value(enum HAL_GPIO_PIN_T pin, int data)
{
    uint16_t val;
    uint32_t lock;
#ifdef PMU_LED_VIA_PWM
    uint16_t br_val;
#endif

    if (pin == HAL_GPIO_PIN_LED1 || pin == HAL_GPIO_PIN_LED2) {
        lock = int_lock();
#ifdef PMU_LED_VIA_PWM
        pmu_read(PMU_REG_PWM_BR_EN, &br_val);
#endif
        pmu_read(PMU_REG_PWM_EN, &val);
        if (pin == HAL_GPIO_PIN_LED1) {
#ifdef PMU_LED_VIA_PWM
            pmu_write(PMU_REG_PWM2_TOGGLE, 0xFFFF);
            br_val &= ~REG_PWM2_BR_EN;
            val |= PWM_SELECT_EN(1 << 0);
            if (data) {
                val &= ~PWM_SELECT_INV(1 << 0);
            } else {
                val |= PWM_SELECT_INV(1 << 0);
            }
#else
            if (data) {
                val |= REG_LED0_OUT;
            } else {
                val &= ~REG_LED0_OUT;
            }
#endif
        } else {
#ifdef PMU_LED_VIA_PWM
            pmu_write(PMU_REG_PWM3_TOGGLE, 0xFFFF);
            br_val &= ~REG_PWM3_BR_EN;
            val |= PWM_SELECT_EN(1 << 1);
            if (data) {
                val &= ~PWM_SELECT_INV(1 << 1);
            } else {
                val |= PWM_SELECT_INV(1 << 1);
            }
#else
            if (data) {
                val |= REG_LED1_OUT;
            } else {
                val &= ~REG_LED1_OUT;
            }
#endif
        }
#ifdef PMU_LED_VIA_PWM
        pmu_write(PMU_REG_PWM_BR_EN, br_val);
#endif
        pmu_write(PMU_REG_PWM_EN, val);
        int_unlock(lock);
    } else if (pin == HAL_GPIO_PIN_LED3) {
        lock = int_lock();
        pmu_read(PMU_REG_PWM4_EN, &val);
#ifdef PMU_LED_VIA_PWM
        val |= REG_PWM4_SELECT_EN;
        if (data) {
            val &= ~REG_PWM4_SELECT_INV;
        } else {
            val |= REG_PWM4_SELECT_INV;
        }
#else
        if (data) {
            val |= REG_REG_LED2_OUT;
        } else {
            val &= ~REG_REG_LED2_OUT;
        }
#endif
        pmu_write(PMU_REG_PWM4_EN, val);
        int_unlock(lock);
    }
}

static int pmu_ext_led_get_value(enum HAL_GPIO_PIN_T pin)
{
    uint16_t val;
    int data = 0;

    if (pin == HAL_GPIO_PIN_LED1 || pin == HAL_GPIO_PIN_LED2) {
        pmu_read(PMU_REG_POWER_OFF, &val);
        if (pin == HAL_GPIO_PIN_LED1) {
            data = REG_LED_IO1_DATA_IN;
        } else {
            data = REG_LED_IO2_DATA_IN;
        }
        data &= val;
    } else if (pin == HAL_GPIO_PIN_LED3) {
        pmu_read(PMU_REG_POWER_OFF, &val);
        data = RD_EFUSE_REG;        //1805: gpio3_data_in
        data &= val;
    }

    return !!data;
}

static void pmu_ext_led_breathing_enable(enum HAL_IOMUX_PIN_T pin, const struct PMU_LED_BR_CFG_T *cfg)
{
    uint32_t st1;
    uint32_t st2;
    uint32_t subcnt_data;
    uint32_t subcnt_data_on, subcnt_data_off;
    uint32_t reg_cut_off_st, tg_subcnt_data_st;
    uint32_t reg_cut_off_ed;
    uint8_t tg;
    uint16_t val;
    uint32_t lock;

    if (pin < HAL_IOMUX_PIN_LED1 || pin >= HAL_IOMUX_PIN_LED_NUM) {
        return;
    }

    st1 = MS_TO_TICKS(cfg->off_time_ms);
    if (st1 > 0xFFFF) {
        st1 = 0xFFFF;
    }
    st2 = MS_TO_TICKS(cfg->on_time_ms);
    if (st2 > 0xFFFF) {
        st2 = 0xFFFF;
    }
    subcnt_data = MS_TO_TICKS(cfg->fade_time_ms);
    subcnt_data = integer_sqrt_nearest(subcnt_data);
    if (subcnt_data > (SUBCNT_DATA2_MASK >> SUBCNT_DATA2_SHIFT)) {
        subcnt_data = (SUBCNT_DATA2_MASK >> SUBCNT_DATA2_SHIFT);
    }
    // TODO: HW bug
    if (subcnt_data > 0xFE) {
        subcnt_data = 0xFE;
    }
    tg = 1;
    subcnt_data_on = 0;
    subcnt_data_off = 0;
    reg_cut_off_st = 0;
    tg_subcnt_data_st = 0;
    reg_cut_off_ed = 0;

    // PMU_LED_BR_V2
    if (cfg->keep_on && cfg->keep_off) {
        return;
    }
    // Keep pwm mode unskippable
    if ((cfg->keep_on || cfg->keep_off) && (!st1 || !st2)) {
        st1 = 1;
        st2 = 1;
    }

    subcnt_data_on = MS_TO_TICKS(cfg->fade_on_time_ms);
    subcnt_data_off = MS_TO_TICKS(cfg->fade_off_time_ms);
    subcnt_data_on = integer_sqrt_nearest(subcnt_data_on);
    subcnt_data_off = integer_sqrt_nearest(subcnt_data_off);
    if (subcnt_data_on > 0xFF) {
        subcnt_data_on = 0xFF;
    }
    if (subcnt_data_off > 0xFF) {
        subcnt_data_off = 0xFF;
    }
    subcnt_data = subcnt_data_on;

    reg_cut_off_st = cfg->max_brightness > 0xFF ? 0xFF : cfg->max_brightness;
    tg = cfg->min_brightness > 0x7F ? 0x7F : cfg->min_brightness;

    // fade off max and min brightness
    tg_subcnt_data_st = tg;
    reg_cut_off_ed = subcnt_data_off ? (subcnt_data_on * tg_subcnt_data_st / subcnt_data_off) : 0;

    pmu_ext_led_set_direction((enum HAL_GPIO_PIN_T)pin, HAL_GPIO_DIR_OUT);
    pmu_ext_led_set_pull_select(pin, HAL_IOMUX_PIN_NOPULL);
    pmu_ext_led_set_voltage_domains(pin, HAL_IOMUX_PIN_VOLTAGE_VBAT);

    lock = int_lock();
    if (pin == HAL_IOMUX_PIN_LED1) {
        // PMU_LED_BR_V2
        pmu_read(PMU_REG_PWM2_OFF_ST, &val);
        val = SET_BITFIELD(val, SUBCNT_DATA2_OFF, subcnt_data_off);
        val |= SET_BITFIELD(val, REG_PWM2_CUT_OFF_ST, reg_cut_off_st);
        pmu_write(PMU_REG_PWM2_OFF_ST, val);

        pmu_read(PMU_REG_PWM2_OFF_ED, &val);
        val = SET_BITFIELD(val, REG_PWM2_CUT_OFF_ED, reg_cut_off_ed);
        val = SET_BITFIELD(val, REG_PWM2_MIN_LIGHT_ED, tg_subcnt_data_st);
        pmu_write(PMU_REG_PWM2_OFF_ED, val);

        pmu_read(PMU_REG_PWM_KEEP, &val);
        if (cfg->keep_on == 0 && cfg->keep_off != 0) {
            val = (val & ~REG_PWM2_BR_ON_KEEP) | REG_PWM2_BR_OFF_KEEP;
        } else if (cfg->keep_on != 0 && cfg->keep_off == 0) {
            val = (val & ~REG_PWM2_BR_OFF_KEEP) | REG_PWM2_BR_ON_KEEP;
        } else {
            val = (val & ~(REG_PWM2_BR_OFF_KEEP | REG_PWM2_BR_ON_KEEP));
        }
        pmu_write(PMU_REG_PWM_KEEP, val);

        pmu_write(PMU_REG_PWM2_TOGGLE, st2);
        pmu_write(PMU_REG_PWM2_ST1, st1);

        pmu_read(PMU_REG_SUBCNT_DATA, &val);
        val = SET_BITFIELD(val, SUBCNT_DATA2, subcnt_data);
        pmu_write(PMU_REG_SUBCNT_DATA, val);

        pmu_read(PMU_REG_PWM_BR_EN, &val);
        val = (val & ~TG_SUBCNT_D2_ST_MASK) | TG_SUBCNT_D2_ST(tg) | REG_PWM2_BR_EN;
        pmu_write(PMU_REG_PWM_BR_EN, val);

        pmu_read(PMU_REG_PWM_EN, &val);
        val = (val & ~REG_CLK_PWM_DIV_MASK) | REG_CLK_PWM_DIV(0) | PWM_SELECT_EN(1 << 0);
        pmu_write(PMU_REG_PWM_EN, val);

        pmu_read(PMU_REG_PWM_CLK_CFG, &val);
        val |= PMU_REG_PWM_CLK_EN_LED1;
        pmu_write(PMU_REG_PWM_CLK_CFG, val);
    } else if (pin == HAL_IOMUX_PIN_LED2) {
        // PMU_LED_BR_V2
        pmu_read(PMU_REG_PWM3_OFF_ST, &val);
        val = SET_BITFIELD(val, SUBCNT_DATA3_OFF, subcnt_data_off);
        val |= SET_BITFIELD(val, REG_PWM3_CUT_OFF_ST, reg_cut_off_st);
        pmu_write(PMU_REG_PWM3_OFF_ST, val);

        pmu_read(PMU_REG_PWM3_OFF_ED, &val);
        val = SET_BITFIELD(val, REG_PWM3_CUT_OFF_ED, reg_cut_off_ed);
        val = SET_BITFIELD(val, REG_PWM3_MIN_LIGHT_ED, tg_subcnt_data_st);
        pmu_write(PMU_REG_PWM3_OFF_ED, val);

        pmu_read(PMU_REG_PWM_KEEP, &val);
        if (cfg->keep_on == 0 && cfg->keep_off != 0) {
            val = (val & ~REG_PWM3_BR_ON_KEEP) | REG_PWM3_BR_OFF_KEEP;
        } else if (cfg->keep_on != 0 && cfg->keep_off == 0) {
            val = (val & ~REG_PWM3_BR_OFF_KEEP) | REG_PWM3_BR_ON_KEEP;
        } else {
            val = (val & ~(REG_PWM3_BR_OFF_KEEP | REG_PWM3_BR_ON_KEEP));
        }
        pmu_write(PMU_REG_PWM_KEEP, val);

        pmu_write(PMU_REG_PWM3_TOGGLE, st2);
        pmu_write(PMU_REG_PWM3_ST1, st1);

        pmu_read(PMU_REG_SUBCNT_DATA, &val);
        val = SET_BITFIELD(val, SUBCNT_DATA3, subcnt_data);
        pmu_write(PMU_REG_SUBCNT_DATA, val);

        pmu_read(PMU_REG_PWM_BR_EN, &val);
        val = (val & ~TG_SUBCNT_D3_ST_MASK) | TG_SUBCNT_D3_ST(tg) | REG_PWM3_BR_EN;
        pmu_write(PMU_REG_PWM_BR_EN, val);

        pmu_read(PMU_REG_PWM_EN, &val);
        val = (val & ~REG_CLK_PWM_DIV_MASK) | REG_CLK_PWM_DIV(0) | PWM_SELECT_EN(1 << 1);
        pmu_write(PMU_REG_PWM_EN, val);

        pmu_read(PMU_REG_PWM_CLK_CFG, &val);
        val |= PMU_REG_PWM_CLK_EN_LED2;
        pmu_write(PMU_REG_PWM_CLK_CFG, val);
    } else if (pin == HAL_IOMUX_PIN_LED3) {
        // PMU_LED_BR_V2
        pmu_read(PMU_REG_PWM4_OFF_ST, &val);
        val = SET_BITFIELD(val, SUBCNT_DATA4_OFF, subcnt_data_off);
        val |= SET_BITFIELD(val, REG_PWM4_CUT_OFF_ST, reg_cut_off_st);
        pmu_write(PMU_REG_PWM4_OFF_ST, val);

        pmu_read(PMU_REG_PWM4_OFF_ED, &val);
        val = SET_BITFIELD(val, REG_PWM4_CUT_OFF_ED, reg_cut_off_ed);
        val = SET_BITFIELD(val, REG_PWM4_MIN_LIGHT_ED, tg_subcnt_data_st);
        pmu_write(PMU_REG_PWM4_OFF_ED, val);

        pmu_read(PMU_REG_PWM_KEEP, &val);
        if (cfg->keep_on == 0 && cfg->keep_off != 0) {
            val = (val & ~REG_PWM4_BR_ON_KEEP) | REG_PWM4_BR_OFF_KEEP;
        } else if (cfg->keep_on != 0 && cfg->keep_off == 0) {
            val = (val & ~REG_PWM4_BR_OFF_KEEP) | REG_PWM4_BR_ON_KEEP;
        } else {
            val = (val & ~(REG_PWM4_BR_OFF_KEEP | REG_PWM4_BR_ON_KEEP));
        }
        pmu_write(PMU_REG_PWM_KEEP, val);

        pmu_write(PMU1805_REG_PWM4_TOGGLE, st2);
        pmu_write(PMU1805_REG_PWM4_ST1, st1);

        pmu_read(PMU1805_REG_SUBCNT_DATA, &val);
        val = SET_BITFIELD(val, SUBCNT_DATA4, subcnt_data);
        pmu_write(PMU1805_REG_SUBCNT_DATA, val);

        pmu_read(PMU1805_REG_SUBCNT_DATA, &val);
        val = (val & ~TG_SUBCNT_D4_ST_MASK) | TG_SUBCNT_D4_ST(tg) | REG_PWM4_BR_EN;
        pmu_write(PMU1805_REG_SUBCNT_DATA, val);

        pmu_read(PMU_REG_PWM_EN, &val);
        val = (val & ~REG_CLK_PWM_DIV_MASK) | REG_CLK_PWM_DIV(0);
        pmu_write(PMU_REG_PWM_EN, val);

        pmu_read(PMU_REG_PWM4_EN, &val);
        val |= (REG_PWM4_CLK_EN | REG_PWM4_SELECT_EN);
        pmu_write(PMU_REG_PWM4_EN, val);
    }
    int_unlock(lock);
}

static void pmu_ext_led_breathing_disable(enum HAL_IOMUX_PIN_T pin)
{
    uint16_t val;
    uint32_t lock;

    if (pin < HAL_IOMUX_PIN_LED1 || pin >= HAL_IOMUX_PIN_LED_NUM) {
        return;
    }

    lock = int_lock();
    if (pin == HAL_IOMUX_PIN_LED1) {
        pmu_read(PMU_REG_PWM_BR_EN, &val);
        val &= ~REG_PWM2_BR_EN;
        pmu_write(PMU_REG_PWM_BR_EN, val);

        pmu_read(PMU_REG_PWM_EN, &val);
        val &= ~PWM_SELECT_EN(1 << 0);
        pmu_write(PMU_REG_PWM_EN, val);

        pmu_read(PMU_REG_PWM_CLK_CFG, &val);
        val &= ~PMU_REG_PWM_CLK_EN_LED1;
        pmu_write(PMU_REG_PWM_CLK_CFG, val);
    } else if (pin == HAL_IOMUX_PIN_LED2) {
        pmu_read(PMU_REG_PWM_BR_EN, &val);
        val &= ~REG_PWM3_BR_EN;
        pmu_write(PMU_REG_PWM_BR_EN, val);

        pmu_read(PMU_REG_PWM_EN, &val);
        val &= ~PWM_SELECT_EN(1 << 1);
        pmu_write(PMU_REG_PWM_EN, val);

        pmu_read(PMU_REG_PWM_CLK_CFG, &val);
        val &= ~PMU_REG_PWM_CLK_EN_LED2;
        pmu_write(PMU_REG_PWM_CLK_CFG, val);
    } else if (pin == HAL_IOMUX_PIN_LED3) {
        pmu_read(PMU1805_REG_SUBCNT_DATA, &val);
        val &= ~REG_PWM4_BR_EN;
        pmu_write(PMU1805_REG_SUBCNT_DATA, val);

        pmu_read(PMU_REG_PWM4_EN, &val);
        val &= ~(REG_PWM4_CLK_EN | REG_PWM4_SELECT_EN);
        pmu_write(PMU_REG_PWM4_EN, val);
    }
    int_unlock(lock);
    pmu_ext_led_set_direction((enum HAL_GPIO_PIN_T)pin, HAL_GPIO_DIR_IN);
    pmu_ext_led_set_pull_select(pin, HAL_IOMUX_PIN_PULLUP_ENABLE);
}

__STATIC_FORCEINLINE void BOOT_TEXT_SRAM_LOC pmu_ext_wdt_load_value(void)
{
    uint32_t lock;
    uint16_t val;

    lock = int_lock();
    pmu_read(PMU_REG_GP_CFG, &val);
    pmu_write(PMU_REG_GP_CFG, val);
    int_unlock(lock);
}

static uint16_t BOOT_BSS_LOC wdt_timer;

static int BOOT_TEXT_SRAM_LOC pmu_ext_wdt_config(uint32_t irq_ms, uint32_t reset_ms)
{
    // No wdt irq on best2300
    if (irq_ms + reset_ms > 0xFFFF) {
        return 1;
    }
    wdt_timer = irq_ms + reset_ms;

    pmu_write(PMU_REG_WDT_TIMER, wdt_timer);
    pmu_ext_wdt_load_value();

    return 0;
}

static void BOOT_TEXT_SRAM_LOC pmu_ext_wdt_start(void)
{
    uint16_t val;

    if (wdt_timer == 0) {
        return;
    }

    pmu_read(PMU_REG_WDT_CFG, &val);
    val |= (REG_WDT_RESET_EN | REG_WDT_EN);
    pmu_write(PMU_REG_WDT_CFG, val);
}

static void BOOT_TEXT_SRAM_LOC pmu_ext_wdt_feed(void)
{
    if (wdt_timer == 0) {
        return;
    }

    pmu_write(PMU_REG_WDT_TIMER, wdt_timer);
    pmu_ext_wdt_load_value();
}

static int pmu_ext_wdt_load_test(void)
{
    uint16_t val0, val1;

    pmu_read(PMU_REG_POWER_OFF, &val0);

    pmu_write(PMU_REG_WDT_TIMER, 30000);
    pmu_ext_wdt_load_value();

    pmu_read(PMU_REG_POWER_OFF, &val1);

    TRACE(0, "wdt_load: %u -> %u", !!(val0 & REG_WDT_LOAD), !!(val1 & REG_WDT_LOAD));

    if ((val0 & REG_WDT_LOAD) == (val1 & REG_WDT_LOAD)) {
        TRACE(0, "BAD: wdt load not changed");
        return 1;
    } else {
        TRACE(0, "GOOD: wdt load changed");
        return 0;
    }
}

#ifdef SINGLE_WIRE_UART_PMU
static void BOOT_TEXT_FLASH_LOC pmu_ext_uart_enable(void)
{
    uint16_t val = 0;

    pmu_read(PMU_REG_RESERVED_PMU, &val);
    val &= ~(1 << 12);
    pmu_write(PMU_REG_RESERVED_PMU, val);
}
#endif

static int pmu_ext_get_gpadc_data_bits(void)
{
    return 12;
}

static void pmu_ext_codec_vcm_enable(bool en)
{
    uint16_t val;

    pmu_read(PMU_ANA_REG_VCM_CFG, &val);
    if (en) {
        val |= REG_CODEC_EN_VCM;
    } else {
        val &= ~REG_CODEC_EN_VCM;
    }
    pmu_write(PMU_ANA_REG_VCM_CFG, val);
}

static void pmu_ext_codec_vcm_enable_lpf(bool en)
{
    uint16_t val;

    pmu_read(PMU_ANA_REG_VCM_LPF_CFG, &val);
    if (en) {
        val |= REG_CODEC_VCM_EN_LPF;
    } else {
        val &= ~REG_CODEC_VCM_EN_LPF;
    }
    pmu_write(PMU_ANA_REG_VCM_LPF_CFG, val);
}

static void pmu_ext_codec_lp_vcm(bool en)
{
    uint16_t val;

    pmu_read(PMU_ANA_REG_VCM_CFG, &val);
    if (en) {
        val |= REG_CODEC_LP_VCM;
    } else {
        val &= ~REG_CODEC_LP_VCM;
    }
    pmu_write(PMU_ANA_REG_VCM_CFG, val);
}

static void pmu_ext_codec_set_vcm_low_vcm_lp(uint16_t v)
{
    uint16_t val;

    pmu_read(PMU_ANA_REG_VCM_CFG, &val);
    val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM_LP, v);
    pmu_write(PMU_ANA_REG_VCM_CFG, val);
}

static void pmu_ext_codec_set_vcm_low_vcm_lpf(uint16_t v)
{
    uint16_t val;

    pmu_read(PMU_ANA_REG_VCM_CFG, &val);
    val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM_LPF, v);
    pmu_write(PMU_ANA_REG_VCM_CFG, val);
}

static void pmu_ext_codec_set_vcm_low_vcm(uint16_t v)
{
    uint16_t val;

    pmu_read(PMU_ANA_REG_VCM_CFG, &val);
    val = SET_BITFIELD(val, REG_CODEC_VCM_LOW_VCM, v);
    pmu_write(PMU_ANA_REG_VCM_CFG, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_external_crystal_init(int enable, int *p_inited)
{
    uint16_t val;

    if (enable) {
        pmu_read(PMU1806P_REG_CLKOUT_32K_SEL_CFG, &val);
#ifdef EXT32K_PIN_CLK_1HZ
        // clkout mux sel xo_1hz, div is 32766 by default
        val = SET_BITFIELD(val, REG_XO_32K_DIG_ANA_SEL, 0x0);
#else
        // clkout mux sel xo_32k(analog output)
        val = SET_BITFIELD(val, REG_XO_32K_DIG_ANA_SEL, 0x7);
#endif
        pmu_write(PMU1806P_REG_CLKOUT_32K_SEL_CFG, val);

        pmu_read(PMU1806_REG_XO_32K, &val);
        if (p_inited) {
            *p_inited = !!(val & REG_XO_32K_PU_LDO);
        }
        val = SET_BITFIELD(val, REG_XO_32K_LDO_PRECHARGE_VALUE, 0x1);
        val = SET_BITFIELD(val, REG_XO_32K_ISEL_VALUE, 0x20);
        val &= ~(REG_XO_32K_ISEL_DR | REG_XO_32K_LDO_PRECHARGE | REG_XO_32K_LDO_PRECHARGE_DR);
        val |= REG_XO_32K_PU_LDO | REG_XO_32K_PU_LDO_DR;
        pmu_write(PMU1806_REG_XO_32K, val);
    } else {
        pmu_read(PMU1806_REG_XO_32K, &val);
        if (p_inited) {
            *p_inited = !!(val & REG_XO_32K_PU_LDO);
        }
        val &= ~(REG_XO_32K_PU_LDO | REG_XO_32K_PU_LDO_DR | REG_XO_32K_EXT1_EN | REG_XO_32K_EXT2_EN);
        pmu_write(PMU1806_REG_XO_32K, val);

        pmu_read(PMU1806_REG_XO_32K_ISEL, &val);
        val &= ~REG_XO_32K_EXT3_EN;
        pmu_write(PMU1806_REG_XO_32K_ISEL, val);
    }
}

#ifdef PMU_CLK_USE_EXT_CRYSTAL
static void pmu_ext_clock_sel_ext32k(int sel_ext32k)
{
    uint16_t val;

    pmu_read(PMU_REG_POWER_KEY_CFG, &val);
    if (sel_ext32k) {
        val = SET_BITFIELD(val, CLK_32K_SEL, 0x1);
    } else {
        // LPO
        val = SET_BITFIELD(val, CLK_32K_SEL, 0x0);
    }
    pmu_write(PMU_REG_POWER_KEY_CFG, val);
    hal_sys_timer_delay(MS_TO_TICKS(PMU_CLK_SWITCH_STABLE_TIME));
}

static void pmu_ext_external_crystal_enable(void)
{
    pmu_ext_clock_sel_ext32k(true);
}

static void pmu_ext_external_crystal_clkout_enable(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin)
{
    uint16_t val;

    if (pin == PMU_EXT_CRYSTAL_CLKOUT_PIN_0) {
        pmu_read(PMU1806_REG_XO_32K, &val);
        val |= REG_XO_32K_EXT1_EN;
        pmu_write(PMU1806_REG_XO_32K, val);
    } else if (pin == PMU_EXT_CRYSTAL_CLKOUT_PIN_1) {
        pmu_read(PMU1806_REG_XO_32K, &val);
        val |= REG_XO_32K_EXT2_EN;
        pmu_write(PMU1806_REG_XO_32K, val);
    } else {
        pmu_read(PMU1806_REG_XO_32K_ISEL, &val);
        val |= REG_XO_32K_EXT3_EN;
        pmu_write(PMU1806_REG_XO_32K_ISEL, val);
    }
    hal_sys_timer_delay(MS_TO_TICKS(PMU_EXT_32K_CLK_OUT_STABLE_TIME));
}

static void pmu_ext_external_crystal_clkout_disable(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin)
{
    uint16_t val;

    if (pin == PMU_EXT_CRYSTAL_CLKOUT_PIN_0) {
        pmu_read(PMU1806_REG_XO_32K, &val);
        val &= ~REG_XO_32K_EXT1_EN;
        pmu_write(PMU1806_REG_XO_32K, val);
    } else if (pin == PMU_EXT_CRYSTAL_CLKOUT_PIN_1) {
        pmu_read(PMU1806_REG_XO_32K, &val);
        val &= ~REG_XO_32K_EXT2_EN;
        pmu_write(PMU1806_REG_XO_32K, val);
    } else {
        pmu_read(PMU1806_REG_XO_32K_ISEL, &val);
        val &= ~REG_XO_32K_EXT3_EN;
        pmu_write(PMU1806_REG_XO_32K_ISEL, val);
    }
    hal_sys_timer_delay(MS_TO_TICKS(PMU_EXT_32K_CLK_OUT_STABLE_TIME));
}

static void pmu_ext_external_crystal_capbit_set(uint32_t capbit)
{
    uint16_t val;

    pmu_read(PMU1806_REG_XO_32K_CAP, &val);
    val = SET_BITFIELD(val, REG_XO_32K_CAPBIT, capbit);
    pmu_write(PMU1806_REG_XO_32K_CAP, val);
}

static void pmu_ext_external_crystal_capbit_get(uint32_t *p_capbit)
{
    uint16_t val;

    pmu_read(PMU1806_REG_XO_32K_CAP, &val);
    *p_capbit = GET_BITFIELD(val, REG_XO_32K_CAPBIT);
}
#endif

static void pmu_ext_sar_adc_vref_enable(void)
{
    uint16_t val;

#ifdef PMU_FORCE_LP_MODE
    pmu_big_bandgap_enable(PMU_BIG_BANDGAP_USER_SAR_VREF_OUTPUT, true);
#endif

    // force enable
    pmu_read(PMU1806_REG_DCDC_RAMP_EN, &val);
    val |= REG_PU_AVDD25_ANA;
    pmu_write(PMU1806_REG_DCDC_RAMP_EN, val);

    pmu_read(PMU1806_REG_AVDD25, &val);
    val |= (REG_PU_SAR | REG_DR_PU_SAR);
    pmu_write(PMU1806_REG_AVDD25, val);

    pmu_ext_sar_adc_vref_sw_pu(true);
}

static void pmu_ext_sar_adc_vref_disable(void)
{
    uint16_t val;

#ifdef PMU_FORCE_LP_MODE
    pmu_big_bandgap_enable(PMU_BIG_BANDGAP_USER_SAR_VREF_OUTPUT, false);
#endif

    pmu_ext_sar_adc_vref_sw_pu(false);

    pmu_read(PMU1806_REG_AVDD25, &val);
    val &= ~(REG_PU_SAR | REG_DR_PU_SAR);
    pmu_write(PMU1806_REG_AVDD25, val);

    pmu_read(PMU1806_REG_DCDC_RAMP_EN, &val);
    val &= ~REG_PU_AVDD25_ANA;
    pmu_write(PMU1806_REG_DCDC_RAMP_EN, val);
}

static int pmu_ext_vbat_div_ctrl(int enable)
{
    uint16_t val;

    pmu_read(PMU_REG_POWER_KEY_CFG, &val);
    if (enable) {
        val |= REG_PU_VBAT_DIV;
    } else {
        val &= ~REG_PU_VBAT_DIV;
    }
    pmu_write(PMU_REG_POWER_KEY_CFG, val);

    return 0;
}

static int pmu_ext_vsys_div_ctrl(int enable)
{
    uint16_t val;

    pmu_read(PMU_REG_PU_VSYS_DIV, &val);
    if (enable) {
        val |= REG_PU_VSYS_DIV;
    } else {
        val &= ~REG_PU_VSYS_DIV;
    }
    pmu_write(PMU_REG_PU_VSYS_DIV, val);

    return 0;
}

static int pmu_ext_vchgr_div_ctrl(int enable)
{
    uint16_t val;

    pmu_read(PMU1806_REG_ID_DET, &val);
    if (enable) {
        val |= REG_PU_VCHRG_DIV;
    } else {
        val &= ~REG_PU_VCHRG_DIV;
    }
    pmu_write(PMU1806_REG_ID_DET, val);

    return 0;
}

static int pmu_ext_ntc_capture_enable(int enable)
{
    uint16_t val;

    pmu_read(PMU_REG_DCDC_RAMP_EN, &val);
    if (enable) {
        val |= IPTAT_EN;
    } else {
        val &= ~IPTAT_EN;
    }
    pmu_write(PMU_REG_DCDC_RAMP_EN, val);

    return 0;
}

static int pmu_ext_gpadc_div_ctrl(enum HAL_GPADC_CHAN_T channel, int enable)
{
    int ret = 0;

    if (channel == HAL_GPADC_CHAN_0) {
        ret = pmu_ext_ntc_capture_enable(enable);
    } else if (channel == HAL_GPADC_CHAN_BATTERY) {
        ret = pmu_ext_vsys_div_ctrl(enable);
    } else if (channel == HAL_GPADC_CHAN_5) {
        ret = pmu_ext_vbat_div_ctrl(enable);
    } else if (channel == HAL_GPADC_CHAN_6) {
        ret = pmu_ext_vchgr_div_ctrl(enable);
    }

    return ret;
}

static int pmu_ext_sar_input_buf_enable(int enable)
{
    return 0;
}

static void pmu_ext_buck_vext_enable(int enable)
{
    uint16_t val;

    pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_1D5, &val);
    if (enable) {
        val |= REG_PU_BUCK_VEXT | REG_PU_BUCK_VEXT_DR;
    } else {
        val = (val & ~REG_PU_BUCK_VEXT) | REG_PU_BUCK_VEXT_DR;
    }
    pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_1D5, val);

    if (vext_mv <= 1200) {
        if (enable) {
            pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_ACT, &val);
            val |= REG_BUCK_VEXT_VCOMP_VSEL_NORMAL;
            pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_ACT, val);

            pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_LP, &val);
            val |= REG_BUCK_VEXT_VCOMP_VSEL_DSLEEP;
            pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_LP, val);

            pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_RC, &val);
            val |= REG_BUCK_VEXT_VCOMP_VSEL_RC;
            pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_RC, val);
        } else {
            pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_ACT, &val);
            val &= ~REG_BUCK_VEXT_VCOMP_VSEL_NORMAL;
            pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_ACT, val);

            pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_LP, &val);
            val &= ~REG_BUCK_VEXT_VCOMP_VSEL_DSLEEP;
            pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_LP, val);

            pmu_read(PMU1806P_REG_BUCK_VEXT_CFG_RC, &val);
            val &= ~REG_BUCK_VEXT_VCOMP_VSEL_RC;
            pmu_write(PMU1806P_REG_BUCK_VEXT_CFG_RC, val);
        }
    }
}

static void pmu_ext_vio_enable(int enable)
{
    pmu_ext_module_config(PMU_IO, PMU_MANUAL_MODE, enable, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
}

static void pmu_ext_vsensor_enable(int enable)
{
    pmu_ext_module_config(PMU_SENSOR, PMU_MANUAL_MODE, enable, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
}

static void pmu_ext_vusb_enable(int enable)
{
    pmu_ext_module_config(PMU_USB, PMU_MANUAL_MODE, enable, PMU_LP_MODE_ON, PMU_DSLEEP_MODE_ON);
}

static void pmu_ext_vusb_switch_enable(uint8_t sw_id, int enable)
{
    uint16_t val;

    if (sw_id != 1 && sw_id != 2) {
        return;
    }

    pmu_read(PMU1806P_REG_VUSB_SW_CFG, &val);
    if (sw_id == 1) {
        if (enable) {
            val |= REG_EN_SW5_VUSB33 | REG_EN_SW5_VUSB33_DR;
            // Soft startup
            val = SET_BITFIELD(val, REG_EN_SW5_VUSB33_ISEL, 0x1);
        } else {
            val = (val & ~REG_EN_SW5_VUSB33) | REG_EN_SW5_VUSB33_DR;
        }
    } else {
        if (enable) {
            val |= REG_EN_SW6_VUSB33 | REG_EN_SW6_VUSB33_DR;
            // Soft startup
            val = SET_BITFIELD(val, REG_EN_SW6_VUSB33_ISEL, 0x1);
        } else {
            val = (val & ~REG_EN_SW6_VUSB33) | REG_EN_SW6_VUSB33_DR;
        }
    }
    pmu_write(PMU1806P_REG_VUSB_SW_CFG, val);
}

static void pmu_ext_fast_wakeup_enable(void)
{
#ifndef PMU_FORCE_FAST_WAKEUP
    if (pmu_metal_id > HAL_CHIP_METAL_ID_1)
#endif
    {
        uint16_t val;

        pmu_read(PMU1806P_REG_RCOSC_48M_CFG_84, &val);
        val |= RCOSC_48M_BYPASS_COUNTER;
        pmu_write(PMU1806P_REG_RCOSC_48M_CFG_84, val);

        pmu_read(PMU1806P_REG_FAST_RAMP_CFG_1C6, &val);
        // reg_2m_ramp_gate_msk[2:1]
        // bit2 pu_rc wakeup
        // bit1 pu_osc wakeup
        val = SET_BITFIELD(val, REG_2M_RAMP_GATE_MSK, 3);
        // Set reg_ramp_mode_sel after pmu_open()
        val |= REG_RAMP_MODE_SEL;
        val |= REG_PU_RC6M_MSK;
        pmu_write(PMU1806P_REG_FAST_RAMP_CFG_1C6, val);

        pmu_read(PMU1806P_REG_1F4, &val);
        val |= REG_REFRESH_SEL_RC;
        pmu_write(PMU1806P_REG_1F4, val);
    }
}

#ifdef RTC_CALENDAR
#define RTC_REG_VAL2CALENDAR(tens, units)       ((tens) * 10 + (units))
#define RTC_CALENDAR2REG_VAL_TENS(calendar)     ((calendar) / 10 % 10)
#define RTC_CALENDAR2REG_VAL_UNITS(calendar)    ((calendar) / 1 % 10)
#define RTC_CALENDAR_LOAD_TIME_STABLE_TIME_US   (100)

struct RTC_REG_VAL_FORMAT_T {
    uint8_t year_tens;
    uint8_t year_units;
    uint8_t data_month_tens;
    uint8_t data_month_units;
    uint8_t data_day_tens;
    uint8_t data_day_units;
    uint8_t data_week;
    uint8_t hour_tens;
    uint8_t hour_units;
    uint8_t min_tens;
    uint8_t min_units;
    uint8_t sec_tens;
    uint8_t sec_units;
};

static PMU_RTC_CALENDAR_IRQ_HANDLER_T rtc_cal_irq_handler;

static void pmu_ext_rtc_calendar_init(bool shutdown)
{
    uint16_t val;

    if (shutdown) {
#ifdef PMU_CLK_USE_EXT_CRYSTAL
        if (pmu_metal_id < HAL_CHIP_METAL_ID_2) {
            pmu_read(PMU1806_REG_MAIN_LPO, &val);
            val |= REG_PU_MAIN_LPO_DR | REG_PU_MAIN_LPO;
            pmu_write(PMU1806_REG_MAIN_LPO, val);
        }
#else
#if defined(CALIB_SLOW_TIMER) && !defined(SIMU)
        uint16_t val_pwr_sel, val_bias, old_systick;

        pmu_read(PMU_REG_PWR_SEL, &val_pwr_sel);
        val = val_pwr_sel | REG_LP_MODE_RTC_DR | REG_LP_MODE_RTC;
        pmu_write(PMU_REG_PWR_SEL, val);

        pmu_read(PMU_REG_BIAS_CFG, &val_bias);
        val = (val_bias & ~BG_VBG_SEL_REG) | BG_VBG_SEL_DR;
        pmu_write(PMU_REG_BIAS_CFG, val);
        hal_sys_timer_delay_us(50);

        old_systick = CONFIG_SYSTICK_HZ;
        hal_sys_timer_calib();

        pmu_write(PMU_REG_PWR_SEL, val_pwr_sel);
        pmu_write(PMU_REG_BIAS_CFG, val_bias);
        hal_sys_timer_delay_us(50);

        PMU_INFO_TRACE_IMM(0, "%s: Calib lp lpo freq done! freq(act/lp)=%u/%u",
            __func__, old_systick << 1, CONFIG_SYSTICK_HZ << 1);
#endif
        pmu_read(PMU1806_REG_MAIN_LPO, &val);
        val |= REG_PU_MAIN_LPO_DR | REG_PU_MAIN_LPO;
        pmu_write(PMU1806_REG_MAIN_LPO, val);
#endif

        pmu_read(PMU_REG_POWER_KEY_CFG, &val);
        val |= RTC_POWER_ON_EN;
        pmu_write(PMU_REG_POWER_KEY_CFG, val);
    }

#ifdef SIMU
    val = 32 - 2;
#else
    val = CONFIG_SYSTICK_HZ * 2 - 2;
#endif
    pmu_write(PMU_REG_RTC_DIV_1HZ, val);
}

static void _pmu_ext_rtc_calendar_alarm_irq_handler(uint16_t irq_status)
{
    struct RTC_CALENDAR_FORMAT_T alarm_cal = {0, };

    if (irq_status & RTC_INT0_MSKED) {
        if (rtc_cal_irq_handler) {
            pmu_rtc_calendar_get(&alarm_cal);
            rtc_cal_irq_handler(&alarm_cal);
        }
    }
}

static int pmu_ext_rtc_calendar_set_irq_handler(PMU_RTC_CALENDAR_IRQ_HANDLER_T handler)
{
    uint32_t lock;
    uint16_t val;

    rtc_cal_irq_handler = handler;

    lock = int_lock();
    pmu_read(PMU_REG_INT_MASK, &val);
    if (handler) {
        val |= RTC_INT0_MSK;
    } else {
        val &= ~RTC_INT0_MSK;
    }
    pmu_write(PMU_REG_INT_MASK, val);
    pmu_ext_set_irq_unified_handler(PMU_IRQ_TYPE_RTC, handler ? _pmu_ext_rtc_calendar_alarm_irq_handler : NULL);
    int_unlock(lock);

    return 0;
}

static int pmu_ext_rtc_calendar_poweron_enable(bool enable)
{
    uint32_t lock;
    uint16_t val;

    lock = int_lock();
    pmu_read(PMU_REG_POWER_KEY_CFG, &val);
    if (enable) {
        val |= RTC_POWER_ON_EN;
    } else {
        val &= ~RTC_POWER_ON_EN;
    }
    pmu_write(PMU_REG_POWER_KEY_CFG, val);
    int_unlock(lock);

    return 0;
}

static int pmu_ext_rtc_calendar_alarm_clear(void)
{
    uint16_t val;
    uint32_t lock;

    lock = int_lock();
    pmu_read(PMU_REG_INT_EN, &val);
    val &= ~RTC_INT_EN_0;
    pmu_write(PMU_REG_INT_EN, val);
    int_unlock(lock);

    pmu_write(PMU_REG_INT_CLR, RTC_INT_0);

    return 0;
}

static int pmu_ext_rtc_calendar_set_alarm(struct RTC_CALENDAR_FORMAT_T *p_calendar)
{
    uint32_t lock;
    uint16_t val;
    struct RTC_REG_VAL_FORMAT_T rtc_reg_fmt = {0, };

    if (p_calendar == NULL) {
        return -2;
    }

    lock = int_lock();
    val = rtc_calendar_is_invalid(p_calendar, true);
    if (val) {
        ASSERT(false, "%s: Invalid calendar! error=0x%04x", __func__, val);
    }

    rtc_reg_fmt.year_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->year);
    rtc_reg_fmt.year_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->year);

    rtc_reg_fmt.data_month_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->month);
    rtc_reg_fmt.data_month_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->month);

    rtc_reg_fmt.data_day_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->day);
    rtc_reg_fmt.data_day_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->day);

    rtc_reg_fmt.data_week = p_calendar->week;

    rtc_reg_fmt.hour_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->hour);
    rtc_reg_fmt.hour_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->hour);

    rtc_reg_fmt.min_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->minute);
    rtc_reg_fmt.min_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->minute);

    rtc_reg_fmt.sec_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->second);
    rtc_reg_fmt.sec_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->second);

    // year
    pmu_read(PMU1806_REG_RTC_MATCH_YEARS, &val);
    val = SET_BITFIELD(val, RTC_MATCH_YEARS_TENS, rtc_reg_fmt.year_tens);
    val = SET_BITFIELD(val, RTC_MATCH_YEARS_UNITS, rtc_reg_fmt.year_units);
    pmu_write(PMU1806_REG_RTC_MATCH_YEARS, val);

    // data
    pmu_read(PMU1806_REG_RTC_MATCH_DATAS, &val);
    if (rtc_reg_fmt.data_month_tens) {
        val |= RTC_MATCH_DATAS_MONTH_TENS;
    } else {
        val &= ~RTC_MATCH_DATAS_MONTH_TENS;
    }
    val = SET_BITFIELD(val, RTC_MATCH_DATAS_MONTH_UNITS, rtc_reg_fmt.data_month_units);
    val = SET_BITFIELD(val, RTC_MATCH_DATAS_DAY_TENS, rtc_reg_fmt.data_day_tens);
    val = SET_BITFIELD(val, RTC_MATCH_DATAS_DAY_UNITS, rtc_reg_fmt.data_day_units);
    val = SET_BITFIELD(val, RTC_MATCH_DATAS_WEEK, rtc_reg_fmt.data_week);
    pmu_write(PMU1806_REG_RTC_MATCH_DATAS, val);

    // hour
    pmu_read(PMU1806_REG_RTC_MATCH_HOURS, &val);
    val = SET_BITFIELD(val, RTC_MATCH_HOURS_TENS, rtc_reg_fmt.hour_tens);
    val = SET_BITFIELD(val, RTC_MATCH_HOURS_UNITS, rtc_reg_fmt.hour_units);
    pmu_write(PMU1806_REG_RTC_MATCH_HOURS, val);

    // minute_second
    pmu_read(PMU1806_REG_RTC_MATCH_MIN_SEC, &val);
    val = SET_BITFIELD(val, RTC_MATCH_TIME_MIN_TENS, rtc_reg_fmt.min_tens);
    val = SET_BITFIELD(val, RTC_MATCH_TIME_MIN_UNITS, rtc_reg_fmt.min_units);
    val = SET_BITFIELD(val, RTC_MATCH_TIME_SEC_TENS, rtc_reg_fmt.sec_tens);
    val = SET_BITFIELD(val, RTC_MATCH_TIME_SEC_UNITS, rtc_reg_fmt.sec_units);
    pmu_write(PMU1806_REG_RTC_MATCH_MIN_SEC, val);

    pmu_read(PMU_REG_INT_EN, &val);
    val |= RTC_INT_EN_0;
    pmu_write(PMU_REG_INT_EN, val);

    int_unlock(lock);

    return 0;
}

static int pmu_ext_rtc_calendar_get_alarm(struct RTC_CALENDAR_FORMAT_T *p_calendar)
{
    uint32_t lock;
    uint16_t val;
    struct RTC_REG_VAL_FORMAT_T rtc_reg_fmt = {0, };

    if (p_calendar == NULL) {
        return -2;
    }

    lock = int_lock();
    // year
    pmu_read(PMU1806_REG_RTC_MATCH_YEARS, &val);
    rtc_reg_fmt.year_tens = GET_BITFIELD(val, RTC_GET_YEARS_TENS);
    rtc_reg_fmt.year_units = GET_BITFIELD(val, RTC_GET_YEARS_UNITS);
    p_calendar->year = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.year_tens, rtc_reg_fmt.year_units) + RTC_CALENDAR_YEAR_REF;

    // data
    pmu_read(PMU1806_REG_RTC_MATCH_DATAS, &val);
    if (val & RTC_GET_DATAS_MONTH_TENS) {
        rtc_reg_fmt.data_month_tens = 1;
    } else {
        rtc_reg_fmt.data_month_tens = 0;
    }
    rtc_reg_fmt.data_month_units = GET_BITFIELD(val, RTC_GET_DATAS_MONTH_UNITS);
    p_calendar->month = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.data_month_tens, rtc_reg_fmt.data_month_units);

    rtc_reg_fmt.data_day_tens = GET_BITFIELD(val, RTC_GET_DATAS_DAY_TENS);
    rtc_reg_fmt.data_day_units = GET_BITFIELD(val, RTC_GET_DATAS_DAY_UNITS);
    p_calendar->day = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.data_day_tens, rtc_reg_fmt.data_day_units);

    rtc_reg_fmt.data_week = GET_BITFIELD(val, RTC_GET_DATAS_WEEK);
    p_calendar->week = rtc_reg_fmt.data_week;

    // hour
    pmu_read(PMU1806_REG_RTC_MATCH_HOURS, &val);
    rtc_reg_fmt.hour_tens = GET_BITFIELD(val, RTC_GET_HOURS_TENS);
    rtc_reg_fmt.hour_units = GET_BITFIELD(val, RTC_GET_HOURS_UNITS);
    p_calendar->hour = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.hour_tens, rtc_reg_fmt.hour_units);

    // minute_second
    pmu_read(PMU1806_REG_RTC_MATCH_MIN_SEC, &val);
    rtc_reg_fmt.min_tens = GET_BITFIELD(val, RTC_GET_TIME_MIN_TENS);
    rtc_reg_fmt.min_units = GET_BITFIELD(val, RTC_GET_TIME_MIN_UNITS);
    p_calendar->minute = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.min_tens, rtc_reg_fmt.min_units);

    rtc_reg_fmt.sec_tens = GET_BITFIELD(val, RTC_GET_TIME_SEC_TENS);
    rtc_reg_fmt.sec_units = GET_BITFIELD(val, RTC_GET_TIME_SEC_UNITS);
    p_calendar->second = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.sec_tens, rtc_reg_fmt.sec_units);

    int_unlock(lock);

    return 0;
}

static int pmu_ext_rtc_calendar_set(struct RTC_CALENDAR_FORMAT_T *p_calendar)
{
    uint32_t lock;
    uint16_t val;
    struct RTC_REG_VAL_FORMAT_T rtc_reg_fmt = {0, };

    if (p_calendar == NULL) {
        return -2;
    }

    lock = int_lock();
    val = rtc_calendar_is_invalid(p_calendar, true);
    if (val) {
        ASSERT(false, "%s: Invalid calendar! error=0x%04x", __func__, val);
    }

    rtc_reg_fmt.year_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->year);
    rtc_reg_fmt.year_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->year);

    if (RTC_CALENDAR2REG_VAL_TENS(p_calendar->month) != 0) {
        rtc_reg_fmt.data_month_tens = 1;
    } else {
        rtc_reg_fmt.data_month_tens = 0;
    }
    rtc_reg_fmt.data_month_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->month);

    rtc_reg_fmt.data_day_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->day);
    rtc_reg_fmt.data_day_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->day);

    rtc_reg_fmt.data_week = p_calendar->week;

    rtc_reg_fmt.hour_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->hour);
    rtc_reg_fmt.hour_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->hour);

    rtc_reg_fmt.min_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->minute);
    rtc_reg_fmt.min_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->minute);

    rtc_reg_fmt.sec_tens = RTC_CALENDAR2REG_VAL_TENS(p_calendar->second);
    rtc_reg_fmt.sec_units = RTC_CALENDAR2REG_VAL_UNITS(p_calendar->second);

    // year
    pmu_read(PMU1806_REG_RTC_LOAD_YEARS, &val);
    val = SET_BITFIELD(val, RTC_LOAD_YEARS_TENS, rtc_reg_fmt.year_tens);
    val = SET_BITFIELD(val, RTC_LOAD_YEARS_UNITS, rtc_reg_fmt.year_units);
    pmu_write(PMU1806_REG_RTC_LOAD_YEARS, val);

    // data
    pmu_read(PMU1806_REG_RTC_LOAD_DATAS_EN, &val);
    if (rtc_reg_fmt.data_month_tens) {
        val |= RTC_LOAD_DATAS_MONTH_TENS;
    } else {
        val &= ~RTC_LOAD_DATAS_MONTH_TENS;
    }
    val = SET_BITFIELD(val, RTC_LOAD_DATAS_MONTH_UNITS, rtc_reg_fmt.data_month_units);
    val = SET_BITFIELD(val, RTC_LOAD_DATAS_DAY_TENS, rtc_reg_fmt.data_day_tens);
    val = SET_BITFIELD(val, RTC_LOAD_DATAS_DAY_UNITS, rtc_reg_fmt.data_day_units);
    val = SET_BITFIELD(val, RTC_LOAD_DATAS_WEEK, rtc_reg_fmt.data_week);
    pmu_write(PMU1806_REG_RTC_LOAD_DATAS_EN, val);

    // hour
    pmu_read(PMU1806_REG_RTC_LOAD_HOURS, &val);
    val = SET_BITFIELD(val, RTC_LOAD_HOURS_TENS, rtc_reg_fmt.hour_tens);
    val = SET_BITFIELD(val, RTC_LOAD_HOURS_UNITS, rtc_reg_fmt.hour_units);
    pmu_write(PMU1806_REG_RTC_LOAD_HOURS, val);

    // minute_second
    pmu_read(PMU1806_REG_RTC_LOAD_MIN_SEC_EN, &val);
    val = SET_BITFIELD(val, RTC_LOAD_TIME_MIN_TENS, rtc_reg_fmt.min_tens);
    val = SET_BITFIELD(val, RTC_LOAD_TIME_MIN_UNITS, rtc_reg_fmt.min_units);
    val = SET_BITFIELD(val, RTC_LOAD_TIME_SEC_TENS, rtc_reg_fmt.sec_tens);
    val = SET_BITFIELD(val, RTC_LOAD_TIME_SEC_UNITS, rtc_reg_fmt.sec_units);
    pmu_write(PMU1806_REG_RTC_LOAD_MIN_SEC_EN, val);

    pmu_read(PMU1809_REG_RTC_CFG_178, &val);
    val |= RTC_TIME_LOAD;
    pmu_write(PMU1809_REG_RTC_CFG_178, val);
    hal_sys_timer_delay_us(RTC_CALENDAR_LOAD_TIME_STABLE_TIME_US);

    int_unlock(lock);

    return 0;
}

static int pmu_ext_rtc_calendar_get(struct RTC_CALENDAR_FORMAT_T *p_calendar)
{
    uint32_t lock;
    uint16_t val;
    struct RTC_REG_VAL_FORMAT_T rtc_reg_fmt = {0, };

    if (p_calendar == NULL) {
        return -2;
    }

    lock = int_lock();
    // year
    pmu_read(PMU1806_REG_RTC_GET_YEARS, &val);
    rtc_reg_fmt.year_tens = GET_BITFIELD(val, RTC_GET_YEARS_TENS);
    rtc_reg_fmt.year_units = GET_BITFIELD(val, RTC_GET_YEARS_UNITS);
    p_calendar->year = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.year_tens, rtc_reg_fmt.year_units) + RTC_CALENDAR_YEAR_REF;

    // data
    pmu_read(PMU1806_REG_RTC_GET_DATAS, &val);
    if (val & RTC_GET_DATAS_MONTH_TENS) {
        rtc_reg_fmt.data_month_tens = 1;
    } else {
        rtc_reg_fmt.data_month_tens = 0;
    }
    rtc_reg_fmt.data_month_units = GET_BITFIELD(val, RTC_GET_DATAS_MONTH_UNITS);
    p_calendar->month = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.data_month_tens, rtc_reg_fmt.data_month_units);

    rtc_reg_fmt.data_day_tens = GET_BITFIELD(val, RTC_GET_DATAS_DAY_TENS);
    rtc_reg_fmt.data_day_units = GET_BITFIELD(val, RTC_GET_DATAS_DAY_UNITS);
    p_calendar->day = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.data_day_tens, rtc_reg_fmt.data_day_units);

    rtc_reg_fmt.data_week = GET_BITFIELD(val, RTC_GET_DATAS_WEEK);
    p_calendar->week = rtc_reg_fmt.data_week;

    // hour
    pmu_read(PMU1806_REG_RTC_GET_HOURS, &val);
    rtc_reg_fmt.hour_tens = GET_BITFIELD(val, RTC_GET_HOURS_TENS);
    rtc_reg_fmt.hour_units = GET_BITFIELD(val, RTC_GET_HOURS_UNITS);
    p_calendar->hour = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.hour_tens, rtc_reg_fmt.hour_units);

    // minute_second
    pmu_read(PMU1806_REG_RTC_GET_MIN_SEC, &val);
    rtc_reg_fmt.min_tens = GET_BITFIELD(val, RTC_GET_TIME_MIN_TENS);
    rtc_reg_fmt.min_units = GET_BITFIELD(val, RTC_GET_TIME_MIN_UNITS);
    p_calendar->minute = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.min_tens, rtc_reg_fmt.min_units);

    rtc_reg_fmt.sec_tens = GET_BITFIELD(val, RTC_GET_TIME_SEC_TENS);
    rtc_reg_fmt.sec_units = GET_BITFIELD(val, RTC_GET_TIME_SEC_UNITS);
    p_calendar->second = RTC_REG_VAL2CALENDAR(rtc_reg_fmt.sec_tens, rtc_reg_fmt.sec_units);

    int_unlock(lock);

    return 0;
}
#endif /* RTC_CALENDAR */

static void BOOT_TEXT_FLASH_LOC pmu_ext_shutdown(bool shipment)
{
    uint16_t val;

    pmu_read(PMU_REG_CHARGER_CFG, &val);
    val |= REG_CHARGE_INTR_EN;
    pmu_write(PMU_REG_CHARGER_CFG,val);

    pmu_read(PMU_REG_SLEEP_CFG, &val);
#ifdef CHG_OUT_PWRON
    val |= AC_OUT_LDO_ON_EN;
#else
    val &= ~AC_OUT_LDO_ON_EN;
#endif
    pmu_write(PMU_REG_SLEEP_CFG, val);

    // Reset SAR
    pmu_read(PMU_REG_THERM, &val);
    val = (val & ~REG_GPADC_RESETN) | REG_GPADC_RESETN_DR;
    pmu_write(PMU_REG_THERM, val);
    hal_sys_timer_delay(US_TO_TICKS(100));
    val &= ~(REG_GPADC_RESETN | REG_GPADC_RESETN_DR);
    pmu_write(PMU_REG_THERM, val);

#if defined(PMU_CLK_USE_EXT_CRYSTAL) && defined(POWER_OFF_KEEP_EXT32_CLKOUT)
    if (pmu_metal_id > HAL_CHIP_METAL_ID_0) {
        uint8_t pin_enabled = 0;

        pmu_read(PMU1806_REG_XO_32K, &val);
        if (val & REG_XO_32K_EXT1_EN) {
            pin_enabled |= (1 << PMU_EXT_CRYSTAL_CLKOUT_PIN_0);
        }
        if (val & REG_XO_32K_EXT2_EN) {
            pin_enabled |= (1 << PMU_EXT_CRYSTAL_CLKOUT_PIN_1);
        }
        pmu_read(PMU1806_REG_XO_32K_ISEL, &val);
        if (val & REG_XO_32K_EXT3_EN) {
            pin_enabled |= (1 << PMU_EXT_CRYSTAL_CLKOUT_PIN_2);
        }

        if (pin_enabled) {
            pmu_read(PMU_REG_BIAS_CFG, &val);
            val = (val & ~BG_VBG_SEL_REG) | BG_VBG_SEL_DR | PU_LP_BIAS_LDO_REG | PU_LP_BIAS_LDO_DR;
            pmu_write(PMU_REG_BIAS_CFG, val);

            // Load voltage comp val?
            pmu_read(PMU1809_REG_LDO_VSENSOR_VOLT, &val);
            if (vcodec_mv == 1800) {
                val = SET_BITFIELD(val, REG_LDO_VSENSOR_VBIT_NORMAL, PMU_SENSOR_1_8V);
            } else {
                val = SET_BITFIELD(val, REG_LDO_VSENSOR_VBIT_NORMAL, PMU_SENSOR_1_7V);
            }
            pmu_write(PMU1809_REG_LDO_VSENSOR_VOLT, val);

            pmu_read(PMU1809_REG_LDO_VSENSOR_CFG, &val);
            val |= REG_LDO_VSENSOR_PU_DR | REG_LDO_VSENSOR_PU_REG | REG_LDO_VSENSOR_LP_EN_DR | REG_LDO_VSENSOR_LP_EN_REG;
            pmu_write(PMU1809_REG_LDO_VSENSOR_CFG, val);
            hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);

            pmu_read(PMU1806_REG_XO_32K_ISEL, &val);
            val |= REG_XO_32K_PWR_SEL;
            pmu_write(PMU1806_REG_XO_32K_ISEL, val);
        }
    }
#endif

    // Power off
    pmu_read(PMU_REG_POWER_OFF,&val);
    val |= SOFT_POWER_OFF;
    for (int i = 0; i < 100; i++) {
        pmu_write(PMU_REG_POWER_OFF,val);
        hal_sys_timer_delay(MS_TO_TICKS(5));
    }

    hal_sys_timer_delay(MS_TO_TICKS(50));

    //can't reach here
    PMU_INFO_TRACE_IMM(0, "\nError: pmu shutdown failed!\n");
    hal_sys_timer_delay(MS_TO_TICKS(5));
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_boot_init_usb(void)
{
    uint16_t val;

    pmu_read(PMU_REG_USB_CFG, &val);
    val |= REG_LDO_VUSB_PU_REG;
    pmu_write(PMU_REG_USB_CFG, val);
}

static void BOOT_TEXT_FLASH_LOC pmu_ext_get_main_ctx(struct PMU_MAIN_CTX_T *ctx)
{
    if (ctx) {
        vcodec_mv = ctx->vcodec_mv;
        vana_mv = ctx->vana_mv;
        vext_mv = ctx->vext_mv;
        pmu_metal_id = ctx->ext_metal_id;
    }
}

static void pmu_ext_reg_dump(void)
{
    uint16_t reg, reg_s, reg_e, val;

    reg_s = 0x0;
    reg_e = 0x1F4;

    PMU_INFO_TRACE_IMM(0, "%s start", __func__);

    for (reg = reg_s; reg <= reg_e; reg++) {
        pmu_read(EXTPMU_REG(reg), &val);
        PMU_INFO_TRACE_IMM(0, "0x%04X=0x%04X", reg, val);
    }

    PMU_INFO_TRACE_IMM(0, "%s done", __func__);
}

const struct PMU_DRV_BOOT_OPS_T BOOT_RODATA_SRAM_LOC pmu_1806p_drv_boot_ops = {
    .boot_cause_init = pmu_ext_boot_cause_init,
    .boot_init = pmu_ext_boot_init,
    .ldo_dig_mv_to_val = pmu_ext_ldo_dig_mv_to_val,
    .dcdc_dig_mv_to_val = pmu_ext_dcdc_dig_mv_to_val,
    .logic_mv_to_val = pmu_ext_logic_mv_to_val,
    .dig_init_volt = pmu_ext_dig_init_volt,
    .wdt_stop = pmu_ext_wdt_stop,
    .wdt_config = pmu_ext_wdt_config,
    .wdt_start = pmu_ext_wdt_start,
    .wdt_feed = pmu_ext_wdt_feed,
    .get_ext_efuse = pmu_ext_get_ext_efuse,
    .external_crystal_init = pmu_ext_external_crystal_init,
#ifdef PMU_CLK_USE_EXT_CRYSTAL
    .clock_sel_ext32k = pmu_ext_clock_sel_ext32k,
#endif
    .shutdown = pmu_ext_shutdown,
    .boot_init_usb = pmu_ext_boot_init_usb,
    .get_main_ctx = pmu_ext_get_main_ctx,
#ifdef SINGLE_WIRE_UART_PMU
    .uart_enable = pmu_ext_uart_enable,
#endif
};

const struct PMU_DRV_OPS_T pmu_1806p_drv_ops = {
    .config_irq = pmu_ext_config_irq,
    .config_dcdc = pmu_ext_config_dcdc,
    .config_ldo = pmu_ext_config_ldo,
    .config_load_sw = pmu_ext_config_load_sw,
    .config_gpadc = pmu_ext_config_gpadc,
    .config_bandgap = pmu_ext_config_bandgap,
    .ldo_mode_en = pmu_ext_ldo_mode_en,
    .dcdc_ana_mode_en = pmu_ext_dcdc_ana_mode_en,
    .vcore_l_bypass_cfg = pmu_ext_vcore_l_bypass_cfg,
    .dcdc_dual_mode_en = pmu_ext_dcdc_dual_mode_en,
    .vhppa_mv_to_val = pmu_ext_vhppa_mv_to_val,
    .dcdc_hppa_en = pmu_ext_dcdc_hppa_en,
    .dcdc_hppa_set_volt = pmu_ext_dcdc_hppa_set_volt,
    .dcdc_hppa_get_volt = pmu_ext_dcdc_hppa_get_volt,
    .dcdc_ana_mv_to_val = pmu_ext_dcdc_ana_mv_to_val,
    .dcdc_ana_set_volt = pmu_ext_dcdc_ana_set_volt,
    .dcdc_ana_get_volt = pmu_ext_dcdc_ana_get_volt,
    .dcdc_dig_set_volt = pmu_ext_dcdc_dig_set_volt,
    .dcdc_dig_get_volt = pmu_ext_dcdc_dig_get_volt,
    .module_set_volt = pmu_ext_module_set_volt,
    .module_get_volt = pmu_ext_module_get_volt,
    .module_config = pmu_ext_module_config,
    .codec_mic_bias_noremap_enable = pmu_ext_codec_mic_bias_noremap_enable,
    .codec_mic_bias_set_volt = pmu_ext_codec_mic_bias_set_volt,
    .buck_vext_mv_to_val = pmu_ext_buck_vext_mv_to_val,
    .buck_vext_set_volt = pmu_ext_buck_vext_set_volt,
    .buck_vext_get_volt = pmu_ext_buck_vext_get_volt,
    .buck_vext_enable = pmu_ext_buck_vext_enable,
    .sleep_en = pmu_ext_sleep_en,
    .sleep = pmu_ext_sleep,
    .wakeup = pmu_ext_wakeup,
    .charger_init = pmu_ext_charger_init,
    .charger_set_irq_handler = pmu_ext_charger_set_irq_handler,
    .capsensor_set_irq_handler = pmu_ext_capsensor_set_irq_handler,
    .charger_get_status = pmu_ext_charger_get_status,
    .pwrkey_set_irq = pmu_ext_pwrkey_set_irq,
    .pwrkey_pressed = pmu_ext_pwrkey_pressed,
    .pwrkey_irq_value_to_state = pmu_ext_pwrkey_irq_value_to_state,
    .pwrkey_hw_reset_enable = pmu_ext_pwrkey_hw_reset_enable,
    .pwrkey_hw_reset_disable = pmu_ext_pwrkey_hw_reset_disable,
    .led_set_hiz = pmu_ext_led_set_hiz,
    .led_set_direction = pmu_ext_led_set_direction,
    .led_get_direction = pmu_ext_led_get_direction,
    .led_set_voltage_domains = pmu_ext_led_set_voltage_domains,
    .led_set_pull_select = pmu_ext_led_set_pull_select,
    .led_set_value = pmu_ext_led_set_value,
    .led_get_value = pmu_ext_led_get_value,
    .led_breathing_enable = pmu_ext_led_breathing_enable,
    .led_breathing_disable = pmu_ext_led_breathing_disable,
    .wdt_load_test = pmu_ext_wdt_load_test,
    .codec_vcm_enable = pmu_ext_codec_vcm_enable,
    .codec_vcm_enable_lpf = pmu_ext_codec_vcm_enable_lpf,
    .codec_lp_vcm = pmu_ext_codec_lp_vcm,
    .codec_set_vcm_low_vcm_lp = pmu_ext_codec_set_vcm_low_vcm_lp,
    .codec_set_vcm_low_vcm_lpf = pmu_ext_codec_set_vcm_low_vcm_lpf,
    .codec_set_vcm_low_vcm = pmu_ext_codec_set_vcm_low_vcm,
    .vio_mv_to_val = pmu_ext_vio_mv_to_val,
    .vio_enable = pmu_ext_vio_enable,
    .vsensor_mv_to_val = pmu_ext_vsensor_mv_to_val,
    .vsensor_enable = pmu_ext_vsensor_enable,
    .vusb_mv_to_val = pmu_ext_vusb_mv_to_val,
    .vusb_enable = pmu_ext_vusb_enable,
    .vusb_switch_enable = pmu_ext_vusb_switch_enable,
    .get_gpadc_data_bits = pmu_ext_get_gpadc_data_bits,
    .sar_adc_vref_enable = pmu_ext_sar_adc_vref_enable,
    .sar_adc_vref_disable = pmu_ext_sar_adc_vref_disable,
    .gpadc_div_ctrl = pmu_ext_gpadc_div_ctrl,
    .sar_input_buf_enable = pmu_ext_sar_input_buf_enable,
    .fast_wakeup_enable = pmu_ext_fast_wakeup_enable,
    .set_irq_unified_handler = pmu_ext_set_irq_unified_handler,
    .reg_dump = pmu_ext_reg_dump,
#ifdef PMU_FORCE_LP_MODE
    .module_force_lp_config = pmu_ext_module_force_lp_config,
    .bandgap_cfg_reset = pmu_ext_bandgap_cfg_reset,
    .big_bandgap_enable = pmu_ext_big_bandgap_enable,
#endif
#ifdef PMU_CLK_USE_EXT_CRYSTAL
    .external_crystal_enable = pmu_ext_external_crystal_enable,
    .external_crystal_clkout_enable = pmu_ext_external_crystal_clkout_enable,
    .external_crystal_clkout_disable = pmu_ext_external_crystal_clkout_disable,
    .external_crystal_capbit_set = pmu_ext_external_crystal_capbit_set,
    .external_crystal_capbit_get = pmu_ext_external_crystal_capbit_get,
#endif
#ifdef RTC_CALENDAR
    .rtc_calendar_init = pmu_ext_rtc_calendar_init,
    .rtc_calendar_set_irq_handler = pmu_ext_rtc_calendar_set_irq_handler,
    .rtc_calendar_poweron_enable = pmu_ext_rtc_calendar_poweron_enable,
    .rtc_calendar_alarm_clear = pmu_ext_rtc_calendar_alarm_clear,
    .rtc_calendar_set_alarm = pmu_ext_rtc_calendar_set_alarm,
    .rtc_calendar_get_alarm = pmu_ext_rtc_calendar_get_alarm,
    .rtc_calendar_set = pmu_ext_rtc_calendar_set,
    .rtc_calendar_get = pmu_ext_rtc_calendar_get,
#endif
};

// Next are the APIs that are not drv_ops

static void pmu_ext_psc_ana_intf_enable(enum PMU_PSC_ANA_INTF_USER_T user)
{
    uint16_t val;
    uint8_t old_map = pmu_ana_intf_user_map;
    bool update = false;

    old_map |= user;

    if (old_map != pmu_ana_intf_user_map) {
        update = true;
    }

    if (!update) {
        return;
    }

    if (pmu_ana_intf_user_map == 0) {
        pmu_read(PMU1806P_ANA_REG_18, &val);
        val |= REG_POWERUP;
        pmu_write(PMU1806P_ANA_REG_18, val);
        hal_sys_timer_delay_us(PMU_PSC_STABLE_TIME_US);
    }

    pmu_ana_intf_user_map |= user;
}

static void pmu_ext_psc_ana_intf_disable(enum PMU_PSC_ANA_INTF_USER_T user)
{
    uint16_t val;
    uint8_t old_map = pmu_ana_intf_user_map;
    bool update = false;

    old_map &= ~user;

    if (old_map != pmu_ana_intf_user_map) {
        update = true;
    }

    if (!update) {
        return;
    }

    pmu_ana_intf_user_map &= ~user;

    if (pmu_ana_intf_user_map == 0) {
        pmu_read(PMU1806P_ANA_REG_18, &val);
        val &= ~REG_POWERUP;
        pmu_write(PMU1806P_ANA_REG_18, val);
    }
}

void pmu_1806p_psc_codec_enable(int enable)
{
    if (enable) {
        pmu_ext_psc_ana_intf_enable(PMU_PSC_ANA_INTF_USER_CODEC);
    } else {
        pmu_ext_psc_ana_intf_disable(PMU_PSC_ANA_INTF_USER_CODEC);
    }
}

void pmu_1806p_psc_mip_enable(int enable)
{
    uint16_t val;

    if (enable) {
        pmu_ext_psc_ana_intf_enable(PMU_PSC_ANA_INTF_USER_MIP);

        pmu_read(PMU1806P_ANA_REG_18, &val);
        val |= REG_ISO_EN_DR;
        pmu_write(PMU1806P_ANA_REG_18, val);

        pmu_read(PMU1806P_ANA_REG_68, &val);
        val |= REG_POWERUP_MEM;
        pmu_write(PMU1806P_ANA_REG_68, val);
        hal_sys_timer_delay_us(PMU_PSC_STABLE_TIME_US);
    } else {
        pmu_read(PMU1806P_ANA_REG_18, &val);
        val &= ~REG_ISO_EN_DR;
        pmu_write(PMU1806P_ANA_REG_18, val);

        pmu_read(PMU1806P_ANA_REG_68, &val);
        val &= ~REG_POWERUP_MEM;
        pmu_write(PMU1806P_ANA_REG_68, val);

        pmu_ext_psc_ana_intf_disable(PMU_PSC_ANA_INTF_USER_MIP);
    }
}

#ifdef APSRAM_ENABLE
BOOT_TEXT_FLASH_LOC
#endif
void pmu_1806p_vext2_bypass_enable(int enable)
{
    uint16_t val;

    pmu_read(PMU_REG_LDO_VCORE_L, &val);
    if (enable) {
        val |= REG_LDO_VEXT2_BYPASS | REG_LDO_VEXT2_BYPASS_DR;
    } else {
        val = (val & ~REG_LDO_VEXT2_BYPASS) | REG_LDO_VEXT2_BYPASS_DR;
    }
    pmu_write(PMU_REG_LDO_VCORE_L, val);

    if (!enable) {
        hal_sys_timer_delay_us(PMU_LDO_PU_STABLE_TIME_US);
    }
}

#ifdef APSRAM_ENABLE
BOOT_TEXT_FLASH_LOC
#endif
void pmu_1806p_vext2_ramp_volt(uint16_t volt_mv, uint16_t volt_mv_sleep, int8_t volt_comp)
{
    uint16_t val, v, v_lp, old_v, old_v_lp;

    if (volt_mv == 1120) {
        v = PMU_LDO_VEXT2_1_12V;
    } else if (volt_mv == 1100) {
        v = PMU_LDO_VEXT2_1_1V;
    } else if (volt_mv == 1000) {
        v = PMU_LDO_VEXT2_1_0V;
    } else if (volt_mv == 900) {
        v = PMU_LDO_VEXT2_0_9V;
    } else {
        ASSERT(false, "%s: Invalid volt_mv:%d", __func__, volt_mv);
    }

    if (volt_mv_sleep == 1120) {
        v_lp = PMU_LDO_VEXT2_1_12V;
    } else if (volt_mv_sleep == 1100) {
        v_lp = PMU_LDO_VEXT2_1_1V;
    } else if (volt_mv_sleep == 900) {
        v_lp = PMU_LDO_VEXT2_0_9V;
    } else {
        ASSERT(false, "%s: Invalid volt_mv_sleep:%d", __func__, volt_mv_sleep);
    }

    v += volt_comp;
    v_lp += volt_comp;

    pmu_read(PMU1806P_REG_VEXT2_VOLT, &val);
    old_v = GET_BITFIELD(val, REG_LDO_VEXT2_VBIT_NORMAL);
    old_v_lp = GET_BITFIELD(val, REG_LDO_VEXT2_VBIT_DSLEEP);
    if (old_v < v) {
        while (old_v++ < v) {
            val = SET_BITFIELD(val, REG_LDO_VEXT2_VBIT_NORMAL, old_v);
            pmu_write(PMU1806P_REG_VEXT2_VOLT, val);
        }
    } else if (old_v != v || old_v_lp != v_lp) {
        val = SET_BITFIELD(val, REG_LDO_VEXT2_VBIT_NORMAL, v);
        val = SET_BITFIELD(val, REG_LDO_VEXT2_VBIT_DSLEEP, v_lp);
        pmu_write(PMU1806P_REG_VEXT2_VOLT, val);
    }

    pmu_read(PMU1806P_REG_VEXT2_CFG, &val);
    val = SET_BITFIELD(val, REG_LDO_VEXT2_VBIT_RC, v_lp);
    val |= REG_PU_LDO_VEXT2_DR | REG_PU_LDO_VEXT2 | REG_LP_EN_LDO_VEXT2 | REG_LP_EN_LDO_VEXT2_DR;
    pmu_write(PMU1806P_REG_VEXT2_CFG, val);
}

void pmu_1806p_vdig_codec_ramp_volt(uint16_t volt_mv, int8_t volt_comp)
{
    uint16_t val, v, old_v;

    if (volt_mv == 930) {
        v = PMU_LDO_VDIG_CODEC_0_93V;
    } else if (volt_mv == 910) {
        v = PMU_LDO_VDIG_CODEC_0_91V;
    } else {
        ASSERT(false, "%s: Invalid volt_mv:%d", __func__, volt_mv);
    }

    v += volt_comp;
#ifdef MTEST_ENABLED
    if (v) {
        v -= 1;
    }
#endif

    pmu_read(PMU_REG_LDO_VDIG_CODEC_VOLT, &val);
    old_v = GET_BITFIELD(val, REG_LDO_VDIG_CODEC_RES_SEL);
    if (old_v < v) {
        while (old_v++ < v) {
            val = SET_BITFIELD(val, REG_LDO_VDIG_CODEC_RES_SEL, old_v);
            pmu_write(PMU_REG_LDO_VDIG_CODEC_VOLT, val);
        }
    } else if (old_v != v) {
        val = SET_BITFIELD(val, REG_LDO_VDIG_CODEC_RES_SEL, v);
        pmu_write(PMU_REG_LDO_VDIG_CODEC_VOLT, val);
    }
}

static void _pmu_ext_gpio_irq_handler(uint16_t irq_status)
{
    uint16_t val_msked;
    uint16_t val, i;
    enum HAL_GPIO_PIN_T pin;
    uint32_t ary_idx;

    if (irq_status & GPIO_60_INTR_PMU) {
        // P0-P1 irq msked
        pmu_read(PMU1806P_REG_GPIO_P0_P1_INTR_MSKED, &val_msked);
        // gpio_p0_intr_msked[7:0]
        if (val_msked & 0xFF) {
            // reg_gpio_p0_intr_clr[7:0]
            val = val_msked & 0xFF;
            pmu_write(PMU1806P_REG_GPIO_P0_INTR_CLR, val);
        }
        // gpio_p1_intr_msked[15:8]
        if (val_msked & 0xFF00) {
            // reg_gpio_p1_intr_clr[7:0]
            val = (val_msked & 0xFF00) >> 8;
            pmu_write(PMU1806P_REG_GPIO_P1_INTR_CLR, val);
        }
        for (i = 0; i < 16; i++) {
            if (val_msked & (1 << i)) {
                if (pmu_gpio_irq_handler[i]) {
                    pmu_gpio_both_edge_irq_type[i] = HAL_GPIO_BOTH_EDGE_IRQ_TYPE_RISING;
                    pin = HAL_GPIO_PIN_PMU_P0_0 + i;
                    pmu_gpio_irq_handler[i](pin);
                } else {
                    TRACE(0, "%s: ##But handler is NULL? mskd:0x%x LINE:%u", __func__, val_msked, __LINE__);
                }
            }
        }

        // p2-p3 posedge irq check
        pmu_read(PMU1806P_REG_GPIO_P2_P3_INTR_MSKED, &val_msked);
        // gpio_p2_intr_msked[7:0]
        if (val_msked & 0xFF) {
            // reg_gpio_p2_intr_clr[7:0]
            val = val_msked & 0xFF;
            pmu_write(PMU1806P_REG_GPIO_P2_INTR_CLR, val);
        }
        // gpio_p3_intr_msked[15:8]
        if (val_msked & 0xFF00) {
            // reg_gpio_p3_intr_clr[7:0]
            val = (val_msked & 0xFF00) >> 8;
            pmu_write(PMU1806P_REG_GPIO_P3_INTR_CLR, val);
        }
        for (i = 0; i < 16; i++) {
            if (val_msked & (1 << i)) {
                ary_idx = HAL_GPIO_PIN_PMU_P2_0 - HAL_GPIO_PIN_PMU_P0_0;
                if (pmu_gpio_irq_handler[i + ary_idx]) {
                    pmu_gpio_both_edge_irq_type[i + ary_idx] = HAL_GPIO_BOTH_EDGE_IRQ_TYPE_RISING;
                    pin = HAL_GPIO_PIN_PMU_P2_0 + i;
                    pmu_gpio_irq_handler[i + (HAL_GPIO_PIN_PMU_P2_0 - HAL_GPIO_PIN_PMU_P0_0)](pin);
                } else {
                    TRACE(0, "%s: ##But handler is NULL? mskd:0x%x LINE:%u", __func__, val_msked, __LINE__);
                }
            }
        }
    }

    // Both edge falling irq will enter
    if (irq_status & GPIO_60_NEDG_INTR_PMU) {
        // p0-p1
        pmu_read(PMU1806P_REG_GPIO_P0_P1_NEDG_INTR_MSKED, &val_msked);
        // gpio_p0_nedg_intr_msked[7:0]
        if (val_msked & 0xFF) {
            // reg_gpio_p0_intr_nedg_clr[15:8]
            val = (val_msked & 0xFF) << 8;
            pmu_write(PMU1806P_REG_GPIO_P0_INTR_CLR, val);
        }
        // gpio_p1_nedg_intr_msked[15:8]
        if (val_msked & 0xFF00) {
            // reg_gpio_p1_intr_nedg_clr[15:8]
            val = val_msked & 0xFF00;
            pmu_write(PMU1806P_REG_GPIO_P1_INTR_CLR, val);
        }
        for (i = 0; i < 16; i++) {
            if (val_msked & (1 << i)) {
                if (pmu_gpio_irq_handler[i]) {
                    pmu_gpio_both_edge_irq_type[i] = HAL_GPIO_BOTH_EDGE_IRQ_TYPE_FALLING;
                    pin = HAL_GPIO_PIN_PMU_P0_0 + i;
                    pmu_gpio_irq_handler[i](pin);
                } else {
                    TRACE(0, "%s: ##But handler is NULL? mskd:0x%x LINE:%u", __func__, val_msked, __LINE__);
                }
            }
        }

        // p2-p3
        pmu_read(PMU1806P_REG_GPIO_P2_P3_NEDG_INTR_MSKED, &val_msked);
        // gpio_p2_nedg_intr_msked[7:0]
        if (val_msked & 0xFF) {
            // reg_gpio_p2_intr_nedg_clr[15:8]
            val = (val_msked & 0xFF) << 8;
            pmu_write(PMU1806P_REG_GPIO_P2_INTR_CLR, val);
        }
        // gpio_p3_nedg_intr_msked[15:8]
        if (val_msked & 0xFF00) {
            // reg_gpio_p3_intr_nedg_clr[15:8]
            val = val_msked & 0xFF00;
            pmu_write(PMU1806P_REG_GPIO_P3_INTR_CLR, val);
        }
        for (i = 0; i < 16; i++) {
            if (val_msked & (1 << i)) {
                ary_idx = HAL_GPIO_PIN_PMU_P2_0 - HAL_GPIO_PIN_PMU_P0_0;
                if (pmu_gpio_irq_handler[i + ary_idx]) {
                    pmu_gpio_both_edge_irq_type[i + ary_idx] = HAL_GPIO_BOTH_EDGE_IRQ_TYPE_FALLING;
                    pin = HAL_GPIO_PIN_PMU_P2_0 + i;
                    pmu_gpio_irq_handler[i + ary_idx](pin);
                } else {
                    TRACE(0, "%s: ##But handler is NULL? mskd:0x%x LINE:%u", __func__, val_msked, __LINE__);
                }
            }
        }
    }

    // Only bank4 GPIOS support IRQ
    if (pmu_metal_id > HAL_CHIP_METAL_ID_1) {
        pmu_read(PMU1806P_ANA_REG_GPIO_P4_INTR_MSKED, &val_msked);
        if (val_msked) {
            pmu_write(PMU1806P_ANA_REG_GPIO_P4_INTR_CLR, val_msked);
            for (i = 0; i < 16; i++) {
                uint16_t bit_mask = (1 << i);

                if (val_msked & bit_mask) {
                    uint8_t gpio_bit_idx = i % 8;
                    uint8_t handler_idx = gpio_bit_idx + (HAL_GPIO_PIN_PMU_P4_0 - HAL_GPIO_PIN_PMU_P0_0);
                    if (i < 8) {
                        pmu_gpio_both_edge_irq_type[handler_idx] = PMU_GPIO_IRQ_RISING;
                    } else {
                        pmu_gpio_both_edge_irq_type[handler_idx] = HAL_GPIO_BOTH_EDGE_IRQ_TYPE_FALLING;
                    }

                    if (pmu_gpio_irq_handler[handler_idx]) {
                        pmu_gpio_irq_handler[handler_idx](HAL_GPIO_PIN_PMU_P4_0 + gpio_bit_idx);
                    } else {
                        TRACE(0, "%s: ##But handler is NULL? mskd:0x%x LINE:%u", __func__, val_msked, __LINE__);
                    }
                }
            }
        }
    }
}

static void pmu_ext_gpio_irq_init(void)
{
    uint16_t val;
    static bool inited = false;

    if (!inited) {
        pmu_ext_set_irq_unified_handler(PMU_IRQ_TYPE_GPIO, _pmu_ext_gpio_irq_handler);

        // Always use 32k by default
        // P40~P77 only support 32k
        // db_target must >= 1
        pmu_read(PMU1806P_REG_GPIO_CLK_CFG, &val);
        val = (val & ~(REG_GPIO_CLK_OSC_SEL | REG_GPIO_OSC_CLK_EN | REG_GPIO_RC_CLK_EN)) | REG_GPIO_CLK_32K_SEL;
        pmu_write(PMU1806P_REG_GPIO_CLK_CFG, val);

        val = REG_PMU_GPIO_L_DB_TARGET(1) | REG_PMU_GPIO_H_DB_TARGET(1);
        pmu_write(PMU1806P_REG_GPIO_P0_P1_DB_TARGET, val);
        pmu_write(PMU1806P_REG_GPIO_P2_P3_DB_TARGET, val);

        pmu_read(PMU1806P_ANA_REG_GPIO_P4_DB_TARGET, &val);
        val = SET_BITFIELD(val, REG_PMU_GPIO_L_DB_TARGET, 1);
        pmu_write(PMU1806P_ANA_REG_GPIO_P4_DB_TARGET, val);

        pmu_read(PMU1806P_ANA_REG_GPIO_P5_DB_TARGET, &val);
        val = SET_BITFIELD(val, REG_PMU_GPIO_L_DB_TARGET, 1);
        pmu_write(PMU1806P_ANA_REG_GPIO_P5_DB_TARGET, val);

        pmu_read(PMU1806P_ANA_REG_GPIO_P6_DB_TARGET, &val);
        val = SET_BITFIELD(val, REG_PMU_GPIO_L_DB_TARGET, 1);
        pmu_write(PMU1806P_ANA_REG_GPIO_P6_DB_TARGET, val);

        pmu_read(PMU1806P_ANA_REG_GPIO_P7_DB_TARGET, &val);
        val = SET_BITFIELD(val, REG_PMU_GPIO_L_DB_TARGET, 1);
        pmu_write(PMU1806P_ANA_REG_GPIO_P7_DB_TARGET, val);

        inited = true;
    }
}

enum HAL_GPIO_DIR_T pmu_1806p_gpio_pin_get_dir(enum HAL_GPIO_PIN_T pin)
{
    uint16_t reg_oen_enb;
    uint16_t reg_oen_enb_val;
    uint16_t data_out_shift_pin;
    enum HAL_GPIO_PIN_T max_pin = HAL_GPIO_PIN_PMU_P7_7;
    enum HAL_GPIO_PIN_T min_pin = HAL_GPIO_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (pin < HAL_GPIO_PIN_PMU_P4_0) {
        if (pin < HAL_GPIO_PIN_PMU_P1_0) {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P0_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P0_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P2_0) {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P1_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P1_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P3_0) {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P2_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P2_DATA_OUT_OENB;
        } else {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P3_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P3_DATA_OUT_OENB;
        }
    } else {
        if (pin < HAL_GPIO_PIN_PMU_P5_0) {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P4_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P4_OENB_AIO_EN;
        } else if (pin < HAL_GPIO_PIN_PMU_P6_0) {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P5_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P5_OENB_AIO_EN;
        } else if (pin < HAL_GPIO_PIN_PMU_P7_0) {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P6_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P6_OENB_AIO_EN;
        } else {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P7_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P7_OENB_AIO_EN;
        }
    }

    pmu_read(reg_oen_enb, &reg_oen_enb_val);
    return (reg_oen_enb_val & data_out_shift_pin) ? HAL_GPIO_DIR_IN : HAL_GPIO_DIR_OUT;
}

void pmu_1806p_gpio_pin_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir)
{
    uint16_t reg_rx_en;
    uint16_t rx_en_shift_pin;
    uint16_t reg_oen_enb;
    uint16_t data_out_shift_pin;
    uint16_t val;
    enum HAL_GPIO_PIN_T max_pin = HAL_GPIO_PIN_PMU_P7_7;
    enum HAL_GPIO_PIN_T min_pin = HAL_GPIO_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (pin < HAL_GPIO_PIN_PMU_P4_0) {
        if (pin < HAL_GPIO_PIN_PMU_P1_0) {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P0_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P0_DATA_OUT_OENB;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P0_0);
            reg_rx_en = PMU1806P_REG_GPIO_P0_AIO_EN;
        } else if (pin < HAL_GPIO_PIN_PMU_P2_0) {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P1_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P1_DATA_OUT_OENB;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P1_0);
            reg_rx_en = PMU1806P_REG_GPIO_P1_AIO_EN;
        } else if (pin < HAL_GPIO_PIN_PMU_P3_0) {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P2_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P2_DATA_OUT_OENB;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P2_0);
            reg_rx_en = PMU1806P_REG_GPIO_P2_AIO_EN;
        } else {
            data_out_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P3_0);
            reg_oen_enb = PMU1806P_REG_GPIO_P3_DATA_OUT_OENB;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P3_0);
            reg_rx_en = PMU1806P_REG_GPIO_P3_AIO_EN;
        }
    } else {
        if (pin < HAL_GPIO_PIN_PMU_P5_0) {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P4_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P4_OENB_AIO_EN;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P4_0);
            reg_rx_en = PMU1806P_ANA_REG_GPIO_P4_OENB_AIO_EN;
        } else if (pin < HAL_GPIO_PIN_PMU_P6_0) {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P5_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P5_OENB_AIO_EN;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P5_0);
            reg_rx_en = PMU1806P_ANA_REG_GPIO_P5_OENB_AIO_EN;
        } else if (pin < HAL_GPIO_PIN_PMU_P7_0) {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P6_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P6_OENB_AIO_EN;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P6_0);
            reg_rx_en = PMU1806P_ANA_REG_GPIO_P6_OENB_AIO_EN;
        } else {
            data_out_shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P7_0) + 8);
            reg_oen_enb = PMU1806P_ANA_REG_GPIO_P7_OENB_AIO_EN;

            rx_en_shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P7_0);
            reg_rx_en = PMU1806P_ANA_REG_GPIO_P7_OENB_AIO_EN;
        }
    }

    // aio_en=0
    pmu_read(reg_rx_en, &val);
    val &= ~rx_en_shift_pin;
    pmu_write(reg_rx_en, val);

    pmu_read(reg_oen_enb, &val);
    if (dir == HAL_GPIO_DIR_OUT) {
        // oenb=0
        val &= ~data_out_shift_pin;
    } else {
        // oenb=1
        val |= data_out_shift_pin;
    }
    pmu_write(reg_oen_enb, val);
}

void pmu_1806p_gpio_pin_set(enum HAL_GPIO_PIN_T pin)
{
    uint16_t reg;
    uint16_t val;
    uint16_t shift_pin;
    enum HAL_GPIO_PIN_T max_pin = HAL_GPIO_PIN_PMU_P7_7;
    enum HAL_GPIO_PIN_T min_pin = HAL_GPIO_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (pin < HAL_GPIO_PIN_PMU_P4_0) {
        if (pin < HAL_GPIO_PIN_PMU_P1_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P0_0) + 8);
            reg = PMU1806P_REG_GPIO_P0_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P2_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P1_0) + 8);
            reg = PMU1806P_REG_GPIO_P1_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P3_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P2_0) + 8);
            reg = PMU1806P_REG_GPIO_P2_DATA_OUT_OENB;
        } else {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P3_0) + 8);
            reg = PMU1806P_REG_GPIO_P3_DATA_OUT_OENB;
        }
    } else {
        if (pin < HAL_GPIO_PIN_PMU_P5_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P4_0);
            reg = PMU1806P_ANA_REG_GPIO_P4_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P6_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P5_0);
            reg = PMU1806P_ANA_REG_GPIO_P5_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P7_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P6_0);
            reg = PMU1806P_ANA_REG_GPIO_P6_DATA_IN_OUT;
        } else {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P7_0);
            reg = PMU1806P_ANA_REG_GPIO_P7_DATA_IN_OUT;
        }
    }

    pmu_read(reg, &val);
    val |= shift_pin;
    pmu_write(reg, val);
}

void pmu_1806p_gpio_pin_clr(enum HAL_GPIO_PIN_T pin)
{
    uint16_t reg;
    uint16_t val;
    uint16_t shift_pin;
    enum HAL_GPIO_PIN_T max_pin = HAL_GPIO_PIN_PMU_P7_7;
    enum HAL_GPIO_PIN_T min_pin = HAL_GPIO_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (pin < HAL_GPIO_PIN_PMU_P4_0) {
        if (pin < HAL_GPIO_PIN_PMU_P1_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P0_0) + 8);
            reg = PMU1806P_REG_GPIO_P0_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P2_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P1_0) + 8);
            reg = PMU1806P_REG_GPIO_P1_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P3_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P2_0) + 8);
            reg = PMU1806P_REG_GPIO_P2_DATA_OUT_OENB;
        } else {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P3_0) + 8);
            reg = PMU1806P_REG_GPIO_P3_DATA_OUT_OENB;
        }
    } else {
        if (pin < HAL_GPIO_PIN_PMU_P5_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P4_0);
            reg = PMU1806P_ANA_REG_GPIO_P4_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P6_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P5_0);
            reg = PMU1806P_ANA_REG_GPIO_P5_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P7_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P6_0);
            reg = PMU1806P_ANA_REG_GPIO_P6_DATA_IN_OUT;
        } else {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P7_0);
            reg = PMU1806P_ANA_REG_GPIO_P7_DATA_IN_OUT;
        }
    }

    pmu_read(reg, &val);
    val &= ~shift_pin;
    pmu_write(reg, val);
}

uint8_t pmu_1806p_gpio_pin_get_output_val(enum HAL_GPIO_PIN_T pin)
{
    uint16_t reg;
    uint16_t val;
    uint16_t shift_pin;
    enum HAL_GPIO_PIN_T max_pin = HAL_GPIO_PIN_PMU_P7_7;
    enum HAL_GPIO_PIN_T min_pin = HAL_GPIO_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (pin < HAL_GPIO_PIN_PMU_P4_0) {
        if (pin < HAL_GPIO_PIN_PMU_P1_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P0_0) + 8);
            reg = PMU1806P_REG_GPIO_P0_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P2_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P1_0) + 8);
            reg = PMU1806P_REG_GPIO_P1_DATA_OUT_OENB;
        } else if (pin < HAL_GPIO_PIN_PMU_P3_0) {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P2_0) + 8);
            reg = PMU1806P_REG_GPIO_P2_DATA_OUT_OENB;
        } else {
            shift_pin = 1 << ((pin - HAL_GPIO_PIN_PMU_P3_0) + 8);
            reg = PMU1806P_REG_GPIO_P3_DATA_OUT_OENB;
        }
    } else {
        if (pin < HAL_GPIO_PIN_PMU_P5_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P4_0);
            reg = PMU1806P_ANA_REG_GPIO_P4_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P6_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P5_0);
            reg = PMU1806P_ANA_REG_GPIO_P5_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P7_0) {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P6_0);
            reg = PMU1806P_ANA_REG_GPIO_P6_DATA_IN_OUT;
        } else {
            shift_pin = 1 << (pin - HAL_GPIO_PIN_PMU_P7_0);
            reg = PMU1806P_ANA_REG_GPIO_P7_DATA_IN_OUT;
        }
    }

    pmu_read(reg, &val);
    return !!(val & shift_pin);
}

uint8_t pmu_1806p_gpio_pin_get_input_val(enum HAL_GPIO_PIN_T pin)
{
    uint16_t reg;
    uint16_t val;
    uint16_t io_mask = 0;
    uint16_t shift_pin;
    enum HAL_GPIO_PIN_T max_pin = HAL_GPIO_PIN_PMU_P7_7;
    enum HAL_GPIO_PIN_T min_pin = HAL_GPIO_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (pin < HAL_GPIO_PIN_PMU_P4_0) {
        if (pin < HAL_GPIO_PIN_PMU_P2_0) {
            shift_pin = pin - HAL_GPIO_PIN_PMU_P0_0;
            reg = PMU1806P_REG_GPIO_P0_P1_DATA_IN;
        } else {
            shift_pin = pin - HAL_GPIO_PIN_PMU_P2_0;
            reg = PMU1806P_REG_GPIO_P2_P3_DATA_IN;
        }
    } else {
        if (pin < HAL_GPIO_PIN_PMU_P5_0) {
            shift_pin = (pin - HAL_GPIO_PIN_PMU_P4_0) + 8;
            reg = PMU1806P_ANA_REG_GPIO_P4_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P6_0) {
            shift_pin = (pin - HAL_GPIO_PIN_PMU_P5_0) + 8;
            reg = PMU1806P_ANA_REG_GPIO_P5_DATA_IN_OUT;
        } else if (pin < HAL_GPIO_PIN_PMU_P7_0) {
            shift_pin = (pin - HAL_GPIO_PIN_PMU_P6_0) + 8;
            reg = PMU1806P_ANA_REG_GPIO_P6_DATA_IN_OUT;
        } else {
            shift_pin = (pin - HAL_GPIO_PIN_PMU_P7_0) + 8;
            reg = PMU1806P_ANA_REG_GPIO_P7_DATA_IN_OUT;
        }
    }

    io_mask = 1 << shift_pin;
    pmu_read(reg, &val);
    return !!(val & io_mask);
}

void pmu_1806p_gpio_pin_set_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir, uint8_t val_for_out)
{
    if (dir == HAL_GPIO_DIR_OUT) {
        if (val_for_out) {
            pmu_1806p_gpio_pin_set(pin);
        } else {
            pmu_1806p_gpio_pin_clr(pin);
        }
    }
    pmu_1806p_gpio_pin_dir(pin, dir);
}

uint8_t pmu_1806p_gpio_setup_irq(enum HAL_GPIO_PIN_T pin, const struct HAL_GPIO_IRQ_CFG_T *cfg)
{
    uint32_t lock;
    uint16_t reg_edge_lv_sel, reg_pos_sel;
    uint16_t reg_intr_msk, reg_intr_db_en;
    uint16_t shift;
    uint16_t reg_offset;
    uint16_t val;

    if (pmu_metal_id > HAL_CHIP_METAL_ID_1) {
        if (pin >= HAL_GPIO_PIN_PMU_P5_0 ) {
            ASSERT(false, "%s: Bad pin! pin:%u", __func__, pin);
        }
    } else {
        if (pin >= HAL_GPIO_PIN_PMU_P2_6) {
            ASSERT(false, "%s: Bad pin! pin:%u", __func__, pin);
        }
    }
    ASSERT(!(cfg->irq_type == HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE && cfg->irq_polarity == HAL_GPIO_IRQ_POLARITY_EDGE_BOTH),
        "%s: Both edge cfg conflict with level sensitive! pin: %u", __func__, pin);

    pmu_ext_gpio_irq_init();

    lock = int_lock();

    shift = (1 << ((pin - HAL_GPIO_PIN_PMU_P0_0) % 8));

    if (pin < HAL_GPIO_PIN_PMU_P4_0) {
        reg_offset = ((pin - HAL_GPIO_PIN_PMU_P0_0) / 8) * 6;
        if (pin >= HAL_GPIO_PIN_PMU_P2_0) {
            reg_offset -= 1;
        }
        reg_edge_lv_sel = PMU1806P_REG_GPIO_P0_EDGE_LV_SEL + reg_offset;
        reg_pos_sel = PMU1806P_REG_GPIO_P0_POS_NEG_SEL + reg_offset;
        reg_intr_msk = PMU1806P_REG_GPIO_P0_INTR_MSK + reg_offset;
        reg_intr_db_en = PMU1806P_REG_GPIO_P0_INTR_EN_DB + reg_offset;
    } else {
        reg_offset = ((pin - HAL_GPIO_PIN_PMU_P4_0) / 8) * 7;
        reg_edge_lv_sel = PMU1806P_ANA_REG_GPIO_P0_EDGE_LV_SEL + reg_offset;
        reg_pos_sel = PMU1806P_ANA_REG_GPIO_P0_POS_NEG_SEL + reg_offset;
        reg_intr_msk = PMU1806P_ANA_REG_GPIO_P4_INTR_MSK + reg_offset;
        reg_intr_db_en = PMU1806P_ANA_REG_GPIO_P4_INTR_EN_DB + reg_offset;
    }

    if (cfg->irq_enable) {
        pmu_read(reg_edge_lv_sel, &val);
        // edge_intr_sel[7:0]
        if (cfg->irq_type == HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE) {
            val &= ~shift;
        } else {
            val |= shift;
        }
        pmu_write(reg_edge_lv_sel, val);

        if (cfg->irq_polarity == HAL_GPIO_IRQ_POLARITY_EDGE_BOTH) {
            // both edge
            // pos_intr_sel[7:0]
            // neg_intr_sel[15:8]
            pmu_read(reg_pos_sel, &val);
            val |= shift | (shift << 8);
            pmu_write(reg_pos_sel, val);
        } else {
            if (cfg->irq_type == HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE) {
                // edge
                pmu_read(reg_pos_sel, &val);
                // pos_intr_sel[7:0]
                if (cfg->irq_polarity == HAL_GPIO_IRQ_POLARITY_HIGH_RISING) {
                    val |= shift;
                } else {
                    val &= ~shift;
                }
                pmu_write(reg_pos_sel, val);
            } else {
                // level
                // lowlvl_intr_sel[15:8]
                if (cfg->irq_polarity == HAL_GPIO_IRQ_POLARITY_HIGH_RISING) {
                    val &= ~(shift << 8);
                } else {
                    val |= (shift << 8);
                }
                pmu_write(reg_edge_lv_sel, val);
            }
        }

        // intr_en[15:8]
        // db_bypass[7:0]
        pmu_read(reg_intr_db_en, &val);
        val |= (shift << 8);
        if (cfg->irq_debounce) {
            val &= ~shift;
        } else {
            val |= shift;
        }
        pmu_write(reg_intr_db_en, val);

        // intr_nedg_msk[15:8]
        // intr_msk[7:0]
        pmu_read(reg_intr_msk, &val);
        if (cfg->irq_polarity == HAL_GPIO_IRQ_POLARITY_EDGE_BOTH) {
            val |= (shift << 8);
        }
        val |= shift;
        pmu_write(reg_intr_msk, val);

        if (cfg->irq_handler) {
            pmu_gpio_irq_handler[pin - HAL_GPIO_PIN_PMU_P0_0] = cfg->irq_handler;
        }
    } else {
        // intr_en[15:8]
        pmu_read(reg_intr_db_en, &val);
        val &= ~(shift << 8);
        pmu_write(reg_intr_db_en, val);

        // intr_nedg_msk[15:8]
        // intr_msk[7:0]
        pmu_read(reg_intr_msk, &val);
        val &= ~((shift << 8) | shift);
        pmu_write(reg_intr_msk, val);

        pmu_gpio_irq_handler[pin - HAL_GPIO_PIN_PMU_P0_0] = NULL;
    }

    int_unlock(lock);

    return 0;
}

enum HAL_GPIO_BOTH_EDGE_IRQ_TYPE_T pmu_1806p_gpio_both_edge_irq_type_get(enum HAL_GPIO_PIN_T pin)
{
    return pmu_gpio_both_edge_irq_type[pin - HAL_GPIO_PIN_PMU_P0_0];
}

uint32_t pmu_1806p_gpio_set_io_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel)
{
    uint32_t pu_idx;
    uint32_t pd_idx;
    uint16_t reg;
    uint16_t val;
    uint16_t shift_pin;
    enum HAL_IOMUX_PIN_T max_pin = HAL_IOMUX_PIN_PMU_P7_7;
    enum HAL_IOMUX_PIN_T min_pin = HAL_IOMUX_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (pin < HAL_IOMUX_PIN_PMU_P1_0) {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P0_0);
        reg = PMU1806P_REG_P0_PULL_SEL;
        pd_idx = shift_pin << 8;
        pu_idx = shift_pin;
    } else if (pin < HAL_IOMUX_PIN_PMU_P2_0) {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P1_0);
        reg = PMU1806P_REG_P1_PULL_SEL;
        pd_idx = shift_pin << 8;
        pu_idx = shift_pin;
    } else if (pin < HAL_IOMUX_PIN_PMU_P3_0) {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P2_0);
        reg = PMU1806P_REG_P2_PULL_SEL;
        pd_idx = shift_pin << 8;
        pu_idx = shift_pin;
    } else if (pin < HAL_IOMUX_PIN_PMU_P4_0) {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P3_0);
        reg = PMU1806P_REG_P3_PULL_SEL;
        pd_idx = shift_pin << 8;
        pu_idx = shift_pin;
    } else if (pin < HAL_IOMUX_PIN_PMU_P5_0) {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P4_0);
        pd_idx = shift_pin;
        pu_idx = shift_pin << 8;
        reg = PMU1806P_ANA_REG_P4_PULL_SEL;
    } else if (pin < HAL_IOMUX_PIN_PMU_P6_0) {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P5_0);
        pd_idx = shift_pin;
        pu_idx = shift_pin << 8;
        reg = PMU1806P_ANA_REG_P5_PULL_SEL;
    } else if (pin < HAL_IOMUX_PIN_PMU_P7_0) {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P6_0);
        pd_idx = shift_pin;
        pu_idx = shift_pin << 8;
        reg = PMU1806P_ANA_REG_P6_PULL_SEL;
    } else {
        shift_pin = 1 << (pin - HAL_IOMUX_PIN_PMU_P7_0);
        pd_idx = shift_pin;
        pu_idx = shift_pin << 8;
        reg = PMU1806P_ANA_REG_P7_PULL_SEL;
    }

    pmu_read(reg, &val);
    val &= ~(pd_idx | pu_idx);
    if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
        val |= pd_idx;
    } else if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
        val |= pu_idx;
    }
    pmu_write(reg, val);

    return 0;
}

uint32_t pmu_1806p_gpio_set_io_drv(enum HAL_IOMUX_PIN_T pin, uint32_t val)
{
    uint16_t reg_addr;
    uint16_t reg_val;
    uint16_t shift;
    enum HAL_IOMUX_PIN_T max_pin = HAL_IOMUX_PIN_PMU_P7_7;
    enum HAL_IOMUX_PIN_T min_pin = HAL_IOMUX_PIN_PMU_P0_0;

    ASSERT((pin >= min_pin && pin <= max_pin), "%s: Bad pin: %u", __func__, pin);

    if (val > 7) {
        return 4;
    }

    if (pin < HAL_IOMUX_PIN_PMU_P4_0) {
        if (pin < HAL_IOMUX_PIN_PMU_P1_0) {
            reg_addr = PMU1806P_REG_P0_0_P0_4_DRV - (pin - HAL_IOMUX_PIN_PMU_P0_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P0_0) % 5 * 3;
        } else if (pin < HAL_IOMUX_PIN_PMU_P2_0) {
            reg_addr = PMU1806P_REG_P1_0_P1_4_DRV - (pin - HAL_IOMUX_PIN_PMU_P1_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P1_0) % 5 * 3;
        } else if (pin < HAL_IOMUX_PIN_PMU_P3_0) {
            reg_addr = PMU1806P_REG_P2_0_P2_4_DRV - (pin - HAL_IOMUX_PIN_PMU_P2_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P2_0) % 5 * 3;
        } else { // (pin < HAL_IOMUX_PIN_PMU_P4_0)
            reg_addr = PMU1806P_REG_P3_0_P3_4_DRV - (pin - HAL_IOMUX_PIN_PMU_P3_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P3_0) % 5 * 3;
        }
    } else {
        if (pin < HAL_IOMUX_PIN_PMU_P5_0) {
            reg_addr = PMU1806P_ANA_REG_P4_0_P4_4_DRV + (pin - HAL_IOMUX_PIN_PMU_P4_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P4_0) % 5 * 3;
        } else if (pin < HAL_IOMUX_PIN_PMU_P6_0) {
            reg_addr = PMU1806P_ANA_REG_P5_0_P5_4_DRV + (pin - HAL_IOMUX_PIN_PMU_P5_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P5_0) % 5 * 3;
        } else if (pin < HAL_IOMUX_PIN_PMU_P7_0) {
            reg_addr = PMU1806P_ANA_REG_P6_0_P6_4_DRV + (pin - HAL_IOMUX_PIN_PMU_P6_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P6_0) % 5 * 3;
        } else { // (pin < HAL_IOMUX_PIN_PMU_NUM)
            reg_addr = PMU1806P_ANA_REG_P7_0_P7_4_DRV + (pin - HAL_IOMUX_PIN_PMU_P7_0) / 5;
            shift = (pin - HAL_IOMUX_PIN_PMU_P7_0) % 5 * 3;
        }
    }

    pmu_read(reg_addr, &reg_val);
    reg_val = (reg_val & ~(0x7 << shift)) | (val << shift);
    pmu_write(reg_addr, reg_val);

    return 0;
}

uint32_t pmu_1806p_gpio_set_io_bank_pull_select(uint32_t bank, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel)
{
    uint16_t reg, val, pu_val, pd_val;

    if (bank > 7) {
        return 1;
    }

    if (bank < 4) {
        reg = PMU1806P_REG_P0_PULL_SEL + 3 * bank;
        pu_val = 0xFF;
        pd_val = 0xFF00;
    } else {
        reg = PMU1806P_ANA_REG_P4_PULL_SEL + 3 * bank;
        pu_val = 0xFF00;
        pd_val = 0xFF;
    }

    val = 0;
    if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
        val = pd_val;
    } else if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
        val = pu_val;
    }
    pmu_write(reg, val);

    return 0;
}

void pmu_1806p_gpio_set_i2c_sw(enum HAL_GPIO_PIN_T pin, int enable)
{
    uint16_t val;

    if (pin >= HAL_GPIO_PIN_PMU_P0_4 && pin <= HAL_GPIO_PIN_PMU_P0_7) {
        pmu_read(PMU1806P_REG_6D, &val);
        if (enable) {
            val |= (I2C_SW_4 << (pin - HAL_GPIO_PIN_PMU_P0_4));
        } else {
            val &= ~(I2C_SW_4 << (pin - HAL_GPIO_PIN_PMU_P0_4));
        }
        pmu_write(PMU1806P_REG_6D, val);
    } else if (pin >= HAL_GPIO_PIN_PMU_P2_4 && pin <= HAL_GPIO_PIN_PMU_P2_7) {
        pmu_read(PMU1806P_REG_6D, &val);
        if (enable) {
            val |= (I2C_SW_4 << (pin - HAL_GPIO_PIN_PMU_P2_4));
        } else {
            val &= ~(I2C_SW_4 << (pin - HAL_GPIO_PIN_PMU_P2_4));
        }
        pmu_write(PMU1806P_REG_6D, val);
    }
}

void pmu_1806p_gpio_set_connect_function(enum HAL_GPIO_PIN_T pin, int enable)
{
    uint16_t val;

    if (pin >= HAL_GPIO_PIN_PMU_P0_0 && pin <= HAL_GPIO_PIN_PMU_P0_3) {
        pmu_read(PMU1806P_REG_CONNECT_FUNC, &val);
        if (enable) {
            val |= (GPIO_P2_P0_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P0_0)));
        } else {
            val &= ~(GPIO_P2_P0_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P0_0)));
        }
        pmu_write(PMU1806P_REG_CONNECT_FUNC, val);
    } else if (pin >= HAL_GPIO_PIN_PMU_P2_0 && pin <= HAL_GPIO_PIN_PMU_P2_3) {
        pmu_read(PMU1806P_REG_CONNECT_FUNC, &val);
        if (enable) {
            val |= (GPIO_P2_P0_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P2_0)));
        } else {
            val &= ~(GPIO_P2_P0_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P2_0)));
        }
        pmu_write(PMU1806P_REG_CONNECT_FUNC, val);
    } else if (pin >= HAL_GPIO_PIN_PMU_P1_0 && pin <= HAL_GPIO_PIN_PMU_P1_7) {
        pmu_read(PMU1806P_REG_CONNECT_FUNC, &val);
        if (enable) {
            val |= (GPIO_P3_P1_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P1_0)));
        } else {
            val &= ~(GPIO_P3_P1_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P1_0)));
        }
        pmu_write(PMU1806P_REG_CONNECT_FUNC, val);
    } else if (pin >= HAL_GPIO_PIN_PMU_P3_0 && pin <= HAL_GPIO_PIN_PMU_P3_7) {
        pmu_read(PMU1806P_REG_CONNECT_FUNC, &val);
        if (enable) {
            val |= (GPIO_P3_P1_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P3_0)));
        } else {
            val &= ~(GPIO_P3_P1_CONNECT_FUNC(1 << (pin - HAL_GPIO_PIN_PMU_P3_0)));
        }
        pmu_write(PMU1806P_REG_CONNECT_FUNC, val);
    }
}

void BOOT_TEXT_FLASH_LOC pmu_1806p_vana_init_volt(uint16_t mv)
{
    uint16_t val, vbit;

    if (mv == 1250) {
        vbit = PMU_LDO_ANA_1_25V;
    } else if (mv == 1200) {
        vbit = PMU_LDO_ANA_1_2V;
    } else if (mv == 1100) {
        vbit = PMU_LDO_ANA_1_1V;
    } else if (mv == 1000) {
        vbit = PMU_LDO_ANA_1_0V;
    } else if (mv == 900) {
        vbit = PMU_LDO_ANA_0_9V;
    } else {
        return;
    }

    pmu_read(PMU_REG_ANA_CFG, &val);
    val = SET_BITFIELD(val, LDO_ANA_VBIT_NORMAL, vbit);
    pmu_write(PMU_REG_ANA_CFG, val);
}
