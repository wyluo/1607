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
#include "bthost_logger.h"

#include <stdio.h>
#include <stdlib.h>
#include "string.h"
#include "cmsis_os.h"
#include "hal_uart.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "lockcqueue.h"
#include "hal_cmu.h"
#include "hal_chipid.h"
#include "bth_ef.h"
#include "analog.h"
#include "apps.h"
#include "app_thread.h"
#include "app_status_ind.h"
#include "app_utils.h"
#include "app_bt_stream.h"
#include "app_a2dp.h"
#include "app_hfp.h"
#include "nvrecord_dev.h"
#include "nvrecord_ble.h"
#include "tgt_hardware.h"
#include "hfp_api.h"
#include "app_bt_func.h"
#include "bt_if.h"
#include "sco_api.h"
#include "dip_api.h"
#include "dip_i.h"
#include "sdp_api.h"
#include "spp_api.h"
#include "bth_rom_init.h"
#include "hci_i.h"
#include "bt_drv_reg_op.h"
#include "buf_porting.h"
#include "cobuf.h"
#include "co_timer.h"
#ifdef BTH_BSP_HCI_NEW
#include "hci_transport_if.h"
#else
#include "intersyshci.h"
#endif

#if defined(WIFI_BT_COEX_SERVICE)
#include "coex_service_main.h"
#endif

#if defined(NEARLINK_HOST_SUPPORT)
#include "near_app.h"
#endif

#ifdef BLE_HOST_SUPPORT
#include "app_ble.h"
#endif

#if defined(BT_HID_DEVICE)
#include "app_hid_device.h"
#endif

#if defined(BT_HID_HOST)
#include "app_hid_host.h"
#endif

#ifdef BT_DIP_SUPPORT
#include "app_dip.h"
#include "bt_dip_types.h"
#endif

#ifdef TEST_OVER_THE_AIR_ENANBLED
#include "app_tota.h"
#endif

extern "C" {
#ifdef __IAG_BLE_INCLUDE__
#include "bluetooth_ble_api.h"
#endif

#ifdef TX_RX_PCM_MASK
#include "hal_intersys.h"
#include "app_audio.h"
#include "app_bt_stream.h"
#endif

#include "bt_drv_interface.h"
#include "app_btgatt.h"
#include "l2cap_api.h"

#ifdef __AI_VOICE__
#include "app_ai_if.h"
#endif
} /// extern "C"

#include "besbt.h"
#include "cqueue.h"
#include "app_bt.h"
#include "btapp.h"

#if defined(BT_SOURCE)
#include "bt_source.h"
#endif

#if defined(BT_MAP_SUPPORT)
#include "app_map.h"
#endif

#ifdef TILE_DATAPATH
#include "tile_target_ble.h"
#endif

#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#endif

#ifdef GFPS_ENABLED
#include "gfps.h"
#endif

#ifdef WATCH_AI_ENABLED
#include "app_ai_control.h"
#endif

#ifdef FINDMY_ENABLED
#include "findmy_internal.h"
#endif

#if LOCAL_AUDIO_SUPPORT
#include "app_local_audio_stream_handler.h"
#endif //LOCAL_AUDIO_SUPPORT

#ifdef IOS_IAP2_BLUETOOTH
#include "iap2_service_if.h"
#endif

#if defined(__GATT_OVER_BR_EDR__) && !defined (BLE_HOST_SUPPORT)
#include "gatt_service.h"
#endif

#ifdef BQB_PROFILE_TEST
#include "app_pts_bthost.h"
#endif

extern void app_bt_host_cmd_init(void);
//extern void app_pts_cmd_init(void);
typedef void (*BT_CALL_IN_APP_THREAD_CB_T)(uint32_t, uint32_t, uint32_t, uint32_t);

static void (*g_notify_tws_txrx_handler)(void) = NULL;

#if defined(BTH_BSP_HCI_NEW)
static struct hci_tl_if_cfg bth_hci_cfg;
#endif

