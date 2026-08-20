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
#include "string.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_chipid.h"
#include "hal_sysfreq.h"
#include "hal_psc.h"
#include "pmu.h"
#include "analog.h"
#include "mem_test.h"
#include "mem_test_case.h"
#include "mem_test_base.h"
#include "norflash_test.h"
#include "hal_norflash.h"

#define MT_INFO_INIT_DONE   (0xBEEF)
#define MT_INFO_UPDATE_DONE (0xCAFE)
#define MOD_BIT_MASK(pos) (1<<((pos)%(sizeof(uint32_t)*8)))
#define DEF_MTEST_VCORE       900
#define DEF_MTEST_LOGIC_VCORE 900
#define DEF_MTEST_LDO_VCORE   900

#ifdef MTEST_DYN_VOLT
#ifdef MTEST_VOLT
#define MTEST_DYN_VCORE_MV       (MTEST_VOLT*1000)
#define MTEST_DYN_LOGIC_VCORE_MV (MTEST_LOGIC_VCORE*1000)
#ifdef MTEST_LDO_VCORE
#define MTEST_DYN_LDO_VCORE_MV   (MTEST_LDO_VCORE*1000)
#else
#define MTEST_DYN_LDO_VCORE_MV   (MTEST_VOLT*1000)
#endif
#else
#define MTEST_DYN_VCORE_MV       (DEF_MTEST_VCORE)
#define MTEST_DYN_LOGIC_VCORE_MV (DEF_MTEST_LOGIC_VCORE)
#define MTEST_DYN_LDO_VCORE_MV   (DEF_MTEST_LDO_VCORE)
#endif
#endif

#ifdef BTH_RAM_BASE
#define MTEST_INFO_BASE (BTH_RAM_BASE)
#else
#define MTEST_INFO_BASE (RAM_BASE)
#endif

static uint32_t g_statis_time = 0;
#define MEM_TEST_STATIS_TIME_START(p) (g_statis_time = hal_sys_timer_get())
#define MEM_TEST_STATIS_TIME_END(p) \
    TRACE(1,"[%s]: cost %5u ms", p->name, TICKS_TO_MS(flash_hal_sys_timer_get() - g_statis_time));

static bool mt_info_inited = false;

static mtest_info_t mt_info = {0};

mtest_info_t *mtest_get_mt_info(void)
{
    return &mt_info;
}

