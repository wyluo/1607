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
#include "app_audio_focus_stack.h"
#include "app_audio_focus_control.h"
#include "btapp.h"
#include "bthost_logger.h"

static custom_allow_focus_switch allow_switch_focus = NULL;
/**
 * The audio focus control is responsible for manage audio focus.
 * Current default policy (subject to change)
 * 1)
*/
typedef struct
{
    // Extend for current audio source

    audio_focus_stack_t* focus_stack;
}audio_focus_ctrol_t;

static audio_focus_ctrol_t audio_focus_ctrl;
static audio_focus_empty_search_stream af_empty_saerch_stream = NULL;
static uint16_t stack_offset = 0;
//(M,L,G)->(music,live,game)   (I,O,C)->(incoming,outgoing,callactive)
static bool multipoint_result_table[AUDIO_STATUS_DEVICE_MAX][AUDIO_STATUS_DEVICE_MAX] = {
    //idle  A2DP(M,P,G)          CIS(M,P,G)           HFP(I,O,C)          CIS(I,O,C)           BIS    LINEIN
    {false, true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true}, //IDLE
    {false, false, false, false, false, false, false, true,  true,  true,  true,  true,  true,  false, false},//A2DP_MUSIC
    {false, false, false, false, false, false, false, true,  true,  true,  true,  true,  true,  false, false},//A2DP_PROMPT
    {false, false, false, false, false, false, false, true,  true,  true,  true,  true,  true,  false, false},//A2DP_GAME
    {false, false, false, false, false, false, false, true,  true,  true,  true,  true,  true,  false, false},//CIS_MUISC
    {false, false, false, false, false, false, false, true,  true,  true,  true,  true,  true,  false, false},//CIS_PROMPT
    {false, false, false, false, false, false, false, true,  true,  true,  true,  true,  true,  false, false},//CIS_GAME
    {false, false, false, false, false, false, false, false, false, false, false, false, false, false, false},//HFP_INCOMING
    {false, false, false, false, false, false, false, false, false, false, false, false, false, false, false},//HFP_OUTGOING
    {false, false, false, false, false, false, false, false, false, false, false, false, false, false, false},//HFP_CALL
    {false, false, false, false, false, false, false, false, false, false, false, false, false, false, false},//CIS_INCOMING
    {false, false, false, false, false, false, false, false, false, false, false, false, false, false, false},//CIS_OUTGOING
    {false, false, false, false, false, false, false, false, false, false, false, false, false, false, false},//CIS_CALLING
    {true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true},//BIS_MUSIC
    {false, false, false, false, false, false, false, false, false, false, true,  true,  true,  false, false},//LINEIN
};

static bool multi_btble_config[AUDIO_STREAM_TYPE_MAX][AUDIO_STREAM_TYPE_MAX] = {
    //A2DP    SCO    CIS    BIS    LINEIN
    {true,    true,  true,  false, true},           //A2DP
    {true,    true,  true,  false, true},           //SCO
    {true,    true,  true,  false, true},           //CIS
    {false,   false, false, false, true},           //BIS
    {true,    true,  true,  true,  true},           //LINEIN
};

void app_audio_set_multipoint_result_table(uint8_t curr, uint8_t next, bool preempt)
{
    multipoint_result_table[curr][next] = preempt;
}

bool app_audio_get_multipoint_result_table(uint8_t curr, uint8_t next)
{
    return multipoint_result_table[curr][next];
}

bool app_audio_get_stream_coexist_table(uint8_t line, uint8_t column)
{
    return multi_btble_config[line][column];
}

void app_audio_set_stream_coexist_table(uint8_t line, uint8_t column, bool coexist)
{
    multi_btble_config[line][column] = coexist;
}

void app_audio_music_preempt_mode_set(bool preempt)
{
    for(uint8_t line = AUDIO_STATUS_DEVICE_A2DP_MUSIC; line <= AUDIO_STATUS_DEVICE_CIS_GAME; line++)
    {
        for(uint8_t column = AUDIO_STATUS_DEVICE_A2DP_MUSIC; column <= AUDIO_STATUS_DEVICE_CIS_GAME; column++)
        {
            multipoint_result_table[line][column] = preempt;
        }
    }
}

void app_audio_call_preempt_mode_set(bool preempt)
{
    for(uint8_t line = AUDIO_STATUS_DEVICE_HFP_INCOMING; line <= AUDIO_STATUS_DEVICE_CIS_CALL; line++)
    {
        for(uint8_t column = AUDIO_STATUS_DEVICE_HFP_INCOMING; column <= AUDIO_STATUS_DEVICE_CIS_CALL; column++)
        {
            multipoint_result_table[line][column] = preempt;
        }
    }
}
const char* app_audio_focus_change_to_string(int focus)
{
    switch(focus)
    {
        case AUDIOFOCUS_NONE:
            return "NONE";
        case AUDIOFOCUS_GAIN:
            return "GAIN";
        case AUDIOFOCUS_GAIN_TRANSIENT:
            return "GAIN_TRANSIENT";
        case AUDIOFOCUS_LOSS:
            return "LOSS";
        case AUDIOFOCUS_LOSS_TRANSIENT:
            return "LOSS_TRANSIENT";
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            return "LOSS_TRANSIENT_CAN_DUCK";
        default:
            return "[invalid focus change]";
    }
}

const char* app_audio_media_type_to_string(AUDIO_USAGE_TYPE_E media_type)
{
    switch(media_type)
    {
        case USAGE_UNKNOWN:
             return "UNKNOWN";
        case USAGE_MEDIA:
             return "MEDIA";
        case USAGE_AI_VOICE:
             return "AI_VOICE";
        case USAGE_CALL:
             return "CALL";
        case USAGE_RINGTONE:
            return "RINGTONE";
        case USAGE_FLEXIBLE:
            return "FLEXIBLE";
        default:
            return "INVALID TYPE";
    }
}

const char* app_audio_audio_type_to_string(uint8_t audio_type)
{
    switch(audio_type)
    {
        case AUDIO_TYPE_BT:
            return "BT_AUDIO";
        case AUDIO_TYPE_LE_AUDIO:
            return "LE_AUDIO";
        default:
            return "INVALID AUD TYPE";
    }
}

audio_focus_ctrol_t* app_audio_get_audio_focus_ctrl()
{
    return &audio_focus_ctrl;
}

