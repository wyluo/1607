#include "cmsis_os.h"
#include "adapter_service.h"
#include "app_bt.h"
#include "spp_api.h"
#include "bes_me_api.h" // TODO: only use buffer alloc func, need delete
#include "bts_spp_api.h"
#include "bthost_logger.h"

#define SPP_SERVICE_CLASS_ELEMENT_LEN(uuid_len) (3 + (uuid_len))
#define SPP_PROTOCOL_DESC_ELEMENT_LEN           (14)
#define SPP_PROFILE_DESC_ELEMENT_LEN(uuid_len)  (8 + (uuid_len))
#define SPP_SERVICE_NAME_ELEMENT_LEN(name_len)  (2 + (name_len))
#define SPP_LANG_BASE_ELEMENT_LEN               (11)

osMutexDef(BTS_SPP_MUTEX);

typedef struct {
    struct co_list_node node;
    uint16_t local_server_channel;
    const bt_spp_callbacks_t *callbacks;
    bt_sdp_record_attr_t *sdp_attr;
    uint16_t sdp_attr_num;
} bts_spp_port_t;

typedef struct {
    struct co_list_node spp_port_list;
    bool init_done;
    osMutexId mutex;
} bts_spp_context_t;

static bts_spp_context_t spp_context;

static uint16_t spp_fill_sdp_service_class_id_list(uint8_t *buf, const bts_spp_service_class_params_t *service_class)
{
    uint8_t *buf_base = buf;

    BTS_UINT8_TO_BE_STREAM(buf, DETD_SEQ + DESD_ADD_8BITS);
    BTS_UINT8_TO_BE_STREAM(buf, 1 + service_class->uuid_len);

    if (service_class->uuid_len == 2)
    {
        // UUID 16
        BTS_UINT8_TO_BE_STREAM(buf, DETD_UUID + DESD_2BYTES);
        BTS_UINT16_TO_BE_STREAM(buf, *((uint16_t *)service_class->uuid));
    }
    else if (service_class->uuid_len == 16)
    {
        // UUID 128
        BTS_UINT8_TO_BE_STREAM(buf, DETD_UUID + DESD_16BYTES);
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)service_class->uuid + 3));
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)service_class->uuid + 2));
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)service_class->uuid + 1));
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)service_class->uuid));
    }
    else
    {
        ASSERT(0, "spp_fill_sdp_service_class_id_list error uuid_len");
    }

    return buf - buf_base;
}

static uint16_t spp_fill_sdp_protocol_descriptor_list(uint8_t *buf, const bts_spp_protocol_desc_params_t *protocol_desc)
{
    uint8_t *buf_base = buf;

    // Data element sequence, 12 bytes
    BTS_UINT8_TO_BE_STREAM(buf, DETD_SEQ + DESD_ADD_8BITS);
    BTS_UINT8_TO_BE_STREAM(buf, 12);

    // Data element sequence for L2CAP, 3 bytes
    BTS_UINT8_TO_BE_STREAM(buf, DETD_SEQ + DESD_ADD_8BITS);
    BTS_UINT8_TO_BE_STREAM(buf, 3);
    BTS_UINT8_TO_BE_STREAM(buf, DETD_UUID + DESD_2BYTES);
    BTS_UINT16_TO_BE_STREAM(buf, PROT_L2CAP)

    // Data element sequence for RFCOMM, 5 bytes
    BTS_UINT8_TO_BE_STREAM(buf, DETD_SEQ + DESD_ADD_8BITS);
    BTS_UINT8_TO_BE_STREAM(buf, 5);
    BTS_UINT8_TO_BE_STREAM(buf, DETD_UUID + DESD_2BYTES);
    BTS_UINT16_TO_BE_STREAM(buf, PROT_RFCOMM);
    BTS_UINT8_TO_BE_STREAM(buf, DETD_UINT + DESD_1BYTE);
    BTS_UINT8_TO_BE_STREAM(buf, protocol_desc->rfcomm_channel);

    return buf - buf_base;
}

