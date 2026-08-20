/***************************************************************************
*
*Copyright 2015-2019 BES.
*All rights reserved. All unpublished rights reserved.
*
*No part of this work may be used or reproduced in any form or by any
*means, or stored in a database or retrieval system, without prior written
*permission of BES.
*
*Use of this work is governed by a license granted by BES.
*This work contains confidential and proprietary information of
*BES. which is protected by copyright, trade secret,
*trademark and other intellectual property rights.
*
****************************************************************************/

/*****************************header include********************************/
#include <stdio.h>
#include <stdlib.h>

#include "gsound_dbg.h"
#include "bluetooth_bt_api.h"
#include "app_bt_audio.h"

extern "C"
{
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_aud.h"
#include "gsound_custom_bt.h"
#include "gsound_target.h"
#include "cqueue.h"
#include "app_ai_manager_api.h"
}

#include "gsound_custom_bt.h"
#include "gsound_custom_ota.h"
#include "gsound_custom.h"
#include "gsound_custom_audio.h"
#include "gsound_custom_actions.h"
#include "ai_manager.h"

#ifdef BT_SVC_MODULE_BT_ENABLED
#include "bts_bt_if.h"
#include "bts_core_if.h"
#endif

#ifdef IBRT
#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_api.h"
#include "bta_tws_ux_api.h"
#endif
#endif

#include "bta_bt_api.h"

#if defined(DUMP_CRASH_ENABLE)
#include "gsound_custom_reset.h"
#endif

#ifdef GSOUND_HOTWORD_EXTERNAL
#include "gsound_custom_hotword_external.h"
#endif

/************************private macro defination***************************/
#define BT_PENDING_PACKET_NUM          (7) // (659 + 336) * 4
#define GSOUND_TX_AUDIO_BUF_SIZE       (1024 * 4)
#define GSOUND_TX_AUDIO_PACKET_SIZE    (RFCOMM_DEFAULT_MTU)
#define GSOUND_CTRL_BUF_SIZE           (RFCOMM_DEFAULT_MTU * 2)
#define GSOUND_CTRL_PACKET_SIZE        (RFCOMM_DEFAULT_MTU)

/************************private type defination****************************/
typedef struct
{
    bool isSppConnected;
    uint8_t pendPkt;
    GSoundChannelType channelType;
    bool gsoundConnectionAllowed;
    bt_spp_channel_t *spp_chan;
    uint8_t gAddr[6];
    bool rx_completed;
} GsoundRFcommServiceEnv_t;

typedef struct {
    CQItemType *e1;
    unsigned int len1;
    CQItemType *e2;
    unsigned int len2;
} GSOUND_BUF_PTR_T;

typedef struct {
    uint8_t chnl;
    uint8_t reserved;
    uint16_t size;
} GSOUND_BUF_HEADER_T;

/************************private variable defination************************/
static uint8_t last_paused_device_id = 0xFF;
static const GSoundBtInterface *bt_interface;

static CQueue gTxAudioQueue;
static CQueue gTxCtrlQueue;
static CQueue gRxQueue;

static osMutexId gsoundBtMutexId = NULL;
osMutexDef(gsoundBtMutex);

GsoundRFcommServiceEnv_t gsoundControl[BT_DEVICE_NUM] = {0};
GsoundRFcommServiceEnv_t gsoundAudio[BT_DEVICE_NUM] = {0};

static uint8_t gsoundTxAudioBuff[GSOUND_TX_AUDIO_BUF_SIZE];
static uint8_t gsoundTxAudioData[GSOUND_TX_AUDIO_PACKET_SIZE];
static uint8_t gsoundTxCtrlBuff[GSOUND_CTRL_BUF_SIZE];
static uint8_t gsoundTxCtrlData[GSOUND_CTRL_PACKET_SIZE];
static uint8_t gsoundRxBuff[GSOUND_CTRL_BUF_SIZE];
static uint8_t gsoundRxData[GSOUND_CTRL_PACKET_SIZE];

#if SPP_SERVER == XA_ENABLED

/****************************************************************************
 * SPP SDP Entries
 ****************************************************************************/

/* 128 bit UUID in Big Endian f8d1fbe4-7966-4334-8024-ff96c9330e15 */
static const uint8_t GSOUND_DATA_UUID_128[16] = {
    0x15, 0x0e, 0x33, 0xc9, 0x96, 0xff, 0x24, 0x80, 0x34, 0x43, 0x66, 0x79, 0xe4, 0xfb, 0xd1, 0xf8};

/* 128 bit UUID in Big Endian 81c2e72a-0591-443e-a1ff-05f988593351 */
static const uint8_t GSOUND_VOICE_UUID_128[16] = {
    0x51, 0x33, 0x59, 0x88, 0xf9, 0x05, 0xff, 0xa1, 0x3e, 0x44, 0x91, 0x05, 0x2a, 0xe7, 0xc2, 0x81};

