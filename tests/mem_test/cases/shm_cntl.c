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
#ifdef SHM_CNTL
#include "plat_types.h"
#include "string.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#include "hal_analogif.h"
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_norflash.h"
#include "hal_psc.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hwtimer_list.h"
#include "main_entry.h"
#include "mem_test.h"
#include "pmu.h"
#include "string.h"
#include "tool_msg.h"
#include "reloc_run.h"
#include "shm_cntl.h"

//#define SHM_DUMP_CFG_REG
//#define SHM_DUMP_DESC

static enum SHM_SCN_T cur_shm_scn = SHM_SCN_NULL;

static SHM_CFG_REG_T *shm_cfg_reg = (SHM_CFG_REG_T *)SHM_CFG_REG_ADDR;
static SYS_MEM_CFG_REG_DC_T *sys_mem_cfg0 = (SYS_MEM_CFG_REG_DC_T *)SYS_MEM_CFG_REG_ADDR0;
static SYS_MEM_CFG_REG_E0_T *sys_mem_cfg1 = (SYS_MEM_CFG_REG_E0_T *)SYS_MEM_CFG_REG_ADDR1;

static struct shm_desc_t shm_descs[SHM_BLOCK_NUM];

static struct mem_desc_t sys_mem_desc[] = {
#ifdef PROGRAMMER
    {SYS_RAM0_BASE+0x000a0000, 0x000a0000, MF_FIX}, //640K
#else
    {SYS_RAM0_BASE+0x00000000, 0x00100000, MF_FIX}, //1024K
#endif
    {SYS_RAM1_BASE, 0x00100000, MF_FIX}, //1M
    {SYS_RAM2_BASE, 0x00080000, MF_SHM},//512K
    {SYS_RAM3_BASE, 0x00080000, MF_SHM},//512K
};

static struct mem_desc_t sens_mem_desc[] = {
    {SENS_RAM0_BASE, 0x00020000, MF_SHM},//128K
    {SENS_RAM1_BASE, 0x00020000, MF_SHM},//128K
    {SENS_RAM2_BASE, 0x00040000, MF_SHM},//256K
    {SENS_RAM3_BASE, 0x00040000, MF_SHM},//256K
    {SENS_RAM4_BASE, 0x00020000, MF_FIX}, //128K
    {SENS_RAM5_BASE, 0x00020000, MF_FIX}, //128K
};

static struct mem_desc_t btc_mem_desc[] = {
#if 0
    {BT_RAM_BASE,      0x00010000, MF_FIX}, //64K for ROM patch
    {BT_EXCH_MEM_BASE, 0x0000C000, MF_SHM},//64K
#else
    {BT_RAM_BASE,      0x00000000, MF_FIX}, //64K for ROM patch
    {BT_EXCH_MEM_BASE, 0x00000000, MF_SHM},//64K
#endif
    {BTC_MIN_ROM_RAM_BASE+0x00000000, 0x00140000, MF_SHM}, //1280K
    {BTC_MIN_ROM_RAM_BASE+0x00140000, 0x00010000, MF_SHM}, //64K
    {BTC_MIN_ROM_RAM_BASE+0x00150000, 0x00040000, MF_SHM}, //256K
};

static struct mem_desc_t bth_mem_desc[] = {
#if 0
    {BTH_RAM0_BASE, 0x00040000, MF_FIX}, //256K
    {BTH_RAM1_BASE, 0x00020000, MF_FIX}, //128K
#else
    {BTH_RAM0_BASE, 0x00000000, MF_FIX}, //256K
    {BTH_RAM1_BASE, 0x00000000, MF_FIX}, //128K
#endif
    {BTH_RAM2_BASE, 0x00020000, MF_SHM},//128K
    {BTH_RAM3_BASE, 0x00020000, MF_SHM},//128K
    {BTH_RAM4_BASE, 0x00020000, MF_SHM},//128K
    {BTH_RAM5_BASE, 0x00020000, MF_SHM},//128K
};

