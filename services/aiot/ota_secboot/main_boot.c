/***************************************************************************
 *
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
 ****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_cache.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_norflash.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "main_entry.h"
#include "tool_msg.h"
#include "rsa.h"
#include "sha256.h"
#include "norflash_cfg.h"
#include "pmu.h"
#include "hal_bootmode.h"
#include "hal_sysfreq.h"
#include "hal_sec_eng.h"
#include "hal_location.h"
#include "ota_flash.h"
#include "hal_chipid.h"

// APP_SYSFREQ_USER_APP_0 is APP_MAIN
#define APP_SYSFREQ_USER_BT_MAIN            APP_SYSFREQ_USER_APP_1
#define APP_SYSFREQ_USER_HCI                APP_SYSFREQ_USER_APP_2
#define APP_SYSFREQ_USER_BT_A2DP            APP_SYSFREQ_USER_APP_3
#define APP_SYSFREQ_USER_UNUSED             APP_SYSFREQ_USER_APP_4
#define APP_SYSFREQ_USER_APP_KWS            APP_SYSFREQ_USER_APP_5
#define APP_SYSFREQ_USER_BT_SCO             APP_SYSFREQ_USER_APP_6
#define APP_SYSFREQ_USER_VOICEPATH          APP_SYSFREQ_USER_APP_7
#define APP_SYSFREQ_USER_OTA                APP_SYSFREQ_USER_APP_8
#define APP_SYSFREQ_USER_AI_VOICE           APP_SYSFREQ_USER_APP_9
#define APP_SYSFREQ_USER_PROMPT_MIXER       APP_SYSFREQ_USER_APP_10
#define APP_SYSFREQ_USER_APP_NT             APP_SYSFREQ_USER_APP_11
#define APP_SYSFREQ_USER_ANC_WNR            APP_SYSFREQ_USER_APP_13

/*
 * Pseudo user, if one of user is belong to qos(quality of service) user,
 * when request cpu freq, it will changed to this user
 */
#define APP_SYSFREQ_USER_QOS             APP_SYSFREQ_USER_APP_12

enum APP_SYSFREQ_USER_T {
    APP_SYSFREQ_USER_APP_INIT = HAL_SYSFREQ_USER_INIT,
    APP_SYSFREQ_USER_APP_0    = HAL_SYSFREQ_USER_APP_0,
    APP_SYSFREQ_USER_APP_1    = HAL_SYSFREQ_USER_APP_1,
    APP_SYSFREQ_USER_APP_2    = HAL_SYSFREQ_USER_APP_2,
    APP_SYSFREQ_USER_APP_3    = HAL_SYSFREQ_USER_APP_3,
    APP_SYSFREQ_USER_APP_4    = HAL_SYSFREQ_USER_APP_4,
    APP_SYSFREQ_USER_APP_5    = HAL_SYSFREQ_USER_APP_5,
    APP_SYSFREQ_USER_APP_6    = HAL_SYSFREQ_USER_APP_6,
    APP_SYSFREQ_USER_APP_7    = HAL_SYSFREQ_USER_APP_7,
    APP_SYSFREQ_USER_APP_8    = HAL_SYSFREQ_USER_APP_8,
    APP_SYSFREQ_USER_APP_9    = HAL_SYSFREQ_USER_APP_9,
    APP_SYSFREQ_USER_APP_10   = HAL_SYSFREQ_USER_APP_10,
    APP_SYSFREQ_USER_APP_11   = HAL_SYSFREQ_USER_APP_11,
    APP_SYSFREQ_USER_APP_12   = HAL_SYSFREQ_USER_APP_12,
    APP_SYSFREQ_USER_APP_13   = HAL_SYSFREQ_USER_APP_13,
    APP_SYSFREQ_USER_APP_14   = HAL_SYSFREQ_USER_APP_14,
    APP_SYSFREQ_USER_APP_15   = HAL_SYSFREQ_USER_APP_15,
    APP_SYSFREQ_USER_QTY
};

enum APP_SYSFREQ_FREQ_T {
    APP_SYSFREQ_32K =  HAL_CMU_FREQ_32K,
    APP_SYSFREQ_26M =  HAL_CMU_FREQ_26M,
    APP_SYSFREQ_52M =  HAL_CMU_FREQ_52M,
    APP_SYSFREQ_78M =  HAL_CMU_FREQ_78M,
    APP_SYSFREQ_104M = HAL_CMU_FREQ_104M,
    APP_SYSFREQ_208M = HAL_CMU_FREQ_208M,
    APP_SYSFREQ_390M = HAL_CMU_FREQ_390M,

    APP_SYSFREQ_FREQ_QTY =  HAL_CMU_FREQ_QTY
};

enum APP_WDT_THREAD_CHECK_USER_T {
    APP_WDT_THREAD_CHECK_USER_APP,
    APP_WDT_THREAD_CHECK_USER_AF,
    APP_WDT_THREAD_CHECK_USER_BT,
    APP_WDT_THREAD_CHECK_USER_3,
    APP_WDT_THREAD_CHECK_USER_4,
    APP_WDT_THREAD_CHECK_USER_5,
    APP_WDT_THREAD_CHECK_USER_6,
    APP_WDT_THREAD_CHECK_USER_7,
    APP_WDT_THREAD_CHECK_USER_8,
    APP_WDT_THREAD_CHECK_USER_9,
    APP_WDT_THREAD_CHECK_USER_10,

    APP_WDT_THREAD_CHECK_USER_QTY
};

//#define BOOTLOADER_DEBUG

#ifdef BUILD_BOOT1
#ifndef SECURE_BOOT
//#define DONOT_SECBOOT_BOOT1 //bootROM do not secure boot boot1, but boot2 secure boot RTOS.just for debug
#endif
#endif

#ifdef OTA_BARE_BOOT
#define OTA_BOOT_SECTION                __attribute__((section(".boot_loader")))
#define OTA_TRACE(...)                  TRACE_IMM(#__VA_ARGS__)
#else
#define OTA_BOOT_SECTION
#define OTA_TRACE(...)                  TRACE_IMM(#__VA_ARGS__)
#endif

typedef void (*FLASH_ENTRY)(void);

#define SECURE_CHECK_MAX_TIME       3
#define EXCEPTION_REBOOT_COUNT_MAX  3
#define CMU_BOOTMODE_WATCHDOG_BIT   (1 << 0)

//same as secure_boot_struct_t defined in boot_struct.c
struct ota_secure_boot_struct_t {
#if (SECURE_BOOT_VER == 3)
    struct boot_struct_v3_t flash_boot_struct;
    struct code_sig_struct_v3_t flash_code_sig;
    struct norflash_cfg_struct_t norflash_cfg;
    struct code_ver_struct_t flash_code_ver;
#elif (SECURE_BOOT_VER >= 4)
    struct boot_struct_t flash_boot_struct;
    struct code_sig_struct_t flash_code_sig;
    struct norflash_cfg_struct_t norflash_cfg;
    struct code_ver_struct_t flash_code_ver;
#endif
};

#if (SECURE_BOOT_VER == 3)
static struct boot_struct_v3_t ota_bes_sec_key;
#elif (SECURE_BOOT_VER >= 4)
static struct boot_struct_t ota_bes_sec_key;
#endif

