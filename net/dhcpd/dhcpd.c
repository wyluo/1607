/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#include "dhcpd.h"
#include "common_subr.h"
#include "lwip/api.h"
#include "lwip/udp.h"
#include "dhcpd_conf.h"
#include "leases.h"
// #include "uart_cmd.h"
#include "lwip/dhcp.h"
#include "lwip/sockets.h"
#include "lwip/netif.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"
#include "hal_trace.h"
#include "net_defs.h"

extern struct netif *p_netif_ap;
extern struct netif *p_netif_p2p;

static osThreadId dhcpd_thread_id;
static osSemaphoreId dhcpd_terminate_sem = NULL;
osSemaphoreDef(dhcpd_terminate_sem);
static bool dhcpd_running = false;
#define DHCPD_RECV_BUF_SIZE (512)
static u8_t dhcpd_recv_buf[DHCPD_RECV_BUF_SIZE];

static struct dhcpOfferedAddr leases[DHCPD_MAX_LEASES];
static struct dhcpd payload_out;
static struct server_config_t server_config;
static u32_t lan_ip;
static u32_t lan_mask;
static u32_t lan_start;
static u32_t lan_end;

int pass_wan_domain = 0;

// pickup what i want according to "code" in the packet, "dest" callback
unsigned char *dhcpd_pickup_opt(struct dhcpd *packet, int code, int dest_len, void *dest)
{
    int i, length;
    unsigned char *ptr;
    int over = 0, done = 0, curr = OPTION_FIELD;
    unsigned char len;

    ptr = packet->options;
    i = 0;
    length = 308;
    while (!done)
    {
        if (i >= length)
        {
            // printf( "Option fields too long.");
            return 0;
        }

        if (ptr[i + OPT_CODE] == code)
        {
            if (i + 1 + ptr[i + OPT_LEN] >= length)
                return 0;

            if (dest)
            {
                len = ptr[i + OPT_LEN];
                if (len > dest_len)
                {
                    // printf( "Option fields too long to fit in dest.");
                    return 0;
                }

                memcpy(dest, &ptr[i + OPT_DATA], (int)len);
            }

            return &ptr[i + OPT_DATA];
        }

        switch (ptr[i + OPT_CODE])
        {
            case DHCP_PADDING:
                i++;
                break;

            case DHCP_OPTION_OVER:
                if (i + 1 + ptr[i + OPT_LEN] >= length)
                    return 0;

                over = ptr[i + 3];
                i += ptr[OPT_LEN] + 2;
                break;

            case DHCP_END:
                if (curr == OPTION_FIELD && over & FILE_FIELD)
                {
                    ptr = packet->file;
                    i = 0;
                    length = 128;
                    curr = FILE_FIELD;
                }
                else if (curr == FILE_FIELD && over & SNAME_FIELD)
                {
                    ptr = packet->sname;
                    i = 0;
                    length = 64;
                    curr = SNAME_FIELD;
                }
                else
                {
                    done = 1;
                }
                break;

            default:
                i += ptr[OPT_LEN + i] + 2;
        }
    }

    return 0;
}

int dhcpd_add_option(unsigned char *ptr, unsigned char code, unsigned char len, void *data)
{
    int end;

    // Search DHCP_END
    end = 0;
    while (ptr[end] != DHCP_END)
    {
        if (ptr[end] == DHCP_PADDING)
            end++;
        else
            end += ptr[end + OPT_LEN] + 2; // 2 is opt_code and opt_len cost 2 bytes
    }

    if (end + len + 2 + 1 >= 308)
    {
        // printf( "Option 0x%02x cannot not fit into the packet!", code);
        return 0;
    }

    ptr += end; // rebuild pointer

    ptr[OPT_CODE] = code;
    ptr[OPT_LEN] = len; // bytes number of data stored in option
    memcpy(&ptr[OPT_DATA], data, len);

    // Reassign DHCP_END
    ptr += (len + 2);
    *ptr = DHCP_END;
    return (len + 2); // return this operation costs option bytes number
}

struct dhcpOfferedAddr *DHCPD_FindLeaseByYiaddr(struct in_addr yiaddr)
{
    unsigned int i;

    for (i = 0; i < server_config.max_leases; i++)
    {
        if (leases[i].yiaddr.s_addr == yiaddr.s_addr)
            return &leases[i];
    }
    return 0;
}

