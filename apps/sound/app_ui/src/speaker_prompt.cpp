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
#include "speaker_prompt.h"
#include "SoundApi.h"
#include "app_sound_debug.h"
#include "audio_player_adapter.h"

void app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_TYPE_E type, uint8_t reason_code)
{
    LOG_D("%s prompt_type=%d reason=%d", __func__, type, reason_code);
    AUD_ID_ENUM prompt_id = AUD_ID_INVALID;

    switch (type)
    {
        case SPEAKER_PROMPT_RESET_FACTORY_END:
        case SPEAKER_PROMPT_POWER_ON:
            prompt_id = AUD_ID_POWER_ON;
            break;
        case SPEAKER_PROMPT_RESET_FACTORY_START:
        case SPEAKER_PROMPT_POWER_OFF:
            prompt_id = AUD_ID_POWER_OFF;
            break;

        case SPEAKER_PROMPT_VOL_CHANGED:
            prompt_id = AUD_ID_BT_WARNING;
            break;

        case SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_START:
            //prompt_id = AUD_ID_NUM_0;
            break;

        case SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_END:
            //prompt_id = AUD_ID_NUM_1;
            break;

        case SPEAKER_PROMPT_BT_ENTER_BIS_MODE_START:
            //prompt_id = AUD_ID_NUM_2;
            break;

        case SPEAKER_PROMPT_BT_ENTER_BIS_MODE_END:
            //prompt_id = AUD_ID_NUM_3;
            break;

        case SPEAKER_PROMPT_BT_ENTER_TWS_MODE_START:
            //prompt_id = AUD_ID_NUM_4;
            break;

        case SPEAKER_PROMPT_BT_ENTER_SHARE_MODE_START:
            //prompt_id = AUD_ID_NUM_4;
            break;

        case SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END:
            //prompt_id = AUD_ID_NUM_5;
            break;

        case SPEAKER_PROMPT_WIFI_SWITCH_BT:
            //prompt_id = AUD_ID_NUM_9;
            break;

        case SPEAKER_PROMPT_BT_CLEAR_PAIRING_MODE:
            prompt_id = AUD_ID_NUM_8;
            break;

        case SPEAKER_PROMPT_BT_ENTER_PAIRING_MODE:
            prompt_id = AUD_ID_BT_PAIRING;
            break;

        case SPEAKER_PROMPT_AIRPLAY_PAIRING:
            prompt_id = AUD_ID_NUM_6;
            break;

        case SPEAKER_PROMPT_CLEAR_WIFI_NV_RECORD:
            prompt_id = AUD_ID_NUM_7;
            break;

        case SPEAKER_PROMPT_SDK_VERSION:
            prompt_id = AUD_ID_NUM_1;
            break;
        case SPEAKER_PROMPT_WT_BUILD_CB:
            if (reason_code == 0xFF)
            {
                prompt_id = AUD_ID_WT_ERROR;
            }else{
                prompt_id = AUD_ID_WT_FIND_DIVICE;
            }
            break;
        case SPEAKER_PROMPT_A2DP_CONNECTE:
            prompt_id = AUD_ID_BT_CONNECTED;
            break;
        case SPEAKER_PROMPT_A2DP_DISCONNECTE:
            prompt_id = AUD_ID_BT_DIS_CONNECT;
            break;
        default:
            break;
    }

    if (prompt_id != AUD_ID_INVALID)
    {
        LOG_I("AUD_ID=%d", prompt_id);
#ifdef MEDIA_PLAYER_SUPPORT
#ifdef BLE_BIS_TRAN_SRC_PALY_PROMPT
        if (soundGetCurrMode() == MODE_BIS && soundGetCurrBisRole() == BIS_ROLE_SRCE)
        {
            extern uint8_t app_bis_tran_src_play_prompt(uint8_t prompt_id);
            app_bis_tran_src_play_prompt(prompt_id);
        } else
#endif
        {
            //audio_player_play_prompt(prompt_id, 0);
        }
#endif
    }
}
