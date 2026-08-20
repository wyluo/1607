/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
 * @brief xxx.
 *
 ****************************************************************************/
/****************************** header include ********************************/
#include <stdint.h>

#include "bthost_logger.h"

#include "bluetooth_bt_api.h"
#include "bt_callback_func.h"
#include "app_bt_func.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "app_bt.h"
#include "app_hfp.h"
#include "app_pts_bthost.h"
#include "buf_porting.h"
#include "sdp_i.h"
#include "os_porting.h"

#ifdef BT_SOURCE
#include "bt_source.h"
#endif

#ifdef BLE_HOST_SUPPORT
#if BLE_AUDIO_ENABLED
#include "gaf_media_common.h"
#endif
#ifdef BLE_ISO_ENABLED
#include "ble_iso.h"
#endif
#endif
#ifdef IBRT
#include "bts_bt_conn.h"
#include "bts_core_conn.h"
#include "bts_ibrt_conn.h"
#endif

/***************************** external declaration *****************************/
extern bool app_bt_get_io_capability_for_special_devices(uint16_t connhdl, bt_iocap_requirement_t *p_iocap);

/***************************** macro defination *******************************/

/*****************************  type defination ********************************/

/*****************************  variable defination *****************************/

/*****************************  function declaration ****************************/
static struct BT_CALLBACK_FUNC_T fn = {0};

static bool besbt_cfg_lhdc_v3(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->lhdc_v3;
}

static bool besbt_cfg_a2dp_sink_enable(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->a2dp_sink_enable;
}

static bool besbt_cfg_bt_source_enable(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->bt_source_enable;
}

static bool besbt_cfg_bt_sink_enable(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->bt_sink_enable;
}

static bool besbt_cfg_avdtp_cp_enable(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->avdtp_cp_enable;
}

static bool besbt_cfg_bt_source_48k(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->bt_source_48k;
}

static bool besbt_cfg_mark_some_code_for_fuzz_test(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->mark_some_code_for_fuzz_test;
}

static bool besbt_cfg_use_page_scan_repetition_mode_r1(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->use_page_scan_repetition_mode_r1;
}

static bool besbt_cfg_bt_hid_cod_enable(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->bt_hid_cod_enable;
}

static bool besbt_cfg_supp_l2cap_fixed_chan(void)
{
    return true;
}

static bool besbt_cfg_hsp_enable(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hsp_enable;
}

static bool besbt_cfg_hfp_support_lc3_swb_en(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hfp_support_lc3_swb_en;
}

static bool besbt_cfg_vendor_codec_en(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->vendor_codec_en;
}

static bool besbt_cfg_normal_test_mode_switch(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->normal_test_mode_switch;
}

static bool besbt_cfg_hfp_hf_pts_acs_bv_09_i(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hfp_hf_pts_acs_bv_09_i;
}

static bool besbt_cfg_sniff(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->sniff;
}

static bool besbt_cfg_apple_hf_at_support(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->apple_hf_at_support;
}

static bool besbt_cfg_hf_support_hf_ind_feature(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hf_support_hf_ind_feature;
}

static bool besbt_cfg_hf_dont_support_cli_feature(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hf_dont_support_cli_feature;
}

static bool besbt_cfg_hf_dont_support_enhanced_call(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hf_dont_support_enhanced_call;
}

static bool besbt_cfg_force_use_cvsd(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->force_use_cvsd;
}

static bool besbt_cfg_hfp_ag_pts_ecc(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hfp_ag_pts_ecc;
}

static bool besbt_cfg_hfp_ag_pts_ecs_01(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hfp_ag_pts_ecs_01;
}

static bool besbt_cfg_send_l2cap_echo_req(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->send_l2cap_echo_req;
}

static bool besbt_cfg_support_enre_mode(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->support_enre_mode;
}

bool besbt_cfg_hf_dont_support_3way_call(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->hf_dont_support_3way_call;
}

static bool besbt_cfg_ibrt_enabled(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->ibrt_enabled;
}

static bool besbt_cfg_freeman_enabled(void)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    return bt_host_cfg->freeman_enabled;
}

struct bt_hf_custom_id_t* besbt_get_hf_custom_id(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_get_hf_custom_id();
#else
    return NULL;
#endif
}

