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
#include "cmsis_os.h"
#include "cmsis.h"
#include "plat_addr_map.h"
#include "tgt_hardware.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_dma.h"
#include "hal_iomux.h"

#include "hal_gpio.h"
#include "hal_wdt.h"
#include "hal_sleep.h"
#include "hal_bootmode.h"
#include "hal_norflash.h"
#include "hal_cache.h"
#include "hwtimer_list.h"

#include "list.h"
#include "crc_c.h"

#include "pmu.h"
#include "analog.h"

#include "bt_drv_interface.h"
#include "norflash_drv.h"

#include "nvrecord_bt.h"
#include "nvrecord_dev.h"
#include "nvrecord_env.h"
// for init
#include "apps.h"
#include "app_thread.h"
#include "app_key.h"
#include "app_pwl.h"
#include "app_overlay.h"
#include "app_battery.h"
#include "app_utils.h"

// for audio
#include "audioflinger.h"
#include "app_audio.h"
#include "app_utils.h"
#include "app_bt_stream.h"
#include "app_media_player.h"
#include "app_bt_media_manager.h"

// for progress
#include "hal_uart.h"
#include "tool_msg.h"
#include "reliability_test_audio_pattern.h"
#include "bt_drv.h"

#include "hwtest.h"

#ifdef RF_TEST
#include "bt_drv_reg_op.h"
#endif

#ifdef SENSOR_HUB_TEST
#include "sensor_hub.h"
#endif

#ifdef I2S_TEST
#include "hal_i2s.h"
#endif

#ifdef TDM_TEST
#include "hal_tdm.h"
#endif

//#define  __LBRT_TEST__

#if defined(CHIP_BEST2000)
const struct HAL_IOMUX_PIN_FUNCTION_MAP reliabilty_tester_pinmux_tport[] = {
    {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE}
};
#elif defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A) || defined(CHIP_BEST1501)|| defined(CHIP_BEST1305)
const struct HAL_IOMUX_PIN_FUNCTION_MAP reliabilty_tester_pinmux_tport[] = {
    {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE}
};
#elif defined(CHIP_BEST1400) || defined(CHIP_BEST1402)
const struct HAL_IOMUX_PIN_FUNCTION_MAP reliabilty_tester_pinmux_tport[] = {
    {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE}
};
#elif defined(CHIP_BEST1501P)
const struct HAL_IOMUX_PIN_FUNCTION_MAP reliabilty_tester_pinmux_tport[] = {
    {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    //{HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    //{HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE}
};
#elif defined(CHIP_BEST1502X)
const struct HAL_IOMUX_PIN_FUNCTION_MAP reliabilty_tester_pinmux_tport[] = {
    {HAL_IOMUX_PIN_P6_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    //{HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    //{HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    //{HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    //{HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
};
#elif defined(CHIP_BEST1600)
const struct HAL_IOMUX_PIN_FUNCTION_MAP reliabilty_tester_pinmux_tport[] = {
    {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P8_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P9_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
};
 #elif defined(CHIP_BEST1305)
  const struct HAL_IOMUX_PIN_FUNCTION_MAP reliabilty_tester_pinmux_tport[] = {
    {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
};
#endif

int reliabilty_tester_tportopen(void)
{
    for (uint8_t i=0;i<sizeof(reliabilty_tester_pinmux_tport)/sizeof(struct HAL_IOMUX_PIN_FUNCTION_MAP);i++){
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&reliabilty_tester_pinmux_tport[i], 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)reliabilty_tester_pinmux_tport[i].pin, HAL_GPIO_DIR_OUT, 0);
    }
    return 0;
}

int reliabilty_tester_tportset(int port)
{
    hal_gpio_pin_set((enum HAL_GPIO_PIN_T)reliabilty_tester_pinmux_tport[port].pin);
    return 0;
}

int reliabilty_tester_tportclr(int port)
{
    hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)reliabilty_tester_pinmux_tport[port].pin);
    return 0;
}

#define FLASH_ADDR_MASK   0x00FFFFFF
#define FLASH_TEST_SEC_OPERATION_SIZE 4096
extern uint32_t __flash_end[];
static uint8_t  flash_write_buffer[4096];

uint32_t reliabilty_tester_get_flash_write_start_addr(uint32_t __flash_end)
{
    uint32_t addr;
    if(__flash_end/FLASH_TEST_SEC_OPERATION_SIZE == 0){
        addr = __flash_end;
    }
    else{
        addr = __flash_end + (FLASH_TEST_SEC_OPERATION_SIZE - __flash_end % FLASH_TEST_SEC_OPERATION_SIZE);
    }
    return addr;
}

int memcmp32(uint32_t *s1, uint32_t *s2, uint32_t n)
{
    if (n != 0) {
        const uint32_t *p1 = s1, *p2 = s2;

        do {
            if (*p1++ != *p2++){
                //TRACE(3,"*p1:%x *p2:%x n:%d",*--p1,*--p2,n);
                return (*--p1 - *--p2);
                }
        } while (--n != 0);
    }
    return (0);
}

typedef struct {
    uint32_t flash_write_tester_count;
    uint32_t rev;
} reliabilty_ctx_t;
reliabilty_ctx_t reliabilty_testinfo;

int reliabilty_tester_flash_write(uint32_t start_address, const uint8_t *buffer, uint32_t len)
{
    uint32_t lock;

    lock = int_lock();
    hal_norflash_erase(HAL_FLASH_ID_0, start_address, len);
    hal_norflash_write(HAL_FLASH_ID_0, start_address, buffer, len);
    hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, FLASH_BASE, 0x2000);
    int_unlock(lock);

    return 0;
}

static uint32_t reliabilty_tester_flash(uint32_t start_addr,uint32_t end_addr)
{
    uint32_t lock;
    uint32_t *rand_buf_p = NULL;
    uint32_t check_num=0;
    TRACE(2,"start_addr: %x end_addr: %x",start_addr,end_addr);

    rand_buf_p = (uint32_t*)flash_write_buffer;
    if(reliabilty_testinfo.flash_write_tester_count % 2 == 0){
        for(uint32_t i = 0; i < sizeof(flash_write_buffer)/sizeof(uint32_t); i++){
            *rand_buf_p = 0x55aa55aa;
            rand_buf_p++;
        }
    }else{
        for(uint32_t k = 0; k < sizeof(flash_write_buffer)/sizeof(uint32_t); k++){
            *rand_buf_p = 0xaa55aa55;
            rand_buf_p++;
        }
    }

    for(uint32_t j = start_addr; j < end_addr; j += FLASH_TEST_SEC_OPERATION_SIZE){
        lock = int_lock();
        reliabilty_tester_flash_write( j, flash_write_buffer, FLASH_TEST_SEC_OPERATION_SIZE);
        check_num = memcmp32((uint32_t*)( j | FLASH_BASE), (uint32_t*)flash_write_buffer, sizeof(flash_write_buffer)/sizeof(uint32_t));
        if(check_num != 0){
            TRACE(0,"flash_write_error!!");
            reliabilty_tester_tportset(1);
        }
        int_unlock(lock);
    }
    return 0;
}

static uint32_t flash_load_testinfo_addr;
int reliabilty_tester_flash_save_testinfo(reliabilty_ctx_t *ctx)
{
    uint32_t lock;

    memset(flash_write_buffer, 0, sizeof(flash_write_buffer));
    memcpy(flash_write_buffer, ctx, sizeof(reliabilty_ctx_t));

    lock = int_lock();
    reliabilty_tester_flash_write(flash_load_testinfo_addr, flash_write_buffer, FLASH_TEST_SEC_OPERATION_SIZE);
    int_unlock(lock);

    return 0;
}

