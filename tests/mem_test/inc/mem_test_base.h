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
#ifndef __MEM_TEST_BASE_H__
#define __MEM_TEST_BASE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "plat_types.h"
#include "mem_test_case.h"

/* Test result */
enum MEM_TEST_RESULT_T {
    MEM_TEST_PASSED,
    MEM_TEST_FAILED,
    MEM_TEST_INTERNAL_ERROR,
};

typedef struct {
    uint32_t addr;
    uint32_t errval;
    uint32_t orgval;
    uint32_t result;
} mtest_data_t;

#define MTEST_MCD_NUM     (4)
#define MTEST_MCD_IDX(id) ((id)/(sizeof(uint32_t)*8))
#define MTEST_INFO_MAX_ERRCNT           8
#define MTEST_PSRAM_INFO_NUM            4

typedef struct {
    uint32_t elapsed_time;
    uint32_t metal_id;
    uint32_t cpu_freq;
    uint32_t vcore;
    uint32_t result;
    uint32_t power_module;
    uint32_t logic_vcore;
    uint32_t ldo_vcore;
    uint32_t module_mark;
    uint32_t module_case[MTEST_MCD_NUM];
    uint32_t module_state[MTEST_MCD_NUM];
    uint32_t module_tag;
    uint32_t module_ctag[MTEST_MCD_NUM];
    uint32_t flash_mark;
    uint32_t errcnt;
    mtest_data_t errdata[MTEST_INFO_MAX_ERRCNT];
    uint32_t status;
    uint32_t trace;
    uint32_t psram_info[MTEST_PSRAM_INFO_NUM];
} mtest_info_t;

#ifdef MTEST_NO_INFO
static inline void mem_test_init_info(void){}

static inline void mem_test_dump_info(mtest_info_t *p){}

static inline void mem_test_update_info(void){}

static inline void mem_test_save_error2(uint32_t result, uint32_t addr, uint32_t errval, uint32_t orgval){}

static inline void mem_test_save_error(uint32_t addr, uint32_t errval, uint32_t orgval){}

static inline int mem_test_set_module_state(enum MTEST_MODULE_T mod,
    enum MTEST_CASE_T tc,  enum MEM_TEST_RESULT_T result){return 0;}

static inline int  mem_test_set_flash_id(uint32_t id){return 0;}

static inline void mem_test_set_module_tag(uint32_t module) { }

static inline void mem_test_set_module_case_tag(enum MTEST_CASE_T tc) { }

static inline void mem_test_normal_trace(bool enable) { }

static inline bool  mem_test_set_vcore_volt(uint16_t vcore_mv,
    uint16_t logic_vcore_mv, uint16_t ldo_mv) {return true;}

static inline bool mem_test_restore_vcore_volt(void) {return true;}

static inline void mem_test_done(enum MEM_TEST_RESULT_T result) { }

static inline void mem_test_restore_clock(void) { }

static inline void test_exit(void){}

mtest_info_t *mtest_get_mt_info(void){return NULL;}
#else
void mem_test_init_info(void);

void mem_test_dump_info(mtest_info_t *p);

void mem_test_update_info(void);

void mem_test_save_error(uint32_t addr, uint32_t errval, uint32_t orgval);

void mem_test_save_error2(uint32_t result, uint32_t addr, uint32_t errval, uint32_t orgval);

int mem_test_set_module_state(enum MTEST_MODULE_T mod,
    enum MTEST_CASE_T tc,  enum MEM_TEST_RESULT_T result);

int mem_test_set_flash_id(uint32_t id);

void mem_test_set_module_tag(enum MTEST_MODULE_T mod);

void mem_test_set_module_case_tag(enum MTEST_CASE_T tc);

void mem_test_normal_trace(bool enable);

bool mem_test_set_vcore_volt(uint16_t vcore_mv, uint16_t logic_vcore_mv, uint16_t ldo_mv);

bool mem_test_restore_vcore_volt(void);

void mem_test_done(enum MEM_TEST_RESULT_T result);

void mem_test_restore_clock(void);

void test_exit(void);

mtest_info_t *mtest_get_mt_info(void);
#endif /* MTEST_NO_INFO */

void mem_test_init_volt(void);

void mem_test_init_subsys(void);

void mem_test_init_clock(uint32_t mhz);

void mem_test_power_off_subsys(void);

void mem_test_pre_pmu_test(void);

void mem_test_run_case_by_id(enum MTEST_CASE_T case_id);

void mem_test_run_case(void);

#ifdef __cplusplus
}
#endif

#endif /* __MEM_TEST_CORE_H__ */