#ifdef SECURE_BOOT
#if (SECURE_BOOT_VER == 3)
static struct boot_struct_v3_t *flash_boot_struct;
static struct code_sig_struct_v3_t *flash_code_sig;
#elif (SECURE_BOOT_VER >= 4)
static struct boot_struct_t *flash_boot_struct;
static struct code_sig_struct_t *flash_code_sig;
#endif
static uint32_t vendor_key[(MAX_KEY_LEN + 3) / 4];
#endif

static union SECURITY_VALUE_T security_value;

#define FREQ_FREE    0UL
#define FREQ_26M     26UL
#define FREQ_52M     52UL
#define FREQ_78M     78UL
#define FREQ_104M    104UL
#define FREQ_208M    208UL

/*
 * qos_users, quality of services users, this kind of user must run with the
 * minist frequency they requiested, if there are more users, the frequency
 * should be boost for these users
 * e.g. the key word recorgnithion function request 26M Hz, and the music
 * also need 26M, if both of them are running, the cpu freq should boost to
 * 26M + 26M = 52M Hz
 */
/*
 * NOTE:
 * The macro QOS_USERS works only when the APP_SYSFREQ_USER_APP_XXX is not large than
 * 32, currently this works, but if the are more user, another way needed
 */
#define QOS_USERS   ((1 << (APP_SYSFREQ_USER_APP_KWS)) | \
                    (1 << (APP_SYSFREQ_USER_BT_A2DP)))

static const uint32_t freq_map[] = {
    [HAL_CMU_FREQ_32K] = FREQ_FREE,
    [HAL_CMU_FREQ_26M] = FREQ_26M,
    [HAL_CMU_FREQ_52M] = FREQ_52M,
    [HAL_CMU_FREQ_78M] = FREQ_78M,
    [HAL_CMU_FREQ_104M] = FREQ_104M,
    [HAL_CMU_FREQ_208M] = FREQ_208M,
};

static const uint32_t user_map[] = {
    [0] = APP_SYSFREQ_USER_APP_KWS,
    [1] = APP_SYSFREQ_USER_BT_A2DP,
};
/*
 * qos_freqs_map
 * filled with user's freq, one user's freq occupy 4bits,
 * that limit the frequecy number is not large than 16
 *
 * bit field structure:
  -----------------------------------------------------
  |user7   | user6 |..................|user1  | user 0|
  -----------------------------------------------------
  |31~28   | 27~24 |..................|7~4    | 3~0   |
  -----------------------------------------------------
 *
 * Ok, this is ugly, but there is not so much frequecy level,
 * and maybe work for a long time
 */
static uint32_t qos_freqs_map;

/*
 * qos_users_map
 * filled with user's number, one user's occupy 1 bit,
 *
 bit field structure:
  -----------------------------------------------------
  |user31~7(reseverd)| user7 |........| user 1| user 0|
  -----------------------------------------------------
 *
 */
static uint32_t qos_users_map;

static int app_qosfreq_req(enum APP_SYSFREQ_USER_T user, enum APP_SYSFREQ_FREQ_T freq)
{
    int ret;
    int qos_freq_num = 0;
    uint32_t max_qos_freq = 0;
    int user_idx;
    int i;
    uint32_t lock;

    if (freq >= APP_SYSFREQ_FREQ_QTY)
        return -1;

    lock = int_lock();
    for (i = 0; i < ARRAY_SIZE(user_map); i++) {
        if (user == user_map[i]) {
            break;
        }
    }

    if (i >= ARRAY_SIZE(user_map)) {
        int_unlock(lock);
        ASSERT(0, "can not find qos user %d", (int)user);
        return 0;
    }

    user_idx = i;
    if ((int)freq != (int)HAL_CMU_FREQ_32K) { // require freq
        qos_freqs_map &= ~(0xf << (4 * i));
        qos_freqs_map |= freq << (4 * i);
        qos_users_map |= 1 << user_idx;
    } else { //release freq
        qos_freqs_map &= ~(0xf << (4 * i));
        qos_users_map &= ~ (1 << user_idx);
    }

    //scan the qos_user_map and sum every user's request freq
    for(i = 0; i < ARRAY_SIZE(user_map); i++) {
        if ((qos_users_map >> i) & 0x1) {
            uint32_t real_freq;
            int freq_num;

            freq_num = (qos_freqs_map >> (4 * i )) & 0xf;
            real_freq = freq_map[freq_num];
            max_qos_freq += real_freq;
        }
    }

    for (i = 0; i < ARRAY_SIZE(freq_map); i++) {
        if (max_qos_freq == freq_map[i]) {
            qos_freq_num  = i;
            break;
        }
    }

    if (i >= ARRAY_SIZE(freq_map)) {
        int_unlock(lock);
        ASSERT(0, "can not find actual freq");
        return 0;
    }

    user = APP_SYSFREQ_USER_QOS;
    ret = hal_sysfreq_req((enum HAL_SYSFREQ_USER_T)user, (enum HAL_CMU_FREQ_T)qos_freq_num);

    int_unlock(lock);
    return ret;
}