void shm_scene_power_up(void);
void shm_scene_power_off_all(void);
struct shm_scene_ops_t *shm_get_scene_ops(enum SHM_SCN_T scn);

void sys_mem_cfg_enable_axi_ram(bool enable)
{
    static uint32_t saved_regval[2];

    if (enable) {
        saved_regval[0] = *(volatile uint32_t *)(sys_mem_cfg0);
        saved_regval[1] = *(volatile uint32_t *)(sys_mem_cfg1);
#if 0
        sys_mem_cfg0->blk0  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk1  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk2  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk3  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk4  = SYS_MEM_CFG_AXI_RAM;
#endif
        sys_mem_cfg0->blk5  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk6  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk7  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk8  = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg0->blk9  = SYS_MEM_CFG_AXI_RAM;

        sys_mem_cfg1->blk10 = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg1->blk11 = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg1->blk12 = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg1->blk13 = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg1->blk14 = SYS_MEM_CFG_AXI_RAM;
        sys_mem_cfg1->blk15 = SYS_MEM_CFG_AXI_RAM;

        TRACE(0, "SAVED_REGVAL[0]=%x", saved_regval[0]);
        TRACE(0, "SAVED_REGVAL[1]=%x", saved_regval[1]);
        hal_trace_flush_output();
    } else {
        *sys_mem_cfg0 = *(volatile SYS_MEM_CFG_REG_DC_T *)&saved_regval[0];
        *sys_mem_cfg1 = *(volatile SYS_MEM_CFG_REG_E0_T *)&saved_regval[1];
    }
}

void shm_config_sys_mem(enum SYS_MEM_BLOCK_ID_T id, enum SYS_MEM_CFG_T cfg)
{
    uint32_t lock;
    uint32_t addr, val, pos;

    lock = int_lock();

    if (id < SYS_MEM_BLOCK_ID_10) {
        addr = SYS_MEM_CFG_REG_ADDR0;
        pos = id;
    } else {
        addr = SYS_MEM_CFG_REG_ADDR1;
        pos = id - SYS_MEM_BLOCK_ID_10;
    }
    val = *(volatile uint32_t *)addr;
    val &= ~(7<<(pos*3));
    val |= ((cfg&7)<<(pos*3));
    *(volatile uint32_t *)addr = val;

    int_unlock(lock);
}

void shm_subsys_power_off(void)
{
    shm_scene_power_off_all();
}

static bool shm_inited = false;
static struct shm_scene_ops_t *cur_shm_scn_ops = NULL;

void shm_init(void)
{
    if (!shm_inited) {
        shm_inited = true;
        cur_shm_scn_ops = NULL;
    }
}

#ifdef SHM_DUMP_DESC
static void shm_print_desc(struct shm_desc_t *desc)
{
    TRACE(0,"SHM_DESC: id=%d, owner=%d, size=%d KB", desc->id, desc->owner, desc->kbyte);
}
#endif

void shm_dump_desc(void)
{
#ifdef SHM_DUMP_DESC
    int i;
    struct shm_desc_t *desc;

    TRACE(0, "[%s]:", __func__);

    for (i = 0; i < SHM_BLOCK_NUM; i++) {
        desc = &shm_descs[i];
        shm_print_desc(desc);
    }
#endif
}

struct shm_desc_t *shm_get_desc(uint8_t shm_id)
{
    struct shm_desc_t *desc;

    if (shm_id >= SHM_BLOCK_NUM) {
        return NULL;
    }
    desc = &shm_descs[shm_id];
    return desc;
}

const char *shm_scn_to_str(uint8_t id)
{
    switch (id) {
    case SHM_SCN_NULL:
        return "SHM_SCN_NULL";
    case SHM_SCN_TWS_BTC:
        return "SHM_SCN_TWS_BTC";
    case SHM_SCN_TWS_BTH:
        return "SHM_SCN_TWS_BTH";
    case SHM_SCN_WTH_BTH:
        return "SHM_SCN_WTH_BTH";
    case SHM_SCN_WTH_MAX:
        return "SHM_SCN_WTH_MAX";
    }
    return "[ ]";
}

