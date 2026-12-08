/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#include "bwifi_lwip.h"
#include "bwifi_interface_v2_i.h"
#include "bwifi_mgmt.h"

extern int lwip_netif_is_up(struct netif *netif);
extern int lwip_netif_is_link_up(struct netif *netif);

#if LWIP_SUPPORT
#ifdef __AP_MODE__
int bwifi_set_dhcpd_lan_config(BWIFI_INTF_TYPE_T type, u32 ip, u32 mask, u32 start, u32 end)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_SET_DHCPD_LAN_CFG,
                               &BWIFI_ARGS(&type, &ip, &mask, &start, &end), NULL);
}
#endif

int bwifi_set_static_ip(BWIFI_INTF_TYPE_T type, struct ip_info *ip)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_SET_STATIC_IP,
                               &BWIFI_ARGS(&type, ip), NULL);
}

int bwifi_get_current_ip(BWIFI_INTF_TYPE_T type, struct ip_info *ip)
{
    if (ip == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_GET_CUR_IP, &type, ip);
}

int bwifi_get_client_ip(BWIFI_INTF_TYPE_T type, struct bwifi_mac_addr mac, in_addr_t *ip)
{
    if (ip == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_GET_CLIENT_IP, &BWIFI_ARGS(&type, &mac), ip);
}

#if LWIP_DHCP && LWIP_AUTOIP
void bwifi_autoip_enable(uint8_t en)
{
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_AUTOIP_EN, &BWIFI_ARGS(&iftype, &en), NULL);
}

bool bwifi_use_autoip(void)
{
    int ret;
    bool autoip = false;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_USE_AUTOIP, &iftype, &autoip);
    if (ret)
        return false;

    return autoip;
}
#endif

void bwifi_net_link_status_change(BWIFI_INTF_TYPE_T type, NET_LINK_STATUS status)
{
    bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_NET_LINK_STATUS_CHG,
                        &BWIFI_ARGS(&type, &status), NULL);
}
#endif /* LWIP_SUPPORT */

struct netif *bwifi_lwip_get_netif(BWIFI_INTF_TYPE_T type)
{
    struct netif *netif = NULL;

    bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_GET_NETIF, &type, &netif);

    return netif;
}