POSSIBLY_UNUSED static uint8_t sync_airmode_check_ind_handler(uint8_t voice_setting, bt_bdaddr_t *bdaddr)
{
    uint8_t airmode = 0xff;

    if (!bt_drv_is_esco_auto_accept_support())
    {
        return airmode;
    }

    do{
        uint16_t conhdl = btif_me_get_acl_conn_handle(bdaddr);
        if (conhdl == BT_INVALID_CONN_HANDLE)
        {
            LOG_D("%s: remote addr error",__func__);
            break;
        }

        uint8_t sync_id = bt_drv_reg_op_get_sync_id_by_conhdl(conhdl);
        airmode = bt_drv_reg_op_get_esco_nego_airmode(sync_id);
    }while(0);

    return airmode;
}

void bt_adapter_callback_func_init(void)
{
    fn.int_lock                         = bt_int_lock;
    fn.int_unlock                       = bt_int_unlock;
    fn.lhdc_v3                          = besbt_cfg_lhdc_v3;
    fn.a2dp_sink_enable                 = besbt_cfg_a2dp_sink_enable;
    fn.bt_source_enable                 = besbt_cfg_bt_source_enable;
    fn.bt_sink_enable                   = besbt_cfg_bt_sink_enable;
    fn.avdtp_cp_enable                  = besbt_cfg_avdtp_cp_enable;
    fn.bt_source_48k                    = besbt_cfg_bt_source_48k;
    fn.mark_some_code_for_fuzz_test     = besbt_cfg_mark_some_code_for_fuzz_test;
    fn.use_page_scan_repetition_mode_r1 = besbt_cfg_use_page_scan_repetition_mode_r1;
    fn.bt_hid_cod_enable                = besbt_cfg_bt_hid_cod_enable;
    fn.hfp_support_lc3_swb_en           = besbt_cfg_hfp_support_lc3_swb_en;
    fn.vendor_codec_en                  = besbt_cfg_vendor_codec_en;
    fn.normal_test_mode_switch          = besbt_cfg_normal_test_mode_switch;
    fn.hfp_hf_pts_acs_bv_09_i           = besbt_cfg_hfp_hf_pts_acs_bv_09_i;
    fn.sniff                            = besbt_cfg_sniff;
    fn.apple_hf_at_support              = besbt_cfg_apple_hf_at_support;
    fn.hf_support_hf_ind_feature        = besbt_cfg_hf_support_hf_ind_feature;
    fn.hf_dont_support_cli_feature      = besbt_cfg_hf_dont_support_cli_feature;
    fn.hf_dont_support_enhanced_call    = besbt_cfg_hf_dont_support_enhanced_call;
    fn.hf_dont_support_3way_call        = besbt_cfg_hf_dont_support_3way_call;
    fn.force_use_cvsd                   = besbt_cfg_force_use_cvsd;
    fn.hfp_ag_pts_ecc                   = besbt_cfg_hfp_ag_pts_ecc;
    fn.hfp_ag_pts_ecs_01                = besbt_cfg_hfp_ag_pts_ecs_01;
    fn.send_l2cap_echo_req              = besbt_cfg_send_l2cap_echo_req;
    fn.support_enre_mode                = besbt_cfg_support_enre_mode;
    fn.supp_l2cap_fixed_chan            = besbt_cfg_supp_l2cap_fixed_chan;
    fn.hsp_enable                       = besbt_cfg_hsp_enable;
    fn.ibrt_enabled                     = besbt_cfg_ibrt_enabled;
    fn.freeman_enabled                  = besbt_cfg_freeman_enabled;

    fn.bt_get_address                          = bt_get_local_address;
    fn.bt_get_ble_address                      = bt_get_ble_local_address;
    fn.bt_get_ble_local_name                   = bt_get_ble_local_name;
#if BLE_AUDIO_ENABLED
    fn.iso_rx_buf_malloc                       = gaf_stream_heap_malloc;
    fn.iso_rx_buf_free                         = gaf_stream_heap_free;
#elif BLE_ISO_ENABLED
    fn.iso_rx_buf_malloc                       = app_iso_rx_malloc;
    fn.iso_rx_buf_free                         = app_iso_rx_free;
#endif
    fn.call_func_in_bt_thread                  = app_bt_call_func_in_bt_thread;
    fn.defer_call_in_bt_thread                 = NULL;
    fn.btdrv_reconn                            = btdrv_reconn;
    fn.load_sleep_config                       = btdrv_load_sleep_config;
    fn.is_support_multipoint_ibrt              = bt_drv_is_support_multipoint_ibrt;
    fn.is_bt_thread                            = app_bt_is_besbt_thread;
    fn.bt_get_hf_custom_id                     = besbt_get_hf_custom_id;
#ifndef BLE_ONLY_ENABLED

#if defined(BT_SVC_FW_PRODUCT_GLASSES)
    fn.bt_get_class_of_device                  = app_bt_get_class_of_device_glasses;
#elif defined(BT_SVC_FW_PRODUCT_WATCH)
    fn.bt_get_class_of_device                  = app_bt_get_class_of_device_watch;
#else
    fn.bt_get_class_of_device                  = app_bt_get_class_of_device_headset;
#endif

    fn.read_le_host_chnl_map_cmpl              = NULL;
    fn.get_device_id_byaddr                    = app_bt_get_device_id_byaddr;
    fn.get_io_capability_for_special_devices   = app_bt_get_io_capability_for_special_devices;
    fn.get_io_capability_for_special_services  = app_bt_get_io_capability_for_special_services;
    fn.notify_profile_evt_callback             = app_bt_notify_profile_evt_callback;
    fn.gather_uuid_func_lst[0]                 = sdp_gather_global_service_uuids;
    fn.eir_fill_manufactrue_data_func          = NULL;
#if BLE_AUDIO_ENABLED
    fn.set_device_support_le_audio             = app_bt_set_device_support_le_audio;
#endif

#ifdef BT_SOURCE
    fn.bt_report_source_link_connected         = app_bt_report_source_link_connected;
#endif
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    fn.get_ibrt_role_cb                        = bts_bt_sink_conn_get_ibrt_role;
    fn.io_capbility_request_callback           = bts_bt_conn_io_capbility_request;
    fn.sniff_timeout_handler_ext_fn            = bts_bt_sink_conn_sniff_timeout_handler;
    fn.hci_sync_airmode_check_ind_callback     = sync_airmode_check_ind_handler;
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    fn.conn_remote_is_mobile                   = app_tws_ibrt_remote_is_mobile;
    fn.hf_sco_codec_info_sync                  = app_tws_ibrt_sync_sco_codec_info_v2;
#endif
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    fn.extra_acl_conn_req_update               = app_ui_incoming_extra_conn_req_callback;
    fn.ibrt_rx_data_filter_cb                  = app_tws_ibrt_rx_data_filter_callback;
#endif
#endif
#endif /* BLE_ONLY_ENABLED */

    /// Stack buf callbacks
    fn.stack_buf_malloc_with_ca                = bt_stack_buf_malloc_with_ca;
    fn.stack_buf_free_with_ca                  = bt_stack_buf_free_with_ca;
    fn.stack_buf_check_buf_ava                 = bt_stack_buf_check_buffer_available;
    fn.stack_buf_count_ava_buf                 = bt_stack_buf_count_available_buffers;
    fn.stack_buf_print_statistic               = bt_stack_buf_print_statistic;

    fn.bth_thread_ntf                          = bt_host_thread_notify;

    fn.l2cap_sig_data                          = NULL;

    DEBUG_VERBOSE(0, "bt_register_callback_func");
    bt_register_callback_func(&fn);
}

