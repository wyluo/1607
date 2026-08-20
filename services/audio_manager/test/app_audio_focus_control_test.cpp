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
#include "bluetooth_bt_api.h"
#include "hal_trace.h"
#include "app_audio_bt_device.h"
#include "app_audio_focus_stack.h"
#include "app_audio_focus_control.h"
#include "app_audio_focus_control_test.h"

#ifdef AUDIO_MANAGER_TEST_ENABLE
#include "aob_media_api.h"

#if 0
struct BLE_AUDIO_SINK_DEVICE_STUB_T
{
    bt_bdaddr_t address;
    uint8_t con_lid;
    uint8_t ase_lid;
    AOB_MEDIA_INFO_T ase_info;
    uint8_t audio_foucs;
    bool music_streaming_available;
    bool call_streaming_available;

    on_audio_focus_change_listener music_focus_changed_listener;
    on_audio_focus_change_listener call_focus_changed_listener;
};

static int app_bt_audio_focus_request_stub(struct BT_DEVICE_T *device,int request_type,AUDIO_USAGE_TYPE_E stream_type,bool allow_delay)
{
    audio_focus_req_info_t request_info;

    memcpy((uint8_t*)&request_info.device_addr,(void*)&device->remote,sizeof(bt_bdaddr_t));
    request_info.device_idx = device->device_id;
    request_info.audio_type = AUDIO_TYPE_BT;
    request_info.focus_request_type = request_type;
    request_info.stream_type = stream_type;
    request_info.delayed_focus_allow = allow_delay;
    if(stream_type == USAGE_MEDIA)
    {
        request_info.focus_changed_listener = device->a2dp_focus_changed_listener;
    }
    else if(stream_type == USAGE_CALL)
    {
        request_info.focus_changed_listener = device->sco_focus_changed_listener;
    }

    return app_audio_request_focus(&request_info);
}

static int app_bt_audio_abandon_focus_stub(struct BT_DEVICE_T *device,AUDIO_USAGE_TYPE_E stream_type)
{
   audio_focus_req_info_t removed_fouces;

    memcpy((uint8_t*)&removed_fouces.device_addr,(void*)&device->remote,sizeof(bt_bdaddr_t));
    removed_fouces.device_idx = device->device_id;
    removed_fouces.audio_type = AUDIO_TYPE_BT;
    removed_fouces.stream_type = stream_type;

    return app_audio_abandon_focus(&removed_fouces);
}

static void app_audio_focus_ctrl_music_focus_listener(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    TRACE(2,"focus ctrl test:BR/EDR d(%x) music focus change %d",device_id,audio_focus_change);

    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            break;
        case AUDIOFOCUS_LOSS:
            break;

        case AUDIOFOCUS_LOSS_TRANSIENT:
         
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
}

static void app_audio_focus_ctrl_call_focus_listener(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    TRACE(2,"focus ctrl test:BR/EDR d(%x) call focus change %d",device_id,audio_focus_change);

    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            break;
        case AUDIOFOCUS_LOSS:
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT:
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
}

static int app_audio_focus_ble_request_stub(
    struct BLE_AUDIO_SINK_DEVICE_STUB_T *device,int request_type,AUDIO_USAGE_TYPE_E stream_type,bool allow_delay)
{
    audio_focus_req_info_t request_info;

    memcpy((uint8_t*)&request_info.device_addr,(void*)&device->address,sizeof(bt_bdaddr_t));
    request_info.device_idx = device->con_lid;
    request_info.audio_type = AUDIO_TYPE_LE_AUDIO;
    request_info.focus_request_type = request_type;
    request_info.stream_type = stream_type;
    request_info.delayed_focus_allow = allow_delay;
    if(stream_type == USAGE_MEDIA)
    {
        request_info.focus_changed_listener = device->music_focus_changed_listener;
    }
    else if(stream_type == USAGE_CALL)
    {
        request_info.focus_changed_listener = device->call_focus_changed_listener;
    }

    return app_audio_request_focus(&request_info);
}

