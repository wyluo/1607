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
#include <string.h>
#include "cmsis_os.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_nv_mgr.h"
#include "btapp.h"
#include "hci_api.h"
#include "me_api.h"
#include "app_tws_ibrt.h"
#include "app_vendor_cmd_evt.h"
#include "l2cap_api.h"
#include "spp_api.h"
#include "conmgr_api.h"
#include "bt_if.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_tws_ibrt.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "a2dp_api.h"
#include "app_a2dp.h"
#include "hid_api.h"
#include "bt_drv_reg_op.h"
#include "app_bt.h"
#include "app_tws_profile_sync.h"
#include "besux_cfg.h"
#include "app_tws_ibrt.h"
#include "bts_bt_conn.h"
#include "bthost_logger.h"
#if defined(__GATT_OVER_BR_EDR__)
#include "gatt_service.h"
#endif /* __GATT_OVER_BR_EDR__ */

uint64_t app_tws_get_app_id_from_spp_flag(uint8_t spp_flag)
{
    return BT_SPP_GET_APP_ID_FROM_INDEX(spp_flag - BT_SPP_FLAG);
}

uint8_t app_tws_get_spp_flag_from_app_id(uint64_t app_id)
{
    uint8_t i = 0;

    for (i = 0; i < BTIF_APP_SPP_NUM; i++)
    {
        if (BT_SPP_GET_APP_ID_FROM_INDEX(i) == app_id)
        {
            //SPP has multiple app id(total BTIF_APP_SPP_NUM),BT_SPP_FLAG flag should be at high bit
            return (BT_SPP_FLAG + i);
        }
    }

    ASSERT(0,"%s,error spp app_id=0x%08x_%08x",__func__, (uint32_t)(app_id>>32), (uint32_t)(app_id&0xFFFFFFFF));
}