void mem_test_dump_info(mtest_info_t *p)
{
    uint32_t i;

    if (p->trace) {
        TR_INFO(0, "MEM TEST INIT INFO:");
        TR_INFO(0, "INFO_BASE: 0x%x",MTEST_INFO_BASE);
        TR_INFO(0, "[%08x] elapsed_time: %d ms",  (uint32_t)&(p->elapsed_time),p->elapsed_time);
        TR_INFO(0, "[%08x] metal_id    : 0x%x",   (uint32_t)&(p->metal_id    ),p->metal_id    );
        TR_INFO(0, "[%08x] cpu_freq    : %d Hz",  (uint32_t)&(p->cpu_freq    ),p->cpu_freq    );
        TR_INFO(0, "[%08x] vcore       : %d mV",  (uint32_t)&(p->vcore       ),p->vcore       );
        TR_INFO(0, "[%08x] result      : 0x%x",   (uint32_t)&(p->result      ),p->result      );
        TR_INFO(0, "[%08x] power_module: %d",     (uint32_t)&(p->power_module),p->power_module);
        TR_INFO(0, "[%08x] logic_vcore : %d mV",  (uint32_t)&(p->logic_vcore ),p->logic_vcore );
        TR_INFO(0, "[%08x] ldo_vcore   : %d mV",  (uint32_t)&(p->ldo_vcore   ),p->ldo_vcore   );
        TR_INFO(0, "[%08x] module_mark : 0x%x",   (uint32_t)&(p->module_mark ),p->module_mark );
        for (i = 0; i < MTEST_MCD_NUM; i++) {
            TR_INFO(0, "[%08x] module_case : 0x%x",   (uint32_t)&(p->module_case[i]),p->module_case[i]);
        }
        for (i = 0; i < MTEST_MCD_NUM; i++) {
            TR_INFO(0, "[%08x] module_state: 0x%x",   (uint32_t)&(p->module_state[i]),p->module_state[i]);
        }
        TR_INFO(0, "[%08x] module_tag  : 0x%x",   (uint32_t)&(p->module_tag  ),p->module_tag  );
        for (i = 0; i < MTEST_MCD_NUM; i++) {
            TR_INFO(0, "[%08x] module_ctag : 0x%x",   (uint32_t)&(p->module_ctag[i]),p->module_ctag[i]);
        }
        TR_INFO(0, "[%08x] flash_mark  : 0x%x",   (uint32_t)&(p->flash_mark  ),p->flash_mark  );
        TR_INFO(0, "[%08x] errcnt      : 0x%x",   (uint32_t)&(p->errcnt      ),p->errcnt      );
        TR_INFO(0, "[%08x] status      : 0x%x",   (uint32_t)&(p->status      ),p->status      );
        TR_INFO(0, "[%08x] trace       : 0x%x",   (uint32_t)&(p->trace       ),p->trace       );
        TR_INFO(0, "[%08x] psram0_info : 0x%x",   (uint32_t)&(p->psram_info[0]),p->psram_info[0]);
        TR_INFO(0, "[%08x] psram1_info : 0x%x",   (uint32_t)&(p->psram_info[1]),p->psram_info[1]);

        if ((p->result & 0xFFFF) == 0xFA11) {
            TR_INFO(0, "ERROR DATA INFO:");
            for(i = 0; i < p->errcnt; i++) {
                TR_INFO(3,"erraddr=%x, errval=%x, orgval=%x, result=%d",
                        p->errdata[i].addr,
                        p->errdata[i].errval,
                        p->errdata[i].orgval,
                        p->errdata[i].result);
            }
        }
        TR_INFO(0, "DONE.");
    } else {
        MT_TRACE(0, "MEM TEST FINAL INFO:");
        MT_TRACE(0, "LOCATION ADDR: 0x%x", MTEST_INFO_BASE);
        MT_TRACE(0, "[%08x] elapsed_time: %d ms",  (uint32_t)&(p->elapsed_time),p->elapsed_time);
        MT_TRACE(0, "[%08x] metal_id    : 0x%x",   (uint32_t)&(p->metal_id    ),p->metal_id    );
        MT_TRACE(0, "[%08x] cpu_freq    : %d Hz",  (uint32_t)&(p->cpu_freq    ),p->cpu_freq    );
        MT_TRACE(0, "[%08x] vcore       : %d mV",  (uint32_t)&(p->vcore       ),p->vcore       );
        MT_TRACE(0, "[%08x] result      : 0x%x",   (uint32_t)&(p->result      ),p->result      );
        MT_TRACE(0, "[%08x] power_module: %d",     (uint32_t)&(p->power_module),p->power_module);
        MT_TRACE(0, "[%08x] logic_vcore : %d mV",  (uint32_t)&(p->logic_vcore ),p->logic_vcore );
        MT_TRACE(0, "[%08x] ldo_vcore   : %d mV",  (uint32_t)&(p->ldo_vcore   ),p->ldo_vcore   );
        MT_TRACE(0, "[%08x] module_mark : 0x%x",   (uint32_t)&(p->module_mark ),p->module_mark );
        for (i = 0; i < MTEST_MCD_NUM; i++) {
            MT_TRACE(0, "[%08x] module_case : 0x%x",   (uint32_t)&(p->module_case[i]),p->module_case[i]);
        }
        for (i = 0; i < MTEST_MCD_NUM; i++) {
            MT_TRACE(0, "[%08x] module_state: 0x%x",   (uint32_t)&(p->module_state[i]),p->module_state[i]);
        }
        MT_TRACE(0, "[%08x] module_tag  : 0x%x",   (uint32_t)&(p->module_tag  ),p->module_tag  );
        for (i = 0; i < MTEST_MCD_NUM; i++) {
            MT_TRACE(0, "[%08x] module_ctag : 0x%x",   (uint32_t)&(p->module_ctag[i] ),p->module_ctag[i]);
        }
        MT_TRACE(0, "[%08x] flash_mark  : 0x%x",   (uint32_t)&(p->flash_mark  ),p->flash_mark  );
        MT_TRACE(0, "[%08x] errcnt      : 0x%x",   (uint32_t)&(p->errcnt      ),p->errcnt      );
        MT_TRACE(0, "[%08x] status      : 0x%x",   (uint32_t)&(p->status      ),p->status      );
        MT_TRACE(0, "[%08x] trace       : 0x%x",   (uint32_t)&(p->trace       ),p->trace       );
        MT_TRACE(0, "[%08x] psram0_info : 0x%x",   (uint32_t)&(p->psram_info[0]),p->psram_info[0]);
        MT_TRACE(0, "[%08x] psram1_info : 0x%x",   (uint32_t)&(p->psram_info[1]),p->psram_info[1]);

        if ((p->result & 0xFFFF) == 0xFA11) {
            MT_TRACE(0, "ERROR DATA INFO:");
            for(i = 0; i < p->errcnt; i++) {
                MT_TRACE(3,"erraddr=%x, errval=%x, orgval=%x, result=%d",
                        p->errdata[i].addr,
                        p->errdata[i].errval,
                        p->errdata[i].orgval,
                        p->errdata[i].result);
            }
        }
        MT_TRACE(0, "DONE.");
    }
}

