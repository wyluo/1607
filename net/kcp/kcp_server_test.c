#include "cmsis_os.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "net_memory.h"
#include "net_system.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "lwip/tcpip.h"
#include "lwip/tcp.h"
#include "lwip/udp.h"

#include "ikcp.h"
#include "lwip/sockets.h"
#include "bwifi_interface.h"
#include <sys/time.h>

typedef struct {
    unsigned char *ipstr;
    int port;
    ikcpcb *pkcp;
    int sockfd;
    struct sockaddr_in addr;//存放服务器的结构体
	struct sockaddr_in ClientAddr;
    char buff[488];//存放收发的消息
}kcpObj;

kcpObj kcp_recv;


void kcp_log_output(const char *log, struct IKCPCB *kcp, void *user)
{
    TRACE(0, "%s" , log);
}

static inline void itimeofday(long *sec, long *usec)
{
    struct timeval time;
    gettimeofday(&time, NULL);
    if (sec)
        *sec = time.tv_sec;
    if (usec)
        *usec = time.tv_usec;
}

static inline IINT64 iclock64(void)
{
    long s, u;
    IINT64 value;
    itimeofday(&s, &u);
    value = ((IINT64)s) * 1000 + (u / 1000);
    return value;
}

static inline IUINT32 iclock()
{
    // return (IUINT32)(iclock64() & 0xfffffffful);
    return osKernelGetTickCount();
}

int udpOutPut(const char *buf, int len, ikcpcb *kcp, void *user)
{
    kcpObj *kcp_recv = (kcpObj *)user;
    sendto(kcp_recv->sockfd, buf, len, 0,(struct sockaddr *) &kcp_recv->ClientAddr,sizeof(struct sockaddr_in));
    return 0;
}

int kcp_send_init(kcpObj *kcp_recv)
{
    kcp_recv->sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if(kcp_recv->sockfd < 0)
    {
        TRACE(0, "socket error!");
        return -1;
    }

    bzero(&kcp_recv->addr, sizeof(kcp_recv->addr));

    //设置服务器ip、port
    kcp_recv->addr.sin_family=AF_INET;
    kcp_recv->addr.sin_addr.s_addr = htonl(INADDR_ANY);
    kcp_recv->addr.sin_port = htons(kcp_recv->port);

    TRACE(0, "[kcp]sockfd = %d  port = %d\n",kcp_recv->sockfd,kcp_recv->port);
    if (bind(kcp_recv->sockfd, (struct sockaddr *)&(kcp_recv->addr), sizeof(struct sockaddr_in)) < 0)
    {
        TRACE(0, "[kcp]bind ERROR");
        return -1;
    }
    return 0;
}

void recv_loop(const void *arg)
{
    uint32_t start_tick = 0;
    uint32_t end_tick = 0;
    uint32_t tmp_tick = 0;
    int32_t bytes_received = 0;
    uint32_t bytes_recv_total = 0;
    uint32_t rx_rate_kbps = 0;
    uint32_t seqnum = 0;
    uint32_t recv_number = 0;
    uint32_t udp_recv = 0;
    char buf[2048]={0};
    unsigned int len = sizeof(struct sockaddr_in);
    int n;

    while(1)
    {
        ikcp_update(kcp_recv.pkcp, iclock());//不是调用一次两次就起作用，要loop调用 iclock传的是系统时钟
        while(1)
        {
            n = recvfrom(kcp_recv.sockfd, buf, sizeof(buf), MSG_DONTWAIT, (struct sockaddr *) &kcp_recv.ClientAddr, &len);
            if(n < 0)
            {
                break;
            }
            else{
                ikcp_input(kcp_recv.pkcp, buf, n);
                TRACE(0, "recvfrom_succ!!!! n=%d udp_recnt=%d\n",n,++udp_recv);
            }
            ikcp_update(kcp_recv.pkcp, iclock());//不是调用一次两次就起作用，要loop调用 iclock传的是系统时钟
            while(1)
            {
                if (0 == start_tick) {
                    start_tick = hal_fast_sys_timer_get();
                    end_tick = start_tick + MS_TO_FAST_TICKS(1000);
                }

                tmp_tick = hal_fast_sys_timer_get();
                if (tmp_tick < end_tick) {
                    bytes_recv_total += bytes_received;
                } else {
                    rx_rate_kbps = bytes_recv_total*8/1024;
                    TRACE(0, "recv kcp data : %u.0 - %u.0 sec,Transfer %4d KBytes,Bandwidth %5u Kbits/sec,from (%s , %d) \n", seqnum,seqnum+1,bytes_recv_total/1024,rx_rate_kbps, inet_ntoa(kcp_recv.ClientAddr.sin_addr),ntohs(kcp_recv.ClientAddr.sin_port));//from (%s , %d)
                    //restart calc rate
                    start_tick = 0;
                    seqnum++;
                    bytes_recv_total = bytes_received;
                }

                bytes_received = ikcp_recv(kcp_recv.pkcp, buf, n);
                if (bytes_received < 0) {
                    bytes_received = 0;
                    break;
                }
                TRACE(0, "[kcp!!!]ikcp_recv size= %d  received_time is %d total %d\n",n,++recv_number,bytes_recv_total);//buf =%s
            }
        }
    }
}

osThreadDef(recv_loop, osPriorityAboveNormal, 1, (10* 1024), "kcp_recv");
void kcp_server_test_main(void)
{
    while (BWIFI_STATUS_GOT_IP != bwifi_get_current_status() )
    {
        TRACE(0,"using at to conn wifi!!!");
        osDelay(2000);
    }

    bzero(kcp_recv.buff, sizeof(kcp_recv.buff));
    char Msg[] = "Server:Hello!"; //与client后续交互
    memcpy(kcp_recv.buff, Msg, sizeof(Msg));

    ikcpcb *kcp = ikcp_create(0x1, (void *)&kcp_recv); //创建kcp对象把kcp_recv传给kcp的user变量
    kcp->output = udpOutPut;//设置kcp对象的发送回调函数，用udp的发送函数
    //kcp->writelog = kcp_log_output;
    //kcp->logmask = ( IKCP_LOG_INPUT | IKCP_LOG_RECV | IKCP_LOG_IN_ACK | IKCP_LOG_IN_WINS);
    ikcp_nodelay(kcp, 1, 10, 2, 1);//1, 10, 2, 1
    ikcp_wndsize(kcp, 128, 128);
    kcp->stream = 1;//开启流模式
    ikcp_setmtu(kcp, 1500);
    kcp->rx_minrto = 10;
    int port = 12564;
    kcp_recv.port = port;
    kcp_recv.pkcp = kcp;

    kcp_send_init(&kcp_recv); //服务器初始化套接字
    net_sysfreq_req(NET_SYSFREQ_USER_APP_0, HAL_CMU_FREQ_390M);

    static osThreadId ikcp_recv_tid;
    ikcp_recv_tid = osThreadCreate(osThread(recv_loop), NULL);
    if (ikcp_recv_tid == NULL)
    {
        TRACE(0,"%s %d fail to create kcp_recv task", __func__, __LINE__);
        return;
    }
}
//#endif