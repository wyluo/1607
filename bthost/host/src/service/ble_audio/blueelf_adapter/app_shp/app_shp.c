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
 * @addtogroup APP_SHP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#if BLE_AUDIO_ENABLED
#include "bthost_logger.h"

#include "app_shp_shs_msg.h"

#include "app_gaf_custom_api.h"

#if (APP_GAF_SHP_ENABLE)
/*EXTERNAL FUNCTIONS*/
/*SHS*/
extern int app_shp_shs_init(uint16_t);
extern int app_shp_shs_deinit(void);

/*FUNCTIONS*/

int app_shp_server_init(uint8_t sat_feat_bf)
{
    return app_shp_shs_init(sat_feat_bf);
}

int app_shp_server_deinit(void)
{
    return app_shp_shs_deinit();
}

#endif /* APP_GAF_SHP_ENABLE */

#endif
/// @} APP_SHP