#endif

void gsound_bt_buf_init(void)
{
    memset(gsoundTxAudioBuff, 0, GSOUND_TX_AUDIO_BUF_SIZE);
    InitCQueue(&gTxAudioQueue, GSOUND_TX_AUDIO_BUF_SIZE, (CQItemType *)gsoundTxAudioBuff);

    memset(gsoundTxCtrlBuff, 0, GSOUND_CTRL_BUF_SIZE);
    InitCQueue(&gTxCtrlQueue, GSOUND_CTRL_BUF_SIZE, (CQItemType *)gsoundTxCtrlBuff);

    memset(gsoundRxBuff, 0, GSOUND_CTRL_BUF_SIZE);
    InitCQueue(&gRxQueue, GSOUND_CTRL_BUF_SIZE, (CQItemType *)gsoundRxBuff);

    gsound_bt_set_rx_available(true);
}

uint8_t gsound_bt_buf_push(uint8_t *buf, GSOUND_BUF_HEADER_T *header, CQueue *gQueue)
{
    int ret = GSOUND_STATUS_OK;
    if (header == NULL)
    {
        return GSOUND_STATUS_ERROR;
    }

    uint32_t lock = int_lock();
    if ((uint32_t)AvailableOfCQueue(gQueue) >= (header->size + sizeof(GSOUND_BUF_HEADER_T)))
    {
         EnCQueue(gQueue, (uint8_t *)header, sizeof(GSOUND_BUF_HEADER_T));
         EnCQueue(gQueue, buf, header->size);
    }
    else
    {
        ret = GSOUND_STATUS_ERROR;
    }
    int_unlock(lock);

    return ret;
}

uint8_t gsound_bt_buf_peek(GSOUND_BUF_PTR_T *buf, GSOUND_BUF_HEADER_T *header, CQueue *gQueue)
{
    uint8_t ret = GSOUND_STATUS_OK;
    uint8_t status = 0;
    if (header == NULL)
    {
        return GSOUND_STATUS_ERROR;
    }

    uint32_t lock = int_lock();
    status = PeekCQueueToBuf(gQueue, (uint8_t *)header, sizeof(GSOUND_BUF_HEADER_T));

    if (status) {
        ret = GSOUND_STATUS_ERROR;
    }
    else if ((uint32_t)LengthOfCQueue(gQueue) >= (header->size) + sizeof(GSOUND_BUF_HEADER_T))
    {
        PeekCQueue(gQueue, header->size + sizeof(GSOUND_BUF_HEADER_T),
                   &(buf->e1), &(buf->len1), &(buf->e2), &(buf->len2));
        if (buf->len1 > sizeof(GSOUND_BUF_HEADER_T))
        {
            buf->e1 += sizeof(GSOUND_BUF_HEADER_T);
            buf->len1 -= sizeof(GSOUND_BUF_HEADER_T);
        }
        else
        {
            buf->e1 = buf->e2 + sizeof(GSOUND_BUF_HEADER_T) - buf->len1;
            buf->len1 = buf->len1 + buf->len2 - sizeof(GSOUND_BUF_HEADER_T);
            buf->e2 = NULL;
            buf->len2 = 0;
        }
    }
    else
    {
        ret = GSOUND_STATUS_ERROR;
    }
    int_unlock(lock);

    return ret;
}

void gsound_bt_buf_pop(uint8_t *buf, uint32_t len, CQueue *gQueue)
{
    uint32_t lock = int_lock();
    DeCQueue(gQueue, NULL, len+sizeof(GSOUND_BUF_HEADER_T));
    int_unlock(lock);
}

uint32_t gsound_bt_buf_get_len(CQueue *gQueue)
{
    uint32_t len = 0;
    uint32_t lock = int_lock();
    len = LengthOfCQueue(gQueue);
    int_unlock(lock);

    return len;
}

uint32_t gsound_bt_buf_get_free_len(CQueue *gQueue)
{
    uint32_t len = 0;
    uint32_t lock = int_lock();
    len = AvailableOfCQueue(gQueue);
    int_unlock(lock);

    return len;
}

GsoundRFcommServiceEnv_t *gsound_bt_get_service_by_chnl(uint8_t channel, bool isRfChnl, bool isUsed)
{
    GsoundRFcommServiceEnv_t *gsrvEnv = NULL;
    GsoundRFcommServiceEnv_t *ret = NULL;

    if (isRfChnl)
    {
        gsrvEnv = ((RFCOMM_CHANNEL_GS_CONTROL == channel) ? \
                              gsoundControl : gsoundAudio);
    }
    else
    {
        gsrvEnv = ((GSOUND_CHANNEL_CONTROL == channel) ? \
                              gsoundControl : gsoundAudio);
    }

    for(uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        if ((isUsed && gsrvEnv[i].isSppConnected) || \
            (!isUsed && !gsrvEnv[i].isSppConnected)) {
            ret = (gsrvEnv + i);
            break;
        }
    }

    return ret;
}

