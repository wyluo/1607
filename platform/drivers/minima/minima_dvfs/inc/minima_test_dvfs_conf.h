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
/*
-----------------The frequency range that the sensor hub can set----------------
0.6.5M,13M,26M,52M,104M can use,Using 78M and 104M will automatically switch to 104M
1.Realized by calling the hal_sysfreq_req() function
2.32K can only request the MCU side, the sensor hub cannot directly modify
3.LOW_SYS_FREQ_6P5M,After this macro is opened, you can test the 6.5M frequency
4.LOW_SYS_FREQ,After this macro is opened, you can test the 13M frequency
                                                           tanwenchen 2021-03-04
*/
START_DVFS_OPERATING_POINTS
/*ADD_DVFS_OPERATING_POINT(name, MHz, mV, mV)  ,Write 0 when less than 1MHz*/
ADD_DVFS_OPERATING_POINT(IDLE,   6,  520, 390)  /* IDLE task must be presented as 1st */
ADD_DVFS_OPERATING_POINT(clk6p5m,6,  520, 390)
ADD_DVFS_OPERATING_POINT(clk13m, 13, 550, 390)
ADD_DVFS_OPERATING_POINT(clk26m, 26, 580, 390)
ADD_DVFS_OPERATING_POINT(clk52m, 52, 600, 410)
ADD_DVFS_OPERATING_POINT(clk78m, 78, 650, 510)
ADD_DVFS_OPERATING_POINT(clk104m,104,750, 600)
/* End of OPs */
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
#define DVFS_VOLTAGE_STEP           (3)
#define AVS_VOLTAGE_STEP_FACTOR     (1)
#define DVFS_VOLTAGE_LIMIT_HIGH     (1000)

#ifdef __cplusplus
}
#endif