static bthost_cfg_t bthost_info =
{
/********************** BASIC ************************/
    .checker_logging_interval = 10000,
    .sniff = true,
#if defined(BT_DONT_AUTO_REPORT_DELAY_REPORT)
    .dont_auto_report_delay_report = true,
#else
    .dont_auto_report_delay_report = false,
#endif
#if defined(SCO_ADD_CUSTOMER_CODEC)
    .vendor_codec_en = true,
#else
    .vendor_codec_en = false,
#endif
#if defined(SCO_FORCE_CVSD)
    .force_use_cvsd = true,
#else
    .force_use_cvsd = false,
#endif
#if defined(BT_OBEX_SUPPORT)
    .support_enre_mode = true,
#else
    .support_enre_mode = false,
#endif
#ifdef BT_DISC_ACL_AFTER_AUTH_KEY_MISSING
    .disc_acl_after_auth_key_missing = true,
#else
    .disc_acl_after_auth_key_missing = false,
#endif
#ifdef USE_PAGE_SCAN_REPETITION_MODE_R1
    .use_page_scan_repetition_mode_r1 = true,
#else
    .use_page_scan_repetition_mode_r1 = false,
#endif
#ifdef NORMAL_TEST_MODE_SWITCH
    .normal_test_mode_switch = true,
#else
    .normal_test_mode_switch = false,
#endif
    .mark_some_code_for_fuzz_test = false,
    .pts_test_dont_bt_role_switch = false,
#ifdef BT_SOURCE
    .bt_source_enable = true,
#else
    .bt_source_enable = false,
#endif
    .bt_sink_enable = true,

/********************** L2CAP ************************/
    .send_l2cap_echo_req = false,

/********************** A2DP ************************/
#if defined(BT_SOURCE)
    .a2dp_source_enable = true,
#if defined(BT_A2DP_SINK_SOURCE_BOTH_SUPPORT)
    .a2dp_sink_enable = true,
#else
    .a2dp_sink_enable = false,
#endif
#else
    .a2dp_source_enable = false,
#ifdef BT_A2DP_SUPPORT
    .a2dp_sink_enable = true,
#else
    .a2dp_sink_enable = false,
#endif
#endif
#ifdef A2DP_PLAY_STOP_MEDIA_FIRST
    .a2dp_play_stop_media_first = false,
#else
    .a2dp_play_stop_media_first = true,
#endif
#ifdef __A2DP_AVDTP_CP__
    .avdtp_cp_enable = true,
#else
    .avdtp_cp_enable = false,
#endif

#if defined(APP_USB_A2DP_SOURCE)
    .bt_source_48k = true,
#else
    .bt_source_48k = false,
#endif
#if defined (A2DP_LHDC_V3) || defined (A2DP_SOURCE_LHDC_ON)
    .lhdc_v3 = true,
#else
    .lhdc_v3 = false,
#endif
#ifdef BT_DONT_PLAY_MUTE_WHEN_A2DP_STUCK_PATCH
    .dont_play_mute_when_a2dp_stuck = true,
#else
    .dont_play_mute_when_a2dp_stuck = false,
#endif

/********************** AVRCP ************************/
    .avrcp_tg_enable = false,
    .avrcp_ct_enable = true,

/********************** HFP ************************/
    .hfp_ag_enable = false,
    .hfp_cli_enable = true,
#ifdef BT_HFP_DONT_SUPPORT_APPLE_HF_AT_COMMAND
    .apple_hf_at_support = false,
#else
    .apple_hf_at_support = true,
#endif
#ifdef BT_HFP_DONT_SUPPORT_CLI_FEATURE
    .hf_dont_support_cli_feature = true,
#else
    .hf_dont_support_cli_feature = false,
#endif
#ifdef BT_HFP_DONT_SUPPORT_ENHANCED_CALL_FEATURE
    .hf_dont_support_enhanced_call = true,
#else
    .hf_dont_support_enhanced_call = false,
#endif
#ifdef BT_HFP_DONT_SUPPORT_3WAY_CALL_FEATURE
    .hf_dont_support_3way_call = true,
#else
    .hf_dont_support_3way_call = false,
#endif
#if defined(HFP_SUPPORT_LC3_SWB)
    .hfp_support_lc3_swb_en = true,
#else
    .hfp_support_lc3_swb_en = false,
#endif
#ifdef BT_HFP_SUPPORT_HF_INDICATORS_FEATURE
    .hf_support_hf_ind_feature = true,
#else
    .hf_support_hf_ind_feature = false,
#endif
    .hfp_ag_pts_ecs_01 = false,
    .hfp_ag_pts_ecc    = false,
    .hfp_hf_pts_acs_bv_09_i = false,

/********************** HSP ************************/
    .hsp_enable = true,

/********************** HID ************************/
#if defined(BT_HID_HOST) || defined(BT_HID_DEVICE)
    .bt_hid_cod_enable = false,
#else
    .bt_hid_cod_enable = false,
#endif

/********************** BLE ************************/
#if BLE_AUDIO_ENABLED
    .le_audio_enabled = true,
#else
    .le_audio_enabled = false,
#endif

/********************** BLE ************************/
#if defined(BTH_BSP_HCI_NEW)
    .hci_type                       = HCITL_INTERSYS0_TYPE,
#endif
    .hci_buff_trace_enable          = true,
    .hci_buffer_trace_high_enable   = true,
    .hci_trace_enable               = true,
    .hci_a2dp_stream_trace_enable   = false,
    .hci_acl_packet_trace_enable    = true,
    .hci_iso_packet_trace_enable    = true,

/******************** HFP or A2DP********************/
    .need_handle_specially = false,
    .handle_code = 0,

/********************** IBRT **********************/
#ifdef IBRT
    .ibrt_enabled = true,
#else
    .ibrt_enabled = false,
#endif
#ifdef FREEMAN_ENABLED_STERO
    .freeman_enabled = true,
#else
    .freeman_enabled = false,
#endif

};

bthost_cfg_t* bt_host_get_cfg(void)
{
    return &bthost_info;
}

#define APP_BT_MAILBOX_MAX (48)
osMailQDef (app_bt_mailbox, APP_BT_MAILBOX_MAX, APP_BT_MAIL);
static osMailQId app_bt_mailbox = NULL;

static int app_bt_mail_get(APP_BT_MAIL** mail_p);
static int app_bt_mail_free(APP_BT_MAIL* mail_p);

#if defined(GET_PEER_RSSI_ENABLE)
#define GET_PEER_RSSI_CMD_INTERVAL_MS 3000
#endif

#ifndef BESBT_STACK_SIZE
#define BESBT_STACK_SIZE (3326)
#endif

#if (BLE_AUDIO_ENABLED)
#if (BESBT_STACK_SIZE < 3072)
#undef BESBT_STACK_SIZE
#define BESBT_STACK_SIZE 3072
#endif
#endif

/*
 when open the LHDC and lossless enable, need to improve the priority of the btthread.
 because: the a2dp_send_thread Priority is osPriorityHigh, and will alloc many app_bt_mailbox
 when it cant alloc, the RUNTIME_ASSERT will happen
*/

#define BESBT_SEM_COUNT  3
#define BESBT_SEM_INIT   1

#define HCI_HIGH_FREQUENCY_THRESHOLD  15

osSemaphoreId_t besbt_sem_id;
osThreadId besbt_tid = NULL;
void bt_host_thread(void const *argument);
uint8_t host_init_done_flg = 0;
void (*host_init_done_cb)() = NULL;
static int bt_thread_priority = osPriorityHigh;
osThreadDef(bt_host_thread, (osPriorityHigh), 1, (BESBT_STACK_SIZE), "bes_bt_main");

static BESBT_HOOK_HANDLER bt_hook_handler[BESBT_HOOK_USER_QTY] = {0};

