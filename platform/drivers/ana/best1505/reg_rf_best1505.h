/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __REG_RF_BEST1505_H__
#define __REG_RF_BEST1505_H__

#include "plat_types.h"
#include "pmu.h"

enum RF_REG_T {
    RF_REG_00   = RF_REG(0x00),
    RF_REG_2003 = RF2_REG(0x03),
    RF_REG_2004 = RF2_REG(0x04),
    RF_REG_2006 = RF2_REG(0x06),
    RF_REG_2008 = RF2_REG(0x08),
    RF_REG_2009 = RF2_REG(0x09),
    RF_REG_200A = RF2_REG(0x0A),
    RF_REG_200B = RF2_REG(0x0B),
    RF_REG_200C = RF2_REG(0x0C),
    RF_REG_200D = RF2_REG(0x0D),
    RF_REG_200F = RF2_REG(0x0F),
    RF_REG_201A = RF2_REG(0x1A),
    RF_REG_202C = RF2_REG(0x2C),
    RF_REG_2039 = RF2_REG(0x39),
    RF_REG_2051 = RF2_REG(0x51),
    RF_REG_2052 = RF2_REG(0x52),
    RF_REG_2060 = RF2_REG(0x60),
    RF_REG_2066 = RF2_REG(0x66),
    RF_REG_206D = RF2_REG(0x6D),
    RF_REG_206E = RF2_REG(0x6E),
    RF_REG_206F = RF2_REG(0x6F),
};

// REG_2001
#define REG_XTAL_MDLL_CLK96M_DAC_EN_DR      (1 << 0)
#define REG_XTAL_MDLL_CLK96M_DAC_EN         (1 << 1)
#define REG_XTAL_MDLL_LPF_PRECHARGE_DR      (1 << 2)
#define REG_XTAL_MDLL_LPF_PRECHARGE         (1 << 3)
#define REG_XTAL_MDLL_CLK_ADC_EN_I_1M       (1 << 4)
#define REG_XTAL_MDLL_CLK_ADC_EN_I_2M       (1 << 5)
#define REG_XTAL_MDLL_CLK_ADC_EN_I_4M       (1 << 6)
#define REG_XTAL_MDLL_PFD_RSTB_DR           (1 << 7)
#define REG_XTAL_MDLL_PFD_RSTB              (1 << 8)
#define REG_RESETN_RF_PD_DR                 (1 << 9)
#define REG_RESETN_RF_PD                    (1 << 10)
#define REG_XTAL_MDLL_BUFFER_PU_I_DR        (1 << 12)
#define REG_XTAL_MDLL_BUFFER_PU_I           (1 << 13)
#define REG_XTAL_MDLL_CLK_ADC_EN_I_DR       (1 << 14)
#define REG_XTAL_MDLL_CLK_ADC_EN_I          (1 << 15)

// REG_2002
#define RDATA_RF_MEM_SHIFT                  0
#define RDATA_RF_MEM_MASK                   (0xFFFF << RDATA_RF_MEM_SHIFT)
#define RDATA_RF_MEM(n)                     BITFIELD_VAL(RDATA_RF_MEM, n)

// REG_2003
#define REG_BT_XTAL_PU_BUF_SHIFT            0
#define REG_BT_XTAL_PU_BUF_MASK             (0xFF << REG_BT_XTAL_PU_BUF_SHIFT)
#define REG_BT_XTAL_PU_BUF(n)               BITFIELD_VAL(REG_BT_XTAL_PU_BUF, n)
#define REG_BT_XTAL_PU_BUF_SLEEP_SHIFT      8
#define REG_BT_XTAL_PU_BUF_SLEEP_MASK       (0xFF << REG_BT_XTAL_PU_BUF_SLEEP_SHIFT)
#define REG_BT_XTAL_PU_BUF_SLEEP(n)         BITFIELD_VAL(REG_BT_XTAL_PU_BUF_SLEEP, n)

// REG_2004
#define REG_XTAL_MDLL_EDGE_SW               (1 << 0)
#define REG_XTAL_MDLL_FLT_EN                (1 << 1)
#define REG_XTAL_MDLL_DIG_SWRC_SHIFT        2
#define REG_XTAL_MDLL_DIG_SWRC_MASK         (0x7 << REG_XTAL_MDLL_DIG_SWRC_SHIFT)
#define REG_XTAL_MDLL_DIG_SWRC(n)           BITFIELD_VAL(REG_XTAL_MDLL_DIG_SWRC, n)
#define REG_XTAL_MDLL_DAC_SWRC_SHIFT        5
#define REG_XTAL_MDLL_DAC_SWRC_MASK         (0x7 << REG_XTAL_MDLL_DAC_SWRC_SHIFT)
#define REG_XTAL_MDLL_DAC_SWRC(n)           BITFIELD_VAL(REG_XTAL_MDLL_DAC_SWRC, n)
#define REG_XTAL_MDLL_CORE_SWRC_SHIFT       8
#define REG_XTAL_MDLL_CORE_SWRC_MASK        (0x7 << REG_XTAL_MDLL_CORE_SWRC_SHIFT)
#define REG_XTAL_MDLL_CORE_SWRC(n)          BITFIELD_VAL(REG_XTAL_MDLL_CORE_SWRC, n)
#define REG_XTAL_MDLL_CLK_DAC_SEL_SHIFT     11
#define REG_XTAL_MDLL_CLK_DAC_SEL_MASK      (0x3 << REG_XTAL_MDLL_CLK_DAC_SEL_SHIFT)
#define REG_XTAL_MDLL_CLK_DAC_SEL(n)        BITFIELD_VAL(REG_XTAL_MDLL_CLK_DAC_SEL, n)
#define REG_XTAL_MDLL_CLK_ADC_SEL_SHIFT     13
#define REG_XTAL_MDLL_CLK_ADC_SEL_MASK      (0x3 << REG_XTAL_MDLL_CLK_ADC_SEL_SHIFT)
#define REG_XTAL_MDLL_CLK_ADC_SEL(n)        BITFIELD_VAL(REG_XTAL_MDLL_CLK_ADC_SEL, n)
#define REG_XTAL_KICK_3STAGE_EN             (1 << 15)

// REG_2006
#define REG_PU_BT_XTAL_DLY_SHIFT            0
#define REG_PU_BT_XTAL_DLY_MASK             (0x3FF << REG_PU_BT_XTAL_DLY_SHIFT)
#define REG_PU_BT_XTAL_DLY(n)               BITFIELD_VAL(REG_PU_BT_XTAL_DLY, n)
#define REG_BT_XTAL_KICKDONE_DLYNUM_SHIFT   10
#define REG_BT_XTAL_KICKDONE_DLYNUM_MASK    (0x7 << REG_BT_XTAL_KICKDONE_DLYNUM_SHIFT)
#define REG_BT_XTAL_KICKDONE_DLYNUM(n)      BITFIELD_VAL(REG_BT_XTAL_KICKDONE_DLYNUM, n)

// REG_2007
#define REG_XTAL_MDLL_DLL_LEAD_LV           (1 << 0)
#define REG_XTAL_MDLL_DIGLOOP_CLK_LV        (1 << 1)

// REG_2008
#define REG_XTAL_MAIN_CF_SEL_SHIFT          0
#define REG_XTAL_MAIN_CF_SEL_MASK           (0x7F << REG_XTAL_MAIN_CF_SEL_SHIFT)
#define REG_XTAL_MAIN_CF_SEL(n)             BITFIELD_VAL(REG_XTAL_MAIN_CF_SEL, n)
#define REG_XTAL_MAIN_CMOM_IN1_SHIFT        7
#define REG_XTAL_MAIN_CMOM_IN1_MASK         (0xFF << REG_XTAL_MAIN_CMOM_IN1_SHIFT)
#define REG_XTAL_MAIN_CMOM_IN1(n)           BITFIELD_VAL(REG_XTAL_MAIN_CMOM_IN1, n)

// REG_2009
#define REG_XTAL_MAIN_CMOM_IN2_SHIFT        0
#define REG_XTAL_MAIN_CMOM_IN2_MASK         (0xFF << REG_XTAL_MAIN_CMOM_IN2_SHIFT)
#define REG_XTAL_MAIN_CMOM_IN2(n)           BITFIELD_VAL(REG_XTAL_MAIN_CMOM_IN2, n)
#define REG_XTAL_MAIN_CMOM_OUT1_SHIFT       8
#define REG_XTAL_MAIN_CMOM_OUT1_MASK        (0xFF << REG_XTAL_MAIN_CMOM_OUT1_SHIFT)
#define REG_XTAL_MAIN_CMOM_OUT1(n)          BITFIELD_VAL(REG_XTAL_MAIN_CMOM_OUT1, n)

// REG_200A
#define REG_XTAL_MAIN_CMOM_OUT2_SHIFT       0
#define REG_XTAL_MAIN_CMOM_OUT2_MASK        (0xFF << REG_XTAL_MAIN_CMOM_OUT2_SHIFT)
#define REG_XTAL_MAIN_CMOM_OUT2(n)          BITFIELD_VAL(REG_XTAL_MAIN_CMOM_OUT2, n)
#define REG_XTAL_MAIN_CORE_NUM1_SHIFT       8
#define REG_XTAL_MAIN_CORE_NUM1_MASK        (0x7 << REG_XTAL_MAIN_CORE_NUM1_SHIFT)
#define REG_XTAL_MAIN_CORE_NUM1(n)          BITFIELD_VAL(REG_XTAL_MAIN_CORE_NUM1, n)
#define REG_XTAL_MAIN_CORE_NUM2_SHIFT       11
#define REG_XTAL_MAIN_CORE_NUM2_MASK        (0x7 << REG_XTAL_MAIN_CORE_NUM2_SHIFT)
#define REG_XTAL_MAIN_CORE_NUM2(n)          BITFIELD_VAL(REG_XTAL_MAIN_CORE_NUM2, n)
#define REG_XTAL_MAIN_CURR_DOUBLE           (1 << 14)
#define REG_XTAL_MAIN_DIODE_BYPASS_N        (1 << 15)

// REG_200B
#define REG_XTAL_MAIN_DIODE_BYPASS_P        (1 << 0)
#define REG_XTAL_MAIN_KICK_STAGE1_SHIFT     1
#define REG_XTAL_MAIN_KICK_STAGE1_MASK      (0x1F << REG_XTAL_MAIN_KICK_STAGE1_SHIFT)
#define REG_XTAL_MAIN_KICK_STAGE1(n)        BITFIELD_VAL(REG_XTAL_MAIN_KICK_STAGE1, n)
#define REG_XTAL_MAIN_KICK_STAGE2_SHIFT     6
#define REG_XTAL_MAIN_KICK_STAGE2_MASK      (0x1F << REG_XTAL_MAIN_KICK_STAGE2_SHIFT)
#define REG_XTAL_MAIN_KICK_STAGE2(n)        BITFIELD_VAL(REG_XTAL_MAIN_KICK_STAGE2, n)
#define REG_XTAL_LDO_DIODE_VBN_RC_BYP       (1 << 11)
#define REG_XTAL_LDO_DIODE_VBP_RC_BYP       (1 << 12)
#define REG_XTAL_LDO_DIODE_VFB_RC_BYP       (1 << 13)
#define REG_XTAL_LDO_OUTCHIP_EN             (1 << 14)
#define REG_XTAL_LDO_OUTCHIP_HP_EN          (1 << 15)

