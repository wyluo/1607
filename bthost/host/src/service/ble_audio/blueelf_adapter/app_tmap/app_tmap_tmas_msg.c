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
/**
 ****************************************************************************************
 * @addtogroup APP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "bthost_logger.h"
#if BLE_AUDIO_ENABLED
#include "app_gaf.h"
#include "app_tmap.h"
#include "app_gaf_custom_api.h"

#include "tmas.h"

int app_tmap_tmas_init(uint16_t role_bf, uint16_t feat_bf)
{
    LOG_I("app_tmap tmas init, role_bf = 0x%x, feat_bf = 0x%x", role_bf, feat_bf);

    tmas_init_cfg_t init_cfg =
    {
        .pref_mtu = GAF_PREFERRED_MTU,
        .role_bf = role_bf,
        .features_bf = feat_bf,
    };

    return tmas_init(&init_cfg);
}

int app_tmap_tmas_deinit(void)
{
    LOG_I("app_tmap tmas init");

    return tmas_deinit();
}

int app_tmap_tmas_set_role(uint16_t role_bf)
{
    LOG_I("app_tmap tmas set role:0x%x", role_bf);

    return tmas_set_role(role_bf);
}

#endif
/// @} APP
