#include "cmsis_os.h"
#include "hal_trace.h"
#include "app_ai_if.h"
#include "app_ai_tws.h"
#include "bluetooth_bt_api.h"
#ifdef __AI_VOICE__
#include "ai_manager.h"
#include "ai_control.h"
#include "ai_thread.h"
#include "ai_spp.h"
#include "app_ai_voice.h"
#endif
#include "app_thirdparty.h"
#include "app_ai_if_thirdparty.h"
#ifdef __BIXBY_VOICE__
#include "nvrecord_bixby_model_file.h"
#include "app_bixby_thirdparty_if.h"
#endif
#ifdef IBRT
#include "app_ibrt_customif_cmd.h"
#include "bts_core_if.h"
#include "app_ibrt_customif_cmd.h"
#endif
#include "voice_compression.h"
#ifdef BIXBY_USE_BESTOOL
#include "app_bixbycontrol_handle.h"
#endif
#include "app_utils.h"
#if (A2DP_DECODER_VER >= 2)
#include "a2dp_decoder.h"
#endif
#include "app_bt.h"

#define MODULE_TRACE_LIMIT  TR_LEVEL_INFO
#define LOG_V(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_VERBOSE) TR_VERBOSE(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_D(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_DEBUG) TR_DEBUG(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_I(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_INFO) TR_INFO(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_W(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_WARN) TR_WARN(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_E(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_ERROR) TR_ERROR(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)


static BIXBY_VOICE_INFO_T bixby_voice_info = {0};
static bool resume_bixby_flag = false;
static uint8_t bixby_active_device_id = BT_DEVICE_ID_1;

void app_bixby_voice_env_init(void)
{
    LOG_I("%s", __func__);
    bixby_voice_info.hotword_detected = false;
    bixby_voice_info.channel_connected = false;
    bixby_voice_info.bixby_upstream_read_offset = 0;
    bixby_voice_info.bixby_hotword_encode_queue_offset = 0;
}

void app_bixby_hotword_detect_value_set(bool enable)
{
    bixby_voice_info.hotword_detected = enable;
}

bool app_bixby_hotword_detect_value_get(void)
{
    return bixby_voice_info.hotword_detected;
}

void app_bixby_voice_channel_connect_state_set(bool enable)
{
    bixby_voice_info.channel_connected = enable;
}

bool app_bixby_voice_channel_connect_state_get(void)
{
    return bixby_voice_info.channel_connected;
}

void app_bixby_voice_upstream_read_offset_set(uint32_t read_offset)
{
    bixby_voice_info.bixby_upstream_read_offset = read_offset;
}

uint32_t app_bixby_voice_upstream_read_offset_get(void)
{
    return bixby_voice_info.bixby_upstream_read_offset;
}

void app_bixby_hotword_detect_encode_offset_set(uint32_t encode_read_offset)
{
    bixby_voice_info.bixby_hotword_encode_queue_offset = encode_read_offset;
}

uint32_t app_bixby_hotword_detect_encode_offset_get(void)
{
    return bixby_voice_info.bixby_hotword_encode_queue_offset;
}

void app_bixby_voice_channel_terminate()
{
    //terminate ongoing voice spp channel when starting role switch.
    if (app_ai_get_connected_num() > 0)
    {
        uint8_t ai_connect_index = app_ai_get_connect_state_index(AI_IS_CONNECTED);
        bes_bt_call_func_in_bt_thread((uint32_t)AI_SPEC_BIXBY, (uint32_t)ai_connect_index, 0, 0,\
                                        (uint32_t)app_ai_spp_disconnlink);
    }
}

void app_ibrt_bixby_status_send(uint8_t trigger_reason)
{
    LOG_I("[%s]", __func__);
#ifdef IBRT
    uint8_t send_buf[4+6] = {0};
    send_buf[0] = bixby_voice_info.bixby_enable;
    send_buf[1] = (uint8_t)nv_record_bixby_model_file_get_current_language();
    send_buf[2] = resume_bixby_flag;
    send_buf[3] = trigger_reason;
    bt_acl_state_t acl_state = bes_bt_me_acl_get_state(bixby_active_device_id);
    if (acl_state.acl_is_connected)
    {
        memcpy(&send_buf[4], acl_state.remote.address, 6);
    }
    tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_BIXBY_STATE, send_buf, sizeof(send_buf)/sizeof(send_buf[0]));