static int app_ble_audio_abandon_focus_ble_stub(struct BLE_AUDIO_SINK_DEVICE_STUB_T *device,AUDIO_USAGE_TYPE_E stream_type)
{
   audio_focus_req_info_t removed_fouces;

    memcpy((uint8_t*)&removed_fouces.device_addr,(void*)&device->address,sizeof(bt_bdaddr_t));
    removed_fouces.device_idx = device->con_lid;
    removed_fouces.audio_type = AUDIO_TYPE_LE_AUDIO;
    removed_fouces.stream_type = stream_type;
    return app_audio_abandon_focus(&removed_fouces);
}

static void app_audio_focus_ctrl_ble_music_focus_listener(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    TRACE(2,"focus ctrl test:d(0x%x) music focus change %d",device_id,audio_focus_change);

    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            break;
        case AUDIOFOCUS_LOSS:
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT:
         
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
}

static void app_audio_focus_ctrl_ble_call_focus_listener(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    TRACE(2,"focus ctrl test:d(0x%x) call focus change %d",device_id,audio_focus_change);

    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            break;
        case AUDIOFOCUS_LOSS:
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT:
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
}

BT_DEVICE_T stub_ibrt_device_0;
BT_DEVICE_T stub_ibrt_device_1;
bt_bdaddr_t d0_addr = {0x11,0x22,0x33,0x44,0x55,0x66};
bt_bdaddr_t d1_addr = {0x11,0x22,0x33,0x44,0x55,0x66};

BLE_AUDIO_SINK_DEVICE_STUB_T stub_le_device_0;

static void app_audio_focus_ctrl_test_setup()
{
    stub_ibrt_device_0.a2dp_focus_changed_listener = app_audio_focus_ctrl_music_focus_listener;
    stub_ibrt_device_0.sco_focus_changed_listener = app_audio_focus_ctrl_call_focus_listener;
    stub_ibrt_device_1.a2dp_focus_changed_listener = app_audio_focus_ctrl_music_focus_listener;
    stub_ibrt_device_1.sco_focus_changed_listener = app_audio_focus_ctrl_call_focus_listener;

    stub_le_device_0.music_focus_changed_listener = app_audio_focus_ctrl_ble_music_focus_listener;
    stub_le_device_0.call_focus_changed_listener = app_audio_focus_ctrl_ble_call_focus_listener;
}

static void app_audio_focus_ctrl_ibrt_test_case_1()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 1: d0 A2DP connnect and play a2dp
    TRACE(0,"focus ctrl test:[case 1]:d0 a2dp only");
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

static void app_audio_focus_ctrl_ibrt_test_case_2()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 2: d0 A2DP connected, d0 phone call
    // step 1
    TRACE(0,"focus ctrl test:[case 2]:d0 a2dp connnect + d0 phone call");   
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 2
    TRACE(0,"focus ctrl test:d(0) incomming call");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_CALL,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    TRACE(0,"focus ctrl test:d(0) sco disconnected");
    // step 3
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_CALL);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    TRACE(0,"focus ctrl test:d(0) a2dp disconnected");
    // step 4
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

