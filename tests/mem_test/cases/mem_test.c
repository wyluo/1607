/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#if !defined(MTEST_UNIQUE)
#include "cmsis.h"
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_psc.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "mem_test.h"
#include "reloc_run.h"
#include "string.h"
#include "pmu.h"

//#define MTEST_FAST_RW32
//#define MTEST_FAST_RW16
//#define MTEST_FAST_RW8

#define MTEST_SRAM_WR_DLY
#define MTEST_SRAM_RD_DLY

#ifdef MTEST_SRAM_WR_DLY
#define __SRAM_WR_DLY() {__NOP();__NOP();}
#else
#define __SRAM_WR_DLY()
#endif

#ifdef MTEST_SRAM_RD_DLY
#define __SRAM_RD_DLY() {__NOP();__NOP();}
#else
#define __SRAM_RD_DLY()
#endif

#ifdef MTEST_DYN_VOLT_OSC_X2
#ifndef MTEST_OSC_X2_VCORE
#define MTEST_OSC_X2_VCORE (0.65)
#endif
#ifndef MTEST_OSC_X2_LOGIC_VCORE
#define MTEST_OSC_X2_LOGIC_VCORE (0.65)
#endif
#ifndef MTEST_OSC_X2_LDO
#define MTEST_OSC_X2_LDO (MTEST_OSC_X2_VCORE)
#endif
#endif

extern uint32_t __StackTop[];
extern uint32_t __StackLimit[];
extern uint32_t __HeapLimit[];
extern uint32_t __got_info_start[];
extern uint32_t __exec_struct_start[];

#define MIN_STACK_SIZE                  (1024 * 2)

struct RAM_DESC_T {
    uint32_t addr;
    uint32_t size;
};

static const struct RAM_DESC_T cfg_ram_array[] = {
#ifdef RAM0_BASE
    { RAM0_BASE, 0, },
#ifdef RAM1_BASE
    { RAM1_BASE, 0, },
#endif
#ifdef RAM2_BASE
    { RAM2_BASE, 0, },
#endif
#ifdef RAM3_BASE
    { RAM3_BASE, 0, },
#endif
#ifdef RAM4_BASE
    { RAM4_BASE, 0, },
#endif
#ifdef RAM5_BASE
    { RAM5_BASE, 0, },
#endif
#ifdef RAM6_BASE
    { RAM6_BASE, 0, },
#endif
#ifdef RAM7_BASE
    { RAM7_BASE, 0, },
#endif
#ifdef RAM8_BASE
    { RAM8_BASE, 0, },
#endif
#else
    { RAM_BASE, RAM_SIZE, },
#endif
#ifdef MAIN_RAM_USE_TCM
#ifdef RAMX0_BASE
    { RAMX0_BASE, RAMX0_SIZE, },
#endif
#endif
#ifdef RAMSENS_BASE
    { RAMSENS_BASE, RAMSENS_SIZE, },
#elif defined(SENS_RAM_BASE)
    { SENS_RAM_BASE, SENS_RAM_SIZE, },
#endif
#ifdef BT_RAM_BASE
    { BT_RAM_BASE, BT_RAM_SIZE, },
#endif
#ifdef BT_EXCH_MEM_BASE
    { BT_EXCH_MEM_BASE, BT_EXCH_MEM_SIZE, },
#endif
#ifdef BT_HDT_EXCH_MEM_BASE
    { BT_HDT_EXCH_MEM_BASE, BT_HDT_EXCH_MEM_SIZE, },
#endif
#ifdef BT_EXCH_MEM_SBC_BASE
    { BT_EXCH_MEM_SBC_BASE, BT_EXCH_MEM_SBC_SIZE, },
#endif
#ifdef WIFI_RAM_BASE
    { WIFI_RAM_BASE, WIFI_RAM_SIZE, },
#endif
#ifdef WIFI_PAS_RAM_BASE
    { WIFI_PAS_RAM_BASE, WIFI_PAS_RAM_SIZE, },
#endif
#ifdef BTH_RAM_BASE
    { BTH_RAM_BASE, BTH_RAM_SIZE, },
#endif
#ifdef M55_SYS_RAM_BASE
    { M55_SYS_RAM_BASE, M55_SYS_RAM_SIZE, },
#endif
};

#if defined(MTEST_FULL) && defined(MTEST_FULL_DYN_OFF)
static bool mem_full_test = true;
#endif

static uint32_t POSSIBLY_UNUSED mt_time = 0;

int WEAK mem_test_access(uint32_t addr, uint32_t size) { return 0;}

NORETURN void restart_mem_test(void);
#ifdef PROGRAMMER
NORETURN static void relocate_code(int part);
#endif

int mem_test_data_bus(uint32_t addr)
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
            MT_TRACE(3,"DataBusError: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)start, val, pattern);
            return 1;
        }
    }

    return 0;
}

int mem_test_addr_bus(uint32_t addr, uint32_t size)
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
            MT_TRACE(3,"AddrBusError1: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
    }
    start[t] = pattern;

    for (t = 1; &start[t] < end; t <<= 1) {
        start[t] = anti_pattern;
        val = start[0];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[0], val, pattern);
            MT_TRACE(3,"AddrBusError2: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[0], val, pattern);
            return 2;
        }
        for (i = 1; &start[i] < end; i <<= 1) {
            val = start[i];
            if ((val != pattern) && (i != t)) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                MT_TRACE(3,"AddrBusError3: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
                return 3;
            }
        }
        start[t] = pattern;
    }

    return 0;
}

static uint32_t find_mem_erraddr(uint32_t start, uint32_t end, uint32_t pattern, uint32_t bits)
{
    uint32_t erraddr = 0, errval = 0;

    if (bits == 32) {
        uint32_t *src     = (uint32_t *)start;
        uint32_t *src_end = (uint32_t *)end;
        uint32_t  patt    = (uint32_t)pattern;
        uint32_t tmp;
        while (src < src_end) {
            tmp = *src;
            if (tmp != patt) {
                erraddr = (uint32_t)src;
                errval  = (uint32_t)tmp;
                MT_TRACE(3,"MEMERR-%d: addr=%X val=0x%X pattern=%X", bits, erraddr, errval, pattern);
            }
            src++;
        }
    } else if (bits == 16) {
        uint16_t *src     = (uint16_t *)start;
        uint16_t *src_end = (uint16_t *)end;
        uint16_t  patt    = (uint16_t)pattern;
        uint16_t tmp;
        while (src < src_end) {
            tmp = *src;
            if (tmp != patt) {
                erraddr = (uint32_t)src;
                errval  = (uint32_t)tmp;
                MT_TRACE(3,"MEMERR-%d: addr=%X val=0x%X pattern=%X", bits, erraddr, errval, pattern);
            }
            src++;
        }
    } else {
        uint8_t *src     = (uint8_t *)start;
        uint8_t *src_end = (uint8_t *)end;
        uint8_t  patt    = (uint8_t)pattern;
        uint8_t tmp;
        while (src < src_end) {
            tmp = *src;
            if (tmp != patt) {
                erraddr = (uint32_t)src;
                errval  = (uint32_t)tmp;
                MT_TRACE(3,"MEMERR-%d: addr=%X val=0x%X pattern=%X", bits, erraddr, errval, pattern);
            }
            src++;
        }
    }
    return erraddr;
}

