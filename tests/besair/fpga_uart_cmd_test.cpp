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
#include "fpga_uart_cmd_test.h"
#include "string.h"
#include "bluetooth_bt_api.h"
#include "bt_drv.h"
#include "stdlib.h"
#include "app_trace_rx.h"

#if defined(IBRT_UI)
#include "app_fpga_test_proxy.h"
#include "bta_tws_ux_api.h"
#endif

#ifdef __IAG_BLE_INCLUDE__
#include "bluetooth_ble_api.h"

#ifdef ENABLE_BUD_TO_BUD_COMMUNICATION
extern "C" bool buds_send_indication(uint8_t conidx, const uint8_t* ptrData, uint32_t length);
extern "C" bool buds_send_notifiction(uint8_t conidx, const uint8_t* ptrData, uint32_t length);
extern "C" bool buds_send_data_via_write_command(uint8_t conidx, uint8_t* ptrData, uint32_t length);
extern "C" bool buds_send_data_via_write_request(uint8_t conidx, uint8_t* ptrData, uint32_t length);
extern "C" void buds_control_ind_ntf(uint8_t conidx, bool isEnable);
extern "C" void aob_tws_send_cmd_to_peer(uint8_t *buf, uint16_t buf_len);
#endif

extern uint8_t ble_global_addr[6];

extern bool app_ble_is_master(void);
#endif


//#define __BLE_AUDIO_TEST__

