#ifndef _NET_H_
#define _NET_H_

#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
/*
 * Unified socket address
 */
struct usa {
	socklen_t len;
	union {
		struct sockaddr	sa;
		struct sockaddr_in sin;
	} u;
};

int open_listening_port(int port);
int ceate_socket_pair(int sp[2]);
int close_socket_pair(int sp[2]);
int do_select(int max_fd, fd_set *read_set, fd_set *write_set, int milliseconds);
void add_to_set(int fd, fd_set *set, int *max_fd);

#endif // _NET_H_