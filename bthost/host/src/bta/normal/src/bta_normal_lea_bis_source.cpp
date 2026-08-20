/**
 * @file bta_normal_lea_bis_source.cpp
 * @author BES CD team
 * @version 0.1
 * @date 2026-03-18
 *
 * @brief Bluetooth Service Low Energy Audio Broadcast Isochronous Streams Source Interface
 *
 * @copyright Copyright (c) 2015-2023 BES Technic.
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
 */

/*****************************header include********************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bt_svc_lea_bc_source_input_mgr.h"
#include "bta_normal_lea_bis_source.h"

#if BLE_AUDIO_ENABLED
/**
 * @brief Set the audio type for LEA BIS source
 *
 * This function configures the audio type for the LEA BIS source, which determines
 * the input source type for the broadcast audio stream.
 *
 * @param audio_type The audio type to be set (line-in, USB, etc.)
 * @return void
 */
void bta_lea_bis_src_set_audio_type(bta_input_audio_type audio_type)
{
    bts_lea_bis_src_set_audio_type((bt_svc_input_audio_type)audio_type);
}

/**
 * @brief Open LEA BIS source connection
 *
 * This function configures and opens LEA BIS (Broadcast Isochronous Streams) source connection,
 * converting BTA layer configuration parameters into the format required by the service layer
 * before calling the underlying interface.
 *
 * @param cfg_param Pointer to BTA layer BIS configuration parameters, if NULL, default configuration will be used
 * @return uint8_t 0 on success, other value on failure
 */
uint8_t bta_lea_bis_src_open(bta_bis_cfg_param_t *cfg_param)
{
    return bts_lea_bis_src_open((bt_svc_bis_cfg_param_t *)cfg_param);
}

/**
 * @brief Close LEA BIS source connection
 *
 * This function closes the LEA BIS source connection and releases associated resources.
 *
 * @return uint8_t 0 on success, other value on failure
 */
uint8_t bta_lea_bis_src_close()
{
    return bts_lea_bis_src_close();
}
#endif