int mem_test_device_32bit_fast(uint32_t addr, uint32_t size)
{
    volatile uint32_t *start = (volatile uint32_t *)addr;
    volatile uint32_t *end = start + size / 4;
    int i;
    uint32_t pattern;
    uint32_t seed;
    uint32_t val;
    uint32_t eaddr, eval;

#define BSIZE 8
    uint32_t bcnt = (size / 4) / BSIZE;
    uint32_t mcnt = (size / 4) % BSIZE;
    if (bcnt > 0) {
        uint64_t sum_val, sum_patt;
        seed = 1;
        do {
            pattern  = seed;
            sum_patt = (uint64_t)pattern * (uint64_t)BSIZE;
            sum_val  = 0;

            start[0] = pattern; __SRAM_WR_DLY();
            start[1] = pattern; __SRAM_WR_DLY();
            start[2] = pattern; __SRAM_WR_DLY();
            start[3] = pattern; __SRAM_WR_DLY();
            start[4] = pattern; __SRAM_WR_DLY();
            start[5] = pattern; __SRAM_WR_DLY();
            start[6] = pattern; __SRAM_WR_DLY();
            start[7] = pattern; __SRAM_WR_DLY();

            sum_val += start[0];__SRAM_RD_DLY();
            sum_val += start[1];__SRAM_RD_DLY();
            sum_val += start[2];__SRAM_RD_DLY();
            sum_val += start[3];__SRAM_RD_DLY();
            sum_val += start[4];__SRAM_RD_DLY();
            sum_val += start[5];__SRAM_RD_DLY();
            sum_val += start[6];__SRAM_RD_DLY();
            sum_val += start[7];__SRAM_RD_DLY();

            if (sum_val != sum_patt) {
                goto _fail1;
            }

            pattern  = ~pattern;
            sum_patt = (uint64_t)pattern * (uint64_t)BSIZE;
            sum_val  = 0;

            start[0] = pattern; __SRAM_WR_DLY();
            start[1] = pattern; __SRAM_WR_DLY();
            start[2] = pattern; __SRAM_WR_DLY();
            start[3] = pattern; __SRAM_WR_DLY();
            start[4] = pattern; __SRAM_WR_DLY();
            start[5] = pattern; __SRAM_WR_DLY();
            start[6] = pattern; __SRAM_WR_DLY();
            start[7] = pattern; __SRAM_WR_DLY();

            sum_val += start[0];__SRAM_RD_DLY();
            sum_val += start[1];__SRAM_RD_DLY();
            sum_val += start[2];__SRAM_RD_DLY();
            sum_val += start[3];__SRAM_RD_DLY();
            sum_val += start[4];__SRAM_RD_DLY();
            sum_val += start[5];__SRAM_RD_DLY();
            sum_val += start[6];__SRAM_RD_DLY();
            sum_val += start[7];__SRAM_RD_DLY();
            if (sum_val != sum_patt) {
                goto _fail1;
            }

            seed++;
            start += BSIZE;
            bcnt--;
        } while (bcnt > 0);
        if (mcnt > 0) {
//            MT_TRACE(3, "last data32: mcnt=%d, start=%x", mcnt, (uint32_t)start);
            for (i = 0; i < mcnt; i++) {
                pattern = seed;
                start[i] = pattern;
                val = start[i];
                if (val != pattern) {
                    goto _fail2;
                }
                pattern = ~pattern;
                start[i] = pattern;
                val = start[i];
                if (val != pattern) {
                    goto _fail2;
                }
                seed++;
            }
        }
        return 0;
_fail1:
        eaddr = find_mem_erraddr((uint32_t)&start[0], (uint32_t)&start[7], pattern, 32);
        eval  = (uint32_t)(*(volatile uint32_t *)eaddr);
        mem_test_save_error(eaddr, eval, pattern);
        MT_TRACE(3, "Device32BitErr3: addr=%08X, patt=%08X: sval=%08X %08X, spatt=%08X %08X",
            (uint32_t)start, pattern,
            (uint32_t)(sum_val>>32), (uint32_t)(sum_val),
            (uint32_t)(sum_patt>>32), (uint32_t)(sum_patt));
        return 3;
_fail2:
        eaddr = (uint32_t)&start[i];
        eval  = (uint32_t)val;
        mem_test_save_error(eaddr, eval, pattern);
        MT_TRACE(3,"Device32BitError4: addr=0x%08X val=0x%08X pattern=0x%08X",
            (uint32_t)&start[i], val, pattern);
        return 4;
    } else {
        for (i = 0; &start[i] < end; i++) {
            pattern = i + 1;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                MT_TRACE(3,"Device32BitError1: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
                return 1;
            }
            pattern = ~pattern;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                MT_TRACE(3,"Device32BitError2: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
                return 2;
            }
        }
    }

    return 0;
}