int app_sysfreq_req(enum APP_SYSFREQ_USER_T user, enum APP_SYSFREQ_FREQ_T freq)
{
    int ret = 0;

    // if user is qos user
#ifdef __KWS_ALEXA__
    if (1 || ((1 << user) & QOS_USERS ) == 0) {
#else
    if (((1 << user) & QOS_USERS ) == 0) {
#endif
        ret = hal_sysfreq_req((enum HAL_SYSFREQ_USER_T)user, (enum HAL_CMU_FREQ_T)freq);
        return ret;
    }

    ret = app_qosfreq_req(user, freq);
    return ret;
}

static bool system_security_efuse_bad = false;

//for debug
unsigned char pub_flash_bin[796] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
    0x0B, 0x90, 0x00, 0x00, 0x19, 0x46, 0xA8, 0x9F, 0xD7, 0x49, 0x30, 0x31, 0x06, 0x85, 0x22, 0x57, 
    0x1E, 0xB5, 0xB1, 0x3C, 0x87, 0x09, 0xE9, 0x25, 0xB3, 0xC5, 0x5E, 0x9A, 0x70, 0x71, 0x28, 0xDF, 
    0x06, 0xEC, 0x21, 0x02, 0xC6, 0x88, 0x30, 0x82, 0x85, 0x55, 0x1E, 0x8F, 0xAD, 0x12, 0x45, 0x2F, 
    0xAB, 0xD0, 0xBD, 0xF5, 0xEA, 0xE9, 0x0C, 0x7E, 0x21, 0x8A, 0x81, 0x75, 0x5D, 0xAD, 0xAC, 0xB7, 
    0x0D, 0x70, 0x39, 0x2D, 0xAF, 0x4A, 0xBF, 0x48, 0x80, 0x2E, 0x2C, 0x9D, 0x4A, 0xD7, 0xBD, 0x63, 
    0x5F, 0x72, 0x73, 0xE7, 0x80, 0xD3, 0x9B, 0xE4, 0xD0, 0x3F, 0xB8, 0xFB, 0x9E, 0xA4, 0xE3, 0xF4, 
    0xCF, 0x1D, 0xA1, 0xD1, 0x42, 0x3A, 0xC3, 0xD0, 0x29, 0x47, 0xCB, 0xAD, 0x99, 0xC6, 0xAF, 0xD3, 
    0x8B, 0x9D, 0x9E, 0x75, 0xAF, 0x42, 0xF6, 0x58, 0xE4, 0xB4, 0x56, 0x1F, 0xE6, 0x67, 0xE1, 0x29, 
    0xA7, 0x81, 0x32, 0xB3, 0x74, 0x27, 0xC1, 0x06, 0x16, 0xB4, 0x7A, 0x8A, 0xC7, 0xDC, 0x9F, 0xA4, 
    0xFC, 0x2F, 0x85, 0x5E, 0x23, 0xA3, 0xB1, 0x03, 0xF0, 0xC2, 0xFF, 0x52, 0xD7, 0x18, 0x46, 0x41, 
    0x2F, 0x68, 0x86, 0xB6, 0xF4, 0x7D, 0x22, 0x8E, 0xE2, 0x35, 0xDB, 0x04, 0xB2, 0xC1, 0xC2, 0xC1, 
    0xE5, 0x6F, 0x25, 0xF0, 0x7F, 0x3E, 0xC3, 0xE6, 0xAD, 0xCE, 0x33, 0xC1, 0x64, 0xB5, 0x89, 0x22, 
    0x6A, 0x1F, 0x10, 0x90, 0x01, 0x29, 0xDE, 0x1D, 0x98, 0x86, 0x0D, 0xA1, 0x3B, 0x57, 0x2C, 0x37, 
    0x29, 0x75, 0x38, 0x38, 0xE6, 0x6C, 0xEE, 0x25, 0x21, 0x11, 0xE5, 0xB8, 0x5C, 0x80, 0xA3, 0xC5, 
    0x98, 0x11, 0x69, 0x1D, 0x15, 0x89, 0x45, 0xD9, 0xB5, 0xE5, 0x09, 0x47, 0x43, 0x32, 0x3A, 0x91, 
    0x0D, 0x93, 0x6E, 0x13, 0x15, 0xC9, 0xA1, 0x76, 0xD2, 0xEB, 0x29, 0x56, 0x7A, 0xA9, 0x88, 0xE3, 
    0x95, 0xB2, 0x8B, 0x52, 0x8E, 0xC8, 0x50, 0x81, 0x4B, 0xE8, 0x3A, 0x56, 0x12, 0xD4, 0x5E, 0x20, 
    0xC9, 0xBA, 0xDD, 0xED, 0xBD, 0xA0, 0x3E, 0x61, 0x84, 0x69, 0x3A, 0x9D, 0xAB, 0x6F, 0x58, 0x23, 
    0x58, 0x43, 0x70, 0x2D, 0x4B, 0x68, 0xF5, 0xE8, 0xD3, 0x5A, 0x25, 0xCE, 0xCE, 0xC3, 0x0B, 0x99, 
    0x7D, 0x60, 0x6A, 0x62, 0xC7, 0x2B, 0x7B, 0xF4, 0x67, 0x37, 0x2E, 0x2C, 0x53, 0x04, 0x4F, 0xC4, 
    0x52, 0x77, 0xD4, 0x1F, 0x53, 0xB4, 0xF3, 0x1F, 0x19, 0x1B, 0xEF, 0x92, 0x2A, 0xAA, 0xFB, 0x98, 
    0x84, 0x4E, 0x58, 0x0D, 0xAE, 0x57, 0x2F, 0xC2, 0xBB, 0xCF, 0x14, 0x88, 0x8A, 0xAE, 0x58, 0x0C, 
    0x07, 0x23, 0x7E, 0x6F, 0xC2, 0xFB, 0xE4, 0x64, 0xE1, 0x80, 0xF2, 0x82, 0x24, 0x58, 0xC1, 0x47, 
    0x06, 0x40, 0x75, 0x79, 0xE5, 0x28, 0x9C, 0x3B, 0x5B, 0x44, 0x6E, 0x39, 0x1E, 0xB2, 0xE0, 0xBE, 
    0xD9, 0x7B, 0xED, 0x70, 0x60, 0x65, 0xD6, 0xCA, 0x76, 0x10, 0x34, 0xCE, 0xFA, 0xEF, 0x81, 0xBB, 
    0x4A, 0x13, 0x1D, 0xD1, 0x30, 0x26, 0x2C, 0x96, 0xB2, 0xA0, 0x90, 0x75, 0xBF, 0xD1, 0x5C, 0x29, 
    0xD8, 0xC5, 0xDE, 0xD6, 0xC5, 0xEF, 0x6D, 0x48, 0xBD, 0x7C, 0x21, 0x41, 0xEC, 0x0D, 0x08, 0x9C, 
    0xBE, 0x3F, 0xEF, 0xED, 0xD0, 0x85, 0x46, 0x30, 0xAD, 0x9F, 0xBA, 0xC0, 0x89, 0xCE, 0x66, 0xE7, 
    0x38, 0xEE, 0x7A, 0xC3, 0x67, 0xEF, 0xA3, 0x9C, 0xFF, 0x31, 0x06, 0x1D, 0xC2, 0x2C, 0x60, 0x9F, 
    0x60, 0x25, 0x23, 0xFB, 0x7B, 0x8E, 0x31, 0x01, 0x8D, 0xD2, 0x4B, 0x42, 0xBD, 0xFF, 0x1D, 0x80, 
    0x07, 0x6E, 0x51, 0xF1, 0x60, 0x4B, 0xD6, 0xB9, 0x83, 0x31, 0x02, 0xCB, 0x65, 0x68, 0x1B, 0x14, 
    0xB0, 0x1E, 0x11, 0x22, 0x8A, 0xF4, 0x2C, 0xC5, 0x07, 0x0B, 0xD0, 0x61, 0x78, 0x7A, 0xDD, 0x61, 
    0x48, 0xAF, 0xB8, 0x45, 0xC4, 0xA6, 0x7D, 0x11, 0x89, 0x97, 0x8B, 0xD7, 0x9A, 0xF1, 0x5F, 0xC0, 
    0x4A, 0xB5, 0x53, 0x31, 0xFE, 0xDB, 0xF5, 0xFA, 0x47, 0x19, 0xED, 0x93, 0xE0, 0x24, 0xE5, 0x8C, 
    0x72, 0x79, 0x25, 0x65, 0xD3, 0xCE, 0x2C, 0xB7, 0xA1, 0x6C, 0x9C, 0x3E, 0xEF, 0x44, 0x2C, 0x13, 
    0x4C, 0xE1, 0x55, 0x0D, 0x6E, 0xDC, 0xCA, 0x9E, 0x9C, 0xED, 0x98, 0xCF, 0x66, 0x02, 0x82, 0x1B, 
    0x4C, 0x8A, 0xF1, 0xA8, 0x83, 0xC6, 0xA1, 0x3E, 0xBD, 0x1A, 0xE7, 0x31, 0x04, 0x84, 0xB1, 0x33, 
    0xC1, 0xB0, 0xB0, 0x47, 0xB9, 0x20, 0x04, 0x6E, 0x83, 0x3D, 0x33, 0x63, 0x92, 0x78, 0xAE, 0x94, 
    0xB8, 0x20, 0x8A, 0xA6, 0xD8, 0x9E, 0x09, 0xDD, 0x96, 0x6B, 0x1D, 0xEA, 0x33, 0xA5, 0x38, 0x7F, 
    0x62, 0x86, 0xC6, 0x1F, 0x99, 0x33, 0x2F, 0xCD, 0x79, 0x88, 0x44, 0x50, 0x3A, 0xB3, 0x77, 0x51, 
    0x27, 0xBB, 0x17, 0x75, 0xAD, 0x89, 0x20, 0x45, 0x21, 0x8C, 0xF5, 0x68, 0x15, 0x5A, 0x4A, 0xDE, 
    0x68, 0x33, 0xBC, 0xD5, 0x60, 0x75, 0x16, 0xAD, 0x7D, 0xE1, 0xE8, 0xC7, 0x2B, 0x79, 0xE1, 0x62, 
    0xEA, 0xA3, 0xB2, 0xCD, 0x55, 0xED, 0x43, 0x5E, 0x9D, 0x98, 0x55, 0xEA, 0x14, 0xFF, 0xDA, 0x20, 
    0x60, 0x16, 0x4C, 0xB0, 0xAC, 0x82, 0x43, 0xDB, 0x80, 0xA5, 0x95, 0x1E, 0xFE, 0xC6, 0x11, 0xA1, 
    0x37, 0x3E, 0xDF, 0x5F, 0x21, 0x1C, 0xA5, 0x0A, 0xA9, 0xAB, 0x1A, 0x7E, 0x40, 0x51, 0x47, 0x2F, 
    0x0D, 0x57, 0x8F, 0x87, 0x41, 0xBC, 0xB3, 0xC9, 0x6A, 0x68, 0x87, 0xCA, 0xCD, 0x65, 0x1D, 0x4E, 
    0x9F, 0x0A, 0xDF, 0xFE, 0xC3, 0xE6, 0x04, 0x96, 0x24, 0x49, 0x05, 0x40, 0x5B, 0x6D, 0x7E, 0x3F, 
    0x2D, 0xE9, 0x86, 0x3B, 0x0E, 0x9F, 0xF1, 0x82, 0x5F, 0xC5, 0x56, 0xC4, 0x59, 0xAE, 0x37, 0x21, 
    0x97, 0x05, 0x9E, 0x8C, 0xA0, 0xC8, 0x14, 0x74, 0x00, 0x00, 0x00, 0x00
};