int reliabilty_tester_flash_load_testinfo(reliabilty_ctx_t *ctx)
{
    reliabilty_ctx_t *reliabilty_ctx_at_flash = (reliabilty_ctx_t *)(FLASH_NC_BASE + flash_load_testinfo_addr);
    if (reliabilty_ctx_at_flash->flash_write_tester_count == 0xffffffff){
        ctx->flash_write_tester_count = 0;
        reliabilty_tester_flash_save_testinfo(ctx);
    }
    memcpy(ctx, reliabilty_ctx_at_flash, sizeof(reliabilty_ctx_t));
    TRACE(1,"reliabilty_tester_flash_load_testinfo:%x",ctx->flash_write_tester_count);

    return 0;
}
static uint32_t flash_write_start;
static uint32_t reliabilty_tester_flash_write_vs_gpio_adjust()
{
    flash_write_start = reliabilty_tester_get_flash_write_start_addr((uint32_t) __flash_end) & FLASH_ADDR_MASK;
    uint32_t num = 10; //Depends on the flash size
    uint32_t flash_test_write_sec = (flash_load_testinfo_addr - flash_write_start)/(num*4096);

    for(uint32_t i = 0; i < flash_test_write_sec/2; i++){
        reliabilty_tester_tportset(0);
        reliabilty_tester_flash(flash_write_start, flash_write_start + FLASH_TEST_SEC_OPERATION_SIZE*num);

        reliabilty_tester_tportclr(0);
        reliabilty_tester_flash(flash_write_start + FLASH_TEST_SEC_OPERATION_SIZE*num,flash_write_start + FLASH_TEST_SEC_OPERATION_SIZE*num*2);
        flash_write_start += FLASH_TEST_SEC_OPERATION_SIZE*num*2;
    }

    if((flash_write_start + FLASH_TEST_SEC_OPERATION_SIZE*num*(flash_test_write_sec/2+2)) != flash_load_testinfo_addr){
        reliabilty_tester_flash(flash_write_start , flash_load_testinfo_addr);
    }

    flash_write_start = reliabilty_tester_get_flash_write_start_addr((uint32_t) __flash_end) & FLASH_ADDR_MASK;
    return 0;
}

uint8_t flash_erase_check_buffer[4096];
static uint32_t reliability_test_flash_erase_write_check(uint32_t start_address, const uint8_t *buffer, uint32_t len)
{
    int check_num = 0;
    TRACE(2,"%s %d ",__func__,__LINE__);
    check_num = memcmp32((uint32_t*)( start_address | FLASH_BASE), (uint32_t*)buffer, len);
    if(check_num != 0){
        reliabilty_tester_tportset(1);
        TRACE(3,"%s err_addr %x %d ",__func__,start_address,__LINE__);
    }
    return 0;
}

static uint32_t raliability_test_flash_erase(uint32_t start_address, uint32_t len)
{
    uint32_t lock;
    lock = int_lock();
    hal_norflash_erase(HAL_FLASH_ID_0, start_address, len);
    reliability_test_flash_erase_write_check(start_address,flash_erase_check_buffer,sizeof(flash_erase_check_buffer)/sizeof(uint32_t));
    int_unlock(lock);
    return 0;
}

