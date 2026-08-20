/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "hal_timer.h"
#include "hal_trace.h"
#include "mem_test.h"

#define MEM_TRACE MT_TRACE

#define CONFIG_MEM_TEST_ACCESS
#define CONFIG_SYS_ALT_MEMTEST

void WEAK mem_test_save_error(uint32_t addr, uint32_t errval, uint32_t orgval) { }

void serial_puts(const char *s)
{
    MEM_TRACE(1,"%s", s);
}

void print_u32(uint32_t v)
{
    MEM_TRACE(1,"%02x", v);
}

void print_u8(uint8_t v)
{
    MEM_TRACE(1,"%02x", v);
}

void mdelay(uint32_t ms)
{
    hal_sys_timer_delay(MS_TO_TICKS(ms));
}

int serial_getc(void)
{
    return 'x';
}

int serial_tstc(void)
{
    return 0;
}

void dump_mem_buf(uint8_t *buf, uint32_t len)
{
    uint32_t i;

    MEM_TRACE(3,"%s: buf=%8x, len=%d", __func__, (uint32_t)buf, len);

    for(i = 0; i < len; i+=8) {
        MEM_TRACE(8,"%02x %02x %02x %02x %02x %02x %02x %02x",
            buf[i+0], buf[i+1], buf[i+2], buf[i+3],
            buf[i+4], buf[i+5],buf[i+6], buf[i+7]);
    }
}

void do_test_memory_read(int iter, unsigned long addr, int size)
{
    int i, j;
    register unsigned long temp = 0;

    for(j=0; j<iter; j++) {
        for(i=0; i<size; i+=4) {
            temp += *(volatile unsigned long*)(addr+i);
        }
    }
}

void do_test_memory_write(int iter, unsigned long addr, int size)
{
    int i, j;
    unsigned long temp = 0xababcdcd;

    for(j=0; j<iter; j++) {
        for(i=0; i<size; i+=4) {
            *(volatile unsigned long*)(addr+i) = temp;
        }
    }
}

void do_test_memory_rw(int iter, unsigned long addr, int size)
{
    int i, j;
    unsigned long temp;

    for(j=0; j<iter; j++) {
        for(i=0; i<size; i+=4) {
            temp = *(volatile unsigned long*)(addr+i);
            *(volatile unsigned long*)(addr+i) = temp + 1;
        }
    }
}

#ifdef CONFIG_MEM_TEST_PERF
void mem_test_read(int iter, unsigned long addr, int size)
{
    TIMER timer;
    uint32_t tick;

    timer_start(&timer);
    do_test_memory_read(iter, addr, size);
    tick = timer_stop(&timer);

    serial_puts("    Total Time:");
    print_u32(tick_to_ms(tick));
    serial_puts(" ms\r\n");
}

void mem_test_write(int iter, unsigned long addr, int size)
{
    TIMER timer;
    uint32_t tick;

    timer_start(&timer);
    do_test_memory_write(iter, addr, size);
    tick = timer_stop(&timer);

    serial_puts("    Total Time:");
    print_u32(tick_to_ms(tick));
    serial_puts(" ms\r\n");
}

void mem_test_rw(int iter, unsigned long addr, int size)
{
    TIMER timer;
    uint32_t tick;

    timer_start(&timer);
    do_test_memory_rw(iter, addr, size);
    tick = timer_stop(&timer);

    serial_puts("    Total Time:");
    print_u32(tick_to_ms(tick));
    serial_puts(" ms\r\n");
}

