/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "plat_addr_map.h"

#if defined(HSU_BASE)
#include "hal_sha1.h"
#include "reg_sha1.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include <string.h>
#include "system_utils.h"

#ifdef RTOS
#include "cmsis_os.h"
#endif

#define HAL_SHA1_KEY_MAX_LEN    64
#define HAL_SHA1_MSG_MAX_LEN    64
#define HAL_SHA1_MAC_LEN        20

#define HW_READ_REG(a) *(volatile uint32_t *)(a)
#define HW_WRITE_REG(a,v) *(volatile uint32_t *)(a) = v

static struct SHA1_T * const hmac_sha1 = (struct SHA1_T *)HSU_BASE;

struct hmac_sha1_buf_t {
    u8 buf[HAL_SHA1_MSG_MAX_LEN];
} hmac_sha1_buf;

static inline bool hmac_sha1_status_get(void)
{
    return !!(hmac_sha1->STAT_ADDR & SHA1_CAL_DONE_STATE);
}

static inline void hmac_sha1_trigger_set(void)
{
    hmac_sha1->STAT_ADDR |= SHA1_CFG_START_TRIGGER;
}

static inline void hmac_sha1_wait_done(bool irq)
{
    while (!hmac_sha1_status_get()) {}
}

static void content_set(u32 *dest, const u8 *src, size_t len)
{
    size_t words = len / 4;
    size_t remainder = len % 4;

    for (size_t i = 0; i < words; i++) {
        uint32_t word = ((uint32_t)src[0]) |
                       ((uint32_t)src[1] << 8) |
                       ((uint32_t)src[2] << 16) |
                       ((uint32_t)src[3] << 24);
        dest[i] = word;
        src += 4;
    }

    if (remainder > 0) {
        uint32_t last_word = 0;
        for (size_t i = 0; i < remainder; i++) {
            last_word |= ((uint32_t)src[i] << (i * 8));
        }
        dest[words] = last_word;
    }
}

static void hmac_sha1_key_set(const u8 *key_addr, size_t key_len)
{
    if (key_len > HAL_SHA1_KEY_MAX_LEN) {
        TRACE(0, "key_len %d is over \n", key_len);
        return;
    }
    memset((void *)hmac_sha1->KEY, 0x0, HAL_SHA1_KEY_MAX_LEN);
    hmac_sha1->LENGTH_ADDR = (hmac_sha1->LENGTH_ADDR & ~SHA1_KEY_LENGTH_MASK) | SHA1_KEY_LENGTH(key_len);
    content_set((u32 *)hmac_sha1->KEY, key_addr, key_len);
}

static void hmac_sha1_msg_set(const u8 *msg_addr, size_t msg_len)
{
    if (msg_len > HAL_SHA1_MSG_MAX_LEN) {
        TRACE(0, "msg_len %d is over \n", msg_len);
        return;
    }
    memset((void *)hmac_sha1->MSG_ADDR, 0x0, HAL_SHA1_MSG_MAX_LEN);
    hmac_sha1->LENGTH_ADDR = (hmac_sha1->LENGTH_ADDR & ~SHA1_MSG_LENGTH_MASK) | SHA1_MSG_LENGTH(msg_len);
    content_set((u32 *)hmac_sha1->MSG_ADDR, msg_addr, msg_len);
}

static void hmac_sha1_iterations_times_set(size_t iterations)
{
    hmac_sha1->LENGTH_ADDR = (hmac_sha1->LENGTH_ADDR & ~SHA1_ITERATION_TIMES_MASK) | SHA1_ITERATION_TIMES(iterations);
}

static inline void hmac_sha1_status_clear_set(void)
{
    hmac_sha1->STAT_CLR_ADDR |= SHA1_CFG_DONE_CLR;
}

static inline void hmac_sha1_status_mask_set(void)
{
    hmac_sha1->STAT_MASK_ADDR |= SHA1_CFG_DONE_MASK;
}

static inline void hmac_sha1_status_mask_clear(void)
{
    hmac_sha1->STAT_MASK_ADDR &= ~SHA1_CFG_DONE_MASK;
}

static void hmac_sha1_tab_get(u8 *sha, size_t len)
{
    memcpy((void *)sha, (void *)&hmac_sha1->SHA, len);
}

static inline void hal_hmac_sha1_irq_enable(void)
{
    hmac_sha1_status_mask_set();
}

static inline void hal_hmac_sha1_irq_disable(void)
{
    hmac_sha1_status_mask_clear();
}

static int hal_hmac_sha1_inited = 0;

void hal_hmac_sha1_open(void)
{
    if (hal_hmac_sha1_inited)
        return;
    hal_hmac_sha1_inited = 1;
    hal_cmu_hsu_clock_enable();
    hal_hmac_sha1_irq_enable();
    TRACE(0, "%s %d", __func__, __LINE__);
}

void hal_hmac_sha1_close(void)
{
    hal_hmac_sha1_irq_disable();
    hal_cmu_hsu_clock_disable();
    hal_hmac_sha1_inited = 0;
}

static int hal_hmac_sha1_vector(int iterations, const u8 *key, size_t key_len,
                                size_t num_elem, const u8 *addr[], const size_t *len,
                                size_t mac_size, u8 *mac)
{
    int i, length = 0;

    if (key_len > HAL_SHA1_KEY_MAX_LEN) {
        TRACE(0, "key_len %d is over \n", key_len);
        return -1;
    }

    if (num_elem == 0) {
        TRACE(0, "num_elem is 0\n");
        return -1;
    }

    length = 0;
    for (i = 0; i < num_elem; i++) {
        if (len[i] > HAL_SHA1_MSG_MAX_LEN - length) {
            TRACE(0, "Message length exceeds buffer size\n");
            return -1;
        }
        memcpy((void *)&hmac_sha1_buf.buf[length], addr[i], len[i]);
        length += len[i];
    }

    hmac_sha1_status_clear_set();
    hmac_sha1_key_set(key, key_len);
    hmac_sha1_msg_set(hmac_sha1_buf.buf, length);
    hmac_sha1_iterations_times_set(iterations);
    hmac_sha1_trigger_set();
    hmac_sha1_wait_done(false);
    hmac_sha1_tab_get(mac, mac_size);
    return 0;
}

int hal_pbkdf2_sha1_f(const char *passphrase, const u8 *ssid,
                      size_t ssid_len, int iterations, size_t count,
                      u8 *digest)
{
    unsigned char count_buf[4];
    const u8 *addr[2];
    size_t len[2];
    size_t passphrase_len = strlen(passphrase);

    if (passphrase_len == 0 || ssid_len == 0) {
        TRACE(0, "Empty passphrase or SSID\n");
        return -1;
    }

    addr[0] = ssid;
    len[0] = ssid_len;
    addr[1] = count_buf;
    len[1] = 4;

    count_buf[0] = (count >> 24) & 0xff;
    count_buf[1] = (count >> 16) & 0xff;
    count_buf[2] = (count >> 8) & 0xff;
    count_buf[3] = count & 0xff;

    hal_hmac_sha1_open();
    return hal_hmac_sha1_vector(iterations, (const u8 *)passphrase, passphrase_len, 2,
                        addr, len, HAL_SHA1_MAC_LEN, digest);
}
#endif
