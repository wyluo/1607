/***************************************************************************
 *
 * Copyright 2020-2024 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a datahrpe or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "plat_types.h"
#define LOG_TAG "[ams][CLIENT]"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <bt_device.h>
#include <bt_gattc.h>
#include <bt_gatt_defs.h>
#include <bt_adapter.h>

#include "amsc.h"
#include "bt_utils/bt_logger.h"

typedef struct
{
    uint16_t start_hdl;
    uint16_t end_hdl;
    uint16_t rmt_cmd_char_hdl;
    uint16_t entity_up_char_hdl;
    uint16_t entity_att_char_hdl;
} amsc_rmt_service_t;

typedef struct
{
    bool                in_use;
    gattc_handle_t      handle;
    bt_address_t        remote_address;
    connection_state_t  conn_state;
    uint16_t            gatt_mtu;
    amsc_rmt_service_t  service;
} amsc_device_t;

typedef struct
{
    bt_instance_t* inst;
    amsc_device_t devices[AMS_MAX_CONNECTIONS];
} ams_client_t;

static ams_client_t g_amsc = {0};


static bool amsc_allocator(void** data, uint32_t size)
{
    *data = malloc(size);
    if (!(*data))
        return false;

    return true;
}

static amsc_device_t* get_device_by_id(uint16_t conn_id)
{
    if (conn_id > AMS_MAX_CONNECTIONS)
    {
        LOG_E("Invalid connection id %d", conn_id);
        return NULL;
    }
    return &g_amsc.devices[conn_id];
}

static amsc_device_t* get_device_by_hdl(void* handle)
{
    amsc_device_t* device = NULL;
    for (uint16_t i = 0; i < AMS_MAX_CONNECTIONS; i++)
    {
        device = &g_amsc.devices[i];
        if (device->handle == handle)
        {
            return device;
        }
    }
    return NULL;
}

static amsc_device_t* alloc_device(void)
{
    ams_client_t* amsc = &g_amsc;
    amsc_device_t* device = NULL;

    for (uint16_t i = 0; i < AMS_MAX_CONNECTIONS; i++)
    {
        device = &amsc->devices[i];
        if (!device->in_use)
        {
            return device;
        }
    }

    return NULL;
}

POSSIBLY_UNUSED static uint16_t get_char_handle_by_uuid(amsc_device_t* device, uint16_t uuid)
{
    amsc_rmt_service_t* service = &device->service;
    gatt_attr_desc_t attr;
    bt_uuid_t tmp_uuid;
    bt_status_t status;

    tmp_uuid.type = BT_UUID16_TYPE;
    tmp_uuid.val.u16 = uuid;
    status = bt_gattc_get_attribute_by_uuid(device->handle, service->start_hdl, service->end_hdl, &tmp_uuid, &attr);
    if (status != BT_STATUS_SUCCESS)
    {
        return 0;
    }
    return attr.handle;
}

static void connect_callback(void* conn_handle, bt_address_t* addr)
{
    amsc_device_t* device = get_device_by_hdl(conn_handle);
    if(!device)
    {
        LOG_E("connect_callback err handle:%p no device", conn_handle);
        return ;
    }
    memcpy(&device->remote_address, addr, sizeof(bt_address_t));
    device->conn_state = CONNECTION_STATE_CONNECTED;
    LOG_D("ams client connected, addr: " STRMAC " conn id %d", MAC2STR(addr->addr), (device - g_amsc.devices));
}

static void disconnect_callback(void* conn_handle, bt_address_t* addr)
{
    amsc_device_t* device = get_device_by_hdl(conn_handle);
    if(!device)
    {
        LOG_E("disconnect_callback err handle:%p no device", conn_handle);
        return ;
    }
    device->conn_state = CONNECTION_STATE_DISCONNECTED;
    device->in_use = false;
    LOG_D("ams client disconnected, addr: " STRMAC, MAC2STR(addr->addr));
}

static void discover_callback(void* conn_handle, gatt_status_t status, bt_uuid_t* uuid, uint16_t start_handle, uint16_t end_handle)
{
    amsc_device_t* device = get_device_by_hdl(conn_handle);
    gatt_attr_desc_t attr_desc;
    amsc_rmt_service_t* service = NULL;

    uint8_t ams_service_uuid[16] = AMS_SERVICE_UUID;
    uint8_t ams_rmt_cmd_uuid[16] = AMS_CHAR_RMT_CMD_UUID;
    uint8_t ams_entity_update[16] = AMS_CHAR_ENTITY_UPDATE_UUID;
    uint8_t ams_entity_att[16] = AMS_CHAR_ENTITY_ATT_UUID;

    if(memcmp(uuid->val.u128, ams_service_uuid, 16) != 0)
    {
        LOG_E("service uuid not match!");
        return;
    }

    if (device == NULL)
    {
        LOG_E("Invalid device!");
        return;
    }

    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_E("discover ams service error %d", status);
        return;
    }

    if (!uuid || !uuid->type)
    {
        LOG_E("discover completed");
        return;
    }
    service = &device->service;
    service->start_hdl = start_handle;
    service->end_hdl = end_handle;

    for (uint16_t attr_handle = start_handle; attr_handle <= end_handle; attr_handle++)
    {
        if (bt_gattc_get_attribute_by_handle(conn_handle, attr_handle, &attr_desc) != BT_STATUS_SUCCESS)
        {
            continue;
        }

        switch (attr_desc.type)
        {
        case GATT_PRIMARY_SERVICE:
            printf(">[0x%04x][PRI]", attr_desc.handle);
            break;
        case GATT_SECONDARY_SERVICE:
            printf(">[0x%04x][SND]", attr_desc.handle);
            break;
        case GATT_INCLUDED_SERVICE:
            printf(">  [0x%04x][INC]", attr_desc.handle);
            break;
        case GATT_CHARACTERISTIC:
            printf(">  [0x%04x][CHR]", attr_desc.handle);
            break;
        case GATT_DESCRIPTOR:
            printf(">    [0x%04x][DES]", attr_desc.handle);
            break;
        }
        printf("[PROP:0x%04" PRIx32, attr_desc.properties);
        if (attr_desc.properties)
        {
            printf(",");
            if (attr_desc.properties & GATT_PROP_READ)
            {
                printf("R");
            }
            if (attr_desc.properties & GATT_PROP_WRITE_NR)
            {
                printf("Wn");
            }
            if (attr_desc.properties & GATT_PROP_WRITE)
            {
                printf("W");
            }
            if (attr_desc.properties & GATT_PROP_NOTIFY)
            {
                printf("N");
            }
            if (attr_desc.properties & GATT_PROP_INDICATE)
            {
                printf("I");
            }
        }
        printf("]");
        if(attr_desc.uuid.type == BT_UUID128_TYPE)
        {
            char buf[37];
            bt_uuid_to_string(&attr_desc.uuid, buf, 37);
            printf("[0x%s]\r\n", buf);

            if (!memcmp(attr_desc.uuid.val.u128, ams_rmt_cmd_uuid, 16))
            {
                service->rmt_cmd_char_hdl = attr_desc.handle;
                printf("find rmt_cmd_char_hdl:0x%x \r\n", service->rmt_cmd_char_hdl);
            }
            else if (!memcmp(attr_desc.uuid.val.u128, ams_entity_update, 16))
            {
                service->entity_up_char_hdl = attr_desc.handle;
                printf("find entity_up_char_hdl:0x%x \r\n", service->entity_up_char_hdl);
            }
            else if (!memcmp(attr_desc.uuid.val.u128, ams_entity_att, 16))
            {
                service->entity_att_char_hdl = attr_desc.handle;
                printf("find entity_att_char_hdl:0x%x \r\n", service->entity_att_char_hdl);
            }
            else
            {
                printf("ams char value not match \r\n");
            }

        }else if(attr_desc.uuid.type == BT_UUID16_TYPE)
        {
            printf("[0x%04x]\r\n", attr_desc.uuid.val.u16);
        }
    }
    printf(">");
    LOG_D("discover remote service completed!");
}

static void read_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle, uint8_t* value, uint16_t length)
{
    LOG_D("gattc connection read complete, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
}

static void write_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle)
{
    if (status != GATT_STATUS_SUCCESS)
    {
        LOG_D("gattc connection write failed, handle 0x%" PRIx16 ", status:%d", attr_handle, status);
        return;
    }
}

static void subscribe_complete_callback(void* conn_handle, gatt_status_t status, uint16_t attr_handle, bool enable)
{
    LOG_D("gattc connection subscribe complete, handle 0x%" PRIx16 ", status:%d, enable:%d", attr_handle, status, enable);
}

static void notify_received_callback(void* conn_handle, uint16_t attr_handle, uint8_t* value, uint16_t length)
{
    amsc_device_t* device = get_device_by_hdl(conn_handle);
    /*must ebable char cccd frist*/
    LOG_I("gattc connection receive notify, handle 0x%" PRIx16, attr_handle);

    if(attr_handle == device->service.entity_up_char_hdl)
    {
        amsc_entity_info *entity_info = (amsc_entity_info *)value;
        uint8_t entity_id = entity_info->entityid;
        uint8_t attribute_id = entity_info->attributeid;
        uint8_t entityupdateflags = entity_info->entityupdateflags;
        POSSIBLY_UNUSED uint8_t music_play_status;
        switch (entity_id)
        {
            case EntityIDPlayer:
            {
                if(attribute_id == PlayerAttributeIDName)
                {
                    /**/
                }
                else if(attribute_id == PlayerAttributeIDPlaybackInfo)
                {
                    uint8_t Info[60]={0};
                    memcpy(Info, entity_info->value, length - 3);
                    Info[length - 3] = '\0';
                    LOG_I("music Info %s ", Info);
                    if(strncmp((char *)Info, "0", 1) == 0){
                        music_play_status = 2;
                    }
                    else
                    {
                        music_play_status = 1;
                    }
                    /*may send music status cmd*/
                }
                else if(attribute_id == PlayerAttributeIDVolume)
                {
                    uint8_t Volume[60]={0};
                    uint32_t MusicVolume;
                    memcpy(Volume, entity_info->value, length);
                    Volume[length - 3] = '\0';
                    LOG_I("music Volume %s ", Volume);
                    if(strncmp((char *)Volume, "1", 1) == 0){
                        MusicVolume = 100;
                    }
                    else
                    {
                        char dest[3] = "00";
                        memcpy((uint8_t *)dest, Volume+2, 2);
                        MusicVolume = atoi(dest);
                    }
                    LOG_I("MusicVolume %d ",MusicVolume);
                    /*may send music volume cmd*/
                }
                else
                {
                    LOG_E("error attribute_id");
                }
                break;
            }
            case EntityIDQueue:
            {
                if(attribute_id == QueueAttributeIDIndex)
                {

                }
                else if(attribute_id == QueueAttributeIDCount)
                {
                }
                else if(attribute_id == QueueAttributeIDShuffleMode)
                {

                }
                else if(attribute_id == QueueAttributeIDRepeatMode)
                {
                }
                else
                {
                    LOG_E("error attribute_id");
                }
                break;
            }
            case EntityIDTrack:
            {
                if(attribute_id == TrackAttributeIDArtist)
                {
                    if(length - 3 > 119)
                    {
                        return;
                    }
                    uint8_t Artist[120]={0};
                    memcpy(Artist, entity_info->value, length - 3);
                    Artist[length - 3] = '\0';
                    LOG_I("music Artist %s ", Artist);
                    /*may do music queue push or pop Artist*/
                }
                else if(attribute_id == TrackAttributeIDAlbum)
                {
                    if(length - 3 > 119)
                    {
                        return;
                    }
                    uint8_t music_name[120]={0};
                    memcpy(music_name, entity_info->value, length - 3);
                    music_name[length - 3] = '\0';
                    LOG_I("music name %s ", music_name);
                    /*may do music queue push or pop music_name*/
                }
                else if(attribute_id == TrackAttributeIDTitle)
                {
                    // LOG_I("music Title %s ", entity_info->value);
                }
                else if(attribute_id == TrackAttributeIDDuration)
                {
                }
                else
                {
                    LOG_E("error attribute_id");
                }
                break;
            }
        }
            if (entityupdateflags)
            {
                amsc_entity_attribute entity_att_info = {0};
                entity_att_info.entityid = entity_id;
                entity_att_info.attributeid = attribute_id;
                bt_gattc_write(device->handle, device->service.entity_up_char_hdl, (uint8_t *)&entity_att_info, sizeof(amsc_entity_attribute));
            }
    }
    else if (attr_handle == device->service.rmt_cmd_char_hdl)
    {
        LOG_D("recieve rmt_cmd_char_hdl:0x%x",attr_handle);
    }
    else
    {
        LOG_E("Received AMS notification error handle:0x%x!",attr_handle);
    }
}

