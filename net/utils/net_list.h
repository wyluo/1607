/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __NET_LIST_H__
#define __NET_LIST_H__

#include "net_defs.h"

/**
 * Doubly-linked list implementation
 */
struct dlist {
    struct dlist *next;
    struct dlist *prev;
};

#define DLIST_DEFINE(name) \
    struct dlist name = { &(name), &(name) }

static inline void dlist_init(struct dlist *list)
{
    list->next = list;
    list->prev = list;
}

static inline void __dlist_add(struct dlist *entry, struct dlist *prev, struct dlist *next)
{
    entry->next = next;
    entry->prev = prev;
    next->prev = entry;
    prev->next = entry;
}

/* Add a new entry to the head of list */
static inline void dlist_add(struct dlist *list, struct dlist *entry)
{
    __dlist_add(entry, list, list->next);
}

/* Add a new entry to the tail of list */
static inline void dlist_add_tail(struct dlist *list, struct dlist *entry)
{
    __dlist_add(entry, list->prev, list);
}

static inline void __dlist_del(struct dlist *entry)
{
    entry->next->prev = entry->prev;
    entry->prev->next = entry->next;
}

/* Delete an entry from list */
static inline void dlist_del(struct dlist *entry)
{
    __dlist_del(entry);
    entry->next = NULL;
    entry->prev = NULL;
}

/* Delete an entry from list and reinitialize it */
static inline void dlist_del_init(struct dlist *entry)
{
    __dlist_del(entry);
    entry->next = entry;
    entry->prev = entry;
}

/* Delete an entry from current list and add to another list's head */
static inline void dlist_move(struct dlist *list, struct dlist *entry)
{
    __dlist_del(entry);
    dlist_add(list, entry);
}

/* Delete an entry from current list and add to another list's tail */
static inline void dlist_move_tail(struct dlist *list, struct dlist *entry)
{
    __dlist_del(entry);
    dlist_add_tail(list, entry);
}

/* Test whether a list is empty */
static inline bool dlist_empty(const struct dlist *list)
{
    return list->next == list;
}

/* Count the number of elements on a list */
static inline unsigned int dlist_len(const struct dlist *list)
{
    struct dlist *entry;
    unsigned int count = 0;
    for (entry = list->next; entry != list; entry = entry->next)
        count++;
    return count;
}

/* Rotate the list to the left */
static inline void dlist_rotate_left(struct dlist *list)
{
    struct dlist *first;

    if (!dlist_empty(list)) {
        first = list->next;
        dlist_move_tail(list, first);
    }
}

static inline void __dlist_splice(const struct dlist *list,
                                  struct dlist *prev,
                                  struct dlist *next)
{
    struct dlist *first = list->next;
    struct dlist *last = list->prev;

    first->prev = prev;
    prev->next = first;
    last->next = next;
    next->prev = last;
}

/* Move an entire list to another list's head */
static inline void dlist_splice(struct dlist *list_join,
                                const struct dlist *list)
{
    if (!dlist_empty(list))
        __dlist_splice(list, list_join, list_join->next);
}

/* Move an entire list to another list's tail */
static inline void dlist_splice_tail(struct dlist *list_join,
                                     const struct dlist *list)
{
    if (!dlist_empty(list))
        __dlist_splice(list, list_join->prev, list_join);
}

/* Move an entire list to another list's head and reinitialize the empty list */
static inline void dlist_splice_init(struct dlist *list_join,
                                     struct dlist *list)
{
    if (!dlist_empty(list)) {
        __dlist_splice(list, list_join, list_join->next);
        dlist_init(list);
    }
}

/* Move an entire list to another list's tail and reinitialize the empty list */
static inline void dlist_splice_tail_init(struct dlist *list_join,
                                          struct dlist *list)
{
    if (!dlist_empty(list)) {
        __dlist_splice(list, list_join->prev, list_join);
        dlist_init(list);
    }
}

#ifndef offsetof
#define offsetof(type, member) ((long) &((type *) 0)->member)
#endif