void mem_test_init_info(void)
{
    uint32_t mod_mark = 0, mod_case = 0;
    uint32_t mod_case_ext[MTEST_MCD_NUM] = {0};

    TR_INFO(0, "%s: start", __func__);

    if (mt_info_inited) {
        mt_info.cpu_freq = hal_sys_timer_calc_cpu_freq(5,0);
        return;
    }
    memset((void *)&mt_info, 0x0, sizeof(mtest_info_t));

    mt_info.elapsed_time = TICKS_TO_MS(hal_sys_timer_get());
    mt_info.metal_id = hal_get_chip_metal_id();
    mt_info.cpu_freq = hal_sys_timer_calc_cpu_freq(5,0);

#if defined(MTEST_VOLT)
    mt_info.vcore = MTEST_VOLT * 1000;
#else
    mt_info.vcore = DEF_MTEST_VCORE;
#endif

#if defined(MTEST_LOGIC_VCORE)
    mt_info.logic_vcore = MTEST_LOGIC_VCORE * 1000;
#else
    mt_info.logic_vcore = DEF_MTEST_LOGIC_VCORE;
#endif

#if defined(MTEST_LDO_VCORE)
    mt_info.ldo_vcore = MTEST_LDO_VCORE * 1000;
#else
    mt_info.ldo_vcore = DEF_MTEST_LDO_VCORE;
#endif

#ifdef LDO_MODE
    mt_info.power_module = 0;
#elif defined(DIG_DCDC_MODE)
    mt_info.power_module = 1;
#elif defined(ANA_DCDC_MODE)
    mt_info.power_module = 2;
#else
#error "mem test not support the power mode"
#endif

    ASSERT(MTEST_MODULE_QTY < 32, "%s: MTEST_MODULE_QTY out of range!", __func__);
    ASSERT(MTEST_CASE_QTY < (MTEST_MCD_NUM*32), "%s: MTEST_CASE_QTY out of range!", __func__);

#if defined(CPU_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_CPU);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CPU);
#endif
#if defined(BTHCI_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_BTHCI);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_BTHCI);
#endif
#if defined(GPADC_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_GPADC);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_GPADC);
#endif
#if defined(SLEEP_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_SLEEP);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SLEEP);
#endif
#if defined(NORFLASH_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_NORFLASH);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_NORFLASH_CID);
#if defined(NORFLASH_SCRATCH_TEST) \
    || defined(NORFLASH_FULL_CHIP_SCRATCH_TEST) \
    || defined(NORFLASH_FULL_CHIP_SW_SCRATCH_TEST)
    mod_case |= MOD_BIT_MASK(MTEST_CASE_NORFLASH_SCRATCH);
#endif
#if !defined(NORFLASH_SKIP_CE_TEST)
    mod_case |= MOD_BIT_MASK(MTEST_CASE_NORFLASH_CE_RD);
#endif
#endif /* NORFLASH_TEST */
#if defined(CLOCK_BBPLL_CALIB)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_BBPLL_CALIB);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_BBPLL_CALIB);
#endif

#if defined(MTEST_MEM)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_SRAM);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SRAM_DATA_BUS);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SRAM_ADDR_BUS);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SRAM_RW32);
#if defined(MTEST_FULL)
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SRAM_RW16);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SRAM_RW8);
#if !defined(MTEST_NO_BIT_SCAN)
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SRAM_BIT_SCAN);
#endif
#endif /* MTEST_FULL */
#endif /* MTEST_MEM */