static uint16_t spp_fill_sdp_profile_descriptor_list(uint8_t *buf, const bts_spp_profile_desc_params_t *profile_desc)
{
    uint8_t *buf_base = buf;

    // Data element sequence
    BTS_UINT8_TO_BE_STREAM(buf, DETD_SEQ + DESD_ADD_8BITS)
    BTS_UINT8_TO_BE_STREAM(buf, 6 + profile_desc->uuid_len);

    // Data element sequence for ProfileDescriptor
    BTS_UINT8_TO_BE_STREAM(buf, DETD_SEQ + DESD_ADD_8BITS)
    BTS_UINT8_TO_BE_STREAM(buf, 4 + profile_desc->uuid_len);

    if (profile_desc->uuid_len == 2)
    {
        // UUID 16
        BTS_UINT8_TO_BE_STREAM(buf, DETD_UUID + DESD_2BYTES);
        BTS_UINT16_TO_BE_STREAM(buf, *((uint16_t *)profile_desc->uuid));
    }
    else if (profile_desc->uuid_len == 16)
    {
        // UUID 128
        BTS_UINT8_TO_BE_STREAM(buf, DETD_UUID + DESD_16BYTES);
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)profile_desc->uuid + 3));
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)profile_desc->uuid + 2));
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)profile_desc->uuid + 1));
        BTS_UINT32_TO_BE_STREAM(buf, *((uint32_t *)profile_desc->uuid));
    }
    else
    {
        ASSERT(0, "spp_fill_sdp_profile_descriptor_list error uuid_len");
    }

    BTS_UINT8_TO_BE_STREAM(buf, DETD_UINT + DESD_2BYTES);
    BTS_UINT16_TO_BE_STREAM(buf, 0x0102);

    return buf - buf_base;
}

static uint16_t spp_fill_sdp_service_name(uint8_t *buf, const bts_spp_service_name_params_t *service_name)
{
    uint8_t *buf_base = buf;

    // header
    BTS_UINT8_TO_BE_STREAM(buf, DETD_TEXT + DESD_ADD_8BITS);
    BTS_UINT8_TO_BE_STREAM(buf, service_name->name_len);
    // service_name
    BTS_ARRAY_TO_BE_STREAM(buf, service_name->name, service_name->name_len);

    return buf - buf_base;
}

static uint16_t spp_fill_sdp_language_base_id_list(uint8_t *buf, const bts_spp_language_base_params_t *language_base)
{
    uint8_t *buf_base = buf;

    // header
    BTS_UINT8_TO_BE_STREAM(buf, DETD_SEQ + DESD_ADD_8BITS);
    BTS_UINT8_TO_BE_STREAM(buf, 9);
    // language id
    BTS_UINT8_TO_BE_STREAM(buf, DETD_UINT + DESD_2BYTES);
    BTS_UINT16_TO_BE_STREAM(buf, language_base->language);
    // character encoding
    BTS_UINT8_TO_BE_STREAM(buf, DETD_UINT + DESD_2BYTES);
    BTS_UINT16_TO_BE_STREAM(buf, language_base->character_encoding);
    // base attribute id
    BTS_UINT8_TO_BE_STREAM(buf, DETD_UINT + DESD_2BYTES);
    BTS_UINT16_TO_BE_STREAM(buf, language_base->base_attribute_id);

    return buf - buf_base;
}

