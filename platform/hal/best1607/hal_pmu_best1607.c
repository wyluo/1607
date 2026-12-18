/***************************************************************************
 *
 * Copyright 2022-2025 BES.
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
#include CHIP_SPECIFIC_HDR(reg_aonpmu)
#include CHIP_SPECIFIC_HDR(hal_pmu)
#include "cmsis.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "partition_ARMCM.h"
#include "pmu.h"
#include "string.h"

static struct AONPMU_T * const aonpmu = (struct AONPMU_T *)AON_PMU_BASE;

__STATIC_FORCEINLINE int hal_pmu_efuse_busy(void)
{
    return (GET_BITFIELD(aonpmu->EFUSE_FSM, AON_PMU_EFUSE_FSM) != 0);
}

POSSIBLY_UNUSED
__STATIC_FORCEINLINE int hal_pmu_efuse_wait_busy(uint32_t tick)
{
    uint32_t start;

    if (hal_pmu_efuse_busy()) {
        start = hal_sys_timer_get();
        while (hal_pmu_efuse_busy() && hal_sys_timer_get() - start < tick) {}
        if (hal_pmu_efuse_busy()) {
            return 1;
        }
    }

    return 0;
}

int BOOT_TEXT_SRAM_LOC hal_pmu_get_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short *efuse)
{
    int ret = 0;
    uint32_t reg_val = 0;
    uint32_t value = 0;
    unsigned short tmp[2];

#ifdef NO_ISPI
    *efuse = 0;
    return 0;
#endif

    uint32_t lock = TZ_aon_reg_secure_set();

    // Enable CLK_EN
    reg_val = AON_PMU_REG_EFUSE_CLK_EN;
    aonpmu->EFUSE_CTRL = reg_val;

    // Enable TURN_ON
    reg_val |= AON_PMU_REG_EFUSE_TURN_ON;
    aonpmu->EFUSE_CTRL = reg_val;

    // Write Address
#ifdef PMU_EFUSE_NO_REDUNDANCY
    reg_val = SET_BITFIELD(reg_val, AON_PMU_REG_EFUSE_ADDRESS, (page / 2 << 5));
#else
    reg_val = SET_BITFIELD(reg_val, AON_PMU_REG_EFUSE_ADDRESS, (page << 5));
#endif
    aonpmu->EFUSE_CTRL = reg_val;

    TZ_aon_reg_secure_clear(lock);

    hal_sys_timer_delay_us(100);

    lock = TZ_aon_reg_secure_set();

    // Set Strobe Trigger = 1
    reg_val |= AON_PMU_REG_EFUSE_STROBE_TRIGGER;
    aonpmu->EFUSE_CTRL = reg_val;
    hal_sys_timer_delay_us(5);

    // set Strobe Trigger = 0
    reg_val &= ~AON_PMU_REG_EFUSE_STROBE_TRIGGER;
    aonpmu->EFUSE_CTRL = reg_val;

    TZ_aon_reg_secure_clear(lock);

#ifdef ROM_BUILD
    // XTAL clock is divided by 4 by h/w default
    // So the efuse clock will be 6M when reading the first efuse page in ROM with 24M XTAL
    // Note that timer will be slowed down by 4 times as well for the first efuse read
    // TODO: Also change to 2us in ROM
    hal_sys_timer_delay_us(3);
#else
    hal_sys_timer_delay_us(2);
#endif

    // Read Efuse
    value = aonpmu->EFUSE_DATA;
    tmp[0] = (unsigned short)value;
    tmp[1] = (unsigned short)(value >> 16);

#ifdef PMU_EFUSE_NO_REDUNDANCY
    *efuse = tmp[page % 2];
#else
    *efuse = (tmp[0] | tmp[1]); //redundancy
#endif

    // Disable TURN_ON
    reg_val &= ~(AON_PMU_REG_EFUSE_TURN_ON | AON_PMU_REG_EFUSE_ADDRESS_MASK);
    aonpmu->EFUSE_CTRL = reg_val;
    hal_sys_timer_delay_us(30);

    // Disable CLK_EN
    aonpmu->EFUSE_CTRL = 0;

    return ret;
}

void hal_pmu_sleep_enable(unsigned char enable)
{
    if (enable) {
        aonpmu->SLEEP_CFG |= AON_PMU_SLEEP_ALLOW;
    } else {
        aonpmu->SLEEP_CFG &= ~AON_PMU_SLEEP_ALLOW;
    }
}
// void pmu_itn_sleep_en(unsigned char sleep_en) __attribute__((alias("hal_pmu_sleep_enable")));

int hal_pmu_get_efuse_auto(enum PMU_EFUSE_PAGE_T page, unsigned short *efuse)
{
    uint32_t time;
    uint32_t timeout;

    aonpmu->EFUSE_AUTO_READ = (aonpmu->EFUSE_AUTO_READ &
        ~(AON_PMU_REG_BASE_ADDR_MASK | AON_PMU_REG_ADDR_INC_MASK)) |
        AON_PMU_REG_BASE_ADDR(page) | AON_PMU_REG_ADDR_INC(1) |
        AON_PMU_REG_EFUSE_AUTO_READ;

    time = hal_fast_sys_timer_get();
    timeout = US_TO_FAST_TICKS(100);
    while (aonpmu->EFUSE_AUTO_READ & AON_PMU_REG_EFUSE_AUTO_READ) {
        if (hal_fast_sys_timer_get() - time >= timeout) {
            break;
        }
    }

    if (aonpmu->EFUSE_AUTO_READ & AON_PMU_REG_EFUSE_AUTO_READ) {
        *efuse = 0;
        aonpmu->EFUSE_AUTO_READ &= ~(AON_PMU_REG_EFUSE_AUTO_READ | AON_PMU_REG_BASE_ADDR_MASK | AON_PMU_REG_ADDR_INC_MASK);
        return 2;
    }

    *efuse = aonpmu->AUTO_ADDR_DATA[0];
    return 0;
}

int hal_pmu_get_multi_efuse_auto(enum PMU_EFUSE_PAGE_T page, unsigned short *efuse, unsigned int cnt)
{
    uint32_t time;
    uint32_t timeout;
    uint32_t i;
    uint32_t val;

    if (cnt == 0 || cnt > 16) {
        return 1;
    }

    aonpmu->EFUSE_AUTO_READ = (aonpmu->EFUSE_AUTO_READ &
        ~(AON_PMU_REG_BASE_ADDR_MASK | AON_PMU_REG_ADDR_INC_MASK)) |
        AON_PMU_REG_BASE_ADDR(page) | AON_PMU_REG_ADDR_INC(cnt) |
        AON_PMU_REG_EFUSE_AUTO_READ;

    time = hal_fast_sys_timer_get();
    timeout = US_TO_FAST_TICKS(100) * cnt;
    while (aonpmu->EFUSE_AUTO_READ & AON_PMU_REG_EFUSE_AUTO_READ) {
        if (hal_fast_sys_timer_get() - time >= timeout) {
            break;
        }
    }

    if (aonpmu->EFUSE_AUTO_READ & AON_PMU_REG_EFUSE_AUTO_READ) {
        memset(efuse, 0, 2 * cnt);
        aonpmu->EFUSE_AUTO_READ &= ~(AON_PMU_REG_EFUSE_AUTO_READ | AON_PMU_REG_BASE_ADDR_MASK | AON_PMU_REG_ADDR_INC_MASK);
        return 2;
    }

    for (i = 0; i < cnt;) {
        val = aonpmu->AUTO_ADDR_DATA[i / 2];
        efuse[i++] = val & 0xFFFF;
        if (i < cnt) {
            efuse[i++] = (val >> 16) & 0xFFFF;
        }
    }
    return 0;
}

void hal_pmu_set_model_id(unsigned int id)
{
    aonpmu->MODEL_ID = id;
}

void hal_pmu_set_device_id(unsigned int id)
{
    aonpmu->DEVICE_ID = id;
}

BOOT_TEXT_FLASH_LOC
void hal_pmu_security_cache_enable(void)
{
    aonpmu->EFUSE_AUTO_READ = (aonpmu->EFUSE_AUTO_READ & ~AON_PMU_REG_EFUSE_AUTO_READ) |
        AON_PMU_CRYPTO_EFUSE_CACHE_EN;
}

void hal_pmu_security_cache_disable(void)
{
    aonpmu->EFUSE_AUTO_READ = (aonpmu->EFUSE_AUTO_READ & ~(AON_PMU_REG_EFUSE_AUTO_READ |
        AON_PMU_CRYPTO_EFUSE_CACHE_EN));
}

void hal_pmu_root_key_enable(void)
{
    aonpmu->ROOT_KEY_MODE = AON_PMU_CFG_DEVICE_ROOT_KEY_MODE | AON_PMU_CFG_FLASH_ROOT_KEY_MODE;
}