struct in_addr DHCPD_FindAddress()
{
    uint32_t addr;
    struct in_addr ret;
    struct dhcpOfferedAddr *lease = 0;
    for (addr = ntohl(server_config.start.s_addr);
         addr <= ntohl(server_config.end.s_addr);
         addr++)
    {
        // ie, xx.xx.xx.0 or xx.xx.xx.255 or itself
        if ((addr & 0xFF) == 0 ||
            (addr & 0xFF) == 0xFF ||
            (addr == ntohl(server_config.server.s_addr)))
        {
            continue;
        }
        ret.s_addr = ntohl(addr);
        if ((lease = DHCPD_FindLeaseByYiaddr(ret)) == 0)
        {
            return ret;
        }
    }
    ret.s_addr = 0;
    return ret;
}

struct dhcpOfferedAddr *DHCPD_FindLeaseByChaddr(uint8_t *chaddr)
{
    unsigned int i;

    for (i = 0; i < server_config.max_leases; i++)
    {
        if (memcmp(leases[i].chaddr, chaddr, 6) == 0)
            return &(leases[i]);
    }

    return NULL;
}

static void make_dhcpd_packet(struct dhcpd *packet, struct dhcpd *oldpacket, char type)
{
    uint32_t lease_time = server_config.lease;
    unsigned char *option = packet->options;

#ifndef DHCPD_DNS_SERVER_DISABLE
    char domain_name[255] = {0};
#endif

#ifdef DHCPD_NTP_SERVER_ENABLE
    struct in_addr ntp_servers[2];
#endif

    lease_time = htonl(lease_time);
    memset(packet, 0, sizeof(struct dhcpd));
    packet->op = BOOTREPLY;
    packet->htype = ETH_10MB;
    packet->hlen = ETH_10MB_LEN;
    packet->xid = oldpacket->xid;
    memcpy(packet->chaddr, oldpacket->chaddr, 16);
    packet->flags = 0x0; // force to static
    packet->ciaddr = oldpacket->ciaddr;
    packet->yiaddr = oldpacket->yiaddr;
    packet->siaddr = server_config.siaddr.s_addr;
    packet->giaddr = oldpacket->giaddr;
    packet->cookie = htonl(DHCP_MAGIC);
    packet->options[0] = DHCP_END;
    memcpy(packet->sname, server_config.sname, 6);
    dhcpd_add_option(option, DHCP_MESSAGE_TYPE, sizeof(type), &type);
    dhcpd_add_option(option, DHCP_SERVER_ID, sizeof(server_config.server.s_addr), &server_config.server.s_addr);
    dhcpd_add_option(option, DHCP_LEASE_TIME, sizeof(lease_time), &lease_time);
    dhcpd_add_option(option, DHCP_SUBNET, sizeof(server_config.mask.s_addr), &server_config.mask.s_addr);
    dhcpd_add_option(option, DHCP_ROUTER, sizeof(server_config.server.s_addr), &server_config.server.s_addr);

#ifndef DHCPD_DNS_SERVER_DISABLE
    dhcpd_add_option(option, DHCP_DNS_SERVER, sizeof(server_config.server.s_addr), &server_config.server.s_addr);
    memcpy(domain_name, DEFAULT_DOMAIN, sizeof(DEFAULT_DOMAIN));
    dhcpd_add_option(option, DHCP_DOMAIN_NAME, strlen(domain_name), domain_name);
#endif

#ifdef DHCPD_NTP_SERVER_ENABLE
    inet_aton(DEFAULT_NTPSERVER1, &ntp_servers[0]);
    inet_aton(DEFAULT_NTPSERVER2, &ntp_servers[1]);
    dhcpd_add_option(option, DHCP_NTP_SERVER, sizeof(ntp_servers), ntp_servers);
#endif
}