static int OPT_SIZE ota_get_efuse_settings(void)
{
    int ret = ERR_OK;
    union SECURITY_VALUE_T security;
    union BOOT_SETTINGS_T boot;
    enum HAL_CHIP_METAL_ID_T metalId;

    ret = pmu_get_security_value(&security);
    if (ret) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        system_security_efuse_bad = true;
        return ERR_RETURN;
    }
    TRACE(0, "security.reg:0x%x, security.otp.security_en:%d", security.reg, security.otp.security_en);

    pmu_get_boot_setting(&boot);
    TRACE(0,"boot.reg:0x%x, boot.sec_boot_struct:%d", boot.reg, boot.sec_boot_struct);

    metalId = hal_get_chip_metal_id();
    TRACE(0,"metalId:%d", metalId);

#if 1
    security_value.reg = security.reg;
#else
    security_value.reg = 0x900b;
#endif

    return ret;
}

SRAM_TEXT_LOC int ota_get_security_key(void)
{
    int ret = 0;
#ifdef BOOTLOADER_DEBUG
    int num = 0;
    unsigned char *pointer = NULL;
#endif
    uint32_t lock = 0;

    if (!system_security_efuse_bad) {
#if 1
        lock = int_lock();
#if (SECURE_BOOT_VER == 3)
        ret = hal_norflash_security_register_read(HAL_FLASH_ID_0, 0, (unsigned char *)&ota_bes_sec_key, sizeof(ota_bes_sec_key));
#elif (SECURE_BOOT_VER >= 4)
        ret = hal_norflash_security_register_read(HAL_FLASH_ID_0, 0, (unsigned char *)&ota_bes_sec_key, (sizeof(ota_bes_sec_key) - MAX_SIG_LEN));
#endif
        int_unlock(lock);
        if (ret) {
            TRACE(0, "Failed to read: %d", ret);
            return ERR_RETURN;
        }

#ifdef BOOTLOADER_DEBUG //for debug
        if (memcmp((unsigned char *)&(ota_bes_sec_key.hdr.flag), (pub_flash_bin + sizeof(ota_bes_sec_key.hdr.magic)), 
            (sizeof(ota_bes_sec_key) - MAX_SIG_LEN - sizeof(ota_bes_sec_key.hdr.magic)))) {
            pointer = (unsigned char *)&ota_bes_sec_key;
            for (num = 0; num < sizeof(ota_bes_sec_key); num ++) {
                printf("%02x ", *(pointer + num));
            }

            TRACE(0, "get ota_bes_sec_key fail, sizeof(ota_bes_sec_key):%d", sizeof(ota_bes_sec_key));
            return ERR_PARAMETER;
        } else {
            TRACE(0, "hal_norflash_security_register_read get ota_bes_sec_key ok");
        }
#endif
#else
        TRACE(0, "%s %d, sizeof(ota_bes_sec_key):%d", __func__, __LINE__, sizeof(ota_bes_sec_key));
        memcpy((unsigned char *)&ota_bes_sec_key, pub_flash_bin, sizeof(pub_flash_bin));
#endif

        return ERR_OK;
    }else {
        TRACE(0, "error %s %d, system_security_efuse_bad:%d", __func__, __LINE__, system_security_efuse_bad);
        return ERR_PARAMETER;
    }
}

#ifdef SECURE_BOOT
int ota_RSA2048_verify(RSAPublicKey *key,
               uint8_t *signature,
               uint32_t len,
               uint8_t *msg,
               uint32_t msg_len)
{
    unsigned char hash[SHA256_DIGEST_SIZE];
    unsigned int hash_len = sizeof(hash);
    enum HAL_SE_RET_T ret = HAL_SE_OK;
    struct HAL_SE_HASH_CFG_T cfg;
    uint32_t hash_length = 0;

    if (key == NULL || signature == NULL || msg == NULL) {
        return 0;
    }

    if (msg_len == 0) {
        return 0;
    }

    memset(&cfg, 0, sizeof(cfg));
    //cfg.done_hdlr = sec_eng_done;
    cfg.in = msg;
    cfg.in_len = msg_len;

    ret = hal_se_open();
    ASSERT(ret == HAL_SE_OK, "%s: hal_se_open failed: %d", __func__, ret);

    ret = hal_se_hash(HAL_SE_HASH_SHA256, &cfg);
    ASSERT(ret == HAL_SE_OK, "%s: hal_se_hash failed: ret=%d", __func__, ret);
    while (hal_se_hash_busy()) {
        osDelay(1);
    }

    ret = hal_se_hash_get_digest(&hash[0], sizeof(hash), &hash_length);
    TRACE(0, "%s: hal_se_hash_get_digest: ret=%d", __func__, ret);
    hal_se_close();

    return RSA_verify_hash(0, key, signature, len, hash, hash_len);
}

