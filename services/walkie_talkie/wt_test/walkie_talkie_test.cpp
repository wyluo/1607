/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "string.h"
#include "cmsis_os.h"
#include "stdlib.h"
#include "hal_trace.h"
#include "nvrecord_extension.h"
#include "app_trace_rx.h"
#include "walkie_talkie_test.h"
#include "walkie_talkie_ble_gap.h"
#include "walkie_talkie_audio.h"
#include "walkie_talkie.h"
#include "walkie_talkie_build_network.h"
#include "walkie_talkie_route.h"
#include "walkie_talkie_network_addr.h"
#include "apps.h"

#ifdef WT_ROUTE_ENABLE
#include "walkie_talkie_route.h"
#endif

#ifdef WT_SUB_NETWORK_ENABLE
#include "walkie_talkie_group.h"
#endif

#ifdef WT_GAP_UNIT_TEST
#include "walkie_talkie_unit_test.h"
#endif

void walkie_talkie_switch2earbud(uint8_t cmdLen, uint8_t *cmdParam)
{
    // TODO:
    //app_switch_mode(NV_APP_EARBUD, true);
}

void wt_test_rt_pt(uint8_t cmdLen, uint8_t *cmdParam)
{
#ifdef WT_ROUTE_ENABLE
    walkie_print_route_table();
#endif
}

static const walkie_talkie_uart_handle_t walkie_talkie_uart_test_handle[] =
{
    {"switch2earbud",       walkie_talkie_switch2earbud},
    {"start_talk",          wt_test_start_talk},
    {"stop_talk",           wt_test_stop_talk},
    {"start_rcv",           wt_test_start_recv_data},
    {"stop_rcv",            wt_test_stop_recv_data},
    {"volume_up",           wt_test_volume_up},
    {"volume_down",         wt_test_volume_down},
    {"wt_white_build",      wt_test_build},
    {"wt_white_confirm",    wt_test_confirm},
    {"wt_white_cancel",     wt_test_cancel},
    {"wt_white_quit",       wt_test_quit},
    {"wt_white_recovery",   wt_test_recovery},
    {"wt_white_two",        wt_test_buildTwo},
    {"wt_white_leave",      wt_test_leave},
    {"wt_white_enter",      wt_test_enter},
    {"wt_white_key",        wt_test_auto},
    {"wt_route_pt",         wt_test_rt_pt},
#ifdef WT_GAP_UNIT_TEST
    {"wt_custom_EA",        wt_test_EA},
    {"wt_custom_PA",        wt_test_PA},
    {"wt_set_topo_type",     wt_test_set_tope},
#ifdef WT_SUB_NETWORK_ENABLE
    {"wt_sub_leave",        wt_sub_test_leave},
    {"wt_sub_quit",         wt_sub_test_quit},
    {"wt_sub_enter",        wt_sub_test_enter},
    {"wt_sub_config",       wt_sub_test_config},
#endif
    {"wt_srv_exchane_per",  wt_test_srv_exchane_per},
    {"wt_srv_reinit_per",   wt_test_srv_reinit_per},
    {"wt_input_netwrok",    wt_test_input},
    {"wt_set_adv_coded",    wt_set_adv_params},
    {"wt_set_and_restart",  wt_set_restart},
    {"wt_pub_into",         wt_test_into_public},
    {"wt_pub_exit",         wt_test_exit_public},
    {"adv_start",           wt_test_start_adv},
    {"adv_stop",            wt_test_stop_adv},
    {"adv_update_prim_cfg",   wt_test_update_adv_prim_cfg},
    {"adv_update_peroid_cfg",   wt_test_update_adv_period_cfg},
    {"scan_start",  wt_test_start_scan},
    {"scan_stop",   wt_test_stop_scan},
    {"scan_update_param_1m",   wt_test_set_scan_param_1m},
    {"stop_sync",   wt_test_stop_per_sync},
#endif
};

wt_uart_test_func walkie_talkie_test_find_uart_handle(
        unsigned char* buf, const walkie_talkie_uart_handle_t func_tbl[],uint32_t tbl_size)
{
    wt_uart_test_func p = NULL;

    for(uint32_t i = 0; i < tbl_size; i++)
    {
        const char *str = func_tbl[i].string;
        if (strncmp((char*)buf, str, strlen(str)) == 0 || strstr(str, (char*)buf))
        {
            TRACE(1, "WT cmd:%s", str);
            p = func_tbl[i].function;
            break;
        }
    }

    return p;
}

