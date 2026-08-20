
// #include <stdio.h>
// #include <stdlib.h>
#include <string.h>
#include <hal_trace.h>
#include "bt.h"
#include "bt_adapter.h"
#include "bt_spp.h"
#include "bt_status.h"
#include "bt_uuid.h"
#include "plat_types.h"
#include "bt_app_spp.h"

#define STRMAC "%2X:XX:XX:XX:%2X:%2X"
#define MAC2STR(d) (d)[0], (d)[4], (d)[5]

typedef struct
{
    bt_instance_t* ins;
    void* handle;
} bt_app_spp_t;

static bt_app_spp_t g_spp;


static void bt_app_spp_connection_state_callback(void* handle, bt_address_t* addr, uint16_t scn,
    uint16_t port, profile_connection_state_t state)
{
    TRACE(0, "%s: port %d scn %d state %d", __func__, port, scn, state);
}

void bt_app_spp_on_data_received_callback(void* handle, uint16_t port, uint8_t* data, uint16_t len)
{
    bt_app_spp_t* spp = &g_spp;
    TRACE(0, "%s: port %d recv data: ", __func__, port);
    DUMP8("%02X ", data, len);
    //echo
    bt_spp_write(spp->ins, spp->handle, port, data, len);
}

void bt_app_spp_on_update_mfs_callback(void* handle, uint16_t port, uint16_t mfs)
{
    TRACE(0, "%s: port %d mfs %d", __func__, port, mfs);
}

static spp_callbacks_t g_spp_cbs =
{
    .connection_state_cb = bt_app_spp_connection_state_callback,
    .data_recv_data_cb = bt_app_spp_on_data_received_callback,
    .update_mfs_cb = bt_app_spp_on_update_mfs_callback,
};


static void on_adapter_state_changed_cb(void* cookie, bt_adapter_state_t state)
{
    bt_app_spp_t* spp = &g_spp;
    bt_uuid_t uuid;
    bt_status_t ret;
    TRACE(0, "Context:%p, Adapter state changed: %d", cookie, state);
    bt_uuid16_create(&uuid, BT_UUID_SERVCLASS_SERIAL_PORT);
    if(state == BT_ADAPTER_STATE_ON)
    {
        spp->handle = bt_spp_register_app(spp->ins, &g_spp_cbs);
        bt_adapter_set_scan_mode(spp->ins, BT_SCAN_MODE_CONNECTABLE_DISCOVERABLE, true);
        // ret = bt_spp_server_start(spp->ins, spp->handle, 26, &uuid, 1);
       uint8_t testname[] = {
        'R', 'F', 'C', 'O', 'M', 'M', ' ', 'C', 'O', 'M', '\0'};
        ret = bt_spp_server_start_with_name(spp->ins, spp->handle, 26, &uuid, 1, testname, 11);
        TRACE(0, "spp server start %s", ret == BT_STATUS_SUCCESS ? "success" : "failed");
    }
}

static void on_discovery_state_changed_cb(void* cookie, bt_discovery_state_t state)
{
    TRACE(0, "Discovery state: %s", state == BT_DISCOVERY_STATE_STARTED ? "Started" : "Stopped");
}

static void on_discovery_result_cb(void* cookie, bt_discovery_result_t* result)
{
    TRACE(0, "Inquiring: device " STRMAC ", name: %s, cod: %02X, rssi: %d",
          MAC2STR(result->addr.addr), result->name, result->cod, result->rssi);
}

static void on_scan_mode_changed_cb(void* cookie, bt_scan_mode_t mode)
{
    TRACE(0, "Adapter new scan mode: %d", mode);
}

static void on_device_name_changed_cb(void* cookie, const char* device_name)
{
    TRACE(0, "Adapter update device name: %s", device_name);
}

static void on_pair_request_cb(void* cookie, bt_address_t* addr)
{

    bt_device_pair_request_reply(g_spp.ins, addr, true);
    TRACE(0, "Incoming pair request from " STRMAC " auto accepted", MAC2STR(addr->addr));
}

static void on_pair_display_cb(void* cookie, bt_address_t* addr, bt_transport_t transport, bt_pair_type_t type, uint32_t passkey)
{
    uint8_t ret = 0;
    POSSIBLY_UNUSED char buff[128] = { 0 };
    POSSIBLY_UNUSED char buff1[64] = { 0 };
    char addr_str[BT_ADDR_STR_LENGTH] = { 0 };

    bt_addr_ba2str(addr, addr_str);
    TRACE(0, "Pair Display " STRMAC, MAC2STR(addr->addr));
    switch (type) {
    case PAIR_TYPE_PASSKEY_CONFIRMATION:
        ret = bt_device_set_pairing_confirmation(g_spp.ins, addr, transport, true);
        TRACE(0, "[SSP][CONFIRM] Auto confirm [%d ] %s", passkey, ret == BT_STATUS_SUCCESS ? "SUCCESS" : "FAILED");
        break;
    case PAIR_TYPE_PASSKEY_ENTRY:
        TRACE(0, "[SSP][ENTRY][%d], please reply:", passkey);
        break;
    case PAIR_TYPE_CONSENT:
        TRACE(0, "[SSP][CONSENT]");
        break;
    case PAIR_TYPE_PASSKEY_NOTIFICATION:
        TRACE(0, "[SSP][NOTIFY][%d]", passkey);
        break;
    case PAIR_TYPE_PIN_CODE:
        TRACE(0, "[PIN] please reply:");
        break;
    }
}

