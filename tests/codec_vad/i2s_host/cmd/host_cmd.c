/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include <string.h>
#include "hal_trace.h"
#include "host_cmd.h"

static bool cmd_inited = false;
static int cmd_id_gen = 0;
static void *host_cmd_param = NULL;
static host_cmd_list_t cmd_list;

static inline void host_cmd_lock(void)
{
}

static inline void host_cmd_unlock(void)
{
}

//////////////// CMD0 COMMAND ////////////////
static int cmd_cmd0_handler(int argc, const char *argv[])
{
    TRACE(1, "cmd0 handler");
    return 0;
}

static void cmd_cmd0_help(void);

static host_cmd_t cmd0_cmd = {
    .id = 0,
    .name = "cmd0",
    .desc = "cmd0 is a dummy cmd",
    .cmd_handler = cmd_cmd0_handler,
    .ack_handler = NULL,
    .help = cmd_cmd0_help,
    .priv = NULL,
};

static void cmd_cmd0_help(void)
{
    TRACE(1, " ");
    TRACE(1, "%s", cmd0_cmd.name);
    TRACE(1, "%s", cmd0_cmd.desc);
    TRACE(1, " ");
}
//////////////// CMD0 END ////////////////

//////////////// HELP COMMAND ////////////////
static int cmd_help_handler(int argc, const char *argv[])
{
    host_cmd_list_t *list = host_cmd_get_cmd_list();
    uint32_t i;

    for (i = 0; i < list->cnt; i++) {
        if (list->cmds[i].id > 0) {
            if (list->cmds[i].help) {
                list->cmds[i].help();
            }
        }
    }
    return 0;
}

static void cmd_help_help(void);

static host_cmd_t help1_cmd = {
    .id = 0,
    .name = "help",
    .desc = "show all cmd",
    .cmd_handler = cmd_help_handler,
    .ack_handler = NULL,
    .help = cmd_help_help,
    .priv = NULL,
};

static void cmd_help_help(void)
{
    TRACE(1, " ");
    TRACE(1, "%s", help1_cmd.name);
    TRACE(1, "%s", help1_cmd.desc);
    TRACE(1, " ");
}

static void cmd_question_help(void);

static host_cmd_t question_cmd = {
    .id = 0,
    .name = "?",
    .desc = "show all cmd",
    .cmd_handler = cmd_help_handler,
    .ack_handler = NULL,
    .help = cmd_question_help,
    .priv = NULL,
};

static void cmd_question_help(void)
{
    TRACE(1, " ");
    TRACE(1, "%s", question_cmd.name);
    TRACE(1, "%s", question_cmd.desc);
    TRACE(1, " ");
}


//////////////// HELP END ////////////////

void host_cmd_dump(int argc, const char *argv[])
{
    uint32_t i;

    TRACE(1, "[%s]: argc=%d", __func__, argc);
    for (i = 0; i < argc; i++) {
        if (argv[i] != NULL) {
            TRACE(1, "[%d]: %s", i, argv[i]);
        } else {
            TRACE(1, "[%d]: null", i);
        }
    }
}

void host_cmd_handler(int argc, const char *argv[])
{
    host_cmd_list_t *list = &cmd_list;
    uint32_t i, num = list->cnt;
    const char *name = NULL;

    ASSERT(cmd_inited != false, "%s: not inited", __func__);

    if (argc > 0) {
        name = argv[0];
        argv++;
    }
//    TRACE(1, "%s: argc=%d, name=%s", __func__, argc, name);

    for (i = 0; i < num; i++) {
        if (!strcmp(list->cmds[i].name, name)) {
            HOST_CMD_HANDLER_T cmd_handler = list->cmds[i].cmd_handler;
            host_cmd_lock();
            if (cmd_handler) {
                cmd_handler(argc-1, argv);
            }
            host_cmd_unlock();
        }
    }
}

static void host_cmd_add_initial_cmd(void)
{
    TRACE(1, "%s", __func__);

    host_cmd_add(&cmd0_cmd);
    host_cmd_add(&help1_cmd);
    host_cmd_add(&question_cmd);
}

void host_cmd_init(bool inited, void *param)
{
    TRACE(1, "%s", __func__);

    if (inited) {
        if (!cmd_inited) {
            memset((void *)&cmd_list, 0, sizeof(cmd_list));
            cmd_inited = true;
            host_cmd_param = param;
            host_cmd_add_initial_cmd();
        }
    } else {
        if (cmd_inited) {
            memset((void *)&cmd_list, 0, sizeof(cmd_list));
            cmd_inited = false;
        }
    }
}

int host_cmd_add(host_cmd_t *cmd)
{
    host_cmd_list_t *list = &cmd_list;
    uint32_t i, k = 0, find = 0;
    uint32_t num = HOST_CMD_MAX_NUM;

    ASSERT(cmd_inited != false, "%s: not inited", __func__);
    ASSERT(list->cnt < HOST_CMD_MAX_NUM, "%s: cnt=%d, overflow", __func__, list->cnt);

    for (i = 0; i < num; i++) {
        if (list->cmds[i].id != 0) {
            if (!strcmp(list->cmds[i].name, cmd->name)) {
                return 0;
            }
        }
    }
    for (i = 0; i < num; i++) {
        if (list->cmds[i].id == 0) {
            k = i;
            find = 1;
            break;
        }
    }
    if (find) {
        if (cmd) {
            host_cmd_lock();
            cmd_id_gen++;
            memcpy((void*)&(list->cmds[k]),cmd,sizeof(*cmd));
            list->cmds[k].id = cmd_id_gen;
            list->cnt++;
            host_cmd_unlock();
            TRACE(1, "%s: cmd[%d]: %s, hanlder=%x", __func__,
                k, list->cmds[k].name, (int)(list->cmds[k].cmd_handler));
        }
    }
    return 0;
}

int host_cmd_remove(host_cmd_t *cmd)
{
    host_cmd_list_t *list = &cmd_list;
    uint32_t i, k = 0, find = 0;
    uint32_t num = list->cnt;

    TRACE(1, "%s", __func__);

    ASSERT(cmd_inited != false, "%s: not inited", __func__);
    ASSERT(list->cnt > 0, "%s: cnt=%d, underflow", __func__, list->cnt);

    for (i = 0; i < num; i++) {
        if (!strcmp(cmd->name, list->cmds[i].name)) {
            k = i;
            find = 1;
            break;
        }
    }
    if (find) {
        host_cmd_lock();
        list->cmds[k].id = 0;
        host_cmd_unlock();
    }
    return 0;
}

host_cmd_t *host_cmd_get_cmd_by_name(const char *name)
{
    host_cmd_list_t *list = &cmd_list;
    uint32_t i, k = 0, find = 0;
    uint32_t num = list->cnt;

    ASSERT(cmd_inited != false, "%s: not inited", __func__);
    ASSERT(list->cnt > 0, "%s: cnt=%d, underflow", __func__, list->cnt);

    for (i = 0; i < num; i++) {
        if (!strcmp(name, list->cmds[i].name)) {
            k = i;
            find = 1;
            break;
        }
    }
    if (find) {
        TRACE(1, "cmd[%d]: %s found", k, name);
        return &list->cmds[k];
    }
    TRACE(1, "cmd: %s: not find!", name);
    return NULL;
}

host_cmd_list_t *host_cmd_get_cmd_list(void)
{
    return &cmd_list;
}
