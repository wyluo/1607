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
#include <stddef.h>
#include "sysview/a2dp_sysview.h"

#ifdef EVR_TRACING_A2DP

static SEGGER_SYSVIEW_MODULE a2dp_sysview_module = {
    .sModule        = "M=a2dp",
    .NumEvents      = A2DP_EVTID_NUM,
    .EventOffset    = 0,
    .pfSendModuleDesc = NULL,
    .pNext          = NULL,
};

void a2dp_sysview_init(void)
{
    SEGGER_SYSVIEW_RegisterModule(&a2dp_sysview_module);
}

U32 a2dp_sysview_get_evtid(unsigned int local_id)
{
    return a2dp_sysview_module.EventOffset + local_id;
}

#endif /* EVR_TRACING_A2DP */