static uint32_t reliability_test_flash_resume_test()
{
    uint32_t *rand_buf_p = NULL;
    uint32_t resume_addr_start = flash_write_start + FLASH_TEST_SEC_OPERATION_SIZE * 50;
    uint32_t resume_addr_end = flash_load_testinfo_addr - FLASH_TEST_SEC_OPERATION_SIZE * 50;
    //TRACE(2,"%s %d ",__func__,__LINE__);

    rand_buf_p = (uint32_t*)flash_erase_check_buffer;
    for(uint32_t i = 0; i < sizeof(flash_erase_check_buffer)/sizeof(uint32_t); i++){
        *rand_buf_p = 0xffffffff;
        rand_buf_p++;
    }

    raliability_test_flash_erase(resume_addr_start,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(16);
    raliability_test_flash_erase(resume_addr_start + FLASH_TEST_SEC_OPERATION_SIZE,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(16);
    raliability_test_flash_erase(resume_addr_end,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(16);
    raliability_test_flash_erase(resume_addr_end - FLASH_TEST_SEC_OPERATION_SIZE,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(48);

    reliability_test_flash_erase_write_check(resume_addr_start,flash_erase_check_buffer,sizeof(flash_erase_check_buffer)/sizeof(uint32_t));
    reliability_test_flash_erase_write_check(resume_addr_start + FLASH_TEST_SEC_OPERATION_SIZE,flash_erase_check_buffer,sizeof(flash_erase_check_buffer)/sizeof(uint32_t));
    reliability_test_flash_erase_write_check(resume_addr_end,flash_erase_check_buffer,sizeof(flash_erase_check_buffer)/sizeof(uint32_t));
    reliability_test_flash_erase_write_check(resume_addr_end - FLASH_TEST_SEC_OPERATION_SIZE,flash_erase_check_buffer,sizeof(flash_erase_check_buffer)/sizeof(uint32_t));
    return 0;
}

static uint32_t raliability_test_flash_write(uint32_t start_address, const uint8_t *buffer, uint32_t len)
{
    uint32_t lock;
    lock = int_lock();
    hal_norflash_erase(HAL_FLASH_ID_0, start_address, len);
    hal_norflash_write(HAL_FLASH_ID_0, start_address, buffer, len);
    hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, FLASH_BASE, 0x2000);
    reliability_test_flash_erase_write_check(start_address,flash_write_buffer,sizeof(flash_write_buffer)/sizeof(uint32_t));
    int_unlock(lock);
    return 0;
}

static uint32_t reliability_test_flash_suspend_test()
{
    uint32_t suspend_addr_base = flash_write_start + FLASH_TEST_SEC_OPERATION_SIZE * 50;
    uint32_t suspend_addr_end = flash_load_testinfo_addr - FLASH_TEST_SEC_OPERATION_SIZE * 50;
    //TRACE(2,"%s %d ",__func__,__LINE__);

    raliability_test_flash_write(suspend_addr_base,flash_write_buffer,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(16);
    raliability_test_flash_write(suspend_addr_base + FLASH_TEST_SEC_OPERATION_SIZE,flash_write_buffer,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(16);
    raliability_test_flash_write(suspend_addr_end,flash_write_buffer,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(16);
    raliability_test_flash_write(suspend_addr_end - FLASH_TEST_SEC_OPERATION_SIZE,flash_write_buffer,FLASH_TEST_SEC_OPERATION_SIZE);
    osDelay(48);

    reliability_test_flash_erase_write_check(suspend_addr_base,flash_write_buffer,sizeof(flash_write_buffer)/sizeof(uint32_t));
    reliability_test_flash_erase_write_check(suspend_addr_base + FLASH_TEST_SEC_OPERATION_SIZE,flash_write_buffer,sizeof(flash_write_buffer)/sizeof(uint32_t));
    reliability_test_flash_erase_write_check(suspend_addr_end,flash_write_buffer,sizeof(flash_write_buffer)/sizeof(uint32_t));
    reliability_test_flash_erase_write_check(suspend_addr_end - FLASH_TEST_SEC_OPERATION_SIZE,flash_write_buffer,sizeof(flash_write_buffer)/sizeof(uint32_t));

    return 0;
}

static void reliability_test_flash_suspend_resume_test()
{
    reliability_test_flash_resume_test();
    reliability_test_flash_suspend_test();
}

extern void bt_drv_check_calib(void);
static void reliabilty_tester_timehandler(void const *param);

#define RELIABILTY_TESTER_BUFF_SIZE     (1024*2)

uint32_t reliabilty_tester_audio_patten_output(uint8_t *buf, uint32_t len)
{
    static uint32_t nextPbufIdx = 0;
    uint32_t remain_size = len;
    uint32_t curr_size = 0;

    //  TRACE(2,"[pcm_1ksin_more_data] len=%d nextBuf:%d\n", len, nextPbufIdx);
    if (remain_size > sizeof(audio_test_patten))
    {
        do{
            if (nextPbufIdx)
            {
                curr_size = sizeof(audio_test_patten)-nextPbufIdx;
                memcpy(buf,&audio_test_patten[nextPbufIdx/2], curr_size);
                remain_size -= curr_size;
                nextPbufIdx = 0;
            }
            else if (remain_size>sizeof(audio_test_patten))
            {
                memcpy(buf+curr_size,audio_test_patten,sizeof(audio_test_patten));
                curr_size += sizeof(audio_test_patten);
                remain_size -= sizeof(audio_test_patten);
            }
            else
            {
                memcpy(buf+curr_size,audio_test_patten,remain_size);
                nextPbufIdx = remain_size;
                remain_size = 0;
            }
        }while(remain_size);
    }
    else
    {
        if ((sizeof(audio_test_patten) - nextPbufIdx) >= len)
        {
            memcpy(buf, &audio_test_patten[nextPbufIdx/2],len);
            nextPbufIdx += len;
        }
        else
        {
            curr_size = sizeof(audio_test_patten)-nextPbufIdx;
            memcpy(buf, &audio_test_patten[nextPbufIdx/2],curr_size);
            nextPbufIdx = len - curr_size;
            memcpy(buf+curr_size,audio_test_patten, nextPbufIdx);
        }
    }
    return 0;
}

static uint32_t reliabilty_tester_data_come(uint8_t *buf, uint32_t len)
{
    TRACE(0,"reliabilty_tester_data_come ...");
    return len;
}

static uint32_t reliabilty_tester_more_data(uint8_t *buf, uint32_t len)
{
    TRACE(0,"reliabilty_tester_more_data ...");
    reliabilty_tester_audio_patten_output(buf, len);
    return len;
}

static uint8_t audio_open;
int reliabilty_tester_audioloop(bool on, enum APP_SYSFREQ_FREQ_T freq);
static void reliabilty_audioloop_timehandler(void const *param)
{
    reliabilty_tester_audioloop(false,APP_SYSFREQ_208M);
    audio_open = 0;
}
osTimerId reliabilty_audioloop_timer = NULL;
osTimerDef (RELIABILTY_AUDIOLOOP_TIMER, reliabilty_audioloop_timehandler);

int reliabilty_tester_audioloop(bool on, enum APP_SYSFREQ_FREQ_T freq)
{
    uint8_t *buff_play = NULL;
    uint8_t *buff_capture = NULL;
    struct AF_STREAM_CONFIG_T stream_cfg;
    static bool isRun =  false;
    TRACE(3,"app_factorymode_audioloop work:%d op:%d freq:%d", isRun, on, freq);

    if (isRun==on)
        return 0;

    if (on){
        if (freq < APP_SYSFREQ_52M) {
            freq = APP_SYSFREQ_52M;
        }
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);

        app_audio_mempool_init();
        app_audio_mempool_get_buff(&buff_capture, RELIABILTY_TESTER_BUFF_SIZE);
        app_audio_mempool_get_buff(&buff_play, RELIABILTY_TESTER_BUFF_SIZE*2);
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
#if defined(__AUDIO_RESAMPLE__) && defined(SW_CAPTURE_RESAMPLE)
        stream_cfg.sample_rate = AUD_SAMPRATE_8463;
#else
        stream_cfg.sample_rate = AUD_SAMPRATE_48000;
#endif
#if FPGA==0
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
#else
        stream_cfg.device = AUD_STREAM_USE_EXT_CODEC;
#endif
        stream_cfg.vol = TGT_ADC_VOL_LEVEL_MAX;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = reliabilty_tester_data_come;

        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(buff_capture);
        stream_cfg.data_size = RELIABILTY_TESTER_BUFF_SIZE;
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);

        stream_cfg.vol = TGT_VOLUME_LEVEL_MAX;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = reliabilty_tester_more_data;

        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(buff_play);
        stream_cfg.data_size = RELIABILTY_TESTER_BUFF_SIZE*2;
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
        TRACE(0,"MIC VOL= %d",CODEC_SADC_VOL);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        TRACE(0,"app_factorymode_audioloop on");
        reliabilty_audioloop_timer = osTimerCreate (osTimer(RELIABILTY_AUDIOLOOP_TIMER), osTimerOnce, NULL);
        osTimerStart(reliabilty_audioloop_timer, 10000);
    } else {
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        TRACE(0,"app_factorymode_audioloop off");

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        osTimerStop(reliabilty_audioloop_timer);
    }

    isRun=on;
    return 0;
}

void reliabilty_tester_audio()
{
    audio_open = 1;
    TRACE(0,"######MIC-LOUT_1K_loop start#######");
    reliabilty_tester_audioloop(true, APP_SYSFREQ_208M);
    while(1)
    {
        asm volatile("nop; nop; nop; nop;");
        if(audio_open == 0)
        {
            TRACE(0,"######MIC-LOUT_1K_loop end#######");
            break;
        }
    }
}

void reliabilty_tester_pmu_voltage_riseup(unsigned char en)
{
}

int reliabilty_tester_pmu_vana_riseup(unsigned char en)
{
    return 0;
}

osTimerId reliabilty_tester_timer = NULL;
osTimerDef (RELIABILTY_TESTER_TIMER, reliabilty_tester_timehandler);
static struct message_t send_msg = { { PREFIX_CHAR, }, };
static unsigned char send_seq = 0;

static unsigned char reliabilty_tester_msg_check_sum(unsigned char *buf, unsigned char len)
{
    int i;
    unsigned char sum = 0;

    for (i = 0; i < len; i++) {
        sum += buf[i];
    }

    return sum;
}

static int reliabilty_tester_msg_uart_send(const unsigned char *buf, size_t len)
{
    uint32_t sent = 0;
    return 0;
    while (sent < len) {
        hal_uart_blocked_putc(HAL_UART_ID_0, buf[sent++]);
    }

    if (sent != len) {
        return 1;
    }

    return 0;
}

static int reliabilty_tester_uart_init(void)
{
    struct HAL_UART_CFG_T uart_cfg;
    return 0;
    memset(&uart_cfg, 0, sizeof(struct HAL_UART_CFG_T));
    uart_cfg.parity = HAL_UART_PARITY_NONE,
    uart_cfg.stop = HAL_UART_STOP_BITS_1,
    uart_cfg.data = HAL_UART_DATA_BITS_8,
    uart_cfg.flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
    uart_cfg.tx_level = HAL_UART_FIFO_LEVEL_1_2,
    uart_cfg.rx_level = HAL_UART_FIFO_LEVEL_1_4,
    uart_cfg.baud = 921600,
    uart_cfg.dma_rx = false,
    uart_cfg.dma_tx = false,
    uart_cfg.dma_rx_stop_on_err = false;
    hal_uart_close(HAL_UART_ID_0);
    hal_uart_open(HAL_UART_ID_0, &uart_cfg);

    return 0;
}

static void reliabilty_tester_checker(void)
{
    struct APP_PWL_CFG_T cfg0;

    hal_gpio_pin_set_dir(HAL_GPIO_PIN_P1_4, HAL_GPIO_DIR_IN, 1);
    if (hal_gpio_pin_get_val(HAL_GPIO_PIN_P1_4)){
        if (!reliabilty_tester_pmu_vana_riseup(1)){
            app_pwl_stop(APP_PWL_ID_0);
            cfg0.part[0].level = 1;
            cfg0.part[0].time = (500);
            cfg0.part[1].level = 0;
            cfg0.part[1].time = (500);
            cfg0.parttotal = 2;
            cfg0.startlevel = 1;
            cfg0.periodic = true;
            app_pwl_setup(APP_PWL_ID_0, &cfg0);
            app_pwl_start(APP_PWL_ID_0);
        }
    }else{
        if (!reliabilty_tester_pmu_vana_riseup(0)){
            app_pwl_stop(APP_PWL_ID_0);
            cfg0.part[0].level = 1;
            cfg0.part[0].time = (200);
            cfg0.part[1].level = 0;
            cfg0.part[1].time = (200);
            cfg0.parttotal = 2;
            cfg0.startlevel = 1;
            cfg0.periodic = true;
            app_pwl_setup(APP_PWL_ID_0, &cfg0);
            app_pwl_start(APP_PWL_ID_0);
        }
    }
}

static int reliabilty_tester_alive(void)
{
    int ret;

    send_msg.hdr.type = 0x88;
    send_msg.hdr.seq = send_seq++;
    send_msg.hdr.len = 2;
    send_msg.data[0] = 0xaa;
    send_msg.data[1] = 0x55;
    send_msg.data[2] = ~reliabilty_tester_msg_check_sum((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg) - 1);

    ret = reliabilty_tester_msg_uart_send((unsigned char *)&send_msg, MSG_TOTAL_LEN(&send_msg));

    return ret;
}

static void reliabilty_tester_timehandler(void const *param)
{
    APP_MESSAGE_BLOCK msg;

    msg.mod_id = APP_MODULE_OHTER;
    app_mailbox_put(&msg);
}

#if (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)) && defined(__LBRT_TEST__)

static void reliabilty_tester_lbrt_enable(bool enable)
{
    if(enable)
    {
        BTDIGITAL_BT_EM(BT_EM_ADDR_BASE + 0x66) |= (1<<12);
    }
    else
    {
        BTDIGITAL_BT_EM(BT_EM_ADDR_BASE + 0x66) &=~(1<<12);
    }
}

static bool lbrt_enable = true;
static bool lbrt_led_flag = FALSE;
static int reliabilty_tester_lbrt_active(void)
{
    int ret = 0;
    lbrt_enable = !lbrt_enable;
    TRACE(1,"lbrt_enable=%d",lbrt_enable);

    reliabilty_tester_lbrt_enable(lbrt_enable);

    if(lbrt_led_flag){
        //reliabilty_tester_tportclr(2);
        lbrt_led_flag = FALSE;
    }else{
        //reliabilty_tester_tportset(2);
        lbrt_led_flag = TRUE;
    }
    return ret;
}
#endif

static int reliabilty_tester_process(APP_MESSAGE_BODY *msg_body)
{
    reliabilty_tester_checker();
    reliabilty_tester_alive();
#if (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)) && defined(__LBRT_TEST__)
    reliabilty_tester_lbrt_active();
#endif
    return 0;
}

static int reliabilty_tester_calc(void)
{
    const int16_t audio_test_patten[] = {
        0,0,4234,4234,8396,8396,12414,12414,16220,16220,19748,19748,22938,22938,25736,25736,28094,28094,29970,29970,31334,31334,32162,32162,32440,32440,32162,32162,31334,31334,29970,29970,28094,28094,25736,25736,22938,22938,19748,19748,16220,16220,12414,12414,8396,8396,4234,4234,0,0,-4234,-4234,-8396,-8396,-12414,-12414,-16220,-16220,-19748,-19748,-22938,-22938,-25736,-25736,-28094,-28094,-29970,-29970,-31334,-31334,-32162,-32162,-32440,-32440,-32162,-32162,-31334,-31334,-29970,-29970,-28094,-28094,-25736,-25736,-22938,-22938,-19748,-19748,-16220,-16220,-12414,-12414,-8396,-8396,-4234,-4234
    };
    crc32_c(0, (unsigned char *)audio_test_patten,sizeof(audio_test_patten));
    return 0;
}

static int ram_test_times = 0;
static const uint32_t ram_test_pt[] =
{
    0xAAAAAAAA,
    0x55555555,
    0x12345678,
    0xA5A5A5A5,
    0x5A5A5A5A,
    0xFEFEFEFE,
    0xEFFEEFFE,
    0x00000000,
    0xFFFFFFFF,
    0x11111111,
};
static int reliabilty_tester_ram_checker(uint8_t *buf,uint32_t size)
{
    TRACE(0,"reliabilty_tester_ram_checker()");
    uint32_t *p = (uint32_t *)buf;
    uint32_t i,j=0;

    for(j=0;j<sizeof(ram_test_pt)/sizeof(ram_test_pt[0]);j++){
        p = (uint32_t *)buf;
        for (i=0; i<size/4; i++){
            *p = ram_test_pt[j];
            p++;
        }
        p = (uint32_t *)buf;
        for (i=0; i<size/4; i++){
            if(i % 1000 == 0)
            {
                TRACE(0,"sram addr %p,addr_val : 0x%x",p,*p);
            }
            if(*p != ram_test_pt[j]){
                TRACE(3,"[%s] error!", __func__);
                reliabilty_tester_tportset(10);
                //return 0;
            }
            p++;
        }
    }
    TRACE(0,"#### SRAM Test Pass ####");
    return 1;
}

#ifdef BT_SRAM_TEST
#define RAM_ADDR_STA 0xc0000000
#define RAM_ADDR_STOP 0xcfffffff
static void reliabilty_tester_bt_ram_checker_test()
{
    int i = 0;
    uint32_t *p = NULL;
    int RAM_WRITE_TIMES = (RAM_ADDR_STOP-RAM_ADDR_STA)/4;
    uint32_t ram_addr = RAM_ADDR_STA;

    if(ram_test_times%2 == 0)
    {
        p = (uint32_t *)ram_addr;
        for (i=0; i<RAM_WRITE_TIMES; i++){
            *p = 0x55aa55aa;
            p += 1;
        }

        p = (uint32_t *)ram_addr;
        for (i=0; i<RAM_WRITE_TIMES; i++){
            if(i % 5000 == 0)
            {
                //TRACE(0,"addr %p",p);
                //TRACE(0,"addr_val : 0x%x",*p);
            }

            if(*p != 0x55aa55aa){
                TRACE(0,"[%s] error! addr %p", __func__,p);
                TRACE(0,"addr_val : 0x%x",*p);
                reliabilty_tester_tportset(10);
            }
            p += 1;
        }
    }else{
        p = (uint32_t *)ram_addr;
        for (i=0; i<RAM_WRITE_TIMES; i++){
            *p = 0xaa55aa55;
            p += 1;
        }

        p = (uint32_t *)ram_addr;
        for (i=0; i<RAM_WRITE_TIMES; i++){
            if(i % 5000 == 0)
            {
                //TRACE(0,"addr %p",p);
                //TRACE(0,"addr_val : 0x%x",*p);
            }

            if(*p != 0xaa55aa55){
                TRACE(0,"[%s] error! addr %p", __func__,p);
                TRACE(0,"addr_val : 0x%x",*p);
                reliabilty_tester_tportset(10);
            }
            p += 1;
        }
    }
}
#endif

#ifdef RF_TEST
const uint8_t hci_cmd_nonsig_stop_test[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x02, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x04, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x0b, 0x00, 0x28, 0x02,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};

uint8_t hci_cmd_le_transmitter_test_v4[] =
{
    0x01, 0x7b, 0x20, 0x0A, 0x00, 0x27, 0x00, 0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x7f
};

const uint8_t hci_cmd_le_receiver_test_v4[] =
{
    0x01, 0x1d, 0x20, 0x01, 0x00
};

const uint8_t hci_cmd_le_test_end[] =
{
    0x01, 0x1f, 0x20, 0x00
};

uint8_t tx_pwr_ble_flag = 0;
void btdrv_enable_ble_tx(void)
{
    BT_DRV_TRACE(1,"%s\n", __func__);
    if(tx_pwr_ble_flag == 0)
    {
         hci_cmd_le_transmitter_test_v4[13] = 0x7F;
         btdrv_SendData(hci_cmd_le_transmitter_test_v4, sizeof(hci_cmd_le_transmitter_test_v4));
    }
    else if(tx_pwr_ble_flag == 1)
    {
        hci_cmd_le_transmitter_test_v4[13] = 0x7E;
        btdrv_SendData(hci_cmd_le_transmitter_test_v4, sizeof(hci_cmd_le_transmitter_test_v4));
    }
    else if(tx_pwr_ble_flag == 2)
    {
        hci_cmd_le_transmitter_test_v4[13] = 0x0;
        btdrv_SendData(hci_cmd_le_transmitter_test_v4, sizeof(hci_cmd_le_transmitter_test_v4));
    }
    else if(tx_pwr_ble_flag == 3)
    {
        hci_cmd_le_transmitter_test_v4[13] = 0xCE;
        btdrv_SendData(hci_cmd_le_transmitter_test_v4, sizeof(hci_cmd_le_transmitter_test_v4));
    }
    tx_pwr_ble_flag++;
    if(tx_pwr_ble_flag > 3)
    {
        tx_pwr_ble_flag = 0;
    }
    btdrv_delay(20);
}

void btdrv_enable_ble_rx(void)
{
    BT_DRV_TRACE(1,"%s\n", __func__);
    btdrv_SendData(hci_cmd_le_receiver_test_v4, sizeof(hci_cmd_le_receiver_test_v4));

    btdrv_delay(20);
}

void btdrv_enable_ble_end_test(void)
{
    BT_DRV_TRACE(1,"%s\n", __func__);
    btdrv_SendData(hci_cmd_le_test_end, sizeof(hci_cmd_le_test_end));

    btdrv_delay(20);
}

void btdrv_stop_nonsig_test(void)
{
    BT_DRV_TRACE(1,"%s\n", __func__);

    btdrv_SendData(hci_cmd_nonsig_stop_test, sizeof(hci_cmd_nonsig_stop_test));

    btdrv_delay(20);
}

static int ram_test_tx_rx_flag = 0;
static void reliability_test_rx_tx_check()
{
    TRACE(1,"reliability_test_rf_test wakeup");
    if(ram_test_tx_rx_flag == 0)
    {
        btdrv_hci_reset();
        btdrv_enable_nonsig_rx(1);
        btdrv_stop_nonsig_test();
    }else if(ram_test_tx_rx_flag == 1)
    {
        btdrv_hci_reset();
        btdrv_enable_nonsig_tx(1);
        btdrv_stop_nonsig_test();
    }else if(ram_test_tx_rx_flag == 2){
        btdrv_hci_reset();
    }else if(ram_test_tx_rx_flag == 3){
        btdrv_hci_reset();
        btdrv_enable_ble_rx();
        btdrv_enable_ble_end_test();
    }else if(ram_test_tx_rx_flag == 4){
        btdrv_hci_reset();
        btdrv_enable_ble_tx();
        btdrv_enable_ble_end_test();
    }else{
        btdrv_hci_reset();
    }
    btdrv_sleep_config(1);
    TRACE(1,"reliability_test_rf_test sleep");
}

#ifdef RF_TEST_LONG
static uint32_t stime = 0 ,etime = 0 ;
static void reliability_test_rf_test()
{
    if((etime-stime)/1000 >= 3000&& (etime-stime)/1000 <= 3150)
    {
        ram_test_tx_rx_flag = 0;
        bt_drv_reg_op_rx_gain_fix(0x80,0,0,1,0);//fix rxgain_idx to 0
        reliability_test_rx_tx_check();
        TRACE(1,"####reliability_test_rf_test rx %d",(etime-stime)/1000);
    }else if((etime-stime)/1000 >= 6000 && (etime-stime)/1000 <= 6150){
        ram_test_tx_rx_flag = 1;
        bt_drv_reg_op_rx_gain_fix(0x80,0,0,0,0);//disable fix rxgain_idx to 0
        reliability_test_rx_tx_check();
        TRACE(1,"####reliability_test_rf_test tx  %d",(etime-stime)/1000);
    }else if((etime-stime)/1000 >= 9000 && (etime-stime)/1000 <= 9150){
        ram_test_tx_rx_flag = 2;
        reliability_test_rx_tx_check();
        TRACE(1,"####reliability_test_rf_test pause %d",(etime-stime)/1000);
        stime = etime;
    }
}
#endif

#ifdef RF_TEST_ONCE
static void reliability_test_rf_test_once()
{
    ram_test_tx_rx_flag = 0;
    bt_drv_reg_op_rx_gain_fix(0x80,0,0,1,0);//fix rxgain_idx to 0
    reliability_test_rx_tx_check();
    TRACE(1,"####reliability_test_rf_test bt_rx");

    ram_test_tx_rx_flag = 1;
    bt_drv_reg_op_rx_gain_fix(0x80,0,0,0,0);//disable fix rxgain_idx to 0
    reliability_test_rx_tx_check();
    TRACE(1,"####reliability_test_rf_test bt_tx");

    ram_test_tx_rx_flag = 2;
    reliability_test_rx_tx_check();
    TRACE(1,"####reliability_test_rf_test bt_pause");

    ram_test_tx_rx_flag = 3;
    reliability_test_rx_tx_check();
    TRACE(1,"####reliability_test_rf_test ble_rx");

    ram_test_tx_rx_flag = 4;
    reliability_test_rx_tx_check();
    TRACE(1,"####reliability_test_rf_test ble_tx");

    ram_test_tx_rx_flag = 5;
    reliability_test_rx_tx_check();
    TRACE(1,"####reliability_test_rf_test ble_pause");
}
#endif
#endif

#ifdef I2S_TEST
//mcu i2s id and number config
#define MCU_I2S_ID          HAL_I2S_ID_0
#define MCU_I2S_TX_NO       HAL_AUDMA_I2S0_TX
#define MCU_I2S_RX_NO       HAL_AUDMA_I2S0_RX

#define I2S_FRAME_SIZE 64
#define I2S_FRAME_NUM 2
#define I2S_BUF_ALIGN __attribute__((aligned(0x100)))
static uint32_t I2S_BUF_ALIGN i2s_rx_buf[I2S_FRAME_NUM][I2S_FRAME_SIZE / 4];
static uint32_t I2S_BUF_ALIGN i2s_tx_buf[I2S_FRAME_NUM][I2S_FRAME_SIZE / 4];
static struct HAL_DMA_DESC_T i2s_rx_dma_desc[I2S_FRAME_NUM];
static struct HAL_DMA_DESC_T i2s_tx_dma_desc[I2S_FRAME_NUM];

static uint8_t i2s_start;
static uint8_t i2s_current_ch1;
static uint8_t i2s_current_ch2;

static int reliability_test_i2s_test(bool on);

static void reliabilty_i2sloop_timehandler(void const *param)
{
    reliability_test_i2s_test(false);
    i2s_start = 0;
}
osTimerId reliabilty_i2s_loop_timer = NULL;
osTimerDef (RELIABILTY_I2SLOOP_TIMER, reliabilty_i2sloop_timehandler);

static void i2s_tx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    static int cnt = 0;
    cnt++;
    if (cnt % 60 == 0) {
        TRACE(1,"%s: Start.", __func__);
    }
}

static void i2s_rx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    static int cnt = 0;
    cnt++;
    if (cnt % 60 == 0) {
        TRACE(1,"%s: Start.", __func__);
    }
}

static int reliability_test_i2s_test(bool on)
{
    int i;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    struct HAL_I2S_CONFIG_T i2s_cfg;
    int ret;
    //uint8_t *buf;
    if(on)
    {
        hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
        ret = hal_i2s_open(MCU_I2S_ID, AUD_STREAM_PLAYBACK, HAL_I2S_MODE_MASTER);
        ASSERT(ret == 0, "Failed to open i2s tx master");
        ret = hal_i2s_open(MCU_I2S_ID, AUD_STREAM_CAPTURE, HAL_I2S_MODE_MASTER);
        ASSERT(ret == 0, "Failed to open i2s rx master");

        memset(&i2s_cfg, 0, sizeof(i2s_cfg));
        i2s_cfg.use_dma = true;
        i2s_cfg.sync_start = true;
        i2s_cfg.chan_sep_buf = false;
        i2s_cfg.bits = 16;
        i2s_cfg.channel_num = 2;
        i2s_cfg.channel_map = (AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        i2s_cfg.sample_rate = AUD_SAMPRATE_192000;

        ret = hal_i2s_setup_stream(MCU_I2S_ID, AUD_STREAM_PLAYBACK, &i2s_cfg);
        ASSERT(ret == 0, "Failed to setup i2s tx stream");

        i2s_cfg.sync_start = false;
        ret = hal_i2s_setup_stream(MCU_I2S_ID, AUD_STREAM_CAPTURE, &i2s_cfg);
        ASSERT(ret == 0, "Failed to setup i2s rx stream");

        memset(&dma_cfg, 0, sizeof(dma_cfg));
        dma_cfg.dst = 0; //useless
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.dst_periph = MCU_I2S_TX_NO;
        dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.handler = i2s_tx_handler;
        dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
        //dma_cfg.src_periph = HAL_AUDMA_PERIPH_QTY; // useless
        dma_cfg.src_tsize = sizeof(i2s_tx_buf[0]) / 2;
        dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.try_burst = 1;
        dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
        dma_cfg.ch = hal_audma_get_chan(dma_cfg.dst_periph, HAL_DMA_HIGH_PRIO);
        i2s_current_ch1 = dma_cfg.ch;

        for (i = 0; i < I2S_FRAME_NUM; i++) {
                dma_cfg.src = (uint32_t)&i2s_tx_buf[i][0];
                ret = hal_audma_init_desc(&i2s_tx_dma_desc[i], &dma_cfg, &i2s_tx_dma_desc[(i + 1) % I2S_FRAME_NUM], (i + 1) % (I2S_FRAME_NUM / 2) == 0);
                ASSERT(ret == 0, "Failed to init dma desc for tx");
            }

        ret = hal_audma_sg_start(&i2s_tx_dma_desc[0], &dma_cfg);
        ASSERT(ret == 0, "Failed to start dma sg for tx");

        memset(&dma_cfg, 0, sizeof(dma_cfg));
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        //dma_cfg.dst_periph = HAL_AUDMA_PERIPH_QTY; // useless
        dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.handler = i2s_rx_handler;
        dma_cfg.src = 0; // useless
        dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.src_periph = MCU_I2S_RX_NO;
        dma_cfg.src_tsize = sizeof(i2s_rx_buf[0]) / 2;
        dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.try_burst = 1;
        dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
        dma_cfg.ch = hal_audma_get_chan(dma_cfg.src_periph, HAL_DMA_HIGH_PRIO);
        i2s_current_ch2 = dma_cfg.ch;

        for (i = 0; i < I2S_FRAME_NUM; i++) {
            dma_cfg.dst = (uint32_t)&i2s_rx_buf[i][0];
            ret = hal_audma_init_desc(&i2s_rx_dma_desc[i], &dma_cfg, &i2s_rx_dma_desc[(i + 1) % I2S_FRAME_NUM], (i + 1) % (I2S_FRAME_NUM / 2) == 0);
            ASSERT(ret == 0, "Failed to init dma desc for rx");
       }

        ret = hal_audma_sg_start(&i2s_rx_dma_desc[0], &dma_cfg);
        ASSERT(ret == 0, "Failed to start dma sg for rx")

        ret = hal_i2s_start_stream(MCU_I2S_ID, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "Failed to start i2s tx stream");

        ret = hal_i2s_start_stream(MCU_I2S_ID, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "Failed to start i2s rx stream");
        reliabilty_i2s_loop_timer = osTimerCreate (osTimer(RELIABILTY_I2SLOOP_TIMER), osTimerOnce, NULL);
        osTimerStart(reliabilty_i2s_loop_timer, 10000);
    }else{
        hal_i2s_stop_stream(MCU_I2S_ID, AUD_STREAM_PLAYBACK);
        hal_i2s_stop_stream(MCU_I2S_ID, AUD_STREAM_CAPTURE);
        hal_i2s_close(MCU_I2S_ID, AUD_STREAM_PLAYBACK);
        hal_i2s_close(MCU_I2S_ID, AUD_STREAM_CAPTURE);

        TRACE(0,"i2s_current_ch1=%d,i2s_current_ch2=%d",i2s_current_ch1,i2s_current_ch2);
        hal_dma_stop(i2s_current_ch1);
        hal_dma_free_chan(i2s_current_ch1);

        hal_dma_stop(i2s_current_ch2);
        hal_dma_free_chan(i2s_current_ch2);
        osTimerStop(reliabilty_i2s_loop_timer);
    }
    return ret;
}

void reliability_test_i2s_test_loop()
{
    i2s_start = 1;
    TRACE(0,"######test_i2s_test_loop start#######");
    reliability_test_i2s_test(true);
    while(1)
    {
        asm volatile("nop; nop; nop; nop;");
        if(i2s_start == 0)
        {
            TRACE(0,"######test_i2s_test_loop end#######");
            break;
        }
    }
}
#endif

#ifdef TDM_TEST
#define TDM_TEST_SAMPLE_RATE                AUD_SAMPRATE_16000
#define TDM_TEST_I2S_1_SAMPLE_RATE          TDM_TEST_SAMPLE_RATE

#define TDM_TEST_FRAME_NUM                  4
#define TDM_TEST_FRAME_SIZE                 512

static uint32_t TDM_BUF_ALIGN tdm1_tx_buf[TDM_TEST_FRAME_NUM][TDM_TEST_FRAME_SIZE/4];
static uint32_t TDM_BUF_ALIGN tdm1_rx_buf[TDM_TEST_FRAME_NUM][TDM_TEST_FRAME_SIZE/4];

static struct HAL_DMA_DESC_T tdm1_rx_dma_desc[TDM_TEST_FRAME_NUM];
static struct HAL_DMA_DESC_T tdm1_tx_dma_desc[TDM_TEST_FRAME_NUM];

static uint8_t tdm_start;
static uint8_t tdm_current_ch1;
static uint8_t tdm_current_ch2;

static int reliability_test_tdm_test(bool on);
static void reliabilty_tdmloop_timehandler(void const *param)
{
    reliability_test_tdm_test(false);
    tdm_start = 0;
}
osTimerId reliabilty_tdm_loop_timer = NULL;
osTimerDef (RELIABILTY_TDMLOOP_TIMER, reliabilty_tdmloop_timehandler);

static void tdm1_tx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    TRACE(1,"%s: Start.", __func__);
}

static void tdm1_rx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    TRACE(1,"%s: Start.", __func__);
}

static int reliability_test_tdm_test(bool on)
{
    int i;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    struct HAL_TDM_CONFIG_T tdm_cfg;
    int ret;

    if(on)
    {
        hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);
        ret = hal_tdm_open(HAL_I2S_ID_1, AUD_STREAM_PLAYBACK, HAL_I2S_MODE_MASTER);
        ASSERT(ret == 0, "Failed to open tdm tx master");

        ret = hal_tdm_open(HAL_I2S_ID_1, AUD_STREAM_CAPTURE, HAL_I2S_MODE_MASTER);
        ASSERT(ret == 0, "Failed to open tdm rx master");
        memset(&tdm_cfg, 0, sizeof(tdm_cfg));
        tdm_cfg.mode = HAL_TDM_MODE_FS_ASSERTED_AT_FIRST;
        tdm_cfg.edge = HAL_TDM_FS_EDGE_POSEDGE;
        tdm_cfg.cycles = HAL_TDM_CYCLES_128;
        tdm_cfg.fs_cycles = HAL_TDM_FS_CYCLES_16;
        tdm_cfg.slot_cycles = HAL_TDM_SLOT_CYCLES_16;
        tdm_cfg.bits = (AUD_BITS_T)32;
        tdm_cfg.channel_num = (AUD_CHANNEL_NUM_T)4;
        tdm_cfg.data_offset = 0;

        TRACE(1,"%s: call hal_tdm_setup_stream .", __func__);
        ret = hal_tdm_setup_stream(HAL_I2S_ID_1, AUD_STREAM_PLAYBACK, (uint32_t)TDM_TEST_I2S_1_SAMPLE_RATE, &tdm_cfg);
        ASSERT(ret == 0, "Failed to setup tdm tx stream");

        ret = hal_tdm_setup_stream(HAL_I2S_ID_1, AUD_STREAM_CAPTURE, (uint32_t)TDM_TEST_I2S_1_SAMPLE_RATE, &tdm_cfg);
        ASSERT(ret == 0, "Failed to setup tdm rx stream");

        memset(&dma_cfg, 0, sizeof(dma_cfg));
        dma_cfg.dst = 0; //useless
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.dst_periph = HAL_AUDMA_I2S1_TX;
        dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.handler = tdm1_tx_handler;
        dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
        //dma_cfg.src_periph = HAL_AUDMA_PERIPH_QTY; // useless
        dma_cfg.src_tsize = sizeof(tdm1_tx_buf[0]) / 2;
        dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.try_burst = 1;
        dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
        dma_cfg.ch = hal_audma_get_chan(dma_cfg.dst_periph, HAL_DMA_HIGH_PRIO);
        tdm_current_ch1 = dma_cfg.ch;

        for (i = 0; i < TDM_TEST_FRAME_NUM; i++) {
            dma_cfg.src = (uint32_t)&tdm1_tx_buf[i][0];
            ret = hal_audma_init_desc(&tdm1_tx_dma_desc[i], &dma_cfg, &tdm1_tx_dma_desc[(i + 1) % TDM_TEST_FRAME_NUM], (i + 1) % (TDM_TEST_FRAME_NUM / 2) == 0);
            ASSERT(ret == 0, "Failed to init dma desc for tx");
        }

        ret = hal_audma_sg_start(&tdm1_tx_dma_desc[0], &dma_cfg);
        ASSERT(ret == 0, "Failed to start dma sg for tx");

        memset(&dma_cfg, 0, sizeof(dma_cfg));
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        //dma_cfg.dst_periph = HAL_AUDMA_PERIPH_QTY; // useless
        dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.handler = tdm1_rx_handler;
        dma_cfg.src = 0; // useless
        dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.src_periph = HAL_AUDMA_I2S1_RX;
        dma_cfg.src_tsize = sizeof(tdm1_rx_buf[0]) / 2;
        dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
        dma_cfg.try_burst = 1;
        dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
        dma_cfg.ch = hal_audma_get_chan(dma_cfg.src_periph, HAL_DMA_HIGH_PRIO);
        tdm_current_ch2 = dma_cfg.ch;

        for (i = 0; i < TDM_TEST_FRAME_NUM; i++) {
            dma_cfg.dst = (uint32_t)&tdm1_rx_buf[i][0];
            ret = hal_audma_init_desc(&tdm1_rx_dma_desc[i], &dma_cfg, &tdm1_rx_dma_desc[(i + 1) % TDM_TEST_FRAME_NUM], (i + 1) % (TDM_TEST_FRAME_NUM / 2) == 0);
            ASSERT(ret == 0, "Failed to init dma desc for rx");
        }

        ret = hal_audma_sg_start(&tdm1_rx_dma_desc[0], &dma_cfg);
        ASSERT(ret == 0, "Failed to start dma sg for rx");

        ret = hal_tdm_start_stream(HAL_I2S_ID_1, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "Failed to start tdm tx stream");

        ret = hal_tdm_start_stream(HAL_I2S_ID_1, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "Failed to start tdm rx stream");
        reliabilty_tdm_loop_timer = osTimerCreate (osTimer(RELIABILTY_TDMLOOP_TIMER), osTimerOnce, NULL);
        osTimerStart(reliabilty_tdm_loop_timer, 10000);
    }else{
        hal_tdm_stop_stream(HAL_I2S_ID_1, AUD_STREAM_PLAYBACK);
        hal_tdm_stop_stream(HAL_I2S_ID_1, AUD_STREAM_CAPTURE);
        hal_tdm_close(HAL_I2S_ID_1, AUD_STREAM_PLAYBACK);
        hal_tdm_close(HAL_I2S_ID_1, AUD_STREAM_CAPTURE);

        TRACE(0,"tdm_current_ch1=%d,tdm_current_ch2=%d",tdm_current_ch1,tdm_current_ch2);
        hal_dma_stop(tdm_current_ch1);
        hal_dma_free_chan(tdm_current_ch1);

        hal_dma_stop(tdm_current_ch2);
        hal_dma_free_chan(tdm_current_ch2);
        osTimerStop(reliabilty_tdm_loop_timer);
    }
    return ret;
}