void app_af_empty_search_init(audio_focus_empty_search_stream af_search_valid_stream)
{
    af_empty_saerch_stream = af_search_valid_stream;
}

void app_audio_focus_init()
{
    if (audio_focus_ctrl.focus_stack == NULL)
    {
        audio_focus_ctrl.focus_stack = app_audio_focus_stack_new();
    }
}

static bool app_audio_print_focus_stack_trace(void *data,void* ctx)
{
    POSSIBLY_UNUSED audio_focus_req_info_t* stack_node = (audio_focus_req_info_t*)data;

    DEBUG_INFO(1,"focus stack device_id :%d addr: %02x:%02x:*:*:*:%02x",stack_node->device_info.device_idx,
        stack_node->device_info.device_addr.address[0], stack_node->device_info.device_addr.address[1],
        stack_node->device_info.device_addr.address[5]);
    DEBUG_INFO(1,"focus stack audio type:%s",app_audio_audio_type_to_string(stack_node->device_info.audio_type));
    DEBUG_INFO(1,"focus stack request type:%d",stack_node->device_info.focus_request_type);
    DEBUG_INFO(1,"focus stack media type:%s",app_audio_media_type_to_string(stack_node->device_info.stream_type));

    return true;
}

void app_audio_dump_foucs_stack(audio_focus_stack_t* af_stack)
{
    DEBUG_INFO(1,"print focus stack start:size = %d",app_audio_focus_stack_length(af_stack));
    app_audio_focus_stack_foreach(af_stack,app_audio_print_focus_stack_trace,NULL);
    DEBUG_INFO(0,"print focus stack end");
}

AUDIO_STREAM_TYPE app_audio_get_stream_type_by_event(AUDIO_STATUS_DEVICE_EVNET stream_event)
{
    AUDIO_STREAM_TYPE stream = AUDIO_STREAM_TYPE_MAX;
    switch(stream_event)
    {
        case AUDIO_STATUS_DEVICE_A2DP_MUSIC:
        case AUDIO_STATUS_DEVICE_A2DP_PROMPT:
        case AUDIO_STATUS_DEVICE_A2DP_GAME:
            stream = AUDIO_STREAM_A2DP;
        break;
        case AUDIO_STATUS_DEVICE_HFP_INCOMING:
        case AUDIO_STATUS_DEVICE_HFP_OUTGOING:
        case AUDIO_STATUS_DEVICE_HFP_CALL:
            stream = AUDIO_STREAM_SCO;
        break;
        case AUDIO_STATUS_DEVICE_CIS_MUSIC:
        case AUDIO_STATUS_DEVICE_CIS_PROMPT:
        case AUDIO_STATUS_DEVICE_CIS_GAME:
        case AUDIO_STATUS_DEVICE_CIS_INCOMING:
        case AUDIO_STATUS_DEVICE_CIS_OUTGOING:
        case AUDIO_STATUS_DEVICE_CIS_CALL:
            stream = AUDIO_STREAM_CIS;
        break;
        case AUDIO_STATUS_DEVICE_BIS_MUSIC:
            stream = AUDIO_STREAM_BIS;
        break;
        case AUDIO_STATUS_DEVICE_LINEIN:
            stream = AUDIO_STREAM_LINEIN;
        break;
        default:
            stream = AUDIO_STREAM_TYPE_MAX;
        break;
    }
    return stream;
}

static void app_audio_notify_loser_focus_loss(audio_focus_req_info_t* last_request_info, audio_focus_req_info_t* curr_request_info)
{
#if defined(BT_BLEAUDIO_COEXIST)
    AUDIO_STREAM_TYPE curr_stream = app_audio_get_stream_type_by_event(curr_request_info->device_info.stream_event);
    AUDIO_STREAM_TYPE lost_stream = app_audio_get_stream_type_by_event(last_request_info->device_info.stream_event);
    bool coexist = app_audio_get_stream_coexist_table(curr_stream, lost_stream);
    if(last_request_info->device_info.stream_type == curr_request_info->device_info.stream_type &&
       last_request_info->device_info.device_idx == curr_request_info->device_info.device_idx &&
       last_request_info->device_info.audio_type == curr_request_info->device_info.audio_type)
    {
        DEBUG_INFO(0,"request equal current exit!");
        return;
    }
    //coexist mean transient loss,it can resume when another abandon
    //no coexist mean loss forever,because some case it can't resume,such as cis disconnected,wechat sco disconnected...
    //no coexist in some case,when certain conditions are met,such as hfp call/callsetup active and focus is empty,it can resume.
    if(coexist)
    {
        if(curr_request_info->device_info.focus_request_type == AUDIOFOCUS_GAIN_TRANSIENT_MAY_DUCK)
        {
            last_request_info->focus_changed_listener(
                last_request_info->device_info.device_idx,last_request_info->device_info.stream_type,AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK);
        }
        else
        {
            last_request_info->focus_changed_listener(
                    last_request_info->device_info.device_idx,last_request_info->device_info.stream_type,AUDIOFOCUS_LOSS_TRANSIENT);
        }
    }
    else
    {
        if(curr_request_info->device_info.focus_request_type == AUDIOFOCUS_GAIN_TRANSIENT_MAY_DUCK)
        {
            last_request_info->focus_changed_listener(
                last_request_info->device_info.device_idx,last_request_info->device_info.stream_type,AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK);
        }
        else
        {
            last_request_info->focus_changed_listener(
                    last_request_info->device_info.device_idx,last_request_info->device_info.stream_type,AUDIOFOCUS_LOSS_TRANSIENT);
        }
    }
    DEBUG_INFO(2,"%s,coexist:%d", __func__, coexist);
#else
    if(curr_request_info->device_info.focus_request_type == AUDIOFOCUS_GAIN)
    {
        last_request_info->focus_changed_listener(
            last_request_info->device_info.device_idx,last_request_info->device_info.stream_type,AUDIOFOCUS_LOSS);
    }
    else if(curr_request_info->device_info.focus_request_type == AUDIOFOCUS_GAIN_TRANSIENT)
    {
        last_request_info->focus_changed_listener(
            last_request_info->device_info.device_idx,last_request_info->device_info.stream_type,AUDIOFOCUS_LOSS_TRANSIENT);
    }
    else if(curr_request_info->device_info.focus_request_type == AUDIOFOCUS_GAIN_TRANSIENT_MAY_DUCK)
    {
        last_request_info->focus_changed_listener(
            last_request_info->device_info.device_idx,last_request_info->device_info.stream_type,AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK);
    }
#endif
}

