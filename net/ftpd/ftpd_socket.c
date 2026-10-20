#include "ftpd_socket.h"

 int tcp_server(const char *host, unsigned short port)
 {
    int listenfd;
    if ((listenfd = socket(PF_INET, SOCK_STREAM, 0)) < 0) {
        ftp_print(FTPD_ERROR, "tcp_server");
        return FTP_ERR_SOCKET;
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    if (host != NULL) {
        if (inet_aton(host, &servaddr.sin_addr) == 0) {
            struct hostent *hp = gethostbyname(host);
            if (hp == NULL) {
                ftp_print(FTPD_ERROR, "gethostbyname");
                return FTP_FAILL;
            }
            servaddr.sin_addr = *(struct in_addr*)hp->h_addr;
        }
    } else {
        servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    }

    servaddr.sin_port = htons(port);

    int on = 1;
    if ((setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof(on))) < 0) {
        ftp_print(FTPD_ERROR, "set socket opt");
        return FTP_ERR_SOCKET;
    }
    if (bind(listenfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0) {
        ftp_print(FTPD_ERROR, "bind");
        return FTP_ERR_SOCKET;
    }
    if (listen(listenfd, 5) < 0) {
        ftp_print(FTPD_ERROR, "listen");
        return FTP_ERR_SOCKET;
    }
    return listenfd;
}

#if 0
/**
  * 设置 IO 为非阻塞模式
  * @fd 文件描述符
  */
void active_nonblock(int fd) {
    int ret;
    int flags = 0;
    flags = fcntl(fd, F_GETFL, flags);
    if (flags == -1) {
        ftp_print(FTPD_ERROR, "fcntl");
    }
    flags |= O_NONBLOCK;
    ret = fcntl(fd, F_SETFL, flags);
    if (ret == -1) {
        ftp_print(FTPD_ERROR, "fcntl");
    }
}

/**
 * 设置 IO 为阻塞模式
 * @fd 文件描述符
 */
void deactive_nonblock(int fd) {
    int ret;
    int flags = 0;
    flags = fcntl(fd, F_GETFL, flags);
    if (flags == -1) {
        ftp_print(FTPD_ERROR, "fcntl");
    }
    flags &= ~O_NONBLOCK;
    ret = fcntl(fd, F_SETFL, flags);
    if (ret == -1) {
        ftp_print(FTPD_ERROR, "fcntl");
    }
}
#endif
/**
 * 读超时检测函数，不含读操作
 * @fd 文件描述符
 * @wait_seconds 等待超时秒数，如果为零表示不超时
 * 成功（未超时）返回 0
 * 失败返回 -1
 * 超时返回 -1 且 errno = ETIMEDOUT
*/
int read_timeout(int fd, unsigned int wait_seconds) {
    int ret = 0;
    if (wait_seconds > 0) {
        fd_set read_fdset;
        struct timeval timeout;

        FD_ZERO(&read_fdset);
        FD_SET(fd, &read_fdset);

        timeout.tv_sec = wait_seconds;
        timeout.tv_usec = 0;

        do {
            ret = select(fd + 1, &read_fdset, NULL, NULL, &timeout);
        } while (ret < 0 && errno == EINTR);

        if (ret == 0) {
            ret = -1;
            errno = ETIMEDOUT;
        } else if (ret == 1) {
            ret = 0;
        }
    }
    return ret;
}

/**
 * 写超时检测函数，不含写操作
 * @fd 文件描述符
 * @wait_seconds 等待超时秒数，如果为零表示不超时
 * 成功（未超时）返回 0
 * 失败返回 -1
 * 超时返回 -1 且 errno = ETIMEDOUT
*/
int write_timeout(int fd, unsigned int wait_seconds) {
    int ret = 0;
    if (wait_seconds > 0) {
        fd_set write_fdset;
        struct timeval timeout;

        FD_ZERO(&write_fdset);
        FD_SET(fd, &write_fdset);

        timeout.tv_sec = wait_seconds;
        timeout.tv_usec = 0;

        do {
            ret = select(fd + 1, &write_fdset, NULL, NULL, &timeout);
        } while (ret < 0 && errno == EINTR);

        if (ret == 0) {
            ret = -1;
            errno = ETIMEDOUT;
        } else if (ret == 1) {
            ret = 0;
        }
    }
    return ret;
}

/**
 * 带超时的 accept
 * @fd 套接字
 * @addr 输出参数，返回对方地址
 * @wait_seconds 等待超时秒数，如果为零表示不超时
 * 成功（未超时）返回已连接套接字
 * 失败返回 -1 且 errno = ETIMEDOUT
*/
int accept_timeout(int fd, struct sockaddr_in *addr, unsigned int wait_seconds) {
    int ret;
    socklen_t addrlen = sizeof(struct sockaddr_in);

    if (wait_seconds > 0) {
        fd_set accept_fdset;
        struct timeval timeout;

        FD_ZERO(&accept_fdset);
        FD_SET(fd, &accept_fdset);

        timeout.tv_sec = wait_seconds;
        timeout.tv_usec = 0;

        do {
            ret = select(fd + 1, &accept_fdset, NULL, NULL, &timeout);
        } while (ret < 0 && errno == EINTR);

        if (ret == 0) {
            errno = ETIMEDOUT;
            return -1;
        } else if (ret == -1) {
            return -1;
        }
    }

    if (addr != NULL) {
        ret = accept(fd, (struct sockaddr *)addr, &addrlen);
    } else {
        ret = accept(fd, NULL, NULL);
    }

    return ret;
}

/**
 * 带超时的 connect
 * @fd 套接字
 * @addr 要连接的对方地址
 * @wait_seconds 等待超时秒数，如果为零表示不超时
 * 成功（未超时）返回 0
 * 失败返回 -1
 * 超时返回 -1 且 errno = ETIMEDOUT
 */
#if 0
int connect_timeout(int fd, struct sockaddr_in *addr, unsigned int wait_seconds) {
    int ret;
    socklen_t addrlen = sizeof(struct sockaddr_in);

    if (wait_seconds > 0) {
        active_nonblock(fd);
    }

    ret = connect(fd, (struct sockaddr *)addr, addrlen);
    if (ret < 0 && errno == EINPROGRESS) {
        fd_set connect_fdset;
        struct timeval timeout;
        FD_ZERO(&connect_fdset);
        FD_SET(fd, &connect_fdset);
        timeout.tv_sec = wait_seconds;
        timeout.tv_usec = 0;
        do {
            ret = select(fd + 1, NULL, &connect_fdset, NULL, &timeout);
        } while (ret < 0 && errno == EINTR);
        if (ret == 0) {
            ret = -1;
            errno = ETIMEDOUT;
        } else if (ret < 0) {
            return -1;
        } else if (ret == 1) {
            int err;
            socklen_t socklen = sizeof(err);
            int sockoptret = getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &socklen);
            if (sockoptret == -1) {
                return -1;
            }
            if (err == 0) {
                ret = 0;
            } else {
                errno = err;
                ret = -1;
            }
        }
    }
    if (wait_seconds > 0) {
        deactive_nonblock(fd);
    }
    return ret;
}
#endif
/**
 * 读取固定字节数
 * @fd 文件描述符
 * @buf 接收缓冲区
 * @count 要读取的字节数
 * 成功返回 count，失败返回 -1，读到 EOF 返回 < count
 */