#ifdef CP_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_CP);
#ifdef CP_MEM_TEST
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_MEM_DATA_BUS);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_MEM_ADDR_BUS);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_MEM_RW32);
#ifdef CP_MEM_FULL
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_MEM_RW16);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_MEM_RW8);
#endif
#endif
#ifdef CP_CPU_TEST
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_CPU);
#endif
#ifdef CP_IRQ_TEST
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_IRQ);
#endif
#ifdef CP_TICK_TEST
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_TICK);
#endif
#ifdef CP_SLEEP_TEST
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CP_SLEEP);
#endif
#endif

#ifdef SPI_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_SPI);
#ifdef SPI_IRQ_TEST
    mod_case |= MOD_BIT_MASK(MTEST_CASE_SPI_IRQ);
#endif
#endif

#ifdef PSRAM_PROD_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_PSRAM);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_PSRAM_RW32);
#ifdef PSRAM_PROD_FULL
    mod_case |= MOD_BIT_MASK(MTEST_CASE_PSRAM_RW16);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_PSRAM_RW8);
#endif
#endif

#ifdef AUDIO_OUTPUT_DC_PROD_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_CODEC);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_CODEC_DAC_DC);
#endif
#ifdef IQ_CALI_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_BT);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_BT_IQ_CALI);
#endif
#ifdef GRAPHIC_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_GRAPHIC);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_GRAPHIC_DSI);
#endif
#ifdef SINGLE_UART_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_SINGLE_UART);
    mod_case |= MOD_BIT_MASK(MTEST_CASE_UART_TRANS);
#endif

    mod_case_ext[0] = mod_case;
#ifdef MULTI_CORE_TEST
#ifdef PT_CLI_SENS
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_SENS);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_SENS_SRAM)] |= MOD_BIT_MASK(MTEST_CASE_SENS_SRAM);
#endif
#ifdef PT_CLI_BTH
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_BTH);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_BTH_SRAM)] |= MOD_BIT_MASK(MTEST_CASE_BTH_SRAM);
#endif
#ifdef PT_CLI_DSP
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_DSP);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_DSP_SRAM)] |= MOD_BIT_MASK(MTEST_CASE_DSP_SRAM);
#endif
#endif

#if defined(SPI_TEST) && defined(PMU_ITF_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_SPI);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_PMU_ITF)] |= MOD_BIT_MASK(MTEST_CASE_PMU_ITF);
#endif

#ifdef CAP_SENS_ITF_TEST
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_CAP_ITF);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_CAP_ITF)] |= MOD_BIT_MASK(MTEST_CASE_CAP_ITF);
#endif

#if defined(DMA_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_DMA);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_DMA_XFER)] |= MOD_BIT_MASK(MTEST_CASE_DMA_XFER);
#endif

#if defined(NORFLASH_TEST) && defined(NORFLASH_RAND_ACCESS_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_NORFLASH);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_NORFLASH_RAND_ACCESS)] |= MOD_BIT_MASK(MTEST_CASE_NORFLASH_RAND_ACCESS);
#endif

#if defined(PMU_WDT_LOAD_TEST)
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_PMU);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_PMU_WDT)] |= MOD_BIT_MASK(MTEST_CASE_PMU_WDT);
#endif

#ifdef PSRAM_WINDOW_TEST_FT
    mod_mark |= MOD_BIT_MASK(MTEST_MODULE_PSRAM);
    mod_case_ext[MTEST_MCD_IDX(MTEST_CASE_PSRAM_WINDOW)] |= MOD_BIT_MASK(MTEST_CASE_PSRAM_WINDOW);
