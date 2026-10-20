#include "llist.h"

void free_list(struct llhead *head, void (*dtor)(struct llhead *)) {
	struct llhead *lp;
    struct llhead *tmp;
	LL_FOREACH_SAFE(head, lp, tmp) {
		LL_DEL(lp);
		dtor(lp);
	}
}

int list_count(struct llhead* head) {
	int count = 0;
	struct llhead *lp;
	LL_FOREACH(head, lp) { count++; }
	return count;
}