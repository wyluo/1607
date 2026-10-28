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

#include "hal_timer.h"
#define LOG_TAG "hrp_cmd"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <bt.h>
#include "bt_utils/bt_logger.h"
#include "bt_module.h"
#include "hrpc.h"
#include "hrps.h"

bool hrpc_cmd_connect(int argc, char** argv)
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
    hrp_client_connect(&addr, type);
    return true;
}

bool hrpc_cmd_disconnect(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    conn_id = atoi(argv[0]);
    hrp_client_disconnect(conn_id);
    return true;
}

bool hrpc_cmd_read(int argc, char** argv)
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
    hrp_client_read(conn_id, handle);

    return true;
}

bool hrpc_cmd_write(int argc, char** argv)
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

    hrp_client_write(conn_id, handle, (uint8_t*)argv[2], strlen(argv[2]));
    return true;
}

bool hrpc_cmd_read_sensor_loc(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    hrp_client_read_sensor_location(conn_id);
    return true;
}

bool hrpc_cmd_write_ctrl_point(int argc, char** argv)
{
    uint16_t conn_id;
    uint8_t value;
    if (argc < 2)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    value = atoi(argv[1]);
    hrp_client_write_ctrl_point(conn_id, value);
    return true;
}

bool hrpc_cmd_enable(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    hrp_client_enable(conn_id);
    return true;
}

bool hrpc_cmd_enable_ntf(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    hrp_client_enable_ntf(conn_id);
    return true;
}

static bt_app_cmd_t g_client_cmds[] =
{
    {"connect", hrpc_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", hrpc_cmd_disconnect, "disconnect <conn id>"},
    {"discover", hrpc_cmd_enable, "discover remote heart rate service"},
    {"write", hrpc_cmd_write, "write <conn id> <handle> <value>"},
    {"read", hrpc_cmd_read, "read <conn id> <handle>"},
    {"read_body_location", hrpc_cmd_read_sensor_loc, "read_body_location <conn id>"},
    {"write_ctrl_point", hrpc_cmd_write_ctrl_point, "write_ctrl_point <conn id> <value>"},
    {"enable_ntf", hrpc_cmd_enable_ntf, "enable_ntf <conn id>"},
};

static bool hrpc_process_cmd(int argc, char** argv)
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

bt_module_t hrpc_module =
{
    .name = "hrpc",
    .init = hrp_client_init,
    .cleanup = NULL,
    .process_cmd = hrpc_process_cmd,
};

/****************************HRP SERVER**********************************/

bool hrps_cmd_connect(int argc, char** argv)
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
    hrp_server_connect(&addr, type);
    return true;
}

bool hrps_cmd_disconnect(int argc, char** argv)
{
    bt_address_t addr;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    bt_addr_str2ba(argv[0], &addr);
    hrp_server_disconnect(&addr);
    return true;
}

bool hrps_cmd_send_ntf(int argc, char** argv)
{
    bt_address_t addr;
    srand(hal_sys_timer_get());
    hrp_meas_t m = {0};
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    
    bt_addr_str2ba(argv[0], &addr);

    m.flags |= HRP_FLAG_CONTACT_SUPPORT;
    m.flags |= HRP_FLAG_NRG_EXP_PRSNT;
    if (rand() % 10 > 5)
    {
        m.flags |= HRP_FLAG_CONTACT_DETECTED;
    }

    m.heart_rate = (int)(rand() % 255);
    m.energy_expended = 1000;
    hrp_server_meas_send(&addr, &m);
    return true;
}


static bt_app_cmd_t g_server_cmds[] =
{
    {"connect", hrps_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", hrps_cmd_disconnect, "disconnect <addr>"},
    {"send_ntf", hrps_cmd_send_ntf, "send_ntf <addr>"},
};

static bool hrps_process_cmd(int argc, char** argv)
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


bt_module_t hrps_module =
{
    .name = "hrps",
    .init = hrp_server_init,
    .cleanup = NULL,
    .process_cmd = hrps_process_cmd,
};