#endif

    uint32_t i;
    for (i = 0; i < MTEST_MCD_NUM; i++) {
        mt_info.module_case[i]  = mod_case_ext[i];
        mt_info.module_state[i] = 0;
        mt_info.module_ctag[i]  = 0;
    }
    mt_info.module_mark = mod_mark;
    mt_info.module_tag  = 0;
    mt_info.status      = MT_INFO_INIT_DONE;
    mt_info.trace       = 1;

    mt_info_inited = true;

    mem_test_dump_info(&mt_info);
}

void mem_test_save_error2(uint32_t result, uint32_t addr, uint32_t errval, uint32_t orgval)
{
    uint32_t errcnt = mt_info.errcnt;

    if (errcnt < MTEST_INFO_MAX_ERRCNT) {
        mt_info.errdata[errcnt].addr   = addr;
        mt_info.errdata[errcnt].errval = errval;
        mt_info.errdata[errcnt].orgval = orgval;
        mt_info.errdata[errcnt].result = result;
        mt_info.errcnt++;
    }
}

void mem_test_save_error(uint32_t addr, uint32_t errval, uint32_t orgval)
{
    mem_test_save_error2(1, addr, errval, orgval);
}

int mem_test_set_module_state(enum MTEST_MODULE_T mod,
    enum MTEST_CASE_T test_case,  enum MEM_TEST_RESULT_T result)
{
    int ret = 0;
    uint32_t mod_mark, mod_case, mod_state;
    uint32_t idx = MTEST_MCD_IDX(test_case);
    uint32_t trc = mt_info.trace;

    mod_mark  = mt_info.module_mark;
    mod_case  = mt_info.module_case[idx];
    mod_state = mt_info.module_state[idx];

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 2)
    if (trc) {
        TR_INFO(0, "SET: m=%d,c=%d,r=%d", mod, test_case, result);
    } else {
        MT_TRACE(0, "SET: m=%d,c=%d,r=%d", mod, test_case, result);
    }
#endif
    if (!(mod_mark & MOD_BIT_MASK(mod))) {
        ret = -1;
        goto _fail;
    }
    if (!(mod_case & MOD_BIT_MASK(test_case))) {
        ret = -2;
        goto _fail;
    }
    if (result == MEM_TEST_PASSED) {
        mod_state |= (MOD_BIT_MASK(test_case));
    } else {
        mod_state &= ~(MOD_BIT_MASK(test_case));
    }
    mt_info.module_mark = mod_mark;
    mt_info.module_case[idx] = mod_case;
    mt_info.module_state[idx] = mod_state;
    return 0;

_fail:
    if (trc) {
        TR_INFO(0, "mod=%d, test_case=%d, result=%d", mod, test_case, result);
        TR_INFO(0, "[%s]: error, ret=%d, m=%x,c=%x,s=%x", __func__, ret, mod_mark, mod_case, mod_state);
    } else {
        MT_TRACE(0, "mod=%d, test_case=%d, result=%d", mod, test_case, result);
        MT_TRACE(0, "[%s]: error, ret=%d, m=%x,c=%x,s=%x", __func__, ret, mod_mark, mod_case, mod_state);
    }
    return ret;
}

int mem_test_set_flash_id(uint32_t id)
{
    uint32_t flash_mark = mt_info.flash_mark;

    flash_mark |= (1<<id);
#ifdef FLASH_DUAL_CHIP
    if (FLASH_IS_DUAL_CHIP(id)) {
        flash_mark |= (1<<(31 - id));
    }
#endif

    mt_info.flash_mark = flash_mark;
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 2)
    if (mt_info.trace) {
        TR_INFO(0, "%s: update flash_mark=%x", __func__, flash_mark);
    } else {
        MT_TRACE(0, "%s: update flash_mark=%x", __func__, flash_mark);
    }
#endif
    return 0;
}

void mem_test_set_module_tag(enum MTEST_MODULE_T mod)
{
    mt_info.module_tag = MOD_BIT_MASK(mod);
}

void mem_test_set_module_case_tag(enum MTEST_CASE_T tc)
{
    mt_info.module_ctag[MTEST_MCD_IDX(tc)] = MOD_BIT_MASK(tc);
}

void mem_test_normal_trace(bool enable)
{
    mt_info.trace = enable ? 1 : 0;
}

