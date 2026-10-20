
/*************************************************************************
*File Name: FTP_CLIENT.c
*Author:
* Mail:
*Created Time: Feb 2 2020
 ************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "lwip/sockets.h"
#include "lwip/opt.h"
#include "lwip/timeouts.h"
#include "lwip/tcp.h"
#include "lwip/dns.h"
#include "lwip/ip_addr.h"
#include "lwip/pbuf.h"
#include "lwip/netdb.h"
#include "ftp_client.h"

#define FTP_USED_NONBLOCK  0

#define FTP_BASIC		0
#define FTP_ERROR		1
#define FTP_WARN		2
#define FTP_INFO		3
#define FTP_DEBUG		4

#define FTP_DBG_LEVEL	FTP_ERROR

#define ftp_print(level, str, ...) \
({								\
    if ((level) <= FTP_DBG_LEVEL) \
        TRACE(0, str, ##__VA_ARGS__); \
})


/**
 * @brief
 * @note
 * @param  *server_address: can ip or domain name
 * @retval string ip
 */
static char *IsIpaddress(char *server_address)
{
    ip_addr_t ip;
    int ret = -1;
    char *ip_address;
    struct hostent *h;
    ret = inet_aton(server_address, &ip);
    if (!ret) {
        ftp_print(FTP_INFO,"%s:%s not a ip address\r\n",__FUNCTION__,server_address);
        h=lwip_gethostbyname(server_address);
        if (h==NULL) {
            return NULL;
        }
        ip_address = inet_ntoa(*((struct in_addr*)h->h_addr_list[0]));
    } else {
        ip_address = ipaddr_ntoa(&ip);
    }
    ftp_print(FTP_INFO,"FTP server:%s--ip:%s",server_address,ip_address);
    return ip_address;
}

/**
 * @brief	Generate a passive PORT number and ip address from the variables sent by server.
 * @note
 * @param  *ftp_client_ops:
 * @param  *message:
 * @retval
 */
static int get_pasv_ipport(struct ftp_ops *ftp_client_ops,const char *message)
{
    char    ip0[4],ip1[4],ip2[4],ip3[4] ;
    char    port0[4], port1[4] ;
    int     port ;
    char    ip[BUF32] ;
    char    *ip_start = NULL, *ip_end =NULL ;
    ip_start = strstr(message, "(") ;
    ip_start ++ ;
    ip_end = strstr(ip_start, ",") ;
    memset(ip0, 0, sizeof(ip0)) ;
    strncpy(ip0, ip_start, (ip_end - ip_start)) ;

    ip_start = ip_end + 1 ;
    ip_end = strstr(ip_start, ",") ;
    memset(ip1, 0, sizeof(ip1)) ;
    strncpy(ip1, ip_start, (ip_end-ip_start));

    ip_start = ip_end + 1 ;
    ip_end = strstr(ip_start, ",") ;
    memset(ip2, 0, sizeof(ip2)) ;
    strncpy(ip2, ip_start, (ip_end-ip_start)) ;

    ip_start = ip_end + 1 ;
    ip_end = strstr(ip_start, ",") ;
    memset(ip3, 0, sizeof(ip3)) ;
    strncpy(ip3, ip_start, (ip_end-ip_start)) ;

    snprintf(ip, sizeof(ip),"%s.%s.%s.%s\n", ip0,ip1,ip2,ip3);
    ftp_print(FTP_INFO,"get ftp data ip:%s\r\n",ip);

    ip_start = ip_end + 1 ;
    ip_end = strstr(ip_start, ",") ;
    memset(port0, 0, sizeof(port0)) ;
    strncpy(port0, ip_start, (ip_end-ip_start)) ;

    ip_start = ip_end+1 ;
    ip_end = strstr(ip_start, ")") ;
    memset(port1, 0, sizeof(port1)) ;
    strncpy(port1, ip_start, ip_end- ip_start) ;
    port = atoi(port0)*256+atoi(port1) ;
    ftp_print(FTP_INFO,"get ftp data port:%d\r\n",port);

    memcpy(ftp_client_ops->dataserver_ip,ip,sizeof(ip));
    ftp_client_ops->data_port = port;
    return FTP_SUCCESS;
}

