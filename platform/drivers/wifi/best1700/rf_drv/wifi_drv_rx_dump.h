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
#ifndef __WIFI_DRV_RX_DUMP_H__
#define __WIFI_DRV_RX_DUMP_H__
#include "plat_addr_map.h"

/*SRAM ADDR BASE*/
#define SRAM7_ADDR_BASE                 0x226E0000 // 128kB
#define SRAM8_ADDR_BASE                 0x22700000 // 128kB
#define SRAM9_ADDR_BASE                 0x22720000 // 128kB
#define SRAM10_ADDR_BASE                0x22740000 // 128kB
#define RX_DUMP_MEM_SEL_SRAM7           (1 << 7)   //0x226E0000 -> 0x226FFFFF
#define RX_DUMP_MEM_SEL_SRAM8           (1 << 8)   //0x22700000 -> 0x2271FFFF
#define RX_DUMP_MEM_SEL_SRAM9           (1 << 9)   //0x22720000 -> 0x2273FFFF
#define RX_DUMP_MEM_SEL_SRAM10          (1 << 10)  //0x22740000 -> 0x2275FFFF
#define RX_DUMP_SRAM_NUM                4
/*SHAREMEN ADDR BASE*/
#define SHMEM_MODE_OFFSET               0x8000
#define SHMEM0_ADDR_BASE                0x72030000 // 32kB
#define SHMEM4_ADDR_BASE                0x72038000 // 32kB
#define SHMEM5_ADDR_BASE                0x72040000 // 8kB
#define SHMEM6_ADDR_BASE                0x72042000 // 8kB
#define SHMEM7_ADDR_BASE                0x72044000 // 4kB
#define SHMEM8_ADDR_BASE                0x72046000 // 4kB
#define SHMEM9_ADDR_BASE                0x72047000 // 4kB
#define RX_DUMP_MEM_SEL_SHMEM4          (1 << 4) //0x72038000 -> 0x7203FFFF
#define RX_DUMP_MEM_SEL_SHMEM5          (1 << 5) //0x72040000 -> 0x72041FFF
#define RX_DUMP_MEM_SEL_SHMEM6          (1 << 6) //0x72042000 -> 0x72043FFF
#define RX_DUMP_MEM_SEL_SHMEM7          (1 << 7) //0x72044000 -> 0x72045FFF
#define RX_DUMP_MEM_SEL_SHMEM8          (1 << 8) //0x72046000 -> 0x72046FFF
#define RX_DUMP_MEM_SEL_SHMEM9          (1 << 9) //0x72047000 -> 0x72047FFF
#define RX_DUMP_SHMEM_NUM               6
#define WIFI_DRV_RX_DUMP_DIG_REG_NUMS   14

enum rx_dump_source_e {
    RX_DUMP_SRAM_MEM = 0,
    RX_DUMP_SHARE_MEM = 1,
    RX_DUMP_SOURCE_MAX,
};

enum rx_dump_date_type_e {
    IQ_320M = 0,
    IQ_HBFOUT = 1,
    IQ_CICOUT = 2,
    IQ_20M_PRIMARY = 3,
    IQ_20M_SECONDARY = 4,
    IQ_40M = 5,
    IQ_80M = 6,
};

enum rx_dump_mode_e {
    DIRECT_DUMP = 0,
    DSSS_ONLY_DUMP = 1,
    OFDM_ONLY_DUMP = 2,
    DSSS_OFDM_DUMP = 3,
    FCS_DUMP = 4,
    PHY_END_DUMP = 5,
    DUMP_MODE_MAX,
};

enum rx_dump_flag_e {
    RX_DUMP_SUCCESS = 0,
    RX_DUMP_FAIL = 1,
};

typedef struct RX_DUMP_CFG_S {
    uint32_t rx_dump_source : 2;
    uint32_t rx_dump_sram_mem_sel : 16;
    uint32_t rx_dump_share_mem_sel : 16;
    uint32_t rx_dump_start_addr : 32;
    uint32_t rx_dump_end_addr : 32;
    uint32_t rx_dump_print_start_location : 32;
    uint32_t rx_dump_mode_sel : 4;
    uint32_t rx_dump_data_type_sel : 4;
    uint32_t rx_dump_clk_div : 4;
    uint32_t rx_dump_flag : 1;
} RX_DUMP_CFG;

void wifi_drv_reg_pre(uint16_t wifi_drv_anareg[][2], uint16_t ana_reg_size, uint32_t wifi_drv_digreg[][2], uint16_t dig_reg_size);
void wifi_drv_reg_post(uint16_t wifi_drv_anareg[][2], uint16_t ana_reg_size, uint32_t wifi_drv_digreg[][2], uint16_t dig_reg_size);
void wifi_drv_reg_debug(uint16_t debug_info,uint16_t wifi_drv_anareg[][2], uint16_t ana_reg_size, uint32_t wifi_drv_digreg[][2], uint16_t dig_reg_size);

void wifi_drv_rx_dump_start(RX_DUMP_CFG* rx_dump_cfg);
void wifi_drv_rx_dump_stop(RX_DUMP_CFG* rx_dump_cfg);

RX_DUMP_CFG wifi_drv_get_rx_dump_cfg(void);
#endif
