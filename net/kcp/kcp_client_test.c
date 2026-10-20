//#ifdef KCP_CLIENT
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
    char *ipstr;
    int port;
    ikcpcb *pkcp;
    int sockfd;
    struct sockaddr_in addr;//存放服务器的结构体
    char buff[2000];//存放收发的消息
}kcpcObj;

kcpcObj kcp_send;

void kcpc_log_output(const char *log, struct IKCPCB *kcp, void *user)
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

int send_udpOutPut(const char *buf, int len, ikcpcb *kcp, void *user)
{

    kcpcObj *kcp_send = (kcpcObj *)user;
    sendto(kcp_send->sockfd, buf, len, 0, (struct sockaddr *)&kcp_send->addr, sizeof(struct sockaddr_in));
    return 0;
}

int init(kcpcObj *kcp_send)
{
    kcp_send->sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if(kcp_send->sockfd < 0)
    {
        TRACE(0, "socket error!");
        return -1;
    }

    bzero(&kcp_send->addr, sizeof(kcp_send->addr));

    //设置服务器ip、port
    kcp_send->addr.sin_family = AF_INET;
    kcp_send->addr.sin_addr.s_addr = inet_addr((char *)kcp_send->ipstr);
    kcp_send->addr.sin_port = htons(kcp_send->port);

    TRACE(0, "[kcp]sockfd = %d  port = %d\n",kcp_send->sockfd,kcp_send->port);
    return 0;
}

void send_loop(const void *arg)
{
    char buf[1024]={0};
    unsigned int len = sizeof(struct sockaddr_in);
    int n,ret;
    while(1)
    {
        ikcp_send(kcp_send.pkcp, kcp_send.buff, strlen(kcp_send.buff)+1);
        //hal_sys_timer_delay(US_TO_TICKS(500));
        osDelay(1);
        ikcp_update(kcp_send.pkcp, iclock()); //不是调用一次两次就起作用，要loop调用

        while (1)
        {
            n = recvfrom(kcp_send.sockfd, buf, sizeof(buf), MSG_DONTWAIT, (struct sockaddr *)&kcp_send.addr, &len);
            if(n < 0)
                break;
            //预接收数据:调用ikcp_input将裸数据交给KCP，这些数据有可能是KCP控制报文，并不是我们要的数据。
            //kcp接收到下层协议UDP传进来的数据底层数据buffer转换成kcp的数据包格式
            ikcp_input(kcp_send.pkcp, buf, n);
            //TRACE(0, "recvfrom_succ!!!! n=%d\n",n);
        }
        ikcp_update(kcp_send.pkcp, iclock());
        while(1)
        {
            ret =ikcp_recv(kcp_send.pkcp, buf, n);
            if (ret < 0) //检测ikcp_recv提取到的数据
            {
                //TRACE(0,"ikcp_recv ret = %d\n",ret);
                break;
            }
            //TRACE(0, "recvkcpsucc!!\n");
        }
    }
}

osThreadDef(send_loop, osPriorityAboveNormal, 1, (10*1024), "kcp_send");
void kcp_client_test_main(void)
{
    while (BWIFI_STATUS_GOT_IP != bwifi_get_current_status() )
    {
        TRACE(0,"using at to conn wifi!!!");
        osDelay(2000);
    }

    bzero(kcp_send.buff, sizeof(kcp_send.buff));
    char Msg[] = "ServerHello!Servver:Hefdsfddllo!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!ServerHello!Servver:Hello!er:Hello!Sllo!ServerHello!Servver:Hello!Sllo!Server:Hello!Sllo!llo!Server:Hello!Server!Hello!Sllo!Server:Hello!ServerServer:HelHello!Sllo!Server:Hello!Serverlo!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!Server:Hello!S!!!Server:Hello!Server:Hello!Server:Hello!vvServer:Hello!Server:Hello!Server:Hello!Server:Hello!Server:"; //与client后续交互
    memcpy(kcp_send.buff, Msg, sizeof(Msg));

    ikcpcb *kcp = ikcp_create(0x1, (void *)&kcp_send); //创建kcp对象把send传给kcp的user变量
    kcp->output = send_udpOutPut;//设置kcp对象的发送回调函数，用udp的发送函数
    //kcp->writelog = kcpc_log_output;
    //kcp->logmask = ( IKCP_LOG_INPUT | IKCP_LOG_RECV | IKCP_LOG_IN_ACK | IKCP_LOG_IN_WINS);
    ikcp_nodelay(kcp, 1, 10, 2, 1);//1, 10, 2, 1
    ikcp_wndsize(kcp, 128, 128);
        kcp->rx_minrto = 10;
    kcp->stream = 1;
    ikcp_setmtu(kcp, 1500);
    int port = 12564;
    kcp_send.port = port;
    kcp_send.ipstr = "192.168.31.91";
    kcp_send.pkcp = kcp;

    init(&kcp_send); //服务器初始化套接字
    net_sysfreq_req(NET_SYSFREQ_USER_APP_0, HAL_CMU_FREQ_390M);

    static osThreadId ikcp_send_tid;
    ikcp_send_tid = osThreadCreate(osThread(send_loop), NULL);
    if (ikcp_send_tid == NULL)
    {
        TRACE(0,"%s %d fail to create kcp_send task", __func__, __LINE__);
        return;
    }
}
//#endif