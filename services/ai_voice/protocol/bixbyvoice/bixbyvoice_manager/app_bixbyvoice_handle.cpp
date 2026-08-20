#include "hal_trace.h"
#include "hal_timer.h"
#include "cmsis_os.h"
#include "cqueue.h"
#include <stdlib.h>
#include "app_audio.h"
#include "btapp.h"
#include "app_bt.h"
#include "apps.h"
#include "nvrecord_env.h"
#include "ai_transport.h"
#include "ai_manager.h"
#include "ai_control.h"
#include "ai_spp.h"
#include "ai_thread.h"
#include "app_ai_voice.h"
#include "app_ai_tws.h"
#include "voice_compression.h"
#include "app_ai_if_thirdparty.h"
#include "app_bixbyvoice_handle.h"
#include "app_bixby_thirdparty_if.h"
#include "app_bixbycontrol_handle.h"

#define MODULE_TRACE_LIMIT  TR_LEVEL_INFO
#define LOG_V(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_VERBOSE) TR_VERBOSE(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_D(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_DEBUG) TR_DEBUG(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_I(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_INFO) TR_INFO(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_W(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_WARN) TR_WARN(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_E(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_ERROR) TR_ERROR(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)

static void _bixby_wakeup_connect_timer_cb(void const *n);
osTimerDef (APP_BIXBY_WAKEUP_CONNECT_TIMEOUT, _bixby_wakeup_connect_timer_cb);
osTimerId   app_bixby_wakeup_connect_timeout_timer_id = NULL;
#define APP_BIXBY_WAKEUP_CONNECT_TIMEOUT_VALUE          (4000)

static void _bixby_wakeup_connect_timer_cb(void const *n)
{
    LOG_I("_bixby_wakeup_connect_timer_cb");
    app_bixby_hotword_detect_value_set(false);
    app_ai_voice_upstream_control(false, AIV_USER_SSB, UPSTREAM_INVALID_READ_OFFSET);
}

static void _bixby_wakeup_connect_timer_stop(void)
{
    LOG_I("_bixby_wakeup_connect_timer_stop");
    if (app_bixby_wakeup_connect_timeout_timer_id)
    {
        osTimerStop(app_bixby_wakeup_connect_timeout_timer_id);
    }
}

void app_bixby_voice_start_stream(uint32_t readOffset, uint8_t device_id)
{
    LOG_I("app_bixby_voice_start_stream ai_stream_opened %d", app_ai_is_stream_opened(AI_SPEC_BIXBY));

    if (!app_ai_is_stream_opened(AI_SPEC_BIXBY)) 
    {
        app_ai_set_stream_opened(true, AI_SPEC_BIXBY);
        ai_audio_stream_allowed_to_send_set(true, AI_SPEC_BIXBY);
        app_ai_voice_stream_init(AIV_USER_SSB);
        //app_ai_voice_upstream_control(true, AIV_USER_SSB, readOffset);
        ai_mailbox_put(SIGN_AI_WAKEUP, 0, AI_SPEC_BIXBY, device_id);
    }
}

void app_bixby_voice_stop_stream(uint8_t device_id)
{
    uint8_t connect_index = app_ai_get_connect_index_from_device_id(device_id, AI_SPEC_BIXBY);

    if (AI_TRANSPORT_IDLE != app_ai_get_transport_type(AI_SPEC_BIXBY, connect_index)) 
    {
        if (app_ai_is_stream_opened(AI_SPEC_BIXBY))
        {
            app_ai_voice_upstream_control(false, AIV_USER_SSB, UPSTREAM_INVALID_READ_OFFSET);
            bes_bt_me_set_stay_active_mode(false, BT_ACTIVE_MODE_KEEP_USER_AI_VOICE_STREAM, device_id);
        }
    }
}

static uint32_t app_bixby_voice_connected(void *param1, uint32_t param2, uint8_t param3)
{
    bt_bdaddr_t *btaddr = (bt_bdaddr_t *)param1;
    AI_TRANS_TYPE_E ai_trans_type = (AI_TRANS_TYPE_E)param2;
    uint8_t dest_id = (uint8_t)param3;
    LOG_I("app_bixby_voice_connected trans_type:%d device_id:%d", ai_trans_type, dest_id);
    app_ai_connect_handle(ai_trans_type, AI_SPEC_BIXBY, dest_id, btaddr->address);
    if (AI_TRANSPORT_SPP == ai_trans_type)
    {
        ai_data_transport_init(app_ai_spp_send, AI_SPEC_BIXBY, AI_TRANSPORT_SPP);
        ai_cmd_transport_init(app_ai_spp_send, AI_SPEC_BIXBY, AI_TRANSPORT_SPP);
        app_ai_set_mtu(BT_SPP_MAX_TX_MTU, AI_SPEC_BIXBY);
        app_ai_set_data_trans_size(VOB_VOICE_XFER_CHUNK_SIZE, AI_SPEC_BIXBY);
    }
    ai_transport_fifo_deinit(AI_SPEC_BIXBY);
    app_bixby_voice_channel_connect_state_set(true);
    _bixby_wakeup_connect_timer_stop();
    app_bixby_voice_start_stream(app_bixby_voice_upstream_read_offset_get(), dest_id);
    return 0;
}

