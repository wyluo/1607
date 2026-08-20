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
#include "speech_test.h"
#include "cmsis_os.h"
#include "app_trace_rx.h"

typedef struct {
    int32_t a;
    int32_t b;
} SPEECH_TUNING_CFG_T;

SPEECH_TUNING_CFG_T *speech_tuning_cfg = NULL;
unsigned int com_test_callback(unsigned char *buf, unsigned int len)
{
    // Check len
    TRACE(2,"[%s] len = %d", __func__, len);


    // Process string
    speech_tuning_cfg = (SPEECH_TUNING_CFG_T *)buf;

    TRACE(3,"[%s] %d:%d", __func__, speech_tuning_cfg->a, speech_tuning_cfg->b);

    return 0;
}


void com_test(void)
{
#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_register("AD", com_test_callback);
#endif
    while(1)
    {
        TRACE(1,"[%s] Test Module...", __func__);
        osDelay(2000);
    }
}