static void mtu_updated_callback(void* conn_handle, gatt_status_t status, uint32_t mtu)
{
    amsc_device_t* device = get_device_by_hdl(conn_handle);
    if(!device)
    {
        LOG_E("mtu_updated_callback err handle:%p no device", conn_handle);
        return ;
    }
    if (status == GATT_STATUS_SUCCESS)
    {
        device->gatt_mtu = mtu;
    }
    LOG_D("gattc_mtu_updated_callback, status:%d, mtu:%" PRIu32, status, mtu);
}

static void phy_read_callback(void* conn_handle, ble_phy_type_t tx_phy, ble_phy_type_t rx_phy)
{
    LOG_D("gattc read phy complete, tx:%d, rx:%d", tx_phy, rx_phy);
}

static void phy_updated_callback(void* conn_handle, gatt_status_t status, ble_phy_type_t tx_phy, ble_phy_type_t rx_phy)
{
    LOG_D("gattc_phy_updated_callback, status:%d, tx:%d, rx:%d", status, tx_phy, rx_phy);
}

static void rssi_read_callback(void* conn_handle, gatt_status_t status, int32_t rssi)
{
    LOG_D("gattc read rssi complete, status:%d, rssi:%" PRIi32, status, rssi);
}

static void conn_param_updated_callback(void* conn_handle, bt_status_t status, uint16_t connection_interval,
    uint16_t peripheral_latency, uint16_t supervision_timeout)
{
    LOG_D("gattc connection paramter updated, status:%d, interval:%" PRIu16 ", latency:%" PRIu16 ", timeout:%" PRIu16,
        status, connection_interval, peripheral_latency, supervision_timeout);
}

