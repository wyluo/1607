/***************************************************************************
 *
 * Copyright (c) 2015-2023 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __GAF_TMAS_H__
#define __GAF_TMAS_H__

#include "gaf_cfg.h"

#include "tma_common.h"

/*STRUCTURE DECLARATION*/
typedef struct tmas_init_cfg
{
    /// Preferred MTU size
    uint16_t pref_mtu;
    /// Role bitfield @see enum tmap_role_bf
    uint16_t role_bf;
    /// Feature bitfield @see enum tmap_feat_bf
    uint16_t features_bf;
} tmas_init_cfg_t;

/*FUNCTION DECLARATION*/
/**
 * @brief Telephony and Media Audio server initilization
 *
 * @param  p_init_cfg  Initialization configuration
 *
 * @return int         status
 */
int tmas_init(const tmas_init_cfg_t *p_init_cfg);

/**
 * @brief Telephony and Media Audio server deinitialization
 *
 * @return int         status
 */
int tmas_deinit(void);

/**
 * @brief Telephony and Media Audio server set tmap role
 *
 * @param[in] role_bf  Role bitfield @see enum tmap_role_bf
 *
 * @return int         status
 */
int tmas_set_role(uint16_t role_bf);

#endif /// __GAF_TMAS_INC__
