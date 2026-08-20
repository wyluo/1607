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

#ifndef __HOST_CMD_H__
#define __HOST_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef int (*HOST_CMD_HANDLER_T)(int argc, const char *argv[]);
typedef int (*HOST_CMD_ACK_HANDLER_T)(uint8_t owner, uint32_t ack, uint8_t *param, uint32_t param_len);
typedef void (*HOST_CMD_HELP_HANDLER_T)(void);

typedef struct {
    int id;
    const char *name;
    const char *desc;
    HOST_CMD_HANDLER_T cmd_handler;
    HOST_CMD_ACK_HANDLER_T ack_handler;
    HOST_CMD_HELP_HANDLER_T help;
    void *priv;
} host_cmd_t;

typedef struct {
    const char *key;
    const char *state;
    uint8_t id;
    const char *desc;
} cmd_desc_t;

#define INIT_HOST_CMD(_name, _desc, _cmd_handler, _ack_handler, _priv) \
    { \
        .name = _name, \
        .desc = _desc, \
        .cmd_handler = _cmd_handler, \
        .ack_handler = _ack_handler, \
        .priv = _priv, \
    }

#define HOST_CMD_MAX_NUM 20

typedef struct {
    uint32_t cnt;
    host_cmd_t cmds[HOST_CMD_MAX_NUM];
} host_cmd_list_t;

void host_cmd_init(bool inited, void *param);

int host_cmd_add(host_cmd_t *cmd);

int host_cmd_remove(host_cmd_t *cmd);

host_cmd_t *host_cmd_get_cmd_by_name(const char *name);

host_cmd_list_t *host_cmd_get_cmd_list(void);

void host_cmd_dump(int argc, const char *argv[]);

void host_cmd_handler(int argc, const char *argv[]);

#ifdef __cplusplus
}
#endif

#endif
