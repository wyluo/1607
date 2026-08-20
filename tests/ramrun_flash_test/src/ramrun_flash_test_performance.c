#include "hal_norflash.h"
#include "string.h"
#include "dwt.h"

#include "hal_timer.h"
#include "hal_trace.h"
#ifdef __ARMCC_VERSION
#include "link_sym_armclang.h"
#endif
#include "ramrun_flash_test.h"

extern uint8_t r_buff[];
extern uint8_t w_buff[];
uint8_t flash_pattern[] = {0x55, 0x00, 0xFF};

uint32_t _e_chip_time[4];
uint32_t _r_speed[4];
uint32_t _r_nc_speed[4];
uint32_t _e_block_speed[4];
uint32_t _e_sector_speed[4];
uint32_t _w_speed[4];


static uint32_t _get_base_addr(enum HAL_FLASH_ID_T id, bool is_cache)
{
    uint32_t base_addr = 0;
    if(id == HAL_FLASH_ID_0) {
        if(is_cache) {
            base_addr = FLASH_BASE;
        } else {
            base_addr = FLASH_NC_BASE;
        }
    }
 #ifdef FLASH1_CTRL_BASE
    else if(id == HAL_FLASH_ID_1) {
        if(is_cache) {
            base_addr = FLASH1_BASE;
        } else {
            base_addr = FLASH1_NC_BASE;
        }
    }
 #endif
 #ifdef FLASH2_CTRL_BASE
    else if(id == HAL_FLASH_ID_2) {
        if(is_cache) {
            base_addr = FLASH2_BASE;
        } else {
            base_addr = FLASH2_NC_BASE;
        }
    }
 #endif
    else {
        ASSERT(0, "%s: ERROR ID: %d", __func__, id);
    }
    return base_addr;
}


void _read_flash(long *a, uint32_t asize)
{
    uint32_t cyc_cnt = -1u;
    long temp_val = 0;
    long *src = a;

    dwt_reset_cycle_cnt();
    while (src < (a + asize)) {
        /*
         * Note:check the asm code make sure the next instruction is
         * aligned to 4
         */
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);

        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);
        asm volatile ("ldr.w %0, [%1], #4":"=r" (temp_val), "+r"(src)::);

    }
     cyc_cnt = dwt_read_cycle_cnt();
     cyc_cnt = cyc_cnt;
    //if (cyc_cnt != -1u)
     //   TRACE(1, "\tcpu cycles %d \n", cyc_cnt);
}

void _read_flash_with_function(enum HAL_FLASH_ID_T id, uint32_t a, uint32_t flash_size)
{
    int sec;
    uint32_t addr;

    for(sec = 0; sec < flash_size/FLASH_SECTOR_SIZE; sec++) {
        addr = a + sec*FLASH_SECTOR_SIZE;
        hal_norflash_read(id, addr, r_buff, FLASH_SECTOR_SIZE);
    }
}

void _flash_read_speed(enum HAL_FLASH_ID_T id, uint32_t flash_size, uint32_t *r_nc_speed, uint32_t *r_speed)
{
    uint32_t addr;
    uint32_t start_time, end_time;
    uint32_t len;
    uint32_t total_time = 0;;
    uint32_t speed;
    uint32_t long_size;

    //TRACE(1,"%s ", __func__);
    //TRACE_FLUSH();
    for(int i = 0; i < 2; i++) {
        if(i == 0) {
            addr = _get_base_addr(id, true);
        } else {
            addr = _get_base_addr(id, false);
        }
        long_size = sizeof(long);
        // TRACE(0,"%s begin, long_size = %08d", __func__, long_size);
        // flash_size = hal_norflash_get_flash_total_size(id);

        len = flash_size/long_size;
        start_time = hal_fast_sys_timer_get();
#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        if(id == HAL_FLASH_ID_0) {
            _read_flash((long*)addr,len);
        } else {
            _read_flash_with_function(id, addr, flash_size);
        }
#else
        _read_flash((long*)addr,len);
#endif
        end_time = hal_fast_sys_timer_get();
        total_time = (end_time - start_time);

        speed = (((uint64_t)flash_size/1024)*1000*1000)/FAST_TICKS_TO_US(total_time);
        if(i == 0) {
            *r_speed = speed;
            // TRACE(0,"%s FLASH CACHE read speed = %08d(KB/S)", __func__, speed);
        } else {
            *r_nc_speed = speed;
            // TRACE(0,"%s FLASH NO CACHE read speed = %08d(KB/S)", __func__, speed);
        }
     }
     //TRACE(1,"%s done", __func__);
     //TRACE_FLUSH();
}