static uint16_t spp_create_sdp_record(bt_sdp_record_attr_t **sdp_record, const bts_spp_sdp_params_t *params)
{
    uint16_t record_len = 0;
    uint16_t check_len = 0;
    uint8_t record_num = 0;
    uint8_t record_index = 0;
    uint8_t *data_index = NULL;

    if (params == NULL)
    {
        DEBUG_ERROR(0, "%s invalid params!", __func__);
        return 0;
    }

    // AID_SERVICE_CLASS_ID_LIST element len.
    if (params->service_class)
    {
        record_len += SPP_SERVICE_CLASS_ELEMENT_LEN(params->service_class->uuid_len);
        record_num += 1;
    }
    else
    {
        DEBUG_ERROR(0, "%s invalid service_class params!", __func__);
        return 0;
    }

    // AID_PROTOCOL_DESC_LIST element len.
    if (params->protocol_desc)
    {
        record_len += SPP_PROTOCOL_DESC_ELEMENT_LEN;
        record_num += 1;
    }
    else
    {
        DEBUG_ERROR(0, "%s invalid protocol_desc params!", __func__);
        return 0;
    }

    // AID_BT_PROFILE_DESC_LIST element len.
    if (params->profile_desc)
    {
        record_len += SPP_PROFILE_DESC_ELEMENT_LEN(params->profile_desc->uuid_len);
        record_num += 1;
    }
    else
    {
        DEBUG_WARNING(0, "%s invalid profile_desc params!", __func__);
    }

    // AID_SERVICE_NAME element len.
    if (params->service_name)
    {
        record_len += SPP_SERVICE_NAME_ELEMENT_LEN(params->service_name->name_len);
        record_num += 1;
    }
    else
    {
        DEBUG_WARNING(0, "%s invalid service_name params!", __func__);
    }

    // AID_LANG_BASE_ID_LIST element len.
    if (params->language_base)
    {
        record_len += SPP_LANG_BASE_ELEMENT_LEN;
        record_num += 1;
    }
    else
    {
        DEBUG_WARNING(0, "%s invalid language_base params!", __func__);
    }

    record_len += sizeof(bt_sdp_record_attr_t) * record_num;
    *sdp_record = (bt_sdp_record_attr_t *)bes_bt_buf_malloc(record_len);
    if (*sdp_record == NULL)
    {
        DEBUG_ERROR(0, "%s alloc sdp_record failed!", __func__);
        return 0;
    }

    DEBUG_INFO(0, "%s %d record_num=%d, record_len=%d", __func__, __LINE__, record_num, record_len);

    // Fill sdp_record
    data_index = (uint8_t *)(*sdp_record) + (sizeof(bt_sdp_record_attr_t) * record_num);
    if (params->service_class)
    {
        (*sdp_record)[record_index].attr_id = AID_SERVICE_CLASS_ID_LIST;
        (*sdp_record)[record_index].data = data_index;
        (*sdp_record)[record_index].data_len = spp_fill_sdp_service_class_id_list(data_index, params->service_class);
        data_index += (*sdp_record)[record_index].data_len;
        record_index += 1;
    }

    DEBUG_INFO(0, "%s %d record_index=%d, data_index=%d", __func__, __LINE__, record_index, (data_index - (uint8_t *)(*sdp_record)));

    if (params->protocol_desc)
    {
        (*sdp_record)[record_index].attr_id = AID_PROTOCOL_DESC_LIST;
        (*sdp_record)[record_index].data = data_index;
        (*sdp_record)[record_index].data_len = spp_fill_sdp_protocol_descriptor_list(data_index, params->protocol_desc);
        data_index += (*sdp_record)[record_index].data_len;
        record_index += 1;
    }

    DEBUG_INFO(0, "%s %d record_index=%d, data_index=%d", __func__, __LINE__, record_index, (data_index - (uint8_t *)(*sdp_record)));

    if (params->profile_desc)
    {
        (*sdp_record)[record_index].attr_id = AID_BT_PROFILE_DESC_LIST;
        (*sdp_record)[record_index].data = data_index;
        (*sdp_record)[record_index].data_len = spp_fill_sdp_profile_descriptor_list(data_index, params->profile_desc);
        data_index += (*sdp_record)[record_index].data_len;
        record_index += 1;
    }

    DEBUG_INFO(0, "%s %d record_index=%d, data_index=%d", __func__, __LINE__, record_index, (data_index - (uint8_t *)(*sdp_record)));

    if (params->service_name)
    {
        (*sdp_record)[record_index].attr_id = AID_SERVICE_NAME + 0x0100;
        (*sdp_record)[record_index].data = data_index;
        (*sdp_record)[record_index].data_len = spp_fill_sdp_service_name(data_index, params->service_name);
        data_index += (*sdp_record)[record_index].data_len;
        record_index += 1;
    }

    DEBUG_INFO(0, "%s %d record_index=%d, data_index=%d", __func__, __LINE__, record_index, (data_index - (uint8_t *)(*sdp_record)));

    if (params->language_base)
    {
        (*sdp_record)[record_index].attr_id = AID_LANG_BASE_ID_LIST;
        (*sdp_record)[record_index].data = data_index;
        (*sdp_record)[record_index].data_len = spp_fill_sdp_language_base_id_list(data_index, params->language_base);
        data_index += (*sdp_record)[record_index].data_len;
        record_index += 1;
    }

    // Check
    ASSERT(record_index == record_num, "spp_create_sdp_record record_num check failed %d %d!", record_index, record_num);
    check_len += (sizeof(bt_sdp_record_attr_t) * record_num);
    for (uint8_t i = 0; i < record_num; i++)
    {
        check_len += (*sdp_record)[i].data_len;
    }
    ASSERT(check_len == record_len, "spp_create_sdp_record record_len check failed %d %d!", check_len, record_len);

    return record_num;
}

