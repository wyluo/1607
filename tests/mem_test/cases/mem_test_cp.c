/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#if defined(CP_IN_SAME_EE) && defined(CP_TEST)

#include "cmsis.h"
#include "hal_cache.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_mcu2cp.h"
#include "plat_addr_map.h"
#include "system_cp.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "mem_test.h"

//#define CP_IRQ_TEST
//#define CP_MEM_TEST
//#define CP_CPU_TEST
//#define CP_TICK_TEST

//#define CP_TRACE_ON
#define CP_DEBUG_ON

#ifdef CP_DEBUG_ON
#define CP_DEBUG_TAG(val) hal_cmu_simu_set_val(val)
#else
#define CP_DEBUG_TAG(val) do { } while(0)
#endif

#ifdef CP_TRACE_ON
#define CP_TRACE(attr, str, ...) TRACE(attr, str, ##__VA_ARGS__)
#else
#define CP_TRACE(...) do { } while(0)
#endif

#define CP_FLASH_ACCESS_START               (FLASH_BASE + 0x10000)
#define MCU_FLASH_ACCESS_START              (FLASH_BASE)

#define CP_DLY 5
#define CP_TIMEOUT (1000/CP_DLY)

enum CP_TEST_STATE_T {
    CP_INIT_DONE,
    CP_BOOT_DONE,
    CP_TEST_DONE,
    CP_TEST_TIMEOUT,

    CP_MEM_DATA_BUS_TEST_DONE,
    CP_MEM_ADDR_BUS_TEST_DONE,
    CP_MEM_RW32_TEST_DONE,
    CP_MEM_RW16_TEST_DONE,

    CP_MEM_RW8_TEST_DONE,
    CP_MEM_TEST_DONE,
    CP_CPU_TEST_DONE,
    CP_IRQ_TEST_DONE,

    CP_TICK_TEST_DONE,
};

#define CP_SET_STATE(s) (cp_test_state |= (1<<(s)))
#define CP_CLR_STATE(s) (cp_test_state &= ~(1<<(s))

static enum MEM_TEST_RESULT_T CP_BSS_LOC cp_result;
static uint32_t CP_BSS_LOC cp_test_state;
static POSSIBLY_UNUSED uint32_t CP_BSS_LOC cp_data;
static POSSIBLY_UNUSED volatile uint32_t CP_BSS_LOC cp_rx_cnt;

static POSSIBLY_UNUSED uint32_t mcu_data;
static POSSIBLY_UNUSED volatile uint32_t mcu_rx_cnt;

#ifdef CP_MEM_TEST
#define CP_BUF2_SIZE  (32*1024)
#define CP_STACK_SIZE (4*1024)
static POSSIBLY_UNUSED uint32_t CP_BSS_LOC cp_buf2[CP_BUF2_SIZE/sizeof(uint32_t)];

#define CP_TEST_MEM_ADDR1 ((uint32_t)cp_buf2)
#define CP_TEST_MEM_SIZE1 (CP_BUF2_SIZE)
#define CP_TEST_MEM_ADDR2 (RAMCP_BASE)
#define CP_TEST_MEM_SIZE2 (RAMCP_SIZE - CP_STACK_SIZE)
#endif

static void cp_test_set_case_tag(int tc);

#ifdef CP_IRQ_TEST
static unsigned int CP_TEXT_SRAM_LOC cp_rx_irq(const void *data, unsigned int len)
{
    cp_data = *(uint32_t *)data;

    CP_DEBUG_TAG(0x8A);

    CP_TRACE(3,"%s: len=%u 0x%08X", __FUNCTION__, len, cp_data);

    CP_DEBUG_TAG(0x8B);

    hal_mcu2cp_rx_done_cp(HAL_RMT_IPC_CHAN_0);

    hal_sys_timer_delay(MS_TO_TICKS(1000));

    CP_DEBUG_TAG(0x8C);

    cp_data += 0x1;
    hal_mcu2cp_send_cp(HAL_RMT_IPC_CHAN_0, (unsigned char *)&cp_data, sizeof(cp_data));

    uint32_t size;

    size = (cp_rx_cnt & 0x3);
    if (size == 0) {
        size = 12;
    } else if (size == 1) {
        size = 56;
    } else if (size == 2) {
        size = 360;
    } else {
        size = 0x4000;
    }

    CP_DEBUG_TAG(0x8D);

#ifdef ICACHECP_CTRL_BASE
    hal_cachecp_invalidate(HAL_CACHE_ID_I_CACHE, CP_FLASH_ACCESS_START, size);
    hal_cachecp_invalidate(HAL_CACHE_ID_D_CACHE, CP_FLASH_ACCESS_START, size);
#endif

    CP_DEBUG_TAG(0x8E);

    cp_rx_cnt++;

    return len;
}

