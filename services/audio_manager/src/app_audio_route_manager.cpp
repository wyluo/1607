/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

/*****************************header include********************************/
#include "hal_trace.h"
#include "list.h"
#include "bluetooth_bt_api.h"
#include "app_audio_route_manager.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/

/************************private type defination****************************/

/**********************private function declaration*************************/

/************************private variable defination************************/

app_audio_arm_output_device_t *route_env = NULL;


void app_audio_arm_set_output(app_audio_arm_output_device_t *route)
{
    route_env = route;
}

app_audio_arm_output_device_t *app_audio_arm_get_output(void)
{
    return route_env;
}




