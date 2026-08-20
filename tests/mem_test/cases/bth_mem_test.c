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
#if defined(BTH_MEM_TEST)
#include "cmsis.h"
#include "string.h"
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "mem_test.h"
#include "bt_host.h"

#if defined(CHIP_SUBSYS_BTH)
//#define MTEST_FAST_RW32
//#define MTEST_FAST_RW16
//#define MTEST_FAST_RW8

#define MTEST_FULL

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

extern uint32_t __StackTop[];
extern uint32_t __StackLimit[];
extern uint32_t __HeapLimit[];
extern uint32_t __got_info_start[];
extern uint32_t __exec_struct_start[];

struct RAM_DESC_T {
    uint32_t addr;
    uint32_t size;
};

static const struct RAM_DESC_T cfg_ram_array[] = {
#ifdef BTH_RAM_BASE
    { BTH_RAM_BASE, BTH_RAM_SIZE, },
#endif
};

struct mem_test_err_t {
    uint32_t addr;
    uint32_t err_val;
    uint32_t org_val;
};

static uint32_t g_mt_errcnt = 0;
static uint32_t g_mt_module = 0;
static uint32_t g_mt_case = 0;
static uint32_t g_mt_result = 0;
static uint32_t g_mt_result_msg[5];
static struct mem_test_err_t g_mt_err;

#ifndef BTH_MEM_TEST_BUFF_SIZE
#define BTH_MEM_TEST_BUFF_SIZE 0x40000
#endif

static uint32_t bth_tst_buff[BTH_MEM_TEST_BUFF_SIZE/4];

void mem_test_save_error(uint32_t addr, uint32_t errval, uint32_t orgval)
{
    g_mt_err.addr = addr;
    g_mt_err.err_val = errval;
    g_mt_err.org_val = orgval;

    g_mt_errcnt++;
}

static POSSIBLY_UNUSED int mem_test_data_bus(uint32_t addr)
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
            TRACE(3,"DataBusError: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)start, val, pattern);
            return 1;
        }
    }

    return 0;
}

static POSSIBLY_UNUSED int mem_test_addr_bus(uint32_t addr, uint32_t size)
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
            TRACE(3,"AddrBusError1: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
    }
    start[t] = pattern;

    for (t = 1; &start[t] < end; t <<= 1) {
        start[t] = anti_pattern;
        val = start[0];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[0], val, pattern);
            TRACE(3,"AddrBusError2: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[0], val, pattern);
            return 2;
        }
        for (i = 1; &start[i] < end; i <<= 1) {
            val = start[i];
            if ((val != pattern) && (i != t)) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                TRACE(3,"AddrBusError3: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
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
                TRACE(3,"MEMERR-%d: addr=%X val=0x%X pattern=%X", bits, erraddr, errval, pattern);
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
                TRACE(3,"MEMERR-%d: addr=%X val=0x%X pattern=%X", bits, erraddr, errval, pattern);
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
                TRACE(3,"MEMERR-%d: addr=%X val=0x%X pattern=%X", bits, erraddr, errval, pattern);
            }
            src++;
        }
    }
    return erraddr;
}

