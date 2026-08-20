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
#include "cmsis_os.h"
#include <stdio.h>
#include <stdarg.h>
#include "stdlib.h"
#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "bt_host.h"

static void bt_rpc_tx_done(const void* data, unsigned int len)
{
    return;
}

static unsigned int bt_rpc_received(const void* data, unsigned int len)
{
    return len;
}

int bt_rpc_open(void)
{
    return bt_host_open(bt_rpc_received, bt_rpc_tx_done);
}

int bt_rpc_close(void)
{
    return bt_host_close();
}