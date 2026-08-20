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
#ifndef __SYSTEM_UTILS_H__
#define __SYSTEM_UTILS_H__

#include "cmsis.h"

#ifdef __cplusplus
extern "C" {
#endif

__STATIC_FORCEINLINE void GotBaseInit(void)
{
#if defined(__PIE__) && !defined(__ARMCC_VERSION)
    asm volatile(
        "ldr r9, =__got_info_start \n"
        "b 1f \n"
        ".pool \n"
        "1: \n");
#endif
}

void boot_init_boot_sections(void);

void boot_init_sram_sections(void);

void boot_init_psram_sections(void);

void boot_init_sram_sections_cp(int load_code);

int subsys_check_boot_struct(uint32_t boot_struct_addr, uint32_t *code_start_addr);

void boot_init_rom_in_flash(void);

__STATIC_FORCEINLINE int32_t ftoi_nearest(float f)
{
    return (f >= 0) ? (int32_t)(f + 0.5) : (int32_t)(f - 0.5);
}

__STATIC_FORCEINLINE uint32_t unsigned_range_value_map(uint32_t from_val, uint32_t from_min, uint32_t from_max, uint32_t to_min, uint32_t to_max)
{
    if (from_val <= from_min) {
        return to_min;
    }
    if (from_val >= from_max) {
        return to_max;
    }
    return ((from_val - from_min) * (to_max - to_min) + (from_max - from_min) / 2) / (from_max - from_min) + to_min;
}

//-------------------------------------------------------------------
// Mutex flag
//-------------------------------------------------------------------

typedef bool MUTEX_FLAG_T;

int mutex_flag_lock(MUTEX_FLAG_T *flag);

void mutex_flag_unlock(MUTEX_FLAG_T *flag);

//-------------------------------------------------------------------
// Some simple math functions
//-------------------------------------------------------------------

float db_to_float(float db);

uint32_t get_msb_pos(uint32_t val);

uint32_t get_lsb_pos(uint32_t val);

uint32_t integer_sqrt(uint32_t val);

uint32_t integer_sqrt_nearest(uint32_t val);

// --------------------------------
// Calendar time conversion functions
// --------------------------------

struct RTC_CALENDAR_FORMAT_T {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t week;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
};

uint8_t rtc_calendar_is_invalid(struct RTC_CALENDAR_FORMAT_T *calendar, const bool check_real_week);

int rtc_is_leap_year(unsigned int year);

uint32_t rtc_calendar_to_unix(struct RTC_CALENDAR_FORMAT_T *calendar);

void rtc_unix_to_calendar(uint32_t *unix, struct RTC_CALENDAR_FORMAT_T *calendar);

void open_irq_history(void);

void print_irq_history(void);

#ifdef __cplusplus
}
#endif

#endif /* __SYSTEM_UTILS_H__ */