int mem_test_device_32bit_slow(uint32_t addr, uint32_t size)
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
            MT_TRACE(3,"Device32BitError1: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            MT_TRACE(3,"Device32BitError2: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

int mem_test_device_16bit_fast(uint32_t addr, uint32_t size)
{
    volatile uint16_t *start = (volatile uint16_t *)addr;
    volatile uint16_t *end = start + size / 2;
    int i;
    uint16_t pattern;
    uint16_t seed;
    uint16_t val;
    uint32_t eaddr, eval;

#define BSIZE 8
    uint32_t bcnt = (size / 4) / BSIZE;
    uint32_t mcnt = (size / 4) % BSIZE;
    if (bcnt > 0) {
        uint32_t sum_val, sum_patt;
        seed = 1;
        do {
            pattern  = seed;
            sum_patt = (uint32_t)pattern * (uint32_t)BSIZE;
            sum_val  = 0;

            start[0] = pattern; __SRAM_WR_DLY();
            start[1] = pattern; __SRAM_WR_DLY();
            start[2] = pattern; __SRAM_WR_DLY();
            start[3] = pattern; __SRAM_WR_DLY();
            start[4] = pattern; __SRAM_WR_DLY();
            start[5] = pattern; __SRAM_WR_DLY();
            start[6] = pattern; __SRAM_WR_DLY();
            start[7] = pattern; __SRAM_WR_DLY();

            sum_val += start[0];__SRAM_RD_DLY();
            sum_val += start[1];__SRAM_RD_DLY();
            sum_val += start[2];__SRAM_RD_DLY();
            sum_val += start[3];__SRAM_RD_DLY();
            sum_val += start[4];__SRAM_RD_DLY();
            sum_val += start[5];__SRAM_RD_DLY();
            sum_val += start[6];__SRAM_RD_DLY();
            sum_val += start[7];__SRAM_RD_DLY();
            if (sum_val != sum_patt) {
                goto _fail1;
            }

            pattern  = ~pattern;
            sum_patt = (uint32_t)pattern * (uint32_t)BSIZE;
            sum_val  = 0;

            start[0] = pattern; __SRAM_WR_DLY();
            start[1] = pattern; __SRAM_WR_DLY();
            start[2] = pattern; __SRAM_WR_DLY();
            start[3] = pattern; __SRAM_WR_DLY();
            start[4] = pattern; __SRAM_WR_DLY();
            start[5] = pattern; __SRAM_WR_DLY();
            start[6] = pattern; __SRAM_WR_DLY();
            start[7] = pattern; __SRAM_WR_DLY();

            sum_val += start[0];__SRAM_RD_DLY();
            sum_val += start[1];__SRAM_RD_DLY();
            sum_val += start[2];__SRAM_RD_DLY();
            sum_val += start[3];__SRAM_RD_DLY();
            sum_val += start[4];__SRAM_RD_DLY();
            sum_val += start[5];__SRAM_RD_DLY();
            sum_val += start[6];__SRAM_RD_DLY();
            sum_val += start[7];__SRAM_RD_DLY();
            if (sum_val != sum_patt) {
                goto _fail1;
            }

            seed++;
            start += BSIZE;
            bcnt--;
        } while (bcnt > 0);
        if (mcnt > 0) {
//            MT_TRACE(3, "last data32: mcnt=%d, start=%x", mcnt, (uint32_t)start);
            for (i = 0; i < mcnt; i++) {
                pattern = seed;
                start[i] = pattern;
                val = start[i];
                if (val != pattern) {
                    goto _fail2;
                }
                pattern = ~pattern;
                start[i] = pattern;
                val = start[i];
                if (val != pattern) {
                    goto _fail2;
                }
                seed++;
            }
        }
        return 0;
_fail1:
        eaddr = find_mem_erraddr((uint32_t)&start[0], (uint32_t)&start[7], pattern, 16);
        eval  = (uint16_t)(*(volatile uint16_t *)eaddr);
        mem_test_save_error(eaddr, eval, pattern);
        MT_TRACE(3, "Device16BitErr3: addr=%08X, patt=%04X: sval=%08X, spatt=%08X",
            (uint32_t)start, pattern, sum_val, sum_patt);
        return 3;
_fail2:
        eaddr = (uint32_t)&start[i];
        eval  = val;
        mem_test_save_error(eaddr, eval, pattern);
        MT_TRACE(3,"Device16BitError4: addr=0x%08X val=0x%04X pattern=0x%04X",
            (uint32_t)&start[i], val, pattern);
        return 4;
    } else {
        for (i = 0; &start[i] < end; i++) {
            pattern = i + 1;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                MT_TRACE(3,"Device16BitError1: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
                return 1;
            }
            pattern = ~pattern;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                MT_TRACE(3,"Device16BitError2: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
                return 2;
            }
        }
    }

    return 0;
}

int mem_test_device_16bit_slow(uint32_t addr, uint32_t size)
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
            MT_TRACE(3,"Device16BitError1: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            MT_TRACE(3,"Device16BitError2: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

int mem_test_device_8bit_fast(uint32_t addr, uint32_t size)
{
    volatile uint8_t *start = (volatile uint8_t *)addr;
    volatile uint8_t *end = start + size;
    int i;
    uint8_t pattern;
    uint8_t seed;
    uint8_t val;
    uint32_t eaddr, eval;

#define BSIZE 8
    uint32_t bcnt = (size / 4) / BSIZE;
    uint32_t mcnt = (size / 4) % BSIZE;
    if (bcnt > 0) {
        uint32_t sum_val, sum_patt;
        seed = 1;
        do {
            pattern  = seed;
            sum_patt = (uint32_t)pattern * (uint32_t)BSIZE;
            sum_val  = 0;

            start[0] = pattern; __SRAM_WR_DLY();
            start[1] = pattern; __SRAM_WR_DLY();
            start[2] = pattern; __SRAM_WR_DLY();
            start[3] = pattern; __SRAM_WR_DLY();
            start[4] = pattern; __SRAM_WR_DLY();
            start[5] = pattern; __SRAM_WR_DLY();
            start[6] = pattern; __SRAM_WR_DLY();
            start[7] = pattern; __SRAM_WR_DLY();

            sum_val += start[0];__SRAM_RD_DLY();
            sum_val += start[1];__SRAM_RD_DLY();
            sum_val += start[2];__SRAM_RD_DLY();
            sum_val += start[3];__SRAM_RD_DLY();
            sum_val += start[4];__SRAM_RD_DLY();
            sum_val += start[5];__SRAM_RD_DLY();
            sum_val += start[6];__SRAM_RD_DLY();
            sum_val += start[7];__SRAM_RD_DLY();
            if (sum_val != sum_patt) {
                goto _fail1;
            }

            pattern  = ~pattern;
            sum_patt = (uint32_t)pattern * (uint32_t)BSIZE;
            sum_val  = 0;

            start[0] = pattern; __SRAM_WR_DLY();
            start[1] = pattern; __SRAM_WR_DLY();
            start[2] = pattern; __SRAM_WR_DLY();
            start[3] = pattern; __SRAM_WR_DLY();
            start[4] = pattern; __SRAM_WR_DLY();
            start[5] = pattern; __SRAM_WR_DLY();
            start[6] = pattern; __SRAM_WR_DLY();
            start[7] = pattern; __SRAM_WR_DLY();

            sum_val += start[0];__SRAM_RD_DLY();
            sum_val += start[1];__SRAM_RD_DLY();
            sum_val += start[2];__SRAM_RD_DLY();
            sum_val += start[3];__SRAM_RD_DLY();
            sum_val += start[4];__SRAM_RD_DLY();
            sum_val += start[5];__SRAM_RD_DLY();
            sum_val += start[6];__SRAM_RD_DLY();
            sum_val += start[7];__SRAM_RD_DLY();
            if (sum_val != sum_patt) {
                goto _fail1;
            }

            seed++;
            start += BSIZE;
            bcnt--;
        } while (bcnt > 0);
        if (mcnt > 0) {
//            MT_TRACE(3, "last data32: mcnt=%d, start=%x", mcnt, (uint32_t)start);
            for (i = 0; i < mcnt; i++) {
                pattern = seed;
                start[i] = pattern;
                val = start[i];
                if (val != pattern) {
                    goto _fail2;
                }
                pattern = ~pattern;
                start[i] = pattern;
                val = start[i];
                if (val != pattern) {
                    goto _fail2;
                }
                seed++;
            }
        }
        return 0;
_fail1:
        eaddr = find_mem_erraddr((uint32_t)&start[0], (uint32_t)&start[7], pattern, 8);
        eval  = (uint32_t)(*(volatile uint8_t *)eaddr);
        mem_test_save_error(eaddr, eval, pattern);
        MT_TRACE(3, "Device16BitErr3: addr=%08X, patt=%02X: sval=%08X, spatt=%08X",
            (uint32_t)start, pattern, sum_val, sum_patt);
        return 3;
_fail2:
        eaddr = (uint32_t)&start[i];
        eval  = val;
        mem_test_save_error(eaddr, eval, pattern);
        MT_TRACE(3,"Device16BitError4: addr=0x%08X val=0x%02X pattern=0x%02X",
            (uint32_t)&start[i], val, pattern);
        return 4;
    } else {
        for (i = 0; &start[i] < end; i++) {
            pattern = i + 1;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                MT_TRACE(3,"Device8BitError1: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
                return 1;
            }
            pattern = ~pattern;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                MT_TRACE(3,"Device8BitError2: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
                return 2;
            }
        }
    }
    return 0;
}

int mem_test_device_8bit_slow(uint32_t addr, uint32_t size)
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
            MT_TRACE(3,"Device8BitError1: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            MT_TRACE(3,"Device8BitError2: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

#if defined(MTEST_FAST_RW32)
int mem_test_device_32bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_32bit_fast")));
#else
int mem_test_device_32bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_32bit_slow")));
#endif
#if defined(MTEST_FAST_RW16)
int mem_test_device_16bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_16bit_fast")));
#else
int mem_test_device_16bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_16bit_slow")));
#endif
#if defined(MTEST_FAST_RW8)
int mem_test_device_8bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_8bit_fast")));
#else
int mem_test_device_8bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_8bit_slow")));
#endif

static void mem_test_init_state(void)
{
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_DATA_BUS, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_ADDR_BUS, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_RW32, MEM_TEST_FAILED);
#ifdef MTEST_FULL
#ifdef MTEST_FULL_DYN_OFF
    if (mem_full_test)
#endif
    {
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_RW16, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_RW8,  MEM_TEST_FAILED);
#if !defined(MTEST_NO_BIT_SCAN)
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_BIT_SCAN, MEM_TEST_FAILED);
#endif
    }
#endif
}