GsoundRFcommServiceEnv_t * gsound_bt_get_channel_service(uint8_t channel)
{
    if (GSOUND_CHANNEL_CONTROL == channel)
    {
        return &gsoundControl[0];
    }
    else if (GSOUND_CHANNEL_AUDIO == channel)
    {
        return &gsoundAudio[0];
    }else {
        GLOG_I("%s channel %d is invalid",__func__, channel);
        return NULL;
    }
}

void *gsound_bt_get_service(uint8_t channel)
{
    return channel == GSOUND_CHANNEL_CONTROL
               ? (void *)&gsoundControl
               : (void *)&gsoundAudio;
}

uint8_t gsound_bt_send_rx_data(void)
{
    GSOUND_BUF_HEADER_T header = {0};
    GSOUND_BUF_PTR_T gBuf = {0};
    uint8_t *dataBuf = NULL;
    uint8_t ret = GSOUND_STATUS_OK;

    if (gsound_is_bt_connected() && 
        gsound_get_rfcomm_connect_state(GSOUND_CHANNEL_AUDIO) &&
        gsound_get_rfcomm_connect_state(GSOUND_CHANNEL_CONTROL) &&
        (GSOUND_STATUS_OK == gsound_bt_buf_peek(&gBuf, &header, &gRxQueue)))
    {
        if ((header.chnl == GSOUND_CHANNEL_CONTROL) || (header.chnl == GSOUND_CHANNEL_AUDIO))
        {
            if (gBuf.len2 == 0)
            {
                dataBuf = (uint8_t *)gBuf.e1;
            }
            else
            {
                memcpy(gsoundRxData, (uint8_t *)gBuf.e1, gBuf.len1);
                memcpy(gsoundRxData + gBuf.len1, (uint8_t *)gBuf.e2, gBuf.len2);
                dataBuf = gsoundRxData;
            }

            bt_interface->gsound_bt_on_rx_ready((GSoundChannelType)header.chnl, dataBuf, header.size);
            gsound_bt_set_rx_available(false);
        }
    }
    else
    {
        ret = GSOUND_STATUS_ERROR;
    }
    return ret;
}

int gsound_spp_handle_data_event_func(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    bt_spp_channel_t *spp_chan = param->spp_chan;
    if (spp_chan == NULL)
    {
        return 0;
    }
    bt_spp_port_t *port = spp_chan->port;
    uint8_t *data = (uint8_t *)param->rx_data_ptr;
    uint16_t dataLen = param->rx_data_len;
    GSOUND_BUF_HEADER_T header;
    uint32_t freeLen = 0;

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (BT_IBRT_SLAVE == bts_core_get_ui_role())
    {
        GLOG_I("slave is not allowed to handle data.");
        return 0;
    }
#endif

    freeLen = gsound_bt_buf_get_free_len(&gRxQueue);
    if (freeLen < dataLen)
    {
        GLOG_I("gsound err:: spp chnl:%d have no space, need len:%d, avail:%d!!", header.chnl, header.size, freeLen);
        return 0;
    }

    GsoundRFcommServiceEnv_t *service = gsound_bt_get_service_by_chnl(port->local_server_channel, true, true);

    if(!gsound_get_rfcomm_connect_state((uint8_t)service->channelType))
    {
        GLOG_I("channel is not connected.");
        return 0;
    }

    header.chnl = service->channelType;
    header.size = dataLen;

    osMutexWait(gsoundBtMutexId, osWaitForever);
    if (GSOUND_STATUS_OK == gsound_bt_buf_push(data, &header, &gRxQueue))
    {
        if ((gsound_bt_buf_get_len(&gRxQueue) == sizeof(GSOUND_BUF_HEADER_T) + dataLen) &&
            gsound_bt_is_rx_available())
        {
            gsound_bt_send_rx_data();
        }
    }
    osMutexRelease(gsoundBtMutexId);

    return 0;
}

uint8_t gsound_custom_bt_on_channel_connected_ind(uint8_t *addr, uint8_t chnl)
{
    GSoundBTAddr gAddr = {0};
    gsound_convert_bdaddr_to_gsound(addr,
                                    &gAddr);

    GSoundStatus status = bt_interface->gsound_bt_on_connect_ind((GSoundChannelType)chnl, &gAddr);
    GLOG_I("%s %d", __func__, status);

    return (uint8_t)(status);
}

uint8_t gsound_custom_bt_on_channel_connected(uint8_t *addr, uint8_t chnl)
{
    GSoundBTAddr gAddr = {0};
    gsound_convert_bdaddr_to_gsound(addr,
                                    &gAddr);

    GSoundStatus status = bt_interface->gsound_bt_on_connected((GSoundChannelType)chnl, &gAddr);

    GLOG_I("%s %d", __func__, status);
    if (GSOUND_STATUS_OK == status)
    {
        gsound_set_rfcomm_connect_state(chnl, CHANNEL_CONNECTED);
    }

    return (uint8_t)status;
}

