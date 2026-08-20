/***************************************************************************
 *
 * @brief Bluetooth Service Debug
 *
 * Copyright 2015-2024 BES.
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

/*****************************header include********************************/
#include <stdlib.h>
#include <stdio.h>
#include "heap_api.h"
#include "app_trace_rx.h"

#include "bt_service_dbg.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

#if defined(UTILS_ESHELL_EN)
#include "eshell.h"
#endif

/*********************external function declaration*************************/
void bt_svc_lea_bc_src_cmd_init(void);
void bt_svc_lea_bc_sink_cmd_init(void);
void bt_svc_tws_ble_switch_cmd_init(void);

/************************private macro defination***************************/
#define BT_SVC_BASE_DBG_CMD_TABLE_MAX    20

/************************private type defination****************************/
typedef struct
{
    struct
    {
        uint8_t cmd_number;
        const bt_svc_base_dbg_cmd_table_t* table_list;
    } cmd_table[BT_SVC_BASE_DBG_CMD_TABLE_MAX];
} bt_svc_base_dbg_cmd_env_t;

/************************private variable defination************************/
static bt_svc_base_dbg_cmd_env_t bt_svc_base_cmd_env = {0};

/**********************private function declaration*************************/
static void bt_svc_base_lea_init_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
#if defined(BT_SERVICE_TEST_ENABLE) && defined(BT_SVC_MODULE_LEA_ENABLED)
    bt_svc_lea_bc_sink_cmd_init();
    bt_svc_lea_bc_src_cmd_init();
#endif
}

static void bt_svc_base_tws_init_cmd_handler(const char* BufPtr, uint32_t BufLen)
{
#if defined(BT_SERVICE_TEST_ENABLE) && defined(BT_SVC_MODULE_TWS_ENABLED)
    bt_svc_tws_ble_switch_cmd_init();
#endif
}

static const bt_svc_base_dbg_cmd_table_t test_base_cmd_tab[]=
{
    {"bt_svc_base_lea_init",         bt_svc_base_lea_init_cmd_handler},
    {"bt_svc_base_tws_init",         bt_svc_base_tws_init_cmd_handler},
};
unsigned int bt_svc_base_cmd_callback(unsigned char *buf, unsigned int length)
{
    // Check len
    LOG_D("[%s][%d]: %s", __FUNCTION__, __LINE__, buf);
    uint8_t cmd_number = 0;
    int cmd_count = 0;
    char *para_addr=NULL;
    unsigned int para_len=0;
    const bt_svc_base_dbg_cmd_table_t* cmd_table;

    for (int tab_num=0; tab_num<BT_SVC_BASE_DBG_CMD_TABLE_MAX; tab_num++)
    {
        if (!bt_svc_base_cmd_env.cmd_table[tab_num].table_list)
        {
            continue;
        }

        cmd_number = bt_svc_base_cmd_env.cmd_table[tab_num].cmd_number;
        cmd_table  = bt_svc_base_cmd_env.cmd_table[tab_num].table_list;
        for (cmd_count = 0; cmd_count < cmd_number; cmd_count++)
        {
            if ((strncmp((char*)buf, cmd_table[cmd_count].string, strlen(cmd_table[cmd_count].string)) == 0) ||
                    strstr(cmd_table[cmd_count].string, (char*)buf))
            {
                para_addr = strstr((char*)buf, "|");
                if(para_addr != NULL)
                {
                    para_addr++;
                    para_len = length - (para_addr - (char *)buf);
                }

                cmd_table[cmd_count].cmd_function(para_addr, para_len);
                break;
            }
        }

        if (cmd_count < cmd_number)
        {
            break;
        }
    }

    if (cmd_count >= cmd_number)
    {
        LOG_W("[%s][%d]: not found cmd: %s", __FUNCTION__, __LINE__, buf);
    }

    return 0;
}