// REG_200C
#define REG_XTAL_AMP_T_SHIFT                0
#define REG_XTAL_AMP_T_MASK                 (0x7 << REG_XTAL_AMP_T_SHIFT)
#define REG_XTAL_AMP_T(n)                   BITFIELD_VAL(REG_XTAL_AMP_T, n)
#define REG_XTAL_AMP_DR                     (1 << 4)
#define REG_BT_XTAL_CMOM_DR                 (1 << 6)
#define REG_XTAL_LDO_VTUNE_OTHER_SHIFT      7
#define REG_XTAL_LDO_VTUNE_OTHER_MASK       (0x7 << REG_XTAL_LDO_VTUNE_OTHER_SHIFT)
#define REG_XTAL_LDO_VTUNE_OTHER(n)         BITFIELD_VAL(REG_XTAL_LDO_VTUNE_OTHER, n)
#define REG_BT_TXON_DR                      (1 << 12)
#define REG_BT_TXON                         (1 << 13)
#define REG_BT_RXON_DR                      (1 << 14)
#define REG_BT_RXON                         (1 << 15)

// REG_200D
#define REG_XTAL_MAIN_ICORE_SEL1_SHIFT      2
#define REG_XTAL_MAIN_ICORE_SEL1_MASK       (0x3F << REG_XTAL_MAIN_ICORE_SEL1_SHIFT)
#define REG_XTAL_MAIN_ICORE_SEL1(n)         BITFIELD_VAL(REG_XTAL_MAIN_ICORE_SEL1, n)
#define REG_XTAL_MAIN_ICORE_SEL2_SHIFT      8
#define REG_XTAL_MAIN_ICORE_SEL2_MASK       (0x3F << REG_XTAL_MAIN_ICORE_SEL2_SHIFT)
#define REG_XTAL_MAIN_ICORE_SEL2(n)         BITFIELD_VAL(REG_XTAL_MAIN_ICORE_SEL2, n)
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_1M_SHIFT 14
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_1M_MASK (0x3 << REG_XTAL_MDLL_CLK_ADC_SEL_I_1M_SHIFT)
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_1M(n)   BITFIELD_VAL(REG_XTAL_MDLL_CLK_ADC_SEL_I_1M, n)

// REG_200E
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_2M_SHIFT 11
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_2M_MASK (0x3 << REG_XTAL_MDLL_CLK_ADC_SEL_I_2M_SHIFT)
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_2M(n)   BITFIELD_VAL(REG_XTAL_MDLL_CLK_ADC_SEL_I_2M, n)
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_4M_SHIFT 13
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_4M_MASK (0x3 << REG_XTAL_MDLL_CLK_ADC_SEL_I_4M_SHIFT)
#define REG_XTAL_MDLL_CLK_ADC_SEL_I_4M(n)   BITFIELD_VAL(REG_XTAL_MDLL_CLK_ADC_SEL_I_4M, n)

// REG_200F
#define REG_BT_XTAL_PRECHARGE_VALUE_SHIFT   0
#define REG_BT_XTAL_PRECHARGE_VALUE_MASK    (0x7 << REG_BT_XTAL_PRECHARGE_VALUE_SHIFT)
#define REG_BT_XTAL_PRECHARGE_VALUE(n)      BITFIELD_VAL(REG_BT_XTAL_PRECHARGE_VALUE, n)
#define REG_BT_XTAL_PRECHARGE               (1 << 3)
#define REG_BT_XTAL_PRECHARGE_DR            (1 << 4)
#define REG_BT_XTAL_STABLE_DR               (1 << 5)
#define REG_BT_XTAL_STABLE                  (1 << 6)
#define REG_BT_XTAL_PU_DR                   (1 << 7)
#define REG_BT_XTAL_PU                      (1 << 8)
#define REG_XTAL_SWRC_OUTCHIP_SHIFT         9
#define REG_XTAL_SWRC_OUTCHIP_MASK          (0x1F << REG_XTAL_SWRC_OUTCHIP_SHIFT)
#define REG_XTAL_SWRC_OUTCHIP(n)            BITFIELD_VAL(REG_XTAL_SWRC_OUTCHIP, n)
#define REG_XTAL_OUTCHIP_DRV_SHIFT          14
#define REG_XTAL_OUTCHIP_DRV_MASK           (0x3 << REG_XTAL_OUTCHIP_DRV_SHIFT)
#define REG_XTAL_OUTCHIP_DRV(n)             BITFIELD_VAL(REG_XTAL_OUTCHIP_DRV, n)

// REG_2010
#define REG_BT_XTAL_PU_BUF_HP_SHIFT         0
#define REG_BT_XTAL_PU_BUF_HP_MASK          (0x1F << REG_BT_XTAL_PU_BUF_HP_SHIFT)
#define REG_BT_XTAL_PU_BUF_HP(n)            BITFIELD_VAL(REG_BT_XTAL_PU_BUF_HP, n)
#define REG_BT_XTAL_PU_BUF_HP_SLEEP_SHIFT   5
#define REG_BT_XTAL_PU_BUF_HP_SLEEP_MASK    (0x1F << REG_BT_XTAL_PU_BUF_HP_SLEEP_SHIFT)
#define REG_BT_XTAL_PU_BUF_HP_SLEEP(n)      BITFIELD_VAL(REG_BT_XTAL_PU_BUF_HP_SLEEP, n)
#define REG_MDLL_DELAY_CAL_EN_DR            (1 << 13)
#define REG_MDLL_DELAY_CAL_EN               (1 << 14)

// REG_2012
#define REG_XTAL_MDLL_RSTB_DR               (1 << 14)
#define REG_XTAL_MDLL_RSTB                  (1 << 15)

// REG_2013
#define RESERVED_XTAL_SHIFT                 0
#define RESERVED_XTAL_MASK                  (0xFFFF << RESERVED_XTAL_SHIFT)
#define RESERVED_XTAL(n)                    BITFIELD_VAL(RESERVED_XTAL, n)

// REG_2015
#define XTAL_KICKB_DLY                      (1 << 0)
#define XTAL_READY_MUX                      (1 << 4)

// REG_2017
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22_SHIFT 0
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22_MASK (0x7 << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22(n) BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH22, n)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46_SHIFT 3
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46_MASK (0x7 << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46(n) BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH46, n)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70_SHIFT 6
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70_MASK (0x7 << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70(n) BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_CH70, n)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER_SHIFT 9
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER_MASK (0x7 << REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER_SHIFT)
#define REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER(n) BITFIELD_VAL(REG_XTAL_MDLL_OUTBUFFER_SWRC_I_OTHER, n)

// REG_2018
#define REG_XTAL_LDO_VTUNE_CH22_SHIFT       0
#define REG_XTAL_LDO_VTUNE_CH22_MASK        (0x7 << REG_XTAL_LDO_VTUNE_CH22_SHIFT)
#define REG_XTAL_LDO_VTUNE_CH22(n)          BITFIELD_VAL(REG_XTAL_LDO_VTUNE_CH22, n)
#define REG_XTAL_LDO_VTUNE_CH46_SHIFT       3
#define REG_XTAL_LDO_VTUNE_CH46_MASK        (0x7 << REG_XTAL_LDO_VTUNE_CH46_SHIFT)
#define REG_XTAL_LDO_VTUNE_CH46(n)          BITFIELD_VAL(REG_XTAL_LDO_VTUNE_CH46, n)
#define REG_XTAL_LDO_VTUNE_CH70_SHIFT       6
#define REG_XTAL_LDO_VTUNE_CH70_MASK        (0x7 << REG_XTAL_LDO_VTUNE_CH70_SHIFT)
#define REG_XTAL_LDO_VTUNE_CH70(n)          BITFIELD_VAL(REG_XTAL_LDO_VTUNE_CH70, n)

// REG_2019
#define REG_DIG_XTAL_MDLL_RDAC_IN_LV_SHIFT  0
#define REG_DIG_XTAL_MDLL_RDAC_IN_LV_MASK   (0x3FF << REG_DIG_XTAL_MDLL_RDAC_IN_LV_SHIFT)
#define REG_DIG_XTAL_MDLL_RDAC_IN_LV(n)     BITFIELD_VAL(REG_DIG_XTAL_MDLL_RDAC_IN_LV, n)
#define REG_MDLL_DLPF_IDN_IN_DR             (1 << 10)

// REG_201A
#define REG_XTAL_MDLL_DLPF_RSTN_DR          (1 << 0)
#define REG_XTAL_MDLL_DLPF_RSTN             (1 << 1)
#define REG_CLK_MDLL_DLPF_POL               (1 << 2)
#define REG_CLK_MDLL_DLPF_SEL               (1 << 3)
#define REG_MDLL_DLPF_DIV_VALUE_SHIFT       4
#define REG_MDLL_DLPF_DIV_VALUE_MASK        (0x7 << REG_MDLL_DLPF_DIV_VALUE_SHIFT)
#define REG_MDLL_DLPF_DIV_VALUE(n)          BITFIELD_VAL(REG_MDLL_DLPF_DIV_VALUE, n)

// REG_201B
#define REG_CLK_EN_MODE_AON_SHIFT           0
#define REG_CLK_EN_MODE_AON_MASK            (0xFFFF << REG_CLK_EN_MODE_AON_SHIFT)
#define REG_CLK_EN_MODE_AON(n)              BITFIELD_VAL(REG_CLK_EN_MODE_AON, n)

// REG_201C
#define REG_CLK_EN_AON_SHIFT                0
#define REG_CLK_EN_AON_MASK                 (0xFFFF << REG_CLK_EN_AON_SHIFT)
#define REG_CLK_EN_AON(n)                   BITFIELD_VAL(REG_CLK_EN_AON, n)

// REG_201D
#define REG_RSTN_PROG                       (1 << 0)
#define REG_RSTN_MODE_PROG                  (1 << 1)
#define REG_CLK_EN_PROG                     (1 << 2)
#define REG_CLK_EN_MODE_PROG                (1 << 3)
#define REG_MDLL_DLPF_INT_DEC_SHIFT         4
#define REG_MDLL_DLPF_INT_DEC_MASK          (0x3 << REG_MDLL_DLPF_INT_DEC_SHIFT)
#define REG_MDLL_DLPF_INT_DEC(n)            BITFIELD_VAL(REG_MDLL_DLPF_INT_DEC, n)
#define REG_XTAL_MDLL_EN_DR                 (1 << 6)
#define REG_XTAL_MDLL_EN                    (1 << 7)
#define REG_BT_BG_EN_IOUT3_T_SHIFT          8
#define REG_BT_BG_EN_IOUT3_T_MASK           (0x7F << REG_BT_BG_EN_IOUT3_T_SHIFT)
#define REG_BT_BG_EN_IOUT3_T(n)             BITFIELD_VAL(REG_BT_BG_EN_IOUT3_T, n)

