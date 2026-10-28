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

#define LOG_TAG "dis_cmd"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <bt.h>
#include "bt_utils/bt_logger.h"
#include "bt_module.h"

#include "diss.h"
#include "disc.h"

/****************************DIS CLIENT**********************************/
bool disc_cmd_connect(int argc, char** argv)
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
    dis_client_connect(&addr, type);
    return true;
}

bool disc_cmd_disconnect(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    conn_id = atoi(argv[0]);
    dis_client_disconnect(conn_id);
    return true;
}

/*input handel must as 0D ex:0x0A02 :
disc read 0 2562*/
bool disc_cmd_read(int argc, char** argv)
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
    dis_client_read(conn_id, handle);

    return true;
}

bool disc_cmd_discover(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    dis_client_discover(conn_id);
    return true;
}

static bt_app_cmd_t g_client_cmds[] =
{
    {"connect", disc_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", disc_cmd_disconnect, "disconnect <conn id>"},
    {"discover", disc_cmd_discover, "discover remote heart rate service"},
    {"read", disc_cmd_read, "read <conn id> <handle>"},
};

static bool disc_process_cmd(int argc, char** argv)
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

bt_module_t disc_module =
{
    .name = "disc",
    .init = dis_client_init,
    .cleanup = NULL,
    .process_cmd = disc_process_cmd,
};

/****************************DIS SERVER**********************************/

bool diss_cmd_connect(int argc, char** argv)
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
    dis_server_connect(&addr, type);
    return true;
}

bool diss_cmd_disconnect(int argc, char** argv)
{
    bt_address_t addr;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    bt_addr_str2ba(argv[0], &addr);
    dis_server_disconnect(&addr);
    return true;
}

static bt_app_cmd_t g_server_cmds[] =
{
    {"connect", diss_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", diss_cmd_disconnect, "disconnect <addr>"},
};

static bool diss_process_cmd(int argc, char** argv)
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


bt_module_t diss_module =
{
    .name = "diss",
    .init = dis_server_init,
    .cleanup = NULL,
    .process_cmd = diss_process_cmd,
};