int wt_test_uart_cmd_handler(
    unsigned char *buf, unsigned int length,const walkie_talkie_uart_handle_t func_tbl[],uint32_t tbl_size)
{
    int ret = 0;
    unsigned char* buf_param = NULL;
    uint8_t len=0;
    buf_param = (unsigned char *)strstr((char*)buf, (char*)",");

    if(buf_param != NULL)
    {
        *buf_param = '\0';
        len = length - (buf_param - buf) - 1;
        buf_param++;
    }

    wt_uart_test_func handler =
        walkie_talkie_test_find_uart_handle(buf,func_tbl,tbl_size);
    if(handler)
    {
        handler(len,buf_param);
    }
    else
    {
        ret = -1;
        TRACE(0,"can not find handle function");
    }

    return ret;
}

unsigned int walkie_talkie_uart_cmd_callback(unsigned char *cmd, unsigned int cmd_length)
{
    POSSIBLY_UNUSED int param_len = 0;
    char* cmd_param = NULL;
    char* cmd_end = (char *)cmd + cmd_length;

    cmd_param = strstr((char*)cmd, (char*)"|");

    if (cmd_param)
    {
        *cmd_param = '\0';
        cmd_length = cmd_param - (char *)cmd;
        cmd_param += 1;

        param_len = cmd_end - cmd_param;
    }

    wt_test_uart_cmd_handler((unsigned char*)cmd,
        strlen((char*)cmd),walkie_talkie_uart_test_handle,ARRAY_SIZE(walkie_talkie_uart_test_handle));

    return 0;
}

void wt_test_uart_cmd_init(void)
{
#ifdef APP_TRACE_RX_ENABLE
    TRACE(0,"wt_test_uart_cmd_init");
    app_trace_rx_register("WT", walkie_talkie_uart_cmd_callback);
#endif
}

void wt_test_start_talk(uint8_t cmdLen, uint8_t *cmdParam)
{
    walkie_talkie_start_capture();
}

void wt_test_stop_talk(uint8_t cmdLen, uint8_t *cmdParam)
{
    walkie_talkie_stop_capture();
}

void wt_test_start_recv_data(uint8_t cmdLen, uint8_t *cmdParam)
{
    walkie_talkie_start_recv_data();
}

void wt_test_stop_recv_data(uint8_t cmdLen, uint8_t *cmdParam)
{
    walkie_talkie_stop_recv_data();
}

void wt_test_volume_up(uint8_t cmdLen, uint8_t *cmdParam)
{
    walkie_talkie_volume_up();
}

void wt_test_volume_down(uint8_t cmdLen, uint8_t *cmdParam)
{
    walkie_talkie_volume_down();
}

void wt_test_build(uint8_t cmdLen, uint8_t *cmdParam)
{
    uint8_t test[8]={0};
    wt_network_build(WT_NW_TYPE_MULTIPLE, -120, test);
}

void wt_test_auto(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_build_by_key(-120, 1);
}

void wt_test_buildTwo(uint8_t cmdLen, uint8_t *cmdParam)
{
}

void wt_test_confirm(uint8_t cmdLen, uint8_t *cmdParam)
{
    char *para_buf = (char *)cmdParam;
    int white_list_size = 0;
    if((para_buf) && (cmdLen)){
        sscanf(para_buf, "%d", &white_list_size);
    }
    wt_network_build_confirm(wt_auto_build_net_addr, white_list_size);
}


void wt_test_recovery(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_rebuild(WT_NW_TYPE_MULTIPLE,
                       wt_auto_build_net_addr,
                       sizeof(wt_auto_build_net_addr),
                       wt_auto_build_net_addr);
}

void wt_test_enter(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_resume(wt_network_get_status()->network_id);
}

void wt_test_leave(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_pause(wt_network_get_status()->network_id);
}

void wt_test_quit(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_quit(wt_network_get_status()->network_id);
}

void wt_test_cancel(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_build_cancel(WT_NW_TYPE_MULTIPLE);
}

void  wt_test_EA(uint8_t cmdLen, uint8_t *cmdParam)
{
    uint8_t data[] = {7, 7};
    wt_EA_send_customer_data(0x11113333, 0x55, data, sizeof(data));
}

void  wt_test_PA(uint8_t cmdLen, uint8_t *cmdParam)
{
    uint8_t data[] = {8, 8};
    wt_PA_send_customer_data(0x22224444, 0x66, data, sizeof(data));
}

#ifdef WT_SUB_NETWORK_ENABLE

void wt_sub_test_quit(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_group_quit(wt_network_get_status()->network_id, wt_network_get_status()->group_id);
}

void wt_sub_test_leave(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_group_leave(wt_network_get_status()->network_id, wt_network_get_status()->group_id);
}

void wt_sub_test_enter(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_group_enter(wt_network_get_status()->network_id, wt_network_get_status()->group_id);
}

