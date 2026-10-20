/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "cmsis.h"
#include "net_system.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"

#define USER_OFFSET(a)                  ((a) - NET_SYSFREQ_USER_APP_0)

static uint8_t sysfreq_bundle[USER_OFFSET(NET_SYSFREQ_USER_MAX)];

static uint8_t top_user_offset;
STATIC_ASSERT(USER_OFFSET(NET_SYSFREQ_USER_MAX) <= (1 << (sizeof(top_user_offset) * 8)), "Too many net sysfreq users");

static uint32_t net_wake_lock_map = 0;

int net_sysfreq_req(enum NET_SYSFREQ_USER_T user, enum HAL_CMU_FREQ_T freq)
{
    int ret = 0;
    uint32_t user_offset;
    enum HAL_CMU_FREQ_T top_freq;
    enum HAL_CMU_FREQ_T cur_freq;
    uint32_t i;
    uint32_t lock;
    bool update = false;

    if (user < NET_SYSFREQ_USER_APP_0 || user >= NET_SYSFREQ_USER_MAX) {
        ASSERT(false, "Bad net_sysfreq_req user: %u (0x%X)", user, user);
        return -1;
    }
    if (freq >= HAL_CMU_FREQ_QTY) {
        ASSERT(false, "Bad net_sysfreq_req freq: %u", freq);
        return -2;
    }

    user_offset = USER_OFFSET(user);

    lock = int_lock();

    top_freq = sysfreq_bundle[top_user_offset];

    sysfreq_bundle[user_offset] = freq;

    if (freq > top_freq) {
        top_freq = freq;
        top_user_offset = user_offset;
        update = true;
    } else if (user_offset == top_user_offset && freq < top_freq) {
        cur_freq = top_freq;
        top_freq = sysfreq_bundle[0];
        top_user_offset = 0;
        for (i = 1; i < ARRAY_SIZE(sysfreq_bundle); i++) {
            if (top_freq < sysfreq_bundle[i]) {
                top_freq = sysfreq_bundle[i];
                top_user_offset = i;
            }
        }
        if (cur_freq != top_freq) {
            update = true;
        }
    }

    if (update) {
        ret = hal_sysfreq_req(HAL_SYSFREQ_USER_APP_NET, top_freq);
    }

    int_unlock(lock);

    return ret;
}

uint32_t net_sysfreq_get(void)
{
    return hal_sysfreq_freq_to_hz(hal_sysfreq_get_hw_freq());
}

int net_bus_wake_lock(uint32_t user)
{
    uint32_t lock;
    bool need_lock = false;

    if (user >= NET_BUS_LOCK_USER_QTY)
        return 1;

    lock = int_lock();
    net_wake_lock_map |= (1 << user);
    need_lock = (net_wake_lock_map == (1 << user)) ? true : false;
    int_unlock(lock);

    if (need_lock)
        hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_NET);

    return 0;
}

int net_bus_wake_unlock(uint32_t user)
{
    uint32_t lock;
    bool need_unlock = false;

    if (user >= NET_BUS_LOCK_USER_QTY)
        return 1;

    lock = int_lock();
    net_wake_lock_map &= ~(1 << user);
    need_unlock = (net_wake_lock_map == 0) ? true : false;
    int_unlock(lock);

    if (need_unlock)
        hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_NET);

    return 0;
}