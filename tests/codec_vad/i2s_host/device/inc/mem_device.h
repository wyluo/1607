/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __MEM_DEVICE_H__
#define __MEM_DEVICE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "host_transport.h"

#define DEV_NAME "mdev"

enum MEM_DEVICE_ID_T {
    MEM_DEVICE_ID_0,

    MEM_DEVICE_QTY
};

enum {
    MDEV_CMD_NONE = 0,
    MDEV_CMD_OPEN,
    MDEV_CMD_CLOSE,
    MDEV_CMD_WRITE,
    MDEV_CMD_READ,
    MDEV_CMD_BURN_BOOT,
    MDEV_CMD_BURN_APP,
    MDEV_CMD_RUN_APP,
    MDEV_CMD_RUN_ADDR,
    MDEV_CMD_RUN_TEST,
    MDEV_CMD_LIST_BOOT_INFO,
    MDEV_CMD_LIST_CODE_INFO,
    MDEV_CMD_REBOOT,
};

typedef struct {
    const char *name;
    enum MEM_DEVICE_ID_T id;
    enum HOST_TRANSPORT_T trans_type;
    host_trans_ops_t *trans_ops;
}mem_device_t;

int mem_device_open(enum MEM_DEVICE_ID_T id);

int mem_device_close(enum MEM_DEVICE_ID_T id);

int mem_device_boot(enum MEM_DEVICE_ID_T id);

int mem_device_reboot(enum MEM_DEVICE_ID_T id, uint32_t times);

int mem_device_cntl(enum MEM_DEVICE_ID_T id, int cmd, uint32_t addr, uint32_t *arg);

mem_device_t *mem_device_get(enum MEM_DEVICE_ID_T id);

#ifdef __cplusplus
}
#endif

#endif /* __MEM_DEVICE_H__ */