// REG_201E
#define XTAL_DBL_CAL_DBG_DATA_SHIFT         0
#define XTAL_DBL_CAL_DBG_DATA_MASK          (0x7FF << XTAL_DBL_CAL_DBG_DATA_SHIFT)
#define XTAL_DBL_CAL_DBG_DATA(n)            BITFIELD_VAL(XTAL_DBL_CAL_DBG_DATA, n)

// REG_201F
#define REG_MDLL_DLPF_IDN_IN_SHIFT          0
#define REG_MDLL_DLPF_IDN_IN_MASK           (0x3FF << REG_MDLL_DLPF_IDN_IN_SHIFT)
#define REG_MDLL_DLPF_IDN_IN(n)             BITFIELD_VAL(REG_MDLL_DLPF_IDN_IN, n)
#define REG_BT_XTAL_CAL_CLK_EN              (1 << 10)

// REG_2020
#define REG_XTAL_MDLL_CAL_EN_I_DR           (1 << 0)
#define REG_XTAL_MDLL_CAL_EN_I              (1 << 1)
#define REG_XTAL_MDLL_CP_PRECHARGE_DR       (1 << 2)
#define REG_XTAL_MDLL_CP_PRECHARGE          (1 << 3)
#define REG_XTAL_MDLL_NO_CAL                (1 << 4)

// REG_2021
#define REG_XTAL_MDLL_TIMING_T1_SHIFT       0
#define REG_XTAL_MDLL_TIMING_T1_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T1_SHIFT)
#define REG_XTAL_MDLL_TIMING_T1(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T1, n)
#define REG_XTAL_MDLL_TIMING_T2_SHIFT       8
#define REG_XTAL_MDLL_TIMING_T2_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T2_SHIFT)
#define REG_XTAL_MDLL_TIMING_T2(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T2, n)

// REG_2022
#define REG_XTAL_MDLL_TIMING_T3_SHIFT       0
#define REG_XTAL_MDLL_TIMING_T3_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T3_SHIFT)
#define REG_XTAL_MDLL_TIMING_T3(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T3, n)
#define REG_XTAL_MDLL_TIMING_T4_SHIFT       8
#define REG_XTAL_MDLL_TIMING_T4_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T4_SHIFT)
#define REG_XTAL_MDLL_TIMING_T4(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T4, n)

// REG_2023
#define REG_XTAL_MDLL_TIMING_T5_SHIFT       0
#define REG_XTAL_MDLL_TIMING_T5_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T5_SHIFT)
#define REG_XTAL_MDLL_TIMING_T5(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T5, n)

// REG_2024
#define REG_XTAL_MDLL_LEAD_INV              (1 << 0)
#define REG_XTAL_MDLL_CAL_INIT_DELAY_SHIFT  1
#define REG_XTAL_MDLL_CAL_INIT_DELAY_MASK   (0x3 << REG_XTAL_MDLL_CAL_INIT_DELAY_SHIFT)
#define REG_XTAL_MDLL_CAL_INIT_DELAY(n)     BITFIELD_VAL(REG_XTAL_MDLL_CAL_INIT_DELAY, n)
#define REG_XTAL_MDLL_CAL_WAIT_TIME_SHIFT   3
#define REG_XTAL_MDLL_CAL_WAIT_TIME_MASK    (0x3F << REG_XTAL_MDLL_CAL_WAIT_TIME_SHIFT)
#define REG_XTAL_MDLL_CAL_WAIT_TIME(n)      BITFIELD_VAL(REG_XTAL_MDLL_CAL_WAIT_TIME, n)
#define REG_XTAL_MDLL_ALIGN_DLY_BIT_SHIFT   9
#define REG_XTAL_MDLL_ALIGN_DLY_BIT_MASK    (0x7 << REG_XTAL_MDLL_ALIGN_DLY_BIT_SHIFT)
#define REG_XTAL_MDLL_ALIGN_DLY_BIT(n)      BITFIELD_VAL(REG_XTAL_MDLL_ALIGN_DLY_BIT, n)
#define REG_XTAL_MDLL_ALIGN_DLY_BIT_DR      (1 << 12)

// REG_2026
#define REG_PU_OSC_SEL                      (1 << 0)
#define PU_OSC_DLY_DR                       (1 << 1)
#define PU_OSC_DLY_VALUE_SHIFT              2
#define PU_OSC_DLY_VALUE_MASK               (0x7F << PU_OSC_DLY_VALUE_SHIFT)
#define PU_OSC_DLY_VALUE(n)                 BITFIELD_VAL(PU_OSC_DLY_VALUE, n)
#define REG_BT_BG_EN_IOUT3_SHIFT            9
#define REG_BT_BG_EN_IOUT3_MASK             (0x7F << REG_BT_BG_EN_IOUT3_SHIFT)
#define REG_BT_BG_EN_IOUT3(n)               BITFIELD_VAL(REG_BT_BG_EN_IOUT3, n)

// REG_2027
#define REG_BT_BG_PU_DR                     (1 << 0)
#define REG_BT_BG_PU                        (1 << 1)
#define REG_BT_BG_BYPASS                    (1 << 2)
#define REG_BT_BG_PRECHARGE_VALUE_SHIFT     3
#define REG_BT_BG_PRECHARGE_VALUE_MASK      (0x7 << REG_BT_BG_PRECHARGE_VALUE_SHIFT)
#define REG_BT_BG_PRECHARGE_VALUE(n)        BITFIELD_VAL(REG_BT_BG_PRECHARGE_VALUE, n)
#define REG_BT_BG_PRECHR                    (1 << 6)
#define REG_BT_BG_PRECHR_DR                 (1 << 7)
#define REG_PU_RF_INF_SW_DR                 (1 << 8)
#define REG_PU_RF_INF_SW                    (1 << 9)
#define REG_ISO_EN_RF_INF_DR                (1 << 10)
#define REG_ISO_EN_RF_INF                   (1 << 11)
#define REG_ISO_EN_RF_TO_DIG_DR             (1 << 12)
#define REG_ISO_EN_RF_TO_DIG                (1 << 13)

// REG_2028
#define REG_BT_BG_SEL_IBIAS_GRP1_SHIFT      0
#define REG_BT_BG_SEL_IBIAS_GRP1_MASK       (0xF << REG_BT_BG_SEL_IBIAS_GRP1_SHIFT)
#define REG_BT_BG_SEL_IBIAS_GRP1(n)         BITFIELD_VAL(REG_BT_BG_SEL_IBIAS_GRP1, n)
#define REG_BT_BG_SEL_TEMP_SHIFT            7
#define REG_BT_BG_SEL_TEMP_MASK             (0x7 << REG_BT_BG_SEL_TEMP_SHIFT)
#define REG_BT_BG_SEL_TEMP(n)               BITFIELD_VAL(REG_BT_BG_SEL_TEMP, n)
#define REG_BT_BG_SEL_IBIAS_GRP2_SHIFT      10
#define REG_BT_BG_SEL_IBIAS_GRP2_MASK       (0xF << REG_BT_BG_SEL_IBIAS_GRP2_SHIFT)
#define REG_BT_BG_SEL_IBIAS_GRP2(n)         BITFIELD_VAL(REG_BT_BG_SEL_IBIAS_GRP2, n)

// REG_2029
#define REG_BT_BG_EN_IOUT2_SHIFT            0
#define REG_BT_BG_EN_IOUT2_MASK             (0x1F << REG_BT_BG_EN_IOUT2_SHIFT)
#define REG_BT_BG_EN_IOUT2(n)               BITFIELD_VAL(REG_BT_BG_EN_IOUT2, n)
#define REG_BT_BG_SEL_IBIAS_GRP3_SHIFT      6
#define REG_BT_BG_SEL_IBIAS_GRP3_MASK       (0xF << REG_BT_BG_SEL_IBIAS_GRP3_SHIFT)
#define REG_BT_BG_SEL_IBIAS_GRP3(n)         BITFIELD_VAL(REG_BT_BG_SEL_IBIAS_GRP3, n)

// REG_202A
#define REG_BT_BG_EN_IOUT1_15_0_SHIFT       0
#define REG_BT_BG_EN_IOUT1_15_0_MASK        (0xFFFF << REG_BT_BG_EN_IOUT1_15_0_SHIFT)
#define REG_BT_BG_EN_IOUT1_15_0(n)          BITFIELD_VAL(REG_BT_BG_EN_IOUT1_15_0, n)

// REG_202B
#define REG_BT_BG_EN_IOUT1_31_16_SHIFT      0
#define REG_BT_BG_EN_IOUT1_31_16_MASK       (0xFFFF << REG_BT_BG_EN_IOUT1_31_16_SHIFT)
#define REG_BT_BG_EN_IOUT1_31_16(n)         BITFIELD_VAL(REG_BT_BG_EN_IOUT1_31_16, n)

// REG_202C
// #define CHIP_ADDR_I2C_SHIFT                 0
// #define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
// #define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)
#define REG_XTAL_MAIN_CLOAD1_SHIFT          7
#define REG_XTAL_MAIN_CLOAD1_MASK           (0x7 << REG_XTAL_MAIN_CLOAD1_SHIFT)
#define REG_XTAL_MAIN_CLOAD1(n)             BITFIELD_VAL(REG_XTAL_MAIN_CLOAD1, n)
#define REG_XTAL_MAIN_RFB_PRECHG_DISABLE    (1 << 12)
#define REG_XTAL_MAIN_RFB_PRECHG_SET        (1 << 13)

// REG_202D
#define REG_MEM_EMA_SHIFT                   0
#define REG_MEM_EMA_MASK                    (0x7 << REG_MEM_EMA_SHIFT)
#define REG_MEM_EMA(n)                      BITFIELD_VAL(REG_MEM_EMA, n)
#define REG_MEM_EMAW_SHIFT                  3
#define REG_MEM_EMAW_MASK                   (0x3 << REG_MEM_EMAW_SHIFT)
#define REG_MEM_EMAW(n)                     BITFIELD_VAL(REG_MEM_EMAW, n)
#define REG_MEM_EMAS                        (1 << 5)
#define REG_MEM_WABL                        (1 << 6)
#define REG_MEM_WABLM_SHIFT                 7
#define REG_MEM_WABLM_MASK                  (0x3 << REG_MEM_WABLM_SHIFT)
#define REG_MEM_WABLM(n)                    BITFIELD_VAL(REG_MEM_WABLM, n)
#define REG_MEM_RAWL                        (1 << 9)
#define REG_MEM_RAWLM_SHIFT                 10
#define REG_MEM_RAWLM_MASK                  (0x3 << REG_MEM_RAWLM_SHIFT)
#define REG_MEM_RAWLM(n)                    BITFIELD_VAL(REG_MEM_RAWLM, n)
#define REG_MEM_RET1N                       (1 << 12)
#define REG_MEM_RET2N                       (1 << 13)
#define REG_MEM_SYNC_MODE                   (1 << 14)
#define REG_CEN_MSK                         (1 << 15)