void mem_test_perf(uint32_t addr, uint32_t size)
{
    unsigned long addr_sram = addr;
    unsigned long addr_dram = addr;

    serial_puts("Memory Performance Test\r\n");

#if 0
    /* Enable I-Cache */
    icache_enable();
    serial_puts("  I-Cache Enabled\r\n");

    /* Enable D-Cache & MMU */
    init_dram_banks();
    dcache_enable();
    serial_puts("  D-Cache & MMU Enabled\r\n");
#endif

    serial_puts("====== Test Read Perf ======\n");
    serial_puts("  Read SRAM, size = 32\r\n");
    mem_test_read(4*512*1024, addr_sram, 32);
    serial_puts("  Read SRAM, size = 1024\r\n");
    mem_test_read(4*512*32, addr_sram, 1024);
    serial_puts("  Read DRAM, size = 32\r\n");
    mem_test_read(4*512*1024, addr_dram, 32);
    serial_puts("  Read DRAM, size = 1024\r\n");
    mem_test_read(4*32, addr_dram, 512*1024);

    serial_puts("====== Test Write Perf ======\n");
    serial_puts("  Write SRAM, size = 32\r\n");
    mem_test_write(4*512*1024, addr_sram, 32);
    serial_puts("  Write SRAM, size = 1024\r\n");
    mem_test_write(4*512*32, addr_sram, 1024);
    serial_puts("  Write DRAM, size = 32\r\n");
    mem_test_write(4*512*1024, addr_dram, 32);
    serial_puts("  Write DRAM, size = 1024\r\n");
    mem_test_write(4*512*32, addr_dram, 1024);

    serial_puts("====== Test R/W Perf ======\n");
    serial_puts("  RW SRAM, size = 32\r\n");
    mem_test_write(4*512*1024, addr_sram, 32);
    serial_puts("  RW SRAM, size = 1024\r\n");
    mem_test_write(4*512*32, addr_sram, 1024);
    serial_puts("  RW DRAM, size = 32\r\n");
    mem_test_write(4*512*1024, addr_dram, 32);
    serial_puts("  RW DRAM, size = 1024\r\n");
    mem_test_write(4*512*32, addr_dram, 1024);

    serial_puts("Memory Performance Test Done\r\n");
}
#endif /* CONFIG_MEM_TEST_PERF */

#ifdef CONFIG_MEM_TEST_ACCESS
typedef volatile unsigned long    vu_long;
typedef unsigned long    ulong;

