#include "tile_storage.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "tile_target_ble.h"
#include "tile_toa_module.h"
#include "tile_service.h"
#include "nvrecord_extension.h"
#include "tile_trm_module.h"
#include "tile_gap_driver.h"
#include "tile_features.h"

static void app_ble_tile_init(void);

//static int app_tile_send_via_notification_handler(ke_msg_id_t const msgid,struct tile_gatt_tx_data_req_t const *param,ke_task_id_t const dest_id,ke_task_id_t const src_id);

struct tile_checked_tag     app_tile_checked_env;
struct tile_unchecked_tag   app_tile_unchecked_env;
struct tile_persist_tag     app_tile_persist;


struct app_tile_env_tag {
  uint8_t connectionIndex;
  uint8_t isCmdNotificationEnabled;
};

static app_tile_tx_done_t tx_done_callback = NULL;

static struct app_tile_env_tag app_tile_env;

static osMutexId tile_ble_mutex_id;
osMutexDef(tile_ble_mutex);

bool app_tile_ble_is_connected( void ) {
  return (BES_BLE_INVALID_CONNECTION_INDEX
      != app_tile_env.connectionIndex);
}

void app_tile_init(void)
{

    app_ble_tile_init();

    TRACE(1,"%s",__func__);
    memset(&app_tile_checked_env, 0, sizeof(app_tile_checked_env));
    memset(&app_tile_unchecked_env, 0, sizeof(app_tile_unchecked_env));
    tile_storage_init();
    TRACE(1,"line %d", __LINE__);
    TRACE(0,"TILE KEY:");
    DUMP8("%02x ", tile_checked->tile_auth_key, 16);
    TRACE(0,"TILE ID:");
    DUMP8("%02x ", tile_checked->tile_id, 8);
    tile_service_init();
    TRACE(1,"line %d", __LINE__);
    //tile_trm_register();
    //TRACE(1,"line %d", __LINE__);
    tile_ble_mutex_id = osMutexCreate((osMutex(tile_ble_mutex)));
    TRACE(1,"line %d", __LINE__);
}