static POSSIBLY_UNUSED void shm_owner_id_to_str(uint8_t id)
{
    switch(id) {
    case MEM_OWNER_BTH:
        TRACE(0,"MEM_OWNER_BTH");
        break;
    case MEM_OWNER_BTC:
        TRACE(0,"MEM_OWNER_BTC");
        break;
    case MEM_OWNER_SENS:
        TRACE(0,"MEM_OWNER_SENS");
        break;
    case MEM_OWNER_SYS:
        TRACE(0,"MEM_OWNER_SYS");
        break;
    default:
        TRACE(0,"MEM_OWENR_NULL");
        break;
    }
}

void shm_dump_cfg_reg(void)
{
#ifdef SHM_DUMP_CFG_REG
    TRACE(0, "[%s]:", __func__);

    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel0);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel1);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel2);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel3);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel4);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel5);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel6);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel7);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel8);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel9);
    shm_owner_id_to_str(shm_cfg_reg->ram_cfg_sel10);

    uint32_t regval = *(volatile uint32_t *)SHM_CFG_REG_ADDR;
    TRACE(0, "[%s]: [%x] = %x", __func__, SHM_CFG_REG_ADDR, regval);
#endif
}

void shm_apply_desc(void)
{
    struct shm_desc_t *d = shm_descs;

    TRACE(0, "[%s]:", __func__);

    shm_cfg_reg->ram_cfg_sel0  = d[0].owner;
    shm_cfg_reg->ram_cfg_sel1  = d[1].owner;
    shm_cfg_reg->ram_cfg_sel2  = d[2].owner;
    shm_cfg_reg->ram_cfg_sel3  = d[3].owner;
    shm_cfg_reg->ram_cfg_sel4  = d[4].owner;
    shm_cfg_reg->ram_cfg_sel5  = d[5].owner;
    shm_cfg_reg->ram_cfg_sel6  = d[6].owner;
    shm_cfg_reg->ram_cfg_sel7  = d[7].owner;
    shm_cfg_reg->ram_cfg_sel8  = d[8].owner;
    shm_cfg_reg->ram_cfg_sel9  = d[9].owner;
    shm_cfg_reg->ram_cfg_sel10 = d[10].owner;

    //*(volatile uint32_t *)SHM_CFG_REG_ADDR = 0x0000FFFF;
    shm_dump_cfg_reg();
}

enum SHM_SCN_T shm_get_active_scene(void)
{
    return cur_shm_scn;
}

int shm_apply_scene(enum SHM_SCN_T scn)
{
    int i;
    uint8_t *scn_cfg = NULL;;
    struct shm_desc_t *desc;
    struct shm_scene_ops_t *ops;

    TRACE(0, "[%s]: scn=%d", __func__, scn);

    if (cur_shm_scn == scn) {
        return 0;
    }
    if (scn == SHM_SCN_NULL) {
        return -1;
    }
    ops = shm_get_scene_ops(scn);
    ASSERT(ops != NULL, "[%s]: null ptr", __func__);
    if (ops->power_up) {
        ops->power_up();
    }
    scn_cfg = ops->scn_cfg;
    for (i = 0; i < SHM_BLOCK_NUM; i++) {
        desc = &shm_descs[i];
        desc->id = i;
        desc->owner = scn_cfg[i];
        desc->kbyte = SHM_BLOCK_KB;
    }
    shm_dump_desc();
    shm_apply_desc();
    cur_shm_scn = scn;
    cur_shm_scn_ops = ops;
    return 0;
}

struct mem_desc_t *shm_get_mem_desc(enum MEM_OWNER_T owner, uint8_t *p_num)
{
    struct mem_desc_t *desc = NULL;
    uint8_t num;