static gattc_callbacks_t g_amsc_cbs =
{
    sizeof(g_amsc_cbs),
    connect_callback,
    disconnect_callback,
    discover_callback,
    read_complete_callback,
    write_complete_callback,
    subscribe_complete_callback,
    notify_received_callback,
    mtu_updated_callback,
    phy_read_callback,
    phy_updated_callback,
    rssi_read_callback,
    conn_param_updated_callback,
};

/*
 * FUNCTION DEFINITIONS
 ****************************************************************************************
*/

void ams_client_read(uint16_t conn_id, uint16_t hdl)
{
    amsc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    if (hdl < device->service.start_hdl || hdl > device->service.end_hdl)
    {
        LOG_E("Invalid handle %d", hdl);
        return;
    }

    bt_gattc_read(device->handle, hdl);
}

static uint16_t ams_get_char_handle_by_uuid_id(amsc_device_t* device, uint8_t uuid_id)
{
    amsc_rmt_service_t* service = &device->service;
    gatt_attr_desc_t attr;
    bt_status_t status;

    bt_uuid_t tmp_uuid;
    uint8_t ams_char_uuid[16] ={0,};

    if(uuid_id == AMS_CHAR_REMOTE_CMD_ID)
    {
        uint8_t temp_uuid[] = AMS_CHAR_RMT_CMD_UUID;
        LOG_D("get_char_handle_by AMS_CHAR_REMOTE_CMD_ID");
        memcpy(ams_char_uuid, temp_uuid, sizeof(temp_uuid));
    }
    else if(uuid_id == AMS_CHAR_ENTITY_UPDATE_ID)
    {
        uint8_t temp_uuid[] = AMS_CHAR_ENTITY_UPDATE_UUID;
        LOG_D("get_char_handle_by AMS_CHAR_ENTITY_UPDATE_ID");
        memcpy(ams_char_uuid, temp_uuid, sizeof(temp_uuid));
    }
    else
    {
        LOG_E("ams_get_char_handle_by_uuid_id err %d",uuid_id);
        return 0;
    }

    tmp_uuid.type = BT_UUID128_TYPE;
    memcpy(tmp_uuid.val.u128, ams_char_uuid, sizeof(ams_char_uuid));

    status = bt_gattc_get_attribute_by_uuid(device->handle, service->start_hdl, service->end_hdl, &tmp_uuid, &attr);
    if (status != BT_STATUS_SUCCESS)
    {
        LOG_E("ams_get_char_handle_by_uuid_id err status %d",status);
        return 0;
    }
    return attr.handle;
}