ssize_t readn(int fd, void *buf, size_t count) {
    size_t nleft = count;
    ssize_t nread;
    char *bufp = (char *)buf;
    while (nleft > 0) {
        if ((nread = read(fd, bufp, nleft)) < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        } else if (nread == 0) {
            return count - nleft;
        }

        bufp += nread;
        nleft -= nread;
    }
    return count;
}

/**
 * 发送固定字节数
 * @fd 文件描述符
 * @buf 发送缓冲区
 * @count 要发送的字节数
 * 成功返回 count，失败返回 -1
 */
ssize_t writen(int fd, const void *buf, size_t count) {
    size_t nleft = count;
    ssize_t nwritten;
    char *bufp = (char *)buf;

    while (nleft > 0) {
        if ((nwritten = write(fd, bufp, nleft)) < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        } else if (nwritten == 0) {
            continue;
        }
        bufp += nwritten;
        nleft -= nwritten;
    }

    return count;
}

/**
 * 仅仅查看套接字缓冲区，但不移除数据
 * @sockfd 套接字
 * @buf 接收缓冲区
 * @len 长度
 * 成功返回 >= 0，失败返回 -1
 */
ssize_t recv_peek(int sockfd, void *buf, size_t len) {
    while (1) {
        int ret = recv(sockfd, buf, len, MSG_PEEK);
        if (ret == -1 && errno == EINTR) {
            continue;
        }
        return ret;
    }
}

