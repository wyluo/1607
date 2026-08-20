/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __EPLATFORM_LIST_H__
#define __EPLATFORM_LIST_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef struct eplatform_list_node {
    struct eplatform_list_node *next;
    struct eplatform_list_node *prev;
} eplatform_list_node_t;

#ifndef LIST_OFFSETOF
#define LIST_OFFSETOF(type, member) ((unsigned int) &((type *)0)->member)
#endif

#ifndef LIST_CONTAINER_OF
#define LIST_CONTAINER_OF(ptr, type, member) ((type *)( (char *)ptr - LIST_OFFSETOF(type,member) ))
#endif

#define eplatform_list_structure(ptr, type, member) \
    ((type *)((char *)(ptr)-(unsigned long)(&((type *)0)->member)))

#define eplatform_list_iterate(pos, head) \
    for (pos = (head)->next; pos != (head); \
            pos = pos->next)

#define eplatform_list_iterate_prev(pos, head) \
    for (pos = (head)->prev; pos != (head); \
            pos = pos->prev)

#define eplatform_list_iterate_safe(pos, n, head) \
    for (pos = (head)->next, n = pos->next; pos != (head); \
        pos = n, n = pos->next)

#define eplatform_list_iterate_entry(pos, type, head, member)               \
    for (pos = eplatform_list_structure((head)->next, type, member);            \
         &pos->member != (head);                    \
         pos = eplatform_list_structure(pos->member.next, type, member))

#define eplatform_list_iterate_entry_safe(pos, n, type, head, member)           \
    for (pos = eplatform_list_structure((head)->next, type, member),    \
        n = eplatform_list_structure(pos->member.next, type, member);   \
         &pos->member != (head);                    \
         pos = n, n = eplatform_list_structure(n->member.next, type, member))

int eplatform_list_init(eplatform_list_node_t *list);
eplatform_list_node_t *eplatform_list_get_head(eplatform_list_node_t *list);
int eplatform_list_is_node_on(eplatform_list_node_t *list, eplatform_list_node_t *node);
int eplatform_list_is_empty(eplatform_list_node_t *list);
int eplatform_list_add_head(eplatform_list_node_t *list, eplatform_list_node_t *node);
int eplatform_list_add_tail(eplatform_list_node_t *list, eplatform_list_node_t *node);
void eplatform_list_delete(eplatform_list_node_t *node);
int eplatform_list_move_to_head(eplatform_list_node_t *list, eplatform_list_node_t *node);

#ifdef __cplusplus
}
#endif

#endif /* __EPLATFORM_LIST_H__ */