static POSSIBLY_UNUSED int mem_test_device_32bit_fast(uint32_t addr, uint32_t size)
{
    volatile uint32_t *start = (volatile uint32_t *)addr;
    volatile uint32_t *end = start + size / 4;
    int i;
    uint32_t pattern;
    uint32_t val;
    uint32_t eaddr, eval;

#define BSIZE 8
    uint32_t bcnt = (size / 4) / BSIZE;
    uint32_t mcnt = (size / 4) % BSIZE;
    if (bcnt > 0) {
        uint64_t sum_val, sum_patt;
        pattern = 1;
        do {
            pattern  = pattern;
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

            pattern++;
            start += BSIZE;
            bcnt--;
        } while (bcnt > 0);
        if (mcnt > 0) {
//            TRACE(3, "last data32: mcnt=%d, start=%x", mcnt, (uint32_t)start);
            for (i = 0; i < mcnt; i++) {
                pattern = pattern;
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
                pattern++;
            }
        }
        return 0;
_fail1:
        eaddr = find_mem_erraddr((uint32_t)&start[0], (uint32_t)&start[7], pattern, 32);
        eval  = (uint32_t)(*(volatile uint32_t *)eaddr);
        mem_test_save_error(eaddr, eval, pattern);
        TRACE(3, "Device32BitErr3: addr=%08X, patt=%08X: sval=%08X %08X, spatt=%08X %08X",
            (uint32_t)start, pattern,
            (uint32_t)(sum_val>>32), (uint32_t)(sum_val),
            (uint32_t)(sum_patt>>32), (uint32_t)(sum_patt));
        return 3;
_fail2:
        eaddr = (uint32_t)&start[i];
        eval  = (uint32_t)val;
        mem_test_save_error(eaddr, eval, pattern);
        TRACE(3,"Device32BitError4: addr=0x%08X val=0x%08X pattern=0x%08X",
            (uint32_t)&start[i], val, pattern);
        return 4;
    } else {
        for (i = 0; &start[i] < end; i++) {
            pattern = i + 1;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                TRACE(3,"Device32BitError1: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
                return 1;
            }
            pattern = ~pattern;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                TRACE(3,"Device32BitError2: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
                return 2;
            }
        }
    }

    return 0;
}