/**
 * 按行读取套接字
 * @sockfd 套接字
 * @buf 接收缓冲区
 * @maxline 每行最大长度
 * 成功返回 >= 0，失败返回 -1
 */
ssize_t readline(int sockfd, void *buf, size_t maxline) {
    int ret;
    int nread;
    char *bufp = (char *)buf;
    int nleft = maxline;
    while (1) {
        ret = recv_peek(sockfd, bufp, nleft);
        if (ret < 0) {
            return ret;
        } else if (ret == 0) {
            return ret;
        }
        nread = ret;
        for (int i = 0; i < nread; i++) {
            if (bufp[i] == '\n') {
                ret = readn(sockfd, bufp, i+1);
                if (ret != i+1) {
                    ftp_print(FTPD_ERROR, "readline");
                }
                return ret;
            }
        }
        if (nread > nleft) {
            ftp_print(FTPD_ERROR, "readline2");
        }
        nleft -= nread;
        ret = readn(sockfd, bufp, nread);
        if (ret != nread) {
            ftp_print(FTPD_ERROR, "readline3");
        }
        bufp += nread;
    }
    return -1;
}
#if 0
const char* statbuf_get_perms(struct stat *sbuf) {
    static char perms[] = "----------";
    perms[0] = '?';

    mode_t mode = sbuf->st_mode;
    switch(mode & S_IFMT) {
        case S_IFREG:
            perms[0] = '-';
            break;
        case S_IFDIR:
            perms[0] = 'd';
            break;
        case S_IFLNK:
            perms[0] = 'l';
            break;
        case S_IFIFO:
            perms[0] = 'p';
            break;
        case S_IFSOCK:
            perms[0] = 's';
            break;
        case S_IFCHR:
            perms[0] = 'c';
            break;
        case S_IFBLK:
            perms[0] = 'b';
            break;
    }

    if (mode & S_IRUSR) {
        perms[1] = 'r';
    }
    if (mode & S_IWUSR) {
        perms[2] = 'w';
    }
    if (mode & S_IXUSR) {
        perms[3] = 'x';
    }
    if (mode & S_IRGRP) {
        perms[4] = 'r';
    }
    if (mode & S_IWGRP) {
        perms[5] = 'w';
    }
    if (mode & S_IXGRP) {
        perms[6] = 'x';
    }
    if (mode & S_IROTH) {
        perms[7] = 'r';
    }
    if (mode & S_IWOTH) {
        perms[8] = 'w';
    }
    if (mode & S_IXOTH) {
        perms[9] = 'x';
    }
    if (mode & S_ISUID) {
        perms[3] = (perms[3] == 'x') ? 's' : 'S';
    }
    if (mode & S_ISGID) {
        perms[6] = (perms[6] == 'x') ? 's' : 'S';
    }
    if (mode & S_ISVTX) {
        perms[9] = (perms[9] == 'x') ? 't' : 'T';
    }

    return perms;
}

const char* statbuf_get_date(struct stat *sbuf) {
    const char *p_date_format = "%b %e %H:%M";
    struct timeval tv;
    gettimeofday(&tv, NULL);
    time_t local_time = tv.tv_sec;
    if (sbuf->st_mtime > local_time || (local_time - sbuf->st_mtime) > 60*60*24*182) {
        p_date_format = "%b %e %Y";
    }
    static char datebuf[1024] = {0};
    struct tm* p_tm = localtime(&local_time);
    strftime(datebuf, sizeof(datebuf), p_date_format, p_tm);
    return datebuf;
}