audio_focus_req_info_t* app_audio_get_curr_audio_focus()
{
    audio_focus_req_info_t* curr_focus_info = NULL;

    if(!app_audio_focus_stack_empty(audio_focus_ctrl.focus_stack))
    {
        curr_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    }

    return curr_focus_info;
}

static bool app_audio_focus_req_client_already_on_top(audio_focus_stack_t* af_stack,audio_focus_req_info_t* req_focus_info)
{
    audio_focus_req_info_t* top_focus = app_audio_focus_stack_top(af_stack);

    if((top_focus->device_info.device_idx == req_focus_info->device_info.device_idx)
        && (req_focus_info->device_info.audio_type == top_focus->device_info.audio_type)
        && (top_focus->device_info.stream_type == req_focus_info->device_info.stream_type))
    {
        return true;
    }
    else
    {
        return false;
    }
}

static int app_audio_push_below_locked_focus_owners(audio_focus_req_info_t* requester)
{
    bool result = false;
    if ((requester->device_info.audio_type != AUDIO_TYPE_BT) && (requester->device_info.audio_type != AUDIO_TYPE_LE_AUDIO))
    {
        ASSERT(0,"insert audio type incorret:%d",requester->device_info.audio_type);
    }

    if (requester->device_info.stream_type >= USAGE_MAX)
    {
        ASSERT(0,"insert audio useage incorret:%d",requester->device_info.stream_type);
    }
    DEBUG_INFO(3,"audio_focus_ctrl:insert %d-d(%d)-%d below the top focus.",requester->device_info.audio_type,requester->device_info.device_idx,requester->device_info.stream_type);
    app_audio_dump_foucs_stack(audio_focus_ctrl.focus_stack);
    result = app_audio_focus_stack_insert_after_top(audio_focus_ctrl.focus_stack,requester);
    app_audio_dump_foucs_stack(audio_focus_ctrl.focus_stack);

    return result;
}

static bool app_audio_remove_focus_from_stack(void* focus_iter,void* tgt_focus)
{
    audio_focus_req_info_t* focus_info_iter = (audio_focus_req_info_t*)focus_iter;
    audio_focus_req_info_t* focus_info_tgt = (audio_focus_req_info_t*)tgt_focus;

    if((focus_info_iter->device_info.device_idx == focus_info_tgt->device_info.device_idx)
        && (focus_info_iter->device_info.audio_type == focus_info_tgt->device_info.audio_type)
        && (focus_info_iter->device_info.stream_type == focus_info_tgt->device_info.stream_type))
    {
        DEBUG_INFO(3,"audio_focus_ctrl:remove %s-d%d-%s from focus stack",
            app_audio_audio_type_to_string(focus_info_iter->device_info.audio_type),
            focus_info_iter->device_info.device_idx,app_audio_media_type_to_string(focus_info_iter->device_info.stream_type));
        app_audio_focus_stack_remove(audio_focus_ctrl.focus_stack,focus_info_iter);
        return true;
    }

    return false;
}
int app_audio_switch_focus_requset(audio_focus_req_info_t* requester)
{
    audio_focus_req_info_t* top_focus_info = NULL;
    int audio_focus = AUDIOFOCUS_REQUEST_FAILED;
    DEBUG_INFO(4,"audio_focus_switch:cli(%s-d%d-%s), req focus ",app_audio_audio_type_to_string(requester->device_info.audio_type),
        requester->device_info.device_idx,app_audio_media_type_to_string(requester->device_info.stream_type));
    top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    if(top_focus_info != NULL)
    {
        if((top_focus_info->device_info.stream_type == USAGE_CALL) && (requester->device_info.stream_type == USAGE_CALL))
        {
            app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,requester);
            app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);
            app_audio_notify_loser_focus_loss(top_focus_info,requester);
            audio_focus = AUDIOFOCUS_REQUEST_GRANTED;
        }
    }
    
    app_audio_dump_foucs_stack(audio_focus_ctrl.focus_stack);
    return audio_focus;
}

/*
static void app_af_answer_call_adjust_stack(audio_focus_req_info_t* top_focus, audio_focus_req_info_t* request_focus)
{
    app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,request_focus);
    app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,request_focus);
    app_audio_notify_loser_focus_loss(top_focus,request_focus);
}
*/

int app_audio_focus_get_loss_type_by_request_type(uint8_t focus_request_type)
{
    int audio_focus_change = AUDIOFOCUS_LOSS;

    switch (focus_request_type)
    {
        case AUDIOFOCUS_GAIN:
            audio_focus_change = AUDIOFOCUS_LOSS;
            break;
        case AUDIOFOCUS_GAIN_TRANSIENT:
            audio_focus_change = AUDIOFOCUS_LOSS_TRANSIENT;
            break;
        case AUDIOFOCUS_GAIN_TRANSIENT_MAY_DUCK:
            audio_focus_change = AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK;
            break;
        default:
            DEBUG_INFO(0, "focus_request_type invalid %d", focus_request_type);
            break;
    }

    return audio_focus_change;
}

