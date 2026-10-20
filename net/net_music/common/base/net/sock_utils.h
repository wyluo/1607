#ifndef _SOCKET_UTIL_H_
#define _SOCKET_UTIL_H_

#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <errno.h>

#if __cplusplus
extern "C"{
#endif

#define IP_TOS_DSCP_EF              (55 << 2)

int sock_utils_init_socket(unsigned short *port, int use_ipv6, int use_udp);
int sock_utils_set_ip_tos(int fd, int value);
int sock_utils_create_listen_socket(int port);
unsigned char *sock_utils_get_address(void *sockaddr, int *length);
int sock_utils_parse_address(int family, const char *src, void *dst, int dstlen);

int sock_utils_connect_tcp_server(char* ip, int port);

void sock_utils_close(int sock);
int sock_utils_tcp_client(unsigned short port) ;
int sock_utils_tcp_server(const char* host, unsigned short port);

void sock_utils_activate_nonblock(int fd);
void sock_utils_deactivate_nonblock(int fd);

int sock_utils_read_timeout(int fd, unsigned char* buff, unsigned int len, int timeout_ms);
int sock_utils_write_timeout(int fd, unsigned char* buff, unsigned int len, int timeout_ms);
int sock_utils_connect_timeout(int fd, struct sockaddr_in *addr, unsigned int wait_ms);
int sock_utils_connect_ip_timeout(char* ip, int port, unsigned int wait_ms);

ssize_t sock_utils_readn(int fd, void *buf, size_t count);
ssize_t sock_utils_writen(int fd, const void *buf, size_t count);
ssize_t sock_utils_recv_peek(int sockfd, void *buf, size_t len);
ssize_t sock_utils_readline(int sockfd, void *buf, size_t maxline);

void sock_utils_send_fd(int sock_fd, int fd);
int sock_utils_recv_fd(const int sock_fd);

#if __cplusplus
}
#endif

#endif //_SOCKET_UTIL_H_