typedef struct _xx {
    u8_t buf1[8];
    fd_set readset;
    u8_t buf2[8];
    fd_set writeset;
    u8_t buf3[8];
    fd_set errset;
    u8_t buf4[8];
} fdsets;

#if FTP_USED_NONBLOCK
static int ftp_data_used_nonblocking(int socketfd,bool isconnect)
{
    struct timeval tm;/* time structure to set time wait for receive buffer */
    u32_t ticks_a, ticks_b;
    int ret;
    int opt;
    if(isconnect){
        /* nonblocking */
        opt = 1;
        ret = lwip_ioctl(socketfd, FIONBIO, &opt);
        LWIP_ASSERT("ret == 0", ret == 0);
    }else{
        /* Set time boundation on receive buffer */
        tm.tv_sec = 0;
        tm.tv_usec = 10*1000;
        ticks_a = sys_now();
        /* select with waiting should succeed */
        ret = lwip_select(socketfd + 1, NULL, NULL, NULL, &tm);
        ticks_b = sys_now();
        LWIP_ASSERT("ret == 1", ret == 1);
    }
    return FTP_SUCCESS;
}
#endif
/**
 * @brief
 * @note
 * @param  *buf: message from ftp server
 * @retval
 */
static int parse_from_message(char *buf)
{
    int      result;
    sscanf( buf, "%d", &result );
    return result;
}

/**
 * @brief	send cmd
 * @note
 * @param  sock: control socket
 * @param  *cmd: command
 * @param  *re_buf: recev message
 * @param  *len: message len
 * @retval resault
 */
static int ftp_sendcmd_recev( int sock, char *cmd, void *re_buf, ssize_t *len)
{
    char        buf[BUF128];
    ssize_t     r_len;

    if ( lwip_send( sock, cmd, strlen(cmd), 0 ) == -1 ) {
        return FTP_DATA_SEND_ERROR;
    }
    r_len = lwip_recv( sock, buf, BUF128, 0 );
    if ( r_len < 1 ) return -1;
    buf[r_len] = 0;

    if (len != NULL) *len = r_len;
    if (re_buf != NULL) {
        sprintf(re_buf, "%s", buf);
    }
    return FTP_SUCCESS;
}

/**
 * @brief
 * @note
 * @param  sock:
 * @param  *cmd: cmd
 * @retval	number
 */
static int ftp_sendcmd( int sock, char *cmd )
{
    char     buf[BUF128];
    int      result;
    ssize_t  len;
    ftp_print(FTP_INFO,"%s",cmd);
    result = ftp_sendcmd_recev(sock, cmd, buf, &len);
    if (result == 0) {
        //sscanf( buf, "%d", &result );
        result = parse_from_message(buf);
    }
    return result;
}

/**
 * @brief Create PASSIVE socket and connect to data server
 * @note
 * @param  *ftp_client_ops:handle
 * @retval
 */
