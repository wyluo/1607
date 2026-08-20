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
#if BLE_AUDIO_ENABLED

#include "app_gaf_custom_api.h"

#if (APP_GAF_SHP_ENABLE)
#include "bthost_logger.h"

#include "app_gaf.h"
#include "app_shp.h"

#include "shs.h"

int app_shp_shs_init(uint8_t sat_feat_bf)
{
    LOG_I("app_shp shs init, sat feat = 0x%x", sat_feat_bf);

    return shs_init(sat_feat_bf, GAF_PREFERRED_MTU);
}

int app_shp_shs_deinit(void)
{
    LOG_I("app_shp shs init");

    return shs_deinit();
}

int app_shp_shs_set_sat_feat(uint8_t sat_feat_bf)
{
    LOG_I("app_shp shs set st feat:0x%x", sat_feat_bf);

    return shs_set_sat_features(sat_feat_bf);
}

#endif /* APP_GAF_SHP_ENABLE */
#endif /* BLE_AUDIO_ENABLED */
/// @} APP