static int lock_internal(int fd, int lock_type) {
    int ret;
    struct flock the_lock;
    memset(&the_lock, 0, sizeof(the_lock));
    the_lock.l_type = lock_type;
    the_lock.l_whence = SEEK_SET;
    the_lock.l_start = 0;
    the_lock.l_len = 0;
    do {
        ret = fcntl(fd, F_SETLKW, &the_lock);
    } while (ret < 0 && errno == EINTR);
    return ret;
}

int lock_file_read(int fd) {
    return lock_internal(fd, F_RDLCK);
}

int lock_file_write(int fd) {
    return lock_internal(fd, F_WRLCK);
}

int unlock_file(int fd) {
    int ret;
    struct flock the_lock;
    memset(&the_lock, 0, sizeof(the_lock));
    the_lock.l_type = F_UNLCK;
    the_lock.l_whence = SEEK_SET;
    the_lock.l_start = 0;
    the_lock.l_len = 0;
    ret = fcntl(fd, F_SETLK, &the_lock);
    return ret;
}
#endif
static struct timeval s_curr_time;

long get_time_sec(void) {
    if (gettimeofday(&s_curr_time, NULL) < 0) {
        ftp_print(FTPD_ERROR, "gettimeofday");
    }
    return s_curr_time.tv_sec;
}

long get_time_usec(void) {
    return s_curr_time.tv_usec;
}


/* new api wangweidong 20211214*/
/*
 * function : connect to remote host
 * return value:
 *     error   : -1,
 *     correct : conn sockfd.
 */
int socket_connect(int port, char *host)
{
    int sockfd;
    struct sockaddr_in dest_addr;

    if((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        ftp_print(FTPD_ERROR, "error creating socket");
        return FTP_ERR_SOCKET;
    }

    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(port);
    dest_addr.sin_addr.s_addr = inet_addr(host);

    if(connect(sockfd, (struct sockaddr *)&dest_addr, sizeof(dest_addr)) < 0) {
        ftp_print(FTPD_ERROR, "error connecting to server");
        return FTP_ERR_CONNECT_FAILED;
    }

    return sockfd;
}
/*
 * function : receive data
 * return value:
 *     error   : -1,
 *     correct : bytes number of received data.
 */
int recv_data(int sockfd, char *buf, uint32_t bufsize)
{
    size_t num_bytes;
    if (buf == NULL) {
        return FTP_FAILL;
    }
    memset(buf, 0, bufsize);
    num_bytes = recv(sockfd, buf, bufsize, 0);
    if(num_bytes < 0) {
        return FTP_FAILL;
    }
    return num_bytes;
}

/*
 * function : send response code to sockfd.
 */
void SendResponse(int sockfd, char *msg, ...)
{
    va_list arg;
    char buffer[FTP_DATABUF_SIZE];
    int len;

    va_start(arg, msg);
    vsprintf(buffer, msg, arg);
    va_end(arg);
    strcat(buffer, "\r\n");
    len = strlen(buffer);
    if(send(sockfd, buffer, len, 0) < 0) {
        ftp_print(FTPD_ERROR, "error sending...\n");
    }
    return;
};

int FtpSend(int sock, char *szMessage, uint32_t ulSize)
{
    if (szMessage == NULL) {
        ftp_print(FTPD_ERROR, "send message is null\r\n");
        return FTP_FAILL;
    }
    if (send(sock, (char *)szMessage, ulSize, 0) < 0 ) {
        ftp_print(FTPD_ERROR, "FtpSend failed: ulSize=%d, szMessage=%s\r\n", ulSize, szMessage);
        return FTP_FAILL;
    }
    return FTP_SUCESS;
}

int FtpRecv(int sock, char *szMessage, uint32_t ulSize)
{
    int iRecvByte = 0;
    if (szMessage == NULL) {
        ftp_print(FTPD_ERROR, "recev message is null\r\n");
        return FTP_FAILL;
    }
    memset(szMessage, 0, ulSize);
    iRecvByte = recv(sock, szMessage, ulSize, 0);
    if (iRecvByte <= 0) {
        return 0;
    }
    return iRecvByte;
}

int FTP_SOCK_Connect(uint ulPort, char *szIP)
{
    int sock;
    struct sockaddr_in addr;

    ftp_print(FTPD_INFO, "FTP_SOCK_Connect, %s:%d", szIP, ulPort);

    // create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        ftp_print(FTPD_ERROR, "FTP_SOCK_Connect, socket() error.");
        return FTP_ERR_SOCKET;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(ulPort);
    addr.sin_addr.s_addr = inet_addr(szIP);

    if(connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0 ) {
        ftp_print(FTPD_ERROR, "FTP_SOCK_Connect, connect() error.");
        closesocket(sock);
        return FTP_ERR_CONNECT_FAILED;
    }
    return sock;
}

int32_t FTP_RecvCommand(int sock, char *szCmd, char *arg)
{
    char buffer[FTP_CMD_MAXSIZE];

    memset(buffer, 0, FTP_CMD_MAXSIZE);
    memset(szCmd, 0, FTP_CMD_CODE_SIZE);
    memset(arg, 0, FTP_CMD_ARGV_SIZE);

    // Wait to recieve command
    if (0 == FtpRecv(sock, buffer, sizeof(buffer))) {
        return FTP_FAILL;
    }

    sscanf(buffer, "%5s %64s", szCmd, arg);

    ftp_print(FTPD_INFO, "FTP_RecvCommand. (cmd:%s, arg:%s)", szCmd, arg);

    return FTP_SUCESS;
}

int FtpSocketAccept(int sockListen)
{
    int sock;
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);

    if (sockListen == INVALID_SOCKET) {
        return INVALID_SOCKET;
    }

    sock = accept(sockListen, (struct sockaddr *)&addr, &len);
    if (sock < 0) {
        ftp_print(FTPD_ERROR, "FtpSocketAccept, accept() error.");
        return INVALID_SOCKET;
    }
    return sock;
}