static void _flash_test_performance(enum HAL_FLASH_ID_T id)
{
    uint32_t *flash_base = (uint32_t*)_get_base_addr(id, false);
    uint32_t total_size = 0, real_total_size = 0;
    uint32_t addr;
    uint32_t i;
    uint32_t time_start, time_end;
    uint32_t total_time;
    uint32_t pat;

    SET_TEST_CASE_BMP(id, TEST_CASE_PERFORMANCE);
    hal_norflash_get_size(id, &real_total_size,  NULL, NULL, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = real_total_size;
#endif

    TRACE(1, "FLASH PERFORMANCE, ADDR = 0x%x, SIZE = 0x%x",
            (uint32_t)flash_base, total_size);

    // PROGRAM SPEED, READ SPEED, CHIP ERASE TIME
    TRACE(1, "\n1. PROGRAM SPEED, READ SPEED, CHIP ERASE TIME");
    hal_norflash_erase_chip(id);
    for(pat = 0; pat < sizeof(flash_pattern)/sizeof(flash_pattern[0]); pat ++) {
        TRACE(1, "PATTERN: 0x%x",
            flash_pattern[pat]);
        total_time = 0;
        _e_chip_time[pat] = 0;
        TRACE(1, "PROGRAM");
        TRACE_FLUSH();
        memset(w_buff, flash_pattern[pat], FLASH_SECTOR_SIZE);

        for(i = 0; i < real_total_size/FLASH_SECTOR_SIZE; i++) {
            addr = (uint32_t)flash_base + i*FLASH_SECTOR_SIZE;

            time_start = hal_fast_sys_timer_get();
            hal_norflash_write(id, addr, w_buff, FLASH_SECTOR_SIZE);
            time_end = hal_fast_sys_timer_get();
            total_time += FAST_TICKS_TO_US(time_end - time_start);

        }
        if(total_time > 0) {
            _w_speed[pat] = ((real_total_size/1024)*1000*1000)/total_time;
        }
        TRACE(1, "PROGRAM DONE");
        TRACE_FLUSH();

        TRACE(1, "READ");
        TRACE_FLUSH();
        _flash_read_speed(id, total_size, &_r_nc_speed[pat], &_r_speed[pat]);
        TRACE(1, "READ DONE");
        TRACE_FLUSH();

        TRACE(1, "CHIP ERASE");
        TRACE_FLUSH();
        time_start = hal_fast_sys_timer_get();
        hal_norflash_erase_chip(id);
        time_end = hal_fast_sys_timer_get();
        if(total_time > 0) {
            _e_chip_time[pat] = FAST_TICKS_TO_US(time_end - time_start);
        }
        TRACE(1, "CHIP ERASE DONE\n");
        TRACE_FLUSH();
    }

    // SECTOR ERASE SPEED
    TRACE(1, "\n2. SECTOR ERASE SPEED");
    for(pat = 0; pat < sizeof(flash_pattern)/sizeof(flash_pattern[0]); pat ++) {
        TRACE(1, "PATTERN: 0x%x",
            flash_pattern[pat]);
        TRACE_FLUSH();
        total_time = 0;
        _e_sector_speed[pat] = 0;
        memset(w_buff, flash_pattern[pat], FLASH_SECTOR_SIZE);
        TRACE(1, "PROGRAM");
        TRACE_FLUSH();
        for(i = 0; i < total_size/FLASH_SECTOR_SIZE; i++) {
            addr = (uint32_t)flash_base + i*FLASH_SECTOR_SIZE;
            hal_norflash_write(id, addr, w_buff, FLASH_SECTOR_SIZE);
        }
        TRACE(1, "PROGRAM DONE");
        TRACE_FLUSH();

        TRACE(1, "SECTOR ERASE");
        TRACE_FLUSH();
        for(i = 0; i < total_size/FLASH_SECTOR_SIZE; i++) {
            addr = (uint32_t)flash_base + i*FLASH_SECTOR_SIZE;
            time_start = hal_fast_sys_timer_get();
            hal_norflash_erase(id, addr, FLASH_SECTOR_SIZE);
            time_end = hal_fast_sys_timer_get();
            total_time += FAST_TICKS_TO_US(time_end - time_start);
        }
        if(total_time > 0) {
            _e_sector_speed[pat] = ((total_size/1024)*1000*1000)/total_time;
        }
        TRACE(1, "SECTOR ERASE DONE\n");
        TRACE_FLUSH();
    }

    // BLOCK ERASE
    TRACE(1, "\n3. BLOCK ERASE SPEED");
    for(pat = 0; pat < sizeof(flash_pattern)/sizeof(flash_pattern[0]); pat ++) {
        TRACE(1, "PATTERN: 0x%x",
            flash_pattern[pat]);
        TRACE_FLUSH();
        total_time = 0;
        _e_block_speed[pat] = 0;
        TRACE(1, "PROGRAM");
        TRACE_FLUSH();
        memset(w_buff, flash_pattern[pat], FLASH_SECTOR_SIZE);
        for(i = 0; i < total_size/FLASH_SECTOR_SIZE; i++) {
            addr = (uint32_t)flash_base + i*FLASH_SECTOR_SIZE;
            hal_norflash_write(id, addr, w_buff, FLASH_SECTOR_SIZE);
        }
        TRACE(1, "PROGRAM DONE");
        TRACE_FLUSH();

        TRACE(1, "BLOCK ERASE");
        TRACE_FLUSH();
        for(i = 0; i < total_size/FLASH_BLOCK_SIZE; i++) {
            addr = (uint32_t)flash_base + i*FLASH_BLOCK_SIZE;
            time_start = hal_fast_sys_timer_get();
            hal_norflash_erase(id, addr, FLASH_BLOCK_SIZE);
            time_end = hal_fast_sys_timer_get();
            total_time += FAST_TICKS_TO_US(time_end - time_start);
        }
        if(total_time > 0) {
            _e_block_speed[pat] = ((total_size/1024)*1000*1000)/total_time;
        }
        TRACE(1, "SECTOR DONE");
        TRACE_FLUSH();
    }
    SET_TEST_CASE_PASS(id, TEST_CASE_PERFORMANCE);
}

void _flash_test_print_result(enum HAL_FLASH_ID_T id)
{
    uint32_t pat;

    TRACE(1, "\n--------FLASH %d PERFORMANCE TEST RESULT----------\n", id);
    for(pat = 0; pat < sizeof(flash_pattern)/sizeof(flash_pattern[0]); pat ++) {
        TRACE(1, "PATTERN: 0x%02x", flash_pattern[pat]);
        TRACE(1, "\n--------------------------------------------------\n");
        TRACE(1, "CHIP ERASE TIME:      %08d (us)", _e_chip_time[pat]);
        TRACE(1, "BLOCK ERASE SPEED:    %08d (KB/s)", _e_block_speed[pat]);
        TRACE(1, "SECTOR ERASE SPEED:   %08d (KB/s)", _e_sector_speed[pat]);
        TRACE(1, "PAGE PROGRAM SPEED:   %08d (KB/s)", _w_speed[pat]);
        TRACE(1, "CACHE READ SPEED:     %08d (KB/s)", _r_speed[pat]);
        TRACE(1, "NO CACHE READ SPEED:  %08d (KB/s)", _r_nc_speed[pat]);
        TRACE(1, "\n--------------------------------------------------\n");
    }
    TRACE(1, "\n--------------------------------------------------\n");
}

int flash_test_performance(enum HAL_FLASH_ID_T id)
{
    _flash_test_performance(id);
    _flash_test_print_result(id);
    return 0;
}

