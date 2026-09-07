/*
 * test_sram_cache.c
 *
 *  Created on: 2021Äê4ÔÂ28ÈÕ
 *      Author: DELL
 */
#include "hal_sram.h"
#include <stdio.h>
#include "test.h"

#define ADDR_CACHE 20300000
#define ADDR_UNCACHE 00300000
#define ADDR_ERROR 30300000
#define ADDR_ERROR_RST 0
#define dbgTestPPL(v) TRACE(0, #v"=%p\n",(void*)v)

void test_sram_cache(){
    //
    void* src = (void *)ADDR_CACHE;
    void* dst = hal_sram_addr_to_uncache(src);
    void* rst = (void *)ADDR_UNCACHE;
    TRACE(0, "[%d]hal_sram_addr_to_uncache(%p)=%p~%p\n",dst==rst,src,dst,rst);
    //
    src = (void *)ADDR_ERROR;
    dst = hal_sram_addr_to_uncache(src);
    rst = (void *)ADDR_ERROR_RST;
    TRACE(0, "[%d]hal_sram_addr_to_uncache(%p)=%p~%p\n",dst==rst,src,dst,rst);
    //
    src = (void *)ADDR_UNCACHE;
    dst = hal_sram_addr_to_cache(src);
    rst = (void *)ADDR_CACHE;
    TRACE(0, "[%d]hal_sram_addr_to_cache(%p)=%p~%p\n",dst==rst,src,dst,rst);
    //
    src = (void *)ADDR_ERROR;
    dst = hal_sram_addr_to_cache(src);
    rst = (void *)ADDR_ERROR_RST;
    TRACE(0, "[%d]hal_sram_addr_to_cache(%p)=%p~%p\n",dst==rst,src,dst,rst);
    //
    unsigned* addr_cache = (void *)ADDR_CACHE;
    unsigned* addr_uncache=hal_sram_addr_to_uncache(addr_cache);
    dbgTestPPL(addr_cache);
    dbgTestPPL(addr_uncache);
    unsigned val = 0x01020304;
    *addr_cache = 0;
    *addr_uncache = 0;
    TRACE(0, "[%d]%08x,%08x\n",__LINE__,*addr_cache,*addr_uncache);
    *addr_cache = val;
    TRACE(0, "[%d]%08x,%08x\n",__LINE__,*addr_cache,*addr_uncache);
    hal_sram_dcache_writeback(addr_cache,4);
    TRACE(0, "[%d]%08x,%08x\n",__LINE__,*addr_cache,*addr_uncache);
    /* TRACE(0, "[%d]hal_sram_dcache_writeback(%x,%d):%08x~%08x\n",*addr_cache==*addr_uncache,*addr_cache,*addr_uncache,val); */
    //
    *addr_cache = 0;
    *addr_uncache = 0;
    TRACE(0, "[%d]%08x,%08x\n",__LINE__,*addr_cache,*addr_uncache);
    *addr_uncache = val;
    TRACE(0, "[%d]%08x,%08x\n",__LINE__,*addr_cache,*addr_uncache);
    hal_sram_dcache_invalid(addr_cache,4);
    TRACE(0, "[%d]%08x,%08x\n",__LINE__,*addr_cache,*addr_uncache);
    /* TRACE(0, "[%d]hal_sram_dcache_invalid(%p,%d):%08x~%08x\n",*addr_cache==*addr_uncache,*addr_cache,*addr_uncache,val); */
    //
}

