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

#include "plat_types.h"
#define LOG_TAG "ancc_cmd"

#include <bt.h>
#include <string.h>
#include <stdlib.h>
#include "bt_utils/bt_logger.h"
#include "bt_module.h"
#include "ancc.h"

#define CASE(e) case e: return #e;

POSSIBLY_UNUSED static const char* ancc_event_id_to_str(ANC_EVENT_ID_E e)
{
    switch (e)
    {
        CASE(ANC_EVENT_ID_NTF_ADDED)
        CASE(ANC_EVENT_ID_NTF_MODIFIED)
        CASE(ANC_EVENT_ID_NTF_REMOVED)
        default: return "Unknown event id";
    }
}

POSSIBLY_UNUSED static const char* ancc_event_flag_to_str(ANC_EVENT_FLAG_E e)
{
    switch (e)
    {
        CASE(ANC_EVENT_FLAG_SILENT)
        CASE(ANC_EVENT_FLAG_IMPORTANT)
        CASE(ANC_EVENT_FLAG_PRE_EXISTING)
        CASE(ANC_EVENT_FLAG_POSTIVE_ACTION)
        CASE(ANC_EVENT_FLAG_NEGATIVE_ACTION)
        default: return "Unknown event flag";
    }
}

POSSIBLY_UNUSED static const char* ancc_cate_id_to_str(ANC_CATEGORY_ID_E e)
{
    switch (e)
    {
        CASE(ANC_CATE_ID_OTHER)
        CASE(ANC_CATE_ID_INCOMING_CALL)
        CASE(ANC_CATE_ID_MISSED_CALL)
        CASE(ANC_CATE_ID_VOICE_MAIL)
        CASE(ANC_CATE_ID_SOCIAL)
        CASE(ANC_CATE_ID_EMAIL)
        CASE(ANC_CATE_ID_SCHEDUAL)
        CASE(ANC_CATE_ID_NEWS)
        CASE(ANC_CATE_ID_HEALTH_AND_FITNESS)
        CASE(ANC_CATE_ID_BUSINESS_AND_FINANCE)
        CASE(ANC_CATE_ID_LOCATION)
        CASE(ANC_CATE_ID_ENTERTAINMENT)
        default: return "Unknown category id";
    }
}

POSSIBLY_UNUSED static const char* ancc_cmd_id_to_str(ANC_CMD_ID_E e)
{
    switch (e)
    {
        CASE(ANC_CMD_ID_GET_NTF_ATTR)
        CASE(ANC_CMD_ID_GET_APP_ATTR)
        CASE(ANC_CMD_ID_GET_PERF_NTF_ACTION)
        default: return "Unknown cmd id";
    }
}

POSSIBLY_UNUSED static const char* ancc_attr_id_to_str(ANC_ATTR_ID_E e)
{
    switch (e)
    {
        CASE(ANC_ATTR_ID_APPID)
        CASE(ANC_ATTR_ID_TITLE)
        CASE(ANC_ATTR_ID_SUB_TITLE)
        CASE(ANC_ATTR_ID_MSG)
        CASE(ANC_ATTR_ID_MSG_SIZE)
        CASE(ANC_ATTR_ID_DATE)
        CASE(ANC_ATTR_ID_POSITIVE_ACTION_LABEL)
        CASE(ANC_ATTR_ID_NEGATIVE_ACTION_LABEL)  
        default: return "Unknown attr id";
    }
}

POSSIBLY_UNUSED static const char* ancc_act_id_to_str(ANC_ACTION_ID_E e)
{
    switch (e)
    {
        CASE(ANC_ACTION_ID_POSITIVE)
        CASE(ANC_ACTION_ID_NEGATIVE)
        default: return "Unknown action id";
    }
}

POSSIBLY_UNUSED static const char* ancc_app_attr_id_to_str(ANC_ACTION_ID_E e)
{
    switch (e)
    {
        CASE(ANC_APP_ATTR_ID_DISPLAYNAME)
        default: return "Unknown action id";
    }
}

