#ifndef _CONN_H
#define _CONN_H

#include "defs.h"
#include "llist.h"
#include "net.h"

#include "common.h"
#include "io_stream.h"

struct conn {
	struct llhead	link;		/* Connections chain		*/
	void* worker;	/* Worker this conn belongs to	*/
	void *ctx;		/* Context this conn belongs to */
	struct usa	sa;		/* Remote socket address	*/
	time_t birth_time;	/* Creation time		*/
	time_t expire_time;	/* Expiration time		*/

	int	loc_port;	/* Local port			*/
	int	status;		/* Reply status code		*/
	int	method;		/* Request method		*/
	char *uri;		/* Decoded URI			*/
	unsigned long major_version;	/* Major HTTP version number    */
	unsigned long minor_version;	/* Minor HTTP version number    */
	char *request;	/* Request line			*/
	char *headers;	/* Request headers		*/
	char *query;		/* QUERY_STRING part of the URI	*/
	char *path_info;	/* PATH_INFO thing		*/
	struct vec mime_type;	/* Mime type			*/

	struct headers	ch;		/* Parsed client headers	*/

	struct stream	loc;		/* Local stream			*/
	struct stream	rem;		/* Remote stream		*/

	char* alias;
};
typedef struct conn conn_t;


conn_t* conn_create(void* worker, void* ctx, int sock, char* alias);
int conn_release(conn_t* conn);
int conn_set_request_method(struct conn *c);
void conn_process_connection(struct conn *c, char* alias, int remote_ready, int local_ready);
int conn_add_to_set(conn_t *c, int *max_fd, fd_set *read_set, fd_set *write_set);
int conn_is_need_destory(conn_t* conn);
void conn_send_server_error(struct conn *c, int status, const char *reason);


#endif // _CONN_H