void ams_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len)
{
    amsc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    if (hdl < device->service.start_hdl || hdl > device->service.end_hdl)
    {
        LOG_E("Invalid handle %d", hdl);
        return;
    }
    if (data == NULL || len == 0)
    {
        LOG_E("Invalid data");
        return;
    }

    bt_gattc_write(device->handle, hdl, data, len);
}

void ams_client_enable_ntf(uint16_t conn_id)
{
    amsc_device_t* device = get_device_by_id(conn_id);
    uint16_t cccd = AMS_NTF_EN;
    uint16_t handle = 0;

    if (device == NULL)
    {
        return;
    }

    handle = ams_get_char_handle_by_uuid_id(device, AMS_CHAR_ENTITY_UPDATE_ID);

    if (handle == 0)
    {
        LOG_E("Can't find cccd handle!");
        return;
    }

    LOG_D("Subscribe notification for handle %02X", handle);

    bt_gattc_subscribe(device->handle, handle, cccd);
}

void ams_client_send_control_cmd(uint16_t conn_id, uint8_t cmd_id)
{
    LOG_I("ams_client_send_control_cmd conn_id  %d cmd_id %d", conn_id, cmd_id);

    amsc_device_t* device = get_device_by_id(conn_id);
    uint16_t handle = 0;

    uint8_t value = cmd_id;

    if (device == NULL)
    {
        return;
    }

    handle = ams_get_char_handle_by_uuid_id(device, AMS_CHAR_REMOTE_CMD_ID);

    if (handle == 0)
    {
        LOG_E("Can't find cccd handle!");
        return;
    }

    ams_client_write(conn_id, handle , &value, 1);
}

