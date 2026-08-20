#include <string.h>
#include <stdio.h>

#include "iap2_ota.h"
#include "bta_iap2_api.h"
#include "ota_control.h"
#include "ota_basic.h"
#include "hal_trace.h"
#include "ota_spp.h"
#include "ota_bes.h"
#include "spp_api.h"

static bt_iap2_link_info_t iap2_ota_info;
static uint8_t iap2_ota_protocol_id;

static void iap2_ota_send(uint8_t *data, uint32_t len);

void iap2_ota_set_ea_session_protocol_id(uint8_t protocol_id)
{
    iap2_ota_protocol_id = protocol_id;
}

void iap2_ota_connect_handle(uint8_t *addr)
{
    TRACE(0, "[IAP2]%s", __func__);
    ota_basic_enable_datapath_status(OTA_BASIC_SPP_DATAPATH_ENABLED, addr);
    memcpy(&(iap2_ota_info.addr.addr), addr, sizeof(bt_bdaddr_t));
    iap2_ota_info.type = BT_IAP2_LINK_TYPE_BT;

    ota_control_register_transmitter(iap2_ota_send);
    app_ota_connected(APP_OTA_CONNECTED);
    ota_control_set_datapath_type(DATA_PATH_SPP);

}

void iap2_ota_disconnect_handle(void)
{
    TRACE(0, "[IAP2]%s", __func__);

    memset(&(iap2_ota_info.addr.addr), 0, sizeof(bt_bdaddr_t));
    iap2_ota_info.type = BT_IAP2_LINK_TYPE_NONE;

    ota_basic_disable_datapath_status(OTA_BASIC_SPP_DATAPATH_ENABLED, iap2_ota_info.addr.addr.address);
    app_ota_disconnected(APP_OTA_DISCONNECTED, APP_OTA_LINK_TYPE_SPP);
    ota_control_set_datapath_type(DATA_PATH_SPP);
    osDelay(100);
}

static void on_packet_received(uint8_t *data, uint16_t len)
{
    bt_spp_callback_param_t cb_param;
    cb_param.rx_data_ptr = data;
    cb_param.rx_data_len = len;
    ota_spp_get_bes_handle_data_event_func(&(iap2_ota_info.addr.addr), BT_SPP_EVENT_RX_DATA, &cb_param);
}

void iap2_ota_recv_data_handle(uint8_t *data, uint16_t len)
{
    if (!data || len < 4) {
        return;
    }
    on_packet_received(&data[0], len);
}

void iap2_ota_send(uint8_t *data, uint32_t len)
{
    if (len == 0 || data == NULL)
    {
        return;
    }
    bta_iap2_service_send_ea_data(&(iap2_ota_info.addr.addr), iap2_ota_protocol_id, 0, len, data);
}