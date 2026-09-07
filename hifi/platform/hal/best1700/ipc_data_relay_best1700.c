/***************************************************************************
 *
 * Copyright 2022-2025 BES.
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
#include CHIP_SPECIFIC_HDR(ipc_data_relay)

#include "cmsis.h"
#include "hal_trace.h"
#include "string.h"

#define RELAY_ITEM_MAGIC                    0x55AAEE22

struct RELAY_ITEM_HDR_T {
    uint32_t magic;
    uint32_t src;
    uint32_t len;
    uint32_t next_pos;
};

static const char *log_title = "IpcDataRelay";

const void * ipc_data_relay_convert(struct IPC_DATA_RELAY_CFG_T *cfg, const void *data, uint32_t len, int to_src)
{
    uint8_t *buf;
    uint32_t buf_len;
    uint32_t rpos;
    uint32_t wpos;
    uint32_t last_wpos;
    uint32_t aligned_len;
    uint32_t free_len;
    uint32_t lock;
    struct RELAY_ITEM_HDR_T *hdr;
    void *res_data = NULL;

    if (!data || !len) {
        return data;
    }

    buf = cfg->buf;
    buf_len = cfg->len;
    aligned_len = sizeof(struct RELAY_ITEM_HDR_T) + ALIGN(len, 0x10);

    lock = int_lock();

    rpos = cfg->rpos;
    wpos = cfg->wpos;
    last_wpos = cfg->last_wpos;

    if (rpos >= buf_len || wpos >= buf_len || last_wpos >= buf_len) {
        TR_INFO(0, "%s: Bad rpos=%u wpos=%u last_wpos=%u buf_len=%u", log_title, rpos, wpos, last_wpos, buf_len);
        goto _exit;
    }

    if (to_src) {
        // Convert data pointer to the relay source pointer
        if (rpos == wpos) {
            TR_INFO(0, "%s: Relay buf empty", log_title);
            goto _exit;
        }
        if (rpos + sizeof(struct RELAY_ITEM_HDR_T) >= buf_len) {
            TR_INFO(0, "%s: Bad rpos=%u buf_len=%u", log_title, rpos, buf_len);
            goto _exit;
        }
        if (wpos > rpos && rpos + sizeof(struct RELAY_ITEM_HDR_T) >= wpos) {
            TR_INFO(0, "%s: Bad rpos=%u wpos=%u", log_title, rpos, wpos);
            goto _exit;
        }
        hdr = (struct RELAY_ITEM_HDR_T *)&buf[rpos];
        if (data != (const void *)(hdr + 1)) {
            TR_INFO(0, "%s: Bad data=%p (expecting %p)", log_title, data, hdr + 1);
            goto _exit;
        }
        if (hdr->magic != RELAY_ITEM_MAGIC) {
            TR_INFO(0, "%s: Bad hdr magic: hdr=%p magic=0x%08X (expecting 0x%08X)", log_title, hdr, hdr->magic, RELAY_ITEM_MAGIC);
            goto _exit;
        }
        if (rpos + hdr->len > buf_len) {
            TR_INFO(0, "%s: Bad rpos=%u hdr->len=%u buf_len=%u", log_title, rpos, hdr->len, buf_len);
            goto _exit;
        }
        if (wpos > rpos && rpos + hdr->len > wpos) {
            TR_INFO(0, "%s: Bad rpos=%u hdr->len=%u wpos=%u", log_title, rpos, hdr->len, wpos);
            goto _exit;
        }
        if (rpos <= hdr->next_pos && hdr->next_pos < rpos + hdr->len) {
            TR_INFO(0, "%s: Bad rpos=%u hdr->len=%u hdr->next_pos=%u", log_title, rpos, hdr->len, hdr->next_pos);
            goto _exit;
        }

        res_data = (void *)hdr->src;
        rpos = hdr->next_pos;
        if (rpos == wpos) {
            // Reset relay buffer positions
#if defined(IPC_DATA_RELAY_DEBUG) && (IPC_DATA_RELAY_DEBUG >= 1)
            TR_INFO(0, "%s: rpos=%u same as wpos, reset", log_title, rpos);
#endif
            cfg->rpos = 0;
            cfg->wpos = 0;
            cfg->last_wpos = 0;
        } else {
            cfg->rpos = rpos;
        }
    } else {
        // Copy data to the relay buffer
        if (wpos >= rpos) {
            free_len = buf_len - wpos;
            if (rpos == 0) {
                free_len--;
            } else if (aligned_len > free_len) {
                free_len = rpos - 1;
                wpos = 0;
            }
        } else {
            free_len = rpos - wpos - 1;
        }

        if (aligned_len > free_len) {
            goto _exit;
        }

        if (wpos == 0 && last_wpos) {
            // wpos just wrap buffer end
#if defined(IPC_DATA_RELAY_DEBUG) && (IPC_DATA_RELAY_DEBUG >= 1)
            TR_INFO(0, "%s: wpos wraps from %u to 0, last_wpos=%u", log_title, cfg->wpos, last_wpos);
#endif
            hdr = (struct RELAY_ITEM_HDR_T *)&buf[last_wpos];
            hdr->next_pos = wpos;
        }

        hdr = (struct RELAY_ITEM_HDR_T *)&buf[wpos];
        hdr->magic = RELAY_ITEM_MAGIC;
        hdr->src = (uint32_t)data;
        hdr->len = aligned_len;
        res_data = (void *)(hdr + 1);
        memcpy(res_data, data, len);

        last_wpos = wpos;
        wpos += aligned_len;
        if (wpos >= buf_len) {
            wpos = 0;
        }
        hdr->next_pos = wpos;

        cfg->wpos = wpos;
        cfg->last_wpos = last_wpos;
    }

_exit:
    int_unlock(lock);

#if defined(IPC_DATA_RELAY_DEBUG) && (IPC_DATA_RELAY_DEBUG >= 2)
    TR_INFO(0, "%s:%s: (%p, %p, %u) rpos=%u wpos=%u last_wpos=%u",
        log_title, to_src ? "OUT" : " IN", data, res_data, len, cfg->rpos, cfg->wpos, cfg->last_wpos);
#endif

    return res_data;
}