int app_audio_ble_update_focus(audio_focus_req_info_t* updated_focus)
{
    audio_focus_req_info_t* top_focus_info = NULL;
    audio_focus_req_info_t* first_focus_info = NULL;    // The focus under top
    size_t focus_stack_length = 0;

    top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    if(top_focus_info == NULL)
    {
        DEBUG_INFO(0, "audio_focus_ctrl: top_focus_info is null");
        return AUDIOFOCUS_NO_CHANGE;
    }

    focus_stack_length = app_audio_focus_stack_length(audio_focus_ctrl.focus_stack);

    if (focus_stack_length == 1)
    {
        if (memcmp((uint8_t *)&updated_focus->device_info.device_addr, (void *)&top_focus_info->device_info.device_addr, sizeof(bt_bdaddr_t)) == 0
            && updated_focus->device_info.device_idx == top_focus_info->device_info.device_idx
            && updated_focus->device_info.audio_type == top_focus_info->device_info.audio_type)
        {
            if (updated_focus->device_info.stream_type == top_focus_info->device_info.stream_type)
            {
                DEBUG_INFO(0, "top is target && stream_type no change");
                return AUDIOFOCUS_NO_CHANGE;
            }
            DEBUG_INFO(0, "top is target && only one focus in stack");
            top_focus_info->ext_policy = updated_focus->ext_policy;
            top_focus_info->focus_changed_listener = updated_focus->focus_changed_listener;
            top_focus_info->device_info.stream_type = updated_focus->device_info.stream_type;
            return AUDIOFOCUS_ONLY_REPLACE;
        }
        return AUDIOFOCUS_NO_CHANGE;
    }
    else
    {
        first_focus_info = app_audio_focus_ctrl_stack_find_specific_focus(1);

        if (memcmp((uint8_t *)&updated_focus->device_info.device_addr, (void *)&top_focus_info->device_info.device_addr, sizeof(bt_bdaddr_t)) == 0
            && updated_focus->device_info.device_idx == top_focus_info->device_info.device_idx
            && updated_focus->device_info.audio_type == top_focus_info->device_info.audio_type)         // top is target
        {
            if (top_focus_info->device_info.stream_type == updated_focus->device_info.stream_type)
            {
                DEBUG_INFO(0, "top is target && stream_type no change 01");
                return AUDIOFOCUS_NO_CHANGE;
            }
            // Perhaps updated context type has a lower priority compared to before
#if defined(BT_BLEAUDIO_COEXIST)
            bool result = app_audio_get_multipoint_result_table(updated_focus->device_info.stream_event, first_focus_info->device_info.stream_event);
            if (!result)
            {
                //update focus is top focus and not allow frist to preempt
                DEBUG_INFO(0, "top is target && req foc sucess, Replace Only");
                top_focus_info->ext_policy = updated_focus->ext_policy;
                top_focus_info->focus_changed_listener = updated_focus->focus_changed_listener;
                top_focus_info->device_info.stream_type = updated_focus->device_info.stream_type;
                return AUDIOFOCUS_ONLY_REPLACE;
            }
#else
            int ext_policy_ret = updated_focus->ext_policy(&updated_focus->device_info, &first_focus_info->device_info);
            if(ext_policy_ret != AUDIOFOCUS_REQUEST_GRANTED)
            {
                //update focus is top focus and not allow frist to preempt
                DEBUG_INFO(0, "top is target && req foc sucess, Replace Only");
                top_focus_info->ext_policy = updated_focus->ext_policy;
                top_focus_info->focus_changed_listener = updated_focus->focus_changed_listener;
                top_focus_info->device_info.stream_type = updated_focus->device_info.stream_type;
                return AUDIOFOCUS_ONLY_REPLACE;
            }
#endif
            else
            {
                //update is top focus and preempt by frist below
                DEBUG_INFO(0, "UPDATE_DOWNGRADE");
                return AUDIOFOCUS_UPDATE_DOWNGRADE;
            }
        }
        else if (memcmp((uint8_t *)&updated_focus->device_info.device_addr, (void *)&first_focus_info->device_info.device_addr, sizeof(bt_bdaddr_t)) == 0
                && updated_focus->device_info.device_idx == first_focus_info->device_info.device_idx
                && updated_focus->device_info.audio_type == first_focus_info->device_info.audio_type)
        {
            DEBUG_INFO(0, "First is target");
            if (updated_focus->device_info.stream_type == first_focus_info->device_info.stream_type)
            {
                DEBUG_INFO(0, "top is target && stream_type no change 02");
                return AUDIOFOCUS_NO_CHANGE;
            }
#if defined(BT_BLEAUDIO_COEXIST)
            bool result = app_audio_get_multipoint_result_table(top_focus_info->device_info.stream_event, updated_focus->device_info.stream_event);
            if (!result)
            {
                DEBUG_INFO(0, "UPDATE_UPGRADE");
                return AUDIOFOCUS_UPDATE_UPGRADE;
            }
#else
            int ext_policy_ret = top_focus_info->ext_policy(&top_focus_info->device_info, &updated_focus->device_info);
            if(ext_policy_ret == AUDIOFOCUS_REQUEST_GRANTED)
            {
                DEBUG_INFO(0, "UPDATE_UPGRADE");
                return AUDIOFOCUS_UPDATE_UPGRADE;
            }
#endif
            else
            {
                DEBUG_INFO(0, "First is target && req foc fail, Replace Only");
                first_focus_info->ext_policy = updated_focus->ext_policy;
                first_focus_info->focus_changed_listener = updated_focus->focus_changed_listener;
                first_focus_info->device_info.stream_type = updated_focus->device_info.stream_type;
                return AUDIOFOCUS_ONLY_REPLACE;
            }
        }
        else
        {
            DEBUG_INFO(0, "cant find updated focus in stack");
            return AUDIOFOCUS_NO_CHANGE;
        }
    }
    return AUDIOFOCUS_NO_CHANGE;
}

void app_remove_media_foucus_device_idx(uint8_t device_id)
{
    audio_focus_req_info_t request_info;
    memset(&request_info, 0 ,sizeof(audio_focus_req_info_t));

    request_info.device_info.device_idx = device_id;
    request_info.device_info.audio_type = AUDIO_TYPE_BT;
    request_info.device_info.stream_type = USAGE_MEDIA;

    app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,&request_info);
}

