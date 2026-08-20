/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "app_bt.h"
#include "bluetooth_bt_api.h"

#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_ctrl_thread.h"
#include "bt_drv_interface.h"
#include "besux_cfg.h"

#include "app_tws_ibrt.h"
#include "bts_ibrt_conn.h"
#include "bts_ibrt_link_cmd_handler.h"
#include "bts_ibrt_tws_switch.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bthost_logger.h"

/*****************************************************************************
 Prototype    : app_ibrt_inform_stop_ibrt_mode
 Description  : inform peer device to stop ibrt mode
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_inform_stop_ibrt_mode(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_STOP_IBRT, p_buff, length);
}
/*****************************************************************************
 Prototype    : app_ibrt_stop_ibrt_mode_handler
 Description  : stop ibrt mode handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_stop_ibrt_mode_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    stop_ibrt_info_t stop_ibrt_buffer = *(stop_ibrt_info_t *)p_buff;
    stop_ibrt_rsp_t  stop_ibrt_rsp;
    uint8_t local_ibrt_role;
    uint8_t peer_ibrt_role;

    stop_ibrt_rsp.mobile_addr = stop_ibrt_buffer.mobile_addr;
    stop_ibrt_rsp.opcode = stop_ibrt_buffer.opcode;
    stop_ibrt_rsp.error_code = stop_ibrt_buffer.error_code;
    local_ibrt_role = bts_bt_sink_conn_get_ibrt_role(&stop_ibrt_buffer.mobile_addr);
    peer_ibrt_role = stop_ibrt_buffer.ibrt_role;

    LOG_D("stop_ibrt role: l: %d, p: %d", local_ibrt_role, peer_ibrt_role);

    if (local_ibrt_role != peer_ibrt_role)
    {
        stop_ibrt_rsp.status = APP_TWS_ACCEPT;
        bts_tws_ctrl_send_rsp(APP_TWS_CMD_STOP_IBRT, \
                          rsp_seq, \
                          (uint8_t *)&stop_ibrt_rsp, \
                          sizeof(stop_ibrt_rsp));

        if ((local_ibrt_role == BT_IBRT_MASTER)
            && bts_bt_conn_dev_acl_link_connected(&stop_ibrt_buffer.mobile_addr)
            && bts_tws_if_is_tws_link_connected())

        {
            LOG_D("ibrt_core:ibrt master stop ibrt directly");
            ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&stop_ibrt_buffer.mobile_addr);
            btif_me_stop_ibrt(p_mobile_info->mobile_conhandle, stop_ibrt_buffer.error_code);
        }
    }
    else
    {
        stop_ibrt_rsp.status = APP_TWS_NOT_ACCEPT;
        bts_tws_ctrl_send_rsp(APP_TWS_CMD_STOP_IBRT, \
                          rsp_seq, \
                          (uint8_t *)&stop_ibrt_rsp, \
                          sizeof(stop_ibrt_rsp));
    }
}
/*****************************************************************************
 Prototype    : app_ibrt_stop_ibrt_rsp_handler
 Description  : stop ibrt rsp handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_stop_ibrt_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    stop_ibrt_rsp_t *stop_ibrt_rsp = (stop_ibrt_rsp_t *)p_buff;
    if (stop_ibrt_rsp->status == APP_TWS_ACCEPT)
    {
        if ((bts_bt_sink_conn_get_ibrt_role(&stop_ibrt_rsp->mobile_addr) == BT_IBRT_MASTER)&&
            bts_bt_conn_dev_acl_link_connected(&stop_ibrt_rsp->mobile_addr)&&
            bts_tws_if_is_tws_link_connected())

        {
            //master stop ibrt directly
            ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&stop_ibrt_rsp->mobile_addr);
            LOG_D("ibrt_core:ibrt master stop ibrt");
            btif_me_stop_ibrt(p_mobile_info->mobile_conhandle, stop_ibrt_rsp->error_code);
        }
    }
    else
    {
        app_ibrt_conn_send_ibrt_msg(&stop_ibrt_rsp->mobile_addr,EVT_STOP_IBRT_COMPLETED,IBRT_UI_NOT_ACCEPT, 0);
        LOG_D("ibrt_core:%s peer dev not accept stop ibrt cmd", __func__);
    }
}
/*****************************************************************************
 Prototype    : app_ibrt_stop_ibrt_rsp_timeout_handler
 Description  : stop ibrt rsp timeout handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_stop_ibrt_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    stop_ibrt_info_t *p_stop_ibrt_info = (stop_ibrt_info_t*)p_buff;

    app_ibrt_conn_send_ibrt_msg(&p_stop_ibrt_info->mobile_addr, \
                                     EVT_STOP_IBRT_COMPLETED, \
                                     IBRT_UI_RSP_TIMEOUT, 0);
    LOG_I("ibrt_core:%s",__func__);
}

/*****************************************************************************
 Prototype    : app_ibrt_set_env_cmd
 Description  : set env cmd before ibrt start
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_set_env_cmd(uint8_t *p_buff, uint16_t length)
{
    //only master run here
    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, true);
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SET_ENV, \
                               p_buff, \
                               length);
}
/*****************************************************************************
 Prototype    : app_ibrt_set_env_cmd_handler
 Description  : set_env_cmd_handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_set_env_cmd_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    //only slave run here, slave should set env firstly
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    set_env_info_t set_env_info = {0,};

    memcpy(&set_env_info, p_buff, length);
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(&set_env_info.mobile_addr);
    if (curr_device && curr_device->acl_conn_hdl != BT_INVALID_CONN_HANDLE && curr_device->acl_conn_hdl != 0)
    {
        set_env_info.restart = 1;
        LOG_D("ibrt_core: received set_env, but ibrt is connected");
        bts_tws_ctrl_send_rsp(APP_TWS_CMD_SET_ENV, rsp_seq, (uint8_t*)&set_env_info, sizeof(set_env_info_t));
        return;
    }

       bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, true);

    if (bt_drv_is_support_multipoint_ibrt())
    {
        set_env_info_t *p_set_env_info = (set_env_info_t *)p_buff;
        btif_me_set_sniffer_env(IBRT_ENABLE,IBRT_SNIFFER_ROLE,p_set_env_info->mobile_addr.address,p_tws_ctrl->peer_addr.address);
        LOG_D("ibrt_core: try to cancel page on slave side");
        btif_hci_cancel_create_connection((bt_bdaddr_t*)&p_set_env_info->mobile_addr);
    }
    else
    {
        btif_me_set_sniffer_env(IBRT_ENABLE,IBRT_SNIFFER_ROLE,p_tws_ctrl->peer_addr.address,p_tws_ctrl->local_addr.address);
    }

    bts_tws_ctrl_send_rsp(APP_TWS_CMD_SET_ENV, rsp_seq, p_buff, sizeof(set_env_info_t));
}
/*****************************************************************************
 Prototype    : app_ibrt_set_env_cmd_rsp_handler
 Description  : set env rsp cmd handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_set_env_cmd_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    //only master run here
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    set_env_info_t *p_set_env_info = (set_env_info_t *)p_buff;

    if (p_set_env_info->restart == 1)
    {
        LOG_D("ibrt_core: received set_env rsp, slave ibrt connected");
        app_ibrt_conn_send_ibrt_msg(&p_set_env_info->mobile_addr, EVT_SET_ENV_COMPLETEED, IBRT_UI_CMD_DISALLOWED, 0);
        return;
    }

    if (bt_drv_is_support_multipoint_ibrt())
    {
        btif_me_set_sniffer_env(IBRT_ENABLE, \
                            IBRT_FORWARD_ROLE, \
                            p_set_env_info->mobile_addr.address, \
                            p_tws_ctrl->peer_addr.address);
    }
    else
    {
        btif_me_set_sniffer_env(IBRT_ENABLE, \
                            IBRT_FORWARD_ROLE, \
                            p_set_env_info->mobile_addr.address, \
                            p_tws_ctrl->peer_addr.address);

    }
}
/*****************************************************************************
 Prototype    : app_ibrt_set_env_cmd_rsp_timeout_handler
 Description  : set env cmd rsp timeout handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_set_env_cmd_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    set_env_info_t *p_set_env_info = (set_env_info_t *)p_buff;
    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, false);
    app_ibrt_conn_send_ibrt_msg(&p_set_env_info->mobile_addr,EVT_SET_ENV_COMPLETEED, IBRT_UI_RSP_TIMEOUT, 0);

    btif_me_force_disconnect_link_with_reason(bts_tws_conn_get_tws_acl_handle(), BTIF_BEC_LOW_RESOURCES,TRUE);
}

/*****************************************************************************
 Prototype    : app_ibrt_stop_ibrt_failed
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/10
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_stop_ibrt_failed(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_STOP_IBRT_FAILED, p_buff, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_stop_ibrt_failed_handler
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/10
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_stop_ibrt_failed_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    stop_ibrt_info_t *stop_ibrt_info = (stop_ibrt_info_t *)p_buff;

    app_ibrt_conn_send_ibrt_msg(&stop_ibrt_info->mobile_addr, EVT_STOP_IBRT_COMPLETED, IBRT_UI_STATUS_ERROR, 0);
}

/*****************************************************************************
 Prototype    : app_ibrt_start_ibrt_failed
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/10
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_start_ibrt_failed(uint8_t *p_buff, uint16_t length)
{
    /**
     * when start ibrt failed, should set back tws bandwidth
    */
    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, false);

    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_START_IBRT_FAILED, p_buff, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_start_ibrt_failed_handler
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/10
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_start_ibrt_failed_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    unsigned char invaild_addr[BD_ADDR_LEN] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
    bt_bdaddr_t *p_mobile_dev_addr = (bt_bdaddr_t *)p_buff;

    /**
     * the "slave" may revieve start ibrt failed from the "master" due to link discconect
     * or other reason, and should set back tws-bandwidth here...
    */
    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, false);

    btif_me_set_sniffer_env(IBRT_DISABLE,IBRT_NONE_ROLE,&p_mobile_dev_addr->address[0],invaild_addr);
}