    switch (cur_shm_scn) {
    case SHM_SCN_TWS_BTC:
        bth_mem_desc[2].size = 0x20000; //128*1
        bth_mem_desc[3].size = 0x0;
        bth_mem_desc[4].size = 0x0;
        bth_mem_desc[5].size = 0x0;

        btc_mem_desc[2].size = 0x00140000; //128*10

        sys_mem_desc[2].size = 0;
        sys_mem_desc[3].size = 0;

        sens_mem_desc[0].size = 0;
        sens_mem_desc[1].size = 0;
        sens_mem_desc[2].size = 0;
        sens_mem_desc[3].size = 0;
        break;
    case SHM_SCN_TWS_BTH:
        bth_mem_desc[2].size = 0x20000; //128*1
        bth_mem_desc[3].size = 0x20000; //128*1
        bth_mem_desc[4].size = 0x20000; //128*1
        bth_mem_desc[5].size = 0x20000; //128*1

        btc_mem_desc[2].size = 0;

        sys_mem_desc[2].size = 0;
        sys_mem_desc[3].size = 0; //128*0

        sens_mem_desc[0].size = 0x20000; //128*1
        sens_mem_desc[1].size = 0x20000; //128*1
        sens_mem_desc[2].size = 0x40000; //128*2
        sens_mem_desc[3].size = 0x40000; //128*2
        break;
    case SHM_SCN_WTH_BTH:
        bth_mem_desc[2].size = 0;
        bth_mem_desc[3].size = 0;
        bth_mem_desc[4].size = 0;
        bth_mem_desc[5].size = 0;

        btc_mem_desc[2].size = 0;

        sys_mem_desc[2].size = 0x80000; //128*4
        sys_mem_desc[3].size = 0x60000; //128*3

        sens_mem_desc[0].size = 0;
        sens_mem_desc[1].size = 0;
        sens_mem_desc[2].size = 0x40000; //128*2
        sens_mem_desc[3].size = 0x40000; //128*2
        break;
    case SHM_SCN_WTH_MAX:
        bth_mem_desc[2].size = 0;
        bth_mem_desc[3].size = 0;
        bth_mem_desc[4].size = 0;
        bth_mem_desc[5].size = 0;

        btc_mem_desc[2].size = 0;

        sys_mem_desc[2].size = 0x80000; //128*4
        sys_mem_desc[3].size = 0x80000; //128*4

        sens_mem_desc[0].size = 0;
        sens_mem_desc[1].size = 0;
        sens_mem_desc[2].size = 0;
        sens_mem_desc[3].size = 0;
        break;
    default:
        TRACE(0, "[%s]: Bad shm scene: %d", __func__, cur_shm_scn);
        return NULL;
    }

    switch (owner) {
    case MEM_OWNER_BTH:
        desc = bth_mem_desc;
        num = ARRAY_SIZE(bth_mem_desc);
        break;
    case MEM_OWNER_BTC:
        desc = btc_mem_desc;
        num = ARRAY_SIZE(btc_mem_desc);
        break;
    case MEM_OWNER_SENS:
        desc = sens_mem_desc;
        num = ARRAY_SIZE(sens_mem_desc);
        break;
    case MEM_OWNER_SYS:
        desc = sys_mem_desc;
        num = ARRAY_SIZE(sys_mem_desc);
        break;
    default:
        TRACE(0, "[%s]: Bad owner: %d", __func__, owner);
        return NULL;
    }
    if (p_num) {
        *p_num =  num;
    }
    return desc;
}

#ifdef SHM_TEST
static void mem_dump32(volatile uint32_t *start, volatile uint32_t *end)
{
    for (;start <= end; start++) {
        TRACE(0, "[%x] = %x", (uint32_t)start, *start);
    }
}