int ota_verify_signature(unsigned char *key, unsigned char *sig, unsigned char *data, unsigned int len)
{
    int ret = 1;

#if (SECURE_BOOT_VER == 3)
    ret = ota_RSA2048_verify((RSAPublicKey *)key, sig, RSA_SIG_LEN_V1, data, len);
#elif (SECURE_BOOT_VER >= 4)
    ret = ota_RSA2048_verify((RSAPublicKey *)key, sig, RSA_SIG_LEN, data, len);
#endif
    if (ret == 0) {
        ret = 1;
    } else {
        ret = 0;
    }

    return ret;
}

static enum ERR_CODE ota_verify_save_secure_boot_struct(const void *data, unsigned int len, int save_key)
{
    struct boot_hdr_t hdr;

#if (SECURE_BOOT_VER == 3)
    struct boot_struct_v3_t *boot;
    boot = (struct boot_struct_v3_t *)data;

    if (len < sizeof(struct boot_struct_v3_t)) {
        return ERR_BOOT_LEN;
    }
#elif (SECURE_BOOT_VER >= 4)
    struct boot_struct_t *boot;
    boot = (struct boot_struct_t *)data;

    if (len < sizeof(struct boot_struct_t)) {
        return ERR_BOOT_LEN;
    }
#endif

    memcpy(&hdr, &boot->hdr, sizeof(hdr));
    if ((hdr.flag & BOOT_STRUCT_FLAG_SECURE_BOOT) == 0) {
        TRACE(0, "%s %d", __func__, __LINE__);
        return ERR_BOOT_MAGIC;
    }

    if (save_key) {
#if (SECURE_BOOT_VER == 3)
        memcpy(&vendor_key[0], &((struct boot_struct_v3_t *)data)->key[0], MAX_KEY_LEN_V1);
#elif (SECURE_BOOT_VER >= 4)
        memcpy(&vendor_key[0], &((struct boot_struct_t *)data)->key[0], MAX_KEY_LEN);
#endif
    }

    return ERR_NONE;
}

//return 0: ok; others:fail
int ota_secure_check_zone(secure_check_zone zone)
{
    struct ota_secure_boot_struct_t *ctrl = NULL;
    int ret = 0;
    unsigned int partition_size = 0;

    if (zone >= SECURE_CHECK_MAX) {
        TRACE(0, "%s %d, error zone:%d", __func__, __LINE__, zone);
        return ERR_PARAMETER;
    }

    if (zone == SECURE_CHECK_BOOT2A) {
#if defined(BUILD_BOOT1)
        ctrl = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + OTA_BOOT2A_CODE_OFFSET);
#else
        TRACE(0, "%s %d, no build.", __func__, __LINE__);
#endif
    } else if (zone == SECURE_CHECK_BOOT2B) {
#if defined(BUILD_BOOT1)
        ctrl = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + OTA_BOOT2B_CODE_OFFSET);
#else
        TRACE(0, "%s %d, no build.", __func__, __LINE__);
#endif
    } else if (zone == SECURE_CHECK_CM33_MAIN) {
#if (defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B))
#if defined(TZ_SUPPORT)
        ctrl = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + TZ_A_CODE_OFFSET);
#else
        ctrl = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + RTOS_A_CODE_OFFSET);
#endif
#else
        TRACE(0, "%s %d, no build.", __func__, __LINE__);
#endif
    } else if (zone == SECURE_CHECK_CM33_MINI) {
#if (defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B))
#if defined(TZ_SUPPORT)
        ctrl = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + TZ_B_CODE_OFFSET);
#else
        ctrl = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + RTOS_B_CODE_OFFSET);
#endif
#else
        TRACE(0, "%s %d, no build.", __func__, __LINE__);
#endif
    }

    if (ctrl != NULL) {
        TRACE(0, "%s %d, zone:%d.", __func__, __LINE__, zone);

#if (SECURE_BOOT_VER == 3)
        flash_boot_struct = (struct boot_struct_v3_t *)ctrl;
        flash_code_sig = (struct code_sig_struct_v3_t *)(flash_boot_struct + 1);
#elif (SECURE_BOOT_VER >= 4)
        flash_boot_struct = (struct boot_struct_t *)ctrl;
        flash_code_sig = (struct code_sig_struct_t *)(flash_boot_struct + 1);
#endif

        if (security_value.root.mode == SECURE_BOOT_MODE_ROOT_KEY) {
#if (SECURE_BOOT_VER == 3)
            ret = ota_verify_save_secure_boot_struct((const uint8_t *)flash_boot_struct, sizeof(struct boot_struct_v3_t), true);
#elif (SECURE_BOOT_VER >= 4)
            ret = ota_verify_save_secure_boot_struct((const uint8_t *)flash_boot_struct, sizeof(struct boot_struct_t), true);
#endif
            if (ret != ERR_NONE) {
                return ret;
            }
        } else if (security_value.root.mode == SECURE_BOOT_MODE_OTP_KEY) {
            ret = ota_verify_save_secure_boot_struct((const uint8_t *)&ota_bes_sec_key, sizeof(ota_bes_sec_key), true);
            if (ret != ERR_NONE) {
                return ret;
            }
        }

#if defined(BUILD_BOOT1)
        if (zone == SECURE_CHECK_BOOT2A || zone == SECURE_CHECK_BOOT2B) {
            partition_size = OTA_BOOT2B_CODE_OFFSET - OTA_BOOT2A_CODE_OFFSET;
        }
#elif (defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B))
        if (zone == SECURE_CHECK_CM33_MAIN || zone == SECURE_CHECK_CM33_MINI) {
#if defined(TZ_SUPPORT)
            partition_size = TZ_B_CODE_OFFSET - TZ_A_CODE_OFFSET;
#else
            partition_size = RTOS_B_CODE_OFFSET - RTOS_A_CODE_OFFSET;
#endif
        }
#endif
        TRACE(0, "flash_code_sig->code_size:0x%x, partition size:0x%x", flash_code_sig->code_size, partition_size);
        if (flash_code_sig->code_size > partition_size) {
            return ERR_PARAMETER;
        }

        ret = ota_verify_signature((uint8_t *)&vendor_key[0], &flash_code_sig->sig[0],
            (uint8_t *)(flash_code_sig + 1), flash_code_sig->code_size);

        TRACE(0, "%s %d, ret:%d", __func__, __LINE__, ret);
        return ret;
    } else {
        TRACE(0, "error %s %d, ctrl == NULL", __func__, __LINE__);
        return ERR_PARAMETER;
    }
}
#endif

