/***************************************************************************
 *
 * Copyright (c) 2015-2024 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __CHANNEL_SOUNDING_UTILITIES_H__
#define __CHANNEL_SOUNDING_UTILITIES_H__


#include "cs_types.h"


#define BUF_INIT(buff) \
    unsigned int __offset = 0; \
    unsigned char *__buff = buff;

#define BUF_STR_VAR(buff,len) \
    do { \
        memcpy(__buff+__offset, buff, len); \
        __offset += len; \
    } while(0)

#define BUF_LDR_VAR(buff,len) \
    do { \
        memcpy(buff, __buff+__offset, len); \
        __offset += len; \
    } while(0)

#define BUF_STR_VAL8(v) \
    do { \
        __buff[__offset] = (v)&0xFF; \
        __offset += 1; \
    } while(0)

#define BUF_LDR_VAL8(v) \
    do { \
        v = __buff[__offset]; \
        __offset += 1; \
    } while(0)

#define BUF_STR_VAL16(v) \
    do { \
        __buff[__offset] = (v)&0xFF; \
        __buff[__offset+1] = ((v)>>8)&0xFF; \
        __offset += 2; \
    } while(0)

#define BUF_LDR_VAL16(v) \
    do { \
        v = __buff[__offset]; \
        v |= __buff[__offset+1]<<8; \
        __offset += 2; \
    } while(0)

#define BUF_STR_VAL32(v) \
    do { \
        __buff[__offset] = (v)&0xFF; \
        __buff[__offset+1] = ((v)>>8)&0xFF; \
        __buff[__offset+2] = ((v)>>16)&0xFF; \
        __buff[__offset+3] = ((v)>>24)&0xFF; \
        __offset += 4; \
    } while(0)

#define BUF_LDR_VAL32(v) \
    do { \
        v = __buff[__offset]; \
        v |= __buff[__offset+1]<<8; \
        v |= __buff[__offset+2]<<16; \
        v |= __buff[__offset+3]<<24; \
        __offset += 4; \
    } while(0)

#define BUF_GET_CURR() (__buff + __offset)

#define BUF_GET_HEAD() (__buff)

#define BUF_GET_OFFSET() (__offset)

#define BUF_ADD_OFFSET(n) __offset += (n)

const char *cs_role_str(cs_role_t role);
const char *cs_rtt_type_str(cs_rtt_type_t rtt_type);

#endif
