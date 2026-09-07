/**
 * @copyright Copyright (c) 2015-20223 BES Technic.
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
 */
#ifndef __BTH_RPC_COMMON_DEBUG_H__
#define __BTH_RPC_COMMON_DEBUG_H__

/*****************************header include********************************/
#include <stdio.h>
#include <stdint.h>
#ifdef ANDROID
#include <utils/Log.h>
#endif

#ifdef __linux__
#include <pthread.h>
#endif

#ifdef RTOS
#include "hal_trace.h"

#undef MODULE
#define MODULE BTH_MID

#include "bthost_logger.h"
#endif

/******************************macro defination*****************************/

enum BTH_RPC_TRACE_LEVEL_T
{
    BTH_RPC_TRACE_LEVEL_VERBOSE = 0,
    BTH_RPC_TRACE_LEVEL_DEBUG,
    BTH_RPC_TRACE_LEVEL_INFO,
    BTH_RPC_TRACE_LEVEL_WARN,
    BTH_RPC_TRACE_LEVEL_ERROR,
};

// log level control
#ifndef LOG_TAG
#define LOG_TAG     "middleware"
#endif

#define MODULE_TRACE_LEVEL    BTH_RPC_TRACE_LEVEL_INFO
#define MODULE_TRACE_DUMP_MAX 40



#ifdef RTOS
#undef LOG_V
#undef LOG_D
#undef LOG_I
#undef LOG_W
#undef LOG_E

#define LOG_V(str, ...) PRINT_T("[V][%s] %s[%d]: " str, LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define LOG_D(str, ...) PRINT_D("[D][%s] %s[%d]: " str, LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define LOG_I(str, ...) PRINT_I("[I][%s] %s[%d]: " str, LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define LOG_W(str, ...) PRINT_W("[W][%s] %s[%d]: " str, LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define LOG_E(str, ...) PRINT_E("[E][%s] %s[%d]: " str, LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define LOG_ASSERT(cond, str, ...) RUNTIME_ASSERT(cond, "[ASSET][%s] %s[%d]: " str, LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define LOG_DUMP(str, data_ptr, data_len) DUMP8_I(data_ptr, (data_len > MODULE_TRACE_DUMP_MAX) ? MODULE_TRACE_DUMP_MAX : data_len)

#elif ANDROID
#define LOG_V(str, ...) ALOGV("%s:" str,__func__, ##__VA_ARGS__)
#define LOG_D(str, ...) ALOGD("%s:" str,__func__, ##__VA_ARGS__)
#define LOG_I(str, ...) ALOGI("%s:" str,__func__, ##__VA_ARGS__)
#define LOG_W(str, ...) ALOGW("%s:" str,__func__, ##__VA_ARGS__)
#define LOG_E(str, ...) ALOGE("%s:" str,__func__, ##__VA_ARGS__)
#define LOG_DUMP(str, data_ptr, length)                                             \
    do {                                                                            \
        const uint8_t* ptr = (const uint8_t *)(data_ptr);                           \
        const size_t total_len = (size_t)(length);                                  \
        const size_t full_lines = total_len / 8;                                    \
        const size_t remainder = total_len % 8;                                     \
        for (size_t i = 0; i < full_lines; i++)                                     \
        {                                                                           \
            ALOGI("%s: %02x %02x %02x %02x %02x %02x %02x %02x", prefix,            \
                ptr[0], ptr[1], ptr[2], ptr[3], ptr[4], ptr[5], ptr[6], ptr[7]);    \
            ptr += 8;                                                               \
        }                                                                           \
        if (remainder > 0)                                                          \
        {                                                                           \
            uint8_t buffer[8] = {0};                                                \
            memcpy(buffer, ptr, remainder);                                         \
            ALOGI("%s: %02x %02x %02x %02x %02x %02x %02x %02x", prefix,            \
                buffer[0], buffer[1], buffer[2], buffer[3],                         \
                buffer[4], buffer[5], buffer[6], buffer[7]);                        \
        }                                                                           \
    } while (0)

#elif __linux__


#define LOG_V(str, ...) if (MODULE_TRACE_LEVEL <= BTH_RPC_TRACE_LEVEL_VERBOSE) printf("[%ld] [%-18.18s] [V] %s: " str "\n", pthread_self(), LOG_TAG, __func__, ##__VA_ARGS__)
#define LOG_D(str, ...) if (MODULE_TRACE_LEVEL <= BTH_RPC_TRACE_LEVEL_DEBUG)   printf("[%ld] [%-18.18s] [D] %s: " str "\n", pthread_self(), LOG_TAG, __func__, ##__VA_ARGS__)
#define LOG_I(str, ...) if (MODULE_TRACE_LEVEL <= BTH_RPC_TRACE_LEVEL_INFO)    printf("[%ld] [%-18.18s] [I] %s: " str "\n", pthread_self(), LOG_TAG, __func__, ##__VA_ARGS__)
#define LOG_W(str, ...) if (MODULE_TRACE_LEVEL <= BTH_RPC_TRACE_LEVEL_WARN)    printf("[%ld] [%-18.18s] [W] %s: " str "\n", pthread_self(), LOG_TAG, __func__, ##__VA_ARGS__)
#define LOG_E(str, ...) if (MODULE_TRACE_LEVEL <= BTH_RPC_TRACE_LEVEL_ERROR)   printf("[%ld] [%-18.18s] [E] %s: " str "\n", pthread_self(), LOG_TAG, __func__, ##__VA_ARGS__)

#define LOG_DUMP(str, data_ptr, data_len) do { \
                                            printf("[%ld] [%-18.18s] [I] DUMP: ", pthread_self(), LOG_TAG); \
                                            for(int trace_count = 0; (trace_count < data_len) && (trace_count<MODULE_TRACE_DUMP_MAX); ++trace_count)  \
                                                printf("%02X ", *(data_ptr + trace_count));  \
                                            printf("\n"); \
                                          } while(0)

#else
#define LOG_V(str, ...)
#define LOG_D(str, ...)
#define LOG_I(str, ...)
#define LOG_W(str, ...)
#define LOG_E(str, ...)
#define LOG_DUMP(str, data_ptr, data_len)
#endif
/******************************type defination******************************/

/****************************function declearation**************************/

#endif
