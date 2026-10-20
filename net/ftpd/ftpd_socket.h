/***************************************************************************
 *
 * Copyright 2021-2022 BES.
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
#ifndef _FTPD_SYSUTIL_H_
#define _FTPD_SYSUTIL_H_

#include "ftpd_file.h"

int tcp_server(const char *host, unsigned short port);
int tcp_client(unsigned short port);

int getlocalip(char *ip);

void activate_nonblock(int fd);
void deactivate_nonblock(int fd);

int read_timeout(int fd, unsigned int wait_seconds);
int write_timeout(int fd, unsigned int wait_seconds);
int accept_timeout(int fd, struct sockaddr_in *addr, unsigned int wait_seconds);
int connect_timeout(int fd, struct sockaddr_in *addr, unsigned int wait_seconds);

ssize_t readn(int fd, void *buf, size_t count);
ssize_t writen(int fd, const void *buf, size_t count);
ssize_t recv_peek(int sockfd, void *buf, size_t len);
ssize_t readline(int sockfd, void *buf, size_t maxline);

void send_fd(int sock_fd, int fd);
int recv_fd(const int sock_fd);

const char *statbuf_get_perms(struct stat *sbuf);
const char *statbuf_get_date(struct stat *sbuf);

int lock_file_read(int fd);
int lock_file_write(int fd);

long get_time_sec(void);
long get_time_usec(void);
void nano_sleep(double seconds);

void activate_oobinline(int fd);
void activate_sigurg(int fd);

/*new api*/
struct Port {
    int p1;
    int p2;
};

struct FTP_CMD_S {
    char cmd[FTP_CMD_CODE_SIZE];
    char arg[FTP_CMD_ARGV_SIZE];
};

int socket_connect(int port, char *host);
int recv_data(int sockfd, char *buf, uint32_t bufsize);
void SendResponse(int sockfd, char *msg, ...);


int FTP_SOCK_Create(uint Ip, uint ulPort);
int FTP_SOCK_Connect(uint ulPort, char *szIP);
int FtpSocketAccept(int sockListen);
void FTP_GetLocalIpBySocket(int sock, int *ip);
int FtpRecv(int sock, char *szMessage, uint32_t ulSize);
int FtpSend(int sock, char *szMessage, uint32_t ulSize);
int32_t FTP_RecvCommand(int sock, char *szCmd, char *arg);
void FTP_GetPeerIpBySocket(int sock, int *ip);


#endif