void gsound_custom_bt_on_channel_disconnected(uint8_t chnl)
{
    GLOG_I("%s channel:%s", __func__, gsound_chnl2str(chnl));

    gsound_set_rfcomm_connect_state(chnl, CHANNEL_DISCONNECTED);

    if (bt_interface)
    {
        bt_interface->gsound_bt_on_channel_disconnect((GSoundChannelType)chnl);
    }
}

static void gsound_bt_transmit(GSoundChannelType channel)
{
    GsoundRFcommServiceEnv_t *service = gsound_bt_get_service_by_chnl(channel, false, true);
    CQueue *gQueue = (channel == GSOUND_CHANNEL_CONTROL) ? &gTxCtrlQueue : &gTxAudioQueue;
    uint8_t *pktBuf = (channel == GSOUND_CHANNEL_CONTROL) ? gsoundTxCtrlData : gsoundTxAudioData;
    GSOUND_BUF_HEADER_T header;
    GSOUND_BUF_PTR_T gBuf;

    if (service == NULL)
    {
        GLOG_I("%s error: service %p", __func__, service);
        return;
    }

    if (GSOUND_STATUS_OK == gsound_bt_buf_peek(&gBuf, &header, gQueue))
    {
        uint8_t *dataBuf = NULL;
        if (gBuf.len2 == 0)
        {
            dataBuf = gBuf.e1;
        }
        else
        {
            memcpy(pktBuf, gBuf.e1, gBuf.len1);
            memcpy(pktBuf + gBuf.len1, gBuf.e2, gBuf.len2);
            dataBuf = pktBuf;
        }

        if (BT_STS_FAILED == bta_spp_write(service->spp_chan->rfcomm_handle, dataBuf, header.size))
        {
            GLOG_W("%s warning: spp send failed!!!", __func__);
        }
        else
        {
            gsound_bt_buf_pop(NULL, header.size, gQueue);
            if (service->pendPkt > 0)
            {
                service->pendPkt--;
            }
        }
    }
    return;
}

void gsound_bt_continue_transmit(GSoundChannelType channel)
{
    app_bt_start_custom_function_in_bt_thread((uint32_t)channel, 0,
                                              (uint32_t)gsound_bt_transmit);
}