static void CP_TEXT_SRAM_LOC cp_tx_irq(const void *data, unsigned int len)
{
    uint32_t val;

    val = *(uint32_t *)data;

    CP_TRACE(3,"%s: len=%u 0x%08X", __FUNCTION__, len, val);
}
#endif /* CP_IRQ_TEST */

static void cp_init_test(void)
{
    CP_TRACE(3, "%s: done", __func__);
}

#ifdef CP_MEM_TEST
static int CP_TEXT_SRAM_LOC mem_test_data_bus(uint32_t addr)
{
    volatile uint32_t *start = (volatile uint32_t *)addr;
    uint32_t i;
    uint32_t pattern;
    uint32_t val;

    for (i = 1; i != 0; i <<= 1) {
        pattern = i;
        *start = pattern;
        val = *start;
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start, val, pattern);
            CP_TRACE(3,"DataBusError: addr=0x%08X val=0x%08X pattern=0x%08X",
                (uint32_t)start, val, pattern);
            return 1;
        }
    }

    return 0;
}

static int CP_TEXT_SRAM_LOC mem_test_addr_bus(uint32_t addr, uint32_t size)
{
    volatile uint8_t *start = (volatile uint8_t *)addr;
    volatile uint8_t *end = start + size;
    uint8_t pattern = 0x55;
    uint8_t anti_pattern;
    uint8_t val;
    int i, t;

    anti_pattern = ~pattern;

    for (i = 1; &start[i] < end; i <<= 1) {
        start[i] = pattern;
    }

    t = 0;
    start[t] = anti_pattern;
    for (i = 1; &start[i] < end; i <<= 1) {
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            CP_TRACE(3,"AddrBusError1: addr=0x%08X val=0x%02X pattern=0x%02X",
                (uint32_t)&start[i], val, pattern);
            return 1;
        }
    }
    start[t] = pattern;

    for (t = 1; &start[t] < end; t <<= 1) {
        start[t] = anti_pattern;
        val = start[0];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[0], val, pattern);
            CP_TRACE(3,"AddrBusError2: addr=0x%08X val=0x%02X pattern=0x%02X",
                (uint32_t)&start[0], val, pattern);
            return 2;
        }
        for (i = 1; &start[i] < end; i <<= 1) {
            val = start[i];
            if ((val != pattern) && (i != t)) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                CP_TRACE(3,"AddrBusError3: addr=0x%08X val=0x%02X pattern=0x%02X",
                    (uint32_t)&start[i], val, pattern);
                return 3;
            }
        }
        start[t] = pattern;
    }

    return 0;
}

