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
#ifndef __WALKIE_TALKIE_CONFIG_H__
#define __WALKIE_TALKIE_CONFIG_H__

#define FLUSH_TIMEOUT                          (4)

#if defined(CHIP_BEST1502X)
    #define WALKIE_PER_ADV_DATA_MAX            (0xE1)
    #define WALKIE_PER_EXT_T                   0x20
    #define WALKIE_PER_T                       0x10
    #define PCM_FRAME_DURATION                 (40)   //ms
    #define SDU_BURST_NUM                      (1)
#else
    #define WALKIE_PER_ADV_DATA_MAX            (0xE6)
    #define PCM_FRAME_DURATION                 (40)   //ms
    #define SDU_BURST_NUM                      (1)
    #define WALKIE_PER_EXT_T                   0x20
    #define WALKIE_PER_T                       0x10   // use for 6 device
#endif

#define WALKIE_EXT_T_1                         0x30
// if 10 device build in the same time, 20 ms interval will lead to some device join network fail
#define WALKIE_PER_T_1                         0x20   // use for 10 device

#define AUDIO_DEFAULT_BITRATE                  12000
#define AUDIO_DEFAULT_FRAMESIZE                60 /*12kps 20ms 12000*0.02/8 = 30byte*/
#define MAX_AUDIO_DATA_SIZE                    200 /* > 4*(30+2)+1byte*/
#define MAX_AUDIO_FRAME_SIZE                   60 /*40ms * 8kbps*/

#define WALKIE_BC_SDU_INTERVAL_US          (SDU_BURST_NUM*PCM_FRAME_DURATION*1000)

#define WALKIE_BC_MAX_TRANS_LATENCY_MS     (200)

#define WALKIE_BC_MAX_SDU_SIZE             (0x100)

#define WAKIE_FRAME_OCTET                  (100)

#define WALKIE_ENCODE_DATA_MAX_SIZE        (120)

#define  WALKIE_AUDIO_TRANS_BUFFER_SIZE    (6*1024)

#define WALKIE_KEEP_SPEAKING_USR_CNT       (4)

// If the VAD module does not detect voice data within two seconds, it considers
// that no one is speaking
#define WALKIE_SLIENCE_DURATION            (3000)

/// The Audio is going to have a delay of two frames, so subtract 2
// #define WALKIE_PRETENSTION_DELAY           ((PCM_FRAME_DURATION * (FLUSH_TIMEOUT -2 ) * 1000) + 10 * 1000)

#define MAX_TRANS_CACHE_SIZE               (15)

#define WALKIE_HW_TIMER_CYCLE_MS           (100)

#define WALKIE_QUALITY_STRENGTH_CAULATE_CYCLE_COUNT     (10)

#define WALKIE_ROUTE_UPDATE_COUNT           (3)

#endif /*_WALKIE_TALKIE_CONFIG_H__*/