int do_mem_mtest (unsigned long start_addr, unsigned long end_addr)
{
    vu_long    *addr;
    vu_long *start = (vu_long *)start_addr;
    vu_long *end = (vu_long *)end_addr;
    ulong    val;
    ulong    readback;
    ulong    errs = 0;
    int iterations = 1;
    int iteration_limit;

#if defined(CONFIG_SYS_ALT_MEMTEST)
    vu_long    len;
    vu_long    offset;
    vu_long    test_offset;
    vu_long    pattern;
    vu_long    temp;
    vu_long    anti_pattern;
    vu_long    num_words;
    vu_long    dummy_buffer;
    vu_long *dummy = &dummy_buffer;

    int    j;
    static const ulong bitpattern[] = {
        0x00000001,    /* single bit */
        0x00000003,    /* two adjacent bits */
        0x00000007,    /* three adjacent bits */
        0x0000000F,    /* four adjacent bits */
        0x00000005,    /* two non-adjacent bits */
        0x00000015,    /* three non-adjacent bits */
        0x00000055,    /* four non-adjacent bits */
        0xaaaaaaaa,    /* alternating 1/0 */
        };
#else
    ulong    incr;
    ulong    pattern;
#endif

    iteration_limit = 1;

#if defined(CONFIG_SYS_ALT_MEMTEST)
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    serial_puts("Testing ");
    print_u32((uint32_t)start);
    serial_puts(" ... ");
    print_u32((uint32_t)end);
    serial_puts("\r\n");
#endif

    for (;;) {
        if (serial_tstc()) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
            serial_puts ("\r\n");
#endif
            return 1;
        }
        if (iteration_limit && iterations > iteration_limit) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
            serial_puts("Testing done, errs = ");
            print_u32(errs);
            serial_puts("\r\n");
#endif
            return errs != 0;
        }
        iterations++;

        /*
         * Data line test: write a pattern to the first
         * location, write the 1's complement to a 'parking'
         * address (changes the state of the data bus so a
         * floating bus doen't give a false OK), and then
         * read the value back. Note that we read it back
         * into a variable because the next time we read it,
         * it might be right (been there, tough to explain to
         * the quality guys why it prints a failure when the
         * "is" and "should be" are obviously the same in the
         * error message).
         *
         * Rather than exhaustively testing, we test some
         * patterns by shifting '1' bits through a field of
         * '0's and '0' bits through a field of '1's (i.e.
         * pattern and ~pattern).
         */
        addr = start;
        for (j = 0; j < sizeof(bitpattern)/sizeof(bitpattern[0]); j++) {
            val = bitpattern[j];
            for(; val != 0; val <<= 1) {
                *addr  = val;
                *dummy  = ~val;

                /* clear the test data off of the bus */
                readback = *addr;
                if(readback != val) {
                    mem_test_save_error((uint32_t)addr, (uint32_t)val, (uint32_t)readback);
                    serial_puts("FAILURE (data line): expected ");
                    print_u32(val);
                    serial_puts(", actual ");
                    print_u32(readback);
                    serial_puts("\r\n");
                    errs++;
                    if (serial_tstc()) {
                        serial_puts ("\r\n");
                        return 1;
                    }
                }
                *addr  = ~val;
                *dummy  = val;
                readback = *addr;
                if(readback != ~val) {
                    mem_test_save_error((uint32_t)addr, (uint32_t)(~val), (uint32_t)readback);
                    serial_puts("FAILURE (data line): Is ");
                    print_u32(readback);
                    serial_puts(", should be ");
                    print_u32(~val);
                    serial_puts("\r\n");
                    errs++;
                    if (serial_tstc()) {
                        serial_puts ("\r\n");
                        return 1;
                    }
                }
            }
        }
        /*
         * Based on code whose Original Author and Copyright
         * information follows: Copyright (c) 1998 by Michael
         * Barr. This software is placed into the public
         * domain and may be used for any purpose. However,
         * this notice must not be changed or removed and no
         * warranty is either expressed or implied by its
         * publication or distribution.
         */
        /*
         * Address line test
         *
         * Description: Test the address bus wiring in a
         *              memory region by performing a walking
         *              1's test on the relevant bits of the
         *              address and checking for aliasing.
         *              This test will find single-bit
         *              address failures such as stuck -high,
         *              stuck-low, and shorted pins. The base
         *              address and size of the region are
         *              selected by the caller.
         *
         * Notes:    For best results, the selected base
         *              address should have enough LSB 0's to
         *              guarantee single address bit changes.
         *              For example, to test a 64-Kbyte
         *              region, select a base address on a
         *              64-Kbyte boundary. Also, select the
         *              region size as a power-of-two if at
         *              all possible.
         *
         * Returns:     0 if the test succeeds, 1 if the test fails.
         */
        len = ((ulong)end - (ulong)start)/sizeof(vu_long);
        pattern = (vu_long) 0xaaaaaaaa;
        anti_pattern = (vu_long) 0x55555555;

        /*
         * Write the default pattern at each of the
         * power-of-two offsets.
         */
        for (offset = 1; offset < len; offset <<= 1) {
            start[offset] = pattern;
        }
        /*
         * Check for address bits stuck high.
         */
        test_offset = 0;
        start[test_offset] = anti_pattern;
        for (offset = 1; offset < len; offset <<= 1) {
            temp = start[offset];
            if (temp != pattern) {
                mem_test_save_error((uint32_t)&start[offset], (uint32_t)temp, (uint32_t)pattern);
                serial_puts("FAILURE: Address bit stuck high @ 0x");
                print_u32((ulong)&start[offset]);
                serial_puts(" expected 0x");
                print_u32(pattern);
                serial_puts(", actual 0x");
                print_u32(temp);
                serial_puts("\r\n");
                errs++;
                if (serial_tstc()) {
                    serial_puts ("\r\n");
                    return 1;
                }
            }
        }
        start[test_offset] = pattern;

        /*
         * Check for addr bits stuck low or shorted.
         */
        for (test_offset = 1; test_offset < len; test_offset <<= 1) {
            start[test_offset] = anti_pattern;
            for (offset = 1; offset < len; offset <<= 1) {
                temp = start[offset];
                if ((temp != pattern) && (offset != test_offset)) {
                    mem_test_save_error((uint32_t)&start[offset], (uint32_t)temp, (uint32_t)pattern);
                    serial_puts("FAILURE: Address bit stuck low @ 0x");
                    print_u32((ulong)&start[offset]);
                    serial_puts(" expected 0x");
                    print_u32(pattern);
                    serial_puts(", actual 0x");
                    print_u32(temp);
                    serial_puts("\r\n");
                    errs++;
                    if (serial_tstc()) {
                        serial_puts ("\r\n");
                        return 1;
                    }
                }
            }
            start[test_offset] = pattern;
        }

        /*
         * Description: Test the integrity of a physical
         *        memory device by performing an
         *        increment/decrement test over the
         *        entire region. In the process every
         *        storage bit in the device is tested
         *        as a zero and a one. The base address
         *        and the size of the region are
         *        selected by the caller.
         *
         * Returns:     0 if the test succeeds, 1 if the test fails.
         */
        num_words = ((ulong)end - (ulong)start)/sizeof(vu_long) + 1;

        /*
         * Fill memory with a known pattern.
         */
        for (pattern = 1, offset = 0; offset < num_words; pattern++, offset++) {
            start[offset] = pattern;
        }

        /*
         * Check each location and invert it for the second pass.
         */
        for (pattern = 1, offset = 0; offset < num_words; pattern++, offset++) {
            temp = start[offset];
            if (temp != pattern) {
                mem_test_save_error((uint32_t)&start[offset], (uint32_t)temp, (uint32_t)pattern);
                serial_puts("FAILURE (read/write) @ 0x");
                print_u32((ulong)&start[offset]);
                serial_puts(" expected 0x");
                print_u32(pattern);
                serial_puts(", actual 0x");
                print_u32(temp);
                serial_puts("\r\n");
                errs++;
                if (serial_tstc()) {
                    serial_puts ("\r\n");
                    return 1;
                }
            }
            anti_pattern = ~pattern;
            start[offset] = anti_pattern;
        }

        /*
         * Check each location for the inverted pattern and zero it.
         */
        for (pattern = 1, offset = 0; offset < num_words; pattern++, offset++) {
            anti_pattern = ~pattern;
            temp = start[offset];
            if (temp != anti_pattern) {
                mem_test_save_error((uint32_t)&start[offset], (uint32_t)temp, (uint32_t)anti_pattern);
                serial_puts("FAILURE (read/write) @ 0x");
                print_u32((ulong)&start[offset]);
                serial_puts(" expected 0x");
                print_u32(anti_pattern);
                serial_puts(", actual 0x");
                print_u32(temp);
                serial_puts("\r\n");
                errs++;
                if (serial_tstc()) {
                    serial_puts ("\r\n");
                    return 1;
                }
            }

            start[offset] = 0;
        }
    }