static int discover(struct dhcpd *packetinfo)
{
    struct in_addr addr;
    int8_t i = 0;
    struct dhcpOfferedAddr *lease;
    if (memcmp(packetinfo->chaddr, "\x00\x00\x00\x00\x00\x00", 6) == 0 ||
        memcmp(packetinfo->chaddr, "\xff\xff\xff\xff\xff\xff", 6) == 0)
    {
        return -1;
    }
    if ((lease = DHCPD_FindLeaseByChaddr(packetinfo->chaddr)) == NULL)
    {
        addr = DHCPD_FindAddress();

        TRACE(0, "%s 0x%x.", __func__, addr.s_addr);

        while ((leases[i].yiaddr.s_addr) != 0)
        {
            i++;
            if (i == DHCPD_MAX_LEASES)
            {
                TRACE(0, "%s no free leases.", __func__);
                return -1;
            }
        }

        TRACE(0, "%s i=%d..", __func__, i);
        MEMCPY(leases[i].chaddr, packetinfo->chaddr, 6);
        leases[i].yiaddr = addr;
        packetinfo->yiaddr = addr.s_addr;
        lease = &(leases[i]);
    }

    memset(&payload_out, 0, sizeof(struct dhcpd));
    make_dhcpd_packet(&payload_out, packetinfo, DHCPOFFER);
    payload_out.yiaddr = lease->yiaddr.s_addr;

    return 0;
}

static int request(struct dhcpd *packetinfo)
{
    uint32_t lease_time = server_config.lease;
    char type;
    unsigned char *option = payload_out.options;

#ifndef DHCPD_DNS_SERVER_DISABLE
    char domain_name[255] = {0};
#endif

    lease_time = htonl(lease_time);

    memset(&payload_out, 0, sizeof(struct dhcpd));
    struct dhcpOfferedAddr *lease;
    if ((lease = DHCPD_FindLeaseByChaddr(packetinfo->chaddr)) != NULL)
    {
        type = DHCPACK;
        payload_out.op = BOOTREPLY;
        payload_out.htype = ETH_10MB;
        payload_out.hlen = ETH_10MB_LEN;
        payload_out.xid = packetinfo->xid;
        memcpy(payload_out.chaddr, packetinfo->chaddr, 16);
        payload_out.flags = 0x0; // force to static
        payload_out.ciaddr = packetinfo->ciaddr;
        payload_out.siaddr = server_config.siaddr.s_addr;
        payload_out.giaddr = packetinfo->giaddr;
        payload_out.cookie = htonl(DHCP_MAGIC);
        payload_out.options[0] = DHCP_END;
        payload_out.yiaddr = lease->yiaddr.s_addr;
        dhcpd_add_option(option, DHCP_MESSAGE_TYPE, sizeof(type), &type);
        dhcpd_add_option(option, DHCP_SERVER_ID, sizeof(server_config.server.s_addr), &server_config.server.s_addr);
        dhcpd_add_option(option, DHCP_LEASE_TIME, sizeof(lease_time), &lease_time);
        dhcpd_add_option(option, DHCP_SUBNET, sizeof(server_config.mask.s_addr), &server_config.mask.s_addr);
        dhcpd_add_option(option, DHCP_ROUTER, sizeof(server_config.server.s_addr), &server_config.server.s_addr);

#ifndef DHCPD_DNS_SERVER_DISABLE
        dhcpd_add_option(option, DHCP_DNS_SERVER, sizeof(server_config.server.s_addr), &server_config.server.s_addr);
        memcpy(domain_name, DEFAULT_DOMAIN, sizeof(DEFAULT_DOMAIN));
        dhcpd_add_option(option, DHCP_DOMAIN_NAME, strlen(domain_name), domain_name);
#endif
    }
    else
    {
        type = DHCPNAK;
        payload_out.op = BOOTREPLY;
        payload_out.htype = ETH_10MB;
        payload_out.hlen = ETH_10MB_LEN;
        payload_out.xid = packetinfo->xid;
        memcpy(payload_out.chaddr, packetinfo->chaddr, 16);
        payload_out.flags = 0x0; // force to static
        payload_out.ciaddr = packetinfo->ciaddr;
        payload_out.giaddr = packetinfo->giaddr;
        payload_out.cookie = htonl(DHCP_MAGIC);
        payload_out.options[0] = DHCP_END;
        dhcpd_add_option(option, DHCP_MESSAGE_TYPE, sizeof(type), &type);
        dhcpd_add_option(option, DHCP_SERVER_ID, sizeof(server_config.server.s_addr), &server_config.server.s_addr);
    }

    return 0;
}

