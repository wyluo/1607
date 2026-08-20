/*
* Copyright 2015-2023 BES.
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
* Author: jianchen@bestechnic.com
* Date: 2023-05-06
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>

#include "hal_trace.h"
#include "hal_timer.h"
#include "media_log.h"

/* Color setting */
#define DEBUG_COLOR_NORMAL          "\033[m"
#define DEBUG_COLOR_BLACK           "\033[30m"
#define DEBUG_COLOR_RED             "\033[31m"
#define DEBUG_COLOR_GREEN           "\033[32m"
#define DEBUG_COLOR_YELLOW          "\033[33m"
#define DEBUG_COLOR_BLUE            "\033[34m"
#define DEBUG_COLOR_PURPLE          "\033[35m"
#define DEBUG_COLOR_BKRED           "\033[41;37m"

#define MSG_MAX_LEN                 (1024)
#define DEFAULT_TAG                 "IPCam"
#define TRACE_FLUSH_TIMEOUT         (20)

static char level_str[DBG_LEVEL_MAX][12] = {
        "ERROR",
        "WARN",
        "INFO",
        "DEBUG",
};

static void _PosixPrintf(char *inStr, size_t inLen)
{
    // uint32_t time = hal_sys_timer_get();
    // int busy;
    // while ((busy = hal_trace_busy()) && (hal_sys_timer_get() - time) < TRACE_FLUSH_TIMEOUT);

    // Output to screen.
    hal_trace_output((unsigned char *)inStr, inLen);
}

void media_log(char *fmt, ...)
{
    char msg[MSG_MAX_LEN] = {0};
    int used = 0;
    va_list ap;
    va_start(ap, fmt);
    used += vsnprintf(msg + used, MSG_MAX_LEN - 1 - used, fmt, ap);
    va_end(ap);
    _PosixPrintf(msg, used);

}

void media_level_log(const int level, const char* tag, char *fmt, ...)
{
    unsigned int t = hal_fast_sys_timer_get();
    va_list ap;
    va_start(ap, fmt);
    char msg[MSG_MAX_LEN] = {0};
    int offset = 0;
    int tail = strlen(DEBUG_COLOR_NORMAL"\n\r");
    switch(level) {
    case DBG_LEVEL_ERROR:
        snprintf(msg, MSG_MAX_LEN, DEBUG_COLOR_RED"%u %s\t%s: ", t, level_str[DBG_LEVEL_ERROR], tag ? tag :DEFAULT_TAG);
        offset = strlen(msg);
        break;

    case DBG_LEVEL_WARN:
        snprintf(msg, MSG_MAX_LEN, DEBUG_COLOR_YELLOW"%u %s\t%s: ", t, level_str[DBG_LEVEL_WARN], tag ? tag : DEFAULT_TAG);
        offset = strlen(msg);
        break;

    case DBG_LEVEL_INFO:
        snprintf(msg, MSG_MAX_LEN, DEBUG_COLOR_GREEN"%u %s\t%s: ", t, level_str[DBG_LEVEL_INFO], tag ? tag : DEFAULT_TAG);
        offset = strlen(msg);
        break;

    case DBG_LEVEL_DEBUG:
        snprintf(msg, MSG_MAX_LEN, DEBUG_COLOR_NORMAL"%u %s\t%s: ", t, level_str[DBG_LEVEL_DEBUG], tag ? tag : DEFAULT_TAG);
        offset = strlen(msg);
        break;
    default:
        snprintf(msg, MSG_MAX_LEN, DEBUG_COLOR_NORMAL"%u \t%s: ", t, tag ? tag : DEFAULT_TAG);
        offset = strlen(msg);
        break;
    }

    if(offset) {
        vsnprintf(msg + offset, MSG_MAX_LEN - offset, fmt, ap);
        offset = strlen(msg);
        if(offset >= MSG_MAX_LEN - tail - 1) {
            sprintf(msg + offset - tail - 1 , DEBUG_COLOR_NORMAL"\n\r");
        } else {
            sprintf(msg + offset , DEBUG_COLOR_NORMAL"\n\r");
        }
        offset += tail;
        msg[offset] = 0;
        //printf("%s", msg);
        _PosixPrintf(msg, offset);
    }
    va_end(ap);
    return;
}

#define __is_print(ch) ((unsigned int)((ch) - ' ') < 127u - ' ')

void media_hexdump(char* tag, unsigned char* mem, unsigned int size)
{
    char hex[512] = {0};
    if(mem == NULL || size == 0) {return;}
    media_log("%s : Addr : %#x Size : %u\n", tag ? tag : "nil", mem, size);
    unsigned char* buf = (unsigned char*)mem;
    int i, j;
    int prt_offset = 0;
    for( i = 0; i < size; i+=16) {
        // media_log("%08X: ", i);
        memset(hex, 0, sizeof(hex));
        prt_offset = sprintf(hex, "%08X: ", i);
        for(j = 0; j < 16; j++) {
            if(i + j < size) {
                // media_log("%02X ", buf[i + j]);
                prt_offset = sprintf(hex + prt_offset, "%02X ", buf[i + j]);
            }
        }
        media_log("%s\n", prt_offset);
    }
}