/* Get the struct a list entry is embedded in */
#define dlist_entry(entry, type, member) \
    ((type *) ((char *) entry - offsetof(type, member)))

/* Get the first element from a list */
#define dlist_first_entry(list, type, member) \
    (dlist_empty((list)) ? NULL : \
     dlist_entry((list)->next, type, member))

/* Get the last element from a list */
#define dlist_last_entry(list, type, member) \
    (dlist_empty((list)) ? NULL : \
     dlist_entry((list)->prev, type, member))

/* Iterate over a list of given type */
#define dlist_for_each_entry(item, list, type, member) \
    for (item = dlist_entry((list)->next, type, member); \
         &item->member != (list); \
         item = dlist_entry(item->member.next, type, member))

/* Iterate over a list of given type, safe against removal of list entry */
#define dlist_for_each_entry_safe(item, n, list, type, member) \
    for (item = dlist_entry((list)->next, type, member), \
            n = dlist_entry(item->member.next, type, member); \
         &item->member != (list); \
         item = n, n = dlist_entry(n->member.next, type, member))

/* Iterate backwards over a list of given type */
#define dlist_for_each_entry_reverse(item, list, type, member) \
    for (item = dlist_entry((list)->prev, type, member); \
         &item->member != (list); \
         item = dlist_entry(item->member.prev, type, member))

/* Iterate backwards over a list of given type, safe against removal of list entry */
#define dlist_for_each_entry_safe_reverse(item, p, list, type, member) \
    for (item = dlist_entry((list)->prev, type, member), \
            p = dlist_entry(item->member.prev, type, member); \
         &item->member != (list); \
         item = p, p = dlist_entry(p->member.prev, type, member))


/**
 * Singly-linked list for Queue operation
 */
/* Struct of a list element header - Must be the first field in the element structure */
struct qlist_hdr {
    struct qlist_hdr *next;
};

/* Struct of a list queue */
struct qlist {
    struct qlist_hdr *head;
    struct qlist_hdr *tail;
    unsigned int qlen;
};

static inline void list_queue_init(struct qlist *list)
{
    list->head = NULL;
    list->tail = NULL;
    list->qlen = 0;
}

/* Test whether a list queue is empty */
static inline bool list_queue_empty(struct qlist *list)
{
    return list->head == NULL;
}

/* Get the length of a list queue */
static inline unsigned int list_queue_len(struct qlist *list)
{
    return list->qlen;
}

/* Get the first element of a list queue */
static inline struct qlist_hdr *list_queue_pick_head(struct qlist *list)
{
    return list->head;
}

/* Get the last element of a list queue */
static inline struct qlist_hdr *list_queue_pick_tail(struct qlist *list)
{
    return list->tail;
}

/* Push a new element to the tail of list queue */
static inline void list_queue_push_back(struct qlist *list,
                                        struct qlist_hdr *list_hdr)
{
    list_hdr->next = NULL;

    if (list->tail)
        list->tail->next = list_hdr;
    else
        list->head = list_hdr;

    list->tail = list_hdr;
    (list->qlen)++;
}

/* Push a new element to the front of list queue */
static inline void list_queue_push_front(struct qlist *list,
                                         struct qlist_hdr *list_hdr)
{
    list_hdr->next = list->head;
    list->head = list_hdr;

    if (list->tail == NULL)
        list->tail = list_hdr;
    (list->qlen)++;
}

/* Append a new element to a specified old one on the list queue */
static inline void list_queue_append(struct qlist *list,
                                     struct qlist_hdr *list_hdr_old,
                                     struct qlist_hdr *list_hdr_new)
{
    list_hdr_new->next = list_hdr_old->next;
    list_hdr_old->next = list_hdr_new;

    if (list->tail == list_hdr_old)
        list->tail = list_hdr_new;
    (list->qlen)++;
}


/* Pop the first element from list queue */
static inline struct qlist_hdr *list_queue_pop_front(struct qlist *list)
{
    struct qlist_hdr *first;

    first = list->head;
    if (first) {
        list->head = list->head->next;
        if (list->tail == first)
            list->tail = NULL;
        first->next = NULL;
        (list->qlen)--;
    }

    return first;
}