static int shm_wr32_test(uint32_t start, uint32_t size)
{
    volatile uint32_t *maddr;
    uint32_t patt, val;
    uint32_t i;
    int r;

    TRACE(0, "[%s]: start=%x, size=%x", __func__, start, size);
    hal_trace_flush_output();

    if (size == 0) {
        return 0;
    }

    maddr = (volatile uint32_t *)start;
    patt  = 0;
    for (i = 0; i < size / 4; i += 8) {
        maddr[i+0] = patt;
        maddr[i+1] = patt;
        maddr[i+2] = patt;
        maddr[i+3] = patt;
        maddr[i+4] = patt;
        maddr[i+5] = patt;
        maddr[i+6] = patt;
        maddr[i+7] = patt;
        patt++;
    }

    patt = 0;
    for (i = 0; i < size / 4; i += 8) {
        val = maddr[i];
        val += maddr[i+1];
        val += maddr[i+2];
        val += maddr[i+3];
        val += maddr[i+4];
        val += maddr[i+5];
        val += maddr[i+6];
        val += maddr[i+7];
        if (val != (patt<<3)) {
            mem_dump32(&maddr[i], &maddr[i+7]);
            TRACE(0, "error1, [%x] - [%x] should be %x", (uint32_t)&maddr[i], (uint32_t)&maddr[i+7], patt);
            r = -1;
            goto _fail;
        }
        patt++;
    }

    maddr = (volatile uint32_t *)start;
    patt  = 0;
    for (i = 0; i < size / 4; i += 8) {
        maddr[i+0] = ~patt;
        maddr[i+1] = ~patt;
        maddr[i+2] = ~patt;
        maddr[i+3] = ~patt;
        maddr[i+4] = ~patt;
        maddr[i+5] = ~patt;
        maddr[i+6] = ~patt;
        maddr[i+7] = ~patt;
        patt++;
    }

    patt = 0;
    for (i = 0; i < size / 4; i += 8) {
        val = maddr[i];
        val += maddr[i+1];
        val += maddr[i+2];
        val += maddr[i+3];
        val += maddr[i+4];
        val += maddr[i+5];
        val += maddr[i+6];
        val += maddr[i+7];
        if (val != ((~patt)<<3)) {
            mem_dump32(&maddr[i], &maddr[i+7]);
            TRACE(0, "error2, [%x] - [%x], should be %x", (uint32_t)&maddr[i], (uint32_t)&maddr[i+7], ~patt);
            r = -2;
            goto _fail;
        }
        patt++;
    }

    TRACE(0, "[%s]: SRAM[%x - %x], size=%x, TEST SUCCESS",
        __func__, start, start+size, size);
    return 0;

_fail:
    TRACE(0, "[%s]: SRAM[%x - %x], size=%x, TEST ERROR",
        __func__, start, start+size, size);
    return r;
}

static int shm_mem_test(struct mem_desc_t *desc, uint8_t desc_num, int shared)
{
    uint8_t i;
    int err = 0;

    if (desc == NULL) {
        return -1;
    }
    for (i = 0; i < desc_num; i++) {
        if (desc->shared == shared) {
            err = shm_wr32_test(desc->start, desc->size);
            if (err) {
                TRACE(0, "### SHM WR32 TEST ERROR ###, err=%d", err);
                break;
            }
        }
        desc++;
    }
    return err;
}


static int shm_shared_mem_test(struct mem_desc_t *desc, uint8_t desc_num)
{
    return shm_mem_test(desc, desc_num, 1);
}

static int shm_fixed_mem_test(struct mem_desc_t *desc, uint8_t desc_num)
{
    return shm_mem_test(desc, desc_num, 0);
}

void mem_test_enable_btc_sram(bool enable);

static void shm_test_save_env(bool save)
{
    static uint32_t regval[3];

    if (save) {
        regval[0] = *(volatile uint32_t *)SYS_MEM_CFG_REG_ADDR0;
        regval[1] = *(volatile uint32_t *)SYS_MEM_CFG_REG_ADDR1;
        regval[2] = *(volatile uint32_t *)SHM_CFG_REG_ADDR;
    } else {
        *(volatile uint32_t *)SYS_MEM_CFG_REG_ADDR0 = regval[0];
        *(volatile uint32_t *)SYS_MEM_CFG_REG_ADDR1 = regval[1];
        *(volatile uint32_t *)SHM_CFG_REG_ADDR      = regval[2];
    }
}

