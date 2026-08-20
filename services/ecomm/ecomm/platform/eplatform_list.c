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

#include <stdio.h>
#include <stdlib.h>
#include "eplatform_list.h"

static void __eplatform_list_delete(eplatform_list_node_t *prev, eplatform_list_node_t *next)
{
    next->prev = prev;
    prev->next = next;
}

static void __eplatform_list_add(eplatform_list_node_t *node, eplatform_list_node_t *prev, eplatform_list_node_t *next)
{
    next->prev = node;
    node->next  = next;
    node->prev  = prev;
    prev->next = node;
}

int eplatform_list_add_head(eplatform_list_node_t *list, eplatform_list_node_t *node)
{
    if (eplatform_list_is_node_on(list, node)) {
        return -1;
    }
    __eplatform_list_add(node, list, list->next);
    return 0;
}

int eplatform_list_add_tail(eplatform_list_node_t *list, eplatform_list_node_t *node)
{
    if (eplatform_list_is_node_on(list, node)) {
        return -1;
    }
    __eplatform_list_add(node, list->prev, list);
    return 0;
}

void eplatform_list_delete(eplatform_list_node_t *node)
{
    __eplatform_list_delete(node->prev, node->next);
    node->next = (void *)NULL;
    node->prev = (void *)NULL;
}

int eplatform_list_init(eplatform_list_node_t *list)
{
    list->next = list->prev = list;
    return 0;
}

eplatform_list_node_t *eplatform_list_get_head(eplatform_list_node_t *list)
{
    eplatform_list_node_t *node = NULL;
    node = list->next;
    if (node == list)
        node = NULL;

    return node;
}

int eplatform_list_move_to_head(eplatform_list_node_t *list, eplatform_list_node_t *node)
{
    __eplatform_list_delete(list->prev, list->next);
    return eplatform_list_add_head(list, node);
}

int eplatform_list_is_node_on(eplatform_list_node_t *list, eplatform_list_node_t *node)
{
    int ret = 0;
    eplatform_list_node_t *n = NULL;
    eplatform_list_iterate(n, list) {
        if (n == NULL) {
            break;
        }
        if (n == node) {
            ret = 1;
            break;
        }
    }

    return ret;
}

int eplatform_list_is_empty(eplatform_list_node_t *list)
{
    return list->next == list;
}