/*****************************************************************************
 Prototype    : app_tws_profile_resume_a2dp_hfp
 Description  : resum a2dp and hfp when profile exchange completely
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/18
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_profile_resume_a2dp_hfp(ibrt_mobile_info_t *p_mobile_info)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t a2dp_streaming = 0;
    ibrt_a2dp_status_t ibrt_a2dp_status;
    uint8_t device_id = 0;

    LOG_I("%s",__func__);

    device_id = btif_me_get_device_id_from_addr(&p_mobile_info->mobile_addr);
    curr_device = app_bt_get_device(device_id);

    if (p_mobile_info->rx_profile_update & BTIF_APP_AVRCP_PROFILE_ID)
    {
        btif_avrcp_callback_parms_t parms;

        if (curr_device->ibrt_slave_force_disc_avrcp)
        {
            curr_device->mock_avrcp_after_force_disc = true;
            curr_device->ibrt_slave_force_disc_avrcp = false;
        }
        else
        {
            curr_device->mock_avrcp_after_force_disc = false;
        }

        if (!curr_device->mock_avrcp_after_force_disc)
        {
            parms.event = BTIF_AVRCP_EVENT_CONNECT_MOCK;
            bes_bt_avrcp_ct_callback(device_id, curr_device->avrcp_channel, (avrcp_callback_parms_t *)&parms);

            parms.event = BTIF_AVRCP_EVENT_PLAYBACK_STATUS_CHANGE_EVENT_SUPPORT;
            bes_bt_avrcp_ct_callback(device_id, curr_device->avrcp_channel, (avrcp_callback_parms_t *)&parms);

            if (curr_device->avrcp_remote_support_playback_status_change_event && curr_device->avrcp_playback_status != 0)
            {
                parms.event = BTIF_AVRCP_EVENT_PLAYBACK_STATUS_CHANGED;
                bes_bt_avrcp_ct_callback(device_id, curr_device->avrcp_channel, (avrcp_callback_parms_t *)&parms);
            }

            if (btif_avrcp_is_remote_ct_info_got(&curr_device->remote)) {
                parms.event = BTIF_AVRCP_EVENT_CT_SDP_INFO;
                bes_bt_avrcp_ct_callback(device_id, curr_device->avrcp_channel, (avrcp_callback_parms_t *)&parms);
            }
        }
        p_mobile_info->waiting_sync_mask |= (BT_WAITING_SYNC_AVRCP_PLAY_STATUS | BT_WAITING_SYNC_AVRCP_VOLUME| BT_WAITING_SYNC_AVRCP_REPORT);
    }

    if (p_mobile_info->rx_profile_update & BTIF_APP_A2DP_PROFILE_ID)
    {
        curr_device->a2dp_conn_flag = 1;

        if (btif_a2dp_get_stream_state(app_bt_get_mobile_a2dp_stream(device_id)) == BT_A2DP_STREAM_STATE_STREAMING)
        {
            a2dp_streaming = 1;
        }

        if (curr_device->ibrt_slave_force_disc_a2dp)
        {
            curr_device->mock_a2dp_after_force_disc = true;
            curr_device->ibrt_slave_force_disc_a2dp = false;
        }
        else
        {
            curr_device->mock_a2dp_after_force_disc = false;
        }

        btif_a2dp_callback_parms_t info;
        btif_avdtp_codec_t avdtp_codec_info;
        uint8_t *elements = (uint8_t*)btif_a2dp_get_stream_codec(curr_device->btif_a2dp_stream->a2dp_stream);
        info.event = BTIF_A2DP_EVENT_CODEC_INFO_MOCK;
        info.remote = curr_device->remote;
        info.p.codec = &avdtp_codec_info;
        info.p.codec->codecType = curr_device->codec_type;
        info.p.codec->elemLen = elements[1];
        info.p.codec->elements = elements + 2;
        a2dp_callback(device_id, curr_device->btif_a2dp_stream->a2dp_stream, (a2dp_callback_parms_t*)&info);

        btif_a2dp_set_stream_state(app_bt_get_mobile_a2dp_stream(device_id), BT_A2DP_STREAM_STATE_OPEN); //default state open
        a2dp_bt_stream_open_mock(device_id, &curr_device->remote);

        //resume as streaming state
        if (a2dp_streaming)
        {
            LOG_I("%s,resume as streaming state",__func__);
            bta_tws_ibrt_a2dp_sync_get_status(device_id, &ibrt_a2dp_status);
            ibrt_a2dp_status.codec.codec_type = curr_device->codec_type;
            ibrt_a2dp_status.codec.sample_rate = curr_device->sample_rate;
            ibrt_a2dp_status.codec.sample_bit = curr_device->sample_bit;
            ibrt_a2dp_status.state = BT_A2DP_STREAM_STATE_STREAMING;
            bta_tws_ibrt_a2dp_sync_set_status(device_id, &ibrt_a2dp_status);
        }
        p_mobile_info->waiting_sync_mask |= BT_WAITING_SYNC_A2DP_STATE;
    }
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }
#ifdef BT_HFP_SUPPORT
    if (p_mobile_info->rx_profile_update & BTIF_APP_HFP_PROFILE_ID)
    {
        if (curr_device->ibrt_slave_force_disc_hfp)
        {
            curr_device->mock_hfp_after_force_disc = true;
            curr_device->ibrt_slave_force_disc_hfp = false;
        }
        else
        {
            curr_device->mock_hfp_after_force_disc = false;
        }
        btservice_hfp_ibrt_service_connected_mock(device_id);
        //xSCO active before profile exchange,compesate xSCO connection complete event
        //TO DO ...
        if (curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
        {
            p_mobile_info->ibrt_sco_activate = 0;
            hfp_sco_codec_t codec = btif_hf_get_negotiated_codec(curr_device->hf_channel);
            LOG_I("::HF_EVENT_AUDIO_CONNECTED mock compensate codec %d", codec);
            btservice_hf_sync_conn_audio_connected(codec, bt_drv_reg_op_get_ibrt_sco_hdl(p_mobile_info->ibrt_conhandle));
        }
        p_mobile_info->waiting_sync_mask |= BT_WAITING_SYNC_HFP_VOLUME|BT_WAITING_SYNC_HFP_CODEC;
    }
#endif
}

/*****************************************************************************
 Prototype    : app_tws_profile_app_avrcp_data_sync
 Description  : exchange ibrt app avrcp data
 Input        : uint8_t *buf
 Output       : None
 Return Value : static
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static uint32_t app_tws_profile_app_avrcp_data_sync(ibrt_mobile_info_t *p_mobile_info,uint8_t *buf, uint32_t buf_len)
{
    uint32_t ret = 0, offset = 0;
    btif_remote_device_t *rem_dev = NULL;

    rem_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);
    if (rem_dev == NULL)
    {
        LOG_D("%s:do not find the remote device,error!", __func__);
        return 0;
    }

    uint8_t device_id = btif_me_get_device_id_from_rdev(rem_dev);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL || !curr_device->avrcp_conn_flag)
    {
        LOG_D("%s avrcp is disconnected", __func__);
        return 0;
    }

    if (!btif_avrcp_is_control_channel_connected(curr_device->avrcp_channel))
    {
        LOG_D("avrcp not connect");
        return 0;
    }

    ret = btservice_bt_save_bd_addr_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = btservice_avrcp_profile_save_ctxs(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = btservice_save_avrcp_app_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    memcpy(buf+offset, &p_mobile_info->basic_profiles, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    LOG_D("%s:saved_app_avrdp_ctxs_len=%d", __func__, offset);

    return offset;
}
/*****************************************************************************
 Prototype    : app_tws_profile_app_a2dp_data_sync
 Description  : exchange ibrt app a2dp data
 Input        : uint8_t *buf
 Output       : None
 Return Value : static
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static uint32_t app_tws_profile_app_a2dp_data_sync(ibrt_mobile_info_t *p_mobile_info,uint8_t *buf, uint32_t buf_len)
{
    uint32_t ret = 0, offset = 0;
    btif_remote_device_t *rem_dev = NULL;

    rem_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);
    if (rem_dev == NULL)
    {
        LOG_D("%s:do not find the remote device,error!", __func__);
        return 0;
    }

    uint8_t device_id = btif_me_get_device_id_from_rdev(rem_dev);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL || !curr_device->a2dp_conn_flag)
    {
        LOG_D("%s a2dp is disconnected", __func__);
        return 0;
    }

    ret = btservice_bt_save_bd_addr_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = btif_a2dp_profile_save_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = app_bt_save_a2dp_app_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    memcpy(buf+offset, &p_mobile_info->basic_profiles, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    LOG_D("%s:saved_app_a2dp_ctxs_len=%d", __func__, offset);

    return offset;
}
/*****************************************************************************
 Prototype    : app_tws_profile_app_hfp_data_sync
 Description  : exchange ibrt app hfp data
 Input        : uint8_t *buf
 Output       : None
 Return Value : static
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static uint32_t app_tws_profile_app_hfp_data_sync(ibrt_mobile_info_t *p_mobile_info,uint8_t *buf, uint32_t buf_len)
{
    uint32_t ret = 0, offset = 0;
    btif_remote_device_t *rem_dev = NULL;
    rem_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);

    if (rem_dev == NULL)
    {
        LOG_D("%s:do not find the remote device,error!", __func__);
        return 0;
    }

    uint8_t device_id = btif_me_get_device_id_from_rdev(rem_dev);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL || !curr_device->hf_conn_flag)
    {
        LOG_D("%s hf disconnected d%x conn flag %x", __func__, device_id, curr_device ? curr_device->hf_conn_flag : 0xff);
        return 0;
    }

    ret = btservice_bt_save_bd_addr_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    if (btservice_cfg.ux_hfp_support == false)
    {
        return 0;
    }

    ret = btservice_hfp_profile_save_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = btservice_save_hfp_app_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    memcpy(buf+offset, &p_mobile_info->basic_profiles, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    LOG_D("%s:saved_app_hfp_ctxs_len=%d", __func__, offset);

    return offset;
}

static uint32_t app_tws_profile_app_map_data_sync(ibrt_mobile_info_t *p_mobile_info,uint8_t *buf, uint32_t buf_len)
{
    if (btservice_cfg.ux_map_support == false)
    {
        return 0;
    }

    uint32_t ret = 0, offset = 0;
    btif_remote_device_t *rem_dev = NULL;

    rem_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);

    if (rem_dev == NULL)
    {
        LOG_D("%s:do not find the remote device,error!", __func__);
        return 0;
    }

    uint8_t device_id = btif_me_get_device_id_from_rdev(rem_dev);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL)
    {
        LOG_D("%s map disconnected d%x", __func__, device_id);
        return 0;
    }

    ret = btservice_bt_save_bd_addr_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = btservice_map_profile_save_ctx(&curr_device->remote,buf+offset, buf_len-offset);
    offset += ret;

    ret = btservice_save_map_app_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    LOG_D("%s:saved_app_map_ctxs_len=%d", __func__, offset);

    return offset;
}

#if defined(__GATT_OVER_BR_EDR__)
static uint32_t app_tws_profile_app_btgatt_data_sync(ibrt_mobile_info_t *p_mobile_info, uint8_t *buf, uint32_t buf_len)
{
    uint32_t ret = 0, offset = 0;
    btif_remote_device_t *rem_dev = NULL;

    rem_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);

    if (rem_dev == NULL)
    {
        LOG_D("%s:do not find the remote device,error!", __func__);
        return 0;
    }

    uint8_t device_id = btif_me_get_device_id_from_rdev(rem_dev);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);
    if (curr_device == NULL)
    {
        LOG_D("%s btgatt disconnected d%x", __func__, device_id);
        return 0;
    }

    ret = btservice_bt_save_bd_addr_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = gatt_over_bredr_profile_save_ctx(rem_dev, buf+offset, buf_len-offset);

    offset += ret;

    LOG_D("%s:saved_app_btgatt_ctxs_len=%d", __func__, offset);

    return offset;
}
#endif

static uint32_t app_tws_profile_app_hid_data_sync(ibrt_mobile_info_t *p_mobile_info, uint8_t *buf, uint32_t buf_len)
{
    if (btservice_cfg.ux_hid_support == false)
    {
        return 0;
    }

    uint32_t ret = 0, offset = 0;
    btif_remote_device_t *rem_dev = NULL;

    rem_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);

    if (rem_dev == NULL)
    {
        LOG_D("%s:do not find the remote device,error!", __func__);
        return 0;
    }

    uint8_t device_id = btif_me_get_device_id_from_rdev(rem_dev);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL)
    {
        LOG_D("%s hid disconnected d%x", __func__, device_id);
        return 0;
    }
    // Key infomation for slave to rebuild the communation env to snoop mobile
    ret = btservice_bt_save_bd_addr_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    ret = btservice_hid_profile_save_ctx(rem_dev, buf+offset, buf_len-offset);
    offset += ret;

    ret = btservice_save_hid_app_ctx(rem_dev, buf+offset, buf_len-offset);
    offset += ret;

    LOG_D("%s:saved_app_hid_ctxs_len=%d", __func__, offset);

    return offset;
}

static uint32_t app_tws_profile_app_spp_data_sync(ibrt_mobile_info_t *p_mobile_info,uint64_t app_id,uint8_t *buf, uint32_t buf_len)
{
    uint32_t ret = 0, offset = 0;
    btif_remote_device_t *rem_dev = NULL;

    rem_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);

    if (rem_dev == NULL)
    {
        LOG_D("%s:do not find the remote device,error!", __func__);
        return 0;
    }

    uint8_t device_id = btif_me_get_device_id_from_rdev(rem_dev);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL)
    {
        LOG_D("%s spp disconnected d%x", __func__, device_id);
        return 0;
    }
    ret = btservice_bt_save_bd_addr_ctx(&curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;

    if (!btif_spp_is_port_connected(&curr_device->remote, btif_spp_get_port_from_app_id(app_id)))
    {
        p_mobile_info->tx_profile_update &=(~app_id);
        LOG_D("spp device is not connected app_id=0x%08x_%08x",(uint32_t)(app_id>>32), (uint32_t)(app_id&0xFFFFFFFF));
        return offset;
    }


    ret = btif_spp_profile_save_ctx(app_id, &curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;
    if(ret ==0)
        return ret;

    ret = app_bt_save_spp_app_ctx(app_id, &curr_device->remote, buf+offset, buf_len-offset);
    offset += ret;
#ifdef IOS_IAP2_BLUETOOTH
    LOG_I("%s app_id=0x%08x_%08x iap2_appid 0x%08x_%08x", __func__, (uint32_t)(app_id>>32), (uint32_t)(app_id&0xFFFFFFFF), (uint32_t)(BT_SPP_APP_ID_IAP2>>32), (uint32_t)(BT_SPP_APP_ID_IAP2&0xFFFFFFFF));
    if (app_id == BT_SPP_APP_ID_IAP2)
    {
        ret = btservice_iap2_save_ctxs(&curr_device->remote, buf+offset, buf_len-offset);
        offset += ret;
    }
#endif
    LOG_D("%s:saved_app_spp_ctxs_len=%d", __func__, offset);

    return offset;
}

/*****************************************************************************
 Prototype    : app_tws_reset_app_avrcp_data
 Description  : app tws reset app avrcp data function
 Input        : uint8_t *send_data_buf
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static uint32_t app_tws_reset_app_avrcp_data(uint8_t *buf, uint32_t len)
{
    uint32_t offset = 0, ret = 0;
    bt_bdaddr_t addr;

    ret = app_bt_restore_bd_addr_ctx(&addr, buf, len);
    offset += ret;

    ret = btif_avrcp_profile_restore_ctxs(&addr,buf+offset, len-offset);
    offset += ret;

    ret = app_bt_restore_avrcp_app_ctx(&addr,buf+offset, len-offset);
    offset += ret;


    return offset;
}
/*****************************************************************************
 Prototype    : app_tws_reset_app_a2dp_data
 Description  : app tws reset app a2dp data function
 Input        : uint8_t *send_data_buf
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static uint32_t app_tws_reset_app_a2dp_data(uint8_t *buf, uint32_t len)
{
    uint32_t offset = 0, ret = 0;
    bt_bdaddr_t addr;

    ret = app_bt_restore_bd_addr_ctx(&addr, buf, len);
    offset += ret;

    ret = btif_a2dp_profile_restore_ctx(&addr,buf+offset, len-offset, app_a2dp_restore_close_old_channel_cb);
    offset += ret;

    ret = app_bt_restore_a2dp_app_ctx(&addr,buf+offset, len-offset);
    offset += ret;

    return offset;
}
/*****************************************************************************
 Prototype    : app_tws_reset_app_hfp_data
 Description  : app tws reset app hfp data function
 Input        : uint8_t *send_data_buf
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static uint32_t app_tws_reset_app_hfp_data(uint8_t *buf, uint32_t len)
{
    uint32_t offset = 0, ret = 0;
    bt_bdaddr_t addr;
    if (btservice_cfg.ux_hfp_support == false)
    {
        return 0;
    }

    ret = app_bt_restore_bd_addr_ctx(&addr, buf, len);
    offset += ret;

    ret = btservice_hfp_profile_restore_ctx(&addr,buf+offset, len-offset);
    offset += ret;

    ret = btservice_restore_hfp_app_ctx(&addr,buf+offset, len-offset);
    offset += ret;

    return offset;
}

static uint32_t app_tws_reset_app_map_data(uint8_t *buf, uint32_t len)
{
    if (btservice_cfg.ux_map_support == false)
    {
        return 0;
    }

    uint32_t offset = 0, ret = 0;
    bt_bdaddr_t addr;

    ret = app_bt_restore_bd_addr_ctx(&addr, buf, len);
    offset += ret;

    ret = btservice_map_profile_restore_ctx(&addr,buf+offset, len-offset);
    offset += ret;

    ret = btservice_restore_map_app_ctx(&addr,buf+offset, len-offset);
    offset += ret;

    return offset;
}

#if defined(__GATT_OVER_BR_EDR__)
static uint32_t app_tws_reset_app_btgatt_data(uint8_t *buf, uint32_t len)
{
    uint32_t offset = 0, ret = 0;
    POSSIBLY_UNUSED bt_bdaddr_t addr;

    ret = app_bt_restore_bd_addr_ctx(&addr, buf, len);
    offset += ret;

    ret = gatt_over_bredr_profile_restore_ctx(&addr, buf+offset, len-offset);
    offset += ret;

    return offset;
}
#endif

static uint32_t app_tws_reset_app_hid_data(uint8_t *buf, uint32_t len)
{
    if (btservice_cfg.ux_hid_support == false)
    {
        return 0;
    }

    uint32_t offset = 0, ret = 0;
    bt_bdaddr_t addr;

    ret = app_bt_restore_bd_addr_ctx(&addr, buf, len);
    offset += ret;

    ret = btservice_hid_profile_restore_ctx(&addr, buf+offset, len-offset);
    offset += ret;

    ret = btservice_restore_hid_app_ctx(&addr, buf+offset, len-offset);
    offset += ret;

    return offset;
}

static uint32_t app_tws_reset_app_spp_data(uint8_t *buf, uint32_t len, uint64_t app_id)
{
    uint32_t offset = 0, ret = 0;
    bt_bdaddr_t addr;

    ret = app_bt_restore_bd_addr_ctx(&addr, buf, len);
    offset += ret;

    ret = btif_spp_profile_restore_ctx(&addr,buf+offset, len-offset);
    offset += ret;

    ret = app_bt_restore_spp_app_ctx(&addr,buf+offset, len-offset, app_id);
    offset += ret;

#ifdef IOS_IAP2_BLUETOOTH
    LOG_I("%s app_id=0x%08x_%08x iap2_appid 0x%08x_%08x", __func__, (uint32_t)(app_id>>32), (uint32_t)(app_id&0xFFFFFFFF), (uint32_t)(BT_SPP_APP_ID_IAP2>>32), (uint32_t)(BT_SPP_APP_ID_IAP2&0xFFFFFFFF));
    if (app_id == BT_SPP_APP_ID_IAP2)
    {
        ret = btservice_iap2_restore_ctxs(&addr, buf+offset, len-offset);
        offset += ret;
    }
#endif
    return offset;
}

/*****************************************************************************
 Prototype    : app_tws_parse_profile_data
 Description  : app parsing profile data
 Input        : uint8_t* ptrParam
                uint32_t paramLen
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_parse_profile_data(ibrt_mobile_info_t *p_mobile_info, uint8_t *p_buff, uint32_t length)
{
    //DUMP8_I(p_buff,length>20?20:length);

    if (length < 90 && p_buff == NULL)
    {
        LOG_I("ingore invalid rx data len=%d",length);
        return;
    }
    else
    {
        app_tws_profile_data_rx(p_mobile_info, p_buff[0],p_buff,length);
    }
}

uint32_t app_tws_profile_data_tx(ibrt_mobile_info_t *p_mobile_info,uint8_t flag,uint8_t *buf,uint16_t buf_len)
{
    uint16_t len = 0;

    switch (flag & BT_ALL_CONTEXT_FLAG)
    {
        case BT_HFP_FLAG:
            len += app_tws_profile_app_hfp_data_sync(p_mobile_info,buf,buf_len);
            RUNTIME_ASSERT(len <= buf_len, "profile hfp tx=%d",len);
            break;

        case BT_A2DP_FLAG:
            len += app_tws_profile_app_a2dp_data_sync(p_mobile_info,buf,buf_len);
            RUNTIME_ASSERT(len <= buf_len, "profile a2dp tx=%d",len);
            break;

        case BT_AVRCP_FLAG:
            len += app_tws_profile_app_avrcp_data_sync(p_mobile_info,buf,buf_len);
            RUNTIME_ASSERT(len <= buf_len, "profile avrcp tx=%d",len);
            break;

        case BT_MAP_FLAG:
            if (btservice_cfg.ux_map_support)
            {
                len += app_tws_profile_app_map_data_sync(p_mobile_info,buf,buf_len);
            }
            break;

#if defined(__GATT_OVER_BR_EDR__)
        case BT_GATT_FLAG:
            len += app_tws_profile_app_btgatt_data_sync(p_mobile_info,buf,buf_len);
            break;
#endif

        case BT_HID_FLAG:
            if (btservice_cfg.ux_hid_support)
            {
                len += app_tws_profile_app_hid_data_sync(p_mobile_info, buf, buf_len);
                RUNTIME_ASSERT(len <= buf_len, "profile hid tx=%d", len);
            }
            break;

        default:
            if (flag & BT_SPP_FLAG)
            {
                len += app_tws_profile_app_spp_data_sync(p_mobile_info, app_tws_get_app_id_from_spp_flag(flag),\
                        buf,\
                        buf_len);
                RUNTIME_ASSERT(len <=buf_len, "profile spp tx=%d",len);
            }
            else
            {
                LOG_I("ERROR,unknown profile flag=%d",flag);
            }
            break;
    }

    LOG_I("tx profile data 0x%x,len=%d",flag,len);

    return len;
}

uint32_t app_tws_profile_data_master_sync_nvrecord(ibrt_mobile_info_t *p_mobile_info, uint8_t *buf, uint16_t buf_len)
{
    uint16_t len = sizeof(nvrec_btdevicerecord);
    nvrec_btdevicerecord *record;
    int nRet = -1;

    nRet = nv_record_btdevicerecord_find(&p_mobile_info->mobile_addr, &record);
    RUNTIME_ASSERT(!nRet, "Profile NVRECORD NO FIND");

    memcpy(buf, record, len);
    LOG_I("Master sync record buf:%p size:%d", buf, len);

    RUNTIME_ASSERT(len <= buf_len, "profile len tx=%d",len);
    return len;
}

uint32_t app_tws_profile_data_slave_save_nvrecord(uint8_t *buf, uint16_t buf_len)
{
    uint16_t len = sizeof(nvrec_btdevicerecord);
    nvrec_btdevicerecord btdevicerecord;

    DEBUG_INFO(2,"Slave save record buf:%p size:%d", buf, len);

    memcpy(&btdevicerecord, &buf[buf_len - len], len);

    bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_CTX_RESTORE_SET, (void *)&btdevicerecord);

    return len;
}

void app_tws_profile_sync_basic_profiles(ibrt_mobile_info_t *p_mobile_info, uint64_t basic_profile)
{
    if (basic_profile == BT_EARPHONE_BASIC_APP_ID || basic_profile == BTIF_APP_HFP_PROFILE_ID ||
        basic_profile == (BTIF_APP_A2DP_PROFILE_ID | BTIF_APP_AVRCP_PROFILE_ID))
    {
        p_mobile_info->basic_profiles = basic_profile;
    }
}

uint32_t app_tws_profile_data_rx(ibrt_mobile_info_t *p_mobile_info, uint8_t flag,uint8_t *buf,uint32_t length)
{
    uint16_t len = 0;
    data_store_mem_t *p_profile_data = &p_mobile_info->profile_data;
    uint64_t basic_profiles = 0;

    switch (flag & BT_ALL_CONTEXT_FLAG)
    {
        case BT_HFP_FLAG:
            len += 2; //skip byte of profile flag
            len += app_tws_reset_app_hfp_data(buf+len, length-len);
            memcpy(&basic_profiles, buf+len, sizeof(uint64_t));
            len += sizeof(uint64_t);
            app_tws_profile_sync_basic_profiles(p_mobile_info, basic_profiles);
            p_mobile_info->ibrt_constate |= BTIF_APP_HFP_PROFILE_ID;
            LOG_I("ibrt_core:HFP profile connected, 0x%08x_%08x", \
                    (uint32_t)(p_mobile_info->ibrt_constate >> 32), (uint32_t)(p_mobile_info->ibrt_constate & 0xFFFFFFFF));
            break;

        case BT_A2DP_FLAG:
            len += 2; //skip byte of profile flag
            len += app_tws_reset_app_a2dp_data(buf+len, length-len);
            memcpy(&basic_profiles, buf+len, sizeof(uint64_t));
            len += sizeof(uint64_t);
            app_tws_profile_sync_basic_profiles(p_mobile_info, basic_profiles);
            p_mobile_info->ibrt_constate |= BTIF_APP_A2DP_PROFILE_ID;
            LOG_I("ibrt_core:A2DP profile connected, 0x%08x_%08x", \
                    (uint32_t)(p_mobile_info->ibrt_constate >> 32), (uint32_t)(p_mobile_info->ibrt_constate & 0xFFFFFFFF));
            break;

        case BT_AVRCP_FLAG:
            len += 2; //skip byte of profile flag
            len += app_tws_reset_app_avrcp_data(buf+len, length-len);
            memcpy(&basic_profiles, buf+len, sizeof(uint64_t));
            len += sizeof(uint64_t);
            app_tws_profile_sync_basic_profiles(p_mobile_info, basic_profiles);
            p_mobile_info->ibrt_constate |= BTIF_APP_AVRCP_PROFILE_ID;
            LOG_I("ibrt_core:AVRCP profile connected,  0x%08x_%08x", \
                    (uint32_t)(p_mobile_info->ibrt_constate >> 32), (uint32_t)(p_mobile_info->ibrt_constate & 0xFFFFFFFF));
            break;

        case BT_MAP_FLAG:
            if (btservice_cfg.ux_map_support)
            {
                len += 2; //skip byte of profile flag
                len += app_tws_reset_app_map_data(buf+len, length-len);
                p_mobile_info->ibrt_constate |= BTIF_APP_MAP_PROFILE_ID;
                LOG_I("ibrt_core:MAP profile connected");
            }
            break;

#if defined(__GATT_OVER_BR_EDR__)
        case BT_GATT_FLAG:
            len += 2; //skip byte of profile flag
            len += app_tws_reset_app_btgatt_data(buf+len, length -len);
            p_mobile_info->ibrt_constate |= BTIF_APP_BTGATT_PROFILE_ID;
            LOG_I("ibrt_core:BTGATT profile connected");
            break;
#endif

        case BT_HID_FLAG:
            if (btservice_cfg.ux_hid_support)
            {
                len += 2; //skip byte of profile flag
                len += app_tws_reset_app_hid_data(buf+len, length-len);
                p_mobile_info->ibrt_constate |= BTIF_APP_HID_PROFILE_ID;
                LOG_I("ibrt_core:HID profile connected");
            }
            break;

        default:
            if (flag & BT_SPP_FLAG)
            {
                len += 2; //skip byte of profile flag
                p_profile_data->app_id[p_profile_data->spp_num] = app_tws_get_app_id_from_spp_flag(buf[0]);
                len += app_tws_reset_app_spp_data(buf+len, length-len, p_profile_data->app_id[p_profile_data->spp_num]);
                p_mobile_info->ibrt_constate |= p_profile_data->app_id[p_profile_data->spp_num];
                LOG_I("ibrt_core:spp profile connected,app_id=0x%08x_%08x",
                        (uint32_t)(p_profile_data->app_id[p_profile_data->spp_num]>>32),
                        (uint32_t)(p_profile_data->app_id[p_profile_data->spp_num]&0xFFFFFFFF));
            }
            break;
    }

    LOG_I("rx profile data 0x%x,len=%d",flag,len);
    return len;
}

void app_tws_profile_data_rx_buf_init(ibrt_mobile_info_t *p_mobile_info)
{
    data_store_mem_t *p_profile_data = &p_mobile_info->profile_data;
    uint8_t i = 0;

    //hfp/a2dp/avrcp related
    p_profile_data->hfp_data = NULL;
    p_profile_data->a2dp_data = NULL;
    p_profile_data->avrcp_data = NULL;
    p_profile_data->hfp_data_len = 0;
    p_profile_data->a2dp_data_len = 0;
    p_profile_data->avrcp_data_len = 0;

    //spp related
    p_profile_data->spp_amount = 0;
    p_profile_data->spp_num = 0;
    for (i = 0;i < SPP_DEVICE_NUM;i++)
    {
        p_profile_data->spp_data[i] = NULL;
        p_profile_data->spp_data_len[i] = 0;
        p_profile_data->app_id[i] = 0;
    }

    if (btservice_cfg.ux_map_support)
    {
        p_profile_data->map_data = NULL;
        p_profile_data->map_data_len = 0;
    }

#if defined(__GATT_OVER_BR_EDR__)
    p_profile_data->btgatt_data = NULL;
    p_profile_data->btgatt_data_len = 0;
#endif

    if (btservice_cfg.ux_hid_support)
    {
        p_profile_data->hid_data = NULL;
        p_profile_data->hid_data_len = 0;
    }
}

void app_tws_profile_data_rx_buf_free(ibrt_mobile_info_t *p_mobile_info)
{
    data_store_mem_t *p_profile_data = &p_mobile_info->profile_data;
    uint8_t i = 0;

    LOG_D("ui_log:profile data rx buf free");
    //hfp/a2dp/avrcp related co-buf free
    if (p_profile_data->hfp_data != NULL)
    {
        bes_bt_buf_free(p_profile_data->hfp_data);
        p_profile_data->hfp_data = NULL;
    }

    if (p_profile_data->a2dp_data != NULL)
    {
        bes_bt_buf_free(p_profile_data->a2dp_data);
        p_profile_data->a2dp_data = NULL;
    }

    if (p_profile_data->avrcp_data != NULL)
    {
        bes_bt_buf_free(p_profile_data->avrcp_data);
        p_profile_data->avrcp_data = NULL;
    }

    //spp related
    for (i = 0;i < SPP_DEVICE_NUM;i++)
    {
        if (p_profile_data->spp_data[i] != NULL)
        {
            bes_bt_buf_free(p_profile_data->spp_data[i]);
            p_profile_data->spp_data[i] = NULL;
        }
    }

    if ((p_profile_data->map_data != NULL) && btservice_cfg.ux_map_support)
    {
        bes_bt_buf_free(p_profile_data->map_data);
        p_profile_data->map_data = NULL;
    }

#if defined(__GATT_OVER_BR_EDR__)
    if (p_profile_data->btgatt_data != NULL)
    {
        bes_bt_buf_free(p_profile_data->btgatt_data);
        p_profile_data->btgatt_data = NULL;
    }
#endif

    if ((p_profile_data->hid_data != NULL)  && btservice_cfg.ux_hid_support)
    {
        bes_bt_buf_free(p_profile_data->hid_data);
        p_profile_data->hid_data = NULL;
    }
}

bool app_tws_profile_data_save_temporarily(ibrt_mobile_info_t *p_mobile_info,uint8_t *p_buff, uint32_t length)
{
    if (p_mobile_info == NULL || p_buff == NULL)
    {
        LOG_I("save_temporarily: p_mobile_info/p_buff is NULL! length=%d", length);
        return false;
    }

    data_store_mem_t *p_profile_data = &p_mobile_info->profile_data;
    uint8_t profile_flag = p_buff[0];
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_mobile_info->mobile_addr);
    bool is_new_prof = true;

    //clear rx profile data context before profile data received
    if (p_mobile_info->rx_profile_update == 0)
    {
        app_tws_profile_data_rx_buf_free(p_mobile_info);
        app_tws_profile_data_rx_buf_init(p_mobile_info);
    }

    switch (profile_flag & BT_ALL_CONTEXT_FLAG)
    {
        case BT_HFP_FLAG:
        case BT_A2DP_FLAG:
        case BT_AVRCP_FLAG:
            app_tws_profile_disconnect_old_profiles(p_mobile_info, profile_flag, device_id);
            break;
        default:
            if (app_tws_profile_data_rx_needed(p_mobile_info, profile_flag) == false)
            {
                LOG_I("skip rx redundant profile data:%x", profile_flag);
                is_new_prof = false;
            }
            break;
    }

    switch (profile_flag & BT_ALL_CONTEXT_FLAG)
    {
        case BT_HFP_FLAG:
            if (is_new_prof)
            {
                p_profile_data->hfp_data = bes_bt_buf_malloc(length);
                memcpy(p_profile_data->hfp_data, p_buff, length);
                p_profile_data->hfp_data_len = length;
            }
            p_mobile_info->rx_profile_update |= BTIF_APP_HFP_PROFILE_ID;
            break;

        case BT_A2DP_FLAG:
            if (is_new_prof)
            {
                p_profile_data->a2dp_data = bes_bt_buf_malloc(length);
                memcpy(p_profile_data->a2dp_data, p_buff, length);
                p_profile_data->a2dp_data_len = length;
            }
            p_mobile_info->rx_profile_update |= BTIF_APP_A2DP_PROFILE_ID;
            break;

        case BT_AVRCP_FLAG:
            if (is_new_prof)
            {
                p_profile_data->avrcp_data = bes_bt_buf_malloc(length);
                memcpy(p_profile_data->avrcp_data, p_buff, length);
                p_profile_data->avrcp_data_len = length;
            }
            p_mobile_info->rx_profile_update |= BTIF_APP_AVRCP_PROFILE_ID;
            break;

        case BT_MAP_FLAG:
            if (btservice_cfg.ux_map_support)
            {
                if (is_new_prof)
                {
                    p_profile_data->map_data = bes_bt_buf_malloc(length);
                    memcpy(p_profile_data->map_data, p_buff, length);
                    p_profile_data->map_data_len =length;
                }
                p_mobile_info->rx_profile_update |= BTIF_APP_MAP_PROFILE_ID;

            }
            break;

#if defined(__GATT_OVER_BR_EDR__)
        case BT_GATT_FLAG:
            if (is_new_prof)
            {
                p_profile_data->btgatt_data = bes_bt_buf_malloc(length);
                memcpy(p_profile_data->btgatt_data, p_buff, length);
                p_profile_data->btgatt_data_len= length;
            }
            p_mobile_info->rx_profile_update |= BTIF_APP_BTGATT_PROFILE_ID;
            break;
#endif

        case BT_HID_FLAG:
            if (btservice_cfg.ux_hid_support)
            {
                if (is_new_prof)
                {
                    p_profile_data->hid_data = bes_bt_buf_malloc(length);
                    memcpy(p_profile_data->hid_data, p_buff, length);
                    p_profile_data->hid_data_len = length;
                }
                p_mobile_info->rx_profile_update |= BTIF_APP_HID_PROFILE_ID;
            }
            break;

        default:
            if (profile_flag & BT_SPP_FLAG)
            {
                if (is_new_prof)
                {
                    p_profile_data->spp_data[p_profile_data->spp_amount] = bes_bt_buf_malloc(length);
                    memcpy(p_profile_data->spp_data[p_profile_data->spp_amount], p_buff, length);
                    p_profile_data->spp_data_len[p_profile_data->spp_amount++] = length;
                }
                p_mobile_info->rx_profile_update |= app_tws_get_app_id_from_spp_flag(profile_flag);
            }
            break;
    }
    return is_new_prof;
}

bool app_tws_profile_data_rx_needed(ibrt_mobile_info_t *p_mobile_info,uint8_t profile_flag)
{
    bool rx_needed = false;
    switch (profile_flag & BT_ALL_CONTEXT_FLAG)
    {
        case BT_HFP_FLAG:
            if (!(p_mobile_info->ibrt_constate & BTIF_APP_HFP_PROFILE_ID))
            {
                rx_needed = true;
            }
            break;

        case BT_A2DP_FLAG:
            if (!(p_mobile_info->ibrt_constate & BTIF_APP_A2DP_PROFILE_ID))
            {
                rx_needed = true;
            }
            break;

        case BT_AVRCP_FLAG:
            if (!(p_mobile_info->ibrt_constate & BTIF_APP_AVRCP_PROFILE_ID))
            {
                rx_needed = true;
            }
            break;

        case BT_MAP_FLAG:
            if ((!(p_mobile_info->ibrt_constate & BTIF_APP_MAP_PROFILE_ID))  && btservice_cfg.ux_map_support)
            {
                rx_needed = true;
            }
            break;

#if defined(__GATT_OVER_BR_EDR__)
        case BT_GATT_FLAG:
             if (!(p_mobile_info->ibrt_constate & BTIF_APP_BTGATT_PROFILE_ID))
             {
                 rx_needed = true;
             }
             break;
#endif

        case BT_HID_FLAG:
            if ((!(p_mobile_info->ibrt_constate & BTIF_APP_HID_PROFILE_ID)) && btservice_cfg.ux_hid_support)
            {
                rx_needed = true;
            }
            break;

        default:
            if (profile_flag & BT_SPP_FLAG)
            {
                if (!(p_mobile_info->ibrt_constate & app_tws_get_app_id_from_spp_flag(profile_flag)))
                {
                    rx_needed = true;
                }
            }
            else
            {
                LOG_I("ERROR,unknown profile flag=%d",profile_flag);
            }
            break;
    }

    return rx_needed;
}

void app_tws_profile_disconnect_old_profiles(ibrt_mobile_info_t *p_mobile_info,uint8_t profile_flag,uint8_t device_id)
{
     LOG_I("%s,device id = %d",__func__,device_id);
     if (BT_DEVICE_INVALID_ID == device_id) {
        return;
     }
    //disconnect old connected profiles,then restore profiles context from ibrt master
    switch (profile_flag & BT_ALL_CONTEXT_FLAG)
    {
        case BT_HFP_FLAG:
            if ((p_mobile_info->ibrt_constate & BTIF_APP_HFP_PROFILE_ID) && btservice_cfg.ux_hfp_support)
            {
                if (p_mobile_info->ibrt_constate & BTIF_APP_HFP_PROFILE_ID)
                {
                    btservice_force_disconnect_hfp_profile(device_id,BT_ECODE_IBRT_SLAVE_CLEANUP);
                }
            }
            break;

        case BT_A2DP_FLAG:
            if (p_mobile_info->ibrt_constate & BTIF_APP_A2DP_PROFILE_ID)
            {
                app_a2dp_force_disconnect(device_id,BT_ECODE_IBRT_SLAVE_CLEANUP);
            }
            break;

        case BT_AVRCP_FLAG:
            if (p_mobile_info->ibrt_constate & BTIF_APP_AVRCP_PROFILE_ID)
            {
                app_avrcp_force_disconnect(device_id,BT_ECODE_IBRT_SLAVE_CLEANUP);
            }
            break;

        case BT_MAP_FLAG:
            if ((p_mobile_info->ibrt_constate & BTIF_APP_MAP_PROFILE_ID)  && btservice_cfg.ux_map_support)
            {
                LOG_I("MAP profile not complete");
            }
            break;

#if defined(__GATT_OVER_BR_EDR__)
        case BT_GATT_FLAG:
            if (p_mobile_info->ibrt_constate & BTIF_APP_BTGATT_PROFILE_ID)
            {
                gatt_over_bredr_force_disconnect_profile(p_mobile_info->mobile_conhandle, BT_ECODE_IBRT_SLAVE_CLEANUP);
            }
            break;
#endif

        default:
            if (profile_flag & BT_SPP_FLAG)
            {
                if (p_mobile_info->ibrt_constate & app_tws_get_app_id_from_spp_flag(profile_flag))
                {
                    uint8_t local_server_channel = btif_spp_get_port_from_app_id(app_tws_get_app_id_from_spp_flag(profile_flag));
                    btif_spp_force_disconnect_spp_profile(&p_mobile_info->mobile_addr, local_server_channel,BT_ECODE_IBRT_SLAVE_CLEANUP);
                }
            }
            else
            {
                LOG_I("ERROR,unknown profile =%x",profile_flag);
            }
            break;
    }

}

void app_tws_profile_rx_parse(ibrt_mobile_info_t *p_mobile_info)
{
    if (p_mobile_info == NULL)
    {
        LOG_I("profile_rx_parse: p_mobile_info is NULL!");
        return;
    }

    data_store_mem_t *p_profile_data = &p_mobile_info->profile_data;
    uint8_t spp_num = 0;

    if (p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE)
    {
        if (p_mobile_info->rx_profile_update & BTIF_APP_HFP_PROFILE_ID)
        {
            app_tws_parse_profile_data(p_mobile_info, &p_profile_data->hfp_data[0], p_profile_data->hfp_data_len);
        }

        if (p_mobile_info->rx_profile_update & BTIF_APP_AVRCP_PROFILE_ID)
        {
            app_tws_parse_profile_data(p_mobile_info, &p_profile_data->avrcp_data[0],p_profile_data->avrcp_data_len);
        }

        if (p_mobile_info->rx_profile_update & BTIF_APP_A2DP_PROFILE_ID)
        {
            app_tws_parse_profile_data(p_mobile_info, &p_profile_data->a2dp_data[0], p_profile_data->a2dp_data_len);
        }

        if ((p_mobile_info->rx_profile_update & BTIF_APP_MAP_PROFILE_ID) && btservice_cfg.ux_map_support)
        {
            app_tws_parse_profile_data(p_mobile_info, &p_profile_data->map_data[0],p_profile_data->map_data_len);
        }

        if ((p_mobile_info->rx_profile_update & BTIF_APP_HID_PROFILE_ID) && btservice_cfg.ux_hid_support)
        {
            app_tws_parse_profile_data(p_mobile_info, &p_profile_data->hid_data[0], p_profile_data->hid_data_len);
        }

        if (p_mobile_info->rx_profile_update >> BTIF_APP_SPP_OFFSET)
        {
            p_profile_data->spp_num = 0;
            for (spp_num = 0; spp_num < p_profile_data->spp_amount; spp_num++)
            {
                app_tws_parse_profile_data(p_mobile_info, \
                                           &p_profile_data->spp_data[spp_num][0],\
                                           p_profile_data->spp_data_len[spp_num]);
                p_profile_data->spp_num++;
            }
        }

#if defined(__GATT_OVER_BR_EDR__)
        if (btif_is_gatt_over_br_edr_enabled() &&
            (p_mobile_info->rx_profile_update & BTIF_APP_BTGATT_PROFILE_ID))
        {
            app_tws_parse_profile_data(p_mobile_info, &p_profile_data->btgatt_data[0],p_profile_data->btgatt_data_len);
        }
#endif
    }
}

uint8_t app_tws_profile_data_tx_filter(ibrt_mobile_info_t *p_mobile_info,uint64_t profile_mask, uint8_t data_array[][8])
{
    uint8_t array_size = 0;
    uint8_t i = 0;

    profile_mask -= (profile_mask&p_mobile_info->tx_profile_update);
    p_mobile_info->tx_profile_update |= profile_mask;
    LOG_I("PROF: real tx 0x%08x_%08x", (uint32_t)(profile_mask >> 32), (uint32_t)(profile_mask & 0xFFFFFFFF));

    /* https://project.feishu.cn/aos-earbuds/issue/detail/6241026270 */
    if ((profile_mask == 0) && \
        ((p_mobile_info->tx_profile_update & p_mobile_info->basic_profiles) == p_mobile_info->basic_profiles) && \
        (p_mobile_info->tx_profile_update == p_mobile_info->mobile_constate) && \
        (bts_bt_sink_conn_profile_connecting(p_mobile_info) == false))
    {
        osTimerStop(p_mobile_info->wait_profile_ready_timer_id);
        app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr, EVT_DATA_EXCHANGE_COMPLETED, IBRT_UI_NO_ERROR, 0);
    }

    if (p_mobile_info->mobile_constate & BTIF_APP_HFP_PROFILE_ID & profile_mask)
    {
        memcpy(&data_array[array_size][0],p_mobile_info->mobile_addr.address,sizeof(bt_bdaddr_t));
        data_array[array_size][6] = BT_HFP_FLAG;
        data_array[array_size][7] = 0;
        array_size++;
    }

    if (p_mobile_info->mobile_constate & BTIF_APP_AVRCP_PROFILE_ID & profile_mask)
    {
        memcpy(&data_array[array_size][0],p_mobile_info->mobile_addr.address,sizeof(bt_bdaddr_t));
        data_array[array_size][6] = BT_AVRCP_FLAG;
        data_array[array_size][7] = 0;
        array_size++;
    }

    if (p_mobile_info->mobile_constate & BTIF_APP_A2DP_PROFILE_ID & profile_mask)
    {
        if(btif_a2dp_signal_media_channel_connected(&p_mobile_info->mobile_addr))
        {
            memcpy(&data_array[array_size][0],p_mobile_info->mobile_addr.address,sizeof(bt_bdaddr_t));
            data_array[array_size][6] = BT_A2DP_FLAG;
            data_array[array_size][7] = 0;
            array_size++;
        }
        else
        {
           p_mobile_info->tx_profile_update &= ~BTIF_APP_A2DP_PROFILE_ID;
           LOG_I("Profile_tx_filter:skip a2dp profile exchanged!");
        }
    }

    if ((p_mobile_info->mobile_constate & BTIF_APP_MAP_PROFILE_ID & profile_mask) && btservice_cfg.ux_map_support)
    {
        memcpy(&data_array[array_size][0],p_mobile_info->mobile_addr.address,sizeof(bt_bdaddr_t));
        data_array[array_size][6] = BT_MAP_FLAG;
        data_array[array_size][7] = 0;
        array_size++;
    }

