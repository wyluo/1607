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
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "mem_test_app.h"
#include "crc_c.h"

void mem_test_entry(void);

void mem_test_dummy_app(void)
{
    uint32_t tick = 0;

    hal_cmu_simu_set_val(0x900D8888);

    do {
        *(volatile uint32_t *)MEM_BOOT_TICK_ADDR = tick++;
        TRACE(1, "DUMMY APP: tick=%d", tick);
        hal_sys_timer_delay(MS_TO_TICKS(100));
    } while (1);
}

uint32_t mem_test_calc_code_crc(uint32_t code_addr, uint32_t code_size)
{
    uint32_t code_new_crc;

    code_new_crc = crc32_c(0, (const unsigned char *)code_addr, code_size);
    return code_new_crc;
}

#ifdef MTEST_BOOT_BIN
void mem_test_boot_entry(void)
{
    uint32_t cmd, addr;
    struct MDEV_BOOT_INFO_T *info = (struct MDEV_BOOT_INFO_T *)MEM_BOOT_CMD_ADDR;
    mtest_app_entry_t entry = NULL;

    hal_iomux_set_analog_i2c();
    hal_iomux_set_spi_slave();
    hal_cmu_simu_pass();
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_104M);
    hal_sys_timer_delay(MS_TO_TICKS(1));

    info->cmd = MEM_BOOT_CMD_DUMMY;
    while (1) {
        cmd = info->cmd;
        if (cmd == MDEV_RUN_ADDR) {
            addr = info->addr;
            entry = (mtest_app_entry_t)(addr|1);
        }
        else if (cmd == MDEV_RUN_TEST) {
            entry = (mtest_app_entry_t)mem_test_dummy_app;
        } else if (cmd == MDEV_RUN_BOOT) {
            int crc_check = MEM_BOOT_CRC_CHECK;
            if (crc_check) {
                info->arg[3] = mem_test_calc_code_crc(info->arg[0], info->arg[1]);
                if (info->arg[3] != info->arg[2]) {
                    //TODO: do something for crc error ?
                }
            }
            addr = *(volatile uint32_t *)(info->addr);
            entry = (mtest_app_entry_t) (addr|1);
        }
        if (entry) {
            entry();
        }
        hal_sys_timer_delay(MS_TO_TICKS(5));
    }
}
#endif

#ifdef MTEST_APP_BIN
void mem_test_app_entry(void)
{
    mem_test_entry();
}
#endif

