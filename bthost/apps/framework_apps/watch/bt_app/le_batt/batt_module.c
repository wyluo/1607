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

#define LOG_TAG "batt_cmd"

#include <bt.h>
#include <stdlib.h>
#include <string.h>
#include "bt_utils/bt_logger.h"
#include "bt_module.h"
#include "battc.h"
#include "batts.h"

bool battc_cmd_connect(int argc, char** argv)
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
    batt_client_connect(&addr, type);
    return true;
}

bool battc_cmd_disconnect(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    conn_id = atoi(argv[0]);
    batt_client_disconnect(conn_id);
    return true;
}

bool battc_cmd_read(int argc, char** argv)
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
    batt_client_read(conn_id, handle);

    return true;
}

bool battc_cmd_write(int argc, char** argv)
{
    uint16_t conn_id;
    uint16_t handle;
    if (argc < 3)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    handle = atoi(argv[1]);

    batt_client_write(conn_id, handle, (uint8_t*)argv[2], strlen(argv[2]));
    return true;
}


bool battc_cmd_discover(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    batt_client_discover(conn_id);
    return true;
}

bool battc_cmd_enable_ntf(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    batt_client_enable_ntf(conn_id);
    return true;
}

static bt_app_cmd_t g_client_cmds[] =
{
    {"connect", battc_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", battc_cmd_disconnect, "disconnect <conn id>"},
    {"discover", battc_cmd_discover, "discover remote heart rate service"},
    {"write", battc_cmd_write, "write <conn id> <handle> <value>"},
    {"read", battc_cmd_read, "read <conn id> <handle>"},
    {"enable_ntf", battc_cmd_enable_ntf, "enable_ntf <conn id>"},
};

static bool battc_process_cmd(int argc, char** argv)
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

bt_module_t battc_module =
{
    .name = "battc",
    .init = batt_client_init,
    .cleanup = NULL,
    .process_cmd = battc_process_cmd,
};

/****************************HRP SERVER**********************************/

bool batts_cmd_connect(int argc, char** argv)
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
    batt_server_connect(&addr, type);
    return true;
}

bool batts_cmd_disconnect(int argc, char** argv)
{
    bt_address_t addr;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    bt_addr_str2ba(argv[0], &addr);
    batt_server_disconnect(&addr);
    return true;
}

bool batts_cmd_send_ntf(int argc, char** argv)
{
    bt_address_t addr;
    uint8_t level = 0;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    bt_addr_str2ba(argv[0], &addr);
    level = atoi(argv[1]);
    batt_server_send_batt_level(&addr, level);
    return true;
}

static bt_app_cmd_t g_server_cmds[] =
{
    {"connect", batts_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", battc_cmd_disconnect, "disconnect <addr>"},
    {"send_level", batts_cmd_send_ntf, "send_level <addr> <level>"},
};

static bool batts_process_cmd(int argc, char** argv)
{
    if (argc < 1)
    {
        LOG_E("Invalid Parhrpc");
        return false;
    }
    for (int i = 0; i < sizeof(g_server_cmds)/sizeof(g_server_cmds[0]); i++)
    {
        if (strlen(g_server_cmds[i].name) == strlen(argv[0]) && strncmp(g_server_cmds[i].name, argv[0], strlen(argv[0])) == 0)
        {
            if (g_server_cmds[i].cmd)
            {
                g_server_cmds[i].cmd(argc - 1, &argv[1]);
                return true;
            }
        }
    }
    return false;
}


bt_module_t batts_module =
{
    .name = "batts",
    .init = batt_server_init,
    .cleanup = NULL,
    .process_cmd = batts_process_cmd,
};