#else /* The original, quickie test */
    incr = 0x01;
    pattern = 0x55aa5a5a;

    serial_puts("Testing(quick) ");
    print_u32((uint32_t)start);
    serial_puts(" ... ");
    print_u32((uint32_t)end);
    serial_puts("\r\n");

    for (;;) {
        if (serial_tstc()) {
            serial_puts ("\r\n");
            return 1;
        }
        if (iteration_limit && iterations > iteration_limit) {
            serial_puts("Done, errs = ");
            print_u32(errs);
            serial_puts("\r\n");
            return errs != 0;
        }
        ++iterations;
        serial_puts ("Writing...");
        for (addr=start,val=pattern; addr<end; addr++) {
            *addr = val;
            val  += incr;
        }

        serial_puts("Delay... ");
    mdelay(2000); // 2000ms

        serial_puts ("Reading...");
        for (addr=start,val=pattern; addr<end; addr++) {
            readback = *addr;
            if (readback != val) {
                mem_test_save_error((uint32_t)addr, (uint32_t)readback, (uint32_t)val);
                serial_puts("Mem error @ 0x");
                print_u32((ulong)addr);
                serial_puts(" expected 0x");
                print_u32(val);
                serial_puts(", actual 0x");
                print_u32(readback);
                serial_puts("\r\n");
                errs++;
                if (serial_tstc()) {
                    serial_puts("\r\n");
                    return 1;
                }
            }
            val += incr;
        }

        /*
         * Flip the pattern each time to make lots of zeros and
         * then, the next time, lots of ones.  We decrement
         * the "negative" patterns and increment the "positive"
         * patterns to preserve this feature.
         */
        if(pattern & 0x80000000) {
            pattern = -pattern;    /* complement & increment */
        }
        else {
            pattern = ~pattern;
        }

        incr = -incr;
    }
#endif
    return 0;
    /* not reached */
}