static int gsound_spp_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    bt_spp_channel_t *spp_chan = param->spp_chan;
    bt_spp_port_t *port = spp_chan->port;
    uint8_t device_id = spp_chan->device_id;
    uint8_t instanceIndex = port->server_instance_id;
    uint16_t connHandle = spp_chan->connhdl;
    uint8_t *pBtAddr = spp_chan->remote.address;
    GsoundRFcommServiceEnv_t *pGsoundRFCommService = NULL;

    GLOG_I("gsound spp event %d, hcihandle 0x%x service index %d ch %d",
           event - BT_SPP_EVENT_OPENED,
           connHandle,
           instanceIndex,
           port->local_server_channel);

    if (event == BT_SPP_EVENT_OPENED)
    {
        pGsoundRFCommService = gsound_bt_get_service_by_chnl(port->local_server_channel, true, false);
    }
    else
    {
        pGsoundRFCommService = gsound_bt_get_service_by_chnl(port->local_server_channel, true, true);
    }

    if(pGsoundRFCommService == NULL)
    {
        GLOG_I("gsound err:: have no port %d", port->local_server_channel);
        return BT_STS_FAILED;
    }

    switch (event)
    {
    case BT_SPP_EVENT_OPENED:
    {
        if(gsound_bt_is_channel_connected(pGsoundRFCommService->channelType))
        {
            GLOG_I("already connected one phone!");
            return BT_STS_FAILED;
        }

#ifdef BT_SVC_MODULE_IBRT_ENABLED
        bts_bt_if_spp_bisto_save_ctx((bt_bdaddr_t *)pBtAddr, spp_chan);
#endif

        GLOG_I("Connected SPP Bd addr:");
        DUMP8("%02x ", pBtAddr, BT_ADDR_OUTPUT_PRINT_NUM);

        gsound_set_connected_bd_addr(pBtAddr);
        gsound_set_bt_connection_state(true);
        pGsoundRFCommService->isSppConnected = true;
        pGsoundRFCommService->spp_chan = spp_chan;
        pGsoundRFCommService->pendPkt = 0;
        memcpy(pGsoundRFCommService->gAddr, pBtAddr, 6);

        if (pGsoundRFCommService->channelType == GSOUND_CHANNEL_AUDIO)
        {
            ai_manager_update_gsound_spp_info(pBtAddr, device_id, BT_SPP_EVENT_OPENED);
        }

        gsound_bt_buf_init();

        if(bt_interface) {
            GSoundBTAddr gsound_addr;
            gsound_convert_bdaddr_to_gsound((void const *)pBtAddr, &gsound_addr);
            bt_interface->gsound_bt_on_link_change(GSOUND_TARGET_BT_LINK_CONNECTED,
                                                   &gsound_addr);
        }

        if (GSOUND_STATUS_OK != gsound_custom_bt_on_channel_connected_ind(pBtAddr,
                                                                          (uint8_t)pGsoundRFCommService->channelType))
        {
            pGsoundRFCommService->gsoundConnectionAllowed = false;
        }
        else
        {
            pGsoundRFCommService->gsoundConnectionAllowed = true;
        }

        if (pGsoundRFCommService->gsoundConnectionAllowed &&
            GSOUND_STATUS_OK == gsound_custom_bt_on_channel_connected(pBtAddr,
                                                                      (uint8_t)pGsoundRFCommService->channelType))
        {
            if (pGsoundRFCommService->channelType == GSOUND_CHANNEL_AUDIO)
            {
                app_ai_manager_set_spec_connected_status(AI_SPEC_GSOUND, 1);
                if (!app_ai_manager_is_in_multi_ai_mode())
                {
                    app_ai_manager_set_current_spec(AI_SPEC_GSOUND);
                }
            }

            //gsound_rfcomm_reset_tx_buf(pGsoundRFCommService->channelType);

            if (gsound_bt_is_channel_connected(GSOUND_CHANNEL_AUDIO) &&
                gsound_bt_is_channel_connected(GSOUND_CHANNEL_CONTROL))
            {
                gsound_custom_update_conn_state(true);
            }
        }
        else
        {
            GLOG_I("connect Disallowed");
            GLOG_I("voicepath bt connect state: %d", gsound_is_bt_connected());

            // bes_bt_spp_rfcomm_close(pGsoundRFCommService->serviceIndex);
            // gsound_rfcomm_reset_tx_buf(pGsoundRFCommService->channelType);
        }
        break;
    }
    case BT_SPP_EVENT_CLOSED:
    {
        if (GSOUND_CHANNEL_AUDIO == pGsoundRFCommService->channelType)
        {
            gsound_custom_update_conn_state(false);
            ai_manager_update_gsound_spp_info(pBtAddr, device_id, BT_SPP_EVENT_CLOSED);
        }
        if (pGsoundRFCommService->gsoundConnectionAllowed)
        {
            gsound_custom_audio_close_mic();
            // Do not notify gsound that the channel disconnected if gsound was the
            // did not allow the connection in the first place (it aborts).
            gsound_custom_bt_on_channel_disconnected((uint8_t)(pGsoundRFCommService->channelType));

            if (pGsoundRFCommService->channelType == GSOUND_CHANNEL_AUDIO)
            {
                app_ai_manager_set_spec_connected_status(AI_SPEC_GSOUND, 0);
                if (!app_ai_manager_is_in_multi_ai_mode())
                {
                    app_ai_manager_set_current_spec(AI_SPEC_INIT);
                }
            }

        }
        // TODO: freddie->unify the channel disconnected api
        //gsound_bt_rx_complete_handler(pGsoundRFCommService->channelType, NULL, 0);
        pGsoundRFCommService->isSppConnected = false;
        memset(pGsoundRFCommService->gAddr, 0, 6);

        //gsound_custom_ota_exit(OTA_PATH_BT);
        break;
    }
    case BT_SPP_EVENT_TX_DONE:
    {
        if (pGsoundRFCommService->channelType == GSOUND_CHANNEL_AUDIO)
        {
            bt_interface->gsound_bt_on_tx_available(GSOUND_CHANNEL_AUDIO);
        }

        if (pGsoundRFCommService->channelType == GSOUND_CHANNEL_CONTROL)
        {
            bt_interface->gsound_bt_on_tx_available(GSOUND_CHANNEL_CONTROL);
        }

        gsound_bt_continue_transmit(pGsoundRFCommService->channelType);
        break;
    }
    case BT_SPP_EVENT_RX_DATA:
    {
        gsound_spp_handle_data_event_func(remote, event, param);
        break;
    }
    case BT_SPP_EVENT_GIVE_CREDITS:
    {
        gsound_bt_continue_transmit(pGsoundRFCommService->channelType);
        break;
    }
    default:
        break;
    }
    return BT_STS_SUCCESS;
}