int app_audio_request_focus(audio_focus_req_info_t* requester)
{
    audio_focus_req_info_t* top_focus_info = NULL;
    int ext_policy_result = AUDIOFOCUS_REQUEST_FAILED;
    DEBUG_INFO(4,"audio_focus_ctrl:cli(%s-d%d-%s), req focus ",app_audio_audio_type_to_string(requester->device_info.audio_type),
          requester->device_info.device_idx,app_audio_media_type_to_string(requester->device_info.stream_type));
    //DUMP8_I("%02x ",requester->device_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);

    if (app_audio_focus_stack_length(audio_focus_ctrl.focus_stack) > MAX_AUDIO_FOCUS_STACK_SIZE)
    {
        DEBUG_INFO(0, "Max AudioFocus stack size reached, failing requestAudioFocus");
        return AUDIOFOCUS_REQUEST_FAILED;
    }

    if(app_audio_focus_stack_empty(audio_focus_ctrl.focus_stack))
    {
        app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);

        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    if (app_audio_focus_req_client_already_on_top(audio_focus_ctrl.focus_stack,requester))
    {
        //maybe stream event changed in diffrent state sunch as incoming->outgoing->call,sco or cis always connected.
        //maybe in some case,phone's behavior not convergence,it need update stream event.
        if(!top_focus_info->device_info.disallow_abandon && app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status)
        {
            if(app_find_media_foucus_device_idx(audio_focus_ctrl.focus_stack,top_focus_info->device_info.device_idx))
            {
                DEBUG_INFO(0, "audio_focus_ctrl:remove %d media focus",top_focus_info->device_info.device_idx);
                app_remove_media_foucus_device_idx(top_focus_info->device_info.device_idx);
            }
        }
        top_focus_info->device_info.stream_event = requester->device_info.stream_event;
        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    // if current requster is already in stack and not on the stack top, return delay
    // such as A play music,then pause by B call,the A start a2dp as media,A cant abandon by this media.
    if(app_audio_focus_find_foucus(audio_focus_ctrl.focus_stack,requester))
    {
        if(top_focus_info->device_info.stream_type == USAGE_CALL && requester->device_info.stream_type == USAGE_MEDIA)
        {
            return AUDIOFOCUS_REQUEST_DELAYED;
        }
        DEBUG_INFO(1, "audio_focus_ctrl:remove %d and push it again",requester->device_info.stream_type);
        app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,requester);
    }
    DEBUG_INFO(3,"audio_focus_ctrl:curr audio:%s-d%d-%s",
        app_audio_audio_type_to_string(top_focus_info->device_info.audio_type),
        top_focus_info->device_info.device_idx,app_audio_media_type_to_string(top_focus_info->device_info.stream_type));

    if (memcmp((uint8_t *)&requester->device_info.device_addr, (void *)&top_focus_info->device_info.device_addr, sizeof(bt_bdaddr_t)) == 0
    && requester->device_info.device_idx == top_focus_info->device_info.device_idx
    && requester->device_info.audio_type == top_focus_info->device_info.audio_type)
    {
        if (app_audio_focus_ctrl_stack_length() > 1 && app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status)
        {
            DEBUG_INFO(0,"audio_config: allowed delay to abadnon a2dp focus");
            if (requester->device_info.stream_type == USAGE_CALL)
            {
                requester->device_info.disallow_abandon = true;
                //dont abandon focus when request is call，it should resume itself frist。
                app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);
                // notify last audio source loss audio focus
                app_audio_notify_loser_focus_loss(top_focus_info,requester);
                DEBUG_INFO(0,"Music to call dont abandon music");
                return AUDIOFOCUS_REQUEST_GRANTED;
            }
        }
        if (top_focus_info->device_info.audio_type == AUDIO_TYPE_LE_AUDIO &&
            top_focus_info->device_info.stream_type == USAGE_MEDIA &&
            requester->device_info.stream_type == USAGE_RINGTONE)
        {
            // To stop music immediately
            ext_policy_result = AUDIOFOCUS_REQUEST_GRANTED;
            goto handle_result;
        }
        if(top_focus_info->device_info.stream_type == USAGE_RINGTONE)
        {
            app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);
            // notify last audio source loss audio focus
            app_audio_notify_loser_focus_loss(top_focus_info,requester);
        }
        else
        {
            if(top_focus_info->device_info.audio_type == AUDIO_TYPE_BT)
            {
                //pc start sco but a2dp not suspend.
                top_focus_info->focus_changed_listener(top_focus_info->device_info.device_idx, top_focus_info->device_info.stream_type, AUDIOFOCUS_LOSS_TRANSIENT);
            }
            top_focus_info->ext_policy = requester->ext_policy;
            top_focus_info->focus_changed_listener = requester->focus_changed_listener;
            top_focus_info->device_info.stream_type = requester->device_info.stream_type;
            top_focus_info->device_info.stream_event = requester->device_info.stream_event;
        }
        return AUDIOFOCUS_REQUEST_GRANTED;
    }
    if(top_focus_info->device_info.stream_type == USAGE_BIS)
    {
        if(requester->device_info.stream_type == USAGE_CALL)
        {
            ext_policy_result = AUDIOFOCUS_REQUEST_GRANTED;
        }
        else
        {
            ext_policy_result = AUDIOFOCUS_REQUEST_FAILED;
        }
        goto handle_result;
    }
    if(requester->device_info.stream_type == USAGE_BIS)
    {
        if(top_focus_info->device_info.stream_type == USAGE_CALL)
        {
            ext_policy_result = AUDIOFOCUS_REQUEST_DELAYED;
        }
        else
        {
            ext_policy_result = AUDIOFOCUS_REQUEST_GRANTED;
        }
        goto handle_result;
    }
#if defined(BT_BLEAUDIO_COEXIST)
    if(top_focus_info->device_info.stream_type == USAGE_CALL && requester->device_info.stream_type == USAGE_RINGTONE &&
       top_focus_info->device_info.audio_type == requester->device_info.audio_type &&
       top_focus_info->device_info.device_idx == requester->device_info.device_idx)
    {
        DEBUG_INFO(0,"audio_focus_ctrl:phone wrong aleart!");
        return AUDIOFOCUS_REQUEST_FAILED;
    }

    if(top_focus_info->device_info.device_idx == requester->device_info.device_idx &&
       top_focus_info->device_info.audio_type == requester->device_info.audio_type)
    {
        top_focus_info->device_info.stream_event = requester->device_info.stream_event;
        top_focus_info->device_info.stream_type = requester->device_info.stream_type;
        top_focus_info->ext_policy = requester->ext_policy;
        top_focus_info->focus_changed_listener = requester->focus_changed_listener;
        DEBUG_INFO(1,"audio_focus_ctrl:curr focus replaced:%d",requester->device_info.stream_type);
        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    if(app_audio_get_multipoint_result_table(top_focus_info->device_info.stream_event, requester->device_info.stream_event))
    {
        ext_policy_result = AUDIOFOCUS_REQUEST_GRANTED;
    }
    else
    {
        AUDIO_STREAM_TYPE curr_stream = app_audio_get_stream_type_by_event(top_focus_info->device_info.stream_event);
        AUDIO_STREAM_TYPE lost_stream = app_audio_get_stream_type_by_event(requester->device_info.stream_event);
        bool coexist = app_audio_get_stream_coexist_table(curr_stream, lost_stream);
        if(coexist)
        {
            app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,requester);
            app_audio_push_below_locked_focus_owners(requester);
            return AUDIOFOCUS_REQUEST_DELAYED;
        }
        else
        {
            return AUDIOFOCUS_REQUEST_FAILED;
        }
    }