void do_mem_mtest_interact(unsigned long start_addr)
{
    char data;
    vu_long    *r_addr, *w_addr;
    ulong    incr;
    ulong    pattern;
    ulong    val;
    ulong    readback = 0;

    r_addr = (vu_long *)start_addr;
    w_addr = (vu_long *)start_addr;
    incr = 1;
    pattern = 0x55aa5a5a;
    val = pattern;

    readback = readback;

    serial_puts("Memory Test Interact\r\n");
    while(1)
    {
        serial_puts("Check input: ");

        data = (char)serial_getc();
        if(data == 'r')
        {
            readback = *r_addr;
            serial_puts("Read 0x ");
            print_u32((ulong)r_addr);
            serial_puts(" = ");
            print_u32(readback);
            r_addr++;
        }
        else if (data == 'R')
        {
            readback = *r_addr;
            r_addr++;
            readback = *r_addr;
            r_addr++;
            readback = *r_addr;
            r_addr++;
            readback = *r_addr;
            serial_puts("Read 4 times, 0x ");
            print_u32((ulong)r_addr);
            serial_puts(" = ");
            print_u32(readback);
            r_addr++;
        }
        else if(data == 'w')
        {
            *w_addr = val;
            serial_puts("Write 0x ");
            print_u32((ulong)w_addr);
            serial_puts(" = ");
            print_u32(val);
            val  += incr;
            w_addr++;
        }
        else if(data == 'W')
        {
            *w_addr = val;
            val  += incr;
            w_addr++;
            *w_addr = val;
            val  += incr;
            w_addr++;
            *w_addr = val;
            val  += incr;
            w_addr++;
            *w_addr = val;
            serial_puts("Write 4 times,0x ");
            print_u32((ulong)w_addr);
            serial_puts(" = ");
            print_u32(val);
            val  += incr;
            w_addr++;
        }
        else if (data == 'i' || data == 'I')
        {
            w_addr = (vu_long *)start_addr;
            for (val =0;val<=0x1000;val++) {
                *w_addr = val;
                w_addr++;
            }
            r_addr = (vu_long *)start_addr;
            w_addr = (vu_long *)start_addr;
            pattern = 0x55aa5a5a;
            val = pattern;
        }
        else if (data == 'd' || data == 'D')
        {
            r_addr = (vu_long *)start_addr;
            for (val =0;val<=0x1000;val++) {
                readback = *r_addr;
                //serial_puts("Read 0x ");
                //print_u32((ulong)r_addr);
                //serial_puts(" = ");
                //print_u32(readback);
                //serial_puts("\r\n");
                r_addr++;
            }
            r_addr = (vu_long *)start_addr;
            w_addr = (vu_long *)start_addr;
            pattern = 0x55aa5a5a;
            val = pattern;
        }
        else if(data == 'q' || data == 'Q')
        {
            serial_puts("\r\n");
            break;
        }
        serial_puts("\r\n");
    }
    serial_puts("Memory Test Interact Done\r\n");
}

void compare_buf_u16(uint16_t *addr1, uint16_t *addr2, int len)
{
    int i, j;
    uint16_t diff;
    int err[16];

    for (j=0;j<16;j++)
        err[j] = 0;

    for (i=0;i<len;i++) {
        diff = addr1[i] ^ addr2[i];
        for (j=0;j<16;j++)
            if (diff & (1<<j))
                err[j] ++;
    }

    /* show */
    for (j=0;j<16;j++) {
        serial_puts("BIT ");
        print_u8((uint8_t)j);
        serial_puts(" err ");
        print_u32(err[j]);
        serial_puts("\n");
    }
}

int mem_test_simple(unsigned long start_addr, unsigned int pattern, int len)
{
    int i;
    volatile unsigned int *addr;
    int ret = 0;
    unsigned int dest_buf[64];

    addr = (volatile unsigned int *)(start_addr);

    //while(1)
    //    for (i=0;i<0x10000;i++) {
    //        unsigned int temp;
    //        temp = *(addr+i);
            //*(addr+i) = i*0x00010001;
    //    }

    for ( i = 0; i < len ; i++) {
       *addr = i*pattern;
       addr += 1;
           if (i<64)
               dest_buf[i] = i*pattern;
    }

    addr = (volatile unsigned int *)(start_addr);
    for ( i = 0; i < len ; i++) {
        if( *addr != i*pattern) {
            mem_test_save_error((uint32_t)addr, (uint32_t)*addr, (uint32_t)(i*pattern));
            serial_puts("error at ");
            print_u8(i);
            serial_puts("\n");
            dump_mem_buf((uint8_t *)start_addr, 64*4);
                        serial_puts("should be\n");
                        dump_mem_buf((uint8_t *)dest_buf, 64*4);
                        compare_buf_u16((uint16_t *)start_addr,
                                (uint16_t *)dest_buf, 64*2);
            ret = 1;
            return ret;
        }
        addr += 1;
    }
    return ret;
}

int mem_test_access(uint32_t addr, uint32_t size)
{
    int r = 0;
    unsigned long addr_sram = addr;
    unsigned long addr_dram = addr;
    bool simple_test = true;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    MT_TRACE(0, "%s: addr=%x, size=%x", __func__, addr, size);
    serial_puts("Memory Access Test\r\n");
#endif

    if (simple_test) {
        if (mem_test_simple(addr_dram, 0x01020304, 0x80)) {
            serial_puts("  Simple test 0x80 failed\r\n");
            return -1;
        }
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
        serial_puts("  Simple test 0x80 done\r\n");
#endif
    }

    r = do_mem_mtest(addr_sram, addr_sram + size-4);
    if (r) {
        serial_puts("  mtest failed\r\n");
        return r;
    }

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    serial_puts("Memory Access Test Done\r\n");
#endif
    return 0;
}
#endif /* CONFIG_MEM_TEST_ACCESS */