// REG_2039
#define REG_BT_BG_EN_IOUT_GRP1_DR           (1 << 0)
#define REG_BT_BG_EN_IOUT_GRP2_DR           (1 << 1)
#define REG_BT_BG_EN_IOUT_GRP3_DR           (1 << 2)
#define REG_XTAL_MAIN_CLOAD2_SHIFT          3
#define REG_XTAL_MAIN_CLOAD2_MASK           (0x7 << REG_XTAL_MAIN_CLOAD2_SHIFT)
#define REG_XTAL_MAIN_CLOAD2(n)             BITFIELD_VAL(REG_XTAL_MAIN_CLOAD2, n)
#define REG_MDLL_DLF_GAIN1_SHIFT            6
#define REG_MDLL_DLF_GAIN1_MASK             (0xF << REG_MDLL_DLF_GAIN1_SHIFT)
#define REG_MDLL_DLF_GAIN1(n)               BITFIELD_VAL(REG_MDLL_DLF_GAIN1, n)
#define REG_MDLL_DLF_GAIN2_SHIFT            10
#define REG_MDLL_DLF_GAIN2_MASK             (0xF << REG_MDLL_DLF_GAIN2_SHIFT)
#define REG_MDLL_DLF_GAIN2(n)               BITFIELD_VAL(REG_MDLL_DLF_GAIN2, n)

// REG_203E
#define AON_DBG_REG0_SHIFT                  0
#define AON_DBG_REG0_MASK                   (0xFFFF << AON_DBG_REG0_SHIFT)
#define AON_DBG_REG0(n)                     BITFIELD_VAL(AON_DBG_REG0, n)

// REG_203F
#define REG_BT_BG_EN_IOUT2_T_SHIFT          0
#define REG_BT_BG_EN_IOUT2_T_MASK           (0x1F << REG_BT_BG_EN_IOUT2_T_SHIFT)
#define REG_BT_BG_EN_IOUT2_T(n)             BITFIELD_VAL(REG_BT_BG_EN_IOUT2_T, n)
#define REG_MDLL_DLPF_THR_SHIFT             6
#define REG_MDLL_DLPF_THR_MASK              (0x7 << REG_MDLL_DLPF_THR_SHIFT)
#define REG_MDLL_DLPF_THR(n)                BITFIELD_VAL(REG_MDLL_DLPF_THR, n)

// REG_2040
#define REG_BT_BG_EN_IOUT1_T_15_0_SHIFT     0
#define REG_BT_BG_EN_IOUT1_T_15_0_MASK      (0xFFFF << REG_BT_BG_EN_IOUT1_T_15_0_SHIFT)
#define REG_BT_BG_EN_IOUT1_T_15_0(n)        BITFIELD_VAL(REG_BT_BG_EN_IOUT1_T_15_0, n)

// REG_2041
#define REG_BT_BG_EN_IOUT1_T_31_16_SHIFT    0
#define REG_BT_BG_EN_IOUT1_T_31_16_MASK     (0xFFFF << REG_BT_BG_EN_IOUT1_T_31_16_SHIFT)
#define REG_BT_BG_EN_IOUT1_T_31_16(n)       BITFIELD_VAL(REG_BT_BG_EN_IOUT1_T_31_16, n)

// REG_2042
#define REG_XTAL_MDLL_CP_PU_DR              (1 << 0)
#define REG_XTAL_MDLL_CP_PU                 (1 << 1)
#define REG_XTAL_MDLL_DLL_PU_DR             (1 << 2)
#define REG_XTAL_MDLL_DLL_PU                (1 << 3)
#define REG_XTAL_MDLL_BUFFER_RSTB_DR        (1 << 4)
#define REG_XTAL_MDLL_BUFFER_RSTB           (1 << 5)
#define REG_XTAL_MDLL_CLKX8_X6_SEL          (1 << 6)
#define REG_XTAL_MDLL_CLKX8_X6_SEL_DR       (1 << 7)
#define REG_XTAL_MDLL_TIMING_T6_SHIFT       8
#define REG_XTAL_MDLL_TIMING_T6_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T6_SHIFT)
#define REG_XTAL_MDLL_TIMING_T6(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T6, n)

// REG_2043
#define REG_XTAL_MDLL_DAC_RSTB_DR           (1 << 1)
#define REG_XTAL_MDLL_REF_X2_EN             (1 << 2)
#define REG_XTAL_MDLL_DAC_RSTB              (1 << 3)
#define REG_XTAL_MDLL_CLK48M_DIG_EN_DR      (1 << 4)
#define REG_XTAL_MDLL_CLK96M_DIG_EN_DR      (1 << 5)
#define REG_XTAL_MDLL_CLK144M_DIG_EN_DR     (1 << 6)
#define REG_XTAL_READY_MUX_DR               (1 << 7)
#define REG_XTAL_READY_MUX                  (1 << 8)
#define REG_XTAL_MDLL_CLK48M_DIG_EN         (1 << 12)
#define REG_XTAL_MDLL_CLK96M_DIG_EN         (1 << 13)
#define REG_XTAL_MDLL_CLK144M_DIG_EN        (1 << 14)

// REG_2044
#define REG_XTAL_MDLL_DLL_MULT_SHIFT        3
#define REG_XTAL_MDLL_DLL_MULT_MASK         (0xF << REG_XTAL_MDLL_DLL_MULT_SHIFT)
#define REG_XTAL_MDLL_DLL_MULT(n)           BITFIELD_VAL(REG_XTAL_MDLL_DLL_MULT, n)
#define REG_XTAL_MDLL_TIMING_DLL_CAL_EN_SHIFT 7
#define REG_XTAL_MDLL_TIMING_DLL_CAL_EN_MASK (0xFF << REG_XTAL_MDLL_TIMING_DLL_CAL_EN_SHIFT)
#define REG_XTAL_MDLL_TIMING_DLL_CAL_EN(n)  BITFIELD_VAL(REG_XTAL_MDLL_TIMING_DLL_CAL_EN, n)

// REG_2045
#define REG_XTAL_MDLL_TIMING_T7_SHIFT       0
#define REG_XTAL_MDLL_TIMING_T7_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T7_SHIFT)
#define REG_XTAL_MDLL_TIMING_T7(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T7, n)
#define REG_XTAL_MDLL_TIMING_T8_SHIFT       8
#define REG_XTAL_MDLL_TIMING_T8_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T8_SHIFT)
#define REG_XTAL_MDLL_TIMING_T8(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T8, n)

// REG_2050
#define REG_PUOSC_GUD_THRESH_SHIFT          0
#define REG_PUOSC_GUD_THRESH_MASK           (0xF << REG_PUOSC_GUD_THRESH_SHIFT)
#define REG_PUOSC_GUD_THRESH(n)             BITFIELD_VAL(REG_PUOSC_GUD_THRESH, n)
#define REG_XTAL_LDO_BYPASS                 (1 << 4)
#define REG_SEL_24M_CLK_PUOSC_DR            (1 << 6)
#define REG_SEL_24M_CLK_PUOSC               (1 << 7)

// REG_2051
#define REG_MDLL_DLPF_INIT_SHIFT            0
#define REG_MDLL_DLPF_INIT_MASK             (0xFF << REG_MDLL_DLPF_INIT_SHIFT)
#define REG_MDLL_DLPF_INIT(n)               BITFIELD_VAL(REG_MDLL_DLPF_INIT, n)
#define REG_MDLL_DLPF_LEAD_INV              (1 << 8)
#define REG_MDLL_DLPF_DITHER_BYPASS         (1 << 9)
#define REG_DIG_XTAL_MDLL_RDAC_IN_LV_DR     (1 << 10)
#define REG_FASTPD_PROTECT_MODE             (1 << 11)
#define REG_XTAL_MANAAC_EN                  (1 << 12)
#define REG_XTAL_MANKICK_EN                 (1 << 13)
#define REG_XTAL_MANKICK                    (1 << 14)
#define REG_CHIP_CLK_ON                     (1 << 15)

// REG_2052
#define REG_XTAL_SWRC_ACBUF_MAIN_SHIFT      0
#define REG_XTAL_SWRC_ACBUF_MAIN_MASK       (0x1F << REG_XTAL_SWRC_ACBUF_MAIN_SHIFT)
#define REG_XTAL_SWRC_ACBUF_MAIN(n)         BITFIELD_VAL(REG_XTAL_SWRC_ACBUF_MAIN, n)
#define REG_XTAL_SWRC_ACBUF_SUB_SHIFT       5
#define REG_XTAL_SWRC_ACBUF_SUB_MASK        (0x1F << REG_XTAL_SWRC_ACBUF_SUB_SHIFT)
#define REG_XTAL_SWRC_ACBUF_SUB(n)          BITFIELD_VAL(REG_XTAL_SWRC_ACBUF_SUB, n)
#define REG_XTAL_ACBUF_MAIN_SEL_SHIFT       10
#define REG_XTAL_ACBUF_MAIN_SEL_MASK        (0x3 << REG_XTAL_ACBUF_MAIN_SEL_SHIFT)
#define REG_XTAL_ACBUF_MAIN_SEL(n)          BITFIELD_VAL(REG_XTAL_ACBUF_MAIN_SEL, n)
#define REG_XTAL_CLKOUT_HP_DRV_SHIFT        12
#define REG_XTAL_CLKOUT_HP_DRV_MASK         (0x3 << REG_XTAL_CLKOUT_HP_DRV_SHIFT)
#define REG_XTAL_CLKOUT_HP_DRV(n)           BITFIELD_VAL(REG_XTAL_CLKOUT_HP_DRV, n)
#define REG_XTAL_CLKOUT_DRV_SHIFT           14
#define REG_XTAL_CLKOUT_DRV_MASK            (0x3 << REG_XTAL_CLKOUT_DRV_SHIFT)
#define REG_XTAL_CLKOUT_DRV(n)              BITFIELD_VAL(REG_XTAL_CLKOUT_DRV, n)

// REG_2053
#define REG_XTAL_MDLL_TIMING_T9_SHIFT       8
#define REG_XTAL_MDLL_TIMING_T9_MASK        (0xFF << REG_XTAL_MDLL_TIMING_T9_SHIFT)
#define REG_XTAL_MDLL_TIMING_T9(n)          BITFIELD_VAL(REG_XTAL_MDLL_TIMING_T9, n)

// REG_2054
#define REG_BT_BG_EN_IOUT4_SHIFT            0
#define REG_BT_BG_EN_IOUT4_MASK             (0x3F << REG_BT_BG_EN_IOUT4_SHIFT)
#define REG_BT_BG_EN_IOUT4(n)               BITFIELD_VAL(REG_BT_BG_EN_IOUT4, n)
#define REG_BT_BG_EN_IOUT4_T_SHIFT          6
#define REG_BT_BG_EN_IOUT4_T_MASK           (0x3F << REG_BT_BG_EN_IOUT4_T_SHIFT)
#define REG_BT_BG_EN_IOUT4_T(n)             BITFIELD_VAL(REG_BT_BG_EN_IOUT4_T, n)
#define REG_BT_BG_EN_IOUT_GRP4_DR           (1 << 12)
#define REG_CLK_SYS_POL                     (1 << 13)
#define REG_CLK_LPO_POL                     (1 << 14)
#define REG_CLK_SYS_EN                      (1 << 15)

// REG_2056
#define AON_DBG_REG1_SHIFT                  0
#define AON_DBG_REG1_MASK                   (0xFFFF << AON_DBG_REG1_SHIFT)
#define AON_DBG_REG1(n)                     BITFIELD_VAL(AON_DBG_REG1, n)

