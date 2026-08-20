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
#include "stdio.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "string.h"
#include "bluetooth_bt_api.h"
#include "app_audio_bt_device.h"
#include "app_audio_focus_stack.h"
#include "app_audio_focus_stack_ut.h"

#ifdef AUDIO_MANAGER_TEST_ENABLE

 static bool app_audio_foucs_print_stack_trace(void *data,void* ctx)
 {
     audio_focus_req_info_t* stack_node = (audio_focus_req_info_t*)data;
 
     DUMP8("%02x ",stack_node->device_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
     TRACE(1,"focus stack request type:%d",stack_node->focus_request_type);
     TRACE(1,"focus stack media type:%s",app_audio_media_type_to_string(stack_node->stream_type));
 
     return true;
 }

 bool app_audio_foucs_unit_test_verify(const audio_focus_req_info_t* d1, const audio_focus_req_info_t* d2)
 {
     if(memcmp((uint8_t*)d1->device_addr.address,
         (uint8_t*)d2->device_addr.address,sizeof(bt_bdaddr_t)) != 0)
     {
         DUMP8("%02x ",d1->device_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
         DUMP8("%02x ",d2->device_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
 
         return false;
     }
 
     if(d1->focus_request_type != d2->focus_request_type)
     {
         TRACE(2,"request type verify fail %d,%d",d1->focus_request_type,d2->focus_request_type);
         return false;
     }
 
     if(d1->stream_type != d2->stream_type)
     {
         TRACE(2,"stream type verify fail %d,%d",d1->stream_type,d2->stream_type);
         return false;
     }
 
     if(d1->delayed_focus_allow != d2->delayed_focus_allow)
     {
         TRACE(2,"dealy allow verify fail %d,%d",d1->delayed_focus_allow ,d2->delayed_focus_allow);
         return false;
     }

     return true;
 }
 
 void app_audio_focus_stack_unit_test()
 {
    #define TEST_TIMES  4

     uint32_t i = 0;
     audio_focus_req_info_t* ret_data = NULL;
     POSSIBLY_UNUSED size_t stack_length = 0;
     audio_focus_stack_t* af_stack = app_audio_focus_stack_new();
 
     audio_focus_req_info_t focus_info_1 = {
         .device_addr = {0x11,0x22,0x33,0x44,0x55,0x66},
         .focus_request_type = 1,
         .stream_type    = USAGE_MEDIA,
         .delayed_focus_allow = true,
     };
 
     audio_focus_req_info_t focus_info_2 = {
         .device_addr = {0x22,0x33,0x44,0x55,0x66,0x77},
         .focus_request_type = 2,
         .stream_type    = USAGE_AI_VOICE,
         .delayed_focus_allow = true,
     };
 
     audio_focus_req_info_t focus_info_3 = {
         .device_addr = {0x33,0x44,0x55,0x66,0x77,0x88},
         .focus_request_type = 3,
         .stream_type    = USAGE_CALL,
         .delayed_focus_allow = true,
     };
 
     audio_focus_req_info_t focus_info_4 = {
         .device_addr = {0x44,0x55,0x66,0x77,0x88,0x99},
         .focus_request_type = 4,
         .stream_type    = USAGE_FLEXIBLE,
         .delayed_focus_allow = true,
     };

     audio_focus_req_info_t input_test_param[TEST_TIMES] = {focus_info_1,focus_info_2,focus_info_3,focus_info_4};

     TRACE(2,"Test part_1 start test");
     for( i = 0;i < TEST_TIMES;i++)
     { 
         ASSERT(app_audio_focus_stack_push(af_stack, &input_test_param[i]) == true,"line:%d",__LINE__);
         stack_length = app_audio_focus_stack_length(af_stack);
         ASSERT( stack_length == (i+1),"line:%d,%d",__LINE__,stack_length);
         ret_data = app_audio_focus_stack_top(af_stack);
         if(!app_audio_foucs_unit_test_verify(&input_test_param[i],ret_data))
         {
             ASSERT(0,"line:%d,%d",__LINE__,i);
         }
     }
     app_audio_focus_stack_foreach(af_stack, app_audio_foucs_print_stack_trace,NULL);
     TRACE(0,"Test part_1 test pass");

     TRACE(2,"Test part_2 start test");
     for(i = 0; i < TEST_TIMES; i++)
     {
         ret_data = app_audio_focus_stack_top(af_stack);
         if(!app_audio_foucs_unit_test_verify(&input_test_param[TEST_TIMES-i-1],ret_data))
         {
             ASSERT(0,"line:%d,%d",__LINE__,i);
         }
         ASSERT(app_audio_focus_stack_pop(af_stack) == true,"line:%d,%d",__LINE__,i);
         stack_length = app_audio_focus_stack_length(af_stack);
         ASSERT( stack_length == (TEST_TIMES - i -1),"line:%d,%d",__LINE__,stack_length);
     }
     app_audio_focus_stack_foreach(af_stack,app_audio_foucs_print_stack_trace,NULL);
     TRACE(0,"Test part_2 test pass");

     TRACE(2,"Test part_3 start test");
     ASSERT(app_audio_focus_stack_push(af_stack, &input_test_param[0]) == true,"line:%d",__LINE__);
     ret_data = app_audio_focus_stack_top(af_stack);
     ASSERT(app_audio_focus_stack_insert_after_top(af_stack,&input_test_param[1])== true,"line:%d",__LINE__);
     ret_data = app_audio_focus_stack_top(af_stack);
     if(!app_audio_foucs_unit_test_verify(&input_test_param[0],ret_data))
     {
         ASSERT(0,"line:%d",__LINE__);
     }
     ASSERT(app_audio_focus_stack_pop(af_stack) == true,"line:%d",__LINE__);
     ret_data = app_audio_focus_stack_top(af_stack);
     if(!app_audio_foucs_unit_test_verify(&input_test_param[1],ret_data))
     {
         ASSERT(0,"line:%d,%d",__LINE__,i);
     }
     app_audio_focus_stack_foreach(af_stack, app_audio_foucs_print_stack_trace,NULL);
     
    app_audio_focus_stack_destroy(af_stack);
    TRACE(0,"Test part_3 test pass");

    TRACE(0,"Test part_4 start test");
    for( i = 0;i < TEST_TIMES;i++)
    { 
        ASSERT(app_audio_focus_stack_push(af_stack, &input_test_param[i]) == true,"line:%d",__LINE__);
        stack_length = app_audio_focus_stack_length(af_stack);
        ASSERT( stack_length == (i+1),"line:%d,%d",__LINE__,stack_length);
        ret_data = app_audio_focus_stack_top(af_stack);
        if(!app_audio_foucs_unit_test_verify(&input_test_param[i],ret_data))
        {
            ASSERT(0,"line:%d,%d",__LINE__,i);
        }
    }
    app_audio_focus_stack_foreach(af_stack, app_audio_foucs_print_stack_trace,NULL);
    for( i = 0;i < TEST_TIMES;i++)
    {
        app_audio_focus_get_focus_by_idx(af_stack,i,&ret_data);
        if(!app_audio_foucs_unit_test_verify(&input_test_param[TEST_TIMES-i-1],ret_data))
        {
             ASSERT(0,"line:%d,%d",__LINE__,i);
        }
    }

    app_audio_focus_stack_destroy(af_stack);
    TRACE(0,"Test part_4 test pass");

    TRACE(0,"Test part_5 start test");
    for( i = 0;i < TEST_TIMES;i++)
    { 
       ASSERT(app_audio_focus_stack_push(af_stack, &input_test_param[i]) == true,"line:%d",__LINE__);
       stack_length = app_audio_focus_stack_length(af_stack);
       ASSERT( stack_length == (i+1),"line:%d,%d",__LINE__,stack_length);
       ret_data = app_audio_focus_stack_top(af_stack);
       if(!app_audio_foucs_unit_test_verify(&input_test_param[i],ret_data))
       {
           ASSERT(0,"line:%d,%d",__LINE__,i);
       }
    }
    app_audio_focus_stack_foreach(af_stack, app_audio_foucs_print_stack_trace,NULL);
    for( i = 0;i < TEST_TIMES;i++)
    {
       ASSERT(app_audio_focus_find_foucus(af_stack,&input_test_param[i]),"Line = %d",__LINE__);
    }

    app_audio_focus_stack_destroy(af_stack);
    TRACE(0,"Test part_5 test pass");
 }

#endif

