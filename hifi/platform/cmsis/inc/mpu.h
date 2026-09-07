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
#ifndef __MPU_H__
#define __MPU_H__

#include "plat_types.h"
#include "cmsis.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The MPU region numbers
 */
#ifdef XCHAL_MPU_ENTRIES
#define MPU_ID_QTY                          XCHAL_MPU_ENTRIES
#else
#define MPU_ID_QTY                          (8)
#endif

#define MPU_INVALID_ID                      0xFF

// #define MPU_DEBUG

#define MACRO_TO_STRING(e) "["#e"]"
#define CASE_ENUM(e) case e : return "["#e"]"

typedef struct {
    uint32_t vaild : 1; //[0]
    uint32_t lock  : 1; //[1]
    uint32_t vaddr : 30; //[31:2]
} mpu_as_t;

typedef struct {
    uint32_t segment : 5; //[4:0]
    uint32_t mbz0    : 3; //[7:5]
    uint32_t access  : 4; //[11:8]
    uint32_t memtype : 9; //[20:12]
    uint32_t mbz1    : 11; //[31:21]
} mpu_at_t;

inline const char *mpu_type_to_str(uint32_t type)
{
    switch (type) {
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_DEVICE):                return MACRO_TO_STRING(XTHAL_MEM_DEVICE);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_NON_CACHEABLE):         return MACRO_TO_STRING(XTHAL_MEM_NON_CACHEABLE);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_WRITETHRU_NOALLOC):     return MACRO_TO_STRING(XTHAL_MEM_WRITETHRU_NOALLOC);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_WRITETHRU):             return MACRO_TO_STRING(XTHAL_MEM_WRITETHRU);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_WRITETHRU_WRITEALLOC):  return MACRO_TO_STRING(XTHAL_MEM_WRITETHRU_WRITEALLOC);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_WRITEBACK_NOALLOC):     return MACRO_TO_STRING(XTHAL_MEM_WRITEBACK_NOALLOC);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_WRITEBACK):             return MACRO_TO_STRING(XTHAL_MEM_WRITEBACK);
        // case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_INTERRUPTIBLE):         MACRO_TO_STRING(XTHAL_MEM_INTERRUPTIBLE);
        // case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_BUFFERABLE):            MACRO_TO_STRING(XTHAL_MEM_BUFFERABLE);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_NON_SHAREABLE):         return MACRO_TO_STRING(XTHAL_MEM_NON_SHAREABLE);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_INNER_SHAREABLE):       return MACRO_TO_STRING(XTHAL_MEM_INNER_SHAREABLE);
        case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_OUTER_SHAREABLE):       return MACRO_TO_STRING(XTHAL_MEM_OUTER_SHAREABLE);
        // case XTHAL_ENCODE_MEMORY_TYPE(XTHAL_MEM_SYSTEM_SHAREABLE):      MACRO_TO_STRING(XTHAL_MEM_SYSTEM_SHAREABLE);
    }
    return "[ ]";
}

inline const char *mpu_attr_to_str(uint32_t attr)
{
    switch (attr) {
        CASE_ENUM(XTHAL_AR_NONE);
        CASE_ENUM(XTHAL_AR_X);
        CASE_ENUM(XTHAL_AR_x);
        CASE_ENUM(XTHAL_AR_R);
        CASE_ENUM(XTHAL_AR_RX);
        CASE_ENUM(XTHAL_AR_RW);
        CASE_ENUM(XTHAL_AR_RWX);
        CASE_ENUM(XTHAL_AR_Ww);
        CASE_ENUM(XTHAL_AR_RWrwx);
        CASE_ENUM(XTHAL_AR_RWr);
        CASE_ENUM(XTHAL_AR_RWXrx);
        CASE_ENUM(XTHAL_AR_Rr);
        CASE_ENUM(XTHAL_AR_RXrx);
        CASE_ENUM(XTHAL_AR_RWrw);
        CASE_ENUM(XTHAL_AR_RWXrwx);
    }
    return "[ ]";
}

#ifdef __cplusplus
}
#endif

#endif