#endif
}

void app_ibrt_bixby_status_send_handle(uint8_t *p_buff, uint16_t length)
{
    LOG_I("[%s]", __func__);
#ifdef IBRT
    if (p_buff)
    {
#ifdef BIXBY_USE_BESTOOL
        if (app_bixby_control_connected_status_get() == true)
        {
            app_bixby_voice_channel_terminate();
        }
#endif
        bixby_voice_info.bixby_enable = p_buff[0];
        nv_record_bixby_model_file_update_language((BIXBY_MODEL_LANGUAGE_E)p_buff[1]);
        resume_bixby_flag = p_buff[2];
        bt_bdaddr_t bdaddr;
        memcpy(bdaddr.address, &p_buff[4], 6);
        bt_acl_state_t acl_state = bes_bt_me_acl_get_state_by_address(&bdaddr);
        bixby_active_device_id = acl_state.device_id;
    }
#endif
}

void app_ibrt_bixby_status_send_rsp_timeout_handle(uint8_t *p_buff, uint16_t length)
{
    LOG_I("[%s] role:%d, bixby_enable:%d", __func__, bts_ui_role_is_slave(), bixby_voice_info.bixby_enable);
#ifdef IBRT
    if (p_buff && p_buff[3] == BIXBY_SHARE_INFO_TRIGGER_REASON_TWS_SWITCH)
    {
        bts_tws_if_switch_prepare_done(IBRT_ROLE_SWITCH_USER_AI, AI_SPEC_BIXBY);
    }
#endif
}

void app_ibrt_bixby_status_send_rsp_handle(uint8_t *p_buff, uint16_t length)
{
    LOG_I("[%s]", __func__);
#ifdef IBRT
    if (p_buff && p_buff[3] == BIXBY_SHARE_INFO_TRIGGER_REASON_TWS_SWITCH)
    {
        bts_tws_if_switch_prepare_done(IBRT_ROLE_SWITCH_USER_AI, AI_SPEC_BIXBY);
    }
#endif
}

bool app_bixby_start_role_switch_handle(uint32_t *wait_ms)
{
    bool ret_need_prepare_rw = false;
    bool ui_slave = bts_ui_role_is_slave();
    LOG_I("[%s] role:%d, bixby_enable:%d resume_flag:%d device_id:%d", __func__, ui_slave,
            bixby_voice_info.bixby_enable, resume_bixby_flag, bixby_active_device_id);

    if (!ui_slave)
    {
        app_ai_set_role_switching(true, AI_SPEC_BIXBY);
#ifdef BIXBY_USE_BESTOOL
        if (app_bixby_control_connected_status_get() == true)
        {
            app_bixby_voice_channel_terminate();
        }
#endif
        app_ibrt_bixby_status_send(BIXBY_SHARE_INFO_TRIGGER_REASON_TWS_SWITCH);
        *wait_ms = APP_BIXBY_TWS_ROLE_SWITCH_PREPARE_TIMEOUT_VALUE;
        ret_need_prepare_rw = true;
    }
    return ret_need_prepare_rw;
}

void app_bixby_role_switch_done_handle(void)
{
    bool ui_slave = bts_ui_role_is_slave();
    LOG_I("[%s] role:%d, bixby_enable:%d resume_flag:%d device_id:%d", __func__, ui_slave,
            bixby_voice_info.bixby_enable, resume_bixby_flag, bixby_active_device_id);
    app_ai_set_role_switching(false, AI_SPEC_BIXBY);

    if (!ui_slave)
    {
        if (bixby_voice_info.bixby_enable || resume_bixby_flag)
        {
            app_bixby_on(true);
        }
    }
    else
    {
        app_bixby_off(true);
#ifdef BIXBY_USE_BESTOOL
        uint8_t reason = BIXBY_UPSTREAM_ROLE_SWITCH_TERMINATE;
        app_bixby_control_notify_upstream_end_msg(reason, 0);
#endif
    }
}