static int CP_TEXT_SRAM_LOC mem_test_device_32bit(uint32_t addr, uint32_t size)
{
    volatile uint32_t *start = (volatile uint32_t *)addr;
    volatile uint32_t *end = start + size / 4;
    int i;
    uint32_t pattern;
    uint32_t val;

    for (i = 0; &start[i] < end; i++) {
        pattern = i + 1;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            CP_TRACE(3,"Device32BitError1: addr=0x%08X val=0x%08X pattern=0x%08X",
                (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            CP_TRACE(3,"Device32BitError2: addr=0x%08X val=0x%08X pattern=0x%08X",
                (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

#ifdef CP_MEM_FULL
static int CP_TEXT_SRAM_LOC mem_test_device_16bit(uint32_t addr, uint32_t size)
{
    volatile uint16_t *start = (volatile uint16_t *)addr;
    volatile uint16_t *end = start + size / 2;
    int i;
    uint16_t pattern;
    uint16_t val;

    for (i = 0; &start[i] < end; i++) {
        pattern = i + 1;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            CP_TRACE(3,"Device16BitError1: addr=0x%08X val=0x%04X pattern=0x%04X",
                (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            CP_TRACE(3,"Device16BitError2: addr=0x%08X val=0x%04X pattern=0x%04X",
                (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

static int CP_TEXT_SRAM_LOC mem_test_device_8bit(uint32_t addr, uint32_t size)
{
    volatile uint8_t *start = (volatile uint8_t *)addr;
    volatile uint8_t *end = start + size;
    int i;
    uint8_t pattern;
    uint8_t val;

    for (i = 0; &start[i] < end; i++) {
        pattern = i + 1;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            CP_TRACE(3,"Device8BitError1: addr=0x%08X val=0x%02X pattern=0x%02X",
                (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            CP_TRACE(3,"Device8BitError2: addr=0x%08X val=0x%02X pattern=0x%02X",
                (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}
#endif

static int CP_TEXT_SRAM_LOC mem_test_suite(uint32_t addr, uint32_t size)
{
    int ret;
    POSSIBLY_UNUSED uint32_t time;

    CP_TRACE(0," ");
    CP_TRACE(2,"CP test memory Address=0x%08X Size=0x%X", addr, size);
    CP_TRACE(0,"---------------------------------------------");

    cp_test_set_case_tag(MTEST_CASE_CP_MEM_DATA_BUS);
    CP_TRACE(0,"CP test memory data bus");
    time = flash_hal_sys_timer_get();
    ret = mem_test_data_bus(addr);
    CP_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    CP_SET_STATE(CP_MEM_DATA_BUS_TEST_DONE);

    cp_test_set_case_tag(MTEST_CASE_CP_MEM_ADDR_BUS);
    CP_TRACE(0,"CP test memory address bus");
    time = flash_hal_sys_timer_get();
    ret = mem_test_addr_bus(addr, size);
    CP_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    CP_SET_STATE(CP_MEM_ADDR_BUS_TEST_DONE);

    cp_test_set_case_tag(MTEST_CASE_CP_MEM_RW32);
    CP_TRACE(0,"CP test memory 32-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_32bit(addr, size);
    CP_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    CP_SET_STATE(CP_MEM_RW32_TEST_DONE);

#ifdef CP_MEM_FULL
    cp_test_set_case_tag(MTEST_CASE_CP_MEM_RW16);
    CP_TRACE(0,"CP test memory 16-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_16bit(addr, size);
    CP_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    CP_SET_STATE(CP_MEM_RW16_TEST_DONE);

    cp_test_set_case_tag(MTEST_CASE_CP_MEM_RW8);
    CP_TRACE(0,"CP test memory 8-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_8bit(addr, size);
    CP_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    CP_SET_STATE(CP_MEM_RW8_TEST_DONE);
#endif
    return 0;
}

static int CP_TEXT_SRAM_LOC cp_mem_test(uint32_t addr, uint32_t size)
{
    return mem_test_suite(addr, size);
}
#endif

#ifdef CP_CPU_TEST
static int CP_TEXT_SRAM_LOC cp_cpu_test(void)
{
    return 0;//test_smmul_2();
}
#endif

static POSSIBLY_UNUSED int CP_TEXT_SRAM_LOC cp_test_entry(int times)
{
    int i;
    int err = 0;

    for (i = times; i != 0; i--) {
#ifdef CP_CPU_TEST
        err = cp_cpu_test();
        if (err) {
            break;
        }
        CP_SET_STATE(CP_CPU_TEST_DONE);
#endif
#ifdef CP_MEM_TEST
        err = cp_mem_test(CP_TEST_MEM_ADDR1, CP_TEST_MEM_SIZE1);
        if (err) {
            break;
        }
        err = cp_mem_test(CP_TEST_MEM_ADDR2, CP_TEST_MEM_SIZE2);
        if (err) {
            break;
        }
        CP_SET_STATE(CP_MEM_TEST_DONE);
#endif
    }
    if (err) {
        cp_result = MEM_TEST_FAILED;
    } else {
        cp_result = MEM_TEST_PASSED;
    }
    return err;
}

static void CP_TEXT_SRAM_LOC NOINLINE cp_main_loop(void)
{
    CP_DEBUG_TAG(0x87);
    CP_SET_STATE(CP_BOOT_DONE);

    CP_TRACE(3,"%s: LINE=%d", __func__, __LINE__);

#ifdef CP_IRQ_TEST
    hal_mcu2cp_open_cp(HAL_RMT_IPC_CHAN_0, cp_rx_irq, cp_tx_irq, true);

    CP_DEBUG_TAG(0x871);
    hal_mcu2cp_start_recv_cp(HAL_RMT_IPC_CHAN_0);
#endif

    CP_DEBUG_TAG(0x88);
    cp_init_test();

    CP_DEBUG_TAG(0x89);

#ifdef CP_TICK_TEST
    volatile uint32_t ticks = 0;
    while (1) {
        ticks++;
        __NOP();
        __NOP();
        __NOP();
        *(volatile uint32_t *)0x20000004 = ticks;
        if (ticks > 0x8000) {
            CP_SET_STATE(CP_TICK_TEST_DONE);
            break;
        }
    }
#else
    int32_t times = 1;
#if defined(MTEST_EXTRA_TIMES)
    times = MTEST_EXTRA_TIMES;
#endif
    cp_test_entry(times);
#endif

    CP_SET_STATE(CP_TEST_DONE);
    // CP stop here
    while (1) {
        __NOP();
        __NOP();
        __NOP();
        __NOP();
    }
}

static void cp_start(void)
{
    CP_DEBUG_TAG(0x85);
    system_cp_init(true);
    CP_DEBUG_TAG(0x86);

    CP_SET_STATE(CP_INIT_DONE);
    cp_main_loop();
}

#ifdef CP_IRQ_TEST
static unsigned int mcu_rx_irq(const void *data, unsigned int len)
{
    mcu_data = *(uint32_t *)data;

    TRACE(3,"%s: len=%u 0x%08X", __func__, len, mcu_data);

    hal_mcu2cp_rx_done_mcu(HAL_RMT_IPC_CHAN_0);

    hal_sys_timer_delay(MS_TO_TICKS(200));

    mcu_data += 0x10000;
    hal_mcu2cp_send_mcu(HAL_RMT_IPC_CHAN_0, (unsigned char *)&mcu_data, sizeof(mcu_data));

    uint32_t size;

    size = (mcu_rx_cnt & 0x3);
    if (size == 0) {
        size = 12;
    } else if (size == 1) {
        size = 56;
    } else if (size == 2) {
        size = 360;
    } else {
        size = 0x4000;
    }
    hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, CP_FLASH_ACCESS_START, size);
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, CP_FLASH_ACCESS_START, size);

    mcu_rx_cnt++;

    return len;
}

static void mcu_tx_irq(const void *data, unsigned int len)
{
    uint32_t val;

    val = *(uint32_t *)data;

    TRACE(3,"%s: len=%u 0x%08X", __FUNCTION__, len, val);
}
#endif

static void cp_test_init(void)
{
#ifdef CP_MEM_TEST
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_MEM_DATA_BUS, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_MEM_ADDR_BUS, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_MEM_RW32, MEM_TEST_FAILED);
#ifdef CP_MEM_FULL
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_MEM_RW16, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_MEM_RW8, MEM_TEST_FAILED);
#endif
#endif
#ifdef CP_CPU_TEST
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_CPU, MEM_TEST_FAILED);
#endif
#ifdef CP_IRQ_TEST
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_IRQ, MEM_TEST_FAILED);
#endif
#ifdef CP_TICK_TEST
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_TICK, MEM_TEST_FAILED);
#endif
#ifdef CP_SLEEP_TEST
    mem_test_set_module_state(MTEST_MODULE_CP, MTEST_CASE_CP_SLEEP, MEM_TEST_FAILED);
#endif

    mem_test_set_module_tag(MTEST_MODULE_CP);
}

static POSSIBLY_UNUSED void cp_test_set_case_tag(int tc)
{
    mem_test_set_module_case_tag((enum MTEST_CASE_T)tc);
}

static POSSIBLY_UNUSED void cp_test_set_pass_state(int tc)
{
    mem_test_set_module_state(MTEST_MODULE_CP,(enum MTEST_CASE_T)tc , MEM_TEST_PASSED);
}

int mem_test_cp(void *arguments)
{
    uint32_t cp_sp = RAMCP_BASE + RAMCP_SIZE;
    uint32_t cp_pc = (uint32_t)cp_start;
    POSSIBLY_UNUSED uint32_t cp_main = (uint32_t)cp_main_loop;
    uint32_t timeout;
    uint32_t time, time1;
    int err = 0;

    hal_cmu_simu_tag(MTEST_MODULE_CP);
    cp_test_state = 0;
    cp_test_init();

    time1 = hal_sys_timer_get();

    TRACE(3, "RAMCP_BASE=0x%x, RAMCP_SIZE=%x", RAMCP_BASE, RAMCP_SIZE);
#ifdef CP_MEM_TEST
    TRACE(3, "CP_TEST_MEM_ADDR1: 0x%x, CP_TEST_MEM_SIZE1=0x%x",
        CP_TEST_MEM_ADDR1, CP_TEST_MEM_SIZE1);
    TRACE(3, "CP_TEST_MEM_ADDR2: 0x%x, CP_TEST_MEM_SIZE2=0x%x",
        CP_TEST_MEM_ADDR2, CP_TEST_MEM_SIZE2);
#endif

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(3,"MCU boot CP: cp_sp=%x, cp_pc=%x, cp_main=%x",
        cp_sp, cp_pc, cp_main);

    time = hal_sys_timer_get();
#endif

    hal_cmu_cp_enable(cp_sp, cp_pc);

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(3, "CP boot cost time=%d us", TICKS_TO_US(hal_sys_timer_get() - time));
#endif

#ifdef CP_IRQ_TEST
    hal_mcu2cp_open_mcu(HAL_RMT_IPC_CHAN_0, mcu_rx_irq, mcu_tx_irq, true);
    hal_mcu2cp_start_recv_mcu(HAL_RMT_IPC_CHAN_0);

    uint32_t val;
    val = 0x3333CCCC;
    hal_mcu2cp_send_mcu(HAL_RMT_IPC_CHAN_0, (unsigned char *)&val, sizeof(val));
#endif

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(3,"MCU wait CP test finish...");
#endif

    time = hal_sys_timer_get();
    timeout = CP_TIMEOUT;
    while (1) {
        if (cp_test_state & (1<<CP_TEST_DONE)) {
            TRACE(3, "CP TEST DONE");
            break;
        }
        timeout--;
        hal_sys_timer_delay(MS_TO_TICKS(CP_DLY));
        if (timeout == 0) {
            TRACE(3, "CP TEST TIMEOUT");
            err |= (1<<CP_TEST_TIMEOUT);
            break;
        }
    }
    TRACE(3, "====> CP TEST STATE: 0x%x", cp_test_state);
    TRACE(3, "CP test cost time=%d ms", TICKS_TO_MS(hal_sys_timer_get() - time));

    hal_cmu_cp_disable();

    if (!(cp_test_state & (1<<CP_INIT_DONE))) {
        err |= (1<<CP_INIT_DONE);
        TRACE(3, "cp init failed");
    } else {
        TRACE(3, "cp init success");
    }

    if (!(cp_test_state & (1<<CP_BOOT_DONE))) {
        err |= (1<<CP_BOOT_DONE);
        TRACE(3, "cp boot failed");
    } else {
        TRACE(3, "cp boot success");
    }
#ifdef CP_MEM_TEST
    if (!(cp_test_state & (1<<CP_MEM_TEST_DONE))) {
        err |= (1<<CP_MEM_TEST_DONE);
        if (!(cp_test_state & (1<<CP_MEM_DATA_BUS_TEST_DONE))) {
            TRACE(3, "cp mem data bus test failed");
        }
        if (!(cp_test_state & (1<<CP_MEM_ADDR_BUS_TEST_DONE))) {
            TRACE(3, "cp mem addr bus test failed");
        }
        if (!(cp_test_state & (1<<CP_MEM_RW32_TEST_DONE))) {
            TRACE(3, "cp mem rw32 test failed");
        }
#ifdef CP_MEM_FULL
        if (!(cp_test_state & (1<<CP_MEM_RW16_TEST_DONE))) {
            TRACE(3, "cp mem rw16 test failed");
        }
        if (!(cp_test_state & (1<<CP_MEM_RW8_TEST_DONE))) {
            TRACE(3, "cp mem rw8 test failed");
        }
#endif
    } else {
        if ((cp_test_state & (1<<CP_MEM_DATA_BUS_TEST_DONE))) {
            cp_test_set_pass_state(MTEST_CASE_CP_MEM_DATA_BUS);
            TRACE(3, "cp mem data bus test success");
        }
        if ((cp_test_state & (1<<CP_MEM_ADDR_BUS_TEST_DONE))) {
            cp_test_set_pass_state(MTEST_CASE_CP_MEM_ADDR_BUS);
            TRACE(3, "cp mem addr bus test success");
        }
        if ((cp_test_state & (1<<CP_MEM_RW32_TEST_DONE))) {
            cp_test_set_pass_state(MTEST_CASE_CP_MEM_RW32);
            TRACE(3, "cp mem rw32 test success");
        }
#ifdef CP_MEM_FULL
        if ((cp_test_state & (1<<CP_MEM_RW16_TEST_DONE))) {
            cp_test_set_pass_state(MTEST_CASE_CP_MEM_RW16);
            TRACE(3, "cp mem rw16 test success");
        }
        if ((cp_test_state & (1<<CP_MEM_RW8_TEST_DONE))) {
            cp_test_set_pass_state(MTEST_CASE_CP_MEM_RW8);
            TRACE(3, "cp mem rw8 test success");
        }
#endif
    }
#endif /* CP_MEM_TEST */
#ifdef CP_CPU_TEST
    if (!(cp_test_state & (1<<CP_CPU_TEST_DONE))) {
        err |= (1<<CP_CPU_TEST_DONE);
        TRACE(3, "cp cpu test failed");
    } else {
        cp_test_set_pass_state(MTEST_CASE_CP_CPU);
        TRACE(3, "cp cpu test success");
    }
#endif
#ifdef CP_IRQ_TEST
    if (!(cp_test_state & (1<<CP_IRQ_TEST_DONE))) {
        err |= (1<<CP_IRQ_TEST_DONE);
        TRACE(3, "cp irq test failed");
    } else {
        cp_test_set_pass_state(MTEST_CASE_CP_IRQ);
        TRACE(3, "cp irq test success");
    }
#endif
#ifdef CP_TICK_TEST
    if (!(cp_test_state & (1<<CP_TICK_TEST_DONE))) {
        err |= (1<<CP_TICK_TEST_DONE);
        TRACE(3, "cp tick test failed");
    } else {
        cp_test_set_pass_state(MTEST_CASE_CP_TICK);
        TRACE(3, "cp tick test success");
    }
#endif

    TRACE(3, "CP test total time=%d ms",
        TICKS_TO_MS(hal_sys_timer_get() - time1));
    if (err) {
        TRACE(3, "%s: CP TEST FAILED ###, err=%x", __func__, err);
        mem_test_save_error2(err, 0, MTEST_ERRCODE_CP, 0);
        mem_test_done(MEM_TEST_FAILED);
    } else {
        TRACE(3, "%s: CP TEST SUCCESS !!!", __func__);
    }
    return err;
}

MTEST_CASE_DEF(cp_test_inst,
    "CP_MEM_TEST",
    MTEST_MODULE_CP,
    MTEST_CASE_CP_MEM_RW32,
    MTEST_ERRCODE_CP,
    mem_test_cp,
    NULL,
    NULL);


#endif

