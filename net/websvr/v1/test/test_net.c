#if 1
// #include "bwifi_interface.h"
// #include "hal_sysfreq.h"
// #include "net_system.h"
// #include "net_utils.h"
// #include <arpa/inet.h>
// #include "hal_trace.h"
// #include "func_map.h"

#include "defs.h"

// #include "lwip/sockets.h"
// #include "debug.h"

static char _write_buf[16*1024] = {0};

int ProcessConnect(int new_sock)
{
    char buf[1024]= {0};
    fd_set read_set, write_set;
    FD_ZERO(&read_set);
    FD_ZERO(&write_set);
    struct timeval tv;
    int milliseconds = 10 * 1000;
    tv.tv_sec = milliseconds / 1000;
    tv.tv_usec = (milliseconds % 1000) * 1000;
    FD_SET(new_sock, &read_set);
    FD_SET(new_sock, &write_set);
    select(new_sock + 1, &read_set, NULL, NULL, &tv);
    TRACE(0,"select\n");
    if(FD_ISSET(new_sock, &read_set)){
        int ret ;
        ret =recv(new_sock, buf, 1024, 0);
        TRACE(0,"recvlen %d recv: %s\n",ret, buf);
        for(int i = 0;i< 1024; i++){
            int send_len = 8 * 1024;
            while(send_len > 0){
                ret = write(new_sock, _write_buf, send_len);
                if(ret <= 0){TRACE(0,"send fail, ret %d\n",ret);}
                //else {TRACE(0,"write %d/%d\n",ret, send_len); send_len -= ret;}
                osDelay(40);
            }
        }
        FD_CLR(new_sock, &read_set);
    }

    return 0;
}

void test_tcpserver(int argc, char* argv[])
{
    int new_sock;
    struct sockaddr_in addr = {0};
    int ret = -1;
    // 1. 创建文件描述符
    int server_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket_fd < 0) {

    }
    memset(_write_buf,'h',16*1024);
    int opt = 1;
    setsockopt(server_socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 2. 绑定端口号
    addr.sin_family = AF_INET;
    //addr.sin_addr.s_addr = inet_addr();
    addr.sin_port = htons(80);
    ret = bind(server_socket_fd, (struct sockaddr*)&addr, sizeof(addr));
    if (ret < 0) {
        printf("bind");
    }
    // 3. 监听端口号
    ret = listen(server_socket_fd, 5);
    if (ret < 0) {
        printf("listen");
    }
    // 到此处, 服务器初始化动作就完成了.
    // 接下来就可以让客户端来链接了
    TRACE(0,"Server Start OK\n");

    while (1) {
        // 4. 循环的处理连接, 通过 accept 把
        // 内核中已经建立好的连接拿到用户空间代码中进行处理
        struct sockaddr_in peer;
        socklen_t len = sizeof(peer);
        new_sock = accept(server_socket_fd, (struct sockaddr*)&peer, &len);
        if (new_sock < 0) {
            continue;
        }
        TRACE(0,"[client %d] connect\n", new_sock);
        ret = -1;
        int flags;
        if ((flags = fcntl(new_sock, F_GETFL, 0)) == -1) {
            printf("nonblock: fcntl(F_GETFL):");
        } else if (fcntl(new_sock, F_SETFL, flags | O_NONBLOCK) != 0) {
            printf("nonblock:  F_SETFL %d O_NONBLOCK %d", F_SETFL, O_NONBLOCK );
        } else {
            ret = 0; /* Success */
        }
        if (ret < 0) {
            printf("fcntl\n");
        }
        // 5. 使用 new_sock 完成数据的读写
        ProcessConnect(new_sock);
        TRACE(0,"\nwrite end \n");
        send(new_sock, "\nwrite end \n", 12, 0);
        close(new_sock);
    }
    close(server_socket_fd);

}

#endif

#if 0
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
//#include "common.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#include <arpa/inet.h>
#include "cmsis_os.h"
#include "hal_sysfreq.h"
#include "net_system.h"


#define ERR_EXIT(str) {return ;}

void test_tcpserver(int argc, char* argv[]) {
    net_sysfreq_req(NET_SYSFREQ_USER_NET, HAL_CMU_FREQ_208M);

    int listenfd;
    listenfd = socket(PF_INET, SOCK_STREAM, 0);
    if(listenfd == -1) {
        ERR_EXIT("socket error");
    }
    struct sockaddr_in  srvaddr;
    memset(&srvaddr, 0, sizeof(srvaddr));
    srvaddr.sin_family = AF_INET;
    srvaddr.sin_port = htons(5188);
    srvaddr.sin_addr.s_addr = htonl(INADDR_ANY);

    int on=1;
    if(setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) < 0) {
        ERR_EXIT("setsockopt error");
    }

    int ret = bind(listenfd, (struct sockaddr*)&srvaddr, sizeof(struct sockaddr));
    if(ret == -1) {
        ERR_EXIT("bind error");
    }
    if(listen(listenfd, 32)< 0) {
        ERR_EXIT("listen error");
    }
    struct sockaddr_in cliaddr;
    socklen_t cliaddrlen = sizeof(cliaddr);
    int conn;
    if((conn = accept(listenfd, (struct sockaddr*)&cliaddr, &cliaddrlen))<0) {
        ERR_EXIT("accept error");
    }
    printf("cli:ip=%s,port=%d\n", inet_ntoa(cliaddr.sin_addr), ntohs(cliaddr.sin_port));
    char recvbuf[1024] = {0};
    for(int i=0;i<sizeof(recvbuf);i++ ){recvbuf[i] = i % 255;}
    while(1) {
        memset(recvbuf, 0, sizeof(recvbuf));
        //int readnum = read(conn, recvbuf, sizeof(recvbuf));
        //printf("readnum = %d,from client:%s\n", readnum, recvbuf);
        //fputs(recvbuf, stdout);
        write(conn, recvbuf, sizeof(recvbuf));
        osDelay(1);
    }
    close(conn);
    close(listenfd);
    return ;
}


#ifdef UTILS_ESHELL_EN
#include "eshell.h"
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "websvr_net", "websvr", test_tcpserver);
#endif /* end UTILS_ESHELL_EN*/
#endif
//
