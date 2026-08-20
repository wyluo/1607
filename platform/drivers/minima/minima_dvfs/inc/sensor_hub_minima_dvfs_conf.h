/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifdef __cplusplus
extern "C" {
#endif

START_DVFS_OPERATING_POINTS

/* ADD_DVFS_OPERATING_POINT(name, MHz, mV, mV),Write 0 when less than 1MHz
 * IDLE task must be presented as 1st
 */

ADD_DVFS_OPERATING_POINT(IDLE,             26, 515, 405)  /* IDLE task must be presented as 1st */
ADD_DVFS_OPERATING_POINT(DVFS_OP_FREQ_6P5M,6,  510, 405)
ADD_DVFS_OPERATING_POINT(DVFS_OP_FREQ_13M, 13, 510, 405)
ADD_DVFS_OPERATING_POINT(DVFS_OP_FREQ_26M, 26, 515, 405)
ADD_DVFS_OPERATING_POINT(DVFS_OP_FREQ_52M, 52, 550, 405)
ADD_DVFS_OPERATING_POINT(DVFS_OP_FREQ_78M, 78, 560, 405)
ADD_DVFS_OPERATING_POINT(DVFS_OP_FREQ_104M,104,590, 405)

END_DVFS_OPERATING_POINTS

#define DEFAULT_TE_IRQ_LIMIT_CYCLES (5)
#define MS_TO_WAIT_PRIOR_TO_V_DOWN  (5)
#define MS_TO_WAIT_IN_LOW_ENERGY    (20)
#define DEFAULT_CC_LIMIT            (1000)

#define DEFAULT_RR                  (1)
#define DEFAULT_IR                  (0)

/* The steps below are HW dependent.
 * Set the to step (in mV) the voltage is increased or decreased on control callbacks
 * Set DVFS_VOLTAGE_LIMIT_COEFF so that SW will not decrease the voltage too low.
 */
#define DVFS_VOLTAGE_STEP           (5)
#define AVS_VOLTAGE_STEP_FACTOR     (1)
#define DVFS_VOLTAGE_LIMIT_HIGH     (690)
//#define DVFS_VOLTAGE_LIMIT_HIGH     (750)

#ifdef __cplusplus
}
#endif