bool app_tile_disconnect(void)
{
    if (BES_BLE_INVALID_CONNECTION_INDEX != app_tile_env.connectionIndex)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/************************private variable defination************************/

/****************************function defination****************************/
void tile_ble_data_fill_handler(void *param)
{
    TRACE(1,"[%s]+++", __func__);

    uint16_t tile_service_uuid;
    uint16_t adv_interval;
    uint8_t  tile_service_data_length;
    uint8_t  tile_service_data[TILE_SERVICE_DATA_MAX_LENGTH];
    uint8_t  manuf;

    BLE_ADV_PARAM_T *advInfo = ( BLE_ADV_PARAM_T * )param;

        //Get Service Data
    tile_gap_get_adv_params(&adv_interval, &tile_service_uuid, &tile_service_data_length, tile_service_data, &manuf);
    if(manuf)
        tile_gap_get_manuf_adv_params(&adv_interval, &tile_service_uuid, &tile_service_data_length, tile_service_data, 0);

    //Set Service UUID
    advInfo->advData[advInfo->advDataLen++] = 0x03;
    advInfo->advData[advInfo->advDataLen++] = 0x03;
    advInfo->advData[advInfo->advDataLen++] = (tile_service_uuid >> 0) & 0xFF;
    advInfo->advData[advInfo->advDataLen++] = (tile_service_uuid >> 8) & 0xFF;

    //Set Service Data
    advInfo->advData[advInfo->advDataLen++] = (tile_service_data_length + 3);     //Default 3 byte for Type and 16 UUID
    advInfo->advData[advInfo->advDataLen++] = 0x16; //Service Data;
    advInfo->advData[advInfo->advDataLen++] = (tile_service_uuid & 0xFF);
    advInfo->advData[advInfo->advDataLen++] = (tile_service_uuid >> 8);

    if(tile_service_data_length > 0)
    {
        memcpy(&advInfo->advData[advInfo->advDataLen], tile_service_data, tile_service_data_length);
        advInfo->advDataLen+=tile_service_data_length;
    }
    
    TRACE(1,"[%s]---", __func__);

#ifdef IBRT
    bool adv_enabled = true;
    //if (1 != app_ibrt_if_get_ui_role())
    //{
     //   adv_enabled = true;
    //}
    bes_ble_gap_data_fill_enable(USER_TILE, adv_enabled);
#endif    
}


static void tile_connected_evt_handler(uint8_t conidx, uint16_t interval,
                                                 uint16_t latency, uint16_t timeout)
{
    TRACE(0,"connection req received by tile.");
    struct tile_conn_params params;
    TRACE(1,"tile_checked->mode = %d", tile_checked->mode);

    if(0x02 != tile_checked->mode)
    {
        //  when the Tile is not activated, the Interim TileID, Key is used.
#if CUSTOM_INFORMATION_TILE
        TRACE(0,"custom information");
        tile_get_interim_key(tile_checked->tile_auth_key);
        tile_get_interim_id(tile_checked->tile_id);
#else
        memcpy(tile_checked->tile_id, interim_tile_id, 8);
        memcpy(tile_checked->tile_auth_key, interim_tile_key, 16);
#endif
    }
    TRACE(0,"tile_checked->tile_auth_key:");
    DUMP8("%02x ", tile_checked->tile_auth_key, 16);
    /* Tell Tile Lib about the connection */
    params.conn_interval = interval;
    params.slave_latency = latency;
    params.conn_sup_timeout = timeout;
    TRACE(1,"SIZE %d", sizeof(struct tile_conn_params));
    app_tile_env.connectionIndex = conidx;
    app_tile_env.isCmdNotificationEnabled = false;
    tile_gap_connected(&params);

    //cancel this line and Let start by app call
    //app_tile_get_rssi_timer_init();
}

static void tile_disconnected_evt_handler(uint8_t conidx)
{
    if(conidx == app_tile_env.connectionIndex)
    {
        TRACE(0,"app_tile_disconnected_evt_handler");

        app_tile_env.connectionIndex = BES_BLE_INVALID_CONNECTION_INDEX;
        app_tile_env.isCmdNotificationEnabled = false;
        tile_gap_disconnected();

        app_tile_get_rssi_timer_cancel();

        //if(get_rssi_timer_id)
         //osTimerStop(get_rssi_timer_id);
    }
}

void tile_ble_conn_parameter_updated(uint8_t conidx, uint16_t interval,
                                                 uint16_t latency, uint16_t timeout)
{
    struct tile_conn_params params;
    
    /* Tell Tile Lib about the connection */
    params.conn_interval = interval;
    params.slave_latency = latency;
    params.conn_sup_timeout = timeout;
    
    tile_gap_params_updated(&params);
}


//update connection param
static void tile_channel_connected_handler(uint8_t conidx, uint8_t handle, uint8_t status)
{
    TRACE(1,"conidx %d", conidx);

    app_tile_env.connectionIndex = conidx;

    app_tile_env.isCmdNotificationEnabled = true;

    TRACE(0,"toa_queue_buffer");

    for(uint16_t i=0;i<TOA_QUEUE_BUFFER_SIZE;i++)
    {
       // TRACE(1,"toa_queue_buf %x",toa_queue_buffer[i]);
    }

    tile_toa_transport_ready(true);

    TRACE(0,"BLE connect success");
}

static void tile_channel_disconnected_handler(uint8_t conidx, uint8_t handle)
{
    app_tile_env.isCmdNotificationEnabled = false;
}

static void tile_tx_data_sent_handler(uint8_t conidx, uint8_t result)
{
    if (NULL != tx_done_callback) {
            tx_done_callback();
    }

    tile_toa_response_sent_ok();
}

static void tile_rx_received_handler(uint8_t conidx, uint8_t *data, uint8_t data_len)
{
    TRACE(1,"app_tile_rx_received_handler,length is %d",data_len);
    tile_toa_command_received(data, data_len);
}

static void tile_event_cb(bes_ble_tile_event_param_t *param)
{
    switch(param->event_type ) {
        case BES_BLE_TILE_CONN_EVENT:
            tile_connected_evt_handler(param->conidx, param->data.ble_conn.interval,
                                       param->data.ble_conn.latency, param->data.ble_conn.conn_sup_timeout);
            break;
        case BES_BLE_TILE_DISCONN_EVENT:
            tile_disconnected_evt_handler(param->conidx);
            break;
        case BES_BLE_TILE_CONN_UPDATE_EVENT:
            tile_ble_conn_parameter_updated(param->conidx, param->data.ble_conn.interval,
                                            param->data.ble_conn.latency, param->data.ble_conn.conn_sup_timeout);
            break;
        case BES_BLE_TILE_CH_CONN_EVENT:
            tile_channel_connected_handler(param->conidx, param->data.channel_conn.hdl, param->data.channel_conn.status);
            break;
        case BES_BLE_TILE_CH_DISCONN_EVENT:
            tile_channel_disconnected_handler(param->conidx, param->data.channel_conn.hdl);
            break;
        case BES_BLE_TILE_TX_DATA_DONE_EVENT:
            tile_tx_data_sent_handler(param->conidx, param->data.result);
            break;
        case BES_BLE_TILE_RECEIVE_EVENT:
            tile_rx_received_handler(param->conidx, param->data.receive.data, param->data.receive.data_len);
            break;
        default:
            break;
    }
}

static void app_ble_tile_init(void)
{

    TRACE(1,"%s",__func__);

    //reset the environment;

    app_tile_env.connectionIndex = BES_BLE_INVALID_CONNECTION_INDEX;
    app_tile_env.isCmdNotificationEnabled = false; 

    bes_ble_gap_register_data_fill_handle(USER_TILE, ( BLE_DATA_FILL_FUNC_T )tile_ble_data_fill_handler, true);

    bes_ble_tile_event_cb_reg(tile_event_cb);

}

void app_tile_ble_disconnected_evt_handler(uint8_t conidx) {
    if (conidx == app_tile_env.connectionIndex)
    {
        TRACE(1,"%s", __func__);
        osMutexWait(tile_ble_mutex_id, osWaitForever);
        app_tile_env.connectionIndex = BES_BLE_INVALID_CONNECTION_INDEX;

        osMutexRelease(tile_ble_mutex_id);
    }
    tile_toa_transport_ready(false);
}

static osTimerId get_rssi_timer_id = NULL;
#define TILE_GET_RSSI_TIME_VALUE      800
static void app_tile_get_rssi_handler(void const *param);
osTimerDef (TILE_GET_RSSI_TIME, app_tile_get_rssi_handler);
void app_tile_get_rssi_timer_init(void)
{
    TRACE(1,"%s",__func__);
    if (get_rssi_timer_id == NULL)
    {
        get_rssi_timer_id = osTimerCreate(osTimer(TILE_GET_RSSI_TIME), osTimerPeriodic, NULL);
    }
    osTimerStart(get_rssi_timer_id, TILE_GET_RSSI_TIME_VALUE);
}
void app_tile_get_rssi_timer_cancel(void)
{
    TRACE(1,"%s",__func__);
    if(get_rssi_timer_id)
        osTimerStop(get_rssi_timer_id);
}

static void app_tile_get_rssi_handler(void const *param)
{
    int8_t  rssi = bes_ble_gap_get_rssi(app_tile_ble_get_connection_index());
    //TRACE(1,"rssi is %d",rssi);
    tile_trm_rssi(rssi);
}

uint8_t app_tile_ble_get_connection_index(void)
{
    return app_tile_env.connectionIndex;
}

