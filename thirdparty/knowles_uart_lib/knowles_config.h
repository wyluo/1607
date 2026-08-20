/*******************************************************************************
 * @file  knowles_config.h
 *
 * @copyright
 * Copyright  Knowles Corporation. All rights reserved.
 *
 * This file is used to hold all the configuration parameters
 *
 ******************************************************************************/
#ifndef __KNOWLES_CONFIG_H__
#define __KNOWLES_CONFIG_H__

#include "stdlib.h"
#include "stdint.h"
#include "stdbool.h"
#include "string.h"
#include "hal_trace.h"
#include "cmsis_os.h"

#define msleep(n) osDelay(n)

typedef unsigned char               uint8;
typedef signed char                 int8;
typedef unsigned short int          uint16;
typedef signed short int            int16;
typedef unsigned int                uint32;
typedef signed int                  int32;
typedef char                        boolean;

typedef unsigned long long          uint64;
typedef signed long long            int64;


/* Define this macro to enable debug logs in Knowles' library  */
#define KNOWLES_SMART_MIC_DEBUG_OPEN

#ifdef KNOWLES_SMART_MIC_DEBUG_OPEN
#define KNOWLES_SMART_MIC_DEBUG TRACE
#else
#define KNOWLES_SMART_MIC_DEBUG
#endif

#endif // __KNOWLES_CONFIG_H__