static void bts_spp_mutex_lock()
{
    if (spp_context.mutex)
    {
        osMutexWait(spp_context.mutex, osWaitForever);
    }
}

static void bts_spp_mutex_unlock()
{
    if (spp_context.mutex)
    {
        osMutexRelease(spp_context.mutex);
    }
}

static bts_spp_port_t *bts_spp_find_port(bt_rfcomm_channel_t local_server_channel)
{
    struct co_list_node *spp_node = NULL;
    bts_spp_port_t *spp_port = NULL;

    bts_spp_mutex_lock();
    colist_iterate(spp_node, &spp_context.spp_port_list)
    {
        if (spp_node == NULL)
        {
            DEBUG_WARNING(0, "bts_spp_find_port: iterate warning!");
            break;
        }

        spp_port = colist_structure(spp_node, bts_spp_port_t, node);
        if (spp_port != NULL && spp_port->local_server_channel == local_server_channel)
        {
            break;
        }

        spp_port = NULL;
    }
    bts_spp_mutex_unlock();

    DEBUG_VERBOSE(0, "bts_spp_find_port: %s", spp_port ? "success" : "fail");
    return spp_port;
}

static bool bts_spp_add_port(bts_spp_port_t **spp_port)
{
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_add_port: invalid spp port ptr!");
        return false;
    }

    *spp_port = (bts_spp_port_t *)bes_bt_buf_malloc(sizeof(bts_spp_port_t));
    if (*spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_add_port: spp port alloc failed!");
        return false;
    }

    memset(*spp_port, 0, sizeof(bts_spp_port_t));

    bts_spp_mutex_lock();
    colist_addto_tail(&((*spp_port)->node), &spp_context.spp_port_list);
    bts_spp_mutex_unlock();

    return true;
}

static bool bts_spp_del_port(bts_spp_port_t *spp_port)
{
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_del_port: invalid spp port!");
        return false;
    }

    bts_spp_mutex_lock();
    if (colist_is_node_on_list(&spp_context.spp_port_list, &spp_port->node))
    {
        colist_delete(&spp_port->node);
    }
    else
    {
        DEBUG_WARNING(0, "bts_spp_del_port: invalid spp node!");
    }
    bts_spp_mutex_unlock();

    if (spp_port->sdp_attr)
    {
        bes_bt_buf_free(spp_port->sdp_attr);
    }
    else
    {
        DEBUG_WARNING(0, "bts_spp_del_port: invalid spp attr!");
    }

    bes_bt_buf_free(spp_port);
    return true;
}

POSSIBLY_UNUSED static int bt_spp_client_event_callback(const bt_bdaddr_t *address, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    bts_spp_port_t *spp_port = NULL;
    bt_spp_event_params_t event_params;

    if (param == NULL || param->spp_chan == NULL ||
        param->spp_chan->port == NULL)
    {
        DEBUG_ERROR(0, "spp_client: invalid param!");
        return 0;
    }

    spp_port = bts_spp_find_port((bt_rfcomm_channel_t)param->spp_chan->port->local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "spp_client: invalid local_server_channel %d!", param->spp_chan->port->local_server_channel);
        return 0;
    }

    if (spp_port->callbacks == NULL || spp_port->callbacks->client_event_cb == NULL)
    {
        DEBUG_ERROR(0, "spp_client: invalid event callback!");
        return 0;
    }

    DEBUG_INFO(0, "spp_client: event %d", event);

    memset(&event_params, 0, sizeof(bt_spp_event_params_t));
    event_params.local_server_channel = (bt_rfcomm_channel_t)param->spp_chan->port->local_server_channel;
    event_params.connhdl = param->spp_chan->rfcomm_handle;
    event_params.error_code = param->error_code;

    switch (event)
    {
        case BT_SPP_EVENT_OPENED:
            spp_port->callbacks->client_event_cb(address, BT_SPP_EVENT_CONNECTED, &event_params);
            break;
        case BT_SPP_EVENT_CLOSED:
            spp_port->callbacks->client_event_cb(address, BT_SPP_EVENT_DISCONNECTED, &event_params);
            break;
        case BT_SPP_EVENT_TX_DONE:
            event_params.params.send_done.priv = param->rx_data_ptr;
            spp_port->callbacks->client_event_cb(address, BT_SPP_EVENT_SEND_DONE, &event_params);
            break;
        case BT_SPP_EVENT_RX_DATA:
            event_params.params.recv_data.data = param->rx_data_ptr;
            event_params.params.recv_data.size = param->rx_data_len;
            spp_port->callbacks->client_event_cb(address, BT_SPP_EVENT_RECV_DATA, &event_params);
            break;
        case BT_SPP_EVENT_GIVE_CREDITS:
            event_params.params.recv_credit.credits = param->give_credits;
            spp_port->callbacks->client_event_cb(address, BT_SPP_EVENT_RECV_CREDIT, &event_params);
            break;
        default:
            break;
    }

    return 0;
}