#if defined(__GATT_OVER_BR_EDR__)
    if (btif_is_gatt_over_br_edr_enabled() &&
        (p_mobile_info->mobile_constate & BTIF_APP_BTGATT_PROFILE_ID & profile_mask))
    {
        memcpy(&data_array[array_size][0],p_mobile_info->mobile_addr.address,sizeof(bt_bdaddr_t));
        data_array[array_size][6] = BT_GATT_FLAG;
        data_array[array_size][7] = 0;
        array_size++;
    }
#endif

    if ((p_mobile_info->mobile_constate & BTIF_APP_HID_PROFILE_ID & profile_mask) && btservice_cfg.ux_hid_support)
    {
        memcpy(&data_array[array_size][0], p_mobile_info->mobile_addr.address, sizeof(bt_bdaddr_t));
        data_array[array_size][6] = BT_HID_FLAG;
        data_array[array_size][7] = 0;
        array_size++;
    }

    if (p_mobile_info->mobile_constate & BTIF_APP_SPP_MASK & profile_mask)
    {
        uint64_t spp_app_id;
        for (i = 0; i < BTIF_APP_SPP_NUM; i++)
        {
            spp_app_id = BT_SPP_GET_APP_ID_FROM_INDEX(i);
            if (p_mobile_info->mobile_constate & profile_mask & (spp_app_id))
            {
                if (btif_spp_is_port_connected(&p_mobile_info->mobile_addr, btif_spp_get_port_from_app_id(spp_app_id)))
                {
                    memcpy(&data_array[array_size][0],p_mobile_info->mobile_addr.address,sizeof(bt_bdaddr_t));
                    data_array[array_size][6] = app_tws_get_spp_flag_from_app_id(spp_app_id);
                    data_array[array_size][7] = 0;
                    array_size++;
                }
            }
        }
    }

    if ((array_size > 0) && \
        ((p_mobile_info->tx_profile_update & p_mobile_info->basic_profiles) == p_mobile_info->basic_profiles) && \
        (p_mobile_info->tx_profile_update == p_mobile_info->mobile_constate))
    {
        //set final flag at last data
        LOG_I("PROF: tx final profile");
        data_array[array_size - 1][7] = BT_RPOFILE_FINAL_FLAG;
    }

    return array_size;
}