void app_bt_set_main_priority(int priority)
{
    bt_thread_priority = priority;

    if (besbt_tid)
    {
        if (bt_thread_priority != (int)osThreadGetPriority(besbt_tid))
        {
            osThreadSetPriority(besbt_tid, (osPriority)bt_thread_priority);
        }
    }
}

int app_bt_get_main_priority(void)
{
    return bt_thread_priority;
}

int Besbt_hook_handler_set(enum BESBT_HOOK_USER_T user, BESBT_HOOK_HANDLER handler)
{
    bt_hook_handler[user]= handler;
    return 0;
}

static void Besbt_hook_proc(void)
{
    uint8_t i;
    for (i=0; i<BESBT_HOOK_USER_QTY; i++){
        if (bt_hook_handler[i]){
            bt_hook_handler[i]();
        }
    }
}

static int app_bt_common_mail_process(APP_BT_MAIL* mail_p)
{
    switch (mail_p->request_id)
    {
#ifdef FPGA
        case BT_Set_Access_Mode_Test_req:
            app_bt_set_access_mode(mail_p->param.BT_Set_Access_Mode_Test_param.mode);
#if !defined(IBRT)
            btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY,
                                                mail_p->param.BT_Set_Access_Mode_Test_param.info.inqInterval,
                                                mail_p->param.BT_Set_Access_Mode_Test_param.info.inqWindow);
            btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY,
                                                mail_p->param.BT_Set_Access_Mode_Test_param.info.pageInterval,
                                                mail_p->param.BT_Set_Access_Mode_Test_param.info.pageWindow);
#endif
            break;
        case BT_Set_Adv_Mode_Test_req:
#if defined(IBRT)
            app_start_ble_adv_for_test();
#endif
            break;
        case Write_Controller_Memory_Test_req:
        {
            btif_me_write_controller_memory(mail_p->param.Write_Controller_Memory_Test_param.addr,
                                                     mail_p->param.Write_Controller_Memory_Test_param.memval,
                                                     mail_p->param.Write_Controller_Memory_Test_param.type);
            break;
        }
        case Read_Controller_Memory_Test_req:
        {
            btif_me_read_controller_memory(mail_p->param.Read_Controller_Memory_Test_param.addr,
                                                     mail_p->param.Read_Controller_Memory_Test_param.len,
                                                     mail_p->param.Read_Controller_Memory_Test_param.type);
            break;
        }
#endif
        case BT_Custom_Func_req:
            if (mail_p->param.BT_Custom_Func_param.func_ptr){
#ifndef BT_SOURCE
                /*DEBUG_INFO(3,"func:0x%08x,param0:0x%08x, param1:0x%08x",
                      mail_p->param.BT_Custom_Func_param.func_ptr,
                      mail_p->param.BT_Custom_Func_param.param0,
                      mail_p->param.BT_Custom_Func_param.param1);*/
#endif
                ((APP_BT_REQ_CUSTOMER_CALl_CB_T)(mail_p->param.BT_Custom_Func_param.func_ptr))(
                    (void *)mail_p->param.BT_Custom_Func_param.param0,
                    (void *)mail_p->param.BT_Custom_Func_param.param1,
                    (void *)mail_p->param.BT_Custom_Func_param.param2,
                    (void *)mail_p->param.BT_Custom_Func_param.param3);
            }
            break;
        default:
            break;
    }

    return 0;
}

void app_bt_mail_crash_dump(void)
{
    int i = 0;
    APP_BT_MAIL *mail_p = NULL;
    uint16_t param_size = 0;

    LOG_E("\n>>>>>> %s (capacity:%d) >>>>>\n", __func__, APP_BT_MAILBOX_MAX);
    while (!app_bt_mail_get(&mail_p))
    {
        LOG_E("app_bt_mail[%d]: src_thread:0x%08x, req_id:%d, param ctx as following:", i, mail_p->src_thread, mail_p->request_id);
#ifdef BLE_ONLY_ENABLED
        param_size = (mail_p->request_id == BT_Custom_Func_req) ? sizeof(((bt_fn_param *)0)->BT_Custom_Func_param): 0;
#else
        param_size = app_bt_func_get_param_size((bt_fn_req)mail_p->request_id);
#endif // BLE_ONLY_ENABLED
        if (param_size)
        {
            DUMP8_E(&mail_p->param, param_size);
        }
        app_bt_mail_free(mail_p);
        i += 1;
    }
    LOG_E("\n<<<<<< %s (actual:%d) <<<<<<\n", __func__, i);

}

int app_bt_mail_alloc(APP_BT_MAIL** mail)
{
    *mail = (APP_BT_MAIL*)osMailAlloc(app_bt_mailbox, 0);
    RUNTIME_ASSERT(*mail, "app_bt_mail_alloc error");
    return 0;
}

int app_bt_mail_send(APP_BT_MAIL* mail)
{
    osStatus status;

    // * actually will assert in app_bt_mail_alloc in advance if osMailAlloc failed (@see `app_bt_mail_alloc`)
    RUNTIME_ASSERT(mail, "osMailAlloc NULL");
    status = osMailPut(app_bt_mailbox, mail);
    RUNTIME_ASSERT(osOK == status, "osMailAlloc Put failed");

    btif_osapi_notify_evm();

    return (int)status;
}

static int app_bt_mail_free(APP_BT_MAIL* mail_p)
{
    osStatus status;

    status = osMailFree(app_bt_mailbox, mail_p);
    RUNTIME_ASSERT(osOK == status, "osMailAlloc Put failed");

    return (int)status;
}

static int app_bt_mail_get(APP_BT_MAIL** mail_p)
{
    osEvent evt;
    evt = osMailGet(app_bt_mailbox, 0);
    if (evt.status == osEventMail) {
        *mail_p = (APP_BT_MAIL *)evt.value.p;
        return 0;
    }
    return -1;
}