POSSIBLY_UNUSED static int bt_spp_server_event_callback(const bt_bdaddr_t *address, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    bts_spp_port_t *spp_port = NULL;
    bt_spp_event_params_t event_params;

    if (param == NULL || param->spp_chan == NULL ||
        param->spp_chan->port == NULL)
    {
        DEBUG_ERROR(0, "spp_server: invalid param!");
        return 0;
    }

    spp_port = bts_spp_find_port((bt_rfcomm_channel_t)param->spp_chan->port->local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "spp_server: invalid local_server_channel %d!", param->spp_chan->port->local_server_channel);
        return 0;
    }

    if (spp_port->callbacks == NULL || spp_port->callbacks->server_event_cb == NULL)
    {
        DEBUG_ERROR(0, "spp_server: invalid event callback!");
        return 0;
    }

    DEBUG_INFO(0, "spp_server: event %d", event);

    memset(&event_params, 0, sizeof(bt_spp_event_params_t));
    event_params.connhdl = param->spp_chan->rfcomm_handle;
    event_params.error_code = param->error_code;

    switch (event)
    {
        case BT_SPP_EVENT_OPENED:
            spp_port->callbacks->server_event_cb(address, BT_SPP_EVENT_CONNECTED, &event_params);
            break;
        case BT_SPP_EVENT_CLOSED:
            spp_port->callbacks->server_event_cb(address, BT_SPP_EVENT_DISCONNECTED, &event_params);
            break;
        case BT_SPP_EVENT_TX_DONE:
            event_params.params.send_done.priv = param->rx_data_ptr;
            spp_port->callbacks->server_event_cb(address, BT_SPP_EVENT_SEND_DONE, &event_params);
            break;
        case BT_SPP_EVENT_RX_DATA:
            event_params.params.recv_data.data = param->rx_data_ptr;
            event_params.params.recv_data.size = param->rx_data_len;
            spp_port->callbacks->server_event_cb(address, BT_SPP_EVENT_RECV_DATA, &event_params);
            break;
        case BT_SPP_EVENT_GIVE_CREDITS:
            event_params.params.recv_credit.credits = param->give_credits;
            spp_port->callbacks->server_event_cb(address, BT_SPP_EVENT_RECV_CREDIT, &event_params);
            break;
        default:
            break;
    }

    return 0;
}

POSSIBLY_UNUSED static int bt_spp_connect_request_callback(const bt_bdaddr_t *address, uint16_t local_server_channel)
{

    bts_spp_port_t *spp_port = NULL;

    spp_port = bts_spp_find_port((bt_rfcomm_channel_t)local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bt_spp_connect_request_callback: invalid conn req %d !",
            local_server_channel);
        return 0;
    }

    if (spp_port->callbacks && spp_port->callbacks->conn_req_cb)
    {
        return spp_port->callbacks->conn_req_cb(address, (bt_rfcomm_channel_t)local_server_channel);
    }

    return 1;
}

