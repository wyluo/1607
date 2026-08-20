/***************************************************************************
 *
 * @copyright 2023-2030 BES.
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
 * @author bestechnic
 * @date 2023.06.15         v1.0
 *
 ****************************************************************************/

#ifndef __SPEAKER_KEYEVT_HANDLE_H__
#define __SPEAKER_KEYEVT_HANDLE_H__

#include <stdint.h>
#include "cmsis_os.h"
#include "hal_timer.h"
#include "speaker_common_define.h"

typedef enum {
    SOUND_NONE_EVENT = 0,
    SOUND_POWER_KEY_CLICK,
    SOUND_POWER_KEY_DOUBLE_CLICK,
    SOUND_POWER_KEY_LONG_PRESS,
    SOUND_BT_KEY_CLICK,
    SOUND_BT_KEY_DOUBLE_CLICK,
    SOUND_BT_KEY_THREE_CLICK,
    SOUND_BT_KEY_LONG_PRESS,
    SOUND_WIFI_KEY_CLICK,
    SOUND_WIFI_KEY_DOUBLE_CLICK,
    SOUND_WIFI_KEY_LONG_PRESS,
    SOUND_CIRCLE_KEY_CLICK,
    SOUND_CIRCLE_KEY_DOUBLE_CLICK,
    SOUND_CIRCLE_UP_KEY_CLICK,
    SOUND_CIRCLE_DOWN_KEY_CLICK,
    SOUND_CIRCLE_LEFT_KEY_CLICK,
    SOUND_CIRCLE_RIGHT_KEY_CLICK,
    SOUND_BT_AND_POWER,
    SOUND_CIRCLE_AND_POWER,
    SOUND_AUX_IN_INSERT,
    SOUND_AUX_IN_EXTRACT,
    SOUND_ENTER_WT_MODE,
    SOUND_EXIT_WT_MODE,
} SOUND_KEY_EVENT_TYPE_E;

void app_sound_key_handle(SPEAKER_EVENT_TYPE sound_key);

void app_speaker_circle_click_handle(void);

void app_speaker_circle_double_click_handle(void);
#endif