static POSSIBLY_UNUSED int mem_test_device_32bit_slow(uint32_t addr, uint32_t size)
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
            TRACE(3,"Device32BitError1: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            TRACE(3,"Device32BitError2: addr=0x%08X val=0x%08X pattern=0x%08X", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

static POSSIBLY_UNUSED int mem_test_device_16bit_fast(uint32_t addr, uint32_t size)
{
    volatile uint16_t *start = (volatile uint16_t *)addr;
    volatile uint16_t *end = start + size / 2;
    int i;
    uint16_t pattern;
    uint16_t val;
    uint32_t eaddr, eval;

#define BSIZE 8
    uint32_t bcnt = (size / 4) / BSIZE;
    uint32_t mcnt = (size / 4) % BSIZE;
    if (bcnt > 0) {
        uint32_t sum_val, sum_patt;
        pattern = 1;
        do {
            pattern  = pattern;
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

            pattern++;
            start += BSIZE;
            bcnt--;
        } while (bcnt > 0);
        if (mcnt > 0) {
//            TRACE(3, "last data32: mcnt=%d, start=%x", mcnt, (uint32_t)start);
            for (i = 0; i < mcnt; i++) {
                pattern = pattern;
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
                pattern++;
            }
        }
        return 0;
_fail1:
        eaddr = find_mem_erraddr((uint32_t)&start[0], (uint32_t)&start[7], pattern, 16);
        eval  = (uint16_t)(*(volatile uint16_t *)eaddr);
        mem_test_save_error(eaddr, eval, pattern);
        TRACE(3, "Device16BitErr3: addr=%08X, patt=%04X: sval=%08X, spatt=%08X",
            (uint32_t)start, pattern, sum_val, sum_patt);
        return 3;
_fail2:
        eaddr = (uint32_t)&start[i];
        eval  = val;
        mem_test_save_error(eaddr, eval, pattern);
        TRACE(3,"Device16BitError4: addr=0x%08X val=0x%04X pattern=0x%04X",
            (uint32_t)&start[i], val, pattern);
        return 4;
    } else {
        for (i = 0; &start[i] < end; i++) {
            pattern = i + 1;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                TRACE(3,"Device16BitError1: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
                return 1;
            }
            pattern = ~pattern;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                TRACE(3,"Device16BitError2: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
                return 2;
            }
        }
    }

    return 0;
}

static POSSIBLY_UNUSED int mem_test_device_16bit_slow(uint32_t addr, uint32_t size)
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
            TRACE(3,"Device16BitError1: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            TRACE(3,"Device16BitError2: addr=0x%08X val=0x%04X pattern=0x%04X", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

static POSSIBLY_UNUSED int mem_test_device_8bit_fast(uint32_t addr, uint32_t size)
{
    volatile uint8_t *start = (volatile uint8_t *)addr;
    volatile uint8_t *end = start + size;
    int i;
    uint8_t pattern;
    uint8_t val;
    uint32_t eaddr, eval;

#define BSIZE 8
    uint32_t bcnt = (size / 4) / BSIZE;
    uint32_t mcnt = (size / 4) % BSIZE;
    if (bcnt > 0) {
        uint32_t sum_val, sum_patt;
        pattern = 1;
        do {
            pattern  = pattern;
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

            pattern++;
            start += BSIZE;
            bcnt--;
        } while (bcnt > 0);
        if (mcnt > 0) {
//            TRACE(3, "last data32: mcnt=%d, start=%x", mcnt, (uint32_t)start);
            for (i = 0; i < mcnt; i++) {
                pattern = pattern;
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
                pattern++;
            }
        }
        return 0;
_fail1:
        eaddr = find_mem_erraddr((uint32_t)&start[0], (uint32_t)&start[7], pattern, 8);
        eval  = (uint32_t)(*(volatile uint8_t *)eaddr);
        mem_test_save_error(eaddr, eval, pattern);
        TRACE(3, "Device16BitErr3: addr=%08X, patt=%02X: sval=%08X, spatt=%08X",
            (uint32_t)start, pattern, sum_val, sum_patt);
        return 3;
_fail2:
        eaddr = (uint32_t)&start[i];
        eval  = val;
        mem_test_save_error(eaddr, eval, pattern);
        TRACE(3,"Device16BitError4: addr=0x%08X val=0x%02X pattern=0x%02X",
            (uint32_t)&start[i], val, pattern);
        return 4;
    } else {
        for (i = 0; &start[i] < end; i++) {
            pattern = i + 1;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                TRACE(3,"Device8BitError1: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
                return 1;
            }
            pattern = ~pattern;
            start[i] = pattern;
            val = start[i];
            if (val != pattern) {
                mem_test_save_error((uint32_t)&start[i], val, pattern);
                TRACE(3,"Device8BitError2: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
                return 2;
            }
        }
    }
    return 0;
}

static POSSIBLY_UNUSED int mem_test_device_8bit_slow(uint32_t addr, uint32_t size)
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
            TRACE(3,"Device8BitError1: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_save_error((uint32_t)&start[i], val, pattern);
            TRACE(3,"Device8BitError2: addr=0x%08X val=0x%02X pattern=0x%02X", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

#if defined(MTEST_FAST_RW32)
static POSSIBLY_UNUSED int mem_test_device_32bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_32bit_fast")));
#else
static POSSIBLY_UNUSED int mem_test_device_32bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_32bit_slow")));
#endif
#if defined(MTEST_FAST_RW16)
static POSSIBLY_UNUSED int mem_test_device_16bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_16bit_fast")));
#else
static POSSIBLY_UNUSED int mem_test_device_16bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_16bit_slow")));
#endif
#if defined(MTEST_FAST_RW8)
static POSSIBLY_UNUSED int mem_test_device_8bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_8bit_fast")));
#else
static POSSIBLY_UNUSED int mem_test_device_8bit(uint32_t addr, uint32_t size) __attribute__((alias("mem_test_device_8bit_slow")));
#endif

int mem_test_set_module_state(enum MTEST_MODULE_T mod, enum MTEST_CASE_T tc, enum MEM_TEST_RESULT_T result)
{
    g_mt_module |= (1<<mod);
    g_mt_case |= (1<<tc);

    if (!(g_mt_module & (1<<mod))) {
        return -1;
    }
    if (!(g_mt_case & (1<<tc))) {
        return -2;
    }
    if (result == MEM_TEST_FAILED) {
        g_mt_result &= (~(1<<tc));
    } else {
        g_mt_result |= (1<<tc);
    }
    return 0;
}

void mem_test_set_module_case_tag(enum MTEST_CASE_T tc)
{
}

static void mem_test_init_state(void)
{
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_DATA_BUS, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_ADDR_BUS, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_RW32, MEM_TEST_FAILED);
#ifdef MTEST_FULL
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_RW16, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_SRAM, MTEST_CASE_SRAM_RW8,  MEM_TEST_FAILED);
#endif
}

static void mem_test_set_pass_state(int tc)
{
    mem_test_set_module_state(MTEST_MODULE_SRAM, (enum MTEST_CASE_T)tc, MEM_TEST_PASSED);
}

static int mem_test_suite(uint32_t addr, uint32_t size)
{
    int ret;
    POSSIBLY_UNUSED uint32_t time;

    TRACE(0," ");
    TRACE(2,"Test memory Address=0x%08X Size=0x%X", addr, size);
    TRACE(0,"---------------------------------------------");
    mem_test_init_state();

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_DATA_BUS);
    TRACE(0,"Test memory data bus");
    time = flash_hal_sys_timer_get();
    ret = mem_test_data_bus(addr);
    TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_DATA_BUS);

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_ADDR_BUS);
    TRACE(0,"Test memory address bus");
    time = flash_hal_sys_timer_get();
    ret = mem_test_addr_bus(addr, size);
    TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_ADDR_BUS);

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_RW32);
    TRACE(0,"Test memory 32-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_32bit(addr, size);
    TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_RW32);

