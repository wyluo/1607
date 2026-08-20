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

#ifndef __SPEAKER_PROMPT_H__
#define __SPEAKER_PROMPT_H__

#include <stdint.h>
#include "cmsis_os.h"

typedef enum {
    SPEAKER_PROMPT_POWER_ON = 0,
    SPEAKER_PROMPT_POWER_OFF,
    SPEAKER_PROMPT_RESET_FACTORY_START,
    SPEAKER_PROMPT_RESET_FACTORY_END,
    SPEAKER_PROMPT_VOL_CHANGED,
    SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_START,
    SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_END,
    SPEAKER_PROMPT_BT_ENTER_BIS_MODE_START,
    SPEAKER_PROMPT_BT_ENTER_BIS_MODE_END,
    SPEAKER_PROMPT_BT_ENTER_TWS_MODE_START,
    SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END,
    SPEAKER_PROMPT_BT_ENTER_SHARE_MODE_START,
    SPEAKER_PROMPT_BT_ENTER_SHARE_MODE_END,
    SPEAKER_PROMPT_WIFI_SWITCH_BT,
    SPEAKER_PROMPT_BT_CLEAR_PAIRING_MODE,
    SPEAKER_PROMPT_BT_ENTER_PAIRING_MODE,
    SPEAKER_PROMPT_AIRPLAY_PAIRING,
    SPEAKER_PROMPT_CLEAR_WIFI_NV_RECORD,
    SPEAKER_PROMPT_SDK_VERSION,
    SPEAKER_PROMPT_WT_BUILD_CB,
    SPEAKER_PROMPT_A2DP_CONNECTE,
    SPEAKER_PROMPT_A2DP_DISCONNECTE,
} SPEAKER_PROMPT_TYPE_E;

void app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_TYPE_E type, uint8_t reason_code);

#endif