void reliability_test_tdm_test_loop()
{
    tdm_start = 1;
    TRACE(0,"######test_tdm_test_loop start#######");
    reliability_test_tdm_test(true);
    while(1)
    {
        asm volatile("nop; nop; nop; nop;");
        if(tdm_start == 0)
        {
            TRACE(0,"######test_tdm_test_loop end#######");
            break;
        }
    }
}
#endif

#ifdef GPADC_TEST
// #define GPADC_TEST_MODE                 HAL_GPADC_ATP_60MS
#define GPADC_TEST_MODE                 HAL_GPADC_ATP_ONESHOT

POSSIBLY_UNUSED static void gpadc_ch0_irq_handler(uint16_t irq_val, HAL_GPADC_MV_T volt)
{

}

POSSIBLY_UNUSED static void gpadc_ch1_irq_handler(uint16_t irq_val, HAL_GPADC_MV_T volt)
{

}

static void reliability_test_gpadc_test()
{
    int ret = 0;
    TRACE(0,"#######gpadc0 open############");
    ret = hal_gpadc_open(HAL_GPADC_CHAN_0, GPADC_TEST_MODE, gpadc_ch0_irq_handler);
    ASSERT(0 == ret, "gpadc ch0 init fail, ret=%d", ret);

    TRACE(0,"#######gpadc1 open############");
    ret = hal_gpadc_open(HAL_GPADC_CHAN_BATTERY, GPADC_TEST_MODE, gpadc_ch1_irq_handler);
    ASSERT(0 == ret, "gpadc ch1 init fail, ret=%d", ret);
}
#endif