static int app_spp_gsound_accept_channel_request(const bt_bdaddr_t *remote, uint16_t server_channel)
{
    bool ret = true;
    uint8_t connection_path = gsound_custom_get_connection_path();

    if ((server_channel == RFCOMM_CHANNEL_GS_CONTROL) || (server_channel == RFCOMM_CHANNEL_GS_AUDIO))
    {
        if (connection_path == CONNECTION_BLE){
            ret = false;
        } else if (gsound_bt_get_service_by_chnl(server_channel, true, true)) {
            ret = false;
        } else {
            uint8_t another_channel = (server_channel == RFCOMM_CHANNEL_GS_CONTROL ?
                                       RFCOMM_CHANNEL_GS_AUDIO : RFCOMM_CHANNEL_GS_CONTROL);
            GsoundRFcommServiceEnv_t *rfService = gsound_bt_get_service_by_chnl(another_channel, true, true);
            if (rfService && memcmp(rfService->gAddr, (uint8_t *)remote, 6))
            {
                ret = false;
            }
        }
    }

    btif_spp_connect_reply(remote, server_channel, ret);
    TRACE(5,"%s ret = %d chnnl = %d path = %d full ?= %d",__func__,ret,server_channel,connection_path,gsound_bt_is_all_connected());
    return ret;
}

// return -1 means no bt connection exists
static int8_t _get_bd_id(bt_bdaddr_t *addr)
{
    bt_acl_state_t acl_state = bes_bt_me_acl_get_state_by_address(addr);
    return acl_state.device_id;
}

int gsound_custom_bt_stop_sniff()
{
    bt_bdaddr_t besAddr;
    memcpy(besAddr.address, gsound_get_connected_bd_addr(), 6);
    int8_t id = _get_bd_id(&besAddr);

#ifdef BT_SVC_MODULE_BT_ENABLED
    app_ibrt_if_prevent_sniff_set(gsound_get_connected_bd_addr(), OTA_ONGOING);
#else
    if (-1 != id)
    {
        bes_bt_me_set_stay_active_mode(true, BT_ACTIVE_MODE_KEEP_USER_AI_VOICE_STREAM, id);
    }
#endif

    return id;
}

int gsound_custom_bt_allow_sniff(void)
{
    bt_bdaddr_t besAddr;
    memcpy(besAddr.address, gsound_get_connected_bd_addr(), 6);
    int8_t id = _get_bd_id(&besAddr);

#ifdef BT_SVC_MODULE_BT_ENABLED
    app_ibrt_if_prevent_sniff_clear(gsound_get_connected_bd_addr(), OTA_ONGOING);
#else
    if (-1 != id)
    {
        bes_bt_me_set_stay_active_mode(false, BT_ACTIVE_MODE_KEEP_USER_AI_VOICE_STREAM, id);
    }
#endif

    return id;
}

void gsound_custom_bt_link_disconnected_handler(uint8_t *pBtAddr)
{
    GLOG_I("%s", __func__);
    DUMP8("%02x ", pBtAddr, BT_ADDR_OUTPUT_PRINT_NUM);

    if (memcmp(pBtAddr, gsound_get_connected_bd_addr(), 6))
    {
        GLOG_I("device is not connected:");
        DUMP8("0x%02x ", pBtAddr, BT_ADDR_OUTPUT_PRINT_NUM);
        return;
    }

    if (!gsound_is_bt_connected())
    {
        GLOG_I("BT already disconnected");
        return;
    }

    if(!memcmp(gsound_get_connected_bd_addr(),pBtAddr, 6)) {
        GSoundBTAddr gsound_addr;
        gsound_convert_bdaddr_to_gsound((void const *)pBtAddr, &gsound_addr);
    
        // inform glib that gsound channels are disconnected
        gsound_custom_bt_on_channel_disconnected(GSOUND_CHANNEL_AUDIO);
        gsound_custom_bt_on_channel_disconnected(GSOUND_CHANNEL_CONTROL);
        gsound_set_bt_connection_state(false);

        if (bt_interface)
        {
            bt_interface->gsound_bt_on_link_change(GSOUND_TARGET_BT_LINK_DISCONNECTED,
                                                &gsound_addr);
        }
    }
}

void gsound_custom_bt_link_connected_handler(uint8_t *pBtAddr)
{
    GLOG_I("%s", __func__);
    DUMP8("%02x ", pBtAddr, BT_ADDR_OUTPUT_PRINT_NUM);

    if (gsound_is_bt_connected() && gsound_get_bt_connect_state())
    {
        GLOG_I("ready connected.");
        return;
    }

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (BT_IBRT_SLAVE == bts_core_get_ui_role())
    {
        GLOG_I("slave not update the bt connected info");
        return;
    }
#endif

    gsound_set_connected_bd_addr(pBtAddr);
    gsound_set_bt_connection_state(true);

}

static void gsound_bt_get_stream_state_of_device_not_in_bisto(
    uint8_t *deviceIdNotInBisto, bta_a2dp_state_t *a2dpState,
    bta_avrcp_state_t *avrcpState, void const *bisto_addr)
{
    uint8_t deviceId;

    for (deviceId = 0; deviceId < BT_DEVICE_NUM; deviceId++)
    {
        bt_acl_state_t acl_state = bes_bt_me_acl_get_state(deviceId);
        if (acl_state.acl_is_connected)
        {
            if (!memcmp(&acl_state.remote, bisto_addr, sizeof(bt_bdaddr_t)))
            {
                continue;
            }
            else
            {
                *deviceIdNotInBisto = deviceId;
                bta_get_a2dp_state(&acl_state.remote, a2dpState);
                bta_get_avrcp_state(&acl_state.remote, avrcpState);
            }
        }
    }

    GLOG_I("MP: Device %d a2dp state is %d, avrcp state is %d", *deviceIdNotInBisto, *a2dpState, *avrcpState);
    return;
}