#else
    if((top_focus_info->device_info.stream_type == USAGE_CALL || top_focus_info->device_info.stream_type == USAGE_RINGTONE) &&
        requester->device_info.stream_type == USAGE_RINGTONE)
    {
        app_audio_push_below_locked_focus_owners(requester);
        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    if(top_focus_info->ext_policy)
    {
        ext_policy_result = top_focus_info->ext_policy(&top_focus_info->device_info, &requester->device_info);
    }
    // focus requester might already be somewhere below in the stack, remove it
#endif
handle_result:
    app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,requester);

    // push focus requester at the top of the audio focus stack
    if(ext_policy_result == AUDIOFOCUS_REQUEST_GRANTED)
    {
        if (allow_switch_focus)
        {
            if(!allow_switch_focus(&requester->device_info.device_addr))
            {
                DEBUG_INFO(0, "custom ui dont allow switch focus!!!");
                return AUDIOFOCUS_REQUEST_FAILED;
            }
        }
        app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);
        // notify last audio source loss audio focus
        app_audio_notify_loser_focus_loss(top_focus_info,requester);
        DEBUG_INFO(0,"app_audio_notify_loser_focus_loss");
    }
    else if(ext_policy_result == AUDIOFOCUS_REQUEST_DELAYED)
    {
        app_audio_focus_stack_push_to_bottom(audio_focus_ctrl.focus_stack,requester);
    }

    app_audio_dump_foucs_stack(audio_focus_ctrl.focus_stack);

    return ext_policy_result;
}

static void app_audio_notify_winner_focus_granted(uint8_t device_id, uint8_t pre_audio_type)
{
    audio_focus_req_info_t* top_focus_info = NULL;
    uint8_t except_id = (pre_audio_type == AUDIO_TYPE_BT) ? device_id : BT_INVALID_DEVICE_ID;
    // notify the top of the stack it gained focus
    if (!app_audio_focus_stack_empty(audio_focus_ctrl.focus_stack))
    {
        top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
        DEBUG_INFO(0,"audio_focus_ctrl:notify %s-d%d-%s focus granted!",app_audio_audio_type_to_string(top_focus_info->device_info.audio_type),
            top_focus_info->device_info.device_idx,app_audio_media_type_to_string(top_focus_info->device_info.stream_type));
        ASSERT(top_focus_info->focus_changed_listener,"focus_listener is null");

        top_focus_info->focus_changed_listener(
            top_focus_info->device_info.device_idx,top_focus_info->device_info.stream_type,AUDIOFOCUS_GAIN);
    }
    else
    {
        DEBUG_INFO(0,"audio_focus_ctrl:audio focus empty after abandon");
        if(af_empty_saerch_stream)
        {
            af_empty_saerch_stream(except_id);
        }
    }
}



bool app_audio_abandon_focus(audio_focus_req_info_t* focus_info)
{
    POSSIBLY_UNUSED audio_focus_req_info_t *top_focus_info = NULL;

    DEBUG_INFO(6,"audio_focus_ctrl:cli(%s-d%d-%s) abandon focus addr:%02x:%02x:*:*:*:%02x",
        app_audio_audio_type_to_string(focus_info->device_info.audio_type),
        focus_info->device_info.device_idx,app_audio_media_type_to_string(focus_info->device_info.stream_type),
        focus_info->device_info.device_addr.address[0], focus_info->device_info.device_addr.address[1],
        focus_info->device_info.device_addr.address[5]);

    if(app_audio_focus_stack_empty(audio_focus_ctrl.focus_stack))
    {
        DEBUG_INFO(0,"audio_focus_ctrl:warning,audio focus is empty");
        return false;
    }
    top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    DEBUG_INFO(6,"audio_focus_ctrl:top focus(%s-d%d-%s) addr:%02x:%02x:*:*:*:%02x",app_audio_audio_type_to_string(top_focus_info->device_info.audio_type),
        top_focus_info->device_info.device_idx,app_audio_media_type_to_string(top_focus_info->device_info.stream_type),
        top_focus_info->device_info.device_addr.address[0], top_focus_info->device_info.device_addr.address[1], top_focus_info->device_info.device_addr.address[5]);

    // is the current top of the focus stack abandoning focus ? (because of request, not death)
    if (app_audio_focus_req_client_already_on_top(audio_focus_ctrl.focus_stack,focus_info))
    {
        DEBUG_INFO(0,"audio_focus_ctrl:removing top of stack");
        app_audio_focus_stack_pop(audio_focus_ctrl.focus_stack);
        // notify the new top of the stack it gained focus
        app_audio_notify_winner_focus_granted(focus_info->device_info.device_idx, focus_info->device_info.audio_type);
    }
    else
    {
        // focus is abandoned by a client that's not at the top of the stack,
        // no need to update focus.
        // (using an iterator on the stack so we can safely remove an entry after having
        // evaluated it, traversal order doesn't matter here)
        DEBUG_INFO(0,"audio_focus_ctrl:abandon focus is not at the top of the stack");

        app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,focus_info);
    }

    app_audio_dump_foucs_stack(audio_focus_ctrl.focus_stack);
    DEBUG_INFO(0,"audio_focus_ctrl:audio focus stack length = %d",app_audio_focus_stack_length(audio_focus_ctrl.focus_stack));

    return true;
}