static uint32_t app_bixby_voice_disconnected(void *param1, uint32_t param2, uint8_t param3)
{
    LOG_I("app_bixby_voice_disconnected");
    uint8_t dest_id = (uint8_t)param3;
    app_bixby_voice_env_init();
    app_bixby_voice_stop_stream(dest_id);

    app_bixby_voice_channel_connect_state_set(false);
    app_bixby_hotword_detect_value_set(false);

    uint8_t ai_connect_index = app_ai_get_connect_state_index(AI_IS_DISCONNECTING);
    app_ai_clear_connect_info(ai_connect_index);
    app_ai_set_transport_type(AI_TRANSPORT_IDLE, AI_SPEC_BIXBY, ai_connect_index);
    ai_set_can_wake_up(false, AI_SPEC_BIXBY);
    return 0;
}

static uint32_t app_bixby_handle_init(void *param1, uint32_t param2, uint8_t param3)
{
    app_bixby_voice_env_init();
    app_ai_set_need_ai_param(false, AI_SPEC_BIXBY);
    app_ai_set_is_do_encoding_during_detecting(true, AI_SPEC_BIXBY);
    if (app_bixby_wakeup_connect_timeout_timer_id == NULL)
    {
        app_bixby_wakeup_connect_timeout_timer_id = osTimerCreate(osTimer(APP_BIXBY_WAKEUP_CONNECT_TIMEOUT), osTimerOnce, NULL);
        ASSERT(app_bixby_wakeup_connect_timeout_timer_id != NULL, "create bixby timer failure!!!");
    }
    return 0;
}

static uint32_t app_bixby_voice_data_stream_handle(void* dataBuf, uint32_t dataLen, uint8_t dest_id)
{
    uint32_t send_len = 0;
    send_len = dataLen;
    return send_len;
}

static uint32_t app_bixby_send_voice_data(void *param1, uint32_t param2, uint8_t param3)
{
    uint32_t encodedDataLength = voice_compression_get_encode_buf_size();

    if (false == app_bixby_voice_channel_connect_state_get())
    {
        LOG_W("bixby voice channel not connected!");
        return 1;
    }

#ifdef __BIXBY_VOICE__
    if (false == app_bixby_hotword_detect_value_get())
    {
        LOG_W("bixby hotword not detected!");
        return 1;
    }
#endif

    if (encodedDataLength < app_ai_get_data_trans_size(AI_SPEC_BIXBY))
    {
        LOG_W("enqueu data length not enough!");
        return 1;
    }

    if (ai_struct[AI_SPEC_BIXBY].tx_credit)
    {
        ai_mailbox_put(SIGN_AI_TRANSPORT, app_ai_get_data_trans_size(AI_SPEC_BIXBY), AI_SPEC_BIXBY, param3);
    }

    return 0;
}

static uint32_t app_bixby_role_switch(void *param1, uint32_t param2, uint8_t param3)
{
    // TODO: add pre-role switch handling if any

    return 0;
}

static uint32_t app_bixby_voice_config_mtu(void *param1, uint32_t param2, uint8_t param3)
{
    LOG_I("[app_bixby_voice_config_mtu] is %d", param2);
    app_ai_set_mtu(param2, AI_SPEC_BIXBY);

    return 0;
}