static int32_t ftp_connect_to_passive(struct ftp_ops *ftp_client_ops)
{
    int newsockfd;
    struct sockaddr_in new_serverAddress;
    char *ip_address;
    int port = ftp_client_ops->data_port;
#if FTP_USED_NONBLOCK
    int err;
#endif
    ip_address = IsIpaddress(ftp_client_ops->dataserver_ip);
    if (ip_address==NULL) {
        ftp_print(FTP_ERROR,"dataipaddress %s== NULL\r\n",ftp_client_ops->dataserver_ip);
        return FTP_PTR_NULL;
    }
    /* create the socket */
#if LWIP_IPV6
      newsockfd = lwip_socket(AF_INET6, SOCK_STREAM, 0);
#else /* LWIP_IPV6 */
      newsockfd = lwip_socket(AF_INET, SOCK_STREAM, 0);
#endif /* LWIP_IPV6 */
    memset(&new_serverAddress,0,sizeof(new_serverAddress));
    new_serverAddress.sin_family = AF_INET;
    new_serverAddress.sin_addr.s_addr = inet_addr(ip_address);
    new_serverAddress.sin_port = lwip_htons(port);
#if FTP_USED_NONBLOCK
    ftp_data_used_nonblocking(newsockfd,1);
#endif
    ftp_print(FTP_INFO,"connect ip:%s-%d\r\n",ip_address,port);
    int ret = lwip_connect(newsockfd,(struct sockaddr *)&new_serverAddress,sizeof(new_serverAddress));
#if FTP_USED_NONBLOCK
    /* should have an error: "inprogress" */
    LWIP_ASSERT("ret == -1", ret == -1);
    err = errno;
    LWIP_ASSERT("errno == EINPROGRESS", err == EINPROGRESS);
#else
    if (ret < FTP_SUCCESS) {
        ftp_print(FTP_ERROR,"connect error %d\n",ret);
        lwip_close(ftp_client_ops->socket_fd);
        return FTP_CONNECT_ERROR;
    }
#endif
    ftp_client_ops->datasocket_fd = newsockfd;
    return FTP_SUCCESS;
}

/**
 * @brief
 * @note
 * @param  *ftp_client_ops: handle
 * @retval
 */
static int ftp_pasv_and_connect(struct ftp_ops *ftp_client_ops)
{
    /* Temporary variables*/
    int32_t ret;
    ssize_t len;
    char message_from_server[BUF128];
    char cmd_buf[BUF64];
    int sockfd = ftp_client_ops->socket_fd;
    /* Initialise all the character arrays */
    memset(message_from_server,0,BUF128);
    memset(cmd_buf,0,BUF64);
    /* Send request for PASSIVE connection */
    sprintf(cmd_buf,"PASV\r\n");
    ret = ftp_sendcmd_recev(sockfd,cmd_buf,message_from_server,&len);
    if (ret == FTP_SUCCESS) {
        /* Generate a PORT number and IP address */
        ret = get_pasv_ipport(ftp_client_ops,message_from_server);
        /* Connect to server using another PORT for file transfers */
        ret = ftp_connect_to_passive(ftp_client_ops);
        if (ret!=FTP_SUCCESS) {
            ftp_print(FTP_ERROR,"connect passive error!\r\n");
            return FTP_PASV_IP_ERROR;
        }
    }
    return ret;
}

/**
 * @brief Get files from server.
 * @note
 * @param  *ftp_client_ops: handle
 * @param  *path_file:
 * @retval
 */
static int ftp_get_content(struct ftp_ops *ftp_client_ops,const char *path_file)
{
    /* Temporary variables*/
    int32_t ret;
    char message_from_server[BUF128];
    char *file_name;// File name with instruction to server
    char cmd_buf[BUF64];
    int sockfd = ftp_client_ops->socket_fd;
    /* Initialise all the character arrays */
    memset(message_from_server,0,BUF128);
    memset(cmd_buf,0,BUF64);

    /* Tell server to change to BINARY mode */
    sprintf(cmd_buf,"TYPE I\r\n");
    if (ftp_sendcmd(sockfd,cmd_buf) != FTP_SERVER_RESP_200) {
        return FTP_SEND_CMD_ERROR;
    }
    /* Server accepts request and sends PORT variables */
    ret = ftp_pasv_and_connect(ftp_client_ops);
    if (ret != FTP_SUCCESS) {
        ftp_print(FTP_ERROR,"ftp pasv fail!\r\n");
        return FTP_PASV_IP_ERROR;
    }
    file_name = (char *)path_file;
    //ftp_client_ops->path_file_name = (char *)path_file;
    memcpy(ftp_client_ops->path_file_name,path_file,strlen(path_file));
    /* tell server which file then get */
    sprintf(cmd_buf,"RETR %s\r\n",file_name);
    if (ftp_sendcmd(sockfd, cmd_buf) != FTP_SERVER_RESP_150) {
        return FTP_SEND_CMD_ERROR;
    }
    return FTP_SUCCESS;
}

