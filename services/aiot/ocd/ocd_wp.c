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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hal_trace.h"
#include "ocd_wp.h"

#define AOS_COMP_DEBUG
#define CORTEX_V8M /*ARM V8*/

#ifndef CORTEX_V8M /* armv7m */
#define FUNCTON_READ   (5)
#define FUNCTON_WRITE  (6)
#define FUNCTON_ACCESS (7)
#else                   /* armv8m */
#define FUNCTON_READ   (6)
#define FUNCTON_WRITE  (5)
#define FUNCTON_ACCESS (4)
#define ACTION_GEN_DEBUG_EVENT (1 << 4)
#endif


#define read_u32(addr) (*(volatile unsigned int *)(addr))
#define write_u32(val, addr) ((*(volatile unsigned int *)(addr))=(val))

struct cortex_m_dwt_comparator {
    uint8_t used;
    uint32_t comp;
    uint32_t mask;
    uint32_t function;
    uint32_t dwt_comp_address;
};

struct cortex_m_dwt_t {
    /* Data Watchpoint and Trace (DWT) */
    uint8_t dwt_init_done;
    uint32_t dwt_num_comp;
    uint32_t dwt_comp_available;
    struct cortex_m_dwt_comparator *dwt_comparator_list;
    //struct reg_cache *dwt_cache;
};

static struct cortex_m_dwt_t g_dwt;
static int ocd_add_check(struct watchpoint *watchpoint)
{
    unsigned int dwt_num = 0, mask;
    struct cortex_m_dwt_comparator *comparator;

#ifdef CORTEX_V8M
    if (watchpoint->length > 4) {
        TRACE(0,"armv8m single dwt unsupported watchpoint length  oversize 4 Bytes");
        return DWT_LEN_ERR;
    }
#endif
    /*  check mask: hardware allows address masks of up to 32K */
    for (mask = 0; mask < 16; mask++) {
        if ((1u << mask) == watchpoint->length)
            break;
    }
    if (mask == 16) {
        TRACE(0,"unsupported watchpoint length : %d", watchpoint->length);
        return DWT_LEN_ERR;
    }

    if (watchpoint->address & ((1 << mask) - 1)) {
        TRACE(0,"watchpoint address is unaligned : 0x%08x", watchpoint->address);
        return DWT_ADDR_UNALIGNED;
    }

    /*  check same watchpoint*/
    for (comparator = g_dwt.dwt_comparator_list;
         comparator->comp == watchpoint->address && dwt_num < g_dwt.dwt_num_comp;
         comparator++, dwt_num++) {
        TRACE(0,"find same watchpoint address");
        return DWT_PARA_ERR;
    }

    return DWT_OK;
}

static int cortex_m_add_watchpoint(struct watchpoint *watchpoint)
{
    int ret;
    unsigned int dwt_num = 0, mask, temp;

    struct cortex_m_dwt_comparator *comparator;

    if (g_dwt.dwt_init_done == 0) {
        ocd_watchpoint_setup();
        g_dwt.dwt_init_done = 1;
    }

    if (g_dwt.dwt_comp_available == 0) {
        TRACE(0,"no comparators?");
        return ERROR_FAIL;
    }

    ret = ocd_add_check(watchpoint);
    if (ret) {
        TRACE(0,"watchpoint add check err :%d", ret);
        return ret;
    }

    /* find free comparator*/
    for (comparator = g_dwt.dwt_comparator_list;
         comparator->used && dwt_num < g_dwt.dwt_num_comp;
         comparator++, dwt_num++) {
            continue;
        }

    if (dwt_num >= g_dwt.dwt_num_comp) {
        TRACE(0,"Can not find free DWT Comparator, dwt_num=%d, dwt_num_comp:%d", dwt_num, g_dwt.dwt_num_comp);
        return ERROR_FAIL;
    }
    comparator->used = 1;

    /*set dwt regs*/
    comparator->comp = watchpoint->address;
    write_u32(comparator->comp, comparator->dwt_comp_address + 0);

    mask = 0;
    temp = watchpoint->length;
    while (temp) {
        temp >>= 1;
        mask++;
    }
    mask--;
    comparator->mask = mask;
#ifndef CORTEX_V8M
    write_u32(comparator->mask, comparator->dwt_comp_address + 4);
#endif

    switch (watchpoint->rw) {
        case DWT_ACCESS:
            comparator->function = FUNCTON_ACCESS;
            break;
        case DWT_WRITE:
            comparator->function = FUNCTON_WRITE;
            break;
        case DWT_READ:
            comparator->function = FUNCTON_READ;
            break;
        default:
            break;
    }

#ifdef CORTEX_V8M
    comparator->function |= ACTION_GEN_DEBUG_EVENT | (mask << 10);
#endif
    write_u32(comparator->function, comparator->dwt_comp_address + 8);
    g_dwt.dwt_comp_available--;
    TRACE(0,"Available :%d Watchpoint num %d 0x%08x 0x%x 0x%05x",
            g_dwt.dwt_comp_available, dwt_num,
            comparator->comp, comparator->mask, comparator->function);
    return DWT_OK;
}