int ota_jump_to_entry(link_entry link)
{
    FLASH_ENTRY entry;
    uint32_t ota_bin_offset = 0;

    if (link >= LINK_MAX) {
        return ERR_PARAMETER;
    }

#if defined(DONOT_SECBOOT_BOOT1)
    struct ota_secure_boot_struct_t *boot_struct = NULL;
#else
#if defined(SECURE_BOOT)
    struct ota_secure_boot_struct_t *boot_struct = NULL;
#else
    struct boot_struct_t *boot_struct = NULL;
#endif
#endif

    if (link == LINK_BOOT2A) {
#if defined(BUILD_BOOT1)
        ota_bin_offset = OTA_BOOT2A_CODE_OFFSET;
#endif
    } else if (link == LINK_BOOT2B) {
#if defined(BUILD_BOOT1)
#if defined(REMAP_SUPPORT)
        ota_bin_offset = OTA_BOOT2A_CODE_OFFSET;
#else
        ota_bin_offset = OTA_BOOT2B_CODE_OFFSET;
#endif
#endif
    } else if (link == LINK_CM33_MAIN) {
#if defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B)
#if defined(TZ_SUPPORT)
        ota_bin_offset = TZ_A_CODE_OFFSET;
#else
        ota_bin_offset = RTOS_A_CODE_OFFSET;
#endif
#endif
    } else if (link == LINK_CM33_MINI) {
#if defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B)
#if defined(TZ_SUPPORT)
#if defined(REMAP_SUPPORT)
        ota_bin_offset = TZ_A_CODE_OFFSET;
#else
        ota_bin_offset = TZ_B_CODE_OFFSET;
#endif
#else
#if defined(REMAP_SUPPORT)
        ota_bin_offset = RTOS_A_CODE_OFFSET;
#else
        ota_bin_offset = RTOS_B_CODE_OFFSET;
#endif
#endif
#endif
    }

    TRACE_IMM(0, "%s %d, link:%d, ota_bin_offset:0x%x", __func__, __LINE__, link, (ota_bin_offset / 0x1000));
    TRACE_FLUSH();

#if defined(DONOT_SECBOOT_BOOT1)
    boot_struct = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + ota_bin_offset);
    entry = (FLASH_ENTRY)FLASH_TO_FLASHX(FLASH_NC_TO_C((uint32_t)(&boot_struct->flash_code_ver + 1)));
#else
#if defined(SECURE_BOOT)
    boot_struct = (struct ota_secure_boot_struct_t *)(FLASH_NC_BASE + ota_bin_offset);
    entry = (FLASH_ENTRY)FLASH_TO_FLASHX(FLASH_NC_TO_C((uint32_t)(&boot_struct->flash_code_ver + 1)));
#else
    boot_struct = (struct boot_struct_t *)(FLASH_NC_BASE + ota_bin_offset);
    entry = (FLASH_ENTRY)FLASH_TO_FLASHX(FLASH_NC_TO_C((uint32_t)(&boot_struct->hdr + 1)));
#endif
#endif

#if (defined (__ARM_ARCH_8M_MAIN__) && (__ARM_ARCH_8M_MAIN__ == 1)) || defined(CHIP_BEST2001_ARCH_ENHANCE)
    __set_MSPLIM(0);
#endif

    // Disable all IRQs
    NVIC_DisableAllIRQs();

    //hal_norflash_deinit();

    entry = (FLASH_ENTRY)((uint32_t)entry | 1);
    entry();

    return ERR_OK;
}

void ota_reboot_system(void)
{
    hal_cmu_sys_reboot();
}

void ota_show_all_bootinfo_zoneAB(void)
{
    MiscDataInfo info;
    bootinfo_block block_num = BOOTINFO_ORIGIN;
    bootinfo_zone zone_num = BOOTINFO_ZONE_0;

    for (block_num = 0; block_num < BOOTINFO_INVALID; block_num ++) {
        for (zone_num = 0; zone_num < BOOTINFO_ZONE_MAX; zone_num ++) {
            ota_get_bootinfo(&info, block_num, zone_num);
            TRACE(0, "show block(%d) zone(%d) boot info:", block_num, zone_num);
            TRACE(0, "headerMagic:0x%x", info.headerMagic);
            TRACE(0, "crcVal:0x%x", info.crcVal);
            TRACE(0, "len:0x%x", info.len);
            TRACE(0, "curbootArea:0x%x", info.curbootArea);
            TRACE(0, "upgMode:0x%x", info.upgMode);
            TRACE(0, "quietUpgFlg:0x%x", info.quietUpgFlg);
            TRACE(0, "timerRebootFlg:0x%x", info.timerRebootFlg);
            TRACE(0, "bootTimes:0x%x", info.bootTimes);
            TRACE(0, "\n");
        }
    }
}

int ota_boot2_do_fallback(link_entry new_link)
{
    MiscDataInfo info;
    int ret = 0;
    bootinfo_block block;

    if (new_link >= LINK_MAX) {
        TRACE(0, "error %s %d, new_link:%d", __func__, __LINE__, new_link);
        return ERR_PARAMETER;
    }

    block = ota_get_valid_bootinfo_block();
    ota_get_bootinfo(&info, block, ota_get_bootinfo_zone_num(block));
    if (new_link == LINK_BOOT2A || new_link == LINK_BOOT2B) {
        info.curbootArea = new_link;
    }else if (new_link == LINK_CM33_MAIN) {
        info.upgMode = UPG_MODE_NORMAL;
    }else if (new_link == LINK_CM33_MINI) {
        info.upgMode = UPG_MODE_OTA;
    }

    ret = ota_set_bootinfo_to_zoneAB(&info);
    if (ret) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        return ERR_RETURN;
    }

    return ret;
}

//return 1:fallback; 0:do not fallback; others:error info
int ota_boot2_check_system_exception(void)
{
    bootinfo_block block = BOOTINFO_INVALID;
    MiscDataInfo info;
    int ret = 0;
    int exception_flag = 0;
    int system_fallback_flag = 0;
    union HAL_HW_BOOTMODE_T hw_boot_mode;
    uint32_t sw_boot_mode = 0;

    block = ota_get_valid_bootinfo_block();
    ota_get_bootinfo(&info, block, ota_get_bootinfo_zone_num(block));

    hw_boot_mode = hal_hw_bootmode_get();
    TRACE(0, "hw_boot_mode.reg:0x%x, hw_boot_mode.watchdog:%d, hw_boot_mode.global:%d, hw_boot_mode.rtc:%d, hw_boot_mode.charger:%d",
        hw_boot_mode.reg, hw_boot_mode.watchdog, hw_boot_mode.global, hw_boot_mode.rtc, hw_boot_mode.charger);

    if (hw_boot_mode.watchdog == 1) {
        TRACE(0, "%s %d, cmu watchdog reset happened!!!", __func__, __LINE__);
        //info.bootTimes ++;
        //exception_flag = 1;

        //hal_hw_bootmode_clear(0x1);
        hw_boot_mode = hal_hw_bootmode_get();
        TRACE(0, "after hal_hw_bootmode_clear,hw_boot_mode.reg:0x%x, hw_boot_mode.watchdog:%d, hw_boot_mode.global:%d, hw_boot_mode.rtc:%d, hw_boot_mode.charger:%d",
            hw_boot_mode.reg, hw_boot_mode.watchdog, hw_boot_mode.global, hw_boot_mode.rtc, hw_boot_mode.charger);
    }

    if (hw_boot_mode.global == 1) {
        //hal_hw_bootmode_clear(0x2);
        hw_boot_mode = hal_hw_bootmode_get();
        TRACE(0, "after hal_hw_bootmode_clear,hw_boot_mode.reg:0x%x, hw_boot_mode.watchdog:%d, hw_boot_mode.global:%d, hw_boot_mode.rtc:%d, hw_boot_mode.charger:%d",
            hw_boot_mode.reg, hw_boot_mode.watchdog, hw_boot_mode.global, hw_boot_mode.rtc, hw_boot_mode.charger);

        sw_boot_mode = hal_sw_bootmode_get();
        TRACE(0, "%s %d, sw_boot_mode:0x%x", __func__, __LINE__, sw_boot_mode);
        if (sw_boot_mode & HAL_SW_BOOTMODE_REBOOT_FROM_CRASH) {
            TRACE(0, "%s %d, crash happened!!!", __func__, __LINE__);
            //hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT_FROM_CRASH);
            //info.bootTimes ++;
            //exception_flag = 1;
        }
    }

    if (info.bootTimes >= EXCEPTION_REBOOT_COUNT_MAX) {
        system_fallback_flag = 1;
        info.bootTimes = 0;
    }

    if (exception_flag == 1) {
        ret = ota_set_bootinfo_to_zoneAB(&info);
        if (ret) {
            TRACE(0, "error %s %d, return: %d", __func__, __LINE__, ret);
            return ERR_RETURN;
        }
    }

    return system_fallback_flag;
}

