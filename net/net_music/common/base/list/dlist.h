#ifndef _DLIST_H_
#define _DLIST_H_

typedef struct dlist_head dlist_t;
struct dlist_head { struct dlist_head * next; struct dlist_head * prev; };
/* List */
#define DLIST_HEAD_INIT(e)          {&(e),&(e)}
#define DLIST_HEAD(name)            dlist_t name = {&(name),&(name)}
#define INIT_DLIST_HEAD(e)          do { (e)->next = (e)->prev = (e); } while (0)

#define dlist_first(e)              ((e)->next)
#define dlist_last(e)               ((e)->prev)
#define dlist_for_each(pos, head) \
    for (pos = (head)->next; !dlist_is_head(pos, (head)); pos = pos->next)

/* Entry */
#define dlist_entry(e, t, m)        ((t *)((char *)(e)-(unsigned long)(&((t *)0)->m)))
#define dlist_first_entry(e, t, m)  dlist_entry((e)->next, t, m)
#define dlist_last_entry(e, t, m)   dlist_entry((e)->prev, t, m)
#define dlist_entry_is_head(pos, head, member)                      \
    (&pos->member == (head))

#define dlist_next_entry(pos, member) \
    dlist_entry((pos)->member.next, typeof(*(pos)), member)

#define dlist_for_each_entry(pos, head, member)                     \
    for (pos = dlist_first_entry(head, typeof(*pos), member);       \
         !dlist_entry_is_head(pos, head, member);                   \
         pos = dlist_next_entry(pos, member))

int dlist_empty(struct dlist_head * head);
void dlist_add(dlist_t * entry, dlist_t * head);
void dlist_add_tail(dlist_t * entry, dlist_t * head);
void dlist_del(dlist_t * entry);
int dlist_is_head(dlist_t *entry, dlist_t *head);

#endif // _DLIST_H_