uint64_t app_tws_profile_mapping_data_fragment(uint8_t flag)
{
    uint64_t profiles = BTIF_APP_INVALID_ID;

    switch (flag & BT_ALL_CONTEXT_FLAG)
    {
        case BT_HFP_FLAG:
            profiles = (BTIF_APP_HFP_PROFILE_ID);
            break;

        case BT_A2DP_FLAG:
            profiles = (BTIF_APP_A2DP_PROFILE_ID);
            break;

        case BT_AVRCP_FLAG:
            profiles = (BTIF_APP_AVRCP_PROFILE_ID);
            break;

        case BT_MAP_FLAG:
            if (btservice_cfg.ux_map_support)
            {
                profiles = (BTIF_APP_MAP_PROFILE_ID);
            }
            break;

#if defined(__GATT_OVER_BR_EDR__)
        case BT_GATT_FLAG:
            profiles = (BTIF_APP_BTGATT_PROFILE_ID);
            break;
#endif

        case BT_HID_FLAG:
            if (btservice_cfg.ux_hid_support)
            {
                profiles = (BTIF_APP_HID_PROFILE_ID);
            }
            break;

        default:
            if (flag & BT_SPP_FLAG)
            {
                profiles = app_tws_get_app_id_from_spp_flag(flag);
            }
            else
            {
                LOG_I("unknown profile flag 0x%x",flag);
            }
            break;
    }

    return profiles;

}