/*
 * Switch to private call
*/
bool app_audio_hands_over_audio_focus(audio_focus_req_info_t* focus_info)
{
    audio_focus_req_info_t *curr_focus_info = NULL;
    audio_focus_req_info_t back_up_curr_focus_info = {0,};
    audio_focus_req_info_t* new_top_focus = NULL;

    DEBUG_INFO(6,"audio_focus_ctrl:cli(%s-d%d-%s) hands_over focus addr: %02x:%02x:*:*:*:%02x",
        app_audio_audio_type_to_string(focus_info->device_info.audio_type),
        focus_info->device_info.device_idx,app_audio_media_type_to_string(focus_info->device_info.stream_type),
        focus_info->device_info.device_addr.address[0], focus_info->device_info.device_addr.address[1],
        focus_info->device_info.device_addr.address[5]);

    if(app_audio_focus_stack_length(audio_focus_ctrl.focus_stack) < 2 )
    {
        DEBUG_INFO(0,"audio_focus_ctrl:warning,audio focus length < 2");
        return false;
    }
    curr_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    DEBUG_INFO(6,"audio_focus_ctrl:curr focus(%s-d%d-%s) addr: %02x:%02x:*:*:*:%02x",app_audio_audio_type_to_string(curr_focus_info->device_info.audio_type),
        curr_focus_info->device_info.device_idx,app_audio_media_type_to_string(curr_focus_info->device_info.stream_type),
        curr_focus_info->device_info.device_addr.address[0], curr_focus_info->device_info.device_addr.address[1],
        curr_focus_info->device_info.device_addr.address[5]);

    // is the current top of the focus stack abandoning focus ? (because of request, not death)
    if (app_audio_focus_req_client_already_on_top(audio_focus_ctrl.focus_stack,focus_info))
    {
        memcpy((uint8_t*)&back_up_curr_focus_info,(uint8_t*)curr_focus_info,sizeof(audio_focus_req_info_t));
        DEBUG_INFO(0,"audio_focus_ctrl:removing top of stack");
        app_audio_focus_stack_pop(audio_focus_ctrl.focus_stack);
        new_top_focus = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
        app_audio_push_below_locked_focus_owners(&back_up_curr_focus_info);
        // notify the new top of the stack it gained focus
        new_top_focus->focus_changed_listener(new_top_focus->device_info.device_idx,new_top_focus->device_info.stream_type,AUDIOFOCUS_GAIN);
    }
    else
    {
        return false;
    }

    DEBUG_INFO(1,"audio_focus_ctrl:after update,focus stack len = %d",app_audio_focus_stack_length(audio_focus_ctrl.focus_stack));
    app_audio_dump_foucs_stack(audio_focus_ctrl.focus_stack);

    return true;
}

AUDIO_USAGE_TYPE_E app_audio_get_curr_audio_stream_type(uint8_t device_type,uint8_t device_id)
{
    audio_focus_req_info_t *curr_focus_info = NULL;
    BT_AUDIO_DEVICE_T device = {device_type,device_id};

    if (device_id == 0xFF)
    {
        return USAGE_UNKNOWN;
    }

    curr_focus_info = app_audio_focus_get_curr_device_focus(audio_focus_ctrl.focus_stack,&device);
    if ( curr_focus_info != NULL )
    {
        return curr_focus_info->device_info.stream_type;
    }

    return USAGE_UNKNOWN;
}

int app_audio_focus_ctrl_stack_length(void)
{
    return app_audio_focus_stack_length(audio_focus_ctrl.focus_stack);
}

audio_focus_req_info_t* app_audio_focus_ctrl_stack_top(void)
{
    return app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
}

uint8_t app_audio_get_curr_playing_le_devid(void)
{
    audio_focus_req_info_t* top_focus = app_audio_focus_ctrl_stack_top();

    if (top_focus != NULL
        && top_focus->device_info.audio_type == AUDIO_TYPE_LE_AUDIO)
    {
        DEBUG_INFO(0, "curr_playing_le_devid %d", top_focus->device_info.device_idx);
        return top_focus->device_info.device_idx;
    }

    return 0XFF;
}

// index: start from 0
audio_focus_req_info_t* app_audio_focus_ctrl_stack_find_specific_focus(int index)
{
    int focus_stack_length = 0;
    audio_focus_req_info_t* focus = NULL;

    focus_stack_length = app_audio_focus_ctrl_stack_length();
    if (focus_stack_length < index)
    {
        DEBUG_INFO(0, "cant find the specific focus");
        return NULL;
    }

    app_audio_focus_get_focus_by_idx(audio_focus_ctrl.focus_stack, index, &focus);
    return focus;
}

bool app_audio_is_this_curr_play_src(uint8_t device_type,uint8_t device_id,AUDIO_USAGE_TYPE_E media_type)
{
    audio_focus_req_info_t* curr_src = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);

    if (curr_src == NULL)
    {
        return false;
    }

    if ((curr_src->device_info.audio_type == device_type)
        && (curr_src->device_info.device_idx == device_id)
        && (curr_src->device_info.stream_type == media_type))
    {
        return true;
    }
    else
    {
        return false;
    }
}

AUDIO_USAGE_TYPE_E app_audio_get_curr_audio_focus_type()
{
    audio_focus_req_info_t *curr_focus_info = app_audio_focus_ctrl_stack_top();
    if(!curr_focus_info)
    {
        DEBUG_INFO(0,"audio_focus_ctrl:stack is null");
        return USAGE_UNKNOWN;
    }
    return curr_focus_info->device_info.stream_type;
}

uint8_t app_audio_get_curr_audio_focus_audio_type()
{
    audio_focus_req_info_t *curr_focus_info = app_audio_focus_ctrl_stack_top();
    if(!curr_focus_info)
    {
        DEBUG_INFO(0,"audio_focus_ctrl:stack is null");
        return UNKNOWN_DEVICE;
    }
    return curr_focus_info->device_info.audio_type;
}

void app_audio_focus_insert_blow_top_focus(audio_focus_req_info_t* requester)
{
    app_audio_push_below_locked_focus_owners(requester);
}

int app_audio_switch_sco_audio_focus_get(audio_focus_req_info_t* requester)
{
    audio_focus_req_info_t* top_focus_info = NULL;
    top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    if(top_focus_info == NULL)
    {
        DEBUG_INFO(0, "audio_focus_ctrl1: top_focus_info is null");
        return AUDIOFOCUS_REQUEST_FAILED;
    }
    DEBUG_INFO(3,"audio_focus_ctrl1:curr audio:%s-d%d-%s",
        app_audio_audio_type_to_string(top_focus_info->device_info.audio_type),
        top_focus_info->device_info.device_idx,app_audio_media_type_to_string(top_focus_info->device_info.stream_type));
    app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,requester);

    // push focus requester at the top of the audio focus stack
    app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);
    if(top_focus_info != NULL)
    {
        // notify last audio source loss audio focus
        app_audio_notify_loser_focus_loss(top_focus_info,requester);
        DEBUG_INFO(0,"app_audio_notify_loser_focus_loss1");
    }
    app_audio_dump_foucs_stack(audio_focus_ctrl.focus_stack);
    return AUDIOFOCUS_REQUEST_GRANTED;
}

static bool app_audio_get_foucs_stack_device_info(void *data,void* buff)
{
    audio_focus_req_info_t* stack_node = (audio_focus_req_info_t*)data;
    memcpy((uint8_t*)buff+stack_offset, (void*)&stack_node->device_info, sizeof(focus_device_info_t));
    stack_offset += sizeof(focus_device_info_t);
    return true;
}

