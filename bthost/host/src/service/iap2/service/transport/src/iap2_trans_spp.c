#include "cmsis_os.h"
#include "iap2_trans_spp.h"
#include "iap2_trans_adapter.h"
#include "sdp_api.h"
#include "spp_api.h"
#include "bts_bt_if.h"
#include "iap2_service_if.h"
#include "bthost_logger.h"

#ifdef IOS_IAP2_TEST_SUPPORT
#include "btm_i.h"
#include "bth_patch.h"
#endif // IOS_IAP2_TEST_SUPPORT

iap2_spp_global_t g_iap2_spp_global = {0};


/****************************************************************************
 * CUSTOM SPP SDP Entries
 ****************************************************************************/

static const U8 IOS_IAP2_SPP_128UuidClassId[] = {
    SDP_ATTRIB_HEADER_8BIT(17),        /* Data Element Sequence, 17 bytes */
    DETD_UUID + DESD_16BYTES,
    0x00, 0x00, 0x00, 0x00, 0xDE, 0xCA, 0xFA, 0xDE, 0xDE,0xCA, 0xDE, 0xAF, 0xDE, 0xCA, 0xCA, 0xFF
};

static const U8 IOS_IAP2_SPP_128UuidProtoDescList[] = {
    SDP_ATTRIB_HEADER_8BIT(12),  /* Data element sequence, 12 bytes */

    /* Each element of the list is a Protocol descriptor which is a
     * data element sequence. The first element is L2CAP which only
     * has a UUID element.
     */
    SDP_ATTRIB_HEADER_8BIT(3),   /* Data element sequence for L2CAP, 3
                                  * bytes
                                  */

    SDP_UUID_16BIT(PROT_L2CAP),  /* Uuid16 L2CAP */

    /* Next protocol descriptor in the list is RFCOMM. It contains two
     * elements which are the UUID and the channel. Ultimately this
     * channel will need to filled in with value returned by RFCOMM.
     */

    /* Data element sequence for RFCOMM, 5 bytes */
    SDP_ATTRIB_HEADER_8BIT(5),

    SDP_UUID_16BIT(PROT_RFCOMM), /* Uuid16 RFCOMM */

    /* Uint8 RFCOMM channel number - value can vary */
    SDP_UINT_8BIT(IAP2_RFCOMM_CHANNEL)
};

/*
 * * OPTIONAL * Language BaseId List (goes with the service name).
 */
static const U8 IOS_IAP2_SPP_128UuidLangBaseIdList[] = {
    SDP_ATTRIB_HEADER_8BIT(9),  /* Data Element Sequence, 9 bytes */
    SDP_UINT_16BIT(0x656E),     /* English Language */
    SDP_UINT_16BIT(0x006A),     /* UTF-8 encoding */
    SDP_UINT_16BIT(0x0100)      /* Primary language base Id */
};

/*
 * * OPTIONAL *  ServiceName
 */
static const U8 IOS_IAP2_SPP_128UuidServiceName[] = {
    SDP_TEXT_8BIT(7),          /* Null terminated text string */
    'I', 'O', 'S', 'S', 'P', 'P', '\0'
};

static bt_sdp_record_attr_t IOS_IAP2_SPP_128UuidSdpAttributes[] = { // list attr id in ascending order

    SDP_ATTRIBUTE(AID_SERVICE_CLASS_ID_LIST, IOS_IAP2_SPP_128UuidClassId),

    SDP_ATTRIBUTE(AID_PROTOCOL_DESC_LIST, IOS_IAP2_SPP_128UuidProtoDescList),

    /* Language base id (Optional: Used with service name) */
    SDP_ATTRIBUTE(AID_LANG_BASE_ID_LIST, IOS_IAP2_SPP_128UuidLangBaseIdList),

    /* SPP service name*/
    SDP_ATTRIBUTE((AID_SERVICE_NAME + 0x0100), IOS_IAP2_SPP_128UuidServiceName),
};

/*
* Reconnect SDP UUID
*/
static const uint8_t ISO_IAP2_SPP_RECONNECT_128Uuid[] = {
    0x00, 0x00, 0x00, 0x00, 0xDE, 0xCA, 0xFA, 0xDE, 0xDE, 0xCA, 0xDE, 0xAF, 0xDE, 0xCA, 0xCA, 0xFE
};