void bt_svc_base_dbg_cmd_init(void)
{
#ifdef APP_TRACE_RX_ENABLE
    LOG_I("[%s][%d]", __FUNCTION__, __LINE__);
    app_trace_rx_register("bt_service", bt_svc_base_cmd_callback);

    bt_svc_base_dbg_cmd_table_add(
        sizeof(test_base_cmd_tab)/sizeof(test_base_cmd_tab[0]), test_base_cmd_tab);

    bt_svc_base_lea_init_cmd_handler(NULL, 0);
    bt_svc_base_tws_init_cmd_handler(NULL, 0);
#elif UTILS_ESHELL_EN
    LOG_I("[%s][%d] UTILS_ESHELL_EN", __FUNCTION__, __LINE__);
    bt_svc_base_dbg_cmd_table_add(
        sizeof(test_base_cmd_tab)/sizeof(test_base_cmd_tab[0]), test_base_cmd_tab);

    bt_svc_base_lea_init_cmd_handler(NULL, 0);
    bt_svc_base_tws_init_cmd_handler(NULL, 0);
#else
    LOG_W("[%s][%d]:not open APP_TRACE_RX_ENABLE", __FUNCTION__, __LINE__);
#endif

    return;
}

void bt_svc_base_dbg_cmd_deinit(void)
{
#ifdef APP_TRACE_RX_ENABLE
    LOG_I("[%s][%d]", __FUNCTION__, __LINE__);
    bt_svc_base_dbg_cmd_table_delete(test_base_cmd_tab);
    app_trace_rx_deregister("bt_service");
#elif UTILS_ESHELL_EN
    LOG_I("[%s][%d] UTILS_ESHELL_EN", __FUNCTION__, __LINE__);
    bt_svc_base_dbg_cmd_table_delete(test_base_cmd_tab);
#else
    LOG_W("[%s][%d]:not open APP_TRACE_RX_ENABLE", __FUNCTION__, __LINE__);
#endif
}

bool bt_svc_base_dbg_cmd_table_add(uint8_t cmd_number, const bt_svc_base_dbg_cmd_table_t *cmd_table)
{
#if defined(APP_TRACE_RX_ENABLE) || defined(UTILS_ESHELL_EN)
    for (int i=0; i<BT_SVC_BASE_DBG_CMD_TABLE_MAX; ++i)
    {
        if (!bt_svc_base_cmd_env.cmd_table[i].table_list)
        {
            bt_svc_base_cmd_env.cmd_table[i].cmd_number = cmd_number;
            bt_svc_base_cmd_env.cmd_table[i].table_list = cmd_table;
            return true;
        }
    }

    LOG_W("[%s][%d]: add add cmd table fail! table=%p", __FUNCTION__, __LINE__, cmd_table);
    return false;
#else
    LOG_W("[%s][%d]:not open APP_TRACE_RX_ENABLE or UTILS_ESHELL_EN", __FUNCTION__, __LINE__);
    return false;
#endif
}

bool bt_svc_base_dbg_cmd_table_delete(const bt_svc_base_dbg_cmd_table_t* cmd_table)
{
#if defined(APP_TRACE_RX_ENABLE) || defined(UTILS_ESHELL_EN)
    for (int i=0; i<BT_SVC_BASE_DBG_CMD_TABLE_MAX; ++i)
    {
        if (bt_svc_base_cmd_env.cmd_table[i].table_list == cmd_table)
        {
            bt_svc_base_cmd_env.cmd_table[i].cmd_number = 0;
            bt_svc_base_cmd_env.cmd_table[i].table_list = NULL;
            return true;
        }
    }

    LOG_W("[%s][%d]:delete cmd table fail! table=%p", __FUNCTION__, __LINE__, cmd_table);
    return false;
#else
    LOG_W("[%s][%d]:not open APP_TRACE_RX_ENABLE or UTILS_ESHELL_EN", __FUNCTION__, __LINE__);
    return false;
#endif
}

#if defined(UTILS_ESHELL_EN)
static void bt_srevice_eshell_cmd(int argc, char *argv[])
{
    unsigned char *buf = (unsigned char *)argv[1];
    uint32_t len = strlen(argv[1]);
    bt_svc_base_cmd_callback(buf, len);
}

ESHELL_DEF_COMMAND(
    ESHELL_CMD_GRP_LPLAYER,
    "bt_service",
    "bt srevice function",
    bt_srevice_eshell_cmd);
#endif
