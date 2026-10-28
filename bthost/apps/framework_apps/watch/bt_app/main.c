/****************************************************************************
 *  Copyright (C) 2025  BES Corporation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 ***************************************************************************/
#define LOG_TAG "[BT_APP]"

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <bt.h>
#include <bt_adapter.h>

#include "bt_utils/bt_logger.h"
#include "bt_module.h"
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif

static bt_instance_t* g_inst;

extern bt_module_t bt_basic_func_module;

extern bt_module_t scanner_module;
extern bt_module_t amsc_module;

extern bt_module_t ble_datapath_module;

extern bt_module_t hrpc_module;
extern bt_module_t hrps_module;

extern bt_module_t battc_module;
extern bt_module_t batts_module;

extern bt_module_t diss_module;
extern bt_module_t disc_module;

extern bt_module_t ancc_module;

extern bt_module_t bt_spp_module;

static bt_module_t* g_modules[] =
{
    &bt_basic_func_module,
    &scanner_module,
#ifdef CONFIG_BT_MODULE_AMS
    &amsc_module,
#endif

#if CONFIG_BT_MODULE_DATAPATH
    &ble_datapath_module,
#endif

#ifdef CONFIG_BT_MODULE_HRP
    &hrpc_module,
    &hrps_module,
#endif

#ifdef CONFIG_BT_MODULE_BATT
    &battc_module,
    &batts_module,
#endif

#ifdef CONFIG_BT_MODULE_DIS
    &disc_module,
    &diss_module,
#endif

#ifdef CONFIG_BT_MODULE_ANCC
    &ancc_module,
#endif

#ifdef CONFIG_BT_MODULE_SPP
    &bt_spp_module,
#endif
};

void bt_app_modules_init(void);

static void on_adapter_state_changed_cb(void* cookie, bt_adapter_state_t state)
{
    LOG_D("Context:%p, Adapter state changed: %d", cookie, state);

    if(state == BT_ADAPTER_STATE_ON)
    {
        bt_app_modules_init();
    }
}

static void on_discovery_state_changed_cb(void* cookie, bt_discovery_state_t state)
{
    LOG_D("Discovery state: %s", state == BT_DISCOVERY_STATE_STARTED ? "Started" : "Stopped");
}

static void on_discovery_result_cb(void* cookie, bt_discovery_result_t* result)
{
    LOG_D("Inquiring: device " STRMAC ", name: %s, cod: %08" PRIx32 ", rssi: %d",
          MAC2STR(result->addr.addr), result->name, result->cod, result->rssi);
}

static void on_scan_mode_changed_cb(void* cookie, bt_scan_mode_t mode)
{
    LOG_D("Adapter new scan mode: %d", mode);
}

static void on_device_name_changed_cb(void* cookie, const char* device_name)
{
    LOG_D("Adapter update device name: %s", device_name);
}

static void on_pair_request_cb(void* cookie, bt_address_t* addr)
{

    bt_device_pair_request_reply(g_inst, addr, true);
    LOG_D("Incoming pair request from " STRMAC " auto accepted", MAC2STR(addr->addr));
}

static void on_pair_display_cb(void* cookie, bt_address_t* addr, bt_transport_t transport, bt_pair_type_t type, uint32_t passkey)
{
    uint8_t ret = 0;
    char addr_str[BT_ADDR_STR_LENGTH] = { 0 };

    bt_addr_ba2str(addr, addr_str);
    LOG_D("Pair Display " STRMAC, MAC2STR(addr->addr));
    switch (type) {
    case PAIR_TYPE_PASSKEY_CONFIRMATION:
        ret = bt_device_set_pairing_confirmation(g_inst, addr, transport, true);
        LOG_D("[SSP][CONFIRM] Auto confirm [%" PRIu32 "] %s", passkey, ret == BT_STATUS_SUCCESS ? "SUCCESS" : "FAILED");
        break;
    case PAIR_TYPE_PASSKEY_ENTRY:
        LOG_D("[SSP][ENTRY][%" PRIu32 "], please reply:", passkey);
        break;
    case PAIR_TYPE_CONSENT:
        LOG_D("[SSP][CONSENT]");
        break;
    case PAIR_TYPE_PASSKEY_NOTIFICATION:
        LOG_D("[SSP][NOTIFY][%" PRIu32 "]", passkey);
        break;
    case PAIR_TYPE_PIN_CODE:
        LOG_D("[PIN] please reply:");
        break;
    }
}

