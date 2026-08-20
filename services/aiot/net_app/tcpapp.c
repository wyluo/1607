#include <stdio.h>
#include "api.h"

#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/tcp.h"
#include "lwip/udp.h"
#include "lwip/dns.h"
#include "lwip/sockets.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "cmsis_os.h"
#include "net_debug.h"
#include "net_defs.h"

#define TCP_SERVER_PORT 6001
#define UDP_SERVER_PORT 6501
#define RECV_BUFFER_SIZE 2048

int tcp_link(char *ip, uint16_t port)
{
    int socket_c, err;
    struct sockaddr_in addr;

    printk(KERN_DEBUG, "enter %s\n", __FUNCTION__);
    addr.sin_family = AF_INET;
    addr.sin_len = sizeof(struct sockaddr_in);
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip);

    socket_c = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_c < 0) {
        printk(KERN_ERR, "get socket err:%d", errno);
        return  - 1;
    }

    err = connect(socket_c, (struct sockaddr*) &addr, sizeof(struct sockaddr_in));
    if (err ==  - 1) {
        printk(KERN_ERR, "tcp link err:%d\n", errno);
        closesocket(socket_c);
        return  - 1;
    }
    err = 1;
    if (setsockopt(socket_c, SOL_SOCKET, SO_KEEPALIVE, &err, sizeof(int)) ==  - 1)
        printk(KERN_ERR, "SO_KEEPALIVE err\n");

    printk(KERN_DEBUG, "tcp link ok\n");
    return socket_c;
}

int udp_link(char *ip, uint16_t port)
{
    int socket_c;
    struct sockaddr_in addr;
    printk(KERN_DEBUG, "enter %s\n", __FUNCTION__);

    socket_c = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_c < 0) {
        printk(KERN_ERR, "get socket err:%d", errno);
        return  - 1;
    }

    bzero(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip);
    printk(KERN_DEBUG, "udp connect ip:%s,port:%d \n", ip, port);
    if(connect(socket_c, (struct sockaddr* )&addr, sizeof(addr)) < 0) {
        printk(KERN_ERR, "udp connect failed\n");
        return -1;
    }
    printk(KERN_DEBUG, "udp create ok\n");
    return socket_c;
}


uint8_t udp_data[RECV_BUFFER_SIZE];
void udp_server_handler_rx(void *arg)
{
    int socket_s = -1;
    uint32 start_tick = 0;
    uint32 end_tick = 0;
    uint32 tmp_tick = 0;
    uint32 rx_rate_kbps = 0;
    int32 bytes_received = 0;
    uint32 bytes_recv_total = 0;
    uint32 seqnum = 0;

    socket_s = (int)arg;
    struct sockaddr_in addr_c;
    int addr_c_len = sizeof(addr_c);
    printk(KERN_DEBUG, "enter udp_server_handler_rx \n");
    while (1) {
        if (0 == start_tick) {
            start_tick = hal_fast_sys_timer_get();
            end_tick = start_tick + MS_TO_FAST_TICKS(1000);
        }

        tmp_tick = hal_fast_sys_timer_get();
        if (tmp_tick < end_tick) {
            bytes_recv_total += bytes_received;
        } else {
            rx_rate_kbps = bytes_recv_total*8/1024;
            printk(KERN_DEBUG, "recv udp data : %u.0 - %u.0 sec,Transfer %4d KBytes,Bandwidth %5u Kbits/sec,from (%s , %d) \n", seqnum,seqnum+1,
                    bytes_recv_total/1024,rx_rate_kbps, inet_ntoa(addr_c.sin_addr),ntohs(addr_c.sin_port));

            //restart calc rate
            start_tick = 0;
            seqnum++;
            bytes_recv_total = bytes_received;
        }

        bzero(udp_data, sizeof(udp_data));
        bytes_received = recvfrom(socket_s, udp_data, sizeof(udp_data), 0, (struct sockaddr *)&addr_c, (socklen_t *)&addr_c_len);
        if (bytes_received <= 0) {
            if(bytes_received == 0) {
                printk(KERN_DEBUG, "client close connection.\n");
            } else {
                printk(KERN_ERR, "received failed, recv ret:%d\n", bytes_received);
            }

            close(socket_s);
            break;
        }
    }
    sys_thread_exit();
}