// REG_2057
#define AON_DBG_REG2_SHIFT                  0
#define AON_DBG_REG2_MASK                   (0xFFFF << AON_DBG_REG2_SHIFT)
#define AON_DBG_REG2(n)                     BITFIELD_VAL(AON_DBG_REG2, n)

// REG_2058
#define AON_DBG_REG3_SHIFT                  0
#define AON_DBG_REG3_MASK                   (0xFFFF << AON_DBG_REG3_SHIFT)
#define AON_DBG_REG3(n)                     BITFIELD_VAL(AON_DBG_REG3, n)

// REG_2059
#define AON_DBG_REG4_SHIFT                  0
#define AON_DBG_REG4_MASK                   (0xFFFF << AON_DBG_REG4_SHIFT)
#define AON_DBG_REG4(n)                     BITFIELD_VAL(AON_DBG_REG4, n)

// REG_205A
#define AON_DBG_REG5_SHIFT                  0
#define AON_DBG_REG5_MASK                   (0xFFFF << AON_DBG_REG5_SHIFT)
#define AON_DBG_REG5(n)                     BITFIELD_VAL(AON_DBG_REG5, n)

// REG_205B
#define AON_DBG_REG6_SHIFT                  0
#define AON_DBG_REG6_MASK                   (0xFFFF << AON_DBG_REG6_SHIFT)
#define AON_DBG_REG6(n)                     BITFIELD_VAL(AON_DBG_REG6, n)

// REG_205C
#define AON_DBG_REG7_SHIFT                  0
#define AON_DBG_REG7_MASK                   (0xFFFF << AON_DBG_REG7_SHIFT)
#define AON_DBG_REG7(n)                     BITFIELD_VAL(AON_DBG_REG7, n)

// REG_205D
#define AON_DBG_REG8_SHIFT                  0
#define AON_DBG_REG8_MASK                   (0xFFFF << AON_DBG_REG8_SHIFT)
#define AON_DBG_REG8(n)                     BITFIELD_VAL(AON_DBG_REG8, n)

// REG_205E
#define AON_DBG_REG9_SHIFT                  0
#define AON_DBG_REG9_MASK                   (0xFFFF << AON_DBG_REG9_SHIFT)
#define AON_DBG_REG9(n)                     BITFIELD_VAL(AON_DBG_REG9, n)

// REG_205F
#define AON_DBG_REGA_SHIFT                  0
#define AON_DBG_REGA_MASK                   (0xFFFF << AON_DBG_REGA_SHIFT)
#define AON_DBG_REGA(n)                     BITFIELD_VAL(AON_DBG_REGA, n)

// REG_2060
#define REG_BBPLL_FREQ_EN_COMB              (1 << 0)

// REG_2061
#define REG_BBPLL_240M_CNTNUM_15_0_SHIFT    0
#define REG_BBPLL_240M_CNTNUM_15_0_MASK     (0xFFFF << REG_BBPLL_240M_CNTNUM_15_0_SHIFT)
#define REG_BBPLL_240M_CNTNUM_15_0(n)       BITFIELD_VAL(REG_BBPLL_240M_CNTNUM_15_0, n)

// REG_2062
#define REG_BBPLL_240M_CNTNUM_16_16         (1 << 0)

// REG_2063
#define REG_BBPLL_240M_CNTNUM_DR            (1 << 0)
#define REG_BBPLL_240M_MARK_SHIFT           1
#define REG_BBPLL_240M_MARK_MASK            (0x7 << REG_BBPLL_240M_MARK_SHIFT)
#define REG_BBPLL_240M_MARK(n)              BITFIELD_VAL(REG_BBPLL_240M_MARK, n)
#define REG_BBPLL_24M_CNTNUM_SHIFT          4
#define REG_BBPLL_24M_CNTNUM_MASK           (0xFF << REG_BBPLL_24M_CNTNUM_SHIFT)
#define REG_BBPLL_24M_CNTNUM(n)             BITFIELD_VAL(REG_BBPLL_24M_CNTNUM, n)
#define REG_BBPLL_CAL_EN                    (1 << 12)
#define REG_BBPLL_CAL_FIRST                 (1 << 13)
#define REG_BBPLL_CAL_FIRST_DR              (1 << 14)
#define REG_BBPLL_CAL_RESETN                (1 << 15)

// REG_2064
#define REG_BBPLL_CAL_RESETN_DR             (1 << 0)
#define REG_BBPLL_CLK_FBC_EDGE              (1 << 1)
#define REG_BBPLL_CLK_SEL_DIG               (1 << 2)
#define REG_BBPLL_CLK_SEL_DSI               (1 << 3)
#define REG_BBPLL_CLKGEN_RST                (1 << 4)
#define REG_BBPLL_CLKGEN_RST_DR             (1 << 5)
#define REG_BBPLL_CP_IEN_SHIFT              6
#define REG_BBPLL_CP_IEN_MASK               (0xF << REG_BBPLL_CP_IEN_SHIFT)
#define REG_BBPLL_CP_IEN(n)                 BITFIELD_VAL(REG_BBPLL_CP_IEN, n)
#define REG_BBPLL_CP_SWRC_SHIFT             10
#define REG_BBPLL_CP_SWRC_MASK              (0x3 << REG_BBPLL_CP_SWRC_SHIFT)
#define REG_BBPLL_CP_SWRC(n)                BITFIELD_VAL(REG_BBPLL_CP_SWRC, n)
#define REG_BBPLL_DIG_SWRC_SHIFT            12
#define REG_BBPLL_DIG_SWRC_MASK             (0x7 << REG_BBPLL_DIG_SWRC_SHIFT)
#define REG_BBPLL_DIG_SWRC(n)               BITFIELD_VAL(REG_BBPLL_DIG_SWRC, n)
#define REG_BBPLL_DITHER_BYPASS             (1 << 15)

// REG_2065
#define REG_BBPLL_DIV_DELAY_SHIFT           0
#define REG_BBPLL_DIV_DELAY_MASK            (0xF << REG_BBPLL_DIV_DELAY_SHIFT)
#define REG_BBPLL_DIV_DELAY(n)              BITFIELD_VAL(REG_BBPLL_DIV_DELAY, n)
#define REG_BBPLL_DIV_DR                    (1 << 4)
#define REG_BBPLL_DIV_FRAC_SHIFT            5
#define REG_BBPLL_DIV_FRAC_MASK             (0x3 << REG_BBPLL_DIV_FRAC_SHIFT)
#define REG_BBPLL_DIV_FRAC(n)               BITFIELD_VAL(REG_BBPLL_DIV_FRAC, n)
#define REG_BBPLL_DIV_INT_SHIFT             7
#define REG_BBPLL_DIV_INT_MASK              (0x7F << REG_BBPLL_DIV_INT_SHIFT)
#define REG_BBPLL_DIV_INT(n)                BITFIELD_VAL(REG_BBPLL_DIV_INT, n)

// REG_2066
#define REG_BBPLL_DIV_SEL_SYNCLK_SHIFT      0
#define REG_BBPLL_DIV_SEL_SYNCLK_MASK       (0x7 << REG_BBPLL_DIV_SEL_SYNCLK_SHIFT)
#define REG_BBPLL_DIV_SEL_SYNCLK(n)         BITFIELD_VAL(REG_BBPLL_DIV_SEL_SYNCLK, n)
#define REG_BBPLL_DIVN_AD_SHIFT             3
#define REG_BBPLL_DIVN_AD_MASK              (0x1F << REG_BBPLL_DIVN_AD_SHIFT)
#define REG_BBPLL_DIVN_AD(n)                BITFIELD_VAL(REG_BBPLL_DIVN_AD, n)
#define REG_BBPLL_DIVN_RSTB                 (1 << 8)
#define REG_BBPLL_DIVN_RSTB_DR              (1 << 9)
#define REG_BBPLL_EN_CLK_AD                 (1 << 10)
#define REG_BBPLL_EN_CLK_CAL                (1 << 11)
#define REG_BBPLL_EN_CLK_CAL_DR             (1 << 12)
#define REG_BBPLL_EN_CLK_DIG                (1 << 13)
#define REG_BBPLL_EN_CLK_DSI                (1 << 14)
#define REG_BBPLL_EN_CLK_SDMAD              (1 << 15)

// REG_2067
#define REG_BBPLL_FACTOR_SEL_SHIFT          0
#define REG_BBPLL_FACTOR_SEL_MASK           (0x3 << REG_BBPLL_FACTOR_SEL_SHIFT)
#define REG_BBPLL_FACTOR_SEL(n)             BITFIELD_VAL(REG_BBPLL_FACTOR_SEL, n)
#define REG_BBPLL_FORCE_LK                  (1 << 2)
#define REG_BBPLL_FREF_SEL                  (1 << 3)

// REG_2068
#define REG_BBPLL_FREQ_OFFSET_SHIFT         0
#define REG_BBPLL_FREQ_OFFSET_MASK          (0xFFFF << REG_BBPLL_FREQ_OFFSET_SHIFT)
#define REG_BBPLL_FREQ_OFFSET(n)            BITFIELD_VAL(REG_BBPLL_FREQ_OFFSET, n)

// REG_2069
#define REG_BBPLL_INT_DEC_SEL_SHIFT         0
#define REG_BBPLL_INT_DEC_SEL_MASK          (0x7 << REG_BBPLL_INT_DEC_SEL_SHIFT)
#define REG_BBPLL_INT_DEC_SEL(n)            BITFIELD_VAL(REG_BBPLL_INT_DEC_SEL, n)
#define REG_BBPLL_LDO_CP_SHIFT              3
#define REG_BBPLL_LDO_CP_MASK               (0x7 << REG_BBPLL_LDO_CP_SHIFT)
#define REG_BBPLL_LDO_CP(n)                 BITFIELD_VAL(REG_BBPLL_LDO_CP, n)
#define REG_BBPLL_LDO_DIG_SHIFT             6
#define REG_BBPLL_LDO_DIG_MASK              (0x7 << REG_BBPLL_LDO_DIG_SHIFT)
#define REG_BBPLL_LDO_DIG(n)                BITFIELD_VAL(REG_BBPLL_LDO_DIG, n)
#define REG_BBPLL_LDO_PRE_CHARGE            (1 << 9)
#define REG_BBPLL_LDO_PRE_CHARGE_DR         (1 << 10)
#define REG_BBPLL_LDO_PU                    (1 << 11)
#define REG_BBPLL_LDO_PU_DR                 (1 << 12)
#define REG_BBPLL_LDO_VCO_SHIFT             13
#define REG_BBPLL_LDO_VCO_MASK              (0x7 << REG_BBPLL_LDO_VCO_SHIFT)
#define REG_BBPLL_LDO_VCO(n)                BITFIELD_VAL(REG_BBPLL_LDO_VCO, n)