#ifdef MTEST_FULL
    mem_test_set_module_case_tag(MTEST_CASE_SRAM_RW16);
    TRACE(0,"Test memory 16-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_16bit(addr, size);
    TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_RW16);

    mem_test_set_module_case_tag(MTEST_CASE_SRAM_RW8);
    TRACE(0,"Test memory 8-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_8bit(addr, size);
    TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    mem_test_set_pass_state(MTEST_CASE_SRAM_RW8);
#endif

    return 0;
}

void mem_test_done(enum MEM_TEST_RESULT_T result)
{
    TRACE(0, "TEST RESULT: %d", result);
    TRACE(0, "TEST INFO:");
    TRACE(0, "g_mt_case:   %x", g_mt_case);
    TRACE(0, "g_mt_module: %x", g_mt_module);
    TRACE(0, "g_mt_result: %x", g_mt_result);
    TRACE(0, "g_mt_errcnt: %x", g_mt_errcnt);
    if (g_mt_errcnt > 0) {
        TRACE(0, "g_mt_err.addr   : %x", g_mt_err.addr);
        TRACE(0, "g_mt_err.err_val: %x", g_mt_err.err_val);
        TRACE(0, "g_mt_err.org_val: %x", g_mt_err.org_val);
    }
    if (result == MEM_TEST_PASSED) {
        if ((g_mt_errcnt == 0) && (g_mt_result == g_mt_case)) {
            TRACE(0,">>>>>> Memory Test Passed <<<<<<");
            return;
        }
    }
    TRACE(0,"****** Memory Test Internal Error ******");
}

enum RAM_BLOCK_STATUS_T {
    RAM_BLOCK_NO_CODE,
    RAM_BLOCK_FULL_CODE,
    RAM_BLOCK_FRONT_CODE,
};

static enum RAM_BLOCK_STATUS_T ram_status[ARRAY_SIZE(cfg_ram_array)];
static struct RAM_DESC_T ram_array[ARRAY_SIZE(cfg_ram_array)];

static void init_ram_array(struct RAM_DESC_T *ram, uint32_t count)
{
    uint32_t i;

    TRACE(1, "%s:", __func__);

    if (count != ARRAY_SIZE(cfg_ram_array)) {
        TRACE(2,"*** Bad ram array count %u (shoud == %u)", count, ARRAY_SIZE(cfg_ram_array));
        mem_test_done(MEM_TEST_INTERNAL_ERROR);
    }

    for (i = 0; i < count; i++) {
        // Avoid memcpy in flash run when MTEST_LOOP=1 (no ram code should be used)
        //ram[i].addr = cfg_ram_array[i].addr+0x100;
        //ram[i].size = cfg_ram_array[i].size;
        ram[i].addr = (uint32_t)bth_tst_buff;
        ram[i].size = BTH_MEM_TEST_BUFF_SIZE;
        ram_status[i] = RAM_BLOCK_FULL_CODE;
        TRACE(1, "ram[%d]: addr=0x%x, size=0x%x", i, ram[i].addr, ram[i].size);
    }

    for (i = 0; i < count; i++) {
        if (ram[i].size == 0) {
            if (i + 1 < count && ram[i + 1].size == 0) {
                ram[i].size = ram[i + 1].addr - ram[i].addr;
            } else {
                if (RAM0_BASE + RAM_TOTAL_SIZE > ram[i].addr) {
                    ram[i].size = RAM0_BASE + RAM_TOTAL_SIZE - ram[i].addr;
                } else {
                    TRACE(0, "*** Bad total ram size 0x%08X (RAM0_BASE=0x%08X RAM%u_BASE=0x%08X)", RAM_TOTAL_SIZE, RAM0_BASE, i, ram[i].addr);
                    mem_test_done(MEM_TEST_INTERNAL_ERROR);
                    ram[i].size = 0;
                }
            }
        }
    }
}