/*****************************************************************************
 Prototype    : app_ibrt_exit_mobile_sniff
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_exit_mobile_sniff(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_EXIT_MOBILE_SNIFF_MODE, p_buff, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_exit_mobile_sniff_handler
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_exit_mobile_sniff_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    exit_sniff_info_t *p_exit_sniff_info = (exit_sniff_info_t *)p_buff;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_exit_sniff_info->mobile_addr);
    if (p_mobile_info && bts_bt_conn_dev_acl_link_connected(&p_mobile_info->mobile_addr))
    {
        bes_bt_me_acl_stop_sniff(p_mobile_info->mobile_conhandle);
    }
}

#define IBRT_A2DP_STREAM_MAX_PACKET (8)

#define IBRT_A2DP_MAY_BE_LOST_TIME_MS (200)

static uint32_t g_ibrt_a2dp_stream_packet_seqn = 0;

static ibrt_a2dp_stream_packet_t g_ibrt_a2dp_stream_packet[IBRT_A2DP_STREAM_MAX_PACKET];

uint32_t app_ibrt_new_a2dp_stream_packet_seqn(void)
{
    return ++g_ibrt_a2dp_stream_packet_seqn;
}

void app_ibrt_clear_a2dp_stream_packet(const bt_bdaddr_t* remote)
{
    ibrt_a2dp_stream_packet_t *curr_packet = NULL;

    for (int i = 0; i < IBRT_A2DP_STREAM_MAX_PACKET; i += 1)
    {
        curr_packet = g_ibrt_a2dp_stream_packet + i;
        if (curr_packet->is_inuse && memcmp(&curr_packet->remote, remote, sizeof(bt_bdaddr_t)) == 0)
        {
            curr_packet->is_inuse = false;
            curr_packet->sequence_n = 0;
            curr_packet->timestamp = 0;
            curr_packet->may_be_lost = false;
        }
    }
}

void app_ibrt_a2dp_stream_packet_start_switch_check(void* remote)
{
    ibrt_a2dp_stream_packet_t *curr_packet = NULL;
    unsigned int curr_ticks = hal_sys_timer_get();

    for (int i = 0; i < IBRT_A2DP_STREAM_MAX_PACKET; i += 1)
    {
        curr_packet = g_ibrt_a2dp_stream_packet + i;
        if (curr_packet->is_inuse && memcmp(&curr_packet->remote, remote, sizeof(bt_bdaddr_t)) == 0)
        {
            uint32_t diff_time_ms = TICKS_TO_MS(curr_ticks - curr_packet->timestamp);
            if (diff_time_ms <= IBRT_A2DP_MAY_BE_LOST_TIME_MS)
            {
                curr_packet->may_be_lost = true;
                LOG_I("%s [%d] may_bt_lost diff_time_ms %d", __func__, i, diff_time_ms);
            }
        }
    }
}

void app_ibrt_a2dp_stream_send_command_response(void *remote, struct a2dp_command_t *stream_cmd)
{
    if (stream_cmd->is_valid)
    {
        btif_a2dp_accept_stream_request_command((bt_bdaddr_t *)remote, stream_cmd->transaction, stream_cmd->signal_id);
    }
}

void app_ibrt_a2dp_stream_get_may_be_lost_packet(void *remote, struct a2dp_command_t *stream_cmd)
{
    uint32_t largest_seqn = 0;
    ibrt_a2dp_stream_packet_t *curr_packet = NULL;
    ibrt_a2dp_stream_packet_t *largest_seqn_packet = NULL;
    POSSIBLY_UNUSED int final_index = 0;

    stream_cmd->is_valid = false;

    for (int i = 0; i < IBRT_A2DP_STREAM_MAX_PACKET; i += 1)
    {
        curr_packet = g_ibrt_a2dp_stream_packet + i;
        if (curr_packet->is_inuse && memcmp(&curr_packet->remote, remote, sizeof(bt_bdaddr_t)) == 0)
        {
            if (curr_packet->may_be_lost)
            {
                curr_packet->may_be_lost = false;

                if (curr_packet->sequence_n > largest_seqn)
                {
                    largest_seqn = curr_packet->sequence_n;
                    largest_seqn_packet = curr_packet;
                    final_index = i;
                }
            }
        }
    }

    if (largest_seqn_packet)
    {
        *stream_cmd = largest_seqn_packet->cmd;
        stream_cmd->is_valid = true;
        LOG_I("%s [%d] signal_id %d trans_id %d", __func__, final_index, stream_cmd->signal_id, stream_cmd->transaction);
    }
}

ibrt_a2dp_stream_packet_t *app_ibrt_find_free_a2dp_stream_packet(bt_bdaddr_t *remote)
{
    uint32_t smallest_seqn = 0xffffffff;
    ibrt_a2dp_stream_packet_t *curr_packet = NULL;
    ibrt_a2dp_stream_packet_t *smallest_seqn_packet = NULL;
    ibrt_a2dp_stream_packet_t *final_packet = NULL;
    POSSIBLY_UNUSED int final_index = 0;
    int i = 0;

    for (; i < IBRT_A2DP_STREAM_MAX_PACKET; i += 1)
    {
        curr_packet = g_ibrt_a2dp_stream_packet + i;
        if (!curr_packet->is_inuse)
        {
            final_index = i;
            final_packet = curr_packet;
            break;
        }
        else
        {
            if (curr_packet->sequence_n < smallest_seqn)
            {
                smallest_seqn = curr_packet->sequence_n;
                smallest_seqn_packet = curr_packet;
                final_index = i;
            }
        }
    }

    if (final_packet == NULL)
    {
        final_packet = smallest_seqn_packet;
    }

    if (bes_bt_tws_ibrt_master_wait_new_master_ready((bt_bdaddr_t *)remote))
    {
        final_packet->may_be_lost = true;
    }
    else
    {
        final_packet->may_be_lost = false;
    }

    LOG_I("%s [%d] may_be_lost %d", __func__, final_index, final_packet->may_be_lost);

    return final_packet;
}

static void app_ibrt_perform_sco_codec_sync_handler(uint8_t *codec_info)
{
    if (btservice_cfg.ux_hfp_support)
    {
        btservice_receive_peer_sco_codec_info(codec_info+1, codec_info[0]);
    }
}

static void app_ibrt_slave_release_spp_dlc_connection(uint8_t *p_buff)
{
    struct bt_spp_dlc_info_t *info = (struct bt_spp_dlc_info_t *)p_buff;
    uint8_t device_id = app_bt_get_connected_device_id_byaddr(&info->remote);
    app_bt_start_custom_function_in_bt_thread(device_id, info->dlci, (uint32_t)(uintptr_t)btif_spp_ibrt_slave_release_dlc_connection);
}

void app_ibrt_perform_new_master_ready_req(void *remote)
{
    uint8_t data[sizeof(struct btif_sync_data_to_new_master_t)+1] = {IBRT_TWS_PERFORM_NEW_MASTER_READY_RSP};
    struct btif_sync_data_to_new_master_t *sync_data = (btif_sync_data_to_new_master_t *)(data + 1);
    sync_data->remote_bdaddr = *((bt_bdaddr_t *)remote);
    app_ibrt_a2dp_stream_get_may_be_lost_packet(remote, &sync_data->stream_cmd);
    btif_ibrt_old_master_receive_ready_req(sync_data, &sync_data->remote_bdaddr);
    bts_tws_ctrl_send_cmd(APP_TWS_CMD_PERFORM_ACTION, data, sizeof(data));
}

void app_ibrt_perform_new_master_ready_rsp(void *param)
{
    struct btif_sync_data_to_new_master_t *sync_data = (struct btif_sync_data_to_new_master_t *)param;
    btif_ibrt_new_master_receive_ready_rsp(sync_data);
    app_ibrt_a2dp_stream_send_command_response(&sync_data->remote_bdaddr, &sync_data->stream_cmd);
}

static void app_ibrt_slave_restore_avrcp_sdp_info(uint8_t *p_buff)
{
    btif_avrcp_sdp_info_t *info = (btif_avrcp_sdp_info_t *)p_buff;
    uint8_t device_id = app_bt_get_connected_device_id_byaddr(&info->remote);
    app_bt_call_func_in_bt_thread((uint32_t)device_id, (uint32_t)info->avrcp_sdp_info.remote_avctp_version,
        (uint32_t)info->avrcp_sdp_info.remote_avrcp_version,
        (uint32_t)info->avrcp_sdp_info.remote_support_features,
        (uint32_t)(uintptr_t)btif_avrcp_ibrt_slave_restore_sdp_info);
}

void app_ibrt_perform_received_action_v2(uint8_t *p_buff, uint16_t length)
{
    switch (p_buff[0])
    {
        case IBRT_TWS_PERFORM_USER_ACITON:
        {
            const bts_tws_to_apps_cbs_t *p_cbs = bts_tws_get_ctrl()->apps_cbs;
            if (p_cbs && p_cbs->ui_perform_user_action)
            {
                p_cbs->ui_perform_user_action(p_buff+1, length>0 ? length-1 : 0);
            }
        }
            break;
        case IBRT_TWS_PERFORM_SCO_CODEC_INFO_SYNC:
            app_ibrt_perform_sco_codec_sync_handler(p_buff+1);
            break;
        case IBRT_TWS_PERFORM_RELEASE_SPP_DLC_CONNECTION:
            app_ibrt_slave_release_spp_dlc_connection(p_buff+1);
            break;
        case IBRT_TWS_PERFORM_NEW_MASTER_READY_REQ:
            app_ibrt_perform_new_master_ready_req(p_buff+1);
            break;
        case IBRT_TWS_PERFORM_NEW_MASTER_READY_RSP:
            app_ibrt_perform_new_master_ready_rsp(p_buff+1);
            break;
        case IBRT_TWS_PERFORM_ACRCP_CT_SDP_INFO:
            app_ibrt_slave_restore_avrcp_sdp_info(p_buff+1);
            break;
        case IBRT_TWS_PERFORM_PROFILE_COMPLETE:
            app_ibrt_conn_send_ibrt_msg((bt_bdaddr_t *)&p_buff[1], EVT_DATA_EXCHANGE_COMPLETED, IBRT_UI_NO_ERROR, 0);
            break;
        default:
            break;
    }
}

void app_ibrt_perform_action_handler_v2(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("ibrt_core:receive action code=%#02x %#02x", p_buff[0], p_buff[1]);
    app_ibrt_perform_received_action_v2(p_buff, length);
}

void app_ibrt_new_master_is_ready(const bt_bdaddr_t *remote)
{
    uint8_t data[BD_ADDR_LEN + 1] = {IBRT_TWS_PERFORM_NEW_MASTER_READY_REQ};
    memcpy((uint8_t*)&data[1], (uint8_t*)remote, BD_ADDR_LEN);
    bts_tws_ctrl_send_cmd(APP_TWS_CMD_PERFORM_ACTION, data, sizeof(data));
    app_ibrt_clear_a2dp_stream_packet(remote);
}

void app_ibrt_enhanced_rs_rsp_handler(uint16_t rsp_seq, uint8_t *buf, uint16_t len)
{
    app_ibrt_conn_enhanced_rs_rsp_cb(rsp_seq, buf, len);
}

void app_ibrt_enhanced_rs_send(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_ENHANCED_ROLESWITCH, p_buff, length);
}

void app_ibrt_enhanced_rs_cmd_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_conn_enhanced_rs_cmd_cb(rsp_seq, p_buff, length);
}

void app_ibrt_enhanced_rs_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    // Do nothing now
    LOG_I("%s", __func__);
}