static void mem_test_set_pass_state(int tc)
{
    mem_test_set_module_state(MTEST_MODULE_SRAM, (enum MTEST_CASE_T)tc, MEM_TEST_PASSED);
}

int mem_test_suite(uint32_t addr, uint32_t size)
{
    int ret;
    POSSIBLY_UNUSED uint32_t time;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0," ");
    MT_TRACE(2,"Test memory Address=0x%08X Size=0x%X", addr, size);
    MT_TRACE(0,"---------------------------------------------");
#endif
    mem_test_init_state();

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_DATA_BUS);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0,"Test memory data bus");
#endif
    time = flash_hal_sys_timer_get();
    ret = mem_test_data_bus(addr);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
#endif
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_DATA_BUS);

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_ADDR_BUS);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0,"Test memory address bus");
#endif
    time = flash_hal_sys_timer_get();
    ret = mem_test_addr_bus(addr, size);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
#endif
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_ADDR_BUS);

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_RW32);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0,"Test memory 32-bit access");
#endif
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_32bit(addr, size);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
#endif
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_RW32);

#ifdef MTEST_FULL
#ifdef MTEST_FULL_DYN_OFF
    if (!mem_full_test) {
        return 0;
    }
#endif
    mem_test_set_module_case_tag(MTEST_CASE_SRAM_RW16);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0,"Test memory 16-bit access");
#endif
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_16bit(addr, size);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
#endif
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_RW16);

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_RW8);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0,"Test memory 8-bit access");
#endif
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_8bit(addr, size);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
#endif
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_RW8);

#if !defined(MTEST_NO_BIT_SCAN)
    mem_test_set_module_case_tag(MTEST_CASE_SRAM_BIT_SCAN);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(2,"Test memory complex access, 0x%x, 0x%x", addr, size);
#endif
    time = flash_hal_sys_timer_get();
    ret = mem_test_access(addr, size);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
#endif
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_BIT_SCAN);
#endif /* MTEST_NO_BIT_SCAN */
#endif

    return 0;
}

#ifdef MTEST_DYN_CLK
#ifndef MTEST_LOOP
#error "MTEST_LOOP should be defined !"
#endif

#ifndef MTEST_CLK_MODE
#error "MTEST_CLK_MODE should be defined !"
#endif

#if (MTEST_CLK_MODE == 3) \
    || (MTEST_CLK_MODE == 4) \
    || (MTEST_CLK_MODE == 5) \
    || (MTEST_CLK_MODE == 6)

#if !defined(MTEST_DYN_VOLT)
#error "MTEST_DYN_VOLT should be defined for pll clk !"
#endif

#if !defined(MTEST_PLL_VCORE) || !defined(MTEST_PLL_LOGIC_VCORE)
#error "MTEST_PLL_VCORE and MTEST_PLL_LOGIC_VCORE should be defined !"
#endif