void app_bixby_on_resume_handle(void)
{
    LOG_I("app_bixby_on_resume_handle");
    if (resume_bixby_flag && !bts_ui_role_is_slave())
    {
        app_bixby_on(false);
        resume_bixby_flag = false;
    }
}

void app_bixby_on_suspend_handle(void)
{
    LOG_I("app_bixby_on_suspend_handle");
    bool bixby_status = app_bixby_enable_status_get();
    app_bixby_off(false);
    app_bixby_resume_flag_set(bixby_status);
#ifdef BIXBY_USE_BESTOOL
    uint8_t reason = BIXBY_UPSTREAM_SCO_TERMINATE;
    app_bixby_control_notify_upstream_end_msg(reason, 0);
#endif

    if (!bts_ui_role_is_slave())
    {
        app_ibrt_bixby_status_send(BIXBY_SHARE_INFO_TRIGGER_REASON_SYNC);
    }
}

void app_bixby_set_active_device_id(uint8_t device_id)
{
    LOG_I("bixby active device_id:%d", device_id);
    bixby_active_device_id = device_id;
}

void app_bixby_resume_flag_set(uint8_t resume_flag)
{
    LOG_I("app_bixby_resume_flag_set:%d", resume_flag);
    resume_bixby_flag = resume_flag;
}

bool app_bixby_enable_status_get(void)
{
    return bixby_voice_info.bixby_enable;
}

/***************************************************************************************

**                          Bixby Interfaces for Customer User                        **

****************************************************************************************/

