/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "aud_section.h"
#include "hal_trace.h"
#include "app_anc_calib_cfg.h"
#include "string.h"
#include "math.h"
#include "norflash_api.h"
typedef struct {
    audio_section_t section_head;
    struct_anc_cfg anc_cfg;
} AUDIO_SECTION_ANC_CALIB_CFG_T;

typedef struct {
    float  ff_l;
    float  ff_r;
    float  fb_l;
    float  fb_r;
    float  tt_l;
    float  tt_r;
    float  mc_l;
    float  mc_r;
} struct_anc_calib_gain;

typedef struct {
    audio_section_t section_head;
    struct_anc_calib_gain anc_calib_gain;
} AUDIO_SECTION_ANC_CALIB_GAIN_T;

#ifdef ANC_CALIB_WITH_CFG
#define USER_MAGIC_NUMBER       0xBE57
#define USER_VERSION            0x0001
extern uint32_t crc32_c(uint32_t crc, const unsigned char *buf, uint32_t len);
extern uint32_t __aud_start[];

static uint32_t g_anc_calib_crc = 0;
static uint32_t g_anc_calib_len = 0;
static uint32_t g_anc_calib_received = 0;

#define FLASH_SECTOR_SIZE 4096
static uint8_t g_anc_calib_burn_buf[FLASH_SECTOR_SIZE];
static uint32_t g_anc_calib_burn_buf_len = 0;
static uint32_t g_anc_calib_burn_flash_addr = 0;
static int32_t g_anc_calib_finished = false;

extern enum NORFLASH_API_RET_T audio_section_erase(uint32_t start_addr, uint32_t len, bool is_async);
extern enum NORFLASH_API_RET_T audio_section_write(uint32_t start_addr, uint8_t* ptr, uint32_t len, bool is_async);

int app_anc_calib_start(uint32_t total_len)
{
    ASSERT(total_len <= ANC_SECTION_SIZE,
           "[%s] total_len:%d larger than ANC_SECTION_SIZE:%d",
           __func__, total_len, ANC_SECTION_SIZE);

    g_anc_calib_len = total_len;
    g_anc_calib_received = 0;
    g_anc_calib_crc = 0;
    g_anc_calib_finished = false;

    uint32_t addr = (uint32_t)__aud_start;

    int res = audio_section_erase(addr, ANC_SECTION_SIZE, false);
    if (res) {
        return res;
    }

    memset(g_anc_calib_burn_buf, 0x00, FLASH_SECTOR_SIZE);
    g_anc_calib_burn_buf_len = 0;
    g_anc_calib_burn_flash_addr = addr;

    return 0;
}

int app_anc_calib_write(uint32_t offset, uint8_t *data, uint32_t len)
{
    ASSERT(offset == g_anc_calib_received, "[%s] offset mismatch: %u != %u", __func__, offset, g_anc_calib_received);
    g_anc_calib_crc = crc32_c(g_anc_calib_crc, data, len);

    uint32_t written = 0;
    while (written < len) {
        uint32_t space = FLASH_SECTOR_SIZE - g_anc_calib_burn_buf_len;
        uint32_t chunk = (len - written) > space ? space : (len - written);

        memcpy(g_anc_calib_burn_buf + g_anc_calib_burn_buf_len, data + written, chunk);
        g_anc_calib_burn_buf_len += chunk;
        written += chunk;

        if (g_anc_calib_burn_buf_len == FLASH_SECTOR_SIZE) {
            int res = audio_section_write(g_anc_calib_burn_flash_addr, g_anc_calib_burn_buf, FLASH_SECTOR_SIZE, false);
            if (res) {
                return res;
            }
            g_anc_calib_burn_flash_addr += FLASH_SECTOR_SIZE;
            g_anc_calib_burn_buf_len = 0;
            memset(g_anc_calib_burn_buf, 0x00, FLASH_SECTOR_SIZE);
        }
    }

    g_anc_calib_received += len;
    return 0;
}

int app_anc_calib_finish(void)
{
    if (g_anc_calib_finished) {
        return 0;
    }
    g_anc_calib_finished = true;

    uint32_t end_addr = (uint32_t)__aud_start + ANC_SECTION_SIZE;

    // The whole ANC_SECTION (64K) is CRC-checked at boot, so the area after the
    // received data must be padded with 0x00 (not the 0xFF erase state) all the
    // way to the end of the section, otherwise the boot CRC will never match.

    // Flush the last partial sector: keep the received bytes, pad the rest with 0x00.
    if (g_anc_calib_burn_buf_len > 0) {
        memset(g_anc_calib_burn_buf + g_anc_calib_burn_buf_len, 0x00, FLASH_SECTOR_SIZE - g_anc_calib_burn_buf_len);
        int res = audio_section_write(g_anc_calib_burn_flash_addr, g_anc_calib_burn_buf, FLASH_SECTOR_SIZE, false);
        if (res) {
            return res;
        }
        g_anc_calib_burn_flash_addr += FLASH_SECTOR_SIZE;
        g_anc_calib_burn_buf_len = 0;
    }

    // Pad the remaining full sectors up to the end of the section with 0x00.
    memset(g_anc_calib_burn_buf, 0x00, FLASH_SECTOR_SIZE);
    while (g_anc_calib_burn_flash_addr < end_addr) {
        int res = audio_section_write(g_anc_calib_burn_flash_addr, g_anc_calib_burn_buf, FLASH_SECTOR_SIZE, false);
        if (res) {
            return res;
        }
        g_anc_calib_burn_flash_addr += FLASH_SECTOR_SIZE;
    }
    return 0;
}
#endif