#define START_IP    0
#define END_IP      1
#define BOOT_IP     2
void ip_create_by_config(int flag, char *ipaddr)
{
    int i, j;
    i = j = 0;
    while (ipaddr[i] != '\0')
    {
        if (ipaddr[i] == '.')
            j++;
        i++;
        if (j >= 3)
            break;
    }
    ipaddr[i] = '\0';
    switch (flag)
    {
        case START_IP:
            strcat(ipaddr, "150");
            break;
        case END_IP:
            strcat(ipaddr, "200");
            break;
        case BOOT_IP:
            strcat(ipaddr, "5");
            break;
        default:
            break;
    }
    TRACE(0, "DHCP IP: [ %s ]\n\r", ipaddr);
}

static int init_config(void)
{
    u32_t sa = 0;
    // uint_32 lan_ip;
    // uint_32 lan_mask;
    // uint_32 lan_net;

    int val;
    // char valstr[255] = {0};
    // extern int config_dhcps_wan_domain;

    memset(&server_config, 0, sizeof(struct server_config_t));

    /* we use first listen interface as server IP */
    // server_config.interface = LAN_NAME;
    // if (read_interface(server_config.interface, &server_config.server.s_addr, &server_config.mask.s_addr, server_config.arp) < 0)
    //	return -1;

    // char ip_addr[16]={0};
    if (lan_ip == 0)
        inet_aton(DEFAULT_SERVER_IP, &lan_ip);
    server_config.server.s_addr = lan_ip;

    if (lan_mask == 0)
        inet_aton(DEFAULT_MASK, &lan_mask);
    server_config.mask.s_addr = lan_mask;

    // lan_ip = A_BE2CPU32(server_config.server.s_addr);
    // lan_mask = A_BE2CPU32(server_config.mask.s_addr);
    // lan_net = (lan_ip & lan_mask);

    // start address
    // if (CFG_get(CFG_LAN_DHCPD_START, &start) == -1)

    // ip_create_by_config(START_IP, ip_addr);
    if (lan_start == 0)
        inet_aton(DEFAULT_START, &lan_start);
    server_config.start.s_addr = lan_start;

    // end address
    // if (CFG_get( CFG_LAN_DHCPD_END, &end) == -1)

    // ip_create_by_config(END_IP, ip_addr);
    if (lan_end == 0)
        inet_aton(DEFAULT_END, &lan_end);
    server_config.end.s_addr = lan_end;

    server_config.max_leases = DHCPD_MAX_LEASES;

    // lease time
    // if (CFG_get( CFG_LAN_DHCPD_LEASET, &val) == -1)
    val = DEFAULT_LEASE_TIME; // 3600

    server_config.lease = val; // 3600

    server_config.conflict_time = DEFAULT_CONFLICT_TIME; // 3600
    server_config.decline_time = DEFAULT_DECLINE_TIME;   // 3600
    server_config.min_lease = DEFAULT_MIN_LEASE_TIME;    // 60
    server_config.offer_time = DEFAULT_MIN_LEASE_TIME;   // 60
    server_config.auto_time = DEFAULT_AUTO_TIME;         // 3

    server_config.sname = DEFAULT_SNAME;
    server_config.boot_file = DEFAULT_BOOT_FILE;
    // strcpy(ip_addr, dhcp_q->lann_ipaddr);
    // ip_create_by_config(BOOT_IP, ip_addr);
    sa = 0;
    inet_aton(DEFAULT_BOOT_IP, &sa);
    server_config.siaddr.s_addr = sa;

    //
    // Attach embedded options
    //
    // dhcpd_flush_embed_options();

    //
    // add netmask option
    //
    // memcpy(&sa, server_config.mask.s_addr, sizeof(struct in_addr));
    // dhcpd_attach_embed_option(DHCP_SUBNET, &server_config.mask.s_addr);

    // add gateway option
    // sa = DHCPD_GetGwConf(server_config.server);
    // dhcpd_attach_embed_option(DHCP_ROUTER, &server_config.server.s_addr);

    // add dns options
    //	for (i=0; (sa.s_addr = DNS_dhcpd_dns_get(i)) != 0; i++)
    //{
    //	sa=0;
    //	inet_aton(DEFAULT_DNS,&sa);
    //	dhcpd_attach_embed_option(DHCP_DNS_SERVER, &sa);
    //}

    // add domain name
    // pass_wan_domain = config_dhcps_wan_domain;				// Menuconfig set the default.
    // CFG_get(CFG_LAN_DHCPD_PASS_WDN, &pass_wan_domain);		// Can be overridden by profile
    // if (pass_wan_domain == 0)
    //{
    //	if (CFG_get_str( CFG_SYS_DOMAIN, valstr) != -1)
    //   memcpy(valstr,DEFAULT_DOMAIN,sizeof(DEFAULT_DOMAIN));
    //		dhcpd_attach_embed_option(DHCP_DOMAIN_NAME, valstr);
    //}

    /* flush static leases, then reload from CFG */
    // DHCPD_LoadDynLeases();

    // DHCPD_FlushStaticLeases();
    // DHCPD_LoadStaticLeases();

    /* fix lease IP or expired time */
    // if (fix_lease_error() != 0)
    //	DHCPD_WriteDynLeases();

    return 0;
}

