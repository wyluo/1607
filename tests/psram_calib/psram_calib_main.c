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
#include "plat_addr_map.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_dma.h"
#include "hal_key.h"
#include "hal_analogif.h"
#include "hal_sleep.h"
#include "hal_chipid.h"
#include "hal_iomux.h"
#include "cmsis.h"
#include "main_entry.h"
#include "pmu.h"
#include "analog.h"
#include "string.h"
#include "hwtimer_list.h"
#include "hal_psramip.h"
#include "hal_psram.h"

//#define LOW_WRITE_HIGH_READ 1
//#define HIGH_WRITE_LOW_READ 1

#define LOG(str, ...)           TRACE(0, str, ##__VA_ARGS__)
#define LOG_NO_CRLF(str, ...)   TRACE_NOCRLF(0, str, ##__VA_ARGS__)

static void uart_i2c_switch(void)
{
    static int flag = 0;

    flag ^= 1;

    if (flag) {
        hal_iomux_set_analog_i2c();
    } else {
        hal_iomux_set_uart0();
    }
}

static int key_event_process(uint32_t key_code, uint8_t key_event)
{
    LOG("%s: code=0x%X, event=%u", __FUNCTION__, key_code, key_event);

    if (key_event == HAL_KEY_EVENT_CLICK) {
        if (key_code == HAL_KEY_CODE_FN7) {
            uart_i2c_switch();
        }
    }

    return 0;
}

extern volatile uint32_t psram_reg_0_val;
#define REG(a) \
    *((volatile uint32_t *)a)

#define DIGITAL_REG(a) \
    *(volatile uint32_t *)(a)

#define WR_NUM (8)
#define RD_NUM (8)

const uint32_t test_pt_short[] = {
    0x4a174b18,
    0xe92d41f0,
    0xf8525020,
    0xeb031840,
    0xaa5555aa,
    0x00000000,
    0x11111111,
    0x22222222,
    0x33333333,
    0x44444444,
    0x55555555,
    0x66666666,
    0x77777777,
    0x88888888,
    0x99999999,
    0xaaaaaaaa,
    0xbbbbbbbb,
    0xcccccccc,
    0xdddddddd,
    0xeeeeeeee,
    0xffffffff,
};

const uint32_t test_pt_long[] = {
    0x4a174b18,
    0xe92d41f0,
    0xf8525020,
    0xeb031840,
    0xaa5555aa,
    0x00000000,
    0x11111111,
    0x22222222,
    0x33333333,
    0x44444444,
    0x55555555,
    0x66666666,
    0x77777777,
    0x88888888,
    0x99999999,
    0xaaaaaaaa,
    0xbbbbbbbb,
    0xcccccccc,
    0xdddddddd,
    0xeeeeeeee,
    0xffffffff,
//#include "bin.hex"
};

char psram_calib_res[8][8] = {0};

#define PSRAM_RANGE_SHORT_LO (0x18000000)
#define PSRAM_RANGE_SHORT_HI (0x18001000)

//#define PSRAM_RANGE_LONG_LO (0x18000000)
//#define PSRAM_RANGE_LONG_HI (0x18100000)
#define PSRAM_RANGE_LONG_LO (0x18000000)
#define PSRAM_RANGE_LONG_HI (0x18000100)

#define HAL_PSRAM_CMD_REG_READ 0x40
#define HAL_PSRAM_CMD_REG_WRITE 0xc0
#define HAL_PSRAM_CMD_RAM_READ 0x00
#define HAL_PSRAM_CMD_RAM_WRITE 0x80

