/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
#include "plat_addr_map.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_gpio.h"
#include "hal_location.h"
#include "hal_psc.h"
#ifdef ARM_CMNS
#include "hal_sleep.h"
#endif
#include "hal_timer.h"
#include "hal_trace.h"

#include CHIP_SPECIFIC_HDR(reg_aonpsc)

void hal_psc_hifi4_ram_pd_sleep(void)
{
}

void hal_psc_hifi4_ram_pd_wakeup(void)
{
}

void hal_psc_hifi4_ram_ret_sleep(void)
{
}

void SRAM_TEXT_LOC hal_psc_sys_dsp_auto_power_down(void)
{
#ifdef CHIP_SUBSYS_DSP
    hal_cmu_hifi4_sleep_signal_set();
    XT_WAITI(XCHAL_EXCM_LEVEL);
    XT_RSYNC();
#endif
}

void SRAM_TEXT_LOC hal_psc_core_auto_power_down(int core_only)
{
#if defined(CHIP_SUBSYS_DSP)
    hal_psc_sys_dsp_auto_power_down();
#endif
}