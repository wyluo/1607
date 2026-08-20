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
#ifndef MTP_STORAGE_LIST_H
#define MTP_STORAGE_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

#include "list.h"
#include "mtp_storage.h"

list_node_t *mtp_list_next(struct mtp_obj_handle_list_t *listinfo);
list_node_t *mtp_list_begin(struct mtp_obj_handle_list_t *listinfo);

bool    mtp_list_append(struct mtp_obj_handle_list_t *listinfo, void *data);
void   *mtp_list_node(struct mtp_obj_handle_list_t *listinfo);
bool    mtp_list_remove(struct mtp_obj_handle_list_t *listinfo, void *data);
void    mtp_list_clear(struct mtp_obj_handle_list_t *listinfo);
void    mtp_list_free(struct mtp_obj_handle_list_t *listinfo);
int32_t mtp_list_length(struct mtp_obj_handle_list_t *listinfo);
void    mtp_list_init();
void   *mtp_list_find(struct mtp_obj_handle_list_t *listinfo, list_cmp_cb cmp, void *ctx);
void    mtp_list_find_child(struct mtp_obj_handle_list_t *listinfo, list_iter_cb callback, void *data);

void mtp_list_new_thread_safe(struct mtp_obj_handle_list_t *listinfo,
                              list_free_cb callback, list_mempool_zmalloc zmalloc, list_mempool_free free);

void mtp_list_new(struct mtp_obj_handle_list_t *listinfo, list_free_cb callback,
                  list_mempool_zmalloc zmalloc, list_mempool_free free);

#ifdef __cplusplus
}
#endif

#endif
