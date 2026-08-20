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

#define LOG_TAG "cpp_cmd"

#include <bt.h>
#include <string.h>
#include <stdlib.h>
#include "bt_utils/bt_logger.h"
#include "bt_module.h"
#include "cppc.h"

typedef enum {
    CPP_ENABLE_MEAS_ID = 0,
    CPP_ENABLE_CP_ID = 1,
    CPP_ENABLE_VCT_ID = 2
} CPP_NTF_IND_ENABLE_CASE_ID;

bool cppc_cmd_connect(int argc, char** argv)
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
    cpp_client_connect(&addr, type);
    return true;
}

bool cppc_cmd_disconnect(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    conn_id = atoi(argv[0]);
    cpp_client_disconnect(conn_id);
    return true;
}

bool cppc_cmd_read(int argc, char** argv)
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
    cpp_client_read(conn_id, handle);

    return true;
}

bool cppc_cmd_write(int argc, char** argv)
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

    cpp_client_write(conn_id, handle, (uint8_t*)argv[2], strlen(argv[2]));
    return true;
}


bool cppc_cmd_discover(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    cpp_client_discover(conn_id);
    return true;
}

bool cppc_cmd_enable_ntf(int argc, char** argv)
{
    uint16_t conn_id;
    uint16_t case_id;
    if (argc < 2)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    case_id = atoi(argv[1]);

    if(case_id == CPP_ENABLE_MEAS_ID)
    {
        cpp_client_enable_meas_ntf(conn_id);
    }
    else if(case_id == CPP_ENABLE_CP_ID)
    {
        cpp_client_enable_cp_ind(conn_id);
    }
    else if(case_id == CPP_ENABLE_VCT_ID)
    {
        cpp_client_enable_vct_ntf(conn_id);
    }
    else
    {
        LOG_E("Invalid params case id");
    }

    return true;
}

static bt_app_cmd_t g_client_cmds[] =
{
    {"connect", cppc_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", cppc_cmd_disconnect, "disconnect <conn id>"},
    {"discover", cppc_cmd_discover, "discover remote heart rate service"},
    {"write", cppc_cmd_write, "write <conn id> <handle> <value>"},
    {"read", cppc_cmd_read, "read <conn id> <handle>"},
    {"enable_ntf", cppc_cmd_enable_ntf, "enable_ntf <conn id> <case id>"},
};

static bool cppc_process_cmd(int argc, char** argv)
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

bt_module_t cppc_module =
{
    .name = "cppc",
    .init = cpp_client_init,
    .cleanup = NULL,
    .process_cmd = cppc_process_cmd,
};