static void on_connect_request_cb(void* cookie, bt_address_t* addr)
{
    bt_device_connect_request_reply(g_spp.ins, addr, true);
    TRACE(0, "Incoming connect request from " STRMAC ", auto accepted", MAC2STR(addr->addr));
}

static void on_connection_state_changed_cb(void* cookie, bt_address_t* addr, bt_transport_t transport, connection_state_t state)
{
    TRACE(0, "Device " STRMAC "transport %d connection state: %d", MAC2STR(addr->addr), transport, state);
    if (transport == BT_TRANSPORT_BLE)
    {
        //auto create bond
        //bt_device_create_bond(g_inst, addr, transport);
    }
}

static void on_bond_state_changed_cb(void* cookie, bt_address_t* addr, bt_transport_t transport,
    bond_state_t previous_state, bond_state_t current_state, bool is_ctkd)
{

}

static void on_le_sc_local_oob_data_got_cb(void* cookie, bt_address_t* addr, bt_128key_t c_val, bt_128key_t r_val)
{
    TRACE(0, "Generate local oob data for le secure connection pairing with " STRMAC ":", MAC2STR(addr->addr));

    TRACE(0, "\tConfirmation value: ");
    for (unsigned int i = 0; i < sizeof(bt_128key_t); i++) {
        TRACE(0, "%02x", c_val[i]);
    }
    TRACE(0, "\n");

    TRACE(0, "\tRandom value: ");
    for (unsigned int i = 0; i < sizeof(bt_128key_t); i++) {
        TRACE(0, "%02x", r_val[i]);
    }
    TRACE(0, "\n");
}

static void on_remote_name_changed_cb(void* cookie, bt_address_t* addr, const char* name)
{
    TRACE(0, "Device " STRMAC " name changed: %s", MAC2STR(addr->addr), name);
}

static void on_remote_alias_changed_cb(void* cookie, bt_address_t* addr, const char* alias)
{
    TRACE(0, "Device " STRMAC " alias changed: %s", MAC2STR(addr->addr), alias);
}

static void on_remote_cod_changed_cb(void* cookie, bt_address_t* addr, uint32_t cod)
{
    TRACE(0, "Device " STRMAC " class changed: 0x%08X" "", MAC2STR(addr->addr), cod);
}

static void on_remote_uuids_changed_cb(void* cookie, bt_address_t* addr, bt_uuid_t* uuids, uint16_t size)
{
    char uuid_str[40] = { 0 };

    TRACE(0, "Device " STRMAC " uuids changed", MAC2STR(addr->addr));

    if (size) {
        TRACE(0, "UUIDs:[%d]", size);
        for (int i = 0; i < size; i++) {
            bt_uuid_to_string(uuids + i, uuid_str, 40);
            TRACE(0, "\tuuid[%-2d]: %s", i, uuid_str);
        }
    }
}

const static adapter_callbacks_t g_adapter_cbs =
{
    .on_adapter_state_changed = on_adapter_state_changed_cb,
    .on_discovery_state_changed = on_discovery_state_changed_cb,
    .on_discovery_result = on_discovery_result_cb,
    .on_scan_mode_changed = on_scan_mode_changed_cb,
    .on_device_name_changed = on_device_name_changed_cb,
    .on_pair_request = on_pair_request_cb,
    .on_pair_display = on_pair_display_cb,
    .on_connect_request = on_connect_request_cb,
    .on_connection_state_changed = on_connection_state_changed_cb,
    .on_bond_state_changed_extra = on_bond_state_changed_cb,
    .on_le_sc_local_oob_data_got = on_le_sc_local_oob_data_got_cb,
    .on_remote_name_changed = on_remote_name_changed_cb,
    .on_remote_alias_changed = on_remote_alias_changed_cb,
    .on_remote_cod_changed = on_remote_cod_changed_cb,
    .on_remote_uuids_changed = on_remote_uuids_changed_cb,
};

void bt_app_spp_init(void)
{
    bt_app_spp_t* spp = &g_spp;
    memset(spp, 0 , sizeof(bt_app_spp_t));

    spp->ins = bluetooth_create_instance();
    if (spp->ins == NULL)
    {
        TRACE(0, "Create bluetooth instance failed!");
        return;
    }
    TRACE(0, "create instance done!");
    bt_adapter_register_callback(spp->ins, &g_adapter_cbs);
    bt_adapter_enable(spp->ins);
    TRACE(0, "init done!");
}