/**
 * Pause and/or suspend any streaming non-Bisto device.
 *
 * If called multiple times, it will retain the paused
 * state of the first call until post_voice_query is called.
 */
bool gsound_bt_a2dp_streaming_handler_pre_voice_query(void const *bisto_addr)
{
    uint8_t deviceIdNotInBisto = 0xFF;
    bta_a2dp_state_t a2dpState = BTA_A2DP_IDLE;
    bta_avrcp_state_t avrcpState = BTA_AVRCP_DISCONNECTED;

    gsound_bt_get_stream_state_of_device_not_in_bisto(&deviceIdNotInBisto,
        &a2dpState, &avrcpState, bisto_addr);

    bt_bdaddr_t addrNotInBisto = {0};
    if (BTA_A2DP_STREAMING == a2dpState && bta_get_addr_by_device_id(deviceIdNotInBisto, &addrNotInBisto))
    {
        // pause the media player now, and resume it after the voice query
        bta_avrcp_send_pause(&addrNotInBisto);
        last_paused_device_id = deviceIdNotInBisto;
        GLOG_I("MP: Inactive=Force-Paused %d", last_paused_device_id);
        return true;
    }
    else
    {
        GLOG_I("MP: Inactive=Idle");
    }

    return false;
}

void gsound_bt_a2dp_streaming_handler_post_voice_query(void)
{
    GLOG_I("MP: Inactive Resume! %d", last_paused_device_id);
    bt_bdaddr_t addr = {0};
    bta_get_addr_by_device_id(last_paused_device_id, &addr);
    bta_avrcp_send_play(&addr);
}

uint8_t gsound_bt_init(void)
{
    GLOG_I("[%s]+++", __func__);

    bt_status_t status = BT_STS_SUCCESS;

    if (gsound_is_bt_init_done() != GSOUND_INIT_DONE)
    {

#if defined(DUMP_CRASH_ENABLE)
        gsound_crash_dump_init();
#endif

        bt_spp_server_config_t config = {0};
        config.app_spp_callback = gsound_spp_callback;
        config.accept_callback = app_spp_gsound_accept_channel_request;

        config.local_server_channel = RFCOMM_CHANNEL_GS_CONTROL;
        config.local_spp_128bit_uuid = GSOUND_DATA_UUID_128;
        bta_spp_server_listen(&config);

        config.local_server_channel = RFCOMM_CHANNEL_GS_AUDIO;
        config.local_spp_128bit_uuid = GSOUND_VOICE_UUID_128;
        bta_spp_server_listen(&config);

        for(uint8_t i = 0; i < BT_DEVICE_NUM; i++)
        {
            gsoundControl[i].channelType = GSOUND_CHANNEL_CONTROL;
            gsoundControl[i].rx_completed = true;
            gsoundControl[i].spp_chan = NULL;
            gsoundControl[i].isSppConnected = false;
            gsoundControl[i].pendPkt = 0;
            gsoundControl[i].gsoundConnectionAllowed = false;

            gsoundAudio[i].channelType = GSOUND_CHANNEL_AUDIO;
            gsoundAudio[i].rx_completed = true;
            gsoundAudio[i].spp_chan = NULL;
            gsoundAudio[i].isSppConnected = false;
            gsoundAudio[i].pendPkt = 0;
            gsoundAudio[i].gsoundConnectionAllowed = false;
        }

        if (gsoundBtMutexId == NULL)
        {
            gsoundBtMutexId = osMutexCreate((osMutex(gsoundBtMutex)));
        }
        gsound_bt_buf_init();
        gsound_set_bt_init_state(true);
    }
    else
    {
        GLOG_I("Already init.");
    }

    GLOG_I("[%s]---", __func__);
    return status;
}

void gsound_bt_update_channel_connection_state(uint8_t channel,uint8_t *connBdAddr,bool state)
{
    GLOG_I("BT_%s_%s", gsound_chnl2str(channel), state ? "CONNECTED" : "DISCONNECTED");
    GsoundRFcommServiceEnv_t *channelService = gsound_bt_get_service_by_chnl(channel, false, true);

    if(channelService) {
        for(uint8_t i = 0; i < BT_DEVICE_NUM; i++)
        {
            if(!memcmp(channelService[i].gAddr, connBdAddr, 6)) {
                channelService[i].isSppConnected = state;
                break;
            }
        }
    }
}