#endif // #if (MTEST_CLK_MODE == 3)  */

#ifndef MTEST_PLL_LDO
#define MTEST_PLL_LDO MTEST_PLL_LOGIC_VCORE
#endif

#ifdef DSI_PLL_TEST

#ifndef MTEST_DSI_PLL_VCORE
#define MTEST_DSI_PLL_VCORE       (0.8)
#endif

#ifndef MTEST_DSI_PLL_LOGIC_VCORE
#define MTEST_DSI_PLL_LOGIC_VCORE (MTEST_DSI_PLL_VCORE)
#endif

#ifndef MTEST_DSI_PLL_LDO
#define MTEST_DSI_PLL_LDO         (MTEST_DSI_PLL_VCORE)
#endif

static void system_switch_to_dsipll(bool dsi)
{
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_52M);
    hal_sys_timer_delay_us(500);

    if (!dsi) {
        hal_cmu_sys_select_pll(HAL_CMU_PLL_BB);
    } else {
        hal_cmu_sys_select_pll(HAL_CMU_PLL_DSI);
    }
    hal_sys_timer_delay_us(500);

    hal_cmu_sys_set_freq(HAL_CMU_FREQ_208M);
    hal_sys_timer_delay_us(500);
}
#endif

struct mtest_opt_t {
    uint16_t full_test : 1;
    uint16_t rsved : 15;
};

struct mtest_dyn_clk_t {
    uint8_t mode;
    uint8_t end_phase;
    struct mtest_opt_t opt;
    enum HAL_CMU_FREQ_T sysfreq[8];
};

//phase------------[0] ----[1]----[2]----[3]
//clock mode 1: osc X4 --> X2
//clock mode 2: osc X4 --> X2 --> X1
//clock mode 3: osc X4 --> X2 --> X1 --> PLL208M
//clock mode 4: osc X4 --> X2 --> PLL208M
//clock mode 5: osc X4 --> PLL208M
//clock mode 6: osc X4 --> X2 --> PLL208M --> DSI

#define NCLK HAL_CMU_FREQ_QTY
static struct mtest_dyn_clk_t dyn_clk_list[] = {
    {
        .mode = 1,
        .end_phase = 2,
        .opt = {0,0},
        .sysfreq = {HAL_CMU_FREQ_104M, HAL_CMU_FREQ_52M, NCLK, NCLK, NCLK, NCLK, NCLK, NCLK},
    },
    {
        .mode = 2,
        .end_phase = 3,
        .opt = {0,0},
        .sysfreq = {HAL_CMU_FREQ_104M, HAL_CMU_FREQ_52M, HAL_CMU_FREQ_26M, NCLK, NCLK,NCLK,NCLK,NCLK},
    },
    {
        .mode = 3,
        .end_phase = 4,
        .opt = {0,0},
        .sysfreq = {HAL_CMU_FREQ_104M, HAL_CMU_FREQ_52M, HAL_CMU_FREQ_26M, HAL_CMU_FREQ_208M, NCLK, NCLK, NCLK, NCLK},
    },
    {
        .mode = 4,
        .end_phase = 3,
        .opt = {0,0},
        .sysfreq = {HAL_CMU_FREQ_104M, HAL_CMU_FREQ_52M, HAL_CMU_FREQ_208M, NCLK, NCLK, NCLK, NCLK, NCLK},
    },
    {
        .mode = 5,
        .end_phase = 2,
        .opt = {0,0},
        .sysfreq = {HAL_CMU_FREQ_104M, HAL_CMU_FREQ_208M, NCLK, NCLK, NCLK, NCLK, NCLK, NCLK},
    },
    {
        .mode = 6,
        .end_phase = 4,
        .opt = {0,0},
        .sysfreq = {HAL_CMU_FREQ_104M, HAL_CMU_FREQ_52M, HAL_CMU_FREQ_208M, HAL_CMU_FREQ_208M, NCLK, NCLK, NCLK, NCLK},
    },
};

static bool mem_test_dyn_clk_handler(enum MEM_TEST_RESULT_T *result)
{
    static uint32_t clk_phase = 0;
    static uint32_t clk_mode = MTEST_CLK_MODE;
    static int clk_idx = -1;

    enum HAL_CMU_FREQ_T req = HAL_CMU_FREQ_QTY;
    bool pll_enable = false;
    POSSIBLY_UNUSED bool dsi_pll = false;


#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 2)
    MT_TRACE(0, "%s: result=%d, clk_mode=%d, clk_phase=%d",
        __func__, *result, clk_mode, clk_phase);
#endif

    if (*result != MEM_TEST_PASSED) {
        return false;
    }
    clk_phase++;
    mt_time = flash_hal_sys_timer_get();

    if (clk_idx < 0) {
        for (uint32_t i = 0; i < ARRAY_SIZE(dyn_clk_list); i++) {
            if (clk_mode == dyn_clk_list[i].mode) {
                clk_idx = i;
                break;
            }
        }
        if (clk_idx < 0) {
            MT_TRACE(0, "%s: cannot find dyn clk list index", __func__);
            *result = MEM_TEST_FAILED;
            return false;
        }
    }
    if (clk_phase == dyn_clk_list[clk_idx].end_phase) {
        return false;
    }
    req = dyn_clk_list[clk_idx].sysfreq[clk_phase];
    if (req == HAL_CMU_FREQ_QTY) {
        MT_TRACE(0, "%s: bad phase=%d,idx=%d", __func__, req, clk_phase, clk_idx);
        *result = MEM_TEST_FAILED;
        return false;
    }
    if (req > HAL_CMU_FREQ_104M) {
        pll_enable = true;
    }
    MT_TRACE(0, "switch clock to %d", req);

#ifdef DSI_PLL_TEST
    if (clk_mode == 6 && clk_phase == 3) {
        dsi_pll = true;
        MT_TRACE(0, "switch to DSI PLL");
    }
#endif

#ifdef MTEST_FULL_DYN_OFF
    mem_full_test = !!dyn_clk_list[clk_idx].opt.full_test;
    MT_TRACE(0, "mem_full_test: %d", mem_full_test);
#endif

    // switch sys freq
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, req);
#ifdef DSI_PLL_TEST
    if (dsi_pll && pll_enable) {
        system_switch_to_dsipll(true);
    }
