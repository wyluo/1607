/***************************************************************************
*
*Copyright 2025-2030 BES.
*All rights reserved. All unpublished rights reserved.
*
*No part of this work may be used or reproduced in any form or by any
*means, or stored in a database or retrieval system, without prior written
*permission of BES.
*
*Use of this work is governed by a license granted by BES.
*This work contains confidential and proprietary information of
*BES. which is protected by copyright, trade secret,
*trademark and other intellectual property rights.
*
****************************************************************************/


/*****************************header include********************************/
#include "cmsis.h"
#include "app_key.h"
#include "gsound_dbg.h"
#include "gsound_target.h"
#include "gsound_custom_actions.h"
#include "ai_thread.h"
#include "ai_manager.h"
#include "gsound_custom.h"
#include "gsound_custom_bt.h"
#include "gsound_target_ohd.h"
#include "gsound_custom_service.h"
#include "audio_player_adapter.h"
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "bts_tws_api.h"
#endif

/*********************external function declearation************************/

/************************private macro defination***************************/

/************************private type defination****************************/

/************************extern function declearation***********************/

/**********************private function declearation************************/

/************************private variable defination************************/
static bool isEnabled = false;
static const GSoundActionInterface *actionInterface;
static gsound_custom_user_callback_t userCallback = {NULL};

/****************************function defination****************************/
/**
 * @brief store the actions interface comes from libgsound
 * 
 * @param handlers pointer of actions handler
 */
void gsound_custom_actions_store_lib_interface(const GSoundActionInterface *handlers)
{
    actionInterface = handlers;
}

static void _push_action_event(GSoundActionMask action)
{
    actionInterface->gsound_action_on_event(action, NULL);
}

/**
 * @brief handle the gsound action key
 * 
 * @param action key status, @see GSoundActionMask
 */
void gsound_custom_key_event_handler(GSoundActionMask action)
{
    if (actionInterface)
    {
        _push_action_event(action);
    }
    else
    {
        GLOG_I("%s interface is invalid!!", __func__);
    }
}

void gsound_custom_register_user_callback(gsound_custom_user_callback_t *func)
{
    if (func)
    {
        userCallback = *func;
    }
}

void gsound_custom_update_conn_state(bool isConnected)
{
    if (userCallback.connHandler)
    {
        userCallback.connHandler(isConnected);
    }
}

void gsound_custom_update_enable_state(bool enabled, uint8_t *addr)
{
    if (userCallback.stateHandler)
    {
        if ((isEnabled && !enabled) || enabled) {
            userCallback.stateHandler(enabled, addr);
        }
    }
    isEnabled = enabled;
}

GSoundOhdState gsound_custom_get_ohd_state(void)
{
    if (userCallback.ohdHandler)
    {
        return userCallback.ohdHandler();
    }
    else
    {
        return OHD_UNKNOWN;
    }
}

void gsound_custom_update_ohd_state(GSoundOhdState ohd_status)
{
    GSoundTargetUpdateOhdState(ohd_status);
}

/**
 * @brief send unhandled key event back to BES plateform
 *
 */
void gsound_custom_actions_rejected_handle(GSoundActionMask rejected_action)
{
    if (userCallback.actionsHandler)
    {
        userCallback.actionsHandler(rejected_action);
    }
}

uint32_t gsound_custom_get_model_id(void)
{
    if (userCallback.getModelIdHandler)
    {
        return userCallback.getModelIdHandler();
    }
    else
    {
        return 0;
    }
}

const char *gsound_custom_get_build_id(void)
{
    return GSOUND_BUILD_ID;
}

void gsound_custom_audio_out_event_handler(GSoundTargetAudioOutClip clip)
{
    if (userCallback.audioHandler)
    {
        userCallback.audioHandler(clip);
    }
    else
    {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        if (BT_IBRT_SLAVE == bts_core_get_ui_role())
        {
            GLOG_I("slave not play the clip.");
            return;
        }
#endif

        switch (clip)
        {
            case GSOUND_AUDIO_OUT_CLIP_REMOTE_MIC_OPEN:
            case GSOUND_AUDIO_OUT_CLIP_PREPARE_MIC_OPEN:
                audio_player_play_prompt(AUDIO_ID_BT_GSOUND_MIC_OPEN, 0);
                break;

            case GSOUND_AUDIO_OUT_CLIP_REMOTE_MIC_CLOSE:
            case GSOUND_AUDIO_OUT_CLIP_PTT_MIC_CLOSE:
                audio_player_play_prompt(AUDIO_ID_BT_GSOUND_MIC_CLOSE, 0);
                break;

            case GSOUND_AUDIO_OUT_CLIP_GSOUND_NC:
                audio_player_play_prompt(AUDIO_ID_BT_GSOUND_NC, 0);
                break;

            default:
                GLOG_I("Unsupported clip %d", clip);
                break;
        }
    }
}

void gsound_custom_get_fw_version(char *version, uint32_t len)
{
    uint8_t rev0 = 0, rev1 = 0, rev2 = 0;
    if (userCallback.getVersionHandler) {
        userCallback.getVersionHandler(&rev0, &rev1, &rev2);
    } else {
        rev2 = 1;
    }

    if (version && len)
    {
        snprintf(version, len, "%d.%d.%d", rev0, rev1, rev2);
    }
}

bool gsound_custom_check_if_enable(void)
{
    if (userCallback.getFlagHandler)
    {
        return userCallback.getFlagHandler();
    }
    else
    {
        return true;
    }
}

void gsound_custom_update_audio_state(gsound_audio_state_e state)
{
    if (userCallback.audStateHandler)
    {
        userCallback.audStateHandler(state);
    }
}

void gsound_custom_enable(bool enable)
{
    gsound_service_enable_switch(enable);
}

bool gsound_custom_check_if_enable_detection(void)
{
    bool ret = true;
    if (userCallback.allowDetHandler)
    {
        ret = userCallback.allowDetHandler();
    }
    return ret;
}

bool gsound_custom_check_if_device_connected(uint8_t *addr)
{
    bool ret = false;
    if (!addr) {
        GLOG_E("%s addr is invalid!!", __func__);
        return ret;
    }

    if (gsound_is_service_enabled() &&
        gsound_bt_is_channel_connected(GSOUND_CHANNEL_CONTROL) &&
        !memcmp(gsound_get_connected_bd_addr(), addr, sizeof(bt_bdaddr_t))) {
        ret = true;
    }

    return ret;
}