bool gsound_bt_is_channel_connected(uint8_t channel)
{
    bool ret = false;
    GsoundRFcommServiceEnv_t *channelService = gsound_bt_get_channel_service(channel);
    if(channelService) {
        for(uint8_t i = 0; i < BT_DEVICE_NUM; i++)
        {
            if(channelService[i].isSppConnected) {
                ret = true;
                break;
            }
        }
    }

    return ret;
}

bool gsound_bt_is_all_connected(void)
{
    return (gsound_bt_is_channel_connected(GSOUND_CHANNEL_CONTROL) &&
            gsound_bt_is_channel_connected(GSOUND_CHANNEL_AUDIO));
}

bool gsound_bt_is_any_connected(void)
{
    return (gsound_bt_is_channel_connected(GSOUND_CHANNEL_CONTROL) ||
            gsound_bt_is_channel_connected(GSOUND_CHANNEL_AUDIO));
}

static void _disconnect_channel(uint8_t channel)
{
    GsoundRFcommServiceEnv_t *channelService = gsound_bt_get_channel_service(channel);

    if(channelService) {
        for(uint8_t i = 0; i < BT_DEVICE_NUM; i++)
        {
            if (channelService[i].isSppConnected)
            {
                bta_spp_disconnect(channelService[i].spp_chan->rfcomm_handle, 0);
            }
            else
            {
                GLOG_I("%s already disconnected", gsound_chnl2str(channel));
            }
        }
    }
}

void gsound_custom_bt_disconnect_all_channel(void)
{
    _disconnect_channel(GSOUND_CHANNEL_CONTROL);
    _disconnect_channel(GSOUND_CHANNEL_AUDIO);
}

void gsound_bt_rx_complete_handler(GSoundChannelType type, const uint8_t *buffer, uint32_t len)
{
    GsoundRFcommServiceEnv_t *gsrv = gsound_bt_get_service_by_chnl(type, false, true);
    GLOG_I("%s, buf:%p len:%d", __func__, buffer, len);

    osMutexWait(gsoundBtMutexId, osWaitForever);
    if (buffer && (len != 0))
    {
        gsound_bt_buf_pop((uint8_t *)buffer, len, &gRxQueue);
    }
    gsound_bt_set_rx_available(true);

    gsound_bt_send_rx_data();
    osMutexRelease(gsoundBtMutexId);

    if (gsrv && gsrv->spp_chan)
    {
        bta_spp_give_handled_credits(gsrv->spp_chan->rfcomm_handle, 1);
    }

}

GSoundStatus gsound_bt_transmit_handler(GSoundChannelType channel,
                                        const uint8_t *ptrData,
                                        uint32_t length,
                                        uint32_t *bytes_consumed)
{
    GsoundRFcommServiceEnv_t *service = gsound_bt_get_service_by_chnl(channel, false, true);
    CQueue *gQueue = (channel == GSOUND_CHANNEL_CONTROL) ? &gTxCtrlQueue : &gTxAudioQueue;
    GSOUND_BUF_HEADER_T header;

    if (service == NULL)
    {
        GLOG_I("%s channel %d not connected", __func__, channel);
        return GSOUND_STATUS_ERROR;
    }

    *bytes_consumed = 0;
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    // slave is not allowed to send data out
    if (BT_IBRT_SLAVE == bts_core_get_ui_role())
    {
        GLOG_I("slave is not allowed to send data.");
        *bytes_consumed = length;
        return GSOUND_STATUS_OK;
    }
#endif

    TRACE(0, "%s pending pkt:%d", __func__, service->pendPkt);
    if (length + sizeof(GSOUND_BUF_HEADER_T) > gsound_bt_buf_get_free_len(gQueue))
    {
        return GSOUND_STATUS_OUT_OF_MEMORY;
    }

    if (service->pendPkt < BT_PENDING_PACKET_NUM)
    {
        header.chnl = channel;
        header.size = length;
        gsound_bt_buf_push((uint8_t *)ptrData, &header, gQueue);
        app_bt_start_custom_function_in_bt_thread((uint32_t)channel, 0,
                                                  (uint32_t)gsound_bt_transmit);

        *bytes_consumed = length;
        service->pendPkt++;
        return GSOUND_STATUS_OK;
    }
    else
    {
        return GSOUND_STATUS_OUT_OF_MEMORY;
    }
}

bool gsound_bt_is_hfp_active(void)
{
    bool ret = (bool)bt_media_is_media_active_by_type(BT_STREAM_VOICE);
    return ret;
}

bool gsound_bt_is_rf_channel(const uint8_t *uuid)
{
    bool ret = false;
    if(!memcmp(uuid, GSOUND_DATA_UUID_128, 16) || (!memcmp(uuid, GSOUND_VOICE_UUID_128, 16)))
    {
        ret = true;
    }
    return ret;
}

void gsound_bt_register_target_handle(const void *handler)
{
    bt_interface = (const GSoundBtInterface *)handler;
}

uint16_t gsound_bt_get_mtu(void)
{
    return ((BT_SPP_MAX_TX_MTU)-6 - 4);
}
