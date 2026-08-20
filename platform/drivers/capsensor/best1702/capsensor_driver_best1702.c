/***************************************************************************
*
* Copyright 2015-2025 BES.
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

#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "pmu.h"
#include "tgt_hardware_capsensor.h"
#include "capsensor_best1810p.h"
#include "capsensor_best1813.h"
#include "analog_best1813.h"

void capsensor_setup_cfg(struct CAPSENSOR_CFG_T * cap_cfg)
{
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        capsensor_1810p_setup_cfg(cap_cfg);
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        capsensor_1813_setup_cfg(cap_cfg);
    }
}

int capsensor_get_raw_data(struct capsensor_sample_data *sample, int num)
{
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        int result = capsensor_1810p_get_raw_data(sample, num);
        return result;
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        int result = capsensor_1813_get_raw_data(sample, num);
        return result;
    }
    return 0;
}

void capsensor_fp_mode_set_mask(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        capsensor_1810p_fp_mode_set_mask();
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        capsensor_1813_fp_mode_set_mask();
    }
}

void capsensor_fp_mode_clr_mask(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        capsensor_1810p_fp_mode_clr_mask();
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        capsensor_1813_fp_mode_clr_mask();
    }
}

void capsensor_fp_mode_clear_irq(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1810P) {
        capsensor_1810p_fp_mode_clear_irq();
    } else if (pmu_type == PMU_CHIP_TYPE_1813) {
        capsensor_1813_fp_mode_clear_irq();
    }
}

void capsensor_sens2mcu_irq_set(void)
{

}

void capsensor_driver_init(void)
{

}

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
    return (CAP_CH0 | CAP_CH1 | CAP_CH2 | CAP_CH3 | CAP_CH4 | CAP_CH5 | CAP_CH6);
}

void capsensor_gpio_init(void)
{
#ifdef CAP_CHNL_BONDING_WITH_GPIO
#endif
}

void capsensor_suspend(void)
{
    uint32_t lock;

    lock = int_lock();
    capsensor_fp_mode_set_mask();
    int_unlock(lock);
}

void capsensor_resume(void)
{
    uint32_t lock;

    lock = int_lock();
    capsensor_fp_mode_clear_irq();
    capsensor_fp_mode_clr_mask();
    int_unlock(lock);
}

void capsensor_close(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1813) {
        analog_1813_capsensor_reset_set();
    }
}

void capsensor_open(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1813) {
        analog_1813_capsensor_reset_clear();
    }
    capsensor_drv_start();
}