static void app_bt_mail_poll(void)
{
    APP_BT_MAIL *mail_p = NULL;
    if (!app_bt_mail_get(&mail_p)){
#ifndef BLE_ONLY_ENABLED
        app_bt_mail_process(mail_p);
#endif
        app_bt_common_mail_process(mail_p);
        app_bt_mail_free(mail_p);
        btif_osapi_notify_evm();
    }
}

int app_bt_mail_init(void)
{
    app_bt_mailbox = osMailCreate(osMailQ(app_bt_mailbox), NULL);
    if (app_bt_mailbox == NULL)  {
        DEBUG_INFO(0,"Failed to Create app_mailbox\n");
        return -1;
    }
    Besbt_hook_handler_set(BESBT_HOOK_USER_1, app_bt_mail_poll);

    return 0;
}

int app_bt_start_custom_function_in_bt_thread(
    uint32_t param0, uint32_t param1, uint32_t funcPtr)
{
    APP_BT_MAIL* mail;
    app_bt_mail_alloc(&mail);
    mail->src_thread = (uint32_t)osThreadGetId();
    mail->request_id = BT_Custom_Func_req;
    mail->param.BT_Custom_Func_param.func_ptr = funcPtr;
    mail->param.BT_Custom_Func_param.param0 = param0;
    mail->param.BT_Custom_Func_param.param1 = param1;
    mail->param.BT_Custom_Func_param.param2 = 0;
    mail->param.BT_Custom_Func_param.param3 = 0;
    app_bt_mail_send(mail);
    return 0;
}

int app_bt_call_func_in_bt_thread(
    uint32_t param0, uint32_t param1, uint32_t param2, uint32_t param3, uint32_t funcPtr)
{
    APP_BT_MAIL* mail;
    app_bt_mail_alloc(&mail);
    mail->src_thread = (uint32_t)osThreadGetId();
    mail->request_id = BT_Custom_Func_req;
    mail->param.BT_Custom_Func_param.func_ptr = funcPtr;
    mail->param.BT_Custom_Func_param.param0 = param0;
    mail->param.BT_Custom_Func_param.param1 = param1;
    mail->param.BT_Custom_Func_param.param2 = param2;
    mail->param.BT_Custom_Func_param.param3 = param3;
    app_bt_mail_send(mail);
    return 0;
}

int app_bt_call_func_in_app_thread(
    uint32_t param0, uint32_t param1, uint32_t param2, uint32_t param3, uint32_t funcPtr)
{
    APP_MESSAGE_BLOCK msg;
    DEBUG_INFO(3, "%s 0x%x", __func__, funcPtr);

    msg.mod_id = APP_MODULE_BT;
    msg.msg_body.message_ptr = funcPtr;
    msg.msg_body.message_Param0 = param0;
    msg.msg_body.message_Param1 = param1;
    msg.msg_body.message_Param2 = param2;
    msg.msg_body.message_Param3 = (float)param3;
    return app_mailbox_put(&msg);
}

#ifdef FPGA
int app_bt_ME_SetAccessibleMode_Fortest(btif_accessible_mode_t mode, const btif_access_mode_info_t *info)
{
#if defined(BLE_ONLY_ENABLED)
    return 0;
#endif

    APP_BT_MAIL* mail;
    app_bt_mail_alloc(&mail);
    mail->src_thread = (uint32_t)osThreadGetId();
    mail->request_id = BT_Set_Access_Mode_Test_req;
    mail->param.BT_Set_Access_Mode_Test_param.mode = mode;
    if (info)
    {
        mail->param.BT_Set_Access_Mode_Test_param.info.inqInterval = info->inqInterval;
        mail->param.BT_Set_Access_Mode_Test_param.info.inqWindow = info->inqWindow;
        mail->param.BT_Set_Access_Mode_Test_param.info.pageInterval = info->pageInterval;
        mail->param.BT_Set_Access_Mode_Test_param.info.pageWindow = info->pageWindow;
    }
    else
    {
        mail->param.BT_Set_Access_Mode_Test_param.info.inqInterval = BTIF_BT_DEFAULT_INQ_SCAN_INTERVAL;
        mail->param.BT_Set_Access_Mode_Test_param.info.inqWindow = BTIF_BT_DEFAULT_INQ_SCAN_WINDOW;
        mail->param.BT_Set_Access_Mode_Test_param.info.pageInterval = BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL;
        mail->param.BT_Set_Access_Mode_Test_param.info.pageWindow = BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW;
    }
    app_bt_mail_send(mail);
    return 0;
}

int app_bt_ME_Set_Advmode_Fortest(uint8_t en)
{
    APP_BT_MAIL* mail;
    app_bt_mail_alloc(&mail);
    mail->src_thread = (uint32_t)osThreadGetId();
    mail->request_id = BT_Set_Adv_Mode_Test_req;
    mail->param.BT_Set_Adv_Mode_Test_param.isEnable = en;
    app_bt_mail_send(mail);
    return 0;
}

int app_bt_ME_Write_Controller_Memory_Fortest(uint32_t addr,uint32_t val,uint8_t type)
{
    APP_BT_MAIL* mail;
    app_bt_mail_alloc(&mail);
    mail->src_thread = (uint32_t)osThreadGetId();
    mail->request_id = Write_Controller_Memory_Test_req;
    mail->param.Write_Controller_Memory_Test_param.addr = addr;
    mail->param.Write_Controller_Memory_Test_param.memval = val;
    mail->param.Write_Controller_Memory_Test_param.type = type;
    app_bt_mail_send(mail);
    return 0;
}

int app_bt_ME_Read_Controller_Memory_Fortest(uint32_t addr,uint32_t len,uint8_t type)
{
    APP_BT_MAIL* mail;
    app_bt_mail_alloc(&mail);
    mail->src_thread = (uint32_t)osThreadGetId();
    mail->request_id = Read_Controller_Memory_Test_req;
    mail->param.Read_Controller_Memory_Test_param.addr = addr;
    mail->param.Read_Controller_Memory_Test_param.len = len;
    mail->param.Read_Controller_Memory_Test_param.type = type;
    app_bt_mail_send(mail);
    return 0;
}
#endif /* FPGA */