void psram_calib(void)
{
    int psram_id = 0;
    int has_error = 0;
    uint32_t temp = 0, address = 0;
    uint32_t wr_sel = 0, rd_sel = 0, i = 0;
    unsigned int mr = 0;
    LOG("psram calib start...\n");


    hal_cmu_mem_select_pll(HAL_CMU_PLL_AUD);
    hal_cmu_mem_set_freq(HAL_CMU_FREQ_208M);

    hal_psram_init();

    //read MR0
    psramip_w_cmd_addr(0x40150000, HAL_PSRAM_CMD_REG_READ, 0);
    while((psramip_r_status(0x40150000)& PSRAM_STAT_BUSY));
    //need read twice
    mr = psramip_r_rx_fifo(0x40150000);
    mr = psramip_r_rx_fifo(0x40150000);
    TRACE(2,"count=0x%x mr0 = 0x%x \n", psramip_r_status(0x40150000), mr);

    psramip_w_cmd_addr(0x40150000, HAL_PSRAM_CMD_REG_READ, 2);
    while((psramip_r_status(0x40150000)& PSRAM_STAT_BUSY));
    mr = psramip_r_rx_fifo(0x40150000);
    mr = psramip_r_rx_fifo(0x40150000);
    TRACE(2,"count=0x%x mr2 = 0x%x \n", psramip_r_status(0x40150000), mr);

    LOG("=========================================================\n");
#if defined(LOW_WRITE_HIGH_READ)
    hal_cmu_mem_set_freq(HAL_CMU_FREQ_104M);

    for (wr_sel = 0; wr_sel < WR_NUM; ++wr_sel) {
        for (rd_sel = 0; rd_sel < RD_NUM; ++rd_sel) {
            DIGITAL_REG(0x40150024) = 0x55000003 | (rd_sel<<8) | (wr_sel<<4);

            LOG("\n====> read_sel - 0x%x, write_sel - 0x%x\n", rd_sel, wr_sel);
            LOG("    [0x40150024] value 0x%x, 0x%x\n", DIGITAL_REG(0x40150024), 0x55000003 | (rd_sel<<8) | (wr_sel<<4));


            // scan all address
            for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {
                //LOG("        [test] address 0x%x\n", address);
                // scan all pt
                has_error = 0;

                for (i = 0; i < (sizeof(test_pt_short)/sizeof(uint32_t)); ++i) {
                    REG(address) = test_pt_short[i];

                    if (REG(address) != test_pt_short[i]) {
                        //LOG("            [err] data 0x%x\n", test_pt[i]);
                        LOG("            [err] at address 0x%x, data 0x%x\n", address, test_pt_short[i]);
                        hal_sys_timer_delay(MS_TO_TICKS(2));
                        has_error = 1;
                        break;
                    }
                }

                if (has_error)
                    break;
            }

            if (!has_error)
                goto high_read;
        }
    }

high_read:
    // write value when low speed
    LOG("write low speed data ...\n");
    for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {
        REG(address) = address;
        if (REG(address) != address) {
            LOG("write low speed data error at address 0x%x, value 0x%x, read back 0x%x\n", address, address, REG(address));
            hal_sys_timer_delay(MS_TO_TICKS(2));
        }
    }

    hal_cmu_mem_set_freq(HAL_CMU_FREQ_208M);
    DIGITAL_REG(0x40150024) = 0x55000163;
    hal_sys_timer_delay(MS_TO_TICKS(2));
    for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {
        LOG("            [loop][high] address 0x%x, read_back 0x%x\n", address, REG(address));
        hal_sys_timer_delay(MS_TO_TICKS(2));
    }

    /*
    if (!has_error) {
        //LOG("            [OK]\n");
        LOG("now try high speed read each rd/wr sel.\n");
        hal_cmu_mem_set_freq(HAL_CMU_FREQ_208M);
        for (int wr_sel_i = 0; wr_sel_i < WR_NUM; ++wr_sel_i) {
            for (int rd_sel_i = 0; rd_sel_i < RD_NUM; ++rd_sel_i) {
                //DIGITAL_REG(0x40150024) = 0x55000003 | (rd_sel_i<<8) | (wr_sel_i<<4);
                hal_sys_timer_delay(MS_TO_TICKS(2));
                LOG("\n====> read_sel - 0x%x, write_sel - 0x%x\n", rd_sel_i, wr_sel_i);
                LOG("    [0x40150024] value 0x%x, 0x%x\n", DIGITAL_REG(0x40150024), 0x55000003 | (rd_sel_i<<8) | (wr_sel_i<<4));

                for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {

                    has_error = 0;

                    if (REG(address) != address) {
                        LOG("            [err][high] at address 0x%x, data 0x%x, read_back 0x%x\n", address, address, REG(address));
                        hal_sys_timer_delay(MS_TO_TICKS(2));
                        has_error = 1;
                        break;
                    }

                    if (has_error)
                        break;
                }
            }
        }
    }
    */
#elif defined(HIGH_WRITE_LOW_READ)
    hal_cmu_mem_set_freq(HAL_CMU_FREQ_208M);
    DIGITAL_REG(0x40150024) = 0x55000563;
    hal_sys_timer_delay(MS_TO_TICKS(2));
    //

    LOG("write high speed data ...\n");
    for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {
        REG(address) = address;
        if (REG(address) != address) {
            LOG("write high speed data error at address 0x%x, value 0x%x, read back 0x%x\n", address, address, REG(address));
            hal_sys_timer_delay(MS_TO_TICKS(2));
        }
    }

    hal_cmu_mem_set_freq(HAL_CMU_FREQ_104M);
    DIGITAL_REG(0x40150024) = 0x55000223;
    hal_sys_timer_delay(MS_TO_TICKS(2));
    for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {
        LOG("            [loop][low] address 0x%x, read_back 0x%x\n", address, REG(address));
        hal_sys_timer_delay(MS_TO_TICKS(2));
    }

    /*
    if (!has_error) {
        //LOG("            [OK]\n");
        LOG("now try high speed read each rd/wr sel.\n");
        hal_cmu_mem_set_freq(HAL_CMU_FREQ_208M);
        for (int wr_sel_i = 0; wr_sel_i < WR_NUM; ++wr_sel_i) {
            for (int rd_sel_i = 0; rd_sel_i < RD_NUM; ++rd_sel_i) {
                //DIGITAL_REG(0x40150024) = 0x55000003 | (rd_sel_i<<8) | (wr_sel_i<<4);
                hal_sys_timer_delay(MS_TO_TICKS(2));
                LOG("\n====> read_sel - 0x%x, write_sel - 0x%x\n", rd_sel_i, wr_sel_i);
                LOG("    [0x40150024] value 0x%x, 0x%x\n", DIGITAL_REG(0x40150024), 0x55000003 | (rd_sel_i<<8) | (wr_sel_i<<4));

                for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {

                    has_error = 0;

                    if (REG(address) != address) {
                        LOG("            [err][high] at address 0x%x, data 0x%x, read_back 0x%x\n", address, address, REG(address));
                        hal_sys_timer_delay(MS_TO_TICKS(2));
                        has_error = 1;
                        break;
                    }

                    if (has_error)
                        break;
                }
            }
        }
    }
    */
#else
    hal_cmu_mem_set_freq(HAL_CMU_FREQ_208M);
    for (wr_sel = 0; wr_sel < WR_NUM; ++wr_sel) {
        for (rd_sel = 0; rd_sel < RD_NUM; ++rd_sel) {
            DIGITAL_REG(0x40150024) = 0x55000003 | (rd_sel<<8) | (wr_sel<<4);

            LOG("\n====> read_sel - 0x%x, write_sel - 0x%x\n", rd_sel, wr_sel);
            LOG("    [0x40150024] value 0x%x, 0x%x\n", DIGITAL_REG(0x40150024), 0x55000003 | (rd_sel<<8) | (wr_sel<<4));


#if 0
            // scan all address
            for (address = PSRAM_RANGE_SHORT_LO; address < PSRAM_RANGE_SHORT_HI; address += 4) {
                //LOG("        [test] address 0x%x\n", address);
                // scan all pt
                has_error = 0;

                for (i = 0; i < (sizeof(test_pt)/sizeof(uint32_t)); ++i) {
                    REG(address) = test_pt[i];

                    if (REG(address) != test_pt[i]) {
                        //LOG("            [err] data 0x%x\n", test_pt[i]);
                        LOG("            [err] at address 0x%x, data 0x%x\n", address, test_pt[i]);
                        has_error = 1;
                        break;
                    }
                    else {
                        //LOG("            [OK]\n");
                    }
                }
#else
            // scan all address
            for (address = PSRAM_RANGE_LONG_LO; address < PSRAM_RANGE_LONG_HI; address += 4) {
                //LOG("        [test] address 0x%x\n", address);
                // scan all pt
                has_error = 0;

                for (i = 0; i < (sizeof(test_pt_short)/sizeof(uint32_t)); ++i) {
                    REG(address) = test_pt_short[i];

                    if (REG(address) != test_pt_short[i]) {
                        //LOG("            [err] data 0x%x\n", test_pt[i]);
                        LOG("            [err] at address 0x%x, data 0x%x\n", address, test_pt_short[i]);
                        hal_sys_timer_delay(MS_TO_TICKS(2));
                        has_error = 1;
                        break;
                    }
                    else {
                        //LOG("            [OK]\n");
                    }
                }
#endif

                if (has_error)
                    break;
            }

            if (has_error) {
                psram_calib_res[rd_sel][wr_sel] = 0;
            }
            else {
                psram_calib_res[rd_sel][wr_sel] = 1;
            }
        }
    }

    // show result table
    LOG_NO_CRLF("\r\n\r\n ---------------------------------------------------------------------- \r\n");
    hal_sys_timer_delay(MS_TO_TICKS(2));
    LOG_NO_CRLF("      wr_sel");
    hal_sys_timer_delay(MS_TO_TICKS(2));
    for (wr_sel = 0; wr_sel < WR_NUM; ++wr_sel) {
        LOG_NO_CRLF(" --%d-- ", wr_sel);
        hal_sys_timer_delay(MS_TO_TICKS(2));
    }
    LOG_NO_CRLF("\r\n");
    hal_sys_timer_delay(MS_TO_TICKS(2));

    LOG_NO_CRLF("rd_sel\r\n");
    hal_sys_timer_delay(MS_TO_TICKS(2));
    for (rd_sel = 0; rd_sel < RD_NUM; ++rd_sel) {
        LOG_NO_CRLF("  %d         ", rd_sel);
        hal_sys_timer_delay(MS_TO_TICKS(2));
        for (wr_sel = 0; wr_sel < WR_NUM; ++wr_sel) {
            LOG_NO_CRLF("   %d   ", psram_calib_res[rd_sel][wr_sel]);
            hal_sys_timer_delay(MS_TO_TICKS(2));
        }
        LOG_NO_CRLF("\r\n");
        hal_sys_timer_delay(MS_TO_TICKS(2));
    }
    LOG_NO_CRLF(" -------------------------------------------------------------------------- \r\n");
    hal_sys_timer_delay(MS_TO_TICKS(2));
#endif

    LOG_NO_CRLF("=========================================================\r\n");
    hal_sys_timer_delay(MS_TO_TICKS(2));
}

// GDB can set a breakpoint on the main function only if it is
// declared as below, when linking with STD libraries.
int MAIN_ENTRY(int argc, char *argv[])
{
    int ret = 0;
    uint32_t v = 0;
    uint32_t *dst, *src;

    hal_sys_timer_open();

    hal_iomux_ispi_access_init();

#ifdef INTSRAM_RUN
//    hal_norflash_sleep(HAL_FLASH_ID_0);
#endif

    hwtimer_init();
    hal_audma_open();
    hal_gpdma_open();
#if (DEBUG_PORT == 2)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#else
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif

    ret = hal_analogif_open();
    if (ret)
        LOG("hal_analogif_open failed \n");

    analog_open();
    pmu_open();

    hal_cmu_simu_init();

    //hal_cmu_reset_clear(HAL_CMU_MOD_BTCPU);
    hal_sys_timer_delay(MS_TO_TICKS(10));

    hal_key_open(0, key_event_process);

    psram_calib();

    hal_sys_timer_delay(MS_TO_TICKS(200));
    hal_sys_timer_delay(MS_TO_TICKS(200));
    hal_sys_timer_delay(MS_TO_TICKS(200));
    hal_sys_timer_delay(MS_TO_TICKS(200));
    hal_sys_timer_delay(MS_TO_TICKS(200));
    hal_sys_timer_delay(MS_TO_TICKS(200));
    hal_sys_timer_delay(MS_TO_TICKS(200));
    hal_sys_timer_delay(MS_TO_TICKS(200));

    LOG("switch i2c now ~~~\n");
    //hal_iomux_set_analog_i2c();

    hal_sys_timer_delay(MS_TO_TICKS(200));

    SAFE_PROGRAM_STOP();

    pmu_shutdown();

    return 0;
}