/**
 * @brief Upload files to server.
 * @note
 * @param  *ftp_client_ops: handle
 * @param  *path_file:
 * @retval
 */
static int ftp_put_content(struct ftp_ops *ftp_client_ops,const char *path_file)
{
    /* Temporary variables*/
    int ret;
    char message_from_server[BUF128];
    char *file_name;// File name with instruction to server
    char cmd_buf[BUF64];
    int sockfd = ftp_client_ops->socket_fd;
    /* Initialise all the character arrays */
    memset(message_from_server,0,BUF128);
    memset(cmd_buf,0,BUF64);

    /* Tell server to change to BINARY mode */
    sprintf(cmd_buf,"TYPE I\r\n");
    if (ftp_sendcmd(sockfd, cmd_buf) != FTP_SERVER_RESP_200) {
        return FTP_SEND_CMD_ERROR;
    }
    /* Send request for PASSIVE connection */
    ret = ftp_pasv_and_connect(ftp_client_ops);
    if (ret != 0) {
        ftp_print(FTP_ERROR,"ftp pasv fail!\r\n");
        return FTP_PASV_IP_ERROR;
    }
    file_name = (char *)path_file;
    //ftp_client_ops->path_file_name = (char *)path_file;
    memcpy(ftp_client_ops->path_file_name,path_file,strlen(path_file));
    /* Send file name to server */
    sprintf(cmd_buf,"STOR %s\r\n",file_name);
    if (ftp_sendcmd(sockfd, cmd_buf) >= FTP_SERVER_RESP_INVALID) {
        return FTP_SEND_CMD_ERROR;
    }
    return FTP_SUCCESS;
}

/**
 * @brief
 * @note
 * @param  *handle: ftp_ops handle
 * @param  *dump_data:
 * @param  dump_len:
 * @retval
 */
int ftp_client_dumpdata(void *handle,const char *dump_data,int dump_len)
{
    int write_len = 0;
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    int data_socketfd = ftp_client_ops->datasocket_fd;
#if FTP_USED_NONBLOCK
    ftp_data_used_nonblocking(data_socketfd, 0);
#endif
    write_len = lwip_write(data_socketfd,dump_data,dump_len);
    ftp_print(FTP_INFO,"%s-len:%d",__FUNCTION__,write_len);
    return write_len;
}

/**
 * @brief
 * @note
 * @param  *handle:struct ftp_ops handle
 * @param  *get_data_buffer:
 * @param  get_len:
 * @retval
 */
int fet_client_get_data(void *handle,char *get_data_buffer,int get_len)
{
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    int data_socketfd = ftp_client_ops->datasocket_fd;
    int recev_size = -1 ;
    recev_size = lwip_recv(data_socketfd, (void *)get_data_buffer, get_len, 0) ;
    return recev_size;
}

/**
 * @brief
 * @note
 * @param  *handle: struct ftp_ops handle
 * @param  *dump_file_name:
 * @retval
 */
int ftp_client_notice(void *handle,const char *dump_file_name)
{
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    return ftp_put_content(ftp_client_ops,dump_file_name);
}

/**
 * @brief
 * @note
 * @param  *handle: struct ftp_ops handle
 * @param  *get_file_name:
 * @retval
 */
int ftp_client_notice_get_file(void *handle,const char *get_file_name)
{
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    return ftp_get_content(ftp_client_ops, get_file_name);
}

