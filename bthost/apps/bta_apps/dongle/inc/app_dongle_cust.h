/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 * @brief dongle usb audio application api (input_path = usb, standalone).
 *
 ****************************************************************************/
#ifndef __APP_DONGLE_USB_H__
#define __APP_DONGLE_USB_H__

/****************************** header include ********************************/
#include <stdint.h>
#include <stdbool.h>

#include "bta_dongle.h"

/***************************** macro defination *******************************/

/*****************************  function declaration ****************************/
/**
 ***************************************************************************
 * @brief Dongle cust audio application initialization
 *        Opens the dongle service with input_path = cust
 *        (BTA_DONGLE_DATA_PATH_CUSTOM transport, LEA unicast output), starts
 *        scanning and registers the cust audio input bridge
 * @param[in]  : none
 * @param[out] : none
 * @return: none
 ***************************************************************************
 */
void app_dongle_cust_init(void);

/**
 ***************************************************************************
 * @brief Dongle cust audio application close
 * @param[in]  : none
 * @param[out] : none
 * @return: none
 ***************************************************************************
 */
void app_dongle_cust_deinit(void);

#endif // __APP_DONGLE_USB_H__