static void anc_client_recv_ntf_callback(uint16_t conn_id, anc_ntf_event_t* ntf_evt)
{
    char flag_str[100] = {0};
    LOG_D("Recieve Notification for conn id %d", conn_id);
    if (ntf_evt->event_flags & ANC_EVENT_FLAG_SILENT)
    {
        strcat(flag_str, ancc_event_flag_to_str(ANC_EVENT_FLAG_SILENT));
    }
    if (ntf_evt->event_flags & ANC_EVENT_FLAG_IMPORTANT)
    {
        strcat(flag_str, ancc_event_flag_to_str(ANC_EVENT_FLAG_IMPORTANT));
    }
    if (ntf_evt->event_flags & ANC_EVENT_FLAG_PRE_EXISTING)
    {
        strcat(flag_str, ancc_event_flag_to_str(ANC_EVENT_FLAG_PRE_EXISTING));
    }
    if (ntf_evt->event_flags & ANC_EVENT_FLAG_POSTIVE_ACTION)
    {
        strcat(flag_str, ancc_event_flag_to_str(ANC_EVENT_FLAG_POSTIVE_ACTION));
    }
    if (ntf_evt->event_flags & ANC_EVENT_FLAG_NEGATIVE_ACTION)
    {
        strcat(flag_str, ancc_event_flag_to_str(ANC_EVENT_FLAG_NEGATIVE_ACTION));
    }

    LOG_D("%10s: %s(%d)", "ID", ancc_event_id_to_str(ntf_evt->event_id), ntf_evt->event_id);
    LOG_D("%10s: %s(%d)", "FLAG", flag_str, ntf_evt->event_flags);
    LOG_D("%10s: %s(%d)", "CATE_ID", ancc_cate_id_to_str(ntf_evt->category_id), ntf_evt->category_id);
    LOG_D("%10s: %s(%d)", "CATE_COUNT", "-", ntf_evt->category_count);
    LOG_D("%10s: %s(%d)", "NTF_UID", "-", ntf_evt->ntf_uid);
}

void anc_client_get_ntf_attr_callback(uint16_t conn_id, anc_ntf_attr_rsp_t* rsp)
{
    char buf[200] = {0};
    LOG_D("Recieve Notification Attribute conn id %d", conn_id);
    LOG_D("%8s: %s(%d)", "NTF_UID", "-", rsp->ntf_id);
    LOG_D("%8s:", "ATTRIBUTES");
    for (uint8_t i = 0; i < rsp->attr_count; i++)
    {
        snprintf(buf, sizeof(buf), "%s", rsp->attrs[i].data);
        LOG_D("\t%6s: %s(%d)", "ID", ancc_attr_id_to_str(rsp->attrs[i].id), rsp->attrs[i].id);
        LOG_D("\t%6s: %s", "DATA", buf);
    }
}

void anc_client_get_app_attr_callback(uint16_t conn_id, anc_app_attr_rsp_t* rsp)
{
    char buf[200] = {0};
    LOG_D("Recieve Application Attribute conn id %d", conn_id);
    LOG_D("%8s: %s", "IDENTIFIER", rsp->identifier);
    LOG_D("%8s:", "ATTRIBUTES");
    for (uint8_t i = 0; i < rsp->attr_count; i++)
    {
        snprintf(buf, sizeof(buf), "%s", rsp->attrs[i].data);
        LOG_D("\t%6s: %s(%d)", "ID", ancc_attr_id_to_str(rsp->attrs[i].id), rsp->attrs[i].id);
        LOG_D("\t%6s: %s", "DATA", buf);
    }
}


bool ancc_cmd_connect(int argc, char** argv)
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
    anc_client_connect(&addr, type);
    return true;
}

bool ancc_cmd_disconnect(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    conn_id = atoi(argv[0]);
    anc_client_disconnect(conn_id);
    return true;
}

bool ancc_cmd_read(int argc, char** argv)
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
    anc_client_read(conn_id, handle);

    return true;
}

bool ancc_cmd_write(int argc, char** argv)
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

    anc_client_write(conn_id, handle, (uint8_t*)argv[2], strlen(argv[2]));
    return true;
}