/*****************************************************************************
 Prototype    : app_bixby_on
 Description  : enable bixby function. After open bixby, then it starts to detect hibixby hotword.
                Customer UI calls it, Need call it at both earbuds side. For two scenario, customer ui will call it:
                scenario#1: when wearable rfcomm connected, if previous bixby is enalbe, call it in spp connected event.
                scenario#2: user open bixby button in wearable app, then call it.
 Input        : role_switch_flag - check whether it is role switch procedure.
                                    false: user control to open bixby funciton, it is passed by external customer UI.
                                    true:  role switch cause to switch on bixby internally, it is passed by BES internal SDK.
 Output       : None
 Return Value : true - success; false - failure.
 Calls        :
 Called By    :

 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
bool app_bixby_on(bool role_switch_flag)
{
    LOG_I("app_bixby_on");
    bool acl_is_connected = false;
    bt_acl_state_t acl_state = bes_bt_me_acl_get_state(bixby_active_device_id);
    if (acl_state.acl_is_connected)
    {
        acl_is_connected = true;
    }
    if (!acl_is_connected || app_ai_is_sco_mode())
    {
        TRACE(0, "ACL link not connected or in sco mode, later resume bixby!!!");
        resume_bixby_flag = true;
        return false;
    }

    // case 1: if resume_bixby_flag = true, force to enable bixby.
    // case 2: if role_switch_flag = true, force to enable bixby.
    if ((false == role_switch_flag) && (false == resume_bixby_flag))
    {
        if (bixby_voice_info.bixby_enable)
        {
            LOG_W("bixby has been enabled!");
            return 0;
        }
    }

    if (app_ai_voice_is_mic_open())
    {
        app_ai_voice_stream_control(false, app_ai_voice_get_user_from_spec(AI_SPEC_BIXBY));
    }
    boot ui_slave = bts_ui_role_is_slave();
    if (!ui_slave)
    {
        #ifdef __THIRDPARTY
        app_ai_if_thirdparty_event_handle(THIRDPARTY_FUNC_KWS, THIRDPARTY_AI_CONNECT, AI_SPEC_BIXBY);
        #endif
        app_ai_voice_set_active_flag(AIV_USER_SSB, true);
        app_ai_voice_stream_control(true, app_ai_voice_get_user_from_spec(AI_SPEC_BIXBY));
    }

    // Based on SS UI, the logic is more simple to only set bixby_enable flag in master bud side 
    // and sync it to peer earbud when doing role-switch.
    if (!ui_slave)
    {
        bixby_voice_info.bixby_enable = true;
        app_bixby_voice_env_init();
        if (false == role_switch_flag)
        {
            app_ibrt_bixby_status_send(BIXBY_SHARE_INFO_TRIGGER_REASON_SYNC);
        }
    }
    return true;
}

/*****************************************************************************
 Prototype    : app_bixby_off
 Description  : disable bixby function. After disalbe bixby, it will trigger to stop mic capture streaming.
                Customer UI calls it, Need call it at both earbuds side. For two scenario, customer ui will call it:
                scenario#1: user close bixby button in wearable app, then call it.
                scenario#2: buds control spp disconnected, just call it.
 Input        : role_switch_flag - check whether it is role switch procedure.
                                    false: user control to close bixby funciton, it is passed by external customer UI.
                                    true:  role switch cause to switch on bixby internally, it is passed by BES internal SDK.
 Output       : None
 Return Value : true - success; false - failure.
 Calls        :
 Called By    :

 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
bool app_bixby_off(bool role_switch_flag)
{
    LOG_I("app_bixby_off");

    bixby_voice_info.bixby_enable = false;
    app_bixby_voice_env_init();
    resume_bixby_flag = false;
#ifdef BIXBY_USE_BESTOOL
    if (app_bixby_control_connected_status_get() == true)
    {
        app_bixby_voice_channel_terminate();
    }
#endif
    app_ai_voice_set_active_flag(AIV_USER_SSB, false);
    #ifdef __THIRDPARTY
    app_ai_if_thirdparty_event_handle(THIRDPARTY_FUNC_KWS, THIRDPARTY_HW_DETECT_STOP, AI_SPEC_BIXBY);
    app_ai_if_thirdparty_event_handle(THIRDPARTY_FUNC_KWS, THIRDPARTY_AI_DISCONNECT, AI_SPEC_BIXBY);
    #endif
    app_ai_voice_stream_control(false, app_ai_voice_get_user_from_spec(AI_SPEC_BIXBY));
    return true;
}

/*****************************************************************************
 Prototype    : app_bixby_set_language
 Description  : set bixby languange model for detecting algorithm. After update it, Need close bixby and open bixby 
                agian, it will take effect.
 Input        : lang - language mode index.
                        0: BIXBY_MODEL_DEFAULT;
                        1: BIXBY_MODEL_DE_DE;
                        2: BIXBY_MODEL_EN_GB;
                        3: BIXBY_MODEL_EN_US;
                        4: BIXBY_MODEL_ES_ES;
                        5: BIXBY_MODEL_FR_FR;
                        6: BIXBY_MODEL_IT_IT;
                        7: BIXBY_MODEL_KO_KR;
                        8: BIXBY_MODEL_PT_BR;
                        9: BIXBY_MODEL_ZH_CN;
 Output       : None
 Return Value : true - success; false - failure.
 Calls        :
 Called By    :
 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
bool app_bixby_set_language(int lang)
{
    bool ret = nv_record_bixby_model_file_update_language((BIXBY_MODEL_LANGUAGE_E)lang);
    if (ret)
    {
        app_ai_voice_stream_restart(AIV_USER_SSB);
    }
    return ret;
}

/*****************************************************************************
 Prototype    : TwaAudioBixbyWakeup
 Description  : It is implemented by customer UI, add here just in order to pass compile.
 Input        : None
 Output       : None
 Return Value : zero - success; no-zero - failure.
 Calls        :
 Called By    :
 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
__attribute__((weak)) int TwaAudioBixbyWakeup(void)
{
    //TODO: it is implemented by wearable adaptor
    return 0;
}