// REG_206A
#define REG_BBPLL_LK_ERR23                  (1 << 0)
#define REG_BBPLL_LK_LONG                   (1 << 1)
#define REG_BBPLL_LK_RSTB                   (1 << 2)
#define REG_BBPLL_LK_WIN_SHIFT              3
#define REG_BBPLL_LK_WIN_MASK               (0x7 << REG_BBPLL_LK_WIN_SHIFT)
#define REG_BBPLL_LK_WIN(n)                 BITFIELD_VAL(REG_BBPLL_LK_WIN, n)
#define REG_BBPLL_LPF_BW_SEL                (1 << 6)
#define REG_BBPLL_ON                        (1 << 7)
#define REG_BBPLL_ON_DR                     (1 << 8)
#define REG_BBPLL_PDIV_SHIFT                9
#define REG_BBPLL_PDIV_MASK                 (0x1F << REG_BBPLL_PDIV_SHIFT)
#define REG_BBPLL_PDIV(n)                   BITFIELD_VAL(REG_BBPLL_PDIV, n)

// REG_206B
#define REG_BBPLL_PFD_DNDLY_SHIFT           0
#define REG_BBPLL_PFD_DNDLY_MASK            (0x7 << REG_BBPLL_PFD_DNDLY_SHIFT)
#define REG_BBPLL_PFD_DNDLY(n)              BITFIELD_VAL(REG_BBPLL_PFD_DNDLY, n)
#define REG_BBPLL_PFD_RST                   (1 << 3)
#define REG_BBPLL_PFD_RST_DR                (1 << 4)
#define REG_BBPLL_PFD_UPDLY_SHIFT           5
#define REG_BBPLL_PFD_UPDLY_MASK            (0x7 << REG_BBPLL_PFD_UPDLY_SHIFT)
#define REG_BBPLL_PFD_UPDLY(n)              BITFIELD_VAL(REG_BBPLL_PFD_UPDLY, n)
#define REG_BBPLL_PRESCALER_DEL_SEL_SHIFT   8
#define REG_BBPLL_PRESCALER_DEL_SEL_MASK    (0xF << REG_BBPLL_PRESCALER_DEL_SEL_SHIFT)
#define REG_BBPLL_PRESCALER_DEL_SEL(n)      BITFIELD_VAL(REG_BBPLL_PRESCALER_DEL_SEL, n)
#define REG_BBPLL_PU_CP                     (1 << 12)
#define REG_BBPLL_PU_CP_DR                  (1 << 13)
#define REG_BBPLL_PU_DIG                    (1 << 14)
#define REG_BBPLL_PU_DIG_DR                 (1 << 15)

// REG_206C
#define REG_BBPLL_PU_VCO                    (1 << 0)
#define REG_BBPLL_PU_VCO_DR                 (1 << 1)
#define REG_BBPLL_RSTN                      (1 << 2)
#define REG_BBPLL_RSTN_DR                   (1 << 3)
#define REG_BBPLL_SDM_CLK_SEL               (1 << 4)

// REG_206D
#define REG_BBPLL_SDM_FREQWORD_15_0_SHIFT   0
#define REG_BBPLL_SDM_FREQWORD_15_0_MASK    (0xFFFF << REG_BBPLL_SDM_FREQWORD_15_0_SHIFT)
#define REG_BBPLL_SDM_FREQWORD_15_0(n)      BITFIELD_VAL(REG_BBPLL_SDM_FREQWORD_15_0, n)

// REG_206E
#define REG_BBPLL_SDM_FREQWORD_31_16_SHIFT  0
#define REG_BBPLL_SDM_FREQWORD_31_16_MASK   (0xFFFF << REG_BBPLL_SDM_FREQWORD_31_16_SHIFT)
#define REG_BBPLL_SDM_FREQWORD_31_16(n)     BITFIELD_VAL(REG_BBPLL_SDM_FREQWORD_31_16, n)

// REG_206F
#define REG_BBPLL_SDM_FREQWORD_34_32_SHIFT  0
#define REG_BBPLL_SDM_FREQWORD_34_32_MASK   (0x7 << REG_BBPLL_SDM_FREQWORD_34_32_SHIFT)
#define REG_BBPLL_SDM_FREQWORD_34_32(n)     BITFIELD_VAL(REG_BBPLL_SDM_FREQWORD_34_32, n)

// REG_2070
#define REG_BBPLL_SSC_ENABLE                (1 << 0)
#define REG_BBPLL_TIMING_LDO_PRECHAR_SHIFT  1
#define REG_BBPLL_TIMING_LDO_PRECHAR_MASK   (0xFF << REG_BBPLL_TIMING_LDO_PRECHAR_SHIFT)
#define REG_BBPLL_TIMING_LDO_PRECHAR(n)     BITFIELD_VAL(REG_BBPLL_TIMING_LDO_PRECHAR, n)

// REG_2071
#define REG_BBPLL_TIMING_RSTB_SHIFT         0
#define REG_BBPLL_TIMING_RSTB_MASK          (0xFF << REG_BBPLL_TIMING_RSTB_SHIFT)
#define REG_BBPLL_TIMING_RSTB(n)            BITFIELD_VAL(REG_BBPLL_TIMING_RSTB, n)
#define REG_BBPLL_TIMING_T0_SHIFT           8
#define REG_BBPLL_TIMING_T0_MASK            (0xFF << REG_BBPLL_TIMING_T0_SHIFT)
#define REG_BBPLL_TIMING_T0(n)              BITFIELD_VAL(REG_BBPLL_TIMING_T0, n)

// REG_2072
#define REG_BBPLL_TIMING_T1_SHIFT           0
#define REG_BBPLL_TIMING_T1_MASK            (0xFF << REG_BBPLL_TIMING_T1_SHIFT)
#define REG_BBPLL_TIMING_T1(n)              BITFIELD_VAL(REG_BBPLL_TIMING_T1, n)
#define REG_BBPLL_TRI_FREQ_OFST_SEL_SHIFT   8
#define REG_BBPLL_TRI_FREQ_OFST_SEL_MASK    (0x7 << REG_BBPLL_TRI_FREQ_OFST_SEL_SHIFT)
#define REG_BBPLL_TRI_FREQ_OFST_SEL(n)      BITFIELD_VAL(REG_BBPLL_TRI_FREQ_OFST_SEL, n)
#define REG_BBPLL_TRI_FREQ_SEL_SHIFT        11
#define REG_BBPLL_TRI_FREQ_SEL_MASK         (0x3 << REG_BBPLL_TRI_FREQ_SEL_SHIFT)
#define REG_BBPLL_TRI_FREQ_SEL(n)           BITFIELD_VAL(REG_BBPLL_TRI_FREQ_SEL, n)
#define REG_BBPLL_TRI_STEP_SEL_SHIFT        13
#define REG_BBPLL_TRI_STEP_SEL_MASK         (0x3 << REG_BBPLL_TRI_STEP_SEL_SHIFT)
#define REG_BBPLL_TRI_STEP_SEL(n)           BITFIELD_VAL(REG_BBPLL_TRI_STEP_SEL, n)

// REG_2073
#define REG_BBPLL_VCO_CAPBANK_SHIFT         0
#define REG_BBPLL_VCO_CAPBANK_MASK          (0x7 << REG_BBPLL_VCO_CAPBANK_SHIFT)
#define REG_BBPLL_VCO_CAPBANK(n)            BITFIELD_VAL(REG_BBPLL_VCO_CAPBANK, n)
#define REG_BBPLL_VCO_CAPBANK_DR            (1 << 3)
#define REG_BBPLL_VCO_MARK_SHIFT            4
#define REG_BBPLL_VCO_MARK_MASK             (0x7 << REG_BBPLL_VCO_MARK_SHIFT)
#define REG_BBPLL_VCO_MARK(n)               BITFIELD_VAL(REG_BBPLL_VCO_MARK, n)
#define REG_BBPLL_VCO_SWRC_SHIFT            7
#define REG_BBPLL_VCO_SWRC_MASK             (0x3 << REG_BBPLL_VCO_SWRC_SHIFT)
#define REG_BBPLL_VCO_SWRC(n)               BITFIELD_VAL(REG_BBPLL_VCO_SWRC, n)
#define REG_BBPLL_VCTRL_PRECHARGE           (1 << 9)
#define REG_BBPLL_VCTRL_PRECHARGE_DR        (1 << 10)
#define REG_BBPLL_WAIT_TIME_SHIFT           11
#define REG_BBPLL_WAIT_TIME_MASK            (0x7 << REG_BBPLL_WAIT_TIME_SHIFT)
#define REG_BBPLL_WAIT_TIME(n)              BITFIELD_VAL(REG_BBPLL_WAIT_TIME, n)
#define REG_CLK_BBPLL_DIV_EN                (1 << 14)
#define REG_CLK_BBPLL_DIV_POL               (1 << 15)

// REG_2074
#define REG_CLK_BBPLL_SDM_EN                (1 << 0)
#define REG_CLK_BBPLL_SDM_POL               (1 << 1)
#define REG_CLK_BBPLL_SYS_EN                (1 << 2)

// REG_2075
#define REG_DBG_BBPLL_0_SHIFT               0
#define REG_DBG_BBPLL_0_MASK                (0xFFFF << REG_DBG_BBPLL_0_SHIFT)
#define REG_DBG_BBPLL_0(n)                  BITFIELD_VAL(REG_DBG_BBPLL_0, n)

// REG_2076
#define REG_DBG_BBPLL_240M_CNTNUM_MK_15_0_SHIFT 0
#define REG_DBG_BBPLL_240M_CNTNUM_MK_15_0_MASK (0xFFFF << REG_DBG_BBPLL_240M_CNTNUM_MK_15_0_SHIFT)
#define REG_DBG_BBPLL_240M_CNTNUM_MK_15_0(n) BITFIELD_VAL(REG_DBG_BBPLL_240M_CNTNUM_MK_15_0, n)

// REG_2077
#define REG_DBG_BBPLL_240M_CNTNUM_MK_16_16  (1 << 0)

// REG_2078
#define REG_DBG_BBPLL_CAL_BIT_DONE_SHIFT    0
#define REG_DBG_BBPLL_CAL_BIT_DONE_MASK     (0xF << REG_DBG_BBPLL_CAL_BIT_DONE_SHIFT)
#define REG_DBG_BBPLL_CAL_BIT_DONE(n)       BITFIELD_VAL(REG_DBG_BBPLL_CAL_BIT_DONE, n)
#define REG_DBG_BBPLL_CAL_READY             (1 << 4)

// REG_2079
#define REG_DBG_BBPLL_RESULT_240M_CNTNUM_15_0_SHIFT 0
#define REG_DBG_BBPLL_RESULT_240M_CNTNUM_15_0_MASK (0xFFFF << REG_DBG_BBPLL_RESULT_240M_CNTNUM_15_0_SHIFT)
#define REG_DBG_BBPLL_RESULT_240M_CNTNUM_15_0(n) BITFIELD_VAL(REG_DBG_BBPLL_RESULT_240M_CNTNUM_15_0, n)

// REG_207A
#define REG_DBG_BBPLL_RESULT_240M_CNTNUM_16_16 (1 << 0)