/* Remove a specified element from list queue */
static inline bool list_queue_remove(struct qlist *list,
                                     struct qlist_hdr *list_hdr)
{
    struct qlist_hdr *elt;

    if (list_queue_empty(list))
        return false;

    if (list->head == list_hdr) {
        /* Extract first element */
        list->head = list->head->next;
        if (list->tail == list_hdr)
            list->tail = NULL;
        list_hdr->next = NULL;
        (list->qlen)--;
        return true;
    }

    /* Look for the element in list queue */
    elt = list->head;
    while ((elt->next != NULL) && (elt->next != list_hdr)) {
        elt = elt->next;
    }

    if (elt->next != NULL) {
        if (list->tail == list_hdr)
            list->tail = elt;
        /* Extract the element from list queue */
        elt->next = list_hdr->next;
        list_hdr->next = NULL;
        (list->qlen)--;
        return true;
    }

    return false;
}

/* Concatenate src list queue to the tail of dst */
static inline void list_queue_concat(struct qlist *dst_list,
                                     struct qlist *src_list)
{
    if (!list_queue_empty(src_list)) {
        if (dst_list->tail)
            dst_list->tail->next = src_list->head;
        else
            dst_list->head = src_list->head;
        dst_list->tail = src_list->tail;
        dst_list->qlen += src_list->qlen;
        list_queue_init(src_list);
    }
}

/* Concatenate src list queue to the head of dst */
static inline void list_queue_concat_head(struct qlist *dst_list,
                                          struct qlist *src_list)
{
    if (!list_queue_empty(src_list)) {
        src_list->tail->next = dst_list->head;
        dst_list->head = src_list->head;
        if (dst_list->tail == NULL)
            dst_list->tail = src_list->tail;
        dst_list->qlen += src_list->qlen;
        list_queue_init(src_list);
    }
}

/* Move certain number of elements from src list queue to the tail of dst */
static inline void list_queue_extract(struct qlist *dst_list,
                                      struct qlist *src_list,
                                      int nb_elt)
{
    int i;
    struct qlist_hdr *first, *last, *elt;

    if (nb_elt <= 0)
        return;

    /* At most extract all elements on src list */
    if ((unsigned int)nb_elt >= src_list->qlen)
        return list_queue_concat(dst_list, src_list);

    first = elt = src_list->head;
    for (i = 0; i < nb_elt; i++) {
        last = elt;
        elt = elt->next;
    }

    /* Unlink the front nb_elt from src list */
    src_list->qlen -= nb_elt;
    src_list->head = elt;
    if (src_list->tail == last)
        src_list->tail = NULL;

    /* Append them at end of dst list */
    dst_list->qlen += nb_elt;
    if (dst_list->tail)
        dst_list->tail->next = first;
    else
        dst_list->head = first;
    dst_list->tail = last;
    last->next = NULL;
}

/* Move all elements from src list queue to an empty dst */
static inline void list_queue_move_all(struct qlist *dst_list,
                                       struct qlist *src_list)
{
    *dst_list = *src_list;
    list_queue_init(src_list);
}

/* Get the struct a list entry is embedded in */
#define list_queue_entry(entry, type, member) \
    ((type *) ((char *) entry - offsetof(type, member)))


/* Iterate over a list queue */
#define list_queue_walk(list, item) \
    for (item = list->head; \
         item != NULL; \
         item = item->next)

/* Iterate over a list queue, safe against removal of list entry */
#define list_queue_walk_safe(list, item, n) \
    for (item = list->head, \
            n = item ? item->next : NULL; \
         item != NULL; \
         item = n, n = item ? item->next : NULL)

/* Iterate over a list queue from item */
#define list_queue_walk_from(list, item) \
    for (; item != NULL; \
         item = item->next)

/* Iterate over a list queue from item, safe against removal of list entry */
#define list_queue_walk_from_safe(list, item, n) \
    for (n = item ? item->next : NULL; \
         item != NULL; \
         item = n, n = item ? item->next : NULL)

#endif /* __NET_LIST_H__ */