int bes_bt_call_func_in_bt_thread(uint32_t param0, uint32_t param1, uint32_t param2, uint32_t param3, uint32_t funcPtr)
{
    return app_bt_call_func_in_bt_thread(param0, param1, param2, param3, funcPtr);
}

int bes_bt_call_custom_function_in_bt_thread(uint32_t param0, uint32_t param1, uint32_t funcPtr)
{
    return app_bt_start_custom_function_in_bt_thread(param0, param1, funcPtr);
}

void gen_bt_addr_for_debug(void)
{
    static const char host[] = TO_STRING(BUILD_HOSTNAME);
    static const char user[] = TO_STRING(BUILD_USERNAME);
    uint32_t hlen, ulen;
    uint32_t i, j;
    uint32_t addr_size = BTIF_BD_ADDR_SIZE;

    hlen = strlen(host);
    ulen = strlen(user);

    DEBUG_VERBOSE(0,"Configured BT addr is:");
    DUMP8_D(bt_global_addr, BT_ADDR_OUTPUT_PRINT_NUM);

    j = 0;
    for (i = 0; i < hlen; i++) {
        bt_global_addr[j++] ^= host[i];
        if (j >= addr_size / 2) {
            j = 0;
        }
    }

    j = addr_size / 2;
    for (i = 0; i < ulen; i++) {
        bt_global_addr[j++] ^= user[i];
        if (j >= addr_size) {
            j = addr_size / 2;
        }
    }

    DEBUG_VERBOSE(0,"Modified debug BT addr is:");
    DUMP8_D(bt_global_addr, BT_ADDR_OUTPUT_PRINT_NUM);
}

static void add_randomness(void)
{
    uint32_t generatedSeed = hal_sys_timer_get();

#if defined (BLE_HOST_SUPPORT)
    //avoid bt address collision low probability
    for (uint8_t index = 0; index < sizeof(ble_global_addr); index++) {
        generatedSeed ^= (((uint32_t)(ble_global_addr[index])) << (hal_sys_timer_get()&0xF));
    }
#else
    for (uint8_t index = 0; index < sizeof(bt_global_addr); index++) {
        generatedSeed ^= (((uint32_t)(bt_global_addr[index])) << (hal_sys_timer_get()&0xF));
    }
#endif

    srand(generatedSeed);
}

#ifndef BLE_ONLY_ENABLED
void(*ada_l2cap_echo_req)(const bt_bdaddr_t* bdaddr, uint8_t sigid, const uint8_t* data, uint8_t len);
void(*ada_l2cap_echo_rsp)(const bt_bdaddr_t* bdaddr,uint8_t sigid, const uint8_t* data, uint8_t len);

void app_bt_l2cap_echo_cus_register(void(*echo_req)(const bt_bdaddr_t* bdaddr, uint8_t sigid, const uint8_t* data, uint8_t len),
                           void(*echo_rsp)(const bt_bdaddr_t* bdaddr,uint8_t sigid, const uint8_t* data, uint8_t len))
{
    ada_l2cap_echo_req = echo_req;
    ada_l2cap_echo_rsp = echo_rsp;
}

static void app_bt_l2cap_process_echo_req_func(const bt_bdaddr_t* bdaddr, uint8_t sigid, const uint8_t* data, uint8_t len)
{
    DEBUG_VERBOSE(0,"process_echo_req rxdata:\n");
    DUMP8_D(data, len);
    if (ada_l2cap_echo_req)
    {
        ada_l2cap_echo_req(bdaddr, sigid, data, len);
        return;
    }

    btif_l2cap_process_echo_req_rewrite_rsp_data(bdaddr, sigid, data, len);
}

static void app_bt_l2cap_fill_in_echo_req_data_func(const bt_bdaddr_t* bdaddr)
{
    DEBUG_VERBOSE(0,"fill_in_echo_req_data data:\n");
    uint8_t echo_data[10] = {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a};
    btif_l2cap_fill_in_echo_req_data(bdaddr, echo_data, sizeof(echo_data), NULL);
}

static void app_bt_l2cap_process_echo_res_func(const bt_bdaddr_t* bdaddr,uint8_t sigid, const uint8_t* data, uint8_t len)
{
    DEBUG_VERBOSE(0,"process_echo_res rxdata: rxlen=%d\n",len);
    DUMP8_D(data, len);

    if (!ada_l2cap_echo_rsp)
    {
        ada_l2cap_echo_rsp(bdaddr, sigid, data, len);
        return;
    }
    //analyze echo data when receive echo res

    btif_l2cap_process_echo_res_analyze_data(bdaddr, sigid, data, len);
}
#endif

WEAK char* app_get_cusom_bt_local_dev_name_pointer(void)
{
    // TODO: customer can define this function on their side
    // to return the pointer of the dev name
    return NULL;
}

static void app_set_bt_host_supp_features(void)
{
    bool le_host_support = false;

#ifdef BLE_HOST_SUPPORT
    le_host_support = true;
#endif // BLE_HOST_SUPPORT

#ifndef BLE_ONLY_ENABLED
    bool sec_conn_host_supp = false;
#if defined(CTKD_ENABLE) && defined(IS_CTKD_OVER_BR_EDR_ENABLED)
    sec_conn_host_supp = true;
#endif // CTKD_ENABLE && IS_CTKD_OVER_BR_EDR_ENABLED
    btif_set_ble_host_support(le_host_support);
    btif_set_secure_connections_host_support(sec_conn_host_supp);
#else  // BLE_ONLY_ENABLED
    gap_send_raw_hci_cmd(HCI_WR_LE_HOST_SUPPORT, sizeof(uint8_t), (uint8_t *)&le_host_support, NULL, NULL);
#endif // end of BLE_ONLY_ENABLED
}