void mem_test_update_info(void)
{
    uint32_t ms = TICKS_TO_MS(hal_sys_timer_get());
    bool error = false;

    mt_info.elapsed_time = ms - mt_info.elapsed_time;
    if (mt_info.errcnt > 0) {
        error = true;
    }
    if (hal_cmu_simu_get_val() != 0x9A55) {
        error = true;
    }
    if (error) {
        uint32_t freq = hal_sys_timer_calc_cpu_freq(5,0);
        mt_info.cpu_freq = freq;
    }
    mt_info.result = error ? 0xFA11 : 0x9A55;
    mt_info.status = MT_INFO_UPDATE_DONE;

    *(volatile mtest_info_t *)MTEST_INFO_BASE = mt_info;
    __ISB();

    mem_test_dump_info((mtest_info_t *)MTEST_INFO_BASE);

#ifdef MTEST_CLK_OUT
    mem_test_restore_clock();
    mem_test_restore_vcore_volt();
    mem_test_misc_handler(0);
#endif
}

void test_exit(void)
{
#ifndef MTEST_NO_TRACE
    uint32_t ticks;

    ticks = MS_TO_TICKS(10);
#ifdef PROGRAMMER
    hal_sys_timer_delay(ticks);
#else
    flash_hal_sys_timer_delay(ticks);
#endif
#endif

    hal_iomux_set_analog_i2c();

    SAFE_PROGRAM_STOP();
}

void WEAK hal_psc_bt_enable(void) {}

#ifdef MTEST_DYN_VOLT
void mem_test_init_volt(void)
{
    uint16_t vcore_mv = MTEST_DYN_VCORE_MV;
    uint16_t logic_vcore_mv = MTEST_DYN_LOGIC_VCORE_MV;
    uint16_t ldo_vcore_mv = MTEST_DYN_LDO_VCORE_MV;
    bool success;

    success = mem_test_set_vcore_volt(vcore_mv, logic_vcore_mv, ldo_vcore_mv);
    if (!success) {
        TR_INFO(0, "%s: bad vcore_mv=%d, logic_vcore_mv=%d, ldo_vcore_mv=%d", __func__, vcore_mv, logic_vcore_mv, ldo_vcore_mv);
        hal_cmu_simu_fail();
        test_exit();
    }
    TR_INFO(0, "VCORE=%d mV, LOGIC VCORE=%d mV, LDO_VCORE=%d mV", vcore_mv, logic_vcore_mv, ldo_vcore_mv);
}

bool mem_test_set_vcore_volt(uint16_t vcore_mv, uint16_t logic_vcore_mv, uint16_t ldo_mv)
{
    bool success;

    hal_sys_timer_delay(MS_TO_TICKS(2));
    success = pmu_dig_set_volt_value(vcore_mv, logic_vcore_mv, ldo_mv);
    hal_sys_timer_delay(MS_TO_TICKS(8));

    return success;
}

bool mem_test_restore_vcore_volt(void)
{
    uint16_t vcore_mv = MTEST_DYN_VCORE_MV;
    uint16_t logic_vcore_mv = MTEST_DYN_LOGIC_VCORE_MV;
    bool success;

    success = mem_test_set_vcore_volt(vcore_mv, logic_vcore_mv, vcore_mv);
    if (!success) {
        hal_cmu_simu_fail();
        test_exit();
    }
    return success;
}

#endif

void mem_test_init_subsys(void)
{
#if defined(BT_RAM_BASE) || defined(BT_EXCH_MEM_BASE)
    hal_psc_bt_enable();
    hal_cmu_bt_clock_enable();
    hal_cmu_bt_reset_clear();
    hal_cmu_reset_set(HAL_CMU_MOD_BTCPU);
#endif
#if defined(WIFI_RAM_BASE) || defined(WIFI_PAS_RAM_BASE)
    hal_psc_wifi_enable();
    hal_cmu_wifi_clock_enable();
    hal_cmu_wifi_reset_clear();
    hal_cmu_reset_set(HAL_CMU_MOD_WFCPU);
#endif
#if defined(RAMSENS_BASE) || defined(SENS_RAM_BASE)
    hal_psc_sens_enable();
    hal_cmu_sens_clock_enable();
    hal_cmu_sens_reset_clear();
#endif
#ifdef BTH_RAM_BASE
    hal_psc_bth_enable();
    hal_cmu_bth_clock_enable();
    hal_cmu_bth_reset_clear();
#endif
#if 0
    hal_psc_sys_dsp_enable();
    hal_cmu_dsp_clock_enable();
//    hal_cmu_dsp_reset_clear();
#endif
}

