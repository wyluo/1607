/*****************************************************************************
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
 *****************************************************************************/
#ifndef __TINYREC_LIST_H__
#define __TINYREC_LIST_H__

#ifdef __cplusplus
extern "C" {
#endif

struct tinyrec_list {
    struct tinyrec_list *next, *prev;
};

#define TINYREC_INIT_LIST(name) { .next = &name, .prev = &name }
#define TINYREC_DECLARE_LIST(name)            \
    struct tinyrec_list name = TINYREC_INIT_LIST(name)

static inline void tinyrec_list_init(struct tinyrec_list *list)
{
    list->prev = list;
    list->next = list;
}

static inline void tinyrec_list_add_before(struct tinyrec_list *node,
                            struct tinyrec_list *new_node)
{
    new_node->prev = node->prev;
    new_node->next = node;
    new_node->next->prev = new_node;
    new_node->prev->next = new_node;
}

static inline void tinyrec_list_add_after(struct tinyrec_list *node,
                    struct tinyrec_list *new_node)
{
    new_node->prev = node;
    new_node->next = node->next;
    new_node->next->prev = new_node;
    new_node->prev->next = new_node;
}

static inline void tinyrec_list_add_head(struct tinyrec_list *list,
                       struct tinyrec_list *node)
{
    tinyrec_list_add_after(list, node);
}

static inline void tinyrec_list_add_tail(struct tinyrec_list *list,
                       struct tinyrec_list *node)
{
    tinyrec_list_add_before(list, node);
}

static inline int tinyrec_list_is_empty(struct tinyrec_list *list)
{
    return list->next == list;
}

static inline void tinyrec_list_del(struct tinyrec_list *node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->prev = node;
    node->next = node;
}

static inline struct tinyrec_list *tinyrec_list_first(struct tinyrec_list *list)
{
    return tinyrec_list_is_empty(list) ? NULL : list->next;
}

#define tinyrec_list_for_each(list, node)        \
    for ((node) = (list)->next;                  \
         (node) != (list);                       \
         (node) = (node)->next)

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_LIST_H__ */