int dhcpd_init_config(struct server_config_t *config)
{
    u32_t sa;
    int val;

    memset(&server_config, 0, sizeof(struct server_config_t));

    /* we use first listen interface as server IP */
    server_config.server.s_addr = config->server.s_addr;
    server_config.mask.s_addr = config->mask.s_addr;
    server_config.start.s_addr = config->start.s_addr;

    // end address
    server_config.end.s_addr = config->end.s_addr;
    server_config.max_leases = DHCPD_MAX_LEASES;

    // lease time
    // if (CFG_get( CFG_LAN_DHCPD_LEASET, &val) == -1)
    val = DEFAULT_LEASE_TIME; // 3600

    server_config.lease = val; // 3600

    server_config.conflict_time = DEFAULT_CONFLICT_TIME; // 3600
    server_config.decline_time = DEFAULT_DECLINE_TIME;   // 3600
    server_config.min_lease = DEFAULT_MIN_LEASE_TIME;    // 60
    server_config.offer_time = DEFAULT_MIN_LEASE_TIME;   // 60
    server_config.auto_time = DEFAULT_AUTO_TIME;         // 3

    server_config.sname = DEFAULT_SNAME;
    server_config.boot_file = DEFAULT_BOOT_FILE;

    sa = 0;
    inet_aton(DEFAULT_BOOT_IP, &sa);
    server_config.siaddr.s_addr = sa;

    return 0;
}

int8_t dhcp_process(void *packet_addr)
{
    char state;

    if (dhcpd_pickup_opt((struct dhcpd *)packet_addr, DHCP_MESSAGE_TYPE, sizeof(state), &state) == NULL)
    {
        TRACE(0, "[DHCPD]: couldn't get option from packet, ignoring");
        return 0;
    }

    switch (state)
    {
        case DHCPDISCOVER:
            TRACE(0, "discover packet....\r\n");
            if (discover(packet_addr))
                return 0;
            else
                break;

        case DHCPREQUEST:
            TRACE(0, "request packet...\n\r");
            request(packet_addr);
            break;

        default:
            TRACE(0, "unknown message\n\r");
    }
    return 1;
}