void mem_test_power_off_subsys(void)
{
#if defined(BTH_RAM_BASE) && !defined(CHIP_SUBSYS_BTH)
    hal_cmu_bth_reset_set();
    hal_cmu_bth_clock_disable();
    hal_psc_bth_disable();
#endif
}

static void mem_test_setup_clock(uint32_t mhz)
{
    enum HAL_CMU_FREQ_T freq;

    /* init system clock */
    if (mhz <= 26) {
        freq = HAL_CMU_FREQ_26M;
    } else if (mhz <= 52) {
        freq = HAL_CMU_FREQ_52M;
    } else if (mhz <= 78) {
        freq = HAL_CMU_FREQ_78M;
    } else if (mhz <= 104) {
        freq = HAL_CMU_FREQ_104M;
    } else {
        freq = HAL_CMU_FREQ_208M;
    }
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, freq);

#ifdef DEBUG
    TR_INFO(0, "SYS_FREQ: mhz=%u / CMU_FREQ=%d / REAL=%u", mhz, freq, hal_sys_timer_calc_cpu_freq(5, 0));
#endif
}

void mem_test_restore_clock(void)
{
    mem_test_setup_clock(MTEST_CLK_MHZ);
}

void mem_test_init_clock(uint32_t mhz)
{
    mem_test_setup_clock(mhz);

    /* Set VCORE and Logic VCORE voltage */
#ifdef MTEST_DYN_VOLT
    mem_test_init_volt();
#endif
}

void mem_test_pre_pmu_test(void)
{
#ifdef NORFLASH_SIMPLE_TEST
#ifdef BTH_RAM_BASE
    hal_psc_bth_enable();
    hal_cmu_bth_clock_enable();
    hal_cmu_bth_reset_clear();
#endif
    mem_test_init_info();

    norflash_simple_test(NULL);
#endif
}

static int mem_test_call_case(MTEST_CASE_INST_T *p)
{
    int err = 0;

    hal_cmu_simu_tag(p->mod);
    mem_test_set_module_tag(p->mod);
    mem_test_set_module_case_tag(p->cid);

    err = mtest_case_run(p);
    if (err) {
        mtest_case_dump(p);
        TRACE(0, "################ [%s]: TEST ERROR, err=%d", p->name, err);
        hal_cmu_simu_fail();
        mem_test_save_error2(err, 0, p->ecode, 0);
        mem_test_set_module_state(p->mod, p->cid, MEM_TEST_FAILED);
        mem_test_update_info();
        test_exit();
    }
    mem_test_set_module_state(p->mod, p->cid, MEM_TEST_PASSED);
    TRACE(0, ">>>>>>>>>>>>>>>>>>>>>>>> [%s]: TEST SUCCESS", p->name);
    return err;
}

void mem_test_run_case_by_id(enum MTEST_CASE_T case_id)
{
    uint32_t num = 0, i;
    MTEST_CASE_INST_T **list = NULL;
    MTEST_CASE_INST_T *p = NULL;
    int find = 0;

    TRACE(0, "[%s]: start", __func__);

    mtest_case_init();
    mtest_case_get(&list, &num);

    for (i = 0; i < num; i++) {
        p = list[i];
        if (p->cid == case_id) {
            find = 1;
            break;
        }
    }
    if (find) {
        MEM_TEST_STATIS_TIME_START(p);
        mem_test_call_case(p);
        MEM_TEST_STATIS_TIME_END(p);
    }
    TRACE(0, "[%s]: done", __func__);
}

void mem_test_run_case(void)
{
    uint32_t num = 0, i;
    MTEST_CASE_INST_T **list = NULL;

    TRACE(0, "[%s]: start", __func__);

    mtest_case_init();
    mtest_case_get(&list, &num);

    for (i = 0; i < num; i++) {
        MEM_TEST_STATIS_TIME_START(list[i]);
        mem_test_call_case(list[i]);
        MEM_TEST_STATIS_TIME_END(list[i]);
    }
    TRACE(0, "[%s]: done", __func__);
}