#endif

    MT_TRACE(0, "Real CPU freq: %u", hal_sys_timer_calc_cpu_freq(5, 0));
    MT_TRACE(0, "switch clock done");

    uint32_t vcore = 0, logic_vcore = 0, ldo = 0;
    bool set_vcore = false;

    // update vcore voltage
    if (!pll_enable) {
#ifdef MTEST_DYN_VOLT_OSC_X2
        if (req == HAL_CMU_FREQ_52M) {
            vcore = (uint32_t)(MTEST_OSC_X2_VCORE * 1000);
            logic_vcore = (uint32_t)(MTEST_OSC_X2_LOGIC_VCORE * 1000);
            ldo = (uint32_t)(MTEST_OSC_X2_LDO * 1000);

            set_vcore = true;
        }
#endif
    } else {
        if (req == HAL_CMU_FREQ_208M) {
#ifdef DSI_PLL_TEST
            if (dsi_pll)
            {
                vcore = (uint32_t)(MTEST_DSI_PLL_VCORE * 1000);
                logic_vcore = (uint32_t)(MTEST_DSI_PLL_LOGIC_VCORE * 1000);
                ldo = (uint32_t)(MTEST_DSI_PLL_LDO * 1000);
            } else
#endif
            {
                vcore = (uint32_t)(MTEST_PLL_VCORE * 1000);
                logic_vcore = (uint32_t)(MTEST_PLL_LOGIC_VCORE * 1000);
                ldo = (uint32_t)(MTEST_PLL_LDO * 1000);
            }

#ifdef MTEST_VCORE_L_SPLIT
            MT_TRACE(0, "split vcore_l and vcore_m");
            pmu_vcore_l_bypass(false);
            MT_TRACE(0, "split done");
#endif

            set_vcore = true;
        }
    }
    if (set_vcore) {
        bool success = false;

        MT_TRACE(0, "SET:vcore=%d,logic_vcore=%d,ldo=%d", vcore, logic_vcore, ldo);
        success = mem_test_set_vcore_volt(vcore, logic_vcore, ldo);
        if (!success) {
            MT_TRACE(0, "set vcore volt failed");
            *result = MEM_TEST_FAILED;
            return false;
        }
        MT_TRACE(0, "vcore done");
    }
    return true;
}
#endif

#ifdef MTEST_LOOP
static bool mem_test_loop_handler(enum MEM_TEST_RESULT_T *result)
{
    bool restart = true;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 2)
    MT_TRACE(0, "%s: result=%d", __func__, *result);
#endif

#ifdef MTEST_DYN_CLK
    restart = mem_test_dyn_clk_handler(result);
#endif
    return restart;
}
#endif /* MTEST_LOOP */

#if defined(MTEST_BUILTIN) && defined(MTEST_REBOOT)
static void mem_test_save_persitent_flags(uint32_t flag)
{
#if defined(CHIP_BEST1501)
    #define MTEST_RES_SAVE_REG (0x20040150)
    *(volatile uint32_t *)MTEST_RES_SAVE_REG = flag;
#elif defined(CHIP_BEST1600)
    /* pmu_memtest_set_flag(flag); */
#endif
}
#endif

NORETURN void mem_test_done(enum MEM_TEST_RESULT_T result)
{
    MT_TRACE(0," ");
    if (result == MEM_TEST_PASSED) {
#if !defined(MTEST_LOOP)
        hal_cmu_simu_pass();
        MT_TRACE(0,">>>>>> Memory Test Passed <<<<<<");
#else
        MT_TRACE(0,"Sequence Done, %5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - mt_time));
#endif
    } else if (result == MEM_TEST_FAILED) {
        hal_cmu_simu_fail();
        MT_TRACE(0,"****** Memory Test Failed ******");
        goto _exit;
    } else {
        MT_TRACE(0,"****** Memory Test Internal Error ******");
    }
    MT_TRACE(0," ");

#ifdef MTEST_LOOP
    bool restart = mem_test_loop_handler(&result);

    if (result == MEM_TEST_FAILED) {
        hal_cmu_simu_fail();
        MT_TRACE(0,"****** Memory Test Failed ******");
        goto _exit;
    }
#ifdef MTEST_EXTRA_TIMES
    static int32_t test_times = MTEST_EXTRA_TIMES;
    MT_TRACE(0," restart %d extra times %d", restart, test_times);
    if (--test_times <= 0) {
        restart = false;
    }
#endif
    if (restart) {
        hal_cmu_simu_tag(MTEST_MODULE_SRAM);
        mem_test_set_module_tag(MTEST_MODULE_SRAM);
        MT_TRACE(0, "========> INIT SIMU RES: %x",hal_cmu_simu_get_val());
        restart_mem_test();
    } else {
        if (result == MEM_TEST_PASSED) {
            MT_TRACE(0,"Sequence Done, %5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - mt_time));
            MT_TRACE(0,">>>>>> Memory Test Passed <<<<<<");
            hal_cmu_simu_pass();
        }
    }
#endif

_exit:
    MT_TRACE(0, "========> FINAL SIMU RES: %x",hal_cmu_simu_get_val());

    mem_test_update_info();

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

#if defined(MTEST_BUILTIN) && defined(MTEST_REBOOT)
    uint32_t mem_res = hal_cmu_simu_get_val();
    mem_test_save_persitent_flags(mem_res);

    pmu_reboot();
#endif

    SAFE_PROGRAM_STOP();
}

static void init_ram_array(struct RAM_DESC_T *ram, uint32_t count)
{
    uint32_t i;

    if (count != ARRAY_SIZE(cfg_ram_array)) {
        hal_cmu_simu_set_val(0xEEEE0002);
        MT_TRACE(2,"*** Bad ram array count %u (shoud == %u)", count, ARRAY_SIZE(cfg_ram_array));
        mem_test_done(MEM_TEST_INTERNAL_ERROR);
    }

    for (i = 0; i < count; i++) {
        // Avoid memcpy in flash run when MTEST_LOOP=1 (no ram code should be used)
        ram[i].addr = cfg_ram_array[i].addr;
        ram[i].size = cfg_ram_array[i].size;
    }

    for (i = 0; i < count; i++) {
        if (ram[i].size == 0) {
            if (i + 1 < count && ram[i + 1].size == 0) {
                ram[i].size = ram[i + 1].addr - ram[i].addr;
            } else {
                if (RAM0_BASE + RAM_TOTAL_SIZE >= ram[i].addr) {
                    ram[i].size = RAM0_BASE + RAM_TOTAL_SIZE - ram[i].addr;
                } else {
                    hal_cmu_simu_set_val(0xEEEE0003);
                    MT_TRACE(0, "*** Bad total ram size 0x%08X (RAM0_BASE=0x%08X RAM%u_BASE=0x%08X)", RAM_TOTAL_SIZE, RAM0_BASE, i, ram[i].addr);
                    mem_test_done(MEM_TEST_INTERNAL_ERROR);
                    ram[i].size = 0;
                }
            }
        }
    }
}

#ifdef PROGRAMMER

enum RAM_BLOCK_STATUS_T {
    RAM_BLOCK_NO_CODE,
    RAM_BLOCK_FULL_CODE,
    RAM_BLOCK_FRONT_CODE,
};

static enum RAM_BLOCK_STATUS_T ram_status[ARRAY_SIZE(cfg_ram_array)];
static struct RAM_DESC_T ram_array[ARRAY_SIZE(cfg_ram_array)];
static uint32_t run1_sp;
static int reloc_offset;
static bool reloc_needed;

NOINLINE NORETURN static void ram_test_programmer_run2(void)
{
    int ret;
    uint32_t i;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0," ");
    MT_TRACE(0,"Test memory run2");
    MT_TRACE(0,"==============================================================");
#endif

    for (i = 0; i < ARRAY_SIZE(ram_array); i++) {
        if (ram_array[i].size == 0) {
            continue;
        }
        if (ram_status[i] == RAM_BLOCK_FULL_CODE) {
            ret = mem_test_suite(ram_array[i].addr, ram_array[i].size);
        } else if (ram_status[i] == RAM_BLOCK_FRONT_CODE) {
            ret = mem_test_suite(ram_array[i].addr, run1_sp - ram_array[i].addr);
        } else {
            continue;
        }
        if (ret) {
            goto _err_exit;
        }
    }

    mem_test_done(MEM_TEST_PASSED);

_err_exit:
    mem_test_done(MEM_TEST_FAILED);
}

NOINLINE NORETURN static void ram_test_programmer_run1(void)
{
    int ret;
    uint32_t i;
    bool reloc;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0," ");
    MT_TRACE(0,"Test memory run1");
    MT_TRACE(0,"==============================================================");
#endif

    reloc = false;

    for (i = 0; i < ARRAY_SIZE(ram_array); i++) {
        if (ram_array[i].size == 0) {
            continue;
        }
        if (ram_status[i] == RAM_BLOCK_NO_CODE) {
            ret = mem_test_suite(ram_array[i].addr, ram_array[i].size);
        } else if (ram_status[i] == RAM_BLOCK_FRONT_CODE) {
            ret = mem_test_suite(run1_sp, ram_array[i].addr + ram_array[i].size - run1_sp);
            reloc = true;
        } else {
            reloc = true;
        }
        if (ret) {
            goto _err_exit;
        }
    }

    reloc_needed = reloc;

    if (reloc) {
        relocate_code(2);
    } else {
        mem_test_done(MEM_TEST_PASSED);
    }

_err_exit:
    mem_test_done(MEM_TEST_FAILED);
}