static void on_connect_request_cb(void* cookie, bt_address_t* addr)
{
    bt_device_connect_request_reply(g_inst, addr, true);
    LOG_D("Incoming connect request from " STRMAC ", auto accepted", MAC2STR(addr->addr));
}

static void on_connection_state_changed_cb(void* cookie, bt_address_t* addr, bt_transport_t transport, connection_state_t state)
{
    LOG_D("Device " STRMAC "transport %d connection state: %d", MAC2STR(addr->addr), transport, state);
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
    LOG_D("Generate local oob data for le secure connection pairing with " STRMAC ":", MAC2STR(addr->addr));

    LOG_D("\tConfirmation value: ");
    for (int i = 0; i < sizeof(bt_128key_t); i++) {
        LOG_D("%02x", c_val[i]);
    }
    LOG_D("\n");

    LOG_D("\tRandom value: ");
    for (int i = 0; i < sizeof(bt_128key_t); i++) {
        LOG_D("%02x", r_val[i]);
    }
    LOG_D("\n");
}

static void on_remote_name_changed_cb(void* cookie, bt_address_t* addr, const char* name)
{
    LOG_D("Device " STRMAC " name changed: %s", MAC2STR(addr->addr), name);
}

static void on_remote_alias_changed_cb(void* cookie, bt_address_t* addr, const char* alias)
{
    LOG_D("Device " STRMAC " alias changed: %s", MAC2STR(addr->addr), alias);
}

static void on_remote_cod_changed_cb(void* cookie, bt_address_t* addr, uint32_t cod)
{
    LOG_D("Device " STRMAC " class changed: 0x%08" PRIx32 "", MAC2STR(addr->addr), cod);
}

static void on_remote_uuids_changed_cb(void* cookie, bt_address_t* addr, bt_uuid_t* uuids, uint16_t size)
{
    char uuid_str[40] = { 0 };

    LOG_D("Device " STRMAC " uuids changed", MAC2STR(addr->addr));

    if (size) {
        LOG_D("UUIDs:[%d]", size);
        for (int i = 0; i < size; i++) {
            bt_uuid_to_string(uuids + i, uuid_str, 40);
            LOG_D("\tuuid[%-2d]: %s", i, uuid_str);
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


void bt_app_modules_init(void)
{
    LOG_D("bt_app_modules_init\n");

    if (g_inst == NULL)
    {
        LOG_D("create instance error\n");
        return;
    }

    bool start_up = false;
    for (int i = 0; i < sizeof(g_modules)/sizeof(g_modules[0]); i++)
    {
        if (g_modules[i]->init)
        {
            start_up = g_modules[i]->init(g_inst);
            if (start_up)
            {
                LOG_D("%s start up success!", g_modules[i]->name);
            }
            else
            {
                LOG_E("%s start up failed!", g_modules[i]->name);
            }
        }
    }
}

void bt_app_init(void)
{
    void *inst = NULL;

    inst = bluetooth_create_instance();

    if (inst == NULL)
    {
        LOG_D("create instance error\n");
        return;
    }

    g_inst = inst;

    bt_adapter_register_callback(inst, &g_adapter_cbs);

    if (bt_adapter_get_state(inst) == BT_ADAPTER_STATE_OFF)
    {
        bt_adapter_enable(inst);
    }
    else
    {
        bt_app_modules_init();
    }

}

void bt_app_deinit(void)
{
    for (int i = 0; i < sizeof(g_modules)/sizeof(g_modules[0]); i++)
    {
        if (g_modules[i]->cleanup)
        {
            g_modules[i]->cleanup();
        }
    }
}

POSSIBLY_UNUSED static void execute_command(int argc, char* argv[])
{
    bool found_module = false;
    for (int i = 0; i < sizeof(g_modules)/sizeof(g_modules[0]); i++)
    {
        if (strlen(g_modules[i]->name) == strlen(argv[0]) && strncmp(g_modules[i]->name, argv[0], strlen(argv[0])) == 0)
        {
            if (g_modules[i]->process_cmd)
            {
                if(g_modules[i]->process_cmd(argc - 1, argv + 1))
                {
                    found_module = true;
                    break;
                }
            }
        }
    }
    if (!found_module)
    {
        LOG_E("Can't find module %s", argv[0]);
    }
}

bt_instance_t* module_get_instance()
{
    return g_inst;
}


#ifdef UTILS_ESHELL_EN
static void bt_app_execute_command(int argc, char* args[])
{
    if (g_inst == NULL)
    {
        bt_app_init();
        return;
    }
    execute_command(argc - 1 , args + 1);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BTTOOL, "btapp", "", bt_app_execute_command);
#endif

