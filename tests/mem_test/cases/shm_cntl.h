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

#ifndef __SHM_CNTL_H__
#define __SHM_CNTL_H__

#ifdef __cplusplus
extern "C" {
#endif

#define SHM_BLOCK_NUM  (11)
#define SHM_BLOCK_SIZE (0x20000)
#define SHM_BLOCK_KB   (SHM_BLOCK_SIZE / 0x400)
#define SHM_TOTAL_SIZE (SHM_BLOCK_SIZE * SHM_BLOCK_NUM)

#define MF_SHM 1
#define MF_FIX 0

enum SHM_BLOCK_ID_T {
    SHM_BLOCK_ID_0 = 0,
    SHM_BLOCK_ID_1,
    SHM_BLOCK_ID_2,
    SHM_BLOCK_ID_3,
    SHM_BLOCK_ID_4,
    SHM_BLOCK_ID_5,
    SHM_BLOCK_ID_6,
    SHM_BLOCK_ID_7,
    SHM_BLOCK_ID_8,
    SHM_BLOCK_ID_9,
    SHM_BLOCK_ID_10,

    SHM_BLOCK_QTY,
};

enum MEM_OWNER_T {
    MEM_OWNER_BTH = 0,
    MEM_OWNER_BTC,
    MEM_OWNER_SENS,
    MEM_OWNER_SYS,

    MEM_OWNER_NUL = 0
};

enum SYS_MEM_CFG_T {
    SYS_MEM_CFG_AXI_RAM,
    SYS_MEM_CFG_M55_ITCM,
    SYS_MEM_CFG_DSP_ITCM,
    SYS_MEM_CFG_M55_DTCM,
    SYS_MEM_CFG_DSP_DTCM
};

enum SYS_MEM_BLOCK_ID_T {
    SYS_MEM_BLOCK_ID_0,
    SYS_MEM_BLOCK_ID_1,
    SYS_MEM_BLOCK_ID_2,
    SYS_MEM_BLOCK_ID_3,
    SYS_MEM_BLOCK_ID_4,
    SYS_MEM_BLOCK_ID_5,
    SYS_MEM_BLOCK_ID_6,
    SYS_MEM_BLOCK_ID_7,
    SYS_MEM_BLOCK_ID_8,
    SYS_MEM_BLOCK_ID_9,
    SYS_MEM_BLOCK_ID_10,
    SYS_MEM_BLOCK_ID_11,
    SYS_MEM_BLOCK_ID_12,
    SYS_MEM_BLOCK_ID_13,
    SYS_MEM_BLOCK_ID_14,
    SYS_MEM_BLOCK_ID_15,
};

struct mem_desc_t {
    uint32_t start;
    uint32_t size;
    int shared;
};

#define SHM_CFG_REG_ADDR      (0x40080098)

typedef struct {
    volatile uint32_t ram_cfg_sel0      : 2;
    volatile uint32_t ram_cfg_sel1      : 2;
    volatile uint32_t ram_cfg_sel2      : 2;
    volatile uint32_t ram_cfg_sel3      : 2;
    volatile uint32_t ram_cfg_sel4      : 2;
    volatile uint32_t ram_cfg_sel5      : 2;
    volatile uint32_t ram_cfg_sel6      : 2;
    volatile uint32_t ram_cfg_sel7      : 2;
    volatile uint32_t ram_cfg_sel8      : 2;
    volatile uint32_t ram_cfg_sel9      : 2;
    volatile uint32_t ram_cfg_sel10     : 2;
    volatile uint32_t sens_ram4_cfg_sel : 1;
    volatile uint32_t sens_ram5_cfg_sel : 1;
    volatile uint32_t rsvd              : 8;
} SHM_CFG_REG_T;

#define SYS_MEM_CFG_REG_ADDR0 (0x400800DC)
#define SYS_MEM_CFG_REG_ADDR1 (0x400800E0)

typedef struct {
    volatile uint32_t blk0 : 3; //[2:0]
    volatile uint32_t blk1 : 3; //[5:3]
    volatile uint32_t blk2 : 3; //[8:6]
    volatile uint32_t blk3 : 3; //[11:9]
    volatile uint32_t blk4 : 3; //[14:12]
    volatile uint32_t blk5 : 3; //[17:15]
    volatile uint32_t blk6 : 3; //[20:18]
    volatile uint32_t blk7 : 3; //[23:21]
    volatile uint32_t blk8 : 3; //[26:24]
    volatile uint32_t blk9 : 3; //[29:27]
} SYS_MEM_CFG_REG_DC_T;

typedef struct {
    volatile uint32_t blk10 : 3; //[2:0]
    volatile uint32_t blk11 : 3; //[5:3]
    volatile uint32_t blk12 : 3; //[8:6]
    volatile uint32_t blk13 : 3; //[11:9]
    volatile uint32_t blk14 : 3; //[14:12]
    volatile uint32_t blk15 : 3; //[17:15]
    volatile uint32_t rsvd  : 14;//[31:18]
} SYS_MEM_CFG_REG_E0_T;

struct shm_desc_t {
    uint8_t id;
    uint8_t owner;
    uint8_t kbyte;
};

enum SHM_SCN_T {
    SHM_SCN_NULL,
    SHM_SCN_TWS_BTC,
    SHM_SCN_TWS_BTH,
    SHM_SCN_WTH_BTH,
    SHM_SCN_WTH_MAX,

    SHM_SCN_QTY
};

struct shm_scene_ops_t {
    enum SHM_SCN_T scn_id;
    uint8_t *scn_cfg;
    void (*power_up)(void);
    void (*power_down)(void);
};

enum SHM_PWR_DOMAIN_T {
    SHM_PWR_DOMAIN_BTH,
    SHM_PWR_DOMAIN_BTC,
    SHM_PWR_DOMAIN_SENS,
    SHM_PWR_DOMAIN_SYS,
};

void shm_init(void);

int shm_apply_scene(enum SHM_SCN_T scn);

enum SHM_SCN_T shm_get_active_scene(void);

struct shm_desc_t *shm_get_desc(enum SHM_BLOCK_ID_T shm_id);

struct mem_desc_t *shm_get_mem_desc(enum MEM_OWNER_T owner, uint8_t *num);

void shm_power_set(enum SHM_PWR_DOMAIN_T domain, uint32_t user, bool on);

void shm_config_sys_mem(enum SYS_MEM_BLOCK_ID_T id, enum SYS_MEM_CFG_T cfg);

int shm_simple_test(void);

#ifdef __cplusplus
}
#endif

#endif
