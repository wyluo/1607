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
#ifdef NOAPP

#include "plat_types.h"
#include "cmsis.h"
#include "cp_subsys1.h"
#include "cp_subsys1_msg.h"
#include "cp_subsys1_msg_test.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_trace.h"
#include "string.h"

SYNC_FLAGS_LOC
static struct CP_SUBSYS1_MSG_T cp_msg[10];
static bool cp_msg_used[ARRAY_SIZE(cp_msg)];

int cp_subsys1_msg_send(unsigned short id, unsigned short reply, const void *data, unsigned int len)
{
    uint32_t lock;
    int i;
    int ret;

    lock = int_lock();
    for (i = 0; i < ARRAY_SIZE(cp_msg); i++) {
        if (!cp_msg_used[i]) {
            break;
        }
    }
    ASSERT(i < ARRAY_SIZE(cp_msg), "%s: Failed to find empty cp_msg index", __func__);
    cp_msg_used[i] = true;
    int_unlock(lock);

    memset(&cp_msg[i], 0, sizeof(cp_msg[i]));
    cp_msg[i].hdr.id = id;
    cp_msg[i].hdr.reply = !!reply;
    cp_msg[i].seq = i;
    cp_msg[i].param[0] = len ? (uint32_t)ADDR_CPU_TO_DEV(data) : (uint32_t)data;
    cp_msg[i].param[1] = len;

    ret = cp_subsys1_send(&cp_msg[i], sizeof(cp_msg[i]));
    if (ret) {
        cp_msg_used[i] = false;
    }

    return ret;
}

void cp_subsys1_msg_release(const void *data, unsigned int len)
{
    const struct CP_SUBSYS1_MSG_T *msg = (const struct CP_SUBSYS1_MSG_T *)data;
    int i;

    if (&cp_msg[0] <= msg && msg < &cp_msg[ARRAY_SIZE(cp_msg)]) {
        for (i = 0; i < ARRAY_SIZE(cp_msg); i++) {
            if (msg == &cp_msg[i]) {
                break;
            }
        }
        ASSERT(i < ARRAY_SIZE(cp_msg), "%s: Failed to find cp_msg index: msg=%p", __func__, msg);
        ASSERT(i == msg->seq, "%s: Bad msg seq %u (expecting %u)", __func__, msg->seq, i);
        cp_msg_used[i] = false;
    }
}

int cp_subsys1_msg_test_send(const void *data, unsigned int len)
{
    return cp_subsys1_msg_send(CP_SUBSYS1_MSG_ID_TEST, 0, data, len);
}

int cp_subsys1_get_msg_test_data(const void *data, unsigned int len, const void **payload, unsigned int *payload_len)
{
    const struct CP_SUBSYS1_MSG_T *msg = (const struct CP_SUBSYS1_MSG_T *)data;
    int ret = 1;

    if (len == sizeof(*msg) && msg->hdr.id == CP_SUBSYS1_MSG_ID_TEST && !msg->hdr.reply) {
        *payload_len = msg->param[1];
        *payload = (const void *)(*payload_len ? ADDR_DEV_TO_CPU(msg->param[0]) : msg->param[0]);
        ret = 0;
    } else {
        *payload = NULL;
        *payload_len = 0;
    }
    return ret;
}

#endif