bts_status_t bts_spp_init(bt_rfcomm_channel_t local_server_channel, uint16_t rx_buff_size, const bts_spp_sdp_params_t *params, const bt_spp_callbacks_t *callbacks)
{
    bts_spp_port_t *spp_port = NULL;
    bt_status_t status = BT_STS_SUCCESS;
    bool ret = true;

    // TODO: maybe initialize elsewhere
    if (spp_context.init_done == false)
    {
        INIT_LIST_HEAD(&spp_context.spp_port_list);
        if (spp_context.mutex == NULL)
        {
            spp_context.mutex = osMutexCreate(osMutex(BTS_SPP_MUTEX));
        }
        spp_context.init_done = true;
    }

    spp_port = bts_spp_find_port(local_server_channel);
    if (spp_port)
    {
        DEBUG_ERROR(0, "bts_spp_init: channel %d already init!", local_server_channel);
        return BTS_ST_FAILED;
    }

    ret = bts_spp_add_port(&spp_port);
    if (ret == false || spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_init: add spp port failed!");
        return BTS_ST_FAILED;
    }

    spp_port->local_server_channel = local_server_channel;
    spp_port->callbacks = callbacks;

    if (params == NULL)
    {
        // Perhaps just want to be a client
        spp_port->sdp_attr_num = 0;
        spp_port->sdp_attr = NULL;
        DEBUG_WARNING(0, "bts_spp_init: not create sdp attr!");
    }
    else
    {
        spp_port->sdp_attr_num = spp_create_sdp_record(&spp_port->sdp_attr, params);
        if (spp_port->sdp_attr_num == 0 || spp_port->sdp_attr == NULL)
        {
            bts_spp_del_port(spp_port);
            DEBUG_ERROR(0, "bts_spp_init: create sdp attr failed!");
            return BTS_ST_FAILED;
        }
    }

    status = btif_spp_create_port((uint8_t)local_server_channel, spp_port->sdp_attr, spp_port->sdp_attr_num);
    if (status != BT_STS_SUCCESS && status != BT_STS_PENDING)
    {
        bts_spp_del_port(spp_port);
        DEBUG_ERROR(0, "bts_spp_init: create spp port failed!");
        return BTS_ST_FAILED;
    }

    status = btif_spp_set_callback((uint8_t)local_server_channel, rx_buff_size, bt_spp_server_event_callback, bt_spp_client_event_callback);
    if (status != BT_STS_SUCCESS && status != BT_STS_PENDING)
    {
        bts_spp_del_port(spp_port);
        DEBUG_ERROR(0, "bts_spp_init: spp set callback failed!");
        return BTS_ST_FAILED;
    }

    return BTS_ST_SUCCESS;
}