/**
 * @brief
 * @note
 * @param  *handle: struct ftp_ops handle
 * @param  *file_name:
 * @retval
 */
int ftp_client_get_size(void *handle,const char *file_name)
{
    char buf[BUF32];
    char message_from_server[BUF128];
    int read_file_size = 0;
    //char *file_size;
    int no_of_bytes;/* number of bytes sent or received from server */
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    memset(message_from_server,0,BUF128);
    memset(buf,0,BUF32);
    struct timeval tm;/* time structure to set time wait for receive buffer */
    /* Set time boundation on receive buffer */
    tm.tv_sec = 3;
    tm.tv_usec = 0;
    lwip_setsockopt(ftp_client_ops->socket_fd, SOL_SOCKET, SO_RCVTIMEO,(char *)&tm,sizeof(tm));
    /* Read the upload file size */
    sprintf(buf,"SIZE %s\r\n",file_name);
    lwip_send(ftp_client_ops->socket_fd, buf, strlen(buf),0);
    ftp_print(FTP_INFO,"%s",buf);
    while((no_of_bytes = lwip_recv(ftp_client_ops->socket_fd,message_from_server,BUF128,0)) > 0)
    {
        message_from_server[no_of_bytes] = '\0';
        ftp_print(FTP_INFO,"%s",message_from_server);
        if (parse_from_message(message_from_server) == FTP_SERVER_RESP_213) {
            read_file_size = atoi(message_from_server+4);
            break;
        }
    }
    return read_file_size;
}

/**
 * @brief
 * @note
 * @param  *handle: struct ftp_ops handle
 * @param  *dumppathfile:
 * @retval
 */
int ftp_client_get_info(void *handle,const char *dumppathfile)
{
    char cmd_buf[BUF64];
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    uint32_t sockfd = ftp_client_ops->socket_fd;

    memset(cmd_buf,0,BUF64);

    sprintf(cmd_buf,"PWD\r\n");
    if (ftp_sendcmd(sockfd, cmd_buf) >= FTP_SERVER_RESP_INVALID) {
        return FTP_SEND_CMD_ERROR;
    }
    /* System type(Server) */
    sprintf(cmd_buf,"SYST\r\n");
    if (ftp_sendcmd(sockfd, cmd_buf) >= FTP_SERVER_RESP_INVALID) {
        return FTP_SEND_CMD_ERROR;
    }
    return FTP_SUCCESS;
}

/**
 * @brief
 * @note
 * @param  *handle: struct ftp_ops handle
 * @param  *server_addr:
 * @param  port:
 * @retval
 */
int ftp_connect_server(void *handle,const char *server_addr,int port)
{
    char message_from_server[BUF512];
    int no_of_bytes;
    char *ip_address = NULL;

    memset(message_from_server,0,BUF512);
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    if (server_addr == NULL) {
        ftp_print(FTP_ERROR,"FTP server is NULL!");
        return FTP_PTR_NULL;
    }
    ip_address = IsIpaddress((char *)server_addr);
    if (ip_address==NULL) {
        ftp_print(FTP_ERROR,"ipaddress == NULL\r\n");
        return FTP_PTR_NULL;
    }
    //create socket
    int sockfd = lwip_socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        ftp_print(FTP_ERROR,"socket error\n");
        return FTP_SOCKET_ERROR;
    }
    ftp_client_ops->socket_fd = sockfd;
    memcpy(ftp_client_ops->server_ip,ip_address,BUF32);
    //server address
    struct sockaddr_in servaddr;
    memset(&servaddr, 0,sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = inet_addr(ip_address);
    servaddr.sin_port = lwip_htons(port);
    //connect server
    int ret = lwip_connect(ftp_client_ops->socket_fd, (struct sockaddr*)&servaddr, sizeof(servaddr));
    if (ret < 0) {
        ftp_print(FTP_ERROR,"connect error\n");
        lwip_close(ftp_client_ops->socket_fd);
        return FTP_CONNECT_ERROR;
    }
    /* Receive message from server "Server will send 220" */
    while ((no_of_bytes = lwip_recv(ftp_client_ops->socket_fd,message_from_server,BUF512,0)) > 0) {
        message_from_server[no_of_bytes] = '\0';
        ftp_print(FTP_INFO,"%s",message_from_server);
        if (parse_from_message(message_from_server) == FTP_SERVER_RESP_220) {
            return FTP_SUCCESS;
        } else if (parse_from_message(message_from_server) == FTP_SERVER_RESP_421) {
            return FTP_RECEV_MSG_ERROR;
        }
    }
    return FTP_SUCCESS;
}