static void app_audio_focus_ctrl_ibrt_test_case_3()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 3: d0 A2DP connnect + d1 A2DP connect
    TRACE(0,"focus ctrl test:[case 3]:d0 a2dp connnect + d1 a2dp connect");   
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    // step 1
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    //step 2
    TRACE(0,"focus ctrl test:d(1) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_1.remote,(uint8_t*)&d1_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_1.device_id = 1;
    stub_ibrt_device_1.a2dp_streaming_available = false;
    app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    //step 3
    TRACE(0,"focus ctrl test:abandon d(0)");
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    TRACE(0,"focus ctrl test:abandon d(1)");
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_1,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

static void app_audio_focus_ctrl_ibrt_test_case_4()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 4: d0 a2dp connected, d1 a2dp connected + d1 a2dp disconnected
    TRACE(0,"focus ctrl test:[case 4]:d0 a2dp connnect + d1 a2dp connected + d1 a2dp disconnect");   
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    // step 1
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 2
    TRACE(0,"focus ctrl test:d(1) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_1.remote,(uint8_t*)&d1_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_1.device_id = 1;
    stub_ibrt_device_1.a2dp_streaming_available = false;
    app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 3 
    TRACE(0,"focus ctrl test:d(1) a2dp disconnected abandon audio_focus");
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 4    
    TRACE(0,"focus ctrl test:d(1) a2dp disconnected abandon audio_focus");
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_1,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

static void app_audio_focus_ctrl_ibrt_test_case_5()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 3: d0 A2DP connnect + d1 A2DP connect
    TRACE(0,"focus ctrl test:[case 5]:d0 a2dp connnect + d1 a2dp connect");   
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    // step 1
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = true;
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    //step 2
    TRACE(0,"focus ctrl test:d(1) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_1.remote,(uint8_t*)&d1_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_1.device_id = 1;
    stub_ibrt_device_1.a2dp_streaming_available = false;
    app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    //step 3
    TRACE(0,"focus ctrl test:abandon d(0)");
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}


/*
 * Case description: media + phone call
 * Test step:
 * 1.d0 connected a2dp
 * 2.d1 connected a2dp
 * 3.d0 play music over a2dp
 * 4.d1 place a phone call
*/
static void app_audio_focus_ctrl_ibrt_test_case_6()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 2: d0 A2DP connected, d0 phone call
    // step 1
    TRACE(0,"focus ctrl test:[case 2]:d0 a2dp streaming + d1 phone call");   
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 2
    TRACE(0,"focus ctrl test:d(1) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_1.remote,(uint8_t*)&d1_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_1.device_id = 1;
    stub_ibrt_device_1.a2dp_streaming_available = false;
    app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);

    // step 3
    TRACE(0,"focus ctrl test:d(0) play music");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);

    //step 4:
    TRACE(0,"focus ctrl test:d(1) incomming call");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_CALL,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(1) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 3,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    TRACE(0,"focus ctrl test:d(1) sco disconnected");
    // step 3
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_1,USAGE_CALL);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    TRACE(0,"focus ctrl test:d(0) a2dp disconnected");
    // step 4
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_1,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 5
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

/*
 * Case description: a2dp media + a2dp media
 * Test step:
 * 1.d0 connected a2dp
 * 2.d1 connected a2dp
 * 3.d0 play music over a2dp
 * 4.d1 place music over a2dp
*/
static void app_audio_focus_ctrl_ibrt_test_case_7()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 2: d0 A2DP connected, d0 phone call
    // step 1
    TRACE(0,"focus ctrl test:[case 2]:d0 a2dp streaming + d1 phone call");   
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 2
    TRACE(0,"focus ctrl test:d(1) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_1.remote,(uint8_t*)&d1_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_1.device_id = 1;
    stub_ibrt_device_1.a2dp_streaming_available = false;
    app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);

    // step 3
    TRACE(0,"focus ctrl test:d(1) incomming call");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_CALL,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(1) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 3,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

/*
 * Case description: hfp phone call + a2dp media
 * Test step:
 * 1.d0 connected a2dp
 * 2.d1 connected a2dp
 * 3.d0 place phone call
 * 4.d1 place music over a2dp
 * 5.d0 sco disconnected
*/
static void app_audio_focus_ctrl_ibrt_test_case_8()
{
    int focus_stack_len = 0;
    int result = 0;

    // Case 8: d0 A2DP connected, d0 phone call
    // step 1
    TRACE(0,"focus ctrl test:[case 2]:d0 a2dp streaming + d1 phone call");   
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 2
    TRACE(0,"focus ctrl test:d(1) a2dp connected request audio_focus");
    memcpy((uint8_t*)&stub_ibrt_device_1.remote,(uint8_t*)&d1_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_1.device_id = 1;
    stub_ibrt_device_1.a2dp_streaming_available = false;
    app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);

    // step 3
    TRACE(0,"focus ctrl test:d(0) play music");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);

    //step 4:
    TRACE(0,"focus ctrl test:d(1) play music");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_1,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_FAILED,"d(1) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    TRACE(0,"focus ctrl test:d(0) a2dp disconnected");
    // step 5
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 6
    TRACE(0,"focus ctrl test:d(1) a2dp disconnected");
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_1,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