static int app_handle_bt_msg_process(APP_MESSAGE_BODY *bt_msg)
{
    if (bt_msg == NULL || bt_msg->message_ptr == 0)
    {
        DEBUG_ERROR(0, "bt_msg is invalid");
        return -1;
    }

    BT_CALL_IN_APP_THREAD_CB_T func = (BT_CALL_IN_APP_THREAD_CB_T)bt_msg->message_ptr;

    func(bt_msg->message_Param0, bt_msg->message_Param1,
         bt_msg->message_Param2, (uint32_t)bt_msg->message_Param3);

    return 0;
}

bool bt_host_is_ready(void)
{
#ifdef __IAG_BLE_INCLUDE__
    if (host_init_done_flg == (STACK_READY_BT|STACK_READY_BLE))
#else
    if (host_init_done_flg == STACK_READY_BT)
#endif
    {
        return true;
    }

    return false;
}

void bt_host_ready(uint8_t ready_flag)
{
    host_init_done_flg |= ready_flag;

#if defined (__IAG_BLE_INCLUDE__)
    if (host_init_done_flg != (STACK_READY_BT|STACK_READY_BLE))
#else
    if (host_init_done_flg != STACK_READY_BT)
#endif

    {
        return;
    }

    if (host_init_done_cb)
    {
        host_init_done_cb();
    }

#if !defined(BLE_ONLY_ENABLED)
    app_bt_global_handle_init();
#endif

    add_randomness();

#ifdef __HOST_GEN_FULL_ECDH_KEY__
    bt_generate_full_ecdh_key_pair();
    bt_apply_full_ecdh_key_pair();
#else
    bt_generate_ecdh_key_pair();
    bt_apply_ecdh_key_pair();
#endif
}

static void stack_ready_callback(int status)
{
    dev_addr_name devinfo;
    uint32_t clock = 0;

    devinfo.btd_addr = bt_get_local_address();
    devinfo.ble_addr = bt_get_ble_local_address();

    char* pCustomBtLocalDevName = app_get_cusom_bt_local_dev_name_pointer();

    if (NULL == pCustomBtLocalDevName)
    {
        devinfo.localname = bt_get_local_name();
    }
    else
    {
        devinfo.localname = (const char *)pCustomBtLocalDevName;
    }

    devinfo.localname = bt_get_local_name();
    devinfo.ble_name = bt_get_ble_local_name();

#ifndef FPGA
    nvrec_dev_localname_addr_init(&devinfo);
#endif

#ifndef BLE_ONLY_ENABLED
    btif_set_local_name((const unsigned char*)devinfo.localname, strlen(devinfo.localname) + 1);
#endif

    //Change bt local clock aim to avoid pscan using same freq on both side and cause connected by phone at same time.
    //pscan only use CLKN 16-12 to calculate frequency, so use rand() to set CLKN 16-12
    clock = (rand()&0x1F)<<12;
    bt_set_local_clock(clock);

    app_set_bt_host_supp_features();

    app_set_threadhandle(APP_MODULE_BT, app_handle_bt_msg_process);

    bt_host_ready(STACK_READY_BT);
}

static void bt_controller_state_checker(void)
{
    bt_drv_reg_op_controller_state_checker();

    DEBUG_INFO(0, "controller consider host free %d acl_tx_free %d ble_tx_free %d",
        bt_drv_reg_op_currentfreeaclbuf_get(),
        bt_drv_reg_op_get_controller_tx_free_buffer(),
        bt_drv_reg_op_get_controller_ble_tx_free_buffer());
}

enum APP_SYSFREQ_FREQ_T bt_host_sysfreq_get(void)
{
    enum APP_SYSFREQ_FREQ_T sysfreq;

#if !defined(BLE_ONLY_ENABLED)
#ifdef A2DP_CP_ACCEL
        sysfreq = APP_SYSFREQ_26M;
#else
        sysfreq = APP_SYSFREQ_52M;
#endif
#else
        sysfreq = APP_SYSFREQ_26M;
#endif

    if (btif_hci_get_msg_count() > HCI_HIGH_FREQUENCY_THRESHOLD)
    {
        sysfreq = APP_SYSFREQ_104M;
    }

    return sysfreq;
}

void bt_host_thread_notify(void)
{
    osSemaphoreRelease(besbt_sem_id);
#ifdef __BES_OTA_MODE__
    extern void OtaHciBufferInd(void);
    OtaHciBufferInd();
#endif
}

#ifdef BTH_BSP_HCI_NEW
int bt_host_hci_tx_cb(const uint8_t *data, uint16_t len)
{
    if ((!bth_hci_cfg.hci_itf) || (!bth_hci_cfg.hci_itf->tx))
    {
        LOG_E("HCI open fail, %p, %p", bth_hci_cfg.hci_itf, bth_hci_cfg.hci_itf->tx);
        return -1;
    }

    return bth_hci_cfg.hci_itf->tx(data, len);
}

void bt_host_hci_rx_reg_cb(void (*cb)(const uint8_t *data, uint16_t len))
{
    int ret = 0;

    bth_hci_cfg.type    = (hcitl_eif_types)bthost_info.hci_type;
    bth_hci_cfg.rx_user = HCITL_RX_USER_BT_STACK;
    bth_hci_cfg.rx_cb   = cb;
    ret = hci_transport_if_open(&bth_hci_cfg);
    if(ret)
    {
        LOG_E("HCI open fail, ret=%d", ret);
    }
}

#else

int bt_host_hci_tx_cb(const uint8_t *data, uint16_t len)
{
    return bes_hci_send_data(data, len);
}

void bt_host_hci_rx_reg_cb(void (*cb)(const uint8_t *data, uint16_t len))
{
    BESHCI_Open();

    bes_hci_bt_rx_isr(cb);
}

#endif

void bes_bt_osapi_notify_evm(void)
    __attribute__((alias("bt_host_thread_notify")));