static int cortex_m_dwt_remove(struct watchpoint *watchpoint)
{
    unsigned int dwt_num = 0;
    struct cortex_m_dwt_comparator *comparator;
    if (g_dwt.dwt_init_done == 0) {
        TRACE(0,"watch point not setup");
        return -1;
    }

    for (comparator = g_dwt.dwt_comparator_list;
        comparator->comp != watchpoint->address && dwt_num < g_dwt.dwt_num_comp;
        comparator++, dwt_num++) {
        continue;
    }

    if (dwt_num >= g_dwt.dwt_num_comp) {
        TRACE(0,"Invalid DWT Comparator number in watchpoint, addr:0x%x", watchpoint->address);
        return ERROR_FAIL;
    }

    if (comparator->used == 0) {
        TRACE(0,"Invalid DWT Comparator status in watchpoint");
        return ERROR_FAIL;
    }
    comparator->used     = 0;
    comparator->comp     = 0;
    comparator->function = 0;
    write_u32(comparator->function, comparator->dwt_comp_address + 8);

    g_dwt.dwt_comp_available++;

    TRACE(0,"Available: %d Watchpoint num %d address: 0x%08x remove",
            g_dwt.dwt_comp_available, dwt_num, watchpoint->address);

    return DWT_OK;
}

static void cortex_m_dwt_setup(struct cortex_m_dwt_t *dwt)
{
    uint32_t dwtcr;
    int i;
    uint32_t dcb_demcr;
    struct cortex_m_dwt_comparator *comparator;

    /* enable dwt and dwt exception*/
    dcb_demcr = read_u32(DCB_DEMCR) | TRCENA | MON_EN;
    write_u32(dcb_demcr, DCB_DEMCR);

    dwtcr = read_u32(DWT_CTRL);
    if (!dwtcr) {
        TRACE(0,"no DWT comparators implemented");
        return;
    }

    dwt->dwt_num_comp = (dwtcr >> 28) & 0xF;
    dwt->dwt_comp_available = dwt->dwt_num_comp;
    dwt->dwt_comparator_list = calloc(dwt->dwt_num_comp, sizeof(struct cortex_m_dwt_comparator));
    if (!dwt->dwt_comparator_list) {
        dwt->dwt_num_comp = 0;
        TRACE(0,"out of mem");
        return;
    }

    comparator = dwt->dwt_comparator_list;
    for (i = 0; i < dwt->dwt_num_comp; i++, comparator++) {
        comparator->dwt_comp_address = DWT_COMP0 + 0x10 * i;
    }
    g_dwt.dwt_init_done = 1;
    TRACE(0,"DWT init ok ! dwtcr 0x%x, comp_num %d", dwtcr, dwt->dwt_num_comp);
}

static int ocd_check_watchpoint(struct watchpoint *watchpoint)
{
    if ((watchpoint == NULL)       ||
        (watchpoint->address == 0) ||
        (watchpoint->length == 0)) {
        return DWT_PARA_ERR;
    }

    return DWT_OK;
}

static int ocd_watch_on(struct watchpoint *watchpoint)
{
    int ret;

    ret = ocd_check_watchpoint(watchpoint);
    if (ret)
        return ret;
    else
        return cortex_m_add_watchpoint(watchpoint);
}

static int ocd_watch_off(struct watchpoint *watchpoint)
{
    int ret;

    ret = ocd_check_watchpoint(watchpoint);
    if (ret)
        return ret;
    else
        return cortex_m_dwt_remove(watchpoint);
}

int ocd_watchpoint_show(void)
{
    unsigned int dwt_num = 0;
    struct cortex_m_dwt_comparator *comparator;
    if (g_dwt.dwt_init_done == 0) {
        ocd_watchpoint_setup();
        g_dwt.dwt_init_done = 1;
    }

    TRACE(0,"ID  Status   Addr");
    for (comparator = g_dwt.dwt_comparator_list;
            dwt_num < g_dwt.dwt_num_comp;
            comparator++, dwt_num++) {
        if (comparator->used == 1) {
            TRACE(0,"%d   used     0x%08x", dwt_num, comparator->comp);
        } else {
            TRACE(0,"%d free", dwt_num);
        }
    }
    return 0;
}

int ocd_add_watch_point(uint32_t address, enum watchpoint_rw rw)
{
    struct watchpoint test_watch = {(uint32_t)address, 4, rw};
    ocd_watch_on(&test_watch);
    return 0;
}

int ocd_remove_watch_point(uint32_t  address, enum watchpoint_rw rw)
{
    struct watchpoint test_watch = {(uint32_t)address, 4, rw};
    ocd_watch_off(&test_watch);
    return 0;
}

void ocd_watchpoint_setup(void)
{
    cortex_m_dwt_setup(&g_dwt);
}