int udp_create_server(uint16_t port)
{
    int socket_c, err;
    int n = 1;
    struct sockaddr_in addr;

    printk(KERN_DEBUG, "enter %s\n", __FUNCTION__);

    socket_c = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_c < 0) {
        printk(KERN_ERR, "get socket err:%d \n", errno);
        return  -1;
    };

    bzero(&addr,sizeof(struct sockaddr_in));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    err = bind(socket_c, (struct sockaddr*) &addr, sizeof(struct sockaddr_in));
    if (err ==  -1) {
        close(socket_c);
        return  -1;
    }
    printk(KERN_DEBUG, "bind ret:%d  LOCAL IP:%s PORT:%d \n", err, inet_ntoa(addr.sin_addr), ntohs(addr.sin_port));

    // receive broadcast
    err = setsockopt(socket_c, SOL_SOCKET, SO_BROADCAST, (char *) &n, sizeof(n));
    if (err == -1) {
        printk(KERN_ERR, "SO_BROADCAST ret:%d", err);
        close(socket_c);
        return -1;
    }
    printk(KERN_DEBUG, "UDPServer Waiting for client on port %d...\n", port);
    sys_thread_new(NULL, udp_server_handler_rx, (void *)socket_c, 2048, osPriorityHigh);
    printk(KERN_DEBUG, "server ok:%d \n", socket_c);
    return socket_c;
}

void tcp_create_server(void *arg)
{
    u32_t sin_size;
    int sock, connected;
    struct sockaddr_in server_addr, client_addr;
    int stop = 0;
    uint32 start_tick = 0;
    uint32 end_tick = 0;
    uint32 tmp_tick = 0;
    uint32 rx_rate_kbps = 0;
    int32 bytes_received = 0;
    uint32 bytes_recv_total = 0;
    uint32 seqnum = 0;
#if LWIP_SO_SNDRCVTIMEO_NONSTANDARD
    int interval = 5000; //ms
#else
    //struct timeval interval;
    //interval.tv_sec = 5;
    //interval.tv_usec = 0;
#endif
    uint8 *recv_data = malloc(RECV_BUFFER_SIZE);

    if (recv_data == NULL) {
        return ;
    }

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        printk(KERN_ERR, "Socket error\n");
        goto exit;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(TCP_SERVER_PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    memset(&(server_addr.sin_zero),0, sizeof(server_addr.sin_zero));

    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(struct sockaddr)) == -1)	{
        printk(KERN_ERR, "Unable to bind\n");
        goto exit;
    }

    if (listen(sock, 5) == -1) {
        printk(KERN_ERR, "Listen error\n");
        goto exit;
    }

    while (1) {
        printk(KERN_INFO, "TCPServer Waiting for client on port %d...\n", TCP_SERVER_PORT);
        while (stop != 1) {
            sin_size = sizeof(struct sockaddr_in);
            connected = accept(sock, (struct sockaddr *)&client_addr, &sin_size);
            if (connected == -1) {
                printk(KERN_ERR, "accept error\n");
                osDelay(1);
                continue;
            } else {
                stop = 1;
            }
            printk(KERN_INFO, "accept from (%s , %d) \n", inet_ntoa(client_addr.sin_addr),ntohs(client_addr.sin_port));
        }
        stop = 0;

        // setsockopt(connected, SOL_SOCKET, SO_RCVTIMEO, (char *)&interval, sizeof(interval));
        /* client recv */
        while (1) {
            if (0 == start_tick) {
                start_tick = hal_fast_sys_timer_get();
                end_tick = start_tick + MS_TO_FAST_TICKS(1000);
            }

            tmp_tick = hal_fast_sys_timer_get();
            if (tmp_tick < end_tick) {
                bytes_recv_total += bytes_received;
            } else {
                rx_rate_kbps = bytes_recv_total*8/1024;
                printk(KERN_INFO, "recv tcp data : %u.0 - %u.0 sec,Transfer %4d KBytes,Bandwidth %5u Kbits/sec,from (%s , %d) \n", seqnum,seqnum+1,bytes_recv_total/1024,rx_rate_kbps, inet_ntoa(client_addr.sin_addr),ntohs(client_addr.sin_port));
                //restart calc rate 
                start_tick = 0;
                seqnum ++;
                bytes_recv_total = bytes_received;
            }

            bytes_received = recv(connected, recv_data, RECV_BUFFER_SIZE, 0);
            if (bytes_received <= 0) {
                if (bytes_received == 0) {
                    printk(KERN_INFO, "client close connection.\n");
                } else {
                    printk(KERN_ERR, "recv ret:%d, received failed, server close connection.\n", bytes_received);
                }

                lwip_close(connected);
                start_tick = 0;
                bytes_received = 0;
                bytes_recv_total = 0;
                break;
            }
        }
    }