static iap2_spp_global_t* get_iap2_spp_global(void)
{
    return &g_iap2_spp_global;
}

bool app_iap2_spp_get_rfcomm_handle(bt_bdaddr_t *remote, uint16_t* rfcomm_handle)
{
    iap2_spp_global_t* iap2_spp_global = get_iap2_spp_global();
    bt_spp_channel_t* chnl = NULL;
    bool ret = false;

    for (int i = 0; i < IAP2_DEV_NUM; i++)
    {
        chnl = iap2_spp_global->iap2_spp_dev[i];
        if (chnl == NULL)
        {
            continue;
        }

        if (memcmp(remote, &chnl->remote, sizeof(bt_bdaddr_t)) == 0
            && chnl->spp_state == BTIF_SPP_STATE_OPENED)
        {
            *rfcomm_handle = chnl->rfcomm_handle;
            return true;
        }
    }

    return ret;
}

static int app_iap2_spp_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    iap2_spp_adapter_callback_param_t cb_event = {0};
    iap2_spp_global_t* iap2_spp_global = get_iap2_spp_global();

    LOG_I("[IAP2]%s: event 0x%x", __func__, event);

    if (/*app_bt_check_is_ios_device(remote) ==*/ false) // todo
    {
        LOG_I("[IAP2]remote is not ios device, plz chk");
        return 0;
    }

    memcpy(&cb_event.addr, remote, sizeof(bt_bdaddr_t));

    if (BT_SPP_EVENT_OPENED == event)
    {
        // update spp channel
        iap2_spp_global->iap2_spp_dev[param->device_id] = param->spp_chan;
#if defined(IBRT)
        if (bts_bt_if_is_dev_link_connected(remote) == true)
#endif // IBRT
        {
            LOG_I("[IAP2]%s: not slave, notify to iap2 layer", __func__);
            cb_event.event = IAP2_SPP_EVENT_OPEN;
        }
    }
    else if (BT_SPP_EVENT_CLOSED == event)
    {
        cb_event.event = IAP2_SPP_EVENT_CLOSE;
    }
    else if (BT_SPP_EVENT_TX_DONE == event)
    {
        cb_event.event = IAP2_SPP_EVENT_TXDONE;
    }
    else if (BT_SPP_EVENT_RX_DATA == event)
    {
        cb_event.event = IAP2_SPP_EVENT_RECV_DATA;
        cb_event.rx_data_len =  param->rx_data_len;
        cb_event.rx_data_ptr = (uint8_t *)param->rx_data_ptr;
    }
    else
    {
        cb_event.event = IAP2_SPP_EVENT_NONE;
        LOG_I("[IAP2]%s: ::unknown event %d\n", __func__, event);
    }

    if (cb_event.event != IAP2_SPP_EVENT_NONE)
    {
        app_iap2_spp_adapter_handle_spp_event(cb_event);
    }
    return 0;
}

static void app_iap2_get_spp_uuid_sdp_services(uint8_t *service_id, bt_sdp_record_param_t *param)
{
    bt_sdp_record_attr_t *SPP_128UuidSdpAttributes = NULL;
    uint8_t sdp_record_num = 0;

    SPP_128UuidSdpAttributes = IOS_IAP2_SPP_128UuidSdpAttributes;
    sdp_record_num = ARRAY_SIZE(IOS_IAP2_SPP_128UuidSdpAttributes);

    /* Register 128bit UUID SDP Attributes */
    *service_id = IAP2_RFCOMM_CHANNEL;

    param->attrs = SPP_128UuidSdpAttributes;
    param->attr_count = sdp_record_num;
    param->COD = BTIF_COD_MAJOR_PERIPHERAL;

    LOG_I("[IAP2]%s: serviceId %d", __func__, *service_id);
}