void bt_adapter_set_extra_acl_conn_req_update(extra_acl_conn_req_callback func)
{
    fn.extra_acl_conn_req_update = func;
}

/**
 * Register bt stack callback functions
 *
*/
void bta_register_bt_sink_callback(void *cbs)
{
    bts_bt_sink_cb_t *p_cbs                         = (bts_bt_sink_cb_t *)cbs;
    fn.l2cap_sdp_disconnect_cb                      = p_cbs->l2cap_sdp_disconnect_callback;
    fn.me_stack_create_acl_failed_cb                = p_cbs->create_acl_failed_callback;
    fn.avrcp_register_notify_send_check_callback    = p_cbs->avrcp_notify_send_callback;
    fn.avrcp_register_notify_resp_check_callback    = p_cbs->avrcp_notify_resp_callback;
    fn.get_ibrt_hci_handle_callback                 = p_cbs->get_ibrt_handle_callback;
}

void bta_register_tws_ibrt_callback(void *cbs)
{
    bts_ibrt_cb_t *p_cbs = (bts_ibrt_cb_t *)cbs;

    fn.avdtp_stream_command_accept_pack = p_cbs->a2dp_command_accept_event;
}

void bt_adapter_register_eir_manufacture_data_callback(void (*cb)(uint8_t *buff, uint32_t *offset))
{
    DEBUG_VERBOSE(0, "%s %p", __func__, cb);
    fn.eir_fill_manufactrue_data_func = cb;
}

void* bth_rom_adapter_bt_fn_get(void)
{
    return (void*)&fn;
}