#ifdef GPIO_TEST
void gpio_loop_test()
{
    for(uint8_t i=0;i<100;i++)
    {
        TRACE(0,"gpio_loop_test,loop is %d",i+1);
        for (uint8_t j=0;j<sizeof(reliabilty_tester_pinmux_tport)/sizeof(struct HAL_IOMUX_PIN_FUNCTION_MAP);j++){
            //TRACE(0,"#########j=%d#######",j);
            reliabilty_tester_tportset(j);
            osDelay(2);
            reliabilty_tester_tportclr(j);
            osDelay(2);
        }
    }
}
#endif

int reliabilty_tester_loop(void)
{
    int nRet = 0;
    //struct nvrecord_env_t *nvrecord_env;
    uint8_t *ram_test_buf = NULL;
    uint32_t ram_test_buf_size = 0;
    const struct HAL_NORFLASH_CONFIG_T *norflash_cfg = NULL;
    TRACE(0,"reliabilty_tester");

    reliabilty_tester_uart_init();
    //nRet = app_wdt_open(15);
    // ASSERT(nRet == 0, "%s: app_wdt_open() fail! nRet:%d", __func__, nRet);

    app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_208M);
    TRACE(1,"sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));
    list_init();
    app_os_init();
    app_battery_open();
    app_pwl_open();
    app_set_threadhandle(APP_MODULE_OHTER, reliabilty_tester_process);
    reliabilty_tester_timer = osTimerCreate (osTimer(RELIABILTY_TESTER_TIMER), osTimerPeriodic, NULL);
    osTimerStart(reliabilty_tester_timer, 1000);

    af_open();
    app_audio_open();
    app_audio_manager_open();
    app_overlay_open();

//    reliabilty_tester_checker();

    audio_player_play_prompt(AUD_ID_POWER_ON, 0);
    osDelay(3000);

    btdrv_start_bt();

    btdrv_hciopen();
    bt_drv_check_calib();

    btdrv_sleep_config(1);
#ifdef SENSOR_HUB_TEST
    TRACE(0,"#######SENSOR_HUB OPEN#######");
    sensor_hub_test();
#endif

#ifdef DSP_M55_TEST
        dsp_m55_test();
#endif

#ifdef DSP_HIFI4_TEST
        dsp_hifi4_test();
#endif

#ifdef GPADC_TEST
        reliability_test_gpadc_test();
#endif

    //reliabilty_tester_audioloop(true, APP_SYSFREQ_52M);

    ram_test_buf_size = syspool_free_size();
    syspool_get_buff(&ram_test_buf, ram_test_buf_size);
    //TRACE(2,"ram test buf:%08x, size:%d", ram_test_buf, ram_test_buf_size);

    uint32_t total_size;
    int total_check_num;
    norflash_get_total_size(HAL_FLASH_ID_0,&total_size);
    flash_load_testinfo_addr = total_size - FLASH_TEST_SEC_OPERATION_SIZE;
    TRACE(2,"total_size %x   flash_load_testinfo_addr %x",total_size,flash_load_testinfo_addr);
    reliabilty_tester_flash_load_testinfo(&reliabilty_testinfo);
#ifdef RF_TEST_LONG
    stime = __TICKS_TO_MS(hal_sys_timer_get());
#endif
    while(1){
        if(reliabilty_testinfo.flash_write_tester_count < 70000){
            TRACE(0,"$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$");
            TRACE(0,"$$$$$$$$$$ Now CHIP AGING TEST LOOP IS %d $$$$$$$$$$$$$$",ram_test_times);
            TRACE(0,"$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$");

#ifdef TDM_TEST
            reliability_test_tdm_test_loop();
#endif

#ifdef I2S_TEST
            reliability_test_i2s_test_loop();
#endif
            reliabilty_tester_audio();
            reliabilty_tester_ram_checker(ram_test_buf, ram_test_buf_size);
            reliabilty_tester_calc();
#ifdef RF_TEST_LONG
            etime = __TICKS_TO_MS(hal_sys_timer_get());
            reliability_test_rf_test();
#endif
#ifdef RF_TEST_ONCE
            reliability_test_rf_test_once();
#endif

#ifdef BT_SRAM_TEST
            reliabilty_tester_bt_ram_checker_test();
#endif
            ram_test_times++;
            TRACE(1,"ram_test_times %d",ram_test_times);

            norflash_cfg =hal_norflash_get_init_config();
            TRACE(0,"######norflash freq X%d########",norflash_cfg->speed/13000000);
            if(reliabilty_testinfo.flash_write_tester_count%50 == 0){
                reliabilty_tester_flash_save_testinfo(&reliabilty_testinfo);
                TRACE(1,"flash_write_tester_count:%d",reliabilty_testinfo.flash_write_tester_count);
            }
            reliabilty_tester_flash_write_vs_gpio_adjust();
            osDelay(5000);
            TRACE(3,"flash_write_start %x flash_load_testinfo_addr%x  %d",flash_write_start,flash_load_testinfo_addr,sizeof(flash_write_buffer)/sizeof(uint32_t));

            for(uint32_t i = flash_write_start; i < flash_load_testinfo_addr; i += FLASH_TEST_SEC_OPERATION_SIZE){
                total_check_num = memcmp32((uint32_t*)( i | FLASH_BASE), (uint32_t*)flash_write_buffer, sizeof(flash_write_buffer)/sizeof(uint32_t));
                if(total_check_num != 0){
                    TRACE(0,"reliabilty_tester_loop flash_write_error !!");
                    reliabilty_tester_tportset(1);
                }
            }
            TRACE(1,"flash_write_tester_count %d",reliabilty_testinfo.flash_write_tester_count);
            reliabilty_testinfo.flash_write_tester_count++;
            reliability_test_flash_suspend_resume_test();
#ifdef GPIO_TEST
            gpio_loop_test();
#endif
        }
        else{
            reliabilty_tester_tportset(0);
            osDelay(500);
            reliabilty_tester_tportclr(0);
            osDelay(500);
        }
    }
    return nRet;
}