NOINLINE NORETURN static void relocate_code(int part)
{
    POSSIBLY_UNUSED uint32_t new_addr;
    POSSIBLY_UNUSED uint32_t old_run_sp;
    POSSIBLY_UNUSED uint32_t new_run_sp;
    POSSIBLY_UNUSED uint32_t old_run_func;
    POSSIBLY_UNUSED uint32_t new_run_func;
    int offset;
    struct RELOC_RUN_CFG_T reloc_cfg;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0," ");
    MT_TRACE(0,"Relocate run%u", part);
    MT_TRACE(0,"==============================================================");
#endif

    if (part == 2) {
        if (reloc_offset) {
            offset = reloc_offset;
        } else {
            offset = run1_sp - (uint32_t)__got_info_start;
            offset = (offset + 0x1000 - 1) & ~(0x1000 - 1);
            reloc_offset = offset;
        }
    } else {
        offset = -reloc_offset;
    }

    new_addr = (uint32_t)__got_info_start + offset;
    if (part == 2) {
        old_run_sp = run1_sp;
        new_run_sp = run1_sp + offset;
        old_run_func = (uint32_t)ram_test_programmer_run2;
    } else {
        old_run_sp = run1_sp - offset;
        new_run_sp = run1_sp;
        old_run_func = (uint32_t)ram_test_programmer_run1;
    }
    new_run_func = old_run_func + offset;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(1,"offset  =0x%08X size    =0x%08X", offset, (uint32_t)__HeapLimit - (uint32_t)__got_info_start);
    MT_TRACE(2,"old_got =0x%08X new_got =0x%08X", (uint32_t)__got_info_start, (uint32_t)new_addr);
    MT_TRACE(2,"old_sp  =0x%08X new_sp  =0x%08X", old_run_sp, new_run_sp);
    MT_TRACE(2,"old_run%u=0x%08X new_run%u=0x%08X", part, (uint32_t)old_run_func, part, (uint32_t)new_run_func);
#endif

    if (new_run_sp > (RAM_BASE + RAM_SIZE)) {
        hal_cmu_simu_set_val(0xEEEE0001);
        MT_TRACE(1,"*** Bad new_run_sp=0x%X (not in RAM)", new_run_sp);
        MT_TRACE(1,"*** RAM_END=0x%08X", (RAM_BASE + RAM_SIZE));
        mem_test_done(MEM_TEST_INTERNAL_ERROR);
    }

    // TODO: Update and copy vector table ???

    memset(&reloc_cfg, 0, sizeof(reloc_cfg));
    reloc_cfg.reloc_start = (uint32_t)__got_info_start;
    reloc_cfg.reloc_end = (uint32_t)__HeapLimit;
    reloc_cfg.offset = offset;
    reloc_cfg.new_sp = new_run_sp;
    reloc_cfg.new_sp_lim = new_run_sp - MIN_STACK_SIZE;
    reloc_cfg.new_entry = (uint32_t)new_run_func;
    reloc_run(&reloc_cfg);
}

NORETURN static void start_programmer_run1(void)
{
    if (reloc_needed) {
        relocate_code(1);
    } else {
        __set_MSP(run1_sp);
#ifdef __ARM_ARCH_8M_MAIN__
        __set_MSPLIM(run1_sp - MIN_STACK_SIZE);
#endif
        __ISB();
        ram_test_programmer_run1();
    }
}

