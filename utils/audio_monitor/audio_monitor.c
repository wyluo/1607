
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
#include "audio_monitor.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"
#define _USER_QTY       (8)
#define _AUDIO_BUF_SIZE (512)
#define _CHECK_USER_INDEX() if (id >= _USER_QTY) { \
                                TRACE(0, "[%s] Invalid id: %d", __func__, id); \
                                return -1; \
                            }
typedef struct {
    const char *name;
    uint32_t mode;
    uint32_t bits;
    uint32_t num;
    uint8_t *buf;
    uint32_t buf_size;
    uint32_t cnt;
    uint32_t interval_cnt;
} user_st_t;
static const char *NULL_STR = "NULL";
static user_st_t g_user_st[_USER_QTY];
static uint8_t g_audio_buf[_AUDIO_BUF_SIZE];
static uint32_t g_audio_buf_used_size = 0;
static uint32_t get_user_index(const char *name)
{
    for (uint32_t i=0; i<_USER_QTY; i++) {
        // TRACE(0, "[%s] [%d] %s vs %s", __func__, i, g_user_st[i].name, name);
        if (strcmp(g_user_st[i].name, name) == 0) {
            return i;
        }
    }
    return _USER_QTY;
}
uint32_t audio_monitor_open(const char *name, audio_monitor_mode_t mode, uint32_t bits, uint32_t num, float frame_ms, float interval_ms)
{
    ASSERT(name != NULL, "[%s] name is NULL", __func__);
    TRACE(0, "[%s] name: %s, mode: %d, info: %d, %d, %d, %d", __func__, name, mode, bits, num,
                                                    (uint32_t)frame_ms, (uint32_t)interval_ms);
    uint32_t id = 0;
    user_st_t *user_st = NULL;
    // Init once
    if (g_user_st[0].name == NULL) {
        for (uint32_t i=0; i<_USER_QTY; i++) {
            g_user_st[i].name = NULL_STR;
            g_user_st[i].buf = NULL;
        }
        memset(g_audio_buf, 0, _AUDIO_BUF_SIZE);
        g_audio_buf_used_size = 0;
    }
    id = get_user_index(name);
    if (id < _USER_QTY) {
        TRACE(0, "[%s] Find history user[%d]: %s", __func__, id, name);
    } else {
        id = get_user_index(NULL_STR);
        if (id < _USER_QTY) {
            TRACE(0, "[%s] Alloc new user[%d]: %s", __func__, id, name);
        } else {
            TRACE(0, "[%s] Can not alloc user: %s. You can increase _USER_QTY", __func__, name);
            return -1;
        }
    }
    _CHECK_USER_INDEX();
    user_st = &g_user_st[id];
    user_st->name = name;
    user_st->mode = mode;
    if (user_st->buf == NULL) {
        ASSERT(bits <= 32, "[%s] bits(%d) is invalid", __func__, bits);
        user_st->bits = bits;
        user_st->num = num;
        user_st->buf = g_audio_buf + g_audio_buf_used_size;
        if (bits == 24) {
            user_st->buf_size = num * sizeof(int32_t);
        } else {
            user_st->buf_size = num * (bits / 8);
        }
        g_audio_buf_used_size += user_st->buf_size;
    }
    user_st->cnt = 0;
    user_st->interval_cnt = (uint32_t)(interval_ms / frame_ms);
    return id;
}
int32_t audio_monitor_close(uint32_t id)
{
    return 0;
}
int32_t audio_monitor_process(uint32_t id, uint8_t *buf, uint32_t len)
{
    _CHECK_USER_INDEX();
    user_st_t *user_st  = &g_user_st[id];
    if (user_st->mode == AUDIO_MONITOR_SAVE) {
        for (uint32_t i=0; i<user_st->buf_size; i++) {
            user_st->buf[i] |= buf[i];
        }
    } else if (user_st->mode == AUDIO_MONITOR_SAVE_TAIL) {
        uint32_t half_size = user_st->buf_size / 2;
        for (uint32_t i=0; i<half_size; i++) {
            user_st->buf[half_size + i] |= buf[len - half_size + i];
        }
    }
    user_st->cnt++;
    if (user_st->cnt >= user_st->interval_cnt) {
        if (user_st->buf_size <= len) {
            if (user_st->mode == AUDIO_MONITOR_SAVE) {
                ;
            } else if (user_st->mode == AUDIO_MONITOR_SAVE_TAIL) {
                memcpy(user_st->buf, buf, user_st->buf_size / 2);
            } else if (user_st->mode == AUDIO_MONITOR_HEAD_TAIL) {
                memcpy(user_st->buf, buf, user_st->buf_size / 2);
                memcpy(user_st->buf + user_st->buf_size / 2, buf + len - user_st->buf_size / 2, user_st->buf_size / 2);
            } else {
                memcpy(user_st->buf, buf, user_st->buf_size);
            }
        } else {
            TRACE(0, "[%s] Warning: buf_size(%d) > len(%d)", __func__, user_st->buf_size, len);
        }
        if (user_st->bits == 8) {
            DUMP8("%02x,", user_st->buf, user_st->num);
        } else if (user_st->bits == 16) {
            DUMP16("%04x,", user_st->buf, user_st->num);
        } else {
            DUMP32("%08x,", user_st->buf, user_st->num);
        }
        if (user_st->mode == AUDIO_MONITOR_SAVE) {
            memset( user_st->buf, 0, user_st->buf_size);
        } else if (user_st->mode == AUDIO_MONITOR_SAVE_TAIL) {
            uint32_t half_size = user_st->buf_size / 2;
            memset( user_st->buf + half_size, 0, half_size);
        }
        user_st->cnt = 0;
    }
    return 0;
}
static void _print_sample(const char *name, uint8_t *curve_str, int32_t val, uint8_t bits)
{
    int pos = 0;
    uint32_t val_abs = ABS(val);
    for (pos=bits - 1; pos>=0; pos--) {
        if (val_abs & (0x01 << pos)) {
            break;
        }
    }
    pos = pos / (bits / 8);
    if (val >= 0 ) {
        pos = 8 + pos;
    } else {
        pos = 8 - pos;
    }
    ASSERT((pos >= 0) && (pos <= 16), "[%s] pos(%d) is invalid", __func__, pos);
    curve_str[pos] = 'X';
    TRACE(0, "[%s] %s", name, curve_str);
    if (pos != 8) {
        curve_str[pos] = '-';
    } else {
        curve_str[pos] = '|';
    }
}
int32_t audio_monitor_print_curve(uint32_t id, uint8_t *buf, uint32_t len)
{
    _CHECK_USER_INDEX();
    user_st_t *user_st  = &g_user_st[id];
    uint8_t curve_str[18];
    memset(curve_str, '-', sizeof(curve_str));
    curve_str[8] = '|';
    curve_str[17] = 0;
    if (user_st->bits == 8) {
        int8_t *_buf = (int8_t *)buf;
        for (uint32_t i=0; i<user_st->num; i++) {
            _print_sample(user_st->name, curve_str, _buf[i], user_st->bits);
        }
    } else if (user_st->bits == 16) {
        int16_t *_buf = (int16_t *)buf;
        for (uint32_t i=0; i<user_st->num; i++) {
            _print_sample(user_st->name, curve_str, _buf[i], user_st->bits);
        }
    } else {
        int32_t *_buf = (int32_t *)buf;
        for (uint32_t i=0; i<user_st->num; i++) {
            _print_sample(user_st->name, curve_str, _buf[i], user_st->bits);
        }
    }
    return 0;
}
