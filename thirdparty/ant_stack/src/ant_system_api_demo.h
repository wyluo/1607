/**
 ****************************************************************************************
 *
 * @file ant_system_api_demo.h
 *
 * @brief Definition of the functions used for ANT system api demo test code
 *
 * Copyright (c) 2015-2024 BES Technic.
 *
 ****************************************************************************************
 */

#ifndef ANT_SYSTEM_API_DEMO_H_
#define ANT_SYSTEM_API_DEMO_H_

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include <string.h>         // memcpy and strlen definition
#include <stdio.h>          // standard io definition
#include <stdarg.h>         // standard arg definition

/*
 * Patch TYPE DEFINITIONS
 ****************************************************************************************
 */
extern uint32_t __patch_data_start__;
extern uint32_t __patch_bss_start__;
extern uint32_t __patch_bss_end__;

extern uint32_t __patch_flash_start__;
extern uint32_t __patch_copy_size__;
extern uint32_t __patch_bss_size__;
extern uint32_t __patch_text_size__;
extern uint32_t __patch_data_size__;
extern uint32_t __patch_usr_data_size__;

extern uint32_t __patch_flash_data_start__;
extern uint32_t __patch_flash_text_start__;
extern uint32_t __patch_flash_usr_data_start__;

extern uint32_t __patch_data_start__;
extern uint32_t __patch_text_start__;
extern uint32_t __patch_usr_data_start__;

extern uint32_t __ant_core_cb_section_start__;
extern uint32_t __ant_core_cb_section_flash_start__;
extern uint32_t __ant_core_cb_section_size__;

extern uint32_t __patch_copy_info_start__;
extern uint32_t __patch_copy_info_end__;
extern uint32_t __patch_copy_info_num__;

#define _PATCH_RAM_INFO_  __attribute((section(".patch_ram_info")))
#define _PATCH_ENTRY_TABLE_  __attribute((section(".patch_entry_table")))
#define _PATCH_SEC_SIZE_INFO_  __attribute((section(".patch_sec_num_info")))
#define _PATCH_COPY_INFO_  __attribute((section(".patch_copy_info")))
#define _PATCH_MEMSET_INFO_  __attribute((section(".patch_memset_info")))
#define _PATCH_SEC_RAM_  __attribute((section(".patch_ram")))
#define _BT_HEAP_END_SEC_RAM_  __attribute((section(".bt_heap_end")))
#define _FIX_ANT_CORE_CB_RAM_  __attribute((section(".ant_core_cb")))
#define  PATCH_VARIABLE_SIZE(size)   (size | CO_BIT(31))

typedef struct
{
    uint32_t  copy_section_num;
    uint32_t  memset_section_num;
} patch_sec_num_t;

typedef struct
{
    uint32_t  ram_text_start;
    uint32_t  flash_text_start;
    uint32_t  size;
} patch_text_t;

typedef struct
{
    uint32_t  bss_start;
    uint32_t  size;
} patch_bss_t;

typedef struct
{
    uint32_t  active;
    uint32_t  source_addr;
    uint32_t  patch_addr;
} patch_entry_t;

/*
 * MACRO DEFINITIONS
 ****************************************************************************************
 */
/**
 ****************************************************************************************
 * @brief Bluetooth timestamp Clocks subtraction
 *
 * @param[in]   clock_a   1st operand value (in microseconds)
 * @param[in]   clock_b   2nd operand value (in microseconds)
 * @return      result    operation result (in microseconds)
 ****************************************************************************************
 */
#define CLK_US_SUB(clock_a, clock_b)     (((int32_t) ((clock_a) - (clock_b))))

/// Get the number of elements within an array, give also number of rows in a 2-D array
#define ARRAY_LEN(array)   (sizeof((array))/sizeof((array)[0]))

/*
 * ENUMERATION DEFINITION
 *****************************************************************************************
 */
enum ant_demo_test_sch_type
{
    ANCHOR_POINT_TX_TYPE,
    SUB_TX_TYPE,
    ANCHOR_POINT_RX_TYPE,
    SUB_RX_TYPE,
    SEARCH_RX_TYPE,
};

enum data_msg_type
{
    BROADCAST_DATA_TYPE = 0x0A,
    ACKNOWLEDEGED_DATA_TYPE = 0xAA,
    SLAVE_BROADCAST_DATA_TYPE = 0x02,
    SLAVE_ACKNOWLEDEGED_DATA_TYPE = 0xA2,
    ACK_RSP_DATA_TYPE = 0xF2,
    BURST_DATA_TYPE = 0x8A,
    BURST_RSP_DATA_TYPE = 0x84,
};

enum burst_rsp_type
{
    ACK_BURST_RSP_DATA_TYPE0 = 0xC2,
    ACK_BURST_RSP_DATA_TYPE1 = 0xD2,
    ACK_BURST_RSP_DATA_END0  = 0xE2,
    ACK_BURST_RSP_DATA_END1  = 0xF2,
};


struct ant_demo_sch_env_t
{
    antsys_sched_params_t sch_params;
    uint32_t last_anchor_point;
    uint32_t last_sch_time;
    uint16_t sub_sch_space;
    uint16_t rx_win_size;
    uint8_t current_sch_type;
    uint8_t next_sch_type;
};

/*
 * LOCAL FUNCTIONS DECLARATION
 *****************************************************************************************
 */
void ant_swdiag_set(uint32_t value);

void ant_swdiag_clear(uint32_t value);

void run_stack_task(void);

_FIX_ANT_CORE_CB_RAM_ void antsys_core_callbacks_init(void);
#endif // ANT_SYSTEM_API_DEMO