int shm_scene_wr_test(enum SHM_SCN_T scn_opt)
{
    enum SHM_SCN_T scn_used;
    struct mem_desc_t *desc;
    uint8_t desc_num = 0;
    int r, err = 0;

    TRACE(0, "[%s]: scn_opt=%d", __func__, scn_opt);

    r = shm_apply_scene(scn_opt);
    if (r) {
        TRACE(0, "scene apply failed, r=%d", r);
        return r;
    }

    scn_used = shm_get_active_scene();
    if (scn_used != scn_opt) {
        TRACE(0, "scene error, scn_opt=%d, scn_used=%d", scn_opt, scn_used);
        return -2;
    }

    TRACE(0, "SRAM IS USING SCENE: %s", shm_scn_to_str(scn_used));
    if (scn_used == SHM_SCN_TWS_BTH) {
        // bth sram
        desc = shm_get_mem_desc(MEM_OWNER_BTH, &desc_num);
        err += shm_fixed_mem_test(desc, desc_num);
        err += shm_shared_mem_test(desc, desc_num);
        // sensor hub sram
        desc = shm_get_mem_desc(MEM_OWNER_SENS, &desc_num);
        err += shm_shared_mem_test(desc, desc_num);
        //err += shm_fixed_mem_test(desc, desc_num);
    } else if (scn_used == SHM_SCN_TWS_BTC) {
        // btc sram
        desc = shm_get_mem_desc(MEM_OWNER_BTC, &desc_num);
        mem_test_enable_btc_sram(true);
        err = shm_shared_mem_test(desc, desc_num);
        mem_test_enable_btc_sram(false);
    } else if (scn_used == SHM_SCN_WTH_MAX) {
        // sys sram
        desc = shm_get_mem_desc(MEM_OWNER_SYS, &desc_num);
        err += shm_shared_mem_test(desc, desc_num);
        sys_mem_cfg_enable_axi_ram(true);
        err += shm_fixed_mem_test(desc, desc_num);
        sys_mem_cfg_enable_axi_ram(false);
    } else if (scn_used == SHM_SCN_WTH_BTH) {
        // bth sram
        desc = shm_get_mem_desc(MEM_OWNER_BTH, &desc_num);
        err += shm_shared_mem_test(desc, desc_num);
    }

    return err;
}

int shm_simple_test(void)
{
    int err = 0;

    shm_init();
    shm_test_save_env(true);
    shm_scene_power_up();

#ifndef SHM_TEST_NO_WTH_MAX
    err = shm_scene_wr_test(SHM_SCN_WTH_MAX);
    if (err) {
        goto _exit;
    }
#endif

#ifndef SHM_TEST_NO_TWS_BTH
    err = shm_scene_wr_test(SHM_SCN_TWS_BTH);
    if (err) {
        goto _exit;
    }
#endif

#ifndef SHM_TEST_NO_TWS_BTC
    err = shm_scene_wr_test(SHM_SCN_TWS_BTC);
    if (err) {
        goto _exit;
    }
#endif

_exit:
    shm_subsys_power_off();
    shm_test_save_env(false);
    return err;
}

int shm_full_test(void *arguments)
{
    int err = 0;
    uint32_t time;

    time = hal_sys_timer_get();
    err = shm_simple_test();
    time = hal_sys_timer_get() - time;
    TRACE(0, "cost %d ms", TICKS_TO_MS(time));

    return err;
}

MTEST_CASE_DEF(shm_test_inst,
    "SHM_FULL_TEST",
    MTEST_MODULE_SRAM,
    MTEST_CASE_SRAM_RW32,
    MTEST_ERRCODE_SRAM,
    shm_full_test,
    NULL,
    NULL);

#endif /* SHM_TEST */

#endif