void OTA_BOOT_SECTION ota_boot(void)
{
    MiscDataInfo ctrl;
    int ret = 0;
    uint32_t num = 0;
    bootinfo_block block = BOOTINFO_INVALID;
#if (defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B))
#if defined(SECURE_BOOT)
    secure_check_zone check_zone = SECURE_CHECK_MAX;
#endif
    link_entry run_link = LINK_MAX;
    link_entry fallback_link = LINK_MAX;
#endif
#ifdef REMAP_SUPPORT
    uint32_t addr = 0, len = 0, offset = 0;
    uint32_t lock;
#endif

    hal_norflash_init(HAL_FLASH_ID_0);
    ret = ota_get_efuse_settings();
    if (ret) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        return;
    }

    //get pub_otp.bin always
    ret = ota_get_security_key();
    if (ret) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        return;
    }

    //get boot info to choose linkA or linkB.
    block = ota_get_valid_bootinfo_block();
    ret = ota_get_bootinfo(&ctrl, block, ota_get_bootinfo_zone_num(block));
    if (ret) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        return;
    }

#ifdef BUILD_BOOT1
    ota_show_bootinfo(NULL, BOOTINFO_ORIGIN, ota_get_bootinfo_zone_num(BOOTINFO_ORIGIN));
    ota_show_bootinfo(NULL, BOOTINFO_BACKUP, ota_get_bootinfo_zone_num(BOOTINFO_BACKUP));

#if defined(SECURE_BOOT)
    //secure boot check always
    if (security_value.otp.security_en) {
        for (num = 0; num < SECURE_CHECK_MAX_TIME; num++) {
            if (ctrl.curbootArea == LINK_BOOT2A) {
                ret = ota_secure_check_zone(SECURE_CHECK_BOOT2A);
            } else if (ctrl.curbootArea == LINK_BOOT2B) {
                ret = ota_secure_check_zone(SECURE_CHECK_BOOT2B);
            }

            if (!ret) {
                break;
            }
        }
    }
#endif

    if (num == SECURE_CHECK_MAX_TIME) {
        TRACE(0, "error %s %d, ota_secure_check_zone %d times fail!", __func__, __LINE__, SECURE_CHECK_MAX_TIME);

        if (ctrl.curbootArea == LINK_BOOT2A) {
            ctrl.curbootArea = LINK_BOOT2B;
        } else if (ctrl.curbootArea == LINK_BOOT2B) {
            ctrl.curbootArea = LINK_BOOT2A;
        }

        ret = ota_set_bootinfo_to_zoneAB(&ctrl);
        if (ret) {
            TRACE(0, "error %s %d, return: %d", __func__, __LINE__, ret);
            return;
        }

        ota_reboot_system();
        return;
    }

#ifdef REMAP_SUPPORT
    if (ctrl.curbootArea == LINK_BOOT2B) {
        addr = FLASH_BASE + (OTA_BOOT2A_CODE_OFFSET);
        len = (OTA_BOOT2B_CODE_OFFSET) - (OTA_BOOT2A_CODE_OFFSET);
        offset = (OTA_BOOT2B_CODE_OFFSET) - (OTA_BOOT2A_CODE_OFFSET);

        // Remap boot
        hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, len);
        hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, len);
        lock = int_lock();
        ret = hal_norflash_config_remap(HAL_FLASH_ID_0, HAL_NORFLASH_REMAP_ID_0, addr, len, offset);
        if (ret != HAL_NORFLASH_OK) {
            int_unlock(lock);
            TRACE(0, "*** ERROR: Failed to enable remap: %d", ret);
            return ;
        }
        ret = hal_norflash_enable_remap(HAL_FLASH_ID_0, HAL_NORFLASH_REMAP_ID_0);
        if (ret) {
            int_unlock(lock);
            TRACE(0, "*** hal_norflash_enable_remap fail: %d", ret);
            return ;
        }
        int_unlock(lock);
        TRACE(0, "boot2b remap boot, offset:0x%x, len:0x%x", offset, len);
    }
#endif

    ota_jump_to_entry(ctrl.curbootArea);
#endif