void bt_host_thread(void const *argument)
{
    osStatus_t status;
    enum APP_SYSFREQ_FREQ_T sysfreq;
    POSSIBLY_UNUSED uint32_t checkerSysTick = 0;
#if defined(GET_PEER_RSSI_ENABLE)
    uint32_t checkerRssiTick = 0;
#endif

    besbt_tid = osThreadGetId();

    DEBUG_INFO(0, "BESBT_STACK_SIZE %04x %d", BESBT_STACK_SIZE, BESBT_STACK_SIZE);

#if defined( TX_RX_PCM_MASK)
    if(btdrv_is_pcm_mask_enable()==1)
        hal_intersys_mic_open(HAL_INTERSYS_ID_1,store_encode_frame2buff);
#endif

    add_randomness();

#ifndef BLE_ONLY_ENABLED
    btif_set_btstack_chip_config(bt_drv_get_btstack_chip_config());
#endif

    bt_stack_buf_init();

    bt_adapter_callback_func_init();

    bth_ef_nv_open();

    bt_stack_init_t stack_init = {0};
    stack_init.bt_name   = (char *)BT_LOCAL_NAME;
    stack_init.ready_cb  = stack_ready_callback;
    stack_init.init_mode = BT_STACK_MODE_DUAL;
#ifdef BLE_ONLY_ENABLED
    stack_init.init_mode = BT_STACK_MODE_BLE;
#endif
#ifndef BLE_HOST_SUPPORT
    stack_init.init_mode = BT_STACK_MODE_BT;
#endif

    stack_init.hci_tx_cb = bt_host_hci_tx_cb;
    stack_init.hci_reg_rx_cb = bt_host_hci_rx_reg_cb;

#if defined(__GATT_OVER_BR_EDR__)
    stack_init.l2cap_cfg.gatt_over_br_edr = true;
#endif

#if defined(__HFP_ACS_BV17_I__) || (defined(CTKD_ENABLE) && defined(IS_CTKD_OVER_BR_EDR_ENABLED))
    stack_init.l2cap_cfg.smp_over_br_edr = true,
#endif

    stack_init.hci_btc_state_check = bt_controller_state_checker;
    stack_init.hci_trace.hci_buff_trace_enable        = bthost_info.hci_buff_trace_enable;
    stack_init.hci_trace.hci_buffer_trace_high_enable = bthost_info.hci_buffer_trace_high_enable;
    stack_init.hci_trace.hci_trace_enable             = bthost_info.hci_trace_enable;
    stack_init.hci_trace.hci_a2dp_stream_trace_enable = bthost_info.hci_a2dp_stream_trace_enable;
    stack_init.hci_trace.hci_acl_packet_trace_enable  = bthost_info.hci_acl_packet_trace_enable;
    stack_init.hci_trace.hci_iso_packet_trace_enable  = bthost_info.hci_iso_packet_trace_enable;
    stack_init.hci_trace.hci_cmd_tx_timeout_assert    = false;

    bt_stack_init(&stack_init);

#ifdef BLE_HOST_SUPPORT
    bth_ef_nv_record_blerec_init();

    app_ble_init();

#if defined(__GATT_OVER_BR_EDR__)
    gatt_config_t btgatt_cfg = {0};

    btgatt_cfg.gatt_over_br_edr = true;
    gatt_init(&btgatt_cfg);
#endif
#endif /* BLE_HOST_SUPPORT */

#ifndef BLE_ONLY_ENABLED
    app_bt_manager_init();
#endif

    bt_adapter_manager_init();

#ifdef APP_TRACE_RX_ENABLE
    app_bt_host_cmd_init();
#endif
    /* bes stack init */

#if defined(NEARLINK_HOST_SUPPORT)
    near_app_init();
#endif

    bt_drv_register_send_hci_cmd_hander(btif_send_hci_cmd);
    hal_trace_crash_dump_register(HAL_TRACE_CRASH_DUMP_MODULE_BTH, app_bt_host_fault_dump_trace);

    /* hci config */
#if 0
    btif_hci_enable_cmd_evt_debug(true);
    btif_hci_enable_tx_flow_debug(true);
#endif

#ifdef IBRT
    btif_hci_set_start_ibrt_reserve_buff(true);
#endif

#ifndef BLE_ONLY_ENABLED
    btif_sdp_init();
#endif

#if defined(BT_SOURCE)
    if (bthost_info.bt_source_enable)
    {
        /* this init shall be in front of normal profile init */
        app_bt_source_init();
    }
#endif

    /* normal profile init*/
#ifdef BT_AVRCP_SUPPORT
    if (bthost_info.avrcp_ct_enable)
    {
        btif_avrcp_init(NULL, 0, NULL, 0);
        btif_avrcp_set_ct_callback(avrcp_callback_CT);
        if (bthost_info.bt_sink_enable)
        {
            for(int i = 0;i < BT_DEVICE_NUM; i++)
            {
                struct BT_DEVICE_T *curr_device = app_bt_get_device(i);
                curr_device->avrcp_channel = btif_avrcp_get_channel(i);
            }
        }
#ifndef BT_A2DP_SUPPORT
        app_avrcp_init();
#endif
    }
#endif

#ifdef BT_A2DP_SUPPORT
    if (bthost_info.a2dp_sink_enable)
    {
        a2dp_init();
    }
#endif

#ifdef BT_HFP_SUPPORT
    if (bthost_info.hfp_cli_enable)
    {
        app_hfp_init();
    }
#endif

#if defined(BT_MAP_SUPPORT)
    bt_map_init(NULL);
#endif

#ifndef BLE_ONLY_ENABLED
    bt_pairing_init();
#endif

#if defined(BT_HID_DEVICE)
    app_hid_device_init();
#endif

#if defined(BT_HID_HOST)
    app_hid_host_init();
#endif

#ifdef BT_DIP_SUPPORT
    bt_dip_pnp_info_t dip_pnp_info = {
        .vend_id = DIP_VENDOR_ID,
        .prod_id = DIP_PRODUCT_ID,
        .prod_ver = DIP_PRODUCT_VERSION,
        .vend_id_source = DIP_VENDID_SOURCE_BTSIG,
    };
    app_dip_init(&dip_pnp_info);
#endif

#ifdef BT_PBAP_SUPPORT
    app_bt_pbap_init();
#endif

#ifdef BT_OPP_SUPPORT
    app_bt_opp_init();
#endif

#ifdef BT_PAN_SUPPORT
    app_bt_pan_init();
#endif

#ifdef WATCH_AI_ENABLED
    app_watch_ai_init();
#endif

#ifndef BLE_ONLY_ENABLED
    btif_l2cap_echo_init(app_bt_l2cap_process_echo_req_func,
                         app_bt_l2cap_process_echo_res_func,
                         app_bt_l2cap_fill_in_echo_req_data_func);

#ifdef APP_KEY_ENABLE
    bt_key_init();
#endif
#endif

#ifdef TEST_OVER_THE_AIR_ENANBLED
    app_tota_init();
#endif

#ifdef TILE_DATAPATH
    app_tile_init();
#endif

#ifdef GFPS_ENABLED
    gfps_init();
#endif

#ifdef FINDMY_ENABLED
    findmy_init();
#endif

#ifdef __AI_VOICE__
    app_ai_init();
#endif

#ifdef IOS_IAP2_BLUETOOTH
    iap2_service_init();
#endif

#ifdef BTH_IN_ROM
    bth_stack_patch_init();
#endif

#ifdef LOCAL_AUDIO_SUPPORT
    app_local_audio_player_config_init();
    app_local_audio_obj_init();
#endif // LOCAL_AUDIO_SUPPORT

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_init(COEX_SRV_USER_BT);
#endif

#ifdef BQB_PROFILE_TEST
    app_pts_cmd_init();
#endif

    while(1) {
        if (!osSemaphoreGetCount(besbt_sem_id))
        {
            app_sysfreq_req(APP_SYSFREQ_USER_BT_MAIN, APP_SYSFREQ_32K);
        }

        status = osSemaphoreAcquire(besbt_sem_id, osWaitForever);
        if (status != osOK)
        {
            DEBUG_VERBOSE(0, "bthost_thread: osSignalWait fail %d", status);
            continue;
        }

        sysfreq = (enum APP_SYSFREQ_FREQ_T)bt_host_sysfreq_get();
        app_sysfreq_req(APP_SYSFREQ_USER_BT_MAIN, sysfreq);

        //    BESHCI_LOCK_TX();
#ifdef __LOCK_AUDIO_THREAD__
        bool stream_a2dp_sbc_isrun = app_bt_stream_isrun(APP_BT_STREAM_A2DP_SBC);
        if (stream_a2dp_sbc_isrun) {
            af_lock_thread();
        }
#endif

        bt_process_stack_events();

        Besbt_hook_proc();

#ifdef __LOCK_AUDIO_THREAD__
        if (stream_a2dp_sbc_isrun) {
            af_unlock_thread();
        }
#endif

        if (g_notify_tws_txrx_handler)
        {
            g_notify_tws_txrx_handler();
        }

#ifndef BLE_ONLY_ENABLED
        app_check_pending_stop_sniff_op();
        if (bthost_info.checker_logging_interval && TICKS_TO_MS(hal_sys_timer_get() - checkerSysTick) > bthost_info.checker_logging_interval) {
            if (bt_host_is_ready() && !btif_me_get_testmode_enable())
            {
                app_bt_state_checker((int)sysfreq);
            }
            checkerSysTick = hal_sys_timer_get();
        }

#if defined(GET_PEER_RSSI_ENABLE)
        if(TICKS_TO_MS(hal_sys_timer_get()-checkerRssiTick) > GET_PEER_RSSI_CMD_INTERVAL_MS) {
            if (bts_tws_if_is_besaud_connnected())
            {
                app_bt_ibrt_rssi_status_checker();
            }
            checkerRssiTick = hal_sys_timer_get();
        }
#endif
#endif /* BLE_ONLY_ENABLED */
    }
}