void iap2_spp_init(void)
{
    LOG_I( "[IAP2]%s",__func__);
    bt_sdp_record_param_t param;
    uint8_t service_id = 0;

    iap2_spp_global_t* iap2_spp_global = get_iap2_spp_global();

    app_iap2_get_spp_uuid_sdp_services(&service_id, &param);

    btif_spp_create_port(service_id, param.attrs, param.attr_count);

    if(iap2_service_is_recv_flow_control_enable())
    {
        btif_spp_set_app_layer_give_credit(service_id, true); // only allowed rx finish to give credit
    }

    btif_spp_set_callback(service_id, IAP2_SPP_RECV_BUFFER_SIZE, app_iap2_spp_callback, NULL);

    btif_spp_listen(service_id, true, NULL);
    
    for (int i = 0; i < IAP2_DEV_NUM; i++)
    {
        iap2_spp_global->iap2_spp_dev[i] = btif_spp_create_channel(i, service_id);
        if (iap2_spp_global->iap2_spp_dev[i])
        {
            iap2_spp_global->iap2_spp_dev[i]->device_id = i;
            LOG_I("[IAP2]%s: iap2_spp_dev %p i %d", __func__,  iap2_spp_global->iap2_spp_dev[i], i);
        }
        else
        {
             LOG_I("[IAP2]%s: iap2_spp_dev NULL i %d", __func__, i);
        }
    }
}

bt_status_t iap2_spp_reconnect(const bt_bdaddr_t *addr)
{
    bt_status_t status = BT_STS_FAILED;

    if(NULL == addr)
    {
        LOG_I( "[IAP2]%s: addr is invalid", __func__);
        return status;
    }

    if(!btif_spp_is_port_connected(addr, IAP2_RFCOMM_CHANNEL))
    {
        status = btif_spp_connect(addr, IAP2_RFCOMM_CHANNEL, ISO_IAP2_SPP_RECONNECT_128Uuid, sizeof(ISO_IAP2_SPP_RECONNECT_128Uuid));
        LOG_I( "[IAP2]%s: local channel %d status %d", __func__, IAP2_RFCOMM_CHANNEL, status);
    }
    else
    {
        LOG_I( "[IAP2]%s: iap2-spp port has connected", __func__);
    }

    return status;
}

bt_status_t iap2_spp_disconnect(const bt_bdaddr_t *addr)
{
    if(NULL == addr)
    {
        LOG_I( "[IAP2]%s: addr is invalid", __func__);
        return BT_STS_FAILED;
    }

    osapi_lock_stack();
    btif_iap2_spp_disconnect(addr);
    osapi_unlock_stack();
    return BT_STS_SUCCESS;
}

#ifdef IOS_IAP2_TEST_SUPPORT
static bt_status_t _iap2_spp_connect_after_acl_connected(uint8_t device_id, const bt_bdaddr_t *addr)
{
    bt_status_t status = BT_STS_FAILED;

    if(!btif_spp_is_port_connected(addr, IAP2_RFCOMM_CHANNEL))
    {
        status = btif_spp_connect(addr, IAP2_RFCOMM_CHANNEL, ISO_IAP2_SPP_RECONNECT_128Uuid, sizeof(ISO_IAP2_SPP_RECONNECT_128Uuid));
        LOG_I( "[IAP2]%s: local channel %d status %d", __func__, IAP2_RFCOMM_CHANNEL, status);
    }
    else
    {
        LOG_I( "[IAP2]%s: iap2-spp port has connected", __func__);
    }

    return status;
}

static void _iap2_wait_acl_complete_callback(uint8_t device_id, void * remote, bool succ, uint8_t errcode)
{
    if (succ)
    {
        _iap2_spp_connect_after_acl_connected(device_id, (bt_bdaddr_t *)remote);
    }
    else
    {
        LOG_I( "[IAP2]%s: failed %d", __func__, errcode);
    }
}

bt_status_t iap2_spp_connect(bt_bdaddr_t *addr)
{
    bt_status_t status = BT_STS_FAILED;

    if(NULL == addr)
    {
        LOG_I( "[IAP2]%s: addr is invalid", __func__);
        return status;
    }

    osapi_lock_stack();

    if (btm_conn_acl_is_open((struct bdaddr_t*)addr))
    {
        uint8_t device_id = btif_me_get_device_id_from_addr(addr);
        if (_iap2_spp_connect_after_acl_connected(device_id, addr))
        {
            status = BT_STS_PENDING;
        }
    }
    else
    {
        if (call_wrapper(hci, btif_me_wait_acl_complete, addr, _iap2_wait_acl_complete_callback))
        {
            status = BT_STS_PENDING;
        }
    }

    osapi_unlock_stack();

    LOG_I( "[IAP2]%s: status %d", __func__, status);

    return status;
}
#endif // IOS_IAP2_TEST_SUPPORT