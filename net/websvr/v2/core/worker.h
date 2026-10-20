#ifndef _WORKER_H
#define _WORKER_H

#include "conn.h"
#include "llist.h"

struct worker {
	struct llhead link;
	int	num_conns;	/* Num of active connections 	*/
	int	exit_flag;	/* Ditto - exit flag		*/
	int	ctl[2];		/* Control socket pair		*/
	void *ctx;		/* Context reference		*/
	struct llhead connections;	/* List of connections		*/
} ;
typedef struct worker worker_t;

worker_t* worker_create(void* ctx);
void woker_conn_create(worker_t *worker, void* ctx, int sock, int is_ssl);

void woker_conn_desctructor(struct llhead *lp);
void worker_destructor(struct llhead *lp);
void process_worker_sockets(struct worker *worker, fd_set *read_set, char* alias);
int worker_add_to_set(const struct worker *worker, int *max_fd, fd_set *read_set, fd_set *write_set);
void worker_function(void *param);

void worker_stop(worker_t* worker);
int worker_run(worker_t* worker);

#endif // _WORKER_H