bts_status_t bts_spp_deinit(bt_rfcomm_channel_t local_server_channel)
{
    bts_spp_port_t *spp_port = NULL;
    bt_status_t status = BT_STS_SUCCESS;

    spp_port = bts_spp_find_port(local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_deinit: find spp port failed!");
        return BTS_ST_FAILED;
    }

    status = btif_spp_remove_listen((uint8_t)local_server_channel);
    if (status != BT_STS_SUCCESS && status != BT_STS_PENDING)
    {
        DEBUG_WARNING(0, "bts_spp_deinit: remove spp listen failed!");
    }

    bts_spp_del_port(spp_port);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_spp_control_credit_by_self(bt_rfcomm_channel_t local_server_channel, bool enable)
{
    bts_spp_port_t *spp_port = NULL;
    bt_status_t status = BT_STS_SUCCESS;

    spp_port = bts_spp_find_port(local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_deinit: find spp port failed!");
        return BTS_ST_FAILED;
    }

    status = btif_spp_set_app_layer_give_credit((uint8_t)local_server_channel, enable);
    if (status == BT_STS_SUCCESS || status == BT_STS_PENDING)
    {
        return BTS_ST_SUCCESS;
    }

    DEBUG_ERROR(0, "bts_spp_auto_give_credits: set auto give credits failed!");
    return BTS_ST_FAILED;
}

bts_status_t bts_spp_server_start(bt_rfcomm_channel_t local_server_channel, bool support_multi_device)
{
    bts_spp_port_t *spp_port = NULL;
    bt_status_t status = BT_STS_SUCCESS;

    spp_port = bts_spp_find_port(local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_server_start: find spp port failed!");
        return BTS_ST_FAILED;
    }

    status = btif_spp_listen((uint8_t)local_server_channel, support_multi_device, bt_spp_connect_request_callback);
    if (status != BT_STS_SUCCESS && status != BT_STS_PENDING)
    {
        DEBUG_ERROR(0, "bts_spp_server_start: spp listen failed!");
        return BTS_ST_FAILED;
    }

    DEBUG_INFO(0, "bts_spp_server_start: channel %d, multipoint %d", local_server_channel, support_multi_device);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_spp_server_stop(bt_rfcomm_channel_t local_server_channel)
{
    bts_spp_port_t *spp_port = NULL;
    bt_status_t status = BT_STS_SUCCESS;

    spp_port = bts_spp_find_port(local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_server_stop: find spp port failed!");
        return BTS_ST_FAILED;
    }

    status = btif_spp_remove_listen((uint8_t)local_server_channel);
    if (status != BT_STS_SUCCESS && status != BT_STS_PENDING)
    {
        DEBUG_ERROR(0, "bts_spp_server_stop: remove spp listen failed!");
        return BTS_ST_FAILED;
    }

    DEBUG_INFO(0, "bts_spp_server_stop: channel %d", local_server_channel);
    return BTS_ST_SUCCESS;
}

bts_status_t bts_spp_connect_by_uuid(const bt_bdaddr_t *address, bt_rfcomm_channel_t local_server_channel, const uint8_t *uuid, uint8_t uuid_len)
{
    bts_spp_port_t *spp_port = NULL;
    bt_status_t status = BT_STS_SUCCESS;

    spp_port = bts_spp_find_port(local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_connect_by_uuid: find spp port failed!");
        return BTS_ST_FAILED;
    }

    status = btif_spp_connect((bt_bdaddr_t *)address, (uint8_t)local_server_channel, uuid, uuid_len);
    if (status == BT_STS_SUCCESS || status == BT_STS_PENDING)
    {
        return BTS_ST_SUCCESS;
    }

    DEBUG_ERROR(0, "bts_spp_connect_by_uuid: connect by uuid failed!");
    return BTS_ST_FAILED;
}

bts_status_t bts_spp_connect_by_channel(const bt_bdaddr_t *address, bt_rfcomm_channel_t local_server_channel, bt_rfcomm_channel_t remote_server_channel)
{
    bts_spp_port_t *spp_port = NULL;
    bt_status_t status = BT_STS_SUCCESS;

    spp_port = bts_spp_find_port(local_server_channel);
    if (spp_port == NULL)
    {
        DEBUG_ERROR(0, "bts_spp_connect_by_uuid: find spp port failed!");
        return BTS_ST_FAILED;
    }

    status = btif_spp_connect_server_channel((bt_bdaddr_t *)address, (uint8_t)local_server_channel, (uint8_t)remote_server_channel);
    if (status == BT_STS_SUCCESS || status == BT_STS_PENDING)
    {
        return BTS_ST_SUCCESS;
    }

    DEBUG_ERROR(0, "bts_spp_connect_by_uuid: connect by uuid failed!");
    return BTS_ST_FAILED;
}

bts_status_t bts_spp_disconnect(bt_spp_connhdl_t connhdl, uint8_t reason)
{
    bt_status_t status = BT_STS_SUCCESS;
    status = btif_spp_disconnect(connhdl, reason);
    if (status == BT_STS_SUCCESS || status == BT_STS_PENDING)
    {
        return BTS_ST_SUCCESS;
    }

    DEBUG_ERROR(0, "bts_spp_disconnect: disconnect failed!");
    return BTS_ST_FAILED;
}

bts_status_t bts_spp_send_data(bt_spp_connhdl_t connhdl, const uint8_t *data, uint16_t size)
{
    bt_status_t status = BT_STS_SUCCESS;
    status = btif_spp_write(connhdl, data, size);
    if (status == BT_STS_SUCCESS || status == BT_STS_PENDING)
    {
        return BTS_ST_SUCCESS;
    }

    DEBUG_ERROR(0, "bts_spp_write: write failed!");
    return BTS_ST_FAILED;
}

uint16_t bts_spp_get_free_send_buf_size(bt_spp_connhdl_t connhdl)
{
    return btif_spp_count_free_tx_buf_cnt(connhdl);
}

bts_status_t bts_spp_send_credit(bt_spp_connhdl_t connhdl, uint8_t credits)
{
    bt_status_t status = BT_STS_SUCCESS;
    status = btif_spp_give_handled_credits(connhdl, credits);
    if (status == BT_STS_SUCCESS || status == BT_STS_PENDING)
    {
        return BTS_ST_SUCCESS;
    }

    DEBUG_ERROR(0, "bts_spp_give_credits: send credits failed!");
    return BTS_ST_FAILED;
}