bool ancc_cmd_discover(int argc, char** argv)
{
    uint16_t conn_id;
    ancc_callback_t callbacks;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);

    callbacks.get_app_attr_cb = anc_client_get_app_attr_callback;
    callbacks.get_ntf_attr_cb = anc_client_get_ntf_attr_callback;
    callbacks.recv_ntf_cb = anc_client_recv_ntf_callback;

    anc_client_register_callback(&callbacks);
    anc_client_discover(conn_id);
    return true;
}

bool ancc_cmd_enable_ntf(int argc, char** argv)
{
    uint16_t conn_id;
    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    anc_client_enable_ntf(conn_id);
    return true;
}

bool ancc_cmd_get_ntf_attrs(int argc, char** argv)
{
    uint16_t conn_id;
    uint32_t uid;
    anc_attr_id_t attrs[ANCC_MAX_ATT_ID] = {0};
    ANC_ATTR_ID_E id;
    uint16_t size;
    anc_attr_id_t* p = attrs;
    if (argc < 2)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    uid = atoi(argv[1]);
    for (uint8_t i = 2; i < argc; i++, p++)
    {
        id = atoi(argv[i]);
        if (id == ANC_ATTR_ID_TITLE ||
            id == ANC_ATTR_ID_SUB_TITLE ||
            id == ANC_ATTR_ID_MSG)
        {
            size = atoi(argv[++i]);
            p->id = id;
            p->size = size;
        }
        else
        {
            p->id = id;
        }
    }
    anc_client_get_notification_attrs(conn_id, uid, (p - attrs), attrs);
    return true;
}
bool ancc_cmd_get_app_attrs(int argc, char** argv)
{
    uint16_t conn_id;
    char* identifier = NULL;
    ANC_APP_ATTR_ID_E attrs[ANCC_MAX_ATT_ID] = {0};
    ANC_APP_ATTR_ID_E* p = attrs;
    if (argc < 2)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    identifier = argv[1];
    for (uint8_t i = 2; i < argc; i++, p++)
    {
        *p = atoi(argv[i]);
    }

    anc_client_get_app_attrs(conn_id, identifier, (p-attrs), attrs);
    return true;
}

bool ancc_cmd_send_ntf_cmd(int argc, char** argv)
{
    uint16_t conn_id;
    uint32_t uid;
    ANC_ACTION_ID_E id;
    if (argc < 3)
    {
        LOG_E("Invalid params");
        return false;
    }

    conn_id = atoi(argv[0]);
    uid = atoi(argv[1]);
    id = atoi(argv[2]);

    anc_client_send_notifcation_ctrl_cmd(conn_id, uid, id);
    return true;
}

static bt_app_cmd_t g_client_cmds[] =
{
    {"connect", ancc_cmd_connect, "connect <addr> <addr type>"},
    {"disconnect", ancc_cmd_disconnect, "disconnect <conn id>"},
    {"discover", ancc_cmd_discover, "discover remote heart rate service"},
    {"write", ancc_cmd_write, "write <conn id> <handle> <value>"},
    {"read", ancc_cmd_read, "read <conn id> <handle>"},
    {"enable_ntf", ancc_cmd_enable_ntf, "enable_ntf <conn id>"},
    {"get_ntf_attrs", ancc_cmd_get_ntf_attrs, "get_ntf_attrs <conn id> <uid> <attribues ......>"},
    {"get_app_attrs", ancc_cmd_get_app_attrs, "get_app_attrs <conn id> <identifier> <app attribues ......>"},
    {"send_ntf_cmd", ancc_cmd_send_ntf_cmd, "send_ntf_cmd <conn id> <uid> <action id>"},
};

static bool ancc_process_cmd(int argc, char** argv)
{
    if (argc < 1)
    {
        LOG_E("Invalid params");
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

bt_module_t ancc_module =
{
    .name = "ancc",
    .init = anc_client_init,
    .cleanup = NULL,
    .process_cmd = ancc_process_cmd,
};