/**
 * @brief
 * @note
 * @param  *handle: struct ftp_ops handle
 * @param  *username: username login ftp
 * @param  *password: password of username
 * @retval
 */
int ftp_login(void *handle,const char *username,const char *password)
{
    char message_from_server[BUF128];
    char buf[BUF32] ;
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    int sock = ftp_client_ops->socket_fd;
    memset(message_from_server,0,BUF128);
    memset(buf,0,BUF32);

    if (username == NULL) {
        username = DEFAULT_USERNAME;
        password = DEFAULT_PASSWORD;
    }
    sprintf(buf,"USER %s\r\n",username);
    ftp_print(FTP_INFO,"%s",buf);
    int     result;

    result = ftp_sendcmd( sock, buf );
    if ( result == FTP_SERVER_RESP_230 ) {
        return FTP_SUCCESS;
    } else if ( result == FTP_SERVER_RESP_331 ) {
        sprintf( buf, "PASS %s\r\n", password );
        if ( ftp_sendcmd( sock, buf ) != FTP_SERVER_RESP_230 ) {
            return FTP_SEND_CMD_ERROR;
        }
        return FTP_SUCCESS;
    } else {
        return FTP_RECEV_MSG_ERROR;
    }
}
/**
 * @brief
 * @note
 * @param  c_sock:
 * @retval
 */
int ftp_quit( int c_sock)
{
    int re = 0;
    re = ftp_sendcmd( c_sock, "QUIT\r\n" );
    return re;
}

/**
 * @brief
 * @note
 * @param  *handle:
 * @retval None
 */
void ftp_disconnect(void *handle)
{
    char message_from_server[BUF128];
    char buf[BUF32];
    struct ftp_ops *ftp_client_ops = (struct ftp_ops *)handle;
    memset(message_from_server,0,BUF128);
    memset(buf,0,BUF32);
    struct timeval tm;/* time structure to set time wait for receive buffer */
    /* Set time boundation on receive buffer */
    tm.tv_sec = 3;
    tm.tv_usec = 0;
    lwip_setsockopt(ftp_client_ops->socket_fd, SOL_SOCKET, SO_RCVTIMEO,(char *)&tm,sizeof(tm));
    ftp_print(FTP_WARN,"%s from %s",__FUNCTION__,ftp_client_ops->server_ip);
    lwip_close(ftp_client_ops->datasocket_fd);
    lwip_close(ftp_client_ops->socket_fd);
}

/**
 * @brief
 * @note
 * @param  *handle:
 * @retval None
 */
void ftp_client_free(void *handle)
{
    if (handle!=NULL) {
        free(handle);
        handle = NULL;
    }
}

/**
 * @brief
 * @note
 * @retval handle
 */
void *ftp_client_init(void)
{
    struct ftp_ops *ftp_client_ops;
    ftp_client_ops = (struct ftp_ops *)malloc(sizeof(struct ftp_ops));
    if (!ftp_client_ops) {
        ftp_print(FTP_ERROR,"%s error!",__FUNCTION__);
        return NULL;
    }
    memset(ftp_client_ops,0,sizeof(struct ftp_ops));
    return (void *)ftp_client_ops;
}