void ams_client_update_entity(uint8_t conn_id)
{
    amsc_entity_player_cmd player_cmd;
    amsc_entity_track_cmd track_cmd;

    amsc_device_t* device = get_device_by_id(conn_id);

    LOG_I("%s", __func__);

    uint16_t entity_hdl = ams_get_char_handle_by_uuid_id(device, AMS_CHAR_ENTITY_UPDATE_ID);

    player_cmd.entityid = EntityIDPlayer;
    player_cmd.attributeid[0] = PlayerAttributeIDName;
    player_cmd.attributeid[1] = PlayerAttributeIDPlaybackInfo;
    player_cmd.attributeid[2] = PlayerAttributeIDVolume;

    ams_client_write(conn_id, entity_hdl, (uint8_t *)&player_cmd, sizeof(amsc_entity_player_cmd));

    track_cmd.entityid = EntityIDTrack;
    track_cmd.attributeid[0] = TrackAttributeIDArtist;
    track_cmd.attributeid[1] = TrackAttributeIDAlbum;
    track_cmd.attributeid[2] = TrackAttributeIDTitle;
    track_cmd.attributeid[3] = TrackAttributeIDDuration;

    ams_client_write(conn_id, entity_hdl, (uint8_t *)&track_cmd, sizeof(amsc_entity_track_cmd));

}

void ams_client_discover(uint16_t conn_id)
{
    amsc_device_t* device = get_device_by_id(conn_id);

    bt_uuid_t uuid;
    uint8_t temp_uuid[] = AMS_SERVICE_UUID;
    uuid.type = BT_UUID128_TYPE;
    memcpy(uuid.val.u128, temp_uuid, sizeof(temp_uuid));

    bt_gattc_discover_service(device->handle, &uuid);
}

void ams_client_connect(bt_address_t* bd_addr, ble_addr_type_t type)
{
    ams_client_t* amsc = &g_amsc;
    amsc_device_t* device = NULL;
    bt_status_t status;

    device = alloc_device();
    if (device == NULL)
    {
        LOG_E("No avaliable device!");
        return;
    }
    status = bt_gattc_create_connect(amsc->inst, &device->handle, &g_amsc_cbs);
    if (status != BT_STATUS_SUCCESS)
    {
        LOG_E("Create gatt client failed for " STRMAC, MAC2STR(bd_addr->addr));
        return;
    }
    status = bt_gattc_connect(device->handle, bd_addr, type);
    if (status != BT_STATUS_SUCCESS)
    {
        LOG_E("Connect failed for " STRMAC, MAC2STR(bd_addr->addr));
        return;
    }
    memcpy(&device->remote_address, bd_addr, sizeof(bt_address_t));
}

void ams_client_auto_connect(void)
{
    ams_client_t* amsc = &g_amsc;

    bt_address_t* addrs = NULL;
    int num = 0;
    int transport = BT_TRANSPORT_BLE;

    bt_adapter_get_connected_devices(amsc->inst, transport, &addrs, &num, amsc_allocator);
    for (int i = 0; i < num; i++)
    {
        ams_client_connect(addrs + i, 1);
    }
    free(addrs);
    LOG_I("connected device cnt:%d", num);
}

void ams_client_disconnect(uint16_t conn_id)
{
    ams_client_t* amsc = &g_amsc;
    amsc_device_t* device = get_device_by_id(conn_id);
    if (device == NULL)
    {
        return;
    }
    bt_device_disconnect_le(amsc->inst, &device->remote_address);
}

/**
 ****************************************************************************************
 * @brief Initialize application
 *
 ****************************************************************************************
 */

bool ams_client_init(bt_instance_t* inst)
{
    ams_client_t* amsc = &g_amsc;
    if (amsc->inst != NULL)
    {
        LOG_W("Already init!");
        return true;
    }
    if (inst == NULL)
    {
        LOG_E("Invalid pararms!");
        return false;
    }
    amsc->inst = inst;
    memset(amsc->devices, 0, sizeof(amsc->devices));
    LOG_D("success!");
    return true;
}

void ams_client_deinit(void)
{
    LOG_D("done!");
}

