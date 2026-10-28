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

#define LOG_TAG "ams_cmd"

#include <bt.h>
#include <stdlib.h>
#include <string.h>

#include "bt_utils/bt_logger.h"
#include "bt_module.h"

#include "amsc.h"

/****************************ams CLIENT**********************************/
bool amsc_cmd_connect(int argc, char** argv)
{
    bt_address_t addr;
    ble_addr_type_t type;
    if (argc < 2)
    {
        LOG_E("Invalid params");
        return false;
    }

    bt_addr_str2ba(argv[0], &addr);
    type = atoi(argv[1]);
    ams_client_connect(&addr, type);
    return true;
}

bool amsc_cmd_auto_connect(int argc, char** argv)
{
    ams_client_auto_connect();
    return true;
}

bool amsc_cmd_disconnect(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    conn_id = atoi(argv[0]);
    ams_client_disconnect(conn_id);
    return true;
}

/*input handel must as 0D ex:0x0A02 :
amsc read 0 2562*/
bool amsc_cmd_read(int argc, char** argv)
{
    uint16_t conn_id;
    uint16_t handle;
    if (argc < 2)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    handle = atoi(argv[1]);
    ams_client_read(conn_id, handle);

    return true;
}

bool amsc_cmd_discover(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    ams_client_discover(conn_id);
    return true;
}

bool amsc_cmd_enable_ntf(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    ams_client_enable_ntf(conn_id);
    return true;
}

/*cmd_id as AMSC_MEDIA_CONTROL_CMD_ID*/
bool amsc_cmd_send_rmt_cmd(int argc, char** argv)
{
    uint16_t conn_id;
    uint8_t cmd_id;

    if (argc < 2)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    cmd_id  = atoi(argv[1]);
    ams_client_send_control_cmd(conn_id, cmd_id);
    return true;
}

bool amsc_cmd_update_entity(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    ams_client_update_entity(conn_id);
    return true;
}

static bt_app_cmd_t g_client_cmds[] =
{
    {"connect", amsc_cmd_connect, "connect <addr> <addr type>"},
    {"auto_connect", amsc_cmd_auto_connect, "auto_connect"},
    {"disconnect", amsc_cmd_disconnect, "disconnect <conn id>"},
    {"discover", amsc_cmd_discover, "discover remote service <conn id>"},
    {"read", amsc_cmd_read, "read <conn id> <handle>"},
    {"send_rmt", amsc_cmd_send_rmt_cmd, "send_rmt <conn id> <value>"},
    {"enable_ntf", amsc_cmd_enable_ntf, "enable_ntf <conn id>"},
    {"update_entity", amsc_cmd_update_entity, "enable_ntf <conn id>"},
};

static bool amsc_process_cmd(int argc, char** argv)
{
    if (argc < 1)
    {
        LOG_E("Invalid Parhrpc");
        return false;
    }
    for (int i = 0; i < sizeof(g_client_cmds)/sizeof(g_client_cmds[0]); i++)
    {
        if (strlen(g_client_cmds[i].name) == strlen(argv[0]) && strncmp(g_client_cmds[i].name, argv[0], strlen(argv[0])) == 0)
        {
            if (g_client_cmds[i].cmd)
            {
                g_client_cmds[i].cmd(argc - 1, &argv[1]);
                return true;
            }
        }
    }
    return false;
}

bt_module_t amsc_module =
{
    .name = "amsc",
    .init = ams_client_init,
    .cleanup = NULL,
    .process_cmd = amsc_process_cmd,
};