/*****************************************************************************
 Prototype    : app_ibrt_sync_a2dp_status_onprocess
 Description  : sync a2dp status onporcess
 Input        :
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool app_ibrt_sync_a2dp_status_onprocess(const bt_bdaddr_t *p_mobile_addr)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);

    if (p_mobile_info != NULL)
    {
        return p_mobile_info->sync_a2dp_status;
    }
    else
    {
        return false;
    }
}

bool bts_ibrt_conn_a2dp_profile_is_exchanged(const bt_bdaddr_t *p_mobile_addr)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
    if(p_mobile_info != NULL)
    {
        return p_mobile_info->a2dp_profile_exchanged;
    }
    else
    {
        return false;
    }
}

bool bts_ibrt_conn_hfp_profile_is_exchanged(const bt_bdaddr_t *p_mobile_addr)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
    if(p_mobile_info != NULL)
    {
        return p_mobile_info->hfp_profile_exchanged;
    }
    else
    {
        return false;
    }
}

void app_ibrt_sync_a2dp_status_set(const bt_bdaddr_t *p_mobile_addr,bool status)
{
    ibrt_mobile_info_t *p_mobile_info_array[BT_DEVICE_NUM + 1];
    ibrt_mobile_info_t *p_mobile_info =  NULL;
    uint8_t count = 0;
    uint8_t i = 0;

    //set all links if device not addressed
    if (p_mobile_addr == NULL)
    {
        //get all mobile connected infor
        count = bts_bt_sink_conn_get_all_valid_mobile_info(p_mobile_info_array,BT_DEVICE_NUM + 1);

        for (i = 0;i < count;i++)
        {
            p_mobile_info = p_mobile_info_array[i];
            p_mobile_info->sync_a2dp_status = status;
        }
    }
    else
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);

        if (p_mobile_info != NULL)
        {
            p_mobile_info->sync_a2dp_status = status;
        }
    }
}

