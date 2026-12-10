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

/*SRAM SHMEM_B ADDR BASE*/
#define SRAM_B03_ADDR_BASE             0x20000000 // 128kB
#define SRAM_B02_ADDR_BASE             0x20020000 // 128kB
#define SRAM_B01_ADDR_BASE             0x20040000 // 128kB
#define SRAM_B00_ADDR_BASE             0x20060000 // 128kB

#define CORE0_IDCM_SRAM_B03_ADDR_BASE  0x00360000 // 128kB
#define CORE0_IDCM_SRAM_B02_ADDR_BASE  0x00340000 // 128kB
#define CORE0_IDCM_SRAM_B01_ADDR_BASE  0x00320000 // 128kB
#define CORE0_IDCM_SRAM_B00_ADDR_BASE  0x00300000 // 128kB
#define CORE0_IDCM_SRAM_B03_SIZE       0x00020000 // 128kB
#define CORE0_IDCM_SRAM_B02_SIZE       0x00020000 // 128kB
#define CORE0_IDCM_SRAM_B01_SIZE       0x00020000 // 128kB
#define CORE0_IDCM_SRAM_B00_SIZE       0x00020000 // 128kB

#define RX_DUMP_SEL_SRAM_B03           (1 << 7)
#define RX_DUMP_SEL_SRAM_B02           (1 << 8)
#define RX_DUMP_SEL_SRAM_B01           (1 << 9)
#define RX_DUMP_SEL_SRAM_B00           (1 << 10)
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
#define RX_DUMP_SHMEM_LENGTH            16384 // sharemem dump max length = 16384

#define RX_DUMP_SHMEM_NUM               6
#define WIFI_DRV_RX_DUMP_DIG_REG_NUMS   9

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

enum rx_dump_clk_div_e {
    DIV_1 = 0,
    DIV_2 = 1,
    DIV_4 = 2,
    DIV_8 = 3,
    DIV_16 = 4,
};

enum rx_dump_mode_e {
    DIRECT_DUMP = 0,
    DSSS_ONLY_DUMP = 1,
    OFDM_ONLY_DUMP = 2,
    DSSS_OFDM_DUMP = 3,
    FCS_DUMP = 4,
    PHY_END_DUMP = 5,
    SW_TRIG_DUMP = 6,
    DIRECT_CYCLE_DUMP = 7,
    DUMP_MODE_MAX,
};

enum rx_dump_flag_e {
    RX_DUMP_SUCCESS = 0,
    RX_DUMP_FAIL = 1,
};

/* identify which sram share_b to use */
typedef enum SRAM_SHARE_NUM_E {
    SRAM_SHARE_B_03,
    SRAM_SHARE_B_02,
    SRAM_SHARE_B_01,
    SRAM_SHARE_B_00,
    SRAM_MEM_MAX,
} SRAM_SHARE_NUM;

typedef enum {
    SRAM_SHARE_B_03_DUMP_DONE,
    SRAM_SHARE_B_02_DUMP_DONE,
} SRAM_SHARE_B_DUMP_DONE;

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

void wifi_drv_rx_dump_software_trigger(void); // software-triggered dump stop

RX_DUMP_CFG wifi_drv_get_rx_dump_cfg(void);

int wifi_mem_rx_dump_finish(void);

int wifi_mem_rx_dump_start(uint8_t mem_offset, uint8_t mem_num, uint8_t mode, uint8_t pos);

int wifi_share_mem_rx_dump_start(uint8_t mode, uint8_t pos);

int wifi_share_mem_rx_dump_finish(void);

#if defined(APSRAM_ENABLE) && (1 == WIFI_DRV_RX_CYCLE_DUMP)
/* cycle dump */
#define WIFI_DRV_CYCLE_DUMP_LEN         0x400000     // Width = 4 bytes

#define WIFI_DRV_PER_DUMP_LEN           0x20000     // Bytes

#define WIFI_DRV_XDMA_PER_MOVE_LEN      0x1FFFFF8   // Bytes

#define WIFI_DRV_CYCLE_DUMP_USE_LLI     0

#define WIFI_RF_APSRAM_NC_ADDR_DELTA    0x20000000

typedef enum CYCLE_DUMP_DMA_RET_E {
    CYCLE_DUMP_DMA_OK,
    CYCLE_DUMP_DMA_LINK_ERR,
    CYCLE_DUMP_DMA_COMMON_ERR,
    CYCLE_DUMP_XDMA_ERR,
} CYCLE_DUMP_DMA_RET;

typedef struct RX_CYCLE_DUMP_CFG_S {
    uint8_t sram_dump_record;
    uint8_t cycle_trigger;
    uint8_t apsram_blocks_num;
    uint8_t per_cycle_sram_num;
    uint8_t remain_cycle_sram_num;
    uint8_t rx_cycle_dump_done;
    uint8_t rx_cycle_dump_tail;
    bool dma_move_flg_pre;
    bool dma_move_flg_cur;
    uint8_t reserve_u8[3];
    uint32_t dst_addr;
} RX_CYCLE_DUMP_CFG;

int32_t wifi_cycle_dump_start(uint8_t mem_offset, uint8_t mem_num, uint8_t mode, uint8_t pos,
                              uint32_t apsram_num);

int32_t wifi_mem_cycle_dump_finish(void);
#endif // APSRAM_ENABLE

#endif