// REG_207B
#define REG_DBG_BBPLL_SDM_DBG_VALUE_SHIFT   0
#define REG_DBG_BBPLL_SDM_DBG_VALUE_MASK    (0x1FF << REG_DBG_BBPLL_SDM_DBG_VALUE_SHIFT)
#define REG_DBG_BBPLL_SDM_DBG_VALUE(n)      BITFIELD_VAL(REG_DBG_BBPLL_SDM_DBG_VALUE, n)
#define REG_DBG_BBPLL_VCO_BITS_SHIFT        9
#define REG_DBG_BBPLL_VCO_BITS_MASK         (0x7 << REG_DBG_BBPLL_VCO_BITS_SHIFT)
#define REG_DBG_BBPLL_VCO_BITS(n)           BITFIELD_VAL(REG_DBG_BBPLL_VCO_BITS, n)

// REG_207C
#define REG_BT_8PSK_FLAG_EN                 (1 << 0)
#define REG_BT_BLE_PLL_LOCK                 (1 << 1)
#define REG_BT_BLE_PLL_LOCK_DR              (1 << 2)
#define REG_BT_BLE_PLL_LOCK_MODE            (1 << 3)
#define REG_BT_BLE_PLL_LOCK_MODE_DR         (1 << 4)
#define REG_BT_BLE_PLL_LOCK_STARTED         (1 << 5)
#define REG_BT_BLE_PLL_LOCK_STARTED_DR      (1 << 6)
#define REG_BT_BT_8PSK_FLAG                 (1 << 7)
#define REG_BT_BT_8PSK_FLAG_DR              (1 << 8)
#define REG_BT_CHSD_FLAG                    (1 << 9)
#define REG_BT_CHSD_FLAG_DR                 (1 << 10)
#define REG_BT_CHSD_IF_MODE_SHIFT           11
#define REG_BT_CHSD_IF_MODE_MASK            (0x3 << REG_BT_CHSD_IF_MODE_SHIFT)
#define REG_BT_CHSD_IF_MODE(n)              BITFIELD_VAL(REG_BT_CHSD_IF_MODE, n)
#define REG_BT_CHSD_IF_MODE_DR              (1 << 13)
#define REG_BT_CHSD_PLL_LOCK_STARTED        (1 << 14)
#define REG_BT_CHSD_PLL_LOCK_STARTED_DR     (1 << 15)

// REG_207D
#define REG_BT_CHSD_TRX_ON                  (1 << 0)
#define REG_BT_CHSD_TRX_ON_DR               (1 << 1)
#define REG_BT_FREQ_NUM_SHIFT               2
#define REG_BT_FREQ_NUM_MASK                (0x7FF << REG_BT_FREQ_NUM_SHIFT)
#define REG_BT_FREQ_NUM(n)                  BITFIELD_VAL(REG_BT_FREQ_NUM, n)
#define REG_BT_FREQ_NUM_DR                  (1 << 13)
#define REG_BT_HBHDT_MODE                   (1 << 14)
#define REG_BT_HBHDT_MODE_DR                (1 << 15)

// REG_207E
#define REG_BT_HBHDT_PLL_LOCK               (1 << 0)
#define REG_BT_HBHDT_PLL_LOCK_DR            (1 << 1)
#define REG_BT_HBHDT_PLL_LOCK_MODE          (1 << 2)
#define REG_BT_HBHDT_PLL_LOCK_MODE_DR       (1 << 3)
#define REG_BT_HBHDT_PLL_LOCK_STARTED       (1 << 4)
#define REG_BT_HBHDT_PLL_LOCK_STARTED_DR    (1 << 5)
#define REG_BT_IOT_MODE_SHIFT               6
#define REG_BT_IOT_MODE_MASK                (0x7 << REG_BT_IOT_MODE_SHIFT)
#define REG_BT_IOT_MODE(n)                  BITFIELD_VAL(REG_BT_IOT_MODE, n)
#define REG_BT_IOT_MODE_DR                  (1 << 9)
#define REG_BT_MHDT_BW_X2                   (1 << 10)
#define REG_BT_MHDT_BW_X2_DR                (1 << 11)
#define REG_BT_MHDT_BW_X4                   (1 << 12)
#define REG_BT_MHDT_BW_X4_DR                (1 << 13)

// REG_207F
#define REG_BT_NEW_SWAGC_RXIDX_SHIFT        0
#define REG_BT_NEW_SWAGC_RXIDX_MASK         (0x7 << REG_BT_NEW_SWAGC_RXIDX_SHIFT)
#define REG_BT_NEW_SWAGC_RXIDX(n)           BITFIELD_VAL(REG_BT_NEW_SWAGC_RXIDX, n)
#define REG_BT_NEW_SWAGC_RXIDX_DR           (1 << 3)
#define REG_BT_NEW_SWAGC_RXIDX_VLD          (1 << 4)
#define REG_BT_NEW_SWAGC_RXIDX_VLD_DR       (1 << 5)
#define REG_BT_PU_RF_INTERFACE              (1 << 6)
#define REG_BT_PU_RF_INTERFACE_DR           (1 << 7)
#define REG_BT_RF_ANA_RXON                  (1 << 8)
#define REG_BT_RF_ANA_RXON_DR               (1 << 9)
#define REG_BT_RF_ANA_TXON                  (1 << 10)
#define REG_BT_RF_ANA_TXON_DR               (1 << 11)
#define REG_BT_RF_I2V_BYPASS                (1 << 12)
#define REG_BT_RF_I2V_BYPASS_DR             (1 << 13)
#define REG_BT_RF_I2V_BYPASS_5G             (1 << 14)

// REG_2080
#define REG_BT_RXGAIN_INDEX_SHIFT           0
#define REG_BT_RXGAIN_INDEX_MASK            (0xF << REG_BT_RXGAIN_INDEX_SHIFT)
#define REG_BT_RXGAIN_INDEX(n)              BITFIELD_VAL(REG_BT_RXGAIN_INDEX, n)
#define REG_BT_RXGAIN_INDEX_DR              (1 << 4)
#define REG_BT_RXON_U_CAP                   (1 << 5)
#define REG_BT_SYNC_FOUND                   (1 << 6)
#define REG_BT_SYNC_FOUND_DR                (1 << 7)
#define REG_BT_TXON_U_CAP                   (1 << 8)
#define REG_BT_TXPWR_INDEX_SHIFT            9
#define REG_BT_TXPWR_INDEX_MASK             (0xF << REG_BT_TXPWR_INDEX_SHIFT)
#define REG_BT_TXPWR_INDEX(n)               BITFIELD_VAL(REG_BT_TXPWR_INDEX, n)
#define REG_BT_TXPWR_INDEX_DR               (1 << 13)
#define REG_PROG_DISABLE                    (1 << 14)
#define REG_PROG_EN                         (1 << 15)

// REG_2081
#define REG_RF_5G_MODE                      (1 << 0)
#define REG_RF_5G_MODE_DR                   (1 << 1)
#define REG_MCTRL_RET1N                     (1 << 2)
#define REG_MCTRL_RET2N                     (1 << 3)

// REG_2082
#define REG_DELAY_CNT_PROG_SHIFT            0
#define REG_DELAY_CNT_PROG_MASK             (0xFF << REG_DELAY_CNT_PROG_SHIFT)
#define REG_DELAY_CNT_PROG(n)               BITFIELD_VAL(REG_DELAY_CNT_PROG, n)
#define REG_MCTRL_PDE                       (1 << 8)
#define REG_MCTRL_PG_AUTO_EN                (1 << 9)
#define REG_MCTRL_POWER_MODES               (1 << 10)
#define REG_MCTRL_RET                       (1 << 11)
#define REG_MCTRL_TIMER1_SHIFT              12
#define REG_MCTRL_TIMER1_MASK               (0xF << REG_MCTRL_TIMER1_SHIFT)
#define REG_MCTRL_TIMER1(n)                 BITFIELD_VAL(REG_MCTRL_TIMER1, n)

// REG_2083
#define REG_MCTRL_TIMER2_SHIFT              0
#define REG_MCTRL_TIMER2_MASK               (0xF << REG_MCTRL_TIMER2_SHIFT)
#define REG_MCTRL_TIMER2(n)                 BITFIELD_VAL(REG_MCTRL_TIMER2, n)
#define REG_MCTRL_TIMER3_SHIFT              4
#define REG_MCTRL_TIMER3_MASK               (0xF << REG_MCTRL_TIMER3_SHIFT)
#define REG_MCTRL_TIMER3(n)                 BITFIELD_VAL(REG_MCTRL_TIMER3, n)
#define REG_MCTRL_TIMER4_SHIFT              8
#define REG_MCTRL_TIMER4_MASK               (0xF << REG_MCTRL_TIMER4_SHIFT)
#define REG_MCTRL_TIMER4(n)                 BITFIELD_VAL(REG_MCTRL_TIMER4, n)
#define REG_MEM_ADME_SHIFT                  12
#define REG_MEM_ADME_MASK                   (0x7 << REG_MEM_ADME_SHIFT)
#define REG_MEM_ADME(n)                     BITFIELD_VAL(REG_MEM_ADME, n)
#define REG_MEM_CCE                         (1 << 15)

// REG_2084
#define REG_MEM_CPE                         (1 << 0)
#define REG_MEM_MCS_SHIFT                   1
#define REG_MEM_MCS_MASK                    (0x7 << REG_MEM_MCS_SHIFT)
#define REG_MEM_MCS(n)                      BITFIELD_VAL(REG_MEM_MCS, n)
#define REG_MEM_MCSW_SHIFT                  4
#define REG_MEM_MCSW_MASK                   (0x3 << REG_MEM_MCSW_SHIFT)
#define REG_MEM_MCSW(n)                     BITFIELD_VAL(REG_MEM_MCSW, n)
#define REG_MEM_WRME_SHIFT                  6
#define REG_MEM_WRME_MASK                   (0x3 << REG_MEM_WRME_SHIFT)
#define REG_MEM_WRME(n)                     BITFIELD_VAL(REG_MEM_WRME, n)

// REG_2085
#define REG_PROG_WADDR0_SHIFT               0
#define REG_PROG_WADDR0_MASK                (0xFFF << REG_PROG_WADDR0_SHIFT)
#define REG_PROG_WADDR0(n)                  BITFIELD_VAL(REG_PROG_WADDR0, n)

// REG_2086
#define REG_PROG_WADDR1_SHIFT               0
#define REG_PROG_WADDR1_MASK                (0xFFF << REG_PROG_WADDR1_SHIFT)
#define REG_PROG_WADDR1(n)                  BITFIELD_VAL(REG_PROG_WADDR1, n)

// REG_2087
#define REG_PROG_WADDR10_SHIFT              0
#define REG_PROG_WADDR10_MASK               (0xFFF << REG_PROG_WADDR10_SHIFT)
#define REG_PROG_WADDR10(n)                 BITFIELD_VAL(REG_PROG_WADDR10, n)

// REG_2088
#define REG_PROG_WADDR11_SHIFT              0
#define REG_PROG_WADDR11_MASK               (0xFFF << REG_PROG_WADDR11_SHIFT)
#define REG_PROG_WADDR11(n)                 BITFIELD_VAL(REG_PROG_WADDR11, n)

// REG_2089
#define REG_PROG_WADDR12_SHIFT              0
#define REG_PROG_WADDR12_MASK               (0xFFF << REG_PROG_WADDR12_SHIFT)
#define REG_PROG_WADDR12(n)                 BITFIELD_VAL(REG_PROG_WADDR12, n)

