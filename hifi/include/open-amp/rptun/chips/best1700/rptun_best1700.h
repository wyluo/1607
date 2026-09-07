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

#ifndef __RPTUN_BEST1700_H__
#define __RPTUN_BEST1700_H__

enum rptun_chan_id {
    RPTUN_CHAN_M55C0_2_M55C1,
    RPTUN_CHAN_M55C0_2_BTHC0,
    RPTUN_CHAN_M55C0_2_BTHC1,
    RPTUN_CHAN_M55C0_2_DSPC0,
    RPTUN_CHAN_BTHC0_2_M55C1,
    RPTUN_CHAN_BTHC0_2_BTHC1,
    RPTUN_CHAN_BTHC0_2_DSPC0,
    RPTUN_CHAN_M55C1_2_BTHC1,
    RPTUN_CHAN_M55C1_2_DSPC0,
    RPTUN_CHAN_BTHC1_2_DSPC0,
    RPTUN_CHAN_QTY,
};

/* M55C0 | M55C1 channnel */

/**
 * @brief Initialize M55C0<->M55C1 RPTUN
 *
 * This function initializes RPTUN m55c0_2_m55c1 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c0_2_m55c1(void);

/* M55C0 | BTHC0 channnel */

/**
 * @brief Initialize M55C0<->BTHC0 RPTUN
 *
 * This function initializes RPTUN m55c0_2_bthc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c0_2_bthc0(void);

/* BTHC0 | BTHC1 channnel */

/**
 * @brief Initialize BTHC0<->BTHC1 RPTUN
 *
 * This function initializes RPTUN bthc0_2_bthc1 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_bthc0_2_bthc1(void);

/* M55C0 | DSPC0 channnel */

/**
 * @brief Initialize M55C0<->DSPC0 RPTUN
 *
 * This function initializes RPTUN m55c0_2_dspc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c0_2_dspc0(void);

/* M55C0 | BTHC1 channnel */

/**
 * @brief Initialize M55C0<->BTHC1 RPTUN
 *
 * This function initializes RPTUN m55c0_2_bthc1 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c0_2_bthc1(void);

/* M55C1 | DSPC0 channnel */

/**
 * @brief Initialize M55C1<->DSPC0 RPTUN
 *
 * This function initializes RPTUN m55c1_2_dspc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c1_2_dspc0(void);

/* M55C1 | BTHC0 channnel */

/**
 * @brief Initialize M55C1<->BTHC0 RPTUN
 *
 * This function initializes RPTUN m55c1_2_bthc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c1_2_bthc0(void);

/* M55C1 | BTHC1 channnel */

/**
 * @brief Initialize M55C1<->BTHC1 RPTUN
 *
 * This function initializes RPTUN m55c1_2_bthc1 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c1_2_bthc1(void);

/* BTHC0 | DSPC0 channnel */

/**
 * @brief Initialize BTHC0<->DSPC0 RPTUN
 *
 * This function initializes RPTUN bthc0_2_dspc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_bthc0_2_dspc0(void);

#endif /* __RPTUN_BEST1700_H__ */
