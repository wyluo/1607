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
#ifndef __PMU_ITN_BEST1607_H__
#define __PMU_ITN_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

#define PMU_ITN_DIG_L_0_9V              0xA1
#define PMU_ITN_DIG_L_0_875V            0x99
#define PMU_ITN_DIG_L_0_85V             0x90
#define PMU_ITN_DIG_L_0_825V            0x88
#define PMU_ITN_DIG_L_0_8V              0x80
#define PMU_ITN_DIG_L_0_775V            0x77
#define PMU_ITN_DIG_L_0_77V             0x75
#define PMU_ITN_DIG_L_0_75V             0x6F
#define PMU_ITN_DIG_L_0_725V            0x67
#define PMU_ITN_DIG_L_0_7V              0x5E
#define PMU_ITN_DIG_L_0_68V             0x58
#define PMU_ITN_DIG_L_0_675V            0x56
#define PMU_ITN_DIG_L_0_65V             0x4E
#define PMU_ITN_DIG_L_0_625V            0x45
#define PMU_ITN_DIG_L_0_6V              0x3D
#define PMU_ITN_DIG_L_0_575V            0x35
#define PMU_ITN_DIG_L_0_55V             0x2C
#define PMU_ITN_DIG_L_0_525V            0x24
#define PMU_ITN_DIG_L_0_5V              0x1C
#define PMU_ITN_DIG_L_DEFAULT           PMU_ITN_DIG_L_0_7V

#ifdef PMU_VCORE_RC_MODE_FIXED
#define RC_FIXED_ITN_DIG_L_VOLT         PMU_ITN_DIG_L_0_65V
#endif

enum PMU_ITN_BG_USER_T {
    PMU_ITN_BG_USER_VCORE_L,
    PMU_ITN_BG_USER_RCX8,
    PMU_ITN_BG_USER_RC2M,
};

void pmu_itn_get_ldo_dig_calib_value(void);

void pmu_itn_init(void);

void pmu_itn_sleep_en(unsigned char sleep_en);

void pmu_itn_sleep_en(unsigned char sleep_en);

void pmu_itn_vcore_l_get_volt(unsigned short *normal, unsigned short *sleep);

void pmu_itn_vcore_l_set_volt(unsigned short normal, unsigned short sleep);

void pmu_itn_vcore_l_ramp_volt(unsigned short normal, unsigned short sleep);

int8_t pmu_itn_vcore_l_get_volt_comp(void);

void pmu_itn_sleep(void);

void pmu_itn_wakeup(void);

void pmu_itn_vcore_l_enable(void);

void pmu_itn_fast_wakeup_enable(void);

void pmu_itn_vcore_l_bypass_enable(bool en);

void pmu_itn_bandgap_enable(enum PMU_ITN_BG_USER_T, int enable);

#ifdef __cplusplus
}
#endif

#endif