void wt_sub_test_config(uint8_t cmdLen, uint8_t *cmdParam)
{
    WT_MEMBER_T mem[]=
    {
        {{0xba, 0x99, 0x77, 0x55, 0x33, 0x11}},
        {{0xbd, 0x99, 0x77, 0x55, 0x33, 0x11}}
    };
    wt_group_config(0x1234, mem, 2, 0);
}
#endif

void wt_test_srv_exchane_per(uint8_t cmdLen, uint8_t *cmdParam)
{
    //walkie_talkie_srv_deinit();
    walkie_set_audio_streaming_adv_type(WALKIE_GAP_PER_ADV);
    //walkie_talkie_srv_reinit();
}

void wt_test_srv_reinit_per(uint8_t cmdLen, uint8_t *cmdParam)
{
    walkie_talkie_srv_deinit();
    walkie_set_audio_streaming_adv_type(WALKIE_GAP_PER_ADV);
    walkie_talkie_srv_reinit();
}

void wt_test_input(uint8_t cmdLen, uint8_t *cmdParam)
{
    uint8_t addr[60] = {0};
    uint8_t len = 0;
    for (uint8_t i = 2; i < cmdLen; i++)
    {
        if(cmdParam[i] >= '0' && cmdParam[i] <= '9')
        {
            cmdParam[i] -= '0';
        }
        else if(cmdParam[i] >= 'a' && cmdParam[i] <= 'f')
        {
            cmdParam[i] -= 'a';
            cmdParam[i] += 10;
        }
        else if(cmdParam[i] >= 'A' && cmdParam[i] <= 'F')
        {
            cmdParam[i] -= 'A';
            cmdParam[i] += 10;
        }
        if((i % 2) && (len < 60))
        {
            addr[len++] = cmdParam[i-1] << 4 | cmdParam[i];
        }
    }

    wt_network_rebuild(WT_NW_TYPE_MULTIPLE, addr, len, NULL);
    TRACE(0, "W-T-Test:");
    DUMP8("%x", addr, len);
    DUMP8("%x", &cmdParam[2], cmdLen - 2);
}

void wt_set_adv_params(uint8_t cmdLen, uint8_t *cmdParam)
{
    char *para_buf = (char *)cmdParam;
    int adv_coded = 0;
    int per_interval = 0;
    int ext_interval = 0;
    if((para_buf) && (cmdLen)){
        TRACE(0, "[%s][%d]data: %s", __FUNCTION__, __LINE__, para_buf);
        sscanf(para_buf, "%d,%d,%d", &adv_coded,&per_interval,&ext_interval);
    }
    walkie_ble_gap_deinit();
    TRACE(0,"W-T-Test: %d %d %d", adv_coded,per_interval,ext_interval);
    walkie_set_adv_coded_params(adv_coded,per_interval,ext_interval);
    walkie_ble_gap_reinit();
}

void wt_set_restart(uint8_t cmdLen, uint8_t *cmdParam)
{
     walkie_ble_gap_reinit();
     osDelay(100);
     walkie_talkie_srv_reinit();
}

void wt_test_into_public(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_into_public();
}

void wt_test_exit_public(uint8_t cmdLen, uint8_t *cmdParam)
{
    wt_network_exit_public();
}

static uint8_t wt_net_type = 0xff;
void wt_test_set_tope(uint8_t cmd_len, uint8_t *cmd_param)
{
    wt_net_type = cmd_param[0] - '0';
    wt_network_rebuild(WT_NW_TYPE_MULTIPLE,
                       wt_auto_build_net_addr,
                       sizeof(wt_auto_build_net_addr),
                       wt_auto_build_net_addr);
}

bool wt_test_net_tope(uint8_t short_addr)
{
    if(short_addr >= WALKIE_DEVICE_MAX)
    {
        return false;
    }

    if(wt_net_type == 0xff)
    {
        return true;
    }

    uint8_t my_src = wt_white_list_get_my_short_addr();
    if(wt_net_type == 0 && (my_src + 1 == short_addr || my_src - 1 == short_addr))
    {
        return true;
    }
    else if(wt_net_type == 1 && ( my_src == 3 || short_addr == 3))
    {
        return true;
    }
    else if(wt_net_type == 2 && short_addr < 6 && my_src < 6)
    {
        uint8_t temp_addr = 0xff;
        temp_addr = my_src - 1;
        if(temp_addr == 0xff)
        {
            temp_addr = 5;
        }
        if(temp_addr == short_addr)
        {
            return true;
        }
        temp_addr = my_src + 1;
        if(temp_addr >= 6)
        {
            temp_addr = 0;
        }
        if(temp_addr == short_addr)
        {
            return true;
        }
    }

    return false;
}