int FTP_SOCK_Create(uint Ip, uint ulPort)
{
    int sock;
    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        ftp_print(FTPD_ERROR, "FTP_SOCK_Create, socket() error.");
        return INVALID_SOCKET;
    }

    int one = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one)) < 0) {
        closesocket(sock);
        return INVALID_SOCKET;
    }

    struct sockaddr_in sock_addr;
    sock_addr.sin_family = AF_INET;
    sock_addr.sin_port = htons(ulPort);
    sock_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (struct sockaddr *)&sock_addr, sizeof(sock_addr)) < 0) {
        closesocket(sock);
        ftp_print(FTPD_ERROR, "FTP_SOCK_Create, bind(%d) error.", ulPort);
        return INVALID_SOCKET;
    }

    if (listen(sock, 20) < 0) {
        closesocket(sock);
        ftp_print(FTPD_ERROR, "FTP_SOCK_Create, listen() error.");
        return INVALID_SOCKET;
    }

    return sock;
}

void FTP_GetLocalIpBySocket(int sock, int *ip)
{
    socklen_t addr_size = sizeof(struct sockaddr_in);
    struct sockaddr_in addr;
    getsockname(sock, (struct sockaddr *)&addr, &addr_size);
    int host,i;

    host = (addr.sin_addr.s_addr);
    for(i = 0; i < 4; i++){
        ip[i] = (host >> i * 8) & 0xff;
    }
}

void FTP_GetPeerIpBySocket(int sock, int *ip)
{
    socklen_t addr_size = sizeof(struct sockaddr_in);
    struct sockaddr_in addr;
    getpeername(sock, (struct sockaddr *)&addr, &addr_size);
    int host, i;

    host = (addr.sin_addr.s_addr);
    for(i = 0; i < 4; i++){
        ip[i] = (host >> i * 8) & 0xff;
    }
}