exit:
    if (sock != -1)
        lwip_close(sock);	
    free(recv_data);
    sys_thread_exit();
    return;
}

void test_tcp_rx(void)
{
    sys_thread_new("tcp_rx", tcp_create_server, NULL, 2048, osPriorityHigh);
}

uint32 get_used_mem(void);
#define TEST_TCP_TX_BURST_CNT	5
void test_tcp_tx(int argc, char *argv[])
{
    int sock_id = -1;
    char *addr = argv[1];
    int port = atoi(argv[2]);
    int timer = (1000 * atoi(argv[3]));
    uint32 buf_size = 1460;
#if LWIP_SO_SNDRCVTIMEO_NONSTANDARD
    int interval = 5000; //ms
#else
    struct timeval interval;
    interval.tv_sec = 5;
    interval.tv_usec = 0;
#endif
    uint8 *recv_data = malloc(RECV_BUFFER_SIZE);

    if (recv_data == NULL) {
        return;
    }

    do {
        uint32 start_tick = 0;
        uint32 end_tick = 0;
        uint32 tmp_tick = 0;
        
        uint32 tx_rate_kbps = 0;
        uint32 seqnum = 0;
        uint32 total_num = 0;
        uint8_t tx_burst = TEST_TCP_TX_BURST_CNT;
        
        printk(KERN_DEBUG, "Tcp connected %s port %d\n", addr, port);
        sock_id = tcp_link(addr, port);
        if (sock_id >= 0) {
            setsockopt(sock_id, SOL_SOCKET, SO_SNDTIMEO, (char *)&interval, sizeof(interval));
            
            int timestamp = FAST_TICKS_TO_MS(hal_fast_sys_timer_get());
            while (1) {
                if (0 == start_tick) {
                    start_tick = hal_fast_sys_timer_get();
                    end_tick = start_tick + MS_TO_FAST_TICKS(1000);
                }

                tmp_tick = hal_fast_sys_timer_get();
                if (tmp_tick < end_tick) {
                    total_num++;
                } else {
                    tx_rate_kbps = total_num*buf_size*8/1024;    
                    printk(KERN_INFO, "send tcp data : %u.0 - %u.0 sec,Transfer %4d KBytes,Bandwidth %5u Kbits/sec,from (%s , %d) ", seqnum,seqnum+1,total_num*buf_size/1024,tx_rate_kbps, addr, port);
                //	printk(KERN_DEBUG, "get used memory:%d.", get_used_mem());
                    //restart calc rate 
                    start_tick = 0;
                    seqnum++;
                    total_num = 1;
                }

                if (lwip_write(sock_id, recv_data,buf_size) < 0)
                    break;

                if (--tx_burst == 0) {
                    osDelay(1);
                    tx_burst = TEST_TCP_TX_BURST_CNT;
                }

                if(FAST_TICKS_TO_MS(hal_fast_sys_timer_get()) - timestamp > timer)
                    break;
            }

            printk(KERN_DEBUG, "Tcp disconnected\n");
            lwip_close(sock_id);
        }else {
            osDelay(3000);
        }
    } while (0);
    free(recv_data);
}

