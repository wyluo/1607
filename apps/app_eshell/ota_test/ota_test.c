/***************************************************************************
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
#if defined(UTILS_ESHELL_EN) && defined(UTILS_ESHELL_OTA_TEST)
#include "stdlib.h"
#include "string.h"
#include "eshell.h"
#include "app_eshell.h"
#include "hal_bootmode.h"
#include "hal_trace.h"
#include "pmu.h"

static void app_single_line_download_mode_enter(void)
{
    eshell_putstring("%s",__func__);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_SINGLE_LINE_DOWNLOAD);
    pmu_reboot();
}

static void enter_signle_line_mode_test(int argc, char *argv[])
{
    app_single_line_download_mode_enter();
}


ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_OTA, "singleline", "enter single line mode", enter_signle_line_mode_test);

#endif
