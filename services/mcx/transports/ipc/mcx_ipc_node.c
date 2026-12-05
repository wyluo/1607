/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "mcx_ipc_node.h"

const mcx_node_ops_t mcx_ipc_node_ops = {
    .is_running = mcx_ipc_node_is_running,
    .is_opened  = mcx_ipc_node_is_opened,
    .open       = mcx_ipc_node_open,
    .close      = mcx_ipc_node_close
};