static void bth_init_mem_test_env(void)
{
    TRACE(1, "%s:", __func__);

    enum HAL_CMU_FREQ_T freq = HAL_CMU_FREQ_26M;

#if (BTH_MEM_TEST_CLOCK == 208)
    freq = HAL_CMU_FREQ_208M;
#elif (BTH_MEM_TEST_CLOCK == 104)
    freq = HAL_CMU_FREQ_104M;
#elif (BTH_MEM_TEST_CLOCK == 52)
    freq = HAL_CMU_FREQ_52M;
#else
    freq = HAL_CMU_FREQ_26M;
#endif
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_1, freq);
    TRACE(1, "BTH_MEM_TEST_CLOCK=%d", BTH_MEM_TEST_CLOCK);

    g_mt_module |= (1<<MTEST_MODULE_SRAM);
    g_mt_case |= (1<<MTEST_CASE_SRAM_DATA_BUS);
    g_mt_case |= (1<<MTEST_CASE_SRAM_ADDR_BUS);
    g_mt_case |= (1<<MTEST_CASE_SRAM_RW32);
#ifdef MTEST_FULL
    g_mt_case |= (1<<MTEST_CASE_SRAM_RW16);
    g_mt_case |= (1<<MTEST_CASE_SRAM_RW8);
#endif

    init_ram_array(ram_array, ARRAY_SIZE(ram_array));
}

static void bth_run_mem_test(void)
{
    int ret;
    uint32_t i;

    TRACE(0," ");
    TRACE(0,"Test memory run2");
    TRACE(0,"==============================================================");

    for (i = 0; i < ARRAY_SIZE(ram_array); i++) {
        if (ram_status[i] == RAM_BLOCK_FULL_CODE) {
            ret = mem_test_suite(ram_array[i].addr, ram_array[i].size);
        } else if (ram_status[i] == RAM_BLOCK_FRONT_CODE) {
            //ret = mem_test_suite(ram_array[i].addr, run1_sp - ram_array[i].addr);
            ASSERT(false, "%s: invalid ram_status=%d", __func__, ram_status[i]);
        } else {
            continue;
        }
        if (ret) {
            goto _err_exit;
        }
    }

    mem_test_done(MEM_TEST_PASSED);
    return;

_err_exit:
    mem_test_done(MEM_TEST_FAILED);
}

static void bth_send_mem_test_result(void)
{
    int ret = 0;
    uint32_t flag = 0xFA11;

    TRACE(1, "%s:", __func__);

    if ((g_mt_errcnt == 0) && (g_mt_result == g_mt_case)) {
        flag = 0x9A55;
    }
    g_mt_result_msg[0] = 0xB8B8;
    g_mt_result_msg[1] = flag;
    g_mt_result_msg[2] = g_mt_errcnt;
    g_mt_result_msg[3] = g_mt_result;
    g_mt_result_msg[4] = g_mt_case;

    ret = bt_host_send(&g_mt_result_msg, sizeof(g_mt_result_msg));
    ASSERT(ret == 0, "%s: bt_host_send cmd failed: %d", __func__, ret);
}

void bth_mem_test(void)
{
    TRACE(1, "%s:", __func__);

    bth_init_mem_test_env();
    bth_run_mem_test();
    bth_send_mem_test_result();
}
#endif /* CHIP_SUBSYS_BTH */
#endif /* BTH_MEM_TEST */