#ifdef ANC_CALIB_WITH_GAIN
static int32_t is_stored = false;
static int8_t calib_gain_user_id = -1;
static AUDIO_SECTION_ANC_CALIB_GAIN_T anc_calib_gain_t;
void app_anc_calib_gain_section_init()
{
    audio_section_nv_register();
    if (calib_gain_user_id == -1) {
        calib_gain_user_id = audio_section_register_user(sizeof(AUDIO_SECTION_ANC_CALIB_GAIN_T));
    }
    if (calib_gain_user_id == -1)
    {
        TRACE(0, "[%s] ERROR: res = %d", __func__, calib_gain_user_id);
    }
}

int app_anc_store_calib_gain_to_flash(enum ANC_TYPE_T type, float gain_l, float gain_r)
{
    int res = 0;
    if (is_stored) {
        res = audio_section_load_user_cfg(calib_gain_user_id,
                                      (uint8_t *)&anc_calib_gain_t,
                                      sizeof(AUDIO_SECTION_ANC_CALIB_GAIN_T));
        if (res) {
            TRACE(2, "[%s] ERROR: Failed to load calib gain configuration, res = %d", __func__, res);
            return -1;
        }
    }
    is_stored = true;
    if (type == ANC_FEEDFORWARD) {
        anc_calib_gain_t.anc_calib_gain.ff_l = gain_l;
        anc_calib_gain_t.anc_calib_gain.ff_r = gain_r;
    } else if (type == ANC_FEEDBACK) {
        anc_calib_gain_t.anc_calib_gain.fb_l = gain_l;
        anc_calib_gain_t.anc_calib_gain.fb_r = gain_r;
    } else if (type == ANC_TALKTHRU) {
        anc_calib_gain_t.anc_calib_gain.tt_l = gain_l;
        anc_calib_gain_t.anc_calib_gain.tt_r = gain_r;
    } else if (type == ANC_MUSICCANCLE) {
        anc_calib_gain_t.anc_calib_gain.mc_l = gain_l;
        anc_calib_gain_t.anc_calib_gain.mc_r = gain_r;
    } else {
        ASSERT(0, "[%s] Invalid anc type: %d", __func__, type);
    }

    res = audio_section_store_user_cfg(calib_gain_user_id,
                                       (uint8_t *)&anc_calib_gain_t,
                                       sizeof(AUDIO_SECTION_ANC_CALIB_GAIN_T));
    if (res) {
        TRACE(2, "[%s] ERROR: res = %d", __func__, res);
    }
    return res;
}

int app_anc_load_calib_gain_from_flash(enum ANC_TYPE_T type, float* gain_l, float* gain_r)
{
    int res = 0;
    res = audio_section_load_user_cfg(calib_gain_user_id,
                                      (uint8_t *)&anc_calib_gain_t,
                                      sizeof(AUDIO_SECTION_ANC_CALIB_GAIN_T));
    if (res) {
        TRACE(2, "[%s] ERROR: Failed to load calib gain configuration, res = %d", __func__, res);
        return res;
    }
    if (gain_l != NULL) {
        if (type == ANC_FEEDFORWARD) {
            *gain_l = anc_calib_gain_t.anc_calib_gain.ff_l;
        } else if (type == ANC_FEEDBACK) {
            *gain_l =anc_calib_gain_t.anc_calib_gain.fb_l;
        } else if (type == ANC_TALKTHRU) {
            *gain_l = anc_calib_gain_t.anc_calib_gain.tt_l;
        } else if (type == ANC_MUSICCANCLE) {
            *gain_l = anc_calib_gain_t.anc_calib_gain.mc_l;
        } else{
            ASSERT(0, "[%s] Invalid anc type: %d", __func__, type);
            return -1;
        }
    } else {
        TRACE(0, "[%s] gain_l is NULL", __func__);
    }
    if (gain_r != NULL) {
        if (type == ANC_FEEDFORWARD) {
            *gain_r = anc_calib_gain_t.anc_calib_gain.ff_r;
        } else if (type == ANC_FEEDBACK) {
            *gain_r =anc_calib_gain_t.anc_calib_gain.fb_r;
        } else if (type == ANC_TALKTHRU) {
            *gain_r = anc_calib_gain_t.anc_calib_gain.tt_r;
        } else if (type == ANC_MUSICCANCLE) {
            *gain_r = anc_calib_gain_t.anc_calib_gain.mc_r;
        } else{
            ASSERT(0, "[%s] Invalid anc type: %d", __func__, type);
            return -1;
        }
    } else {
        TRACE(0, "[%s] gain_r is NULL", __func__);
    }
    return res;
}

int app_anc_load_calib_gain_from_flash_q(enum ANC_TYPE_T type, int* gain_l, int* gain_r) {
    float gain_l_db = 0;
    float gain_r_db = 0;
    int res = app_anc_load_calib_gain_from_flash(type, &gain_l_db, &gain_r_db);
    if (res) {
        TRACE(2, "[%s] ERROR: Failed to load calib gain configuration, res = %d", __func__, res);
        return res;
    }
    TRACE(2, "[%s]gain_l_db: %d,gain_r_db: %d", __func__, (int)(gain_l_db*1000), (int)(gain_r_db*1000));
    if (gain_l != NULL) {
        *gain_l = (int)(512.0 * (float)pow(10, gain_l_db / 20.0));
    }
    if (gain_r != NULL) {
        *gain_r = (int)(512.0 * (float)pow(10, gain_r_db / 20.0));
    }
    return res;
}
#endif