// REG_208A
#define REG_PROG_WADDR13_SHIFT              0
#define REG_PROG_WADDR13_MASK               (0xFFF << REG_PROG_WADDR13_SHIFT)
#define REG_PROG_WADDR13(n)                 BITFIELD_VAL(REG_PROG_WADDR13, n)

// REG_208B
#define REG_PROG_WADDR14_SHIFT              0
#define REG_PROG_WADDR14_MASK               (0xFFF << REG_PROG_WADDR14_SHIFT)
#define REG_PROG_WADDR14(n)                 BITFIELD_VAL(REG_PROG_WADDR14, n)

// REG_208C
#define REG_PROG_WADDR15_SHIFT              0
#define REG_PROG_WADDR15_MASK               (0xFFF << REG_PROG_WADDR15_SHIFT)
#define REG_PROG_WADDR15(n)                 BITFIELD_VAL(REG_PROG_WADDR15, n)

// REG_208D
#define REG_PROG_WADDR16_SHIFT              0
#define REG_PROG_WADDR16_MASK               (0xFFF << REG_PROG_WADDR16_SHIFT)
#define REG_PROG_WADDR16(n)                 BITFIELD_VAL(REG_PROG_WADDR16, n)

// REG_208E
#define REG_PROG_WADDR17_SHIFT              0
#define REG_PROG_WADDR17_MASK               (0xFFF << REG_PROG_WADDR17_SHIFT)
#define REG_PROG_WADDR17(n)                 BITFIELD_VAL(REG_PROG_WADDR17, n)

// REG_208F
#define REG_PROG_WADDR18_SHIFT              0
#define REG_PROG_WADDR18_MASK               (0xFFF << REG_PROG_WADDR18_SHIFT)
#define REG_PROG_WADDR18(n)                 BITFIELD_VAL(REG_PROG_WADDR18, n)

// REG_2090
#define REG_PROG_WADDR19_SHIFT              0
#define REG_PROG_WADDR19_MASK               (0xFFF << REG_PROG_WADDR19_SHIFT)
#define REG_PROG_WADDR19(n)                 BITFIELD_VAL(REG_PROG_WADDR19, n)

// REG_2091
#define REG_PROG_WADDR2_SHIFT               0
#define REG_PROG_WADDR2_MASK                (0xFFF << REG_PROG_WADDR2_SHIFT)
#define REG_PROG_WADDR2(n)                  BITFIELD_VAL(REG_PROG_WADDR2, n)

// REG_2092
#define REG_PROG_WADDR20_SHIFT              0
#define REG_PROG_WADDR20_MASK               (0xFFF << REG_PROG_WADDR20_SHIFT)
#define REG_PROG_WADDR20(n)                 BITFIELD_VAL(REG_PROG_WADDR20, n)

// REG_2093
#define REG_PROG_WADDR21_SHIFT              0
#define REG_PROG_WADDR21_MASK               (0xFFF << REG_PROG_WADDR21_SHIFT)
#define REG_PROG_WADDR21(n)                 BITFIELD_VAL(REG_PROG_WADDR21, n)

// REG_2094
#define REG_PROG_WADDR22_SHIFT              0
#define REG_PROG_WADDR22_MASK               (0xFFF << REG_PROG_WADDR22_SHIFT)
#define REG_PROG_WADDR22(n)                 BITFIELD_VAL(REG_PROG_WADDR22, n)

// REG_2095
#define REG_PROG_WADDR23_SHIFT              0
#define REG_PROG_WADDR23_MASK               (0xFFF << REG_PROG_WADDR23_SHIFT)
#define REG_PROG_WADDR23(n)                 BITFIELD_VAL(REG_PROG_WADDR23, n)

// REG_2096
#define REG_PROG_WADDR24_SHIFT              0
#define REG_PROG_WADDR24_MASK               (0xFFF << REG_PROG_WADDR24_SHIFT)
#define REG_PROG_WADDR24(n)                 BITFIELD_VAL(REG_PROG_WADDR24, n)

// REG_2097
#define REG_PROG_WADDR25_SHIFT              0
#define REG_PROG_WADDR25_MASK               (0xFFF << REG_PROG_WADDR25_SHIFT)
#define REG_PROG_WADDR25(n)                 BITFIELD_VAL(REG_PROG_WADDR25, n)

// REG_2098
#define REG_PROG_WADDR26_SHIFT              0
#define REG_PROG_WADDR26_MASK               (0xFFF << REG_PROG_WADDR26_SHIFT)
#define REG_PROG_WADDR26(n)                 BITFIELD_VAL(REG_PROG_WADDR26, n)

// REG_2099
#define REG_PROG_WADDR27_SHIFT              0
#define REG_PROG_WADDR27_MASK               (0xFFF << REG_PROG_WADDR27_SHIFT)
#define REG_PROG_WADDR27(n)                 BITFIELD_VAL(REG_PROG_WADDR27, n)

// REG_209A
#define REG_PROG_WADDR28_SHIFT              0
#define REG_PROG_WADDR28_MASK               (0xFFF << REG_PROG_WADDR28_SHIFT)
#define REG_PROG_WADDR28(n)                 BITFIELD_VAL(REG_PROG_WADDR28, n)

// REG_209B
#define REG_PROG_WADDR29_SHIFT              0
#define REG_PROG_WADDR29_MASK               (0xFFF << REG_PROG_WADDR29_SHIFT)
#define REG_PROG_WADDR29(n)                 BITFIELD_VAL(REG_PROG_WADDR29, n)

// REG_209C
#define REG_PROG_WADDR3_SHIFT               0
#define REG_PROG_WADDR3_MASK                (0xFFF << REG_PROG_WADDR3_SHIFT)
#define REG_PROG_WADDR3(n)                  BITFIELD_VAL(REG_PROG_WADDR3, n)

// REG_209D
#define REG_PROG_WADDR30_SHIFT              0
#define REG_PROG_WADDR30_MASK               (0xFFF << REG_PROG_WADDR30_SHIFT)
#define REG_PROG_WADDR30(n)                 BITFIELD_VAL(REG_PROG_WADDR30, n)

// REG_209E
#define REG_PROG_WADDR31_SHIFT              0
#define REG_PROG_WADDR31_MASK               (0xFFF << REG_PROG_WADDR31_SHIFT)
#define REG_PROG_WADDR31(n)                 BITFIELD_VAL(REG_PROG_WADDR31, n)

// REG_209F
#define REG_PROG_WADDR4_SHIFT               0
#define REG_PROG_WADDR4_MASK                (0xFFF << REG_PROG_WADDR4_SHIFT)
#define REG_PROG_WADDR4(n)                  BITFIELD_VAL(REG_PROG_WADDR4, n)

// REG_20A0
#define REG_PROG_WADDR5_SHIFT               0
#define REG_PROG_WADDR5_MASK                (0xFFF << REG_PROG_WADDR5_SHIFT)
#define REG_PROG_WADDR5(n)                  BITFIELD_VAL(REG_PROG_WADDR5, n)

// REG_20A1
#define REG_PROG_WADDR6_SHIFT               0
#define REG_PROG_WADDR6_MASK                (0xFFF << REG_PROG_WADDR6_SHIFT)
#define REG_PROG_WADDR6(n)                  BITFIELD_VAL(REG_PROG_WADDR6, n)

// REG_20A2
#define REG_PROG_WADDR7_SHIFT               0
#define REG_PROG_WADDR7_MASK                (0xFFF << REG_PROG_WADDR7_SHIFT)
#define REG_PROG_WADDR7(n)                  BITFIELD_VAL(REG_PROG_WADDR7, n)

// REG_20A3
#define REG_PROG_WADDR8_SHIFT               0
#define REG_PROG_WADDR8_MASK                (0xFFF << REG_PROG_WADDR8_SHIFT)
#define REG_PROG_WADDR8(n)                  BITFIELD_VAL(REG_PROG_WADDR8, n)

// REG_20A4
#define REG_PROG_WADDR9_SHIFT               0
#define REG_PROG_WADDR9_MASK                (0xFFF << REG_PROG_WADDR9_SHIFT)
#define REG_PROG_WADDR9(n)                  BITFIELD_VAL(REG_PROG_WADDR9, n)

// REG_20A5
#define REG_PROG_WR_NUM_SHIFT               0
#define REG_PROG_WR_NUM_MASK                (0x1F << REG_PROG_WR_NUM_SHIFT)
#define REG_PROG_WR_NUM(n)                  BITFIELD_VAL(REG_PROG_WR_NUM, n)
#define REG_PROG_WR_PROC                    (1 << 5)
#define REG_PROG_WR_PROC_DR                 (1 << 6)
#define REG_SW_RADDR_PROG_SHIFT             7
#define REG_SW_RADDR_PROG_MASK              (0x1FF << REG_SW_RADDR_PROG_SHIFT)
#define REG_SW_RADDR_PROG(n)                BITFIELD_VAL(REG_SW_RADDR_PROG, n)

// REG_20A6
#define REG_SW_READ_PROG                    (1 << 0)
#define REG_SW_WRITE_PROG                   (1 << 1)

// REG_20A9
#define REG_RESERVED_AON_RF_SHIFT           0
#define REG_RESERVED_AON_RF_MASK            (0xFF << REG_RESERVED_AON_RF_SHIFT)
#define REG_RESERVED_AON_RF(n)              BITFIELD_VAL(REG_RESERVED_AON_RF, n)

// REG_2B0
#define REG_BT_8PSK_CAP_SEL                 (1 << 0)
#define REG_SYNC_FOUND_CNT_1M_SHIFT         1
#define REG_SYNC_FOUND_CNT_1M_MASK          (0xFFF << REG_SYNC_FOUND_CNT_1M_SHIFT)
#define REG_SYNC_FOUND_CNT_1M(n)            BITFIELD_VAL(REG_SYNC_FOUND_CNT_1M, n)

// REG_2B1
#define REG_SYNC_FOUND_CNT_2M_SHIFT         0
#define REG_SYNC_FOUND_CNT_2M_MASK          (0xFFF << REG_SYNC_FOUND_CNT_2M_SHIFT)
#define REG_SYNC_FOUND_CNT_2M(n)            BITFIELD_VAL(REG_SYNC_FOUND_CNT_2M, n)

// REG_2B2
#define REG_SYNC_FOUND_CNT_4M_SHIFT         0
#define REG_SYNC_FOUND_CNT_4M_MASK          (0xFFF << REG_SYNC_FOUND_CNT_4M_SHIFT)
#define REG_SYNC_FOUND_CNT_4M(n)            BITFIELD_VAL(REG_SYNC_FOUND_CNT_4M, n)

// REG_2B3
#define REG_SYNC_FOUND_CNT_MAX_SHIFT        0
#define REG_SYNC_FOUND_CNT_MAX_MASK         (0xFFF << REG_SYNC_FOUND_CNT_MAX_SHIFT)
#define REG_SYNC_FOUND_CNT_MAX(n)           BITFIELD_VAL(REG_SYNC_FOUND_CNT_MAX, n)

#endif
