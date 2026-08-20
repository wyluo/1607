/***************************************************************************
 *
 * Copyright 2024-2024 BES.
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
#ifndef CHIP_SUBSYS_SENS

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(capsensor_driver)
#include CHIP_SPECIFIC_HDR(capsensor_spi)
#include "analog.h"
#include "pmu.h"
#include "touch_wear_core.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "tgt_hardware_capsensor.h"
#include CHIP_SPECIFIC_HDR(extanalog)
#include "capsensor_driver.h"

static const EXT_ANA_IF_T *capsensor_curr_driver = NULL;

static void capsensor_ext_driver_init(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    switch (pmu_type) {

        case PMU_CHIP_TYPE_1809:
            capsensor_curr_driver = &analog1809_driver;
            break;

        default:
            capsensor_curr_driver = NULL;
            break;
    }
}

void capsensor_driver_init(void)
{
    capsensor_ext_driver_init();
    if (capsensor_curr_driver != NULL) {
        capsensor_curr_driver->capsensor_open();
    }
}

/***************************************************************************
 * @brief capsensor baseline and sar init control function
 *
 ***************************************************************************/
void capsensor_sar_baseline_init(void)
{
}

uint8_t capsensor_ch_num_get(void)
{
    return CAP_CHNUM;
}

uint8_t capsensor_conversion_num_get(void)
{
    return CAP_REPNUM;
}

uint16_t capsensor_samp_fs_get(void)
{
    return CAP_SAMP_FS;
}

uint8_t capsensor_ch_map_get(void)
{
    return (CAP_CH1 | CAP_CH2 | CAP_CH3);
}

void capsensor_gpio_init(void)
{
#ifdef CAP_CHNL_BONDING_WITH_GPIO
    uint8_t cap_ch_map = capsensor_ch_map_get();

    if(cap_ch_map & CAP_CH0) {
        hal_iomux_set_analog_io(HAL_IOMUX_PIN_P3_4);
    }
    if(cap_ch_map & CAP_CH1) {
        hal_iomux_set_analog_io(HAL_IOMUX_PIN_P3_6);
    }
    if(cap_ch_map & CAP_CH2) {
        hal_iomux_set_analog_io(HAL_IOMUX_PIN_P3_7);
    }
    if(cap_ch_map & CAP_CH3) {
        hal_iomux_set_analog_io(HAL_IOMUX_PIN_P5_4);
    }
    if(cap_ch_map & CAP_CH4) {
        hal_iomux_set_analog_io(HAL_IOMUX_PIN_P9_0);
    }
    if(cap_ch_map & CAP_CH5) {
        hal_iomux_set_analog_io(HAL_IOMUX_PIN_P1_5);
    }
    if(cap_ch_map & CAP_CH6) {
        hal_iomux_set_analog_io(HAL_IOMUX_PIN_P9_3);
    }
#endif
}

/***************************************************************************
 * @brief suspend capsensor functions.
 *
 ***************************************************************************/
void capsensor_suspend(void)
{
    uint32_t lock;

    if (capsensor_curr_driver != NULL) {
        lock = int_lock();
        capsensor_fp_mode_set_mask();
        capsensor_curr_driver->capsensor_clk_gate_on();
        int_unlock(lock);
    }
}

/***************************************************************************
 * @brief start capsensor functions.
 *
 ***************************************************************************/
void capsensor_resume(void)
{
    uint32_t lock;

    if (capsensor_curr_driver != NULL) {
        lock = int_lock();
        capsensor_curr_driver->capsensor_clk_gate_off();
        capsensor_fp_mode_clear_irq();
        capsensor_fp_mode_clr_mask();
        int_unlock(lock);
    }
}

void capsensor_close(void)
{
    if (capsensor_curr_driver != NULL) {
        capsensor_curr_driver->capsensor_reset_set();
    }
}

void capsensor_open(void)
{
    if (capsensor_curr_driver != NULL) {
        capsensor_curr_driver->capsensor_reset_clear();
        capsensor_curr_driver->capsensor_open();
        capsensor_drv_start();
    }
}

void capsensor_sens2mcu_irq_set(void)
{
}

#endif
