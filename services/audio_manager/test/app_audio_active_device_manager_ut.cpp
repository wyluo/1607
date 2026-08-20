/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "app_audio_bt_device.h"
#include "app_audio_active_device_manager.h"
#include "app_audio_active_device_manager_ut.h"

//BT_AUDIO_DEVICE_T adm_bt_device[2];

#ifdef AUDIO_MANAGER_TEST_ENABLE
void app_audio_adm_ut_startup()
{
    //adm_bt_device[0].device_type = AUDIO_TYPE_BT;
    //adm_bt_device[0].device_id = 0;

    //adm_bt_device[1].device_type = AUDIO_TYPE_BT;
    //adm_bt_device[1].device_id = 1;
}

POSSIBLY_UNUSED static void app_audio_adm_a2dp_state_changed_case_1()
{
    TRACE(0,"### music_state_changed_case_1 test start! ###");
    TRACE(0,"### music_state_changed_case_1 test  pass! ###");
}

POSSIBLY_UNUSED static void app_audio_adm_a2dp_state_changed_case_2()
{
    TRACE(0,"### music_state_changed_case_2 test start! ###");
    TRACE(0,"### music_state_changed_case_2 test pass! ###");
}

POSSIBLY_UNUSED static void app_audio_adm_hfp_state_changed_case_1()
{
    TRACE(0,"### phone_state_changed_case_1 test start ###!");
    TRACE(0,"### phone_state_changed_case_1 test pass! ###");
}

POSSIBLY_UNUSED static void app_audio_adm_hfp_state_changed_case_2()
{
    TRACE(0,"### phone_state_changed_case_2 test start! ###");
    TRACE(0,"### phone_state_changed_case_2 test pass! ###");
}

/*
 * Test Case Description:
 * 1. d0 device A2dp & hfp connnected
 * 2. d0 play music
 * 3. d0 place a phone call
*/
POSSIBLY_UNUSED static void app_audio_adm_a2dp_hfp_state_changed_case_1()
{
    TRACE(0,"### phone_state_music&phone changed_case_1 test start! ###");
    TRACE(0,"### music & phone_state_changed_case_1 test pass! ###");
}

/*
 * Test Case Description:
 * 1. d0,d1 device A2dp & hfp connnected
 * 2. d0 play music
 * 3. d1 place a phone call
*/
POSSIBLY_UNUSED static void app_audio_adm_a2dp_hfp_state_changed_case_2()
{
    TRACE(0,"### phone_state_music&phone changed_case_2 test start! ###");
    TRACE(0,"### music & phone_state_changed_case_2 test pass! ###");
}

/*
 * Test Case Description:
 * 1. d0,a2dp & le audio music
*/
POSSIBLY_UNUSED static void app_audio_adm_a2dp_le_profile_state_changed_case_1()
{
    TRACE(0,"### a2dp_le_profile_state_changed_case_1 test start! ###");
    TRACE(0,"### a2dp_le_profile_state_changed_case_1 test  pass! ###");
}

void app_audio_adm_api_ut()
{
#if 0
    app_audio_adm_ut_startup();

    //app_audio_adm_init();

    app_audio_adm_a2dp_state_changed_case_1();
    app_audio_adm_a2dp_state_changed_case_2();

    app_audio_adm_hfp_state_changed_case_1();
    app_audio_adm_hfp_state_changed_case_2();

    app_audio_adm_a2dp_hfp_state_changed_case_1();
    app_audio_adm_a2dp_hfp_state_changed_case_2();

    app_audio_adm_a2dp_le_music_state_changed_case_1();

#endif
}


#endif