uint16_t app_audio_focus_get_device_info(uint8_t *buff)
{
    stack_offset = 0;
    app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack,app_audio_get_foucs_stack_device_info, buff);
    DEBUG_INFO(1,"device_info size = %d", stack_offset);
    return stack_offset;
}

int app_audio_handle_peer_focus(audio_focus_req_info_t* requester, bool top)
{
    audio_focus_req_info_t* top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    if(app_audio_focus_find_foucus(audio_focus_ctrl.focus_stack,requester))
    {
        DEBUG_INFO(1, "audio_focus_ctrl:remove %d and push it again",requester->device_info.stream_type);
        app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,requester);
    }
    if(top)
    {
        app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);
        app_audio_notify_loser_focus_loss(top_focus_info,requester);
        return AUDIOFOCUS_REQUEST_GRANTED;
    }
    else
    {
        app_audio_focus_stack_push_to_bottom(audio_focus_ctrl.focus_stack,requester);
    }
    return AUDIOFOCUS_REQUEST_DELAYED;
}

int app_audio_request_switch_focus(audio_focus_req_info_t* requester)
{
    audio_focus_req_info_t* top_focus_info = NULL;
    DEBUG_INFO(4,"audio_focus_ctrl1:cli(%s-d%d-%s), req focus ",app_audio_audio_type_to_string(requester->device_info.audio_type),
          requester->device_info.device_idx,app_audio_media_type_to_string(requester->device_info.stream_type));
    //DUMP8_I("%02x ",requester->device_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);

    if (app_audio_focus_stack_length(audio_focus_ctrl.focus_stack) > MAX_AUDIO_FOCUS_STACK_SIZE)
    {
        DEBUG_INFO(0, "Max AudioFocus stack size reached, failing requestAudioFocus");
        return AUDIOFOCUS_REQUEST_FAILED;
    }

    if(app_audio_focus_stack_empty(audio_focus_ctrl.focus_stack))
    {
        app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);

        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    if (app_audio_focus_req_client_already_on_top(audio_focus_ctrl.focus_stack,requester))
    {
        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);

    app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,requester);

    // push focus requester at the top of the audio focus stack
    app_audio_focus_stack_push(audio_focus_ctrl.focus_stack,requester);
    if(top_focus_info != NULL)
    {
        // notify last audio source loss audio focus
        app_audio_notify_loser_focus_loss(top_focus_info,requester);
        DEBUG_INFO(0,"app_audio_notify_loser_focus_loss1");
    }
    return AUDIOFOCUS_REQUEST_GRANTED;
}

void app_audio_notify_focus_changed(audio_focus_req_info_t* focus, int audio_focus_change)
{
    if(focus)
    {
        focus->focus_changed_listener(focus->device_info.device_idx,\
                                      focus->device_info.stream_type, audio_focus_change);
        DEBUG_INFO(1,"audio_focus_ctrl:focus changed to %d", audio_focus_change);
    }
}

void app_audio_allow_switch_focus_request_callback(custom_allow_focus_switch function)
{
    allow_switch_focus = function;
}

static bool app_audio_focus_addr_cmp_func(const void* focus_iter,const void* addr)
{
    audio_focus_req_info_t* focus_info_iter = (audio_focus_req_info_t*)focus_iter;

    if(memcmp((uint8_t *)&focus_info_iter->device_info.device_addr, (void *)addr, sizeof(bt_bdaddr_t)) == 0)
    {
        DEBUG_INFO(0,"audio_focus_stack:find device");
        return true;
    }

    return false;
}

audio_focus_req_info_t* app_audio_focus_get_focus_by_addr(audio_focus_stack_t* af_stack, bt_bdaddr_t *addr)
{
    return (audio_focus_req_info_t*)list_find(af_stack, app_audio_focus_addr_cmp_func, (void*)addr);
}

bool app_audio_update_focus(bt_bdaddr_t *addr)
{
    if(app_audio_focus_stack_empty(audio_focus_ctrl.focus_stack))
    {
        DEBUG_INFO(0,"audio_focus_ctrl:warning,audio focus is empty");
        return false;
    }
    audio_focus_req_info_t back_up_curr_focus_info = {0,};
    POSSIBLY_UNUSED audio_focus_req_info_t *top_focus_info = app_audio_focus_stack_top(audio_focus_ctrl.focus_stack);
    POSSIBLY_UNUSED audio_focus_req_info_t *find_focus = app_audio_focus_get_focus_by_addr(audio_focus_ctrl.focus_stack, addr);
    if(!find_focus)
    {
        DEBUG_INFO(0,"audio_focus_ctrl:cant find focus update failed!");
        return false;
    }
        DEBUG_INFO(6,"audio_focus_ctrl:top focus(%s-d%d-%s) addr:%02x:%02x:*:*:*:%02x",
                       app_audio_audio_type_to_string(find_focus->device_info.audio_type),
                       find_focus->device_info.device_idx,
                       app_audio_media_type_to_string(find_focus->device_info.stream_type),
                       find_focus->device_info.device_addr.address[0],
                       find_focus->device_info.device_addr.address[1],
                       find_focus->device_info.device_addr.address[5]);

    memcpy((uint8_t*)&back_up_curr_focus_info,(uint8_t*)find_focus,sizeof(audio_focus_req_info_t));
    if (app_audio_focus_req_client_already_on_top(audio_focus_ctrl.focus_stack,find_focus))
    {
        DEBUG_INFO(0, "audio_focus_ctrl:No need update focus!");
        return true;
    }
    else
    {
        //replace top focus
        app_audio_focus_stack_foreach(audio_focus_ctrl.focus_stack, app_audio_remove_focus_from_stack,find_focus);// remove it
        top_focus_info->focus_changed_listener(top_focus_info->device_info.device_idx,
                                               top_focus_info->device_info.stream_type, AUDIOFOCUS_LOSS_TRANSIENT);
        app_audio_focus_stack_push(audio_focus_ctrl.focus_stack, &back_up_curr_focus_info);
        back_up_curr_focus_info.focus_changed_listener(back_up_curr_focus_info.device_info.device_idx,
                                                     back_up_curr_focus_info.device_info.stream_type, AUDIOFOCUS_GAIN);
        return true;
    }
    return false;
}