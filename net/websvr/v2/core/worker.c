#include "worker.h"
#include "defs.h"
#include "debug.h"
#include "conn.h"
#include "http.h"
#include <stdlib.h>
#include "shttpd_string.h"
#include <net.h>
#include <stdio.h>

worker_t* worker_create(void* ctx) {
	worker_t* worker;
	worker = calloc(1, sizeof(*worker));
	CHECK_RET_RETURN(!worker, NULL, "Cannot allocate worker");
	LL_INIT(&worker->connections);
	worker->ctx = ctx;
	ceate_socket_pair(worker->ctl);
	return worker;
}

void worker_destructor(struct llhead *lp) {
	worker_t *worker = LL_ENTRY(lp, struct worker, link);
	free_list(&worker->connections, woker_conn_desctructor);
	close_socket_pair(worker->ctl);
	free(worker);
}

void woker_conn_create(worker_t *worker, void* _ctx, int sock, int is_ssl) {
	shttpd_ctx_t* ctx = (shttpd_ctx_t*)_ctx;
	conn_t* c = conn_create(worker, ctx, sock, ctx->options[OPT_ALIASES]);
	CHECK_RET_RETURN_NULL(!c, "conn_create");
	LL_TAIL(&worker->connections, &c->link);
	worker->num_conns++;
}

void woker_conn_desctructor(struct llhead *lp) {
	struct conn	*c = LL_ENTRY(lp, struct conn, link);
	worker_t* worker = (worker_t*)c->worker;
	int ret = conn_release(c);
	if (ret == 0) { 
		worker->num_conns--; 
	} else {
		if (conn_is_need_destory(c)) {
			woker_conn_desctructor(&c->link);
		}
	}
}

void process_worker_sockets(struct worker *worker, fd_set *read_set, char* alias) {
	struct llhead	*lp, *tmp;
	int	cmd, skt[2], sock = worker->ctl[0];
	struct conn	*c;
	/* Check if new socket is passed to us over the control socket */
	if (FD_ISSET(worker->ctl[0], read_set)) {
		while (recv(sock, (void *) &cmd, sizeof(cmd), 0) == sizeof(cmd)) {
			switch (cmd) {
			case CTL_PASS_SOCKET:
				(void)recv(sock, (void *) &skt, sizeof(skt), 0);
				woker_conn_create(worker, worker->ctx, skt[0], skt[1]);
				break;
			case CTL_WAKEUP:
				(void)recv(sock, (void *) &c, sizeof(c), 0);
				c->loc.flags &= FLAG_SUSPEND;
				break;
			default:
				eprt("ctx %p: ctl cmd %d", worker->ctx, cmd);
				break;
			}
		}
	}

	/* Process all connections */
	LL_FOREACH_SAFE(&worker->connections, lp, tmp) {
		c = LL_ENTRY(lp, struct conn, link);
		int is_local_ready = 0;
		int is_remote_ready = 0;
		if (c->loc.io_class && ((c->loc.flags & FLAG_ALWAYS_READY))) { is_local_ready= 1; }
		if (FD_ISSET(c->rem.chan.sock, read_set)) { is_remote_ready = 1; }
		conn_process_connection(c, alias, is_remote_ready, is_local_ready);
		if (conn_is_need_destory(c)) { woker_conn_desctructor(&c->link); }
	}
}

int worker_add_to_set(const struct worker *worker, int *max_fd, fd_set *read_set, fd_set *write_set) {
	struct llhead *lp;
	struct conn	*c;
	int nowait = 0;

	/* Add control socket */
	add_to_set(worker->ctl[0], read_set, max_fd);
	/* Multiplex streams */
	LL_FOREACH(&worker->connections, lp) {
		c = LL_ENTRY(lp, struct conn, link);
		if (conn_add_to_set(c, max_fd, read_set, write_set)) {
			nowait = 1;
		}
	}
	return (nowait);
}

static void worker_poll(struct worker *worker, int milliseconds, char* alias) {
	fd_set read_set, write_set;
	int	max_fd = -1;
	FD_ZERO(&read_set);
	FD_ZERO(&write_set);
	if (worker_add_to_set(worker, &max_fd, &read_set, &write_set)) { milliseconds = 0; }
	if (do_select(max_fd, &read_set, &write_set, milliseconds) < 0) { return; }
	process_worker_sockets(worker, &read_set, alias);
}

void worker_function(void *param) {
	worker_t *worker = param;
	struct shttpd_ctx *ctx = (struct shttpd_ctx*)worker->ctx;
	while (worker->exit_flag == 0) { worker_poll(worker, 1000 * 10, ctx->options[OPT_ALIASES]); }
	free_list(&worker->connections, woker_conn_desctructor);
	free(worker);
}

int worker_run(worker_t* worker) {
	_beginthread(worker_function, 0, worker);
	return 0;
}

void worker_stop(worker_t* worker) {
	worker->exit_flag = 1;
}
