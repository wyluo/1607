/***************************************************************************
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
 ***************************************************************************/
#include "list.h"
#include "mtp_storage.h"

list_node_t *mtp_list_begin(struct mtp_obj_handle_list_t *listinfo)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    list_node_t *node = list_begin(listinfo->list);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
    return node;
}

void *mtp_list_node(struct mtp_obj_handle_list_t *listinfo)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    void *data = list_node_data(listinfo->node);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
    return data;
}

list_node_t *mtp_list_next(struct mtp_obj_handle_list_t *listinfo)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    list_node_t *next = list_next(listinfo->node);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
    return next;
}

bool mtp_list_remove(struct mtp_obj_handle_list_t *listinfo, void *data)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    bool nRet = list_remove(listinfo->list, data);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
    return nRet;
}

bool mtp_list_append(struct mtp_obj_handle_list_t *listinfo, void *data)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    bool nRet = list_append(listinfo->list, data);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
    return nRet;
}

void mtp_list_clear(struct mtp_obj_handle_list_t *listinfo)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    list_clear(listinfo->list);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
}

void mtp_list_free(struct mtp_obj_handle_list_t *listinfo)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    list_free(listinfo->list);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
}

int32_t mtp_list_length(struct mtp_obj_handle_list_t *listinfo)
{
    int32_t len;
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    len = list_length(listinfo->list);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
    return len;
}

void *mtp_list_find(struct mtp_obj_handle_list_t *listinfo, list_cmp_cb cmp, void *ctx)
{
    void *dst = NULL;
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    dst = list_find(listinfo->list, cmp, ctx);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
    return dst;
}

void mtp_list_find_child(struct mtp_obj_handle_list_t *listinfo, list_iter_cb callback, void *data)
{
    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    list_foreach(listinfo->list, callback, data);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
}

void mtp_list_new_thread_safe(struct mtp_obj_handle_list_t *listinfo,
                              list_free_cb callback, list_mempool_zmalloc zmalloc, list_mempool_free free)
{
    if (NULL == listinfo->mutex) {
        listinfo->mutex = mtp_storage_lmutx_ret();
        if (listinfo->mutex == NULL) {
            listinfo->mutex = MTP_LOCK_INIT();
            mtp_storage_lmutx_set(listinfo->mutex);
        }
    }

    MTP_LOCK(listinfo->mutex_enabled, listinfo->mutex);
    listinfo->list = list_new(callback, zmalloc, free);
    MTP_UNLOCK(listinfo->mutex_enabled, listinfo->mutex);
}

void mtp_list_new(struct mtp_obj_handle_list_t *listinfo, list_free_cb callback,
                  list_mempool_zmalloc zmalloc, list_mempool_free free)
{
    listinfo->list = list_new(callback, zmalloc, free);
}

void mtp_list_destroy(struct mtp_obj_handle_list_t *listinfo)
{
    mtp_list_free(listinfo);
}

void mtp_list_init()
{
    return;
}