static void dhcpd_thread(void const *argument)
{
    fd_set readfds;
    struct timeval tv;
    ssize_t length;
    struct sockaddr_in src_addr;
    struct sockaddr_in dst_addr;
    socklen_t src_addr_len = sizeof(src_addr);
    int sockfd = (int)argument;

    memset(&dst_addr, 0, sizeof(dst_addr));
    dst_addr.sin_family = AF_INET;
    dst_addr.sin_port = htons(DHCP_CLIENT_PORT);
    dst_addr.sin_addr.s_addr = IPADDR_BROADCAST;

    dhcpd_running = true;

    while (dhcpd_running) {
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        tv.tv_sec = 0;
        tv.tv_usec = 100000; // 100ms

        int ready = select(sockfd + 1, &readfds, NULL, NULL, &tv);

        if (ready == -1) {
            TRACE(0, "DHCPD select error");
            break;
        } else if (ready == 0) {
            // TRACE(0, "DHCPD select timeout");
            continue;
        } else {
            if (FD_ISSET(sockfd, &readfds)) {
                memset(dhcpd_recv_buf, 0, DHCPD_RECV_BUF_SIZE);
                length = recvfrom(sockfd, dhcpd_recv_buf, DHCPD_RECV_BUF_SIZE, 0,
                                  (struct sockaddr *)&src_addr, &src_addr_len);
                if (length > 0) {
                    TRACE(0, "DHCPD recvfrom %s:%d, length %d", inet_ntoa(src_addr.sin_addr), ntohs(src_addr.sin_port), length);
                    ASSERT(length < DHCPD_RECV_BUF_SIZE, "DHCPD recv buf too small");
                    if (dhcp_process(dhcpd_recv_buf) != 0) {
                        if (sendto(sockfd, &payload_out, sizeof(payload_out), 0,
                            (struct sockaddr *)&dst_addr, sizeof(dst_addr)) == -1) {
                            TRACE(0, "DHCPD sendto %s:%d, fail", inet_ntoa(dst_addr.sin_addr), ntohs(dst_addr.sin_port));
                        }
                    } else {
                        TRACE(0, "DHCPD process fail");
                    }
                }
            }
        }
    }
    TRACE(0, "DHCPD thread exit");
    close(sockfd);
    osSemaphoreRelease(dhcpd_terminate_sem);
    osThreadExit();
}
osThreadDef(dhcpd_thread, osPriorityAboveNormal, 1, 2048, "dhcpd");

int dhcpd_daemon_start(struct netif *netif)
{
    struct sockaddr_in addr;
    int broadcast = 1;
    int sockfd = -1;

    TRACE(0, "DHCPD deamon start");

    if (!netif)
        return -1;

    if (netif_is_link_up(netif)) {
        TRACE(0, "DHCPD deamon already started!");
        return -1;
    }

    dhcpd_terminate_sem = osSemaphoreCreate(osSemaphore(dhcpd_terminate_sem), 0);
    if (!dhcpd_terminate_sem) {
        TRACE(0, "DHCPD terminate sem create fail");
        goto exit;
    }
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        TRACE(0, "DHCPD socket fail");
        goto exit;
    }
    bzero(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(DHCP_SERVER_PORT);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sockfd, (struct sockaddr *)&addr, sizeof(struct sockaddr_in)) != 0) {
        TRACE(0, "DHCPD bind fail");
        goto exit;
    }
    if (setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, (char *)&broadcast, sizeof(broadcast)) != 0) {
        TRACE(0, "DHCPD setsockopt fail");
        goto exit;
    }

    dhcpd_thread_id = osThreadCreate(osThread(dhcpd_thread), (void*)sockfd);
    if (dhcpd_thread_id == NULL) {
        TRACE(0, "DHCPD create dhcpd thread fail");
        goto exit;
    }

    memset(leases, 0, sizeof(struct dhcpOfferedAddr) * DHCPD_MAX_LEASES);
    init_config();
    netifapi_netif_set_addr(netif, (ip4_addr_t *)&server_config.server, (ip4_addr_t *)&server_config.mask, (ip4_addr_t *)&server_config.server);
    netifapi_netif_set_up(netif);
    netifapi_netif_set_link_up(netif);
    return 0;

exit:
    if (dhcpd_terminate_sem) {
        osSemaphoreDelete(dhcpd_terminate_sem);
        dhcpd_terminate_sem = NULL;
    }
    if (sockfd != -1) {
        close(sockfd);
    }
    return -1;
}

int dhcpd_daemon_stop(struct netif *netif)
{
    TRACE(0, "DHCPD deamon stop");

    if (!netif)
        return -1;

    if (!netif_is_link_up(netif)) {
        TRACE(0, "DHCPD deamon already stopped!");
        return -1;
    }

    netifapi_netif_set_link_down(netif);
    netifapi_netif_set_down(netif);

    dhcpd_running = false;
    osSemaphoreWait(dhcpd_terminate_sem, osWaitForever);
    osSemaphoreDelete(dhcpd_terminate_sem);
    dhcpd_terminate_sem = NULL;
    dhcpd_thread_id = NULL;

    return 0;
}

void dhcpd_lan_config(u32_t ip, u32_t mask, u32_t start, u32_t end)
{
    lan_ip = ip;
    lan_mask = mask;
    lan_start = start;
    lan_end = end;
}