#if (defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B))
    ota_show_bootinfo(NULL, BOOTINFO_ORIGIN, ota_get_bootinfo_zone_num(BOOTINFO_ORIGIN));
    ota_show_bootinfo(NULL, BOOTINFO_BACKUP, ota_get_bootinfo_zone_num(BOOTINFO_BACKUP));

    if (ctrl.upgMode == UPG_MODE_NORMAL) {
        run_link = LINK_CM33_MAIN;
        fallback_link = LINK_CM33_MINI;
    } else if (ctrl.upgMode == UPG_MODE_OTA) {
        run_link = LINK_CM33_MINI;
        fallback_link = LINK_CM33_MAIN;
    }

    ret = ota_boot2_check_system_exception();
    if (ret == 0) {
#if defined(SECURE_BOOT)
        if (security_value.otp.security_en) {
            if (ctrl.upgMode == UPG_MODE_NORMAL) {
                check_zone = SECURE_CHECK_CM33_MAIN;
            } else if (ctrl.upgMode == UPG_MODE_OTA) {
                check_zone = SECURE_CHECK_CM33_MINI;
            }

            //secure boot check
            for (num = 0; num < SECURE_CHECK_MAX_TIME; num++) {
                ret = ota_secure_check_zone(check_zone);
                if (!ret) {
                    break;
                }
            }
        }
#endif
        if (num < SECURE_CHECK_MAX_TIME) {
#ifdef REMAP_SUPPORT
            if (ctrl.upgMode == UPG_MODE_OTA) {
#ifdef TZ_SUPPORT
                addr = FLASH_BASE + (TZ_A_CODE_OFFSET);
                len = (TZ_B_CODE_OFFSET) - (TZ_A_CODE_OFFSET);
                offset = (TZ_B_CODE_OFFSET) - (TZ_A_CODE_OFFSET);

                // Remap trustzone
                hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, len);
                hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, len);
                lock = int_lock();
                ret = hal_norflash_config_remap(HAL_FLASH_ID_0, HAL_NORFLASH_REMAP_ID_1, addr, len, offset);
                if (ret != HAL_NORFLASH_OK) {
                    int_unlock(lock);
                    TRACE(0, "*** ERROR: Failed to enable remap: %d", ret);
                    return ;
                }
                ret = hal_norflash_enable_remap(HAL_FLASH_ID_0, HAL_NORFLASH_REMAP_ID_1);
                if (ret) {
                    int_unlock(lock);
                    TRACE(0, "*** hal_norflash_enable_remap fail: %d", ret);
                    return ;
                }
                int_unlock(lock);
                TRACE(0, "trustzoneB remap addr:0x%x, offset:0x%x",
                    (FLASH_BASE + TZ_A_CODE_OFFSET), (TZ_B_CODE_OFFSET - TZ_A_CODE_OFFSET));
#endif
                addr = FLASH_BASE + (RTOS_A_CODE_OFFSET);
                len = (RTOS_B_CODE_OFFSET) - (RTOS_A_CODE_OFFSET);
                offset = (RTOS_B_CODE_OFFSET) - (RTOS_A_CODE_OFFSET);
                hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, len);
                hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, len);
                lock = int_lock();
                ret = hal_norflash_config_remap(HAL_FLASH_ID_0, HAL_NORFLASH_REMAP_ID_2, addr, len, offset);
                if (ret != HAL_NORFLASH_OK) {
                    int_unlock(lock);
                    TRACE(0, "*** ERROR: Failed to enable remap: %d", ret);
                    return ;
                }
                ret = hal_norflash_enable_remap(HAL_FLASH_ID_0, HAL_NORFLASH_REMAP_ID_2);
                if (ret) {
                    int_unlock(lock);
                    TRACE(0, "*** hal_norflash_enable_remap fail: %d", ret);
                    return ;
                }
                int_unlock(lock);
                TRACE(0, "rtosB remap addr:0x%x, offset:0x%x",
                    (FLASH_BASE + RTOS_A_CODE_OFFSET), (RTOS_B_CODE_OFFSET - RTOS_A_CODE_OFFSET));
            }
#endif

            ota_jump_to_entry(run_link);
        } else {
            TRACE(0, "error %s %d, ota_secure_check_zone %d times fail!", __func__, __LINE__, SECURE_CHECK_MAX_TIME);
#if defined(SECURE_BOOT)
            //rollback to another
            if (ctrl.upgMode == UPG_MODE_NORMAL) {
                ctrl.upgMode = UPG_MODE_OTA;
            } else if (ctrl.upgMode == UPG_MODE_OTA) {
                ctrl.upgMode = UPG_MODE_NORMAL;
            }
            ret = ota_set_bootinfo_to_zoneAB(&ctrl);
            if (ret) {
                TRACE(0, "error %s %d, return: %d.", __func__, __LINE__, ret);
                return;
            }

            ota_reboot_system();
            return;
#endif
        }
    } else if (ret == 1) {
        ret = ota_boot2_do_fallback(fallback_link);
        ota_reboot_system();
        return;
    } else {
        TRACE(0, "error %s %d, ota_boot2_check_system_exception return %d.", __func__, __LINE__, ret);
    }
#endif
}

#ifdef TRACE_RX_ENABLE
#ifdef DEBUG
#if (DEBUG_PORT == 1)
static enum HAL_UART_ID_T trace_uart = HAL_UART_ID_0;
#elif (DEBUG_PORT == 2)
static enum HAL_UART_ID_T trace_uart = HAL_UART_ID_1;
#elif (DEBUG_PORT == 3)
static enum HAL_UART_ID_T trace_uart = HAL_UART_ID_2;
#else
#error "DEBUG_PORT error"
#endif
#else
static enum HAL_UART_ID_T trace_uart = HAL_UART_ID_QTY;
#endif

#define TRACE_RX_BUFFER_SIZE 1032
__SRAMBSS unsigned char hal_trace_rx_buf[TRACE_RX_BUFFER_SIZE];
struct HAL_DMA_DESC_T dma_desc_rx;

static void console_hal_trace_rx_start(void)
{
    unsigned int desc_cnt = 1;
    union HAL_UART_IRQ_T mask;

    mask.reg = 0;
    mask.BE = 0;
    mask.FE = 0;
    mask.OE = 0;
    mask.PE = 0;
    mask.RT = 1;

    hal_uart_dma_recv_mask(trace_uart, hal_trace_rx_buf, TRACE_RX_BUFFER_SIZE, &dma_desc_rx, &desc_cnt, &mask);
}

static unsigned int console_callback(unsigned char *buf, unsigned int len)
{
    unsigned int num = 0;

#if 0
    TRACE("%s len:%d", __func__, len);

    for (num = 0; num < len; num ++) {
        printf_raw("0x%02x ", *(buf + num));
        if ((num + 1) % 16 == 0) {
            printf_raw("\r\n");
        }
    }
    printf_raw("\r\n");
#endif
    //data process

    return 0;
}

static void console_uart_dma_rx_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    console_callback(hal_trace_rx_buf, xfer_size);
    console_hal_trace_rx_start();
}

int hal_trace_rx_start(void)
{
    struct HAL_UART_CFG_T uart_cfg = {
        .dma_rx = true,
        .dma_tx = true,
        .dma_rx_stop_on_err = false,
    };
    hal_uart_reopen(trace_uart, &uart_cfg);
    hal_uart_irq_set_dma_handler(trace_uart, console_uart_dma_rx_handler, NULL, NULL);
    console_hal_trace_rx_start();

    return 0;
}
#endif

// GDB can set a breakpoint on the main function only if it is
// declared as below, when linking with STD libraries.
int MAIN_ENTRY(int argc, char *argv[])
{
    uint8_t flash_id[HAL_NORFLASH_DEVICE_ID_LEN] = {0};

    hal_audma_open();
    hal_gpdma_open();

#ifdef DEBUG
#if (DEBUG_PORT == 3)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart2();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART2);
#elif (DEBUG_PORT == 2)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#else
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif
#endif

    pmu_open();

#ifdef TRACE_RX_ENABLE
    hal_trace_rx_start();
#endif

#ifdef BUILD_BOOT1
    app_sysfreq_req(APP_SYSFREQ_USER_APP_INIT, APP_SYSFREQ_208M);
#elif defined(BUILD_BOOT2A) || defined(BUILD_BOOT2B)
    app_sysfreq_req(APP_SYSFREQ_USER_APP_INIT, APP_SYSFREQ_390M);
#endif
    TRACE(0, "sys freq calc: %d", hal_sys_timer_calc_cpu_freq(5, 0));

    hal_norflash_get_id(HAL_FLASH_ID_0, flash_id, ARRAY_SIZE(flash_id));
    TRACE(0, "FLASH_ID: %02X-%02X-%02X", flash_id[0], flash_id[1], flash_id[2]);
    //ASSERT(hal_norflash_opened(HAL_FLASH_ID_0), "Failed to init flash: %d", hal_norflash_get_open_state(HAL_FLASH_ID_0));

    ota_boot();

    SAFE_PROGRAM_STOP();
    return ERR_OK;
}