uint32 get_used_heap(void);
void display_time_inTick(uint8 id);
void socket_test_tasklet_handler(void const *argument)
{
    int sock_id = *(int*)argument;
    uint32 start_tick = 0;
    uint32 tmp_tick = 0;
    uint32 print_tick = 0;
    uint32 d_rate = 0;
    uint32 s_rate = 0;
    uint16 tmp_len = 0;
    uint32 rcv_count = 0;
    uint32 tmp_count = 0;
    uint32 time_tot = 0;
    uint8 *recv_data = malloc(RECV_BUFFER_SIZE);

    if (recv_data == NULL) {
        return;
    }

    printk(KERN_DEBUG, "socket_test_tasklet_handler, enter. sock_id=%d\n\r",sock_id);
    while(1) {
        tmp_len = lwip_recv(sock_id, recv_data, RECV_BUFFER_SIZE, 0);
        if((0 == start_tick)) {
            start_tick = hal_sys_timer_get();
        }

        rcv_count += tmp_len;
        if(rcv_count > 0xafffffff) {
            time_tot += tmp_tick/1000;
            start_tick = 0;
            tmp_tick = 0;
            print_tick = 0;
            rcv_count = 0;			
        }
        tmp_tick = hal_sys_timer_get();
        if(tmp_tick - print_tick > 16000) {
            tmp_tick -= start_tick;
            print_tick = hal_sys_timer_get();
            tmp_tick = TICKS_TO_MS(tmp_tick);

            if(tmp_tick > 0) {
                d_rate = rcv_count/tmp_tick;
                s_rate = (rcv_count - tmp_count)/1000;

                tmp_count = rcv_count;
            
                TRACE(0, "recv: %u bytes ,time %d s , rate: %d K/s, last second rate: %d K/s ",rcv_count,tmp_tick/1000 + time_tot,d_rate, s_rate); 
            }
        }
    }

    free(recv_data);
    osThreadExit();
}

osThreadDef(socket_test_tasklet_handler, osPriorityHigh, 1, 0x1000, "sock_test");

void socket_test_tasklet_init(int* socket_id)
{
    printk(KERN_DEBUG, "socket_test_tasklet_init!!\n\r");
    osThreadCreate(osThread(socket_test_tasklet_handler), socket_id);
}

void test_udp_rx(void)
{
    udp_create_server(UDP_SERVER_PORT);
}

void test_udp_tx(int argc, char *argv[])
{
    int socket_c =-1;
    char *addr = argv[1];
    int port = atoi(argv[2]);
    uint32 buf_size = 1000;
    uint8 *recv_data = malloc(RECV_BUFFER_SIZE);

    if (recv_data == NULL) {
        return;
    }

    while (1) {
        uint32 start_tick = 0;
        uint32 end_tick = 0;
        uint32 tmp_tick = 0;

        uint32 tx_rate_kbps = 0;
        uint32 seqnum = 0;
        uint32 total_num = 0;

        socket_c = udp_link(addr, port);
        if(socket_c >= 0) {
            printk(KERN_INFO, "udp connected addr %s port %d\n",addr,port);
            while (1) {
                if(0 == start_tick) {
                    start_tick = hal_fast_sys_timer_get();
                    end_tick = start_tick + MS_TO_FAST_TICKS(1000);
                }

                tmp_tick = hal_fast_sys_timer_get();
                if (tmp_tick < end_tick) {
                    total_num++;
                } else {
                    tx_rate_kbps = total_num*buf_size*8/1024;
                    printk(KERN_INFO, "send udp data : %u.0 - %u.0 sec,Transfer %4d KBytes,Bandwidth %5u Kbits/sec,from (%s , %d) ", seqnum,seqnum+1,total_num*buf_size/1024,tx_rate_kbps, addr, port);
                    //restart calc rate 
                    start_tick = 0;
                    seqnum++;
                    total_num = 1;
                }

                if (lwip_write(socket_c, recv_data, buf_size) < 0) {
                    break;
                }
                osDelay(1);
            }
            lwip_close(socket_c);
            printk(KERN_DEBUG, "udp disconnected\n");
        }
    }
    free(recv_data);
}
