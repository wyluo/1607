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
#ifndef __PMU_ITN_BEST1700_H__
#define __PMU_ITN_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

#define PMU_ITN_VDIG_1_05V            0xD0
#define PMU_ITN_VDIG_1_025V           0xC8
#define PMU_ITN_VDIG_1_0V             0xC0
#define PMU_ITN_VDIG_0_975V           0xB8
#define PMU_ITN_VDIG_0_95V            0xB0
#define PMU_ITN_VDIG_0_925V           0xA8
#define PMU_ITN_VDIG_0_9V             0xA0
#define PMU_ITN_VDIG_0_875V           0x98
#define PMU_ITN_VDIG_0_85V            0x90
#define PMU_ITN_VDIG_0_825V           0x88
#define PMU_ITN_VDIG_0_8V             0x80
#define PMU_ITN_VDIG_0_775V           0x78
#define PMU_ITN_VDIG_0_75V            0x70
#define PMU_ITN_VDIG_0_725V           0x68
#define PMU_ITN_VDIG_0_7V             0x60
#define PMU_ITN_VDIG_0_675V           0x58
#define PMU_ITN_VDIG_0_65V            0x50
#define PMU_ITN_VDIG_0_625V           0x48
#define PMU_ITN_VDIG_0_6V             0x40
#define PMU_ITN_VDIG_0_575V           0x38
#define PMU_ITN_VDIG_0_55V            0x30
#define PMU_ITN_VDIG_0_525V           0x28
#define PMU_ITN_VDIG_0_5V             0x20
#define PMU_ITN_VDIG_DEFAULT          PMU_ITN_VDIG_0_7V

#ifdef PMU_VCORE_RC_MODE_FIXED
#define RC_FIXED_ITN_DIG_L_VOLT       PMU_ITN_VDIG_0_65V
#endif

void pmu_itn_get_ldo_dig_calib_value(void);

void pmu_itn_init(void);

void pmu_itn_sleep_en(unsigned char sleep_en);

void pmu_itn_vcore_l_get_volt(unsigned short *normal, unsigned short *sleep);

void pmu_itn_vcore_l_set_volt(unsigned short normal, unsigned short sleep);

void pmu_itn_vcore_l_ramp_volt(unsigned short normal, unsigned short sleep);

int8_t pmu_itn_vcore_l_get_volt_comp(void);

void pmu_itn_vcore_l_ramp_enable(bool enable);

void pmu_itn_vcore_l_enable(void);

void pmu_itn_vcore_l_bypass_enable(bool en);

#ifdef __cplusplus
}
#endif

#endif