void ram_test_programmer(void)
{
    uint32_t i;

    init_ram_array(ram_array, ARRAY_SIZE(ram_array));

    mt_time = flash_hal_sys_timer_get();

    run1_sp = (uint32_t)__HeapLimit + MIN_STACK_SIZE;
    if (run1_sp > (RAM_BASE + RAM_SIZE)) {
        hal_cmu_simu_set_val(0xEEEE0000);
        MT_TRACE(1,"*** Bad run1_sp=0x%08X (not in RAM)", run1_sp);
        MT_TRACE(2,"*** __HeapLimit=0x%08X RAM_END=0x%08X", (uint32_t)__HeapLimit, (uint32_t)(RAM_BASE + RAM_SIZE));
        mem_test_done(MEM_TEST_INTERNAL_ERROR);
    }
    MT_TRACE(1,"run1_sp=%x", run1_sp);

    for (i = 0; i < ARRAY_SIZE(ram_array); i++) {
        if (ram_array[i].size == 0 ||
                (ram_array[i].addr + ram_array[i].size) <= (uint32_t)__got_info_start ||
                run1_sp <= ram_array[i].addr) {
            ram_status[i] = RAM_BLOCK_NO_CODE;
            MT_TRACE(2,"RAM BLOCK 0x%08X (0x%08X): NO CODE", ram_array[i].addr, ram_array[i].size);
        } else if (ram_array[i].addr <= run1_sp && run1_sp < (ram_array[i].addr + ram_array[i].size)) {
            ram_status[i] = RAM_BLOCK_FRONT_CODE;
            MT_TRACE(2,"RAM BLOCK 0x%08X (0x%08X): FRONT CODE", ram_array[i].addr, ram_array[i].size);
        } else {
            ram_status[i] = RAM_BLOCK_FULL_CODE;
            MT_TRACE(2,"RAM BLOCK 0x%08X (0x%08X): FULL CODE", ram_array[i].addr, ram_array[i].size);
        }
    }

    start_programmer_run1();
}

#else

static NAKED int sp_ram_test_flash_run(uint32_t addr, uint32_t size)
{
    asm volatile(
        "movs r4, r0;"
        "movs r5, r1;"
        "movs r6, lr;"
        "adds r2, r4, r5;"
        "msr msp, r2;"
#ifdef __ARM_ARCH_8M_MAIN__
        "ldr r3, =" TO_STRING(MIN_STACK_SIZE) ";"
        "subs r3, r2, r3;"
        "msr msplim, r3;"
#endif
        "isb;"
        "lsrs r1, r5, #1;"
        "bl mem_test_suite;"
        "cmp r0, 0;"
        "it ne;"
        "bxne r6;"
        "lsrs r1, r5, #1;"
        "adds r2, r4, r1;"
        "msr msp, r2;"
#ifdef __ARM_ARCH_8M_MAIN__
        "ldr r3, =" TO_STRING(MIN_STACK_SIZE) ";"
        "subs r3, r2, r3;"
        "msr msplim, r3;"
#endif
        "isb;"
        "movs r0, r2;"
        "bl mem_test_suite;"
        "bx r6;"
    );

#ifndef __ARMCC_VERSION
    return 0;
#endif
}

// PIE codes in flash cannot run if relocating RAM code or data:
// 1) Long calls still use absolute address in helper functions
//    (e.g., calling ram functions within flash codes)
// 2) Global variables are accesssed via relative address to flash address.
//    Since flash address is fixed, the global variable address is also fixed.
// In order to verify 100% ram in the flash test code, no global variable should
// be used during the test. The stack ram will be checked by relocating sp pointer.
NOINLINE NORETURN static void ram_test_flash_run(void)
{
    int ret;
    uint32_t sp_loc;
    uint32_t i;
    uint32_t cur_sp;
    struct RAM_DESC_T ram_array[ARRAY_SIZE(cfg_ram_array)];

    cur_sp = __get_MSP();
    MT_TRACE(0, "SP=0x%08X", cur_sp);

    init_ram_array(ram_array, ARRAY_SIZE(ram_array));

    sp_loc = ARRAY_SIZE(ram_array);

    for (i = 0; i < ARRAY_SIZE(ram_array); i++) {
        if (ram_array[i].size == 0) {
            continue;
        }
        if (ram_array[i].addr <= cur_sp && cur_sp < (ram_array[i].addr + ram_array[i].size)) {
            sp_loc = i;
            continue;
        }
        ret = mem_test_suite(ram_array[i].addr, ram_array[i].size);
        if (ret) {
            goto _err_exit;
        }
    }

    if (sp_loc < ARRAY_SIZE(ram_array)) {
        MT_TRACE(0," ");
        MT_TRACE(3,"Test SP memory Address=0x%08X Size=0x%X SP=0x%08X", ram_array[sp_loc].addr, ram_array[sp_loc].size, cur_sp);
        MT_TRACE(0,"==============================================================");
        if (ram_array[sp_loc].size < (MIN_STACK_SIZE * 2)) {
            MT_TRACE(1,"Error: SP memory block too small to test (< %u)", (MIN_STACK_SIZE * 2));
            mem_test_done(MEM_TEST_INTERNAL_ERROR);
        }

        // !!! CAUTION !!!
        // SP will be changed and no local stack variable can be used
        ret = sp_ram_test_flash_run(ram_array[sp_loc].addr, ram_array[sp_loc].size);
        if (ret) {
            goto _err_exit;
        }
    }

    mem_test_done(MEM_TEST_PASSED);

_err_exit:
    mem_test_done(MEM_TEST_FAILED);
}

NORETURN static void start_flash_run(void)
{
    __set_MSP((uint32_t)__StackTop);
#ifdef __ARM_ARCH_8M_MAIN__
    __set_MSPLIM((uint32_t)__StackLimit);
#endif
    __ISB();
    ram_test_flash_run();
}

void ram_test_flash(void)
{
    start_flash_run();
}
#endif

NORETURN void restart_mem_test(void)
{
#ifdef PROGRAMMER
    start_programmer_run1();
#else
    start_flash_run();
#endif
}

void mem_test(void)
{
    int_lock();
    hal_cmu_simu_tag(MTEST_MODULE_SRAM);
    mem_test_set_module_tag(MTEST_MODULE_SRAM);
#ifdef PROGRAMMER
    ram_test_programmer();
#else
    ram_test_flash();
#endif
}
#endif /* MTEST_UNIQUE */

