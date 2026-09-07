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

#ifndef __RPTUN_BEST1600_H__
#define __RPTUN_BEST1600_H__

enum rptun_chan_id {
    RPTUN_CHAN_M55C0_2_BTHC0,
    RPTUN_CHAN_M55C0_2_SENSC0,
    RPTUN_CHAN_M55C0_2_DSPC0,
    RPTUN_CHAN_BTHC0_2_SENSC0,
    RPTUN_CHAN_BTHC0_2_DSPC0,
    RPTUN_CHAN_DSPC0_2_SENSC0,
    RPTUN_CHAN_QTY,
};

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

/* M55C0 | SENSC0 channnel */

/**
 * @brief Initialize M55C0<->SENSC0 RPTUN
 *
 * This function initializes RPTUN m55c0_2_sensc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_m55c0_2_sensc0(void);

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

/* BTHC0 | SENSC0 channnel */

/**
 * @brief Initialize BTHC0<->SENSC0 RPTUN
 *
 * This function initializes RPTUN bthc0_2_sensc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_bthc0_2_sensc0(void);

/* DSPC0 | SENSC0 channnel */

/**
 * @brief Initialize DSPC0<->SENSC0 RPTUN
 *
 * This function initializes RPTUN dspc0_2_sensc0 and returns the result of the
 * operation.
 *
 * @return 0 if the initialization succeeds, otherwise an error code is
 * returned.
 */
int up_rptun_init_dspc0_2_sensc0(void);

#endif /* __RPTUN_BEST1600_H__ */