void bt_host_config_checker_logging(uint32_t interval)
{
    bthost_info.checker_logging_interval = interval;
    bt_host_thread_notify();
}

bool app_bt_is_besbt_thread(void)
{
    return (osThreadGetId() == besbt_tid);
}

osThreadId app_get_bt_thread_id(void)
{
    return besbt_tid;
}

void bt_host_thread_init(int priority, void (*init_done_cb)())
{
    osSemaphoreAttr_t sem_attr = {0};

    host_init_done_flg = 0;
    bt_thread_priority = priority;
    host_init_done_cb = init_done_cb;

    sem_attr.name = "bthost_semaphore";
    besbt_sem_id = osSemaphoreNew(BESBT_SEM_COUNT, BESBT_SEM_INIT, &sem_attr);

    /* bt */
    besbt_tid = osThreadCreate(osThread(bt_host_thread), NULL);
    DEBUG_VERBOSE(1,"bt_host_thread_id: %p\n", besbt_tid);
    if (besbt_tid)
    {
        if (bt_thread_priority != (int)osThreadGetPriority(besbt_tid))
        {
            osThreadSetPriority(besbt_tid, (osPriority)bt_thread_priority);
        }
    }
}

void bt_host_thread_deinit()
{
    osStatus evt;

    bt_stack_deinit();
    if(besbt_tid)
    {
        evt = osThreadTerminate(besbt_tid);
        if(evt == osOK)
        {
            besbt_tid = NULL;
        }
    }

    if (besbt_sem_id)
    {
        osSemaphoreDelete(besbt_sem_id);
        besbt_sem_id = NULL;
    }
}

void app_bt_register_tws_txrx_handler(void (*cb)(void))
{
    g_notify_tws_txrx_handler = cb;
}