int tgt_hardware_setup(void)
{
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)cfg_hw_pinmux_pwl, sizeof(cfg_hw_pinmux_pwl)/sizeof(struct HAL_IOMUX_PIN_FUNCTION_MAP));
    return 0;
}

extern "C" int system_shutdown(void)
{
    return 0;
}

extern "C" int system_reset(void)
{
    return 0;
}


int main(void)
{
    int ret;
    uint32_t bootmode = hal_sw_bootmode_get();

    tgt_hardware_setup();

    hal_sys_timer_open();
    hwtimer_init();

    hal_dma_set_delay_func((HAL_DMA_DELAY_FUNC)osDelay);
    hal_audma_open();
    hal_gpdma_open();


#if defined( DEBUG)
#if (DEBUG_PORT == 0)
    #error "HAL_TRACE_TRANSPORT_USB NOT SUPPORT"
#elif (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
#ifdef __FACTORY_MODE_SUPPORT__
    if (!(bootmode & HAL_SW_BOOTMODE_FACTORY))
#endif
    {
        hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
    }
#elif (DEBUG_PORT == 2)
#ifdef __FACTORY_MODE_SUPPORT__
    if (!(bootmode & HAL_SW_BOOTMODE_FACTORY))
#endif
    {
        hal_iomux_set_analog_i2c();
    }
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);

#endif
#endif

    //hal_iomux_set_analog_i2c();

    reliabilty_tester_tportopen();

    hal_iomux_ispi_access_init();

    ret = hal_analogif_open();
    if (ret)
        TRACE(0,"hal_analogif_open failed \n");

    pmu_open();

    analog_open();

    hal_cmu_simu_init();

    reliabilty_tester_loop();

    pmu_shutdown();

    return 0;
}