static uint32_t app_bixby_voice_wake_up_handler(void *param1, uint32_t param2, uint8_t device_id)
{
    LOG_I("[app_bixby_voice_wake_up_handler] role_switch onging:%d can_wake_up:%d", app_ai_is_role_switching(AI_SPEC_BIXBY), is_ai_can_wake_up(AI_SPEC_BIXBY));
    if (app_ai_is_role_switching(AI_SPEC_BIXBY))
    {
        LOG_W("[app_bixby_voice_wake_up_handler] ai need role switch");
        return 1;
    }

    if (app_ai_is_sco_mode())
    {
        LOG_W("[app_bixby_voice_wake_up_handler] is_sco_mode");
        return 1;
    }

    if (is_ai_can_wake_up(AI_SPEC_BIXBY))
    {
        // Send notification to wearable app and do other things
#ifdef BIXBY_USE_BESTOOL
        app_bixby_control_notify_wakeup_msg(device_id);
#endif
#ifdef SS_BIXBY_INTEGRATED
        // if already connected with BES bixby tool, it will only wakeup bixby app tool.
#ifdef BIXBY_USE_BESTOOL
        if (app_bixby_control_connected_status_get() == false)
#endif
        {
            TwaAudioBixbyWakeup();
        }
#endif
        app_bixby_hotword_detect_value_set(true);
        osTimerStop(app_bixby_wakeup_connect_timeout_timer_id);
        osStatus_t ret = osTimerStart(app_bixby_wakeup_connect_timeout_timer_id, APP_BIXBY_WAKEUP_CONNECT_TIMEOUT_VALUE);
        LOG_D("start bixby connect monitor timer status:%d", ret);
        AIV_WAKEUP_INFO_T *wakeInfo = (AIV_WAKEUP_INFO_T *)param1;
        uint32_t read_offset = param2;
        ai_struct[AI_SPEC_BIXBY].wake_word_start_index = wakeInfo->sIdx;
        ai_struct[AI_SPEC_BIXBY].wake_word_end_index = wakeInfo->eIdx;
        app_ai_set_wake_up_type(wakeInfo->triggerType, AI_SPEC_BIXBY);

        app_bixby_voice_upstream_read_offset_set(read_offset);
        app_bixby_hotword_detect_encode_offset_set(wakeInfo->hotword_detect_offset_of_encode_queue);
        //20210311:set ai user to monopolize mic streaming before rfcomm connected, it can help exit sniff in advance.
        //now capture streaming data is continuous stored into encode queue, so it not miss capture data between hibixby hotword dectect and bixby voice rfcomm 
        //connected, when rfcomm channel is connected succesffuly, it can upload encode queue data to bixby app.
        app_ai_voice_upstream_control(true, wakeInfo->user, read_offset);
    }
    else
    {
        return 1;
    }

    return 0;
}

static uint32_t app_bixby_voice_send_done(void *param1, uint32_t param2, uint8_t param3)
{
    //LOG_I("%s credit %d", __func__, ai_struct.tx_credit);
    ai_struct[AI_SPEC_BIXBY].tx_credit++;
    if (ai_struct[AI_SPEC_BIXBY].tx_credit > MAX_TX_CREDIT)
        ai_struct[AI_SPEC_BIXBY].tx_credit = MAX_TX_CREDIT;

    if (app_ai_get_data_trans_size(AI_SPEC_BIXBY) <= voice_compression_get_encode_buf_size())
    {
        ai_mailbox_put(SIGN_AI_TRANSPORT, app_ai_get_data_trans_size(AI_SPEC_BIXBY), AI_SPEC_BIXBY, param3);
    }

    return 0;
}

static uint32_t app_bixby_voice_upstream_stop(void *param1, uint32_t param2, uint8_t param3)
{
    uint8_t device_id = param3;
    app_bixby_voice_stop_stream(device_id);
#ifdef BIXBY_USE_BESTOOL
    uint8_t reason = BIXBY_UPSTREAM_TIMEOUT_TERMINATE;
    app_bixby_control_notify_upstream_end_msg(reason, device_id);
#endif
    return 0;
}


/// Bixby handlers function definition
const struct ai_func_handler bixbyvoice_handler_function_list[] =
{
    {API_HANDLE_INIT,               (ai_handler_func_t)app_bixby_handle_init},
    {API_DATA_HANDLE,               (ai_handler_func_t)app_bixby_voice_data_stream_handle},
    {API_DATA_SEND,                 (ai_handler_func_t)app_bixby_send_voice_data},
    {API_AI_ROLE_SWITCH,            (ai_handler_func_t)app_bixby_role_switch},
    {CALLBACK_AI_CONNECT,           (ai_handler_func_t)app_bixby_voice_connected},
    {CALLBACK_AI_DISCONNECT,        (ai_handler_func_t)app_bixby_voice_disconnected},
    {CALLBACK_UPDATE_MTU,           (ai_handler_func_t)app_bixby_voice_config_mtu},
    {CALLBACK_WAKE_UP,              (ai_handler_func_t)app_bixby_voice_wake_up_handler},
    {CALLBACK_DATA_SEND_DONE,       (ai_handler_func_t)app_bixby_voice_send_done},
    {CALLBACK_ENDPOINT_SPEECH,      (ai_handler_func_t)app_bixby_voice_upstream_stop},
};

const struct ai_handler_func_table bixbyvoice_handler_function_table =
    {&bixbyvoice_handler_function_list[0], (sizeof(bixbyvoice_handler_function_list)/sizeof(struct ai_func_handler))};

AI_HANDLER_FUNCTION_TABLE_TO_ADD(AI_SPEC_BIXBY, &bixbyvoice_handler_function_table)

