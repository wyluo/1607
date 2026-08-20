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

#ifndef __MEDIA_LOG_H__
#define __MEDIA_LOG_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Level setting */
#define DBG_LEVEL_ERROR                 (0) /*min print info*/
#define DBG_LEVEL_WARN                  (1)
#define DBG_LEVEL_INFO                  (2)
#define DBG_LEVEL_DEBUG                 (3)
#define DBG_LEVEL_MAX					(DBG_LEVEL_DEBUG+1)

#ifndef DBG_LEVEL
#define DBG_LEVEL                       (DBG_LEVEL_INFO)
#endif

void media_log(char *fmt, ...);
void media_level_log(const int level, const char* tag, char *fmt, ...);
void media_hexdump(char* tag, unsigned char* mem, unsigned int size);

#define DBG_LOG_API()                media_level_log(DBG_LEVEL_INFO, "Media", "%s(%d)", __FUNCTION__, __LINE__)
#define DBG_LOG(level, fmt, args...) media_level_log(level, "Media", fmt, ##args)

#if DBG_LEVEL >= DBG_LEVEL_DEBUG
#define DBG_LOG_D(fmt, args...)      DBG_LOG(DBG_LEVEL_DEBUG, "%s(%d)" fmt, __FUNCTION__, __LINE__, ##args)
#else
#define DBG_LOG_D(fmt, args...)
#endif

#if DBG_LEVEL >= DBG_LEVEL_INFO
#define DBG_LOG_I(fmt, args...)      DBG_LOG(DBG_LEVEL_INFO, "%s(%d)" fmt, __FUNCTION__, __LINE__, ##args)
#else
#define DBG_LOG_I(fmt, args...)
#endif

#if DBG_LEVEL >= DBG_LEVEL_WARN
#define DBG_LOG_W(fmt, args...)      DBG_LOG(DBG_LEVEL_WARN, "%s(%d)" fmt, __FUNCTION__, __LINE__, ##args)
#else
#define DBG_LOG_W(fmt, args...)
#endif

#if DBG_LEVEL >= DBG_LEVEL_ERROR
#define DBG_LOG_E(fmt, args...)      DBG_LOG(DBG_LEVEL_ERROR, "%s(%d)" fmt, __FUNCTION__, __LINE__, ##args)
#else
#define DBG_LOG_E(fmt, args...)
#endif

#ifdef __cplusplus
}
#endif

#endif /* __MEDIA_LOG_H__ */
