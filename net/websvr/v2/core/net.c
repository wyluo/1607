#include "defs.h"
#include "debug.h"
#include "net.h"



int open_listening_port(int port) {
	int	sock, on = 1;
	struct usa sa;
	sa.len = sizeof(sa.u.sin);
	sa.u.sin.sin_family = AF_INET;
	sa.u.sin.sin_port = htons((uint16_t) port);
	sa.u.sin.sin_addr.s_addr = htonl(INADDR_ANY);
	do {
		sock = socket(PF_INET, SOCK_STREAM, 6);
		CHECK_RET_BREAK(sock < 0, "socket");
		int ret = _shttpd_set_non_blocking_mode(sock);
		CHECK_RET_BREAK(ret < 0, "_shttpd_set_non_blocking_mode");
		ret = setsockopt(sock, SOL_SOCKET, SO_REUSEADDR,(char *) &on, sizeof(on));
		CHECK_RET_BREAK(ret < 0, "setsockopt SO_REUSEADDR");
		ret = bind(sock, &sa.u.sa, sa.len);
		CHECK_RET_BREAK(ret < 0, "bind");
		ret = listen(sock, 128);
		CHECK_RET_BREAK(ret < 0, "listen");
		return sock;
	} while(0);
	if (sock >= 0) { closesocket(sock); }
	return -1;
}

int ceate_socket_pair(int sp[2]) {
	struct sockaddr_in	sa;
	int	sock, ret = -1;
	socklen_t len = sizeof(sa);
	sp[0] = sp[1] = -1;
	(void) memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port	= htons(0);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	int err = -1;
	do {
		sock = socket(AF_INET, SOCK_STREAM, 0);
		CHECK_RET_BREAK(sock < 0, "socket");
		ret = bind(sock, (struct sockaddr *) &sa, len);
		CHECK_RET_BREAK(ret < 0, "bind");
		ret = listen(sock, 1);
		CHECK_RET_BREAK(ret < 0, "listen");
		ret = getsockname(sock, (struct sockaddr *) &sa, &len);
		CHECK_RET_BREAK(ret < 0, "getsockname");	
		sp[0] = socket(AF_INET, SOCK_STREAM, 6);
		CHECK_RET_BREAK(sp[0] < 0, "socket");	
		ret = connect(sp[0], (struct sockaddr *) &sa, len);
		CHECK_RET_BREAK(ret < 0, "connect");
		sp[1] = accept(sock,(struct sockaddr *) &sa, &len);
		CHECK_RET_BREAK(sp[1] < 0, "accept");
		(void) _shttpd_set_non_blocking_mode(sp[0]);
		(void) _shttpd_set_non_blocking_mode(sp[1]);
		err = 0;
	} while(0);
	if (err < 0) {
		if (sp[0] >= 0) { closesocket(sp[0]); }
		if (sp[1] >= 0) { closesocket(sp[1]); }
	}
	if (sock >= 0) { (void) closesocket(sock); }
	return (err);
}

int close_socket_pair(int sp[2]) {
	if (sp[0] >= 0) { closesocket(sp[0]); }
	if (sp[1] >= 0) { closesocket(sp[1]); }
	return 0;
}

int do_select(int max_fd, fd_set *read_set, fd_set *write_set, int milliseconds)
{
	struct timeval	tv;
	int	n;
	tv.tv_sec = milliseconds / 1000;
	tv.tv_usec = (milliseconds % 1000) * 1000;
	/* Check IO readiness */
	if ((n = select(max_fd + 1, read_set, write_set, NULL, &tv)) < 0) { eprt("select"); }
	return (n);
}

void add_to_set(int fd, fd_set *set, int *max_fd) {
	FD_SET(fd, set);
	if (fd > *max_fd) { *max_fd = fd; }
}