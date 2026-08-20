/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __PARTITION_H__
#define __PARTITION_H__

#include "plat_types.h"
#include <stdio.h>
#include "gpt.h"
#include "host.h"

#define PARTITION_NUM    (0x10)

enum PARTITION_ID_T {
    PARTITION_ID_BL31,
    PARTITION_ID_BL31_2,
    PARTITION_ID_TEE,
    PARTITION_ID_TEE_2,
    PARTITION_ID_LK,
    PARTITION_ID_LK_2,

    PARTITION_ID_QTY,
};

/* Partition info */
typedef struct partition_info {
    int8_t name[MAX_GPT_NAME_SIZE];
    uint64_t start_block;
    uint64_t end_block;
} __attribute__((packed)) partition_info_t;

/* examine and try to publish partitions on a particular device at a particular offset */
int partition_publish(uint8_t *readbuf, struct mmc_host *host, partition_info_t *partition_info, off_t offset);

#endif