static void app_audio_focus_ctr_only_ibrt_test()
{
    app_audio_focus_ctrl_ibrt_test_case_1();
    TRACE(0,"focus ctrl test:IBRT CASE_1 Test PASS!\n");

    app_audio_focus_ctrl_ibrt_test_case_2();
    TRACE(0,"focus ctrl test:IBRT CASE_2 Test PASS!\n");

    app_audio_focus_ctrl_ibrt_test_case_3();
    TRACE(0,"focus ctrl test:IBRT CASE_3 Test PASS!\n");

    app_audio_focus_ctrl_ibrt_test_case_4();
    TRACE(0,"focus ctrl test:IBRT CASE_4 Test PASS!");

    app_audio_focus_ctrl_ibrt_test_case_5();
    TRACE(0,"focus ctrl test:IBRT CASE_5 Test PASS!");

    app_audio_focus_ctrl_ibrt_test_case_6();
    TRACE(0,"focus ctrl test:IBRT CASE_6 Test PASS!");

    app_audio_focus_ctrl_ibrt_test_case_7();
    TRACE(0,"focus ctrl test:IBRT CASE_7 Test PASS!");

    app_audio_focus_ctrl_ibrt_test_case_8();
    TRACE(0,"focus ctrl test:IBRT CASE_8 Test PASS!");
}

static void app_audio_focus_ctrl_ble_test_case_1()
{

}

static void app_audio_focus_ctr_only_ble_test()
{
    app_audio_focus_ctrl_ble_test_case_1();
}

/*
 * Case description: d0 a2dp connected + le audio connected
 * Test step:
 * 1.d0 a2dp connected
 * 2.d0 le audio connected
 * 3.d0 le audio disable
 * 4.d0 place phone call over hfp
*/
static void app_audio_focus_ctr_ibrt_ble_mixed_case_1()
{
    int focus_stack_len = 0;
    int result = 0;
    //audio_focus_req_info_t* focus_info = NULL;

    // mixed_case_1: d0 a2dp connected + le audio connected
    // step 1
    TRACE(0,"focus ctrl test:[mixed_case_1]:d0 a2dp + le connected,a2dp playing");   
    memcpy((uint8_t*)&stub_ibrt_device_0.remote,(uint8_t*)&d0_addr,sizeof(bt_bdaddr_t));
    stub_ibrt_device_0.device_id = 0;
    stub_ibrt_device_0.a2dp_streaming_available = false;
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    result = app_bt_audio_focus_request_stub(&stub_ibrt_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    //focus_info = app_audio_focus_ctrl_stack_top();

    stub_le_device_0.con_lid  = 1;
    stub_le_device_0.music_streaming_available = false;
    TRACE(0,"focus ctrl test:d(0) a2dp connected request audio_focus");
    result = app_audio_focus_ble_request_stub(&stub_le_device_0,AUDIOFOCUS_GAIN,USAGE_MEDIA,false);
    ASSERT(result == AUDIOFOCUS_REQUEST_GRANTED,"d(0) request focus fail,%d",result);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 2,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);

    // step 5
    TRACE(0,"focus ctrl test:d(0) a2dp disconnected");
    app_bt_audio_abandon_focus_stub(&stub_ibrt_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 1,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
    // step 6
    TRACE(0,"focus ctrl test:d(0) cis disconnected");
    app_ble_audio_abandon_focus_ble_stub(&stub_le_device_0,USAGE_MEDIA);
    focus_stack_len = app_audio_focus_ctrl_stack_length();
    ASSERT(focus_stack_len == 0,"focus stack len = %d,line = %d",focus_stack_len,__LINE__);
}

static void app_audio_focus_ctr_ibrt_ble_mixed_test()
{
    app_audio_focus_ctr_ibrt_ble_mixed_case_1();
}
#endif
void app_audio_focus_ctrl_stub_test()
{
/*
    app_audio_focus_ctrl_test_setup();

    app_audio_focus_ctr_only_ibrt_test();

    app_audio_focus_ctr_only_ble_test();

    app_audio_focus_ctr_ibrt_ble_mixed_test();
*/
}

#endif