/*****************************************************************************
 Prototype    : apps_fpga_init_as_master
 Description  : fpga init as master
 Input        : none
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/11/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void  apps_fpga_init_as_master(void)
{
    TRACE(0,"apps_fpga_init_as_master");
    signal_send_to_main_thread(FPGA_TEST_MSG_INIT_AS_MASTER);
}
/*****************************************************************************
 Prototype    : apps_fpga_init_as_slave
 Description  : fpga init as slave
 Input        : none
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/11/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void  apps_fpga_init_as_slave(void)
{
    TRACE(0,"apps_fpga_init_as_slave");
    signal_send_to_main_thread(FPGA_TEST_MSG_INIT_AS_SLAVE);
}

void  apps_fpga_ux_init_as_master(void)
{
    TRACE(0,"apps_fpga_ux_init_as_master");
    signal_send_to_main_thread(FPGA_UX_TEST_MSG_INIT_AS_MASTER);
}

void  apps_fpga_ux_init_as_slave(void)
{
    TRACE(0,"apps_fpga_ux_init_as_slave");
    signal_send_to_main_thread(FPGA_UX_TEST_MSG_INIT_AS_SLAVE);
}

void  apps_fpga_ux_init_as_mobile(void)
{
    TRACE(0,"apps_fpga_ux_init_as_mobile");
    signal_send_to_main_thread(FPGA_UX_TEST_MSG_INIT_AS_MOBILE);
}

/*****************************************************************************
 Prototype    : apps_fpga_init_as_freeman
 Description  : fpga init as freeman
 Input        : none
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/11/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void  apps_fpga_init_as_freeman(void)
{
    TRACE(0,"apps_fpga_init_as_freeman");
    signal_send_to_main_thread(FPGA_TEST_MSG_INIT_AS_FREEMAN);
}
/*****************************************************************************
 Prototype    : apps_fpga_get_uart_buffer
 Description  : get uart buf
 Input        : none
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/2/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
#define PARAM_NUM 4
static char *fpgastr;
static char *fpgabuf[PARAM_NUM];
void apps_fpga_get_uart_buffer()
{
    int i = 0;
    while(i < PARAM_NUM)
    {
        while ((*fpgastr == ' ') || (*fpgastr == '\t') || (*fpgastr == ',')) {
            ++fpgastr;
        }
        fpgabuf[i++] = fpgastr;
        while(*fpgastr &&(*fpgastr != ','))
        {
            ++fpgastr;
        }
        *fpgastr++ = '\0';
    }
}
/*****************************************************************************
 Prototype    : apps_fpga_write_controller_mem_en
 Description  : host cmd write controller mem
 Input        : none
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/2/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

extern void app_bt_write_controller_memory_for_test(uint32_t addr,uint32_t val,uint8_t type);
extern void app_bt_read_controller_memory_for_test(uint32_t addr,uint32_t len,uint8_t type);
void  apps_fpga_write_controller_mem_en(void)
{
    uint8_t type;
    uint32_t addr;
    uint32_t val;

    apps_fpga_get_uart_buffer();
    if((strcmp((const char*)fpgabuf[1],"w4") == 0)||(strcmp((const char*)fpgabuf[1],"W4") == 0))
    {
        type = _32_Bit;
    }else if((strcmp((const char*)fpgabuf[1],"w2") == 0)||(strcmp((const char*)fpgabuf[1],"W2") == 0)){
        type = _16_Bit;
    }else{
        type = _8_Bit;
    }
    addr = (uint32_t)strtoul(fpgabuf[2],NULL,16);
    val = (uint32_t)strtoul(fpgabuf[3], NULL, 16);

    TRACE(0,"%s",__func__);
    app_bt_write_controller_memory_for_test(addr,val,type);
}
/*****************************************************************************
 Prototype    : apps_fpga_read_controller_mem_en
 Description  : host cmd read controller mem
 Input        : none
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/2/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void apps_fpga_read_controller_mem_en(void)
{
    uint8_t type;
    uint32_t addr;
    uint32_t len;

    apps_fpga_get_uart_buffer();
    if((strcmp((const char*)fpgabuf[1],"mem32") == 0)||(strcmp((const char*)fpgabuf[1],"MEM32") == 0))
    {
        type = _32_Bit;
    }else if((strcmp((const char*)fpgabuf[1],"mem16") == 0)||(strcmp((const char*)fpgabuf[1],"MEM16") == 0)){
        type = _16_Bit;
    }else{
        type = _8_Bit;
    }
    addr = (uint32_t)strtoul(fpgabuf[2],NULL,16);
    len = (uint32_t)strtoul(fpgabuf[3], NULL, 16) * 4;

    TRACE(0,"%s",__func__);
    app_bt_read_controller_memory_for_test(addr,len,type);
}

extern uint8_t bt_global_addr[6];
void apps_fpga_pairing_test(void)
{
#if defined(IBRT_UI)
    if ((bt_global_addr[0] & 0x01) == 0)
    {
        app_fpga_test_proxy_entry(TWS_MASTER_PAIRING);
    }
    else
    {
        app_fpga_test_proxy_entry(TWS_SLAVE_PAIRING);
    }
#endif
}

void app_fpga_set_access_mode_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(SET_ACCESS_MODE);
#endif
}

void app_fpga_tws_connect_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(TWS_CONNECT);
#endif
}

void app_fpga_tws_disconnect_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(TWS_DISCONNECT);
#endif
}

void app_fpga_w4_mobile_connect_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(W4_MOBILE_CONNECT);
#endif
}

void app_fpga_mobile_link1_connect_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(MOBILE_LINK_CONNECT,1);
#endif
}

void app_fpga_mobile_link2_connect_test(void)
{
#if defined(IBRT_UI)
   app_fpga_test_proxy_entry(MOBILE_LINK_CONNECT,2);
#endif
}

void app_fpga_mobile_link3_connect_test(void)
{
#if defined(IBRT_UI)
   app_fpga_test_proxy_entry(MOBILE_LINK_CONNECT,3);
#endif
}

void app_fpga_mobile_link1_disconnect_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(MOBILE_LINK_DISCONNECT,1);
#endif
}

void app_fpga_mobile_link2_disconnect_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(MOBILE_LINK_DISCONNECT,2);
#endif
}

void app_fpga_mobile_link3_disconnect_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(MOBILE_LINK_DISCONNECT,3);
#endif
}

void app_fpga_start_ibrt_link1_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(START_LINK_IBRT,1);
#endif
}

void app_fpga_start_ibrt_link2_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(START_LINK_IBRT,2);
#endif
}

void app_fpga_start_ibrt_link3_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(START_LINK_IBRT,3);
#endif
}

void app_fpga_stop_ibrt_link1_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(STOP_LINK_IBRT,1);
#endif
}

void app_fpga_stop_ibrt_link2_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(STOP_LINK_IBRT,2);
#endif
}

void app_fpga_stop_ibrt_link3_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(STOP_LINK_IBRT,3);
#endif
}

void app_fpga_link1_role_switch_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(MOBILE_LINK_RW,1);
#endif
}

void app_fpga_link2_role_switch_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(MOBILE_LINK_RW,2);
#endif
}

void app_fpga_link3_role_switch_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(MOBILE_LINK_RW,3);
#endif
}

void app_fpga_dump_ibrt_conn_info_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(DUMP_IBRT_CONN_INFO);
#endif
}

void apps_fpga_case_open_test(void)
{
#if defined(IBRT_UI)
    bta_tws_box_event_entry(BTA_TWS_OPEN);
#endif
}

void apps_fpga_case_close_test(void)
{
#if defined(IBRT_UI)
    bta_tws_box_event_entry(BTA_TWS_CLOSE);
#endif
}

void apps_fpga_bud_dock_test(void)
{
#if defined(IBRT_UI)
    bta_tws_box_event_entry(BTA_TWS_DOCK);
#endif
}

void apps_fpga_bud_undock_test(void)
{
#if defined(IBRT_UI)
    bta_tws_box_event_entry(BTA_TWS_UNDOCK);
#endif
}

void apps_fpga_bud_wearup_test(void)
{
#if defined(IBRT_UI)
    bta_tws_box_event_entry(BTA_TWS_WEAR_UP);
#endif
}

void apps_fpga_bud_weardown_test(void)
{
#if defined(IBRT_UI)
    bta_tws_box_event_entry(BTA_TWS_WEAR_DOWN);
#endif
}

void apps_fpga_enter_pairing_mode_test(void)
{
#if defined(IBRT_UI)
    bta_tws_enable_pairing_mode(true);
#endif
}

void apps_fpga_free_man_mode_test(void)
{
#if defined(IBRT_UI)
    bta_tws_enable_freeman_mode(true);
#endif
}

void apps_fpga_dump_ibrt_mgr_info_test(void)
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(DUMP_IBRT_MGR_INFO);
#endif
}

void apps_fpga_ibrt_mgr_unit_test()
{
#if defined(IBRT_UI)
    app_fpga_test_proxy_entry(IBRT_MGR_UNIT_TEST);
#endif
}

extern "C" void pmu_reboot(void);
void apps_fpga_reset(void)
{
    pmu_reboot();
}

void app_bt_accessmode_set_for_test(btif_accessible_mode_t mode);

void  apps_fpga_pscan_en(void)
{
    TRACE(0,"apps_fpga_pscan_en");
    app_bt_accessmode_set_for_test(3);
}


void app_bt_adv_mode_set_for_test(uint8_t en);

void  apps_fpga_adv_en(void)
{
    TRACE(0,"apps_fpga_adv_en");
    app_bt_adv_mode_set_for_test(1);
}

void  apps_fpga_open_adv(void)
{
    TRACE(0,"apps_fpga_open_adv");
    bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_FPGA, true);
}

void  apps_fpga_close_adv(void)
{
    TRACE(0,"apps_fpga_close_adv");
    bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_FPGA, false);
}

void  apps_fpga_open_scan(void)
{
    TRACE(0,"apps_fpga_open_scan");
    bes_ble_scan_param_t scan_param = {0};

    scan_param.scanFolicyType = BLE_DEFAULT_SCAN_POLICY;
    scan_param.scanWindowMs   = 10;
    scan_param.scanIntervalMs   = 60;
    bes_ble_gap_start_scan(&scan_param);
}

void  apps_fpga_close_scan(void)
{
    TRACE(0,"apps_fpga_close_scan");
    bes_ble_gap_stop_scan();
}

void  apps_fpga_ble_disconnect(void)
{
    TRACE(0,"apps_fpga_ble_disconnect");
    bes_ble_gap_disconnect_all();
}

/*****************************************************************************
 Prototype    : apps_fpga_init_as_freeman
 Description  : fpga init as freeman
 Input        : none
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/11/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void  apps_fpga_init_as_ibrt_freeman(void)
{
    TRACE(0,"apps_fpga_init_as_ibrt_freeman");
    signal_send_to_main_thread(FPGA_TEST_MSG_INIT_AS_IBRT_FREEMAN);
}

static void  apps_fpga_tws_ble_send_data_to_peer_in_bt_thread(void)
{
#ifdef ENABLE_BUD_TO_BUD_COMMUNICATION
    TRACE(0, "%s", __func__);
    uint8_t test_2[2] = {0x5a, 0xa5};
    aob_tws_send_cmd_to_peer(test_2, sizeof(test_2));
#endif
}

void  apps_fpga_tws_ble_send_data_to_peer(void)
{
    bes_bt_call_custom_function_in_bt_thread(0, 0, 
        (uint32_t)apps_fpga_tws_ble_send_data_to_peer_in_bt_thread);
}

void apps_fpga_trigger_tws_connecting(void)
{
    TRACE(0, "%s", __func__);
#ifdef __BLE_AUDIO_TEST__    
    aob_tws_create_link(AOB_STM_ID_TWS);
#endif
}

void apps_fpga_trigger_tws_disconnecting(void)
{
    TRACE(0, "%s", __func__);
#ifdef __BLE_AUDIO_TEST__    
    aob_tws_req_disconnect(AOB_STM_ID_TWS);
#endif
}

void apps_fpga_trigger_tws_cancel_connecting(void)
{
    TRACE(0, "%s", __func__);
#ifdef __BLE_AUDIO_TEST__    
    aob_tws_stm_cancel_action(AOB_STM_ID_TWS);
#endif
}

void apps_fpga_trigger_connecting_mobile(void)
{
    TRACE(0, "%s", __func__);

    // for test purpose
    bes_ble_bdaddr_t mobile_ble_addr;
    mobile_ble_addr.addr_type = BLE_STATIC_ADDR;

    for (uint8_t i=0; i<6; i++)
    {
        mobile_ble_addr.addr[i] = ble_global_addr[i] - 1;
    }

    if (!app_ble_is_master())
    {
        mobile_ble_addr.addr[0] = ble_global_addr[0];
    }
    bes_ble_gap_start_connect(&mobile_ble_addr, BES_GAP_STATIC_ADDR);
}

void apps_fpga_mobile_connect_master(void)
{
    TRACE(0, "%s", __func__);
    bes_ble_bdaddr_t connect_addr;
    connect_addr.addr_type = BLE_STATIC_ADDR;

    for (uint8_t i=0; i<6; i++)
    {
        connect_addr.addr[i] = ble_global_addr[i] + 1;
    }
    bes_ble_gap_start_connect(&connect_addr, BES_GAP_STATIC_ADDR);
}

void apps_fpga_mobile_connect_slave(void)
{
    TRACE(0, "%s", __func__);
    bes_ble_bdaddr_t connect_addr;
    connect_addr.addr_type = BLE_STATIC_ADDR;

    for (uint8_t i=0; i<6; i++)
    {
        connect_addr.addr[i] = ble_global_addr[i] + 1;
    }
 //   connect_addr[0] = ble_global_addr[0];
    bes_ble_gap_start_connect(&connect_addr, BES_GAP_STATIC_ADDR);
}

void apps_fpga_cleanup_all_connection(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_cleanup_all_connection(AOB_STM_ID_CLEANUP);
#endif
}

void apps_fpga_restore_all_connection(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_restore_create_all_connection(AOB_STM_ID_RESTORE);
#endif
}

void apps_fpga_case_open_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_case_open_handler();
#endif
}

void apps_fpga_case_close_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_case_close_handler();
#endif
}

void apps_fpga_bud_dock_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_bud_dock_handler();
#endif
}

void apps_fpga_bud_undock_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_bud_undock_handler();
#endif
}

void apps_fpga_bud_wearon_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_bud_wearon_handler();
#endif
}

void apps_fpga_bud_wearoff_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_bud_wearoff_handler();
#endif
}

void apps_fpga_bud_low_battery_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_bud_low_battery_handler();
#endif
}

void apps_fpga_bud_pairing_handler(void)
{
#ifdef __BLE_AUDIO_TEST__    
    aob_ux_bud_pairing_handler();
#endif
}

const fpga_uart_handle_t fpga_uart_test_handle[]=
{
    {"fpga_master",apps_fpga_init_as_master},
    {"fpga_slave",apps_fpga_init_as_slave},
    {"fpga_freeman",apps_fpga_init_as_freeman},
    {"fpga_ibrt_freeman",apps_fpga_init_as_ibrt_freeman},
    {"fpga_pscan",apps_fpga_pscan_en},
    {"fpga_adven",apps_fpga_adv_en},
    //cmd format:[FPGA,fpga_wm,type,addr,val]  //eg.[FPGA,fpga_wm,w4,0xd0220050,0xb9b9]
    {"fpga_wm",apps_fpga_write_controller_mem_en},
    //cmd format:[FPGA,fpga_rm,type,addr,len]  //eg.[FPGA,fpga_rm,mem32,0xd0220050,1]
    {"fpga_rm",apps_fpga_read_controller_mem_en},

    {"fpga_tws_ble_send_data_to_peer",apps_fpga_tws_ble_send_data_to_peer},
    {"fpga_open_adv",apps_fpga_open_adv},
    {"fpga_close_adv",apps_fpga_close_adv},
    {"fpga_open_scan",apps_fpga_open_scan},
    {"fpga_close_scan",apps_fpga_close_scan},
    {"fpga_ble_disconnect",apps_fpga_ble_disconnect},
    {"fpga_ux_master",apps_fpga_ux_init_as_master},
    {"fpga_ux_slave",apps_fpga_ux_init_as_slave},
    {"fpga_ux_mobile",apps_fpga_ux_init_as_mobile},
    {"fpga_trigger_tws_connecting",apps_fpga_trigger_tws_connecting},
    {"fpga_trigger_tws_disconnecting",apps_fpga_trigger_tws_disconnecting},
    {"fpga_trigger_tws_cancel_connecting",apps_fpga_trigger_tws_cancel_connecting},
    {"fpga_ux_connecting_mobile",apps_fpga_trigger_connecting_mobile},
    {"fpga_mobile_connect_master",apps_fpga_mobile_connect_master},
    {"fpga_mobile_connect_slave",apps_fpga_mobile_connect_slave},
    {"fpga_cleanup_all_connection",apps_fpga_cleanup_all_connection},
    {"fpga_restore_all_connection",apps_fpga_restore_all_connection},

    {"fpga_ux_case_open",apps_fpga_case_open_handler},
    {"fpga_ux_case_close",apps_fpga_case_close_handler},
    {"fpga_ux_bud_dock",apps_fpga_bud_dock_handler},
    {"fpga_ux_bud_undock",apps_fpga_bud_undock_handler},
    {"fpga_ux_bud_wearon",apps_fpga_bud_wearon_handler},
    {"fpga_ux_bud_wearoff",apps_fpga_bud_wearoff_handler},
    {"fpga_ux_bud_low_battery", apps_fpga_bud_low_battery_handler},
    {"fpga_ux_bud_pairing",apps_fpga_bud_pairing_handler},

    //ibrt connection test
    {"pairing",             apps_fpga_pairing_test},
    {"set_access_mode",     app_fpga_set_access_mode_test},
    {"tws_connect",         app_fpga_tws_connect_test},
    {"tws_disconnect",      app_fpga_tws_disconnect_test},
    {"w4_mobile_connected", app_fpga_w4_mobile_connect_test},
    {"mobile1_connect",     app_fpga_mobile_link1_connect_test},
    {"mobile2_connect",     app_fpga_mobile_link2_connect_test},
    {"mobile3_connect",     app_fpga_mobile_link3_connect_test},
    {"mobile1_disconnect",  app_fpga_mobile_link1_disconnect_test},
    {"mobile2_disconnect",  app_fpga_mobile_link2_disconnect_test},
    {"mobile3_disconnect",  app_fpga_mobile_link3_disconnect_test},
    {"start_mobile1_ibrt",  app_fpga_start_ibrt_link1_test},
    {"start_mobile2_ibrt",  app_fpga_start_ibrt_link2_test},
    {"start_mobile3_ibrt",  app_fpga_start_ibrt_link3_test},
    {"stop_mobile1_ibrt",   app_fpga_stop_ibrt_link1_test},
    {"stop_mobile2_ibrt",   app_fpga_stop_ibrt_link2_test},
    {"stop_mobile3_ibrt",   app_fpga_stop_ibrt_link3_test},
    {"mobile1_role_switch", app_fpga_link1_role_switch_test},
    {"mobile2_role_switch", app_fpga_link2_role_switch_test},
    {"mobile3_role_switch", app_fpga_link3_role_switch_test},
    {"dump_ibrt_conn_info", app_fpga_dump_ibrt_conn_info_test},

    {"open_box",            apps_fpga_case_open_test},
    {"close_box",           apps_fpga_case_close_test},
    {"bud_dock",            apps_fpga_bud_dock_test},
    {"bud_undock",          apps_fpga_bud_undock_test},
    {"bud_wearup",          apps_fpga_bud_wearup_test},
    {"bud_weardown",        apps_fpga_bud_weardown_test},
    {"enter_pairing_mode",  apps_fpga_enter_pairing_mode_test},
    {"free_man_mode",       apps_fpga_free_man_mode_test},
    {"ibrt_mgr_info_test",  apps_fpga_dump_ibrt_mgr_info_test},
    {"fpga_reset",          apps_fpga_reset},
    {"ibrt_mgr_unit_test",  apps_fpga_ibrt_mgr_unit_test},
};

/*****************************************************************************
 Prototype    : fpga_test_find_uart_handle
 Description  : find the test cmd handle
 Input        : uint8_t* buf
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/11/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
fpga_uart_test_function_handle fpga_test_find_uart_handle(unsigned char* buf)
{
    fpga_uart_test_function_handle p = NULL;
    for(uint8_t i = 0; i<sizeof(fpga_uart_test_handle)/sizeof(fpga_uart_handle_t); i++)
    {
        if(strncmp((char*)buf, fpga_uart_test_handle[i].string, strlen(fpga_uart_test_handle[i].string))==0 ||
        strstr(fpga_uart_test_handle[i].string, (char*)buf))
        {
            p = fpga_uart_test_handle[i].function;
            fpgastr = (char*)buf;
            break;
        }
    }
    return p;
}

int fpga_uart_cmd_handler(unsigned char *buf, unsigned int length)
{
    int ret = 0;

    fpga_uart_test_function_handle handl_function = fpga_test_find_uart_handle(buf);
    if(handl_function)
    {
        handl_function();
    }
    else
    {
        ret = -1;
        TRACE(0,"can not find handle function");
    }
    return ret;
}

unsigned int fpga_uart_cmd_callback(unsigned char *buf, unsigned int len)
{
    // Check len
    TRACE(2,"[%s] len = %d", __func__, len);
    fpga_uart_cmd_handler((unsigned char*)buf,strlen((char*)buf));
    return 0;
}

void fpga_uart_cmd_init(void)
{
#ifdef APP_TRACE_RX_ENABLE
    TRACE(0,"fpga uart cmd init");
    app_trace_rx_register("FPGA", fpga_uart_cmd_callback);
#endif
}
