/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "wifi_p2p_main.h"
#if LWIP_ETHERNETIF
#include "bwifi_lwip.h"
#endif
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "bwifi_p2p_interface.h"
#include "bwifi_interface.h"

#if LWIP_SUPPORT
struct ip_info _p2p_current_ip = {0};
#endif
extern void bwifi_p2p_reg_user_evt_handler(user_evt_handler_t cb);

/**
 * wifi_p2p_is_zero_ether_addr - Determine if give Ethernet address is all zeros.
 * @addr: Pointer to a six-byte array containing the Ethernet address
 *
 * Return true if the address is all zeroes.
 */
static inline int wifi_p2p_is_zero_ether_addr(const u8 *addr)
{
    return !(addr[0] | addr[1] | addr[2] | addr[3] | addr[4] | addr[5]);
}


/**
 * wifi_p2p_is_multicast_ether_addr - Determine if the Ethernet address is a multicast.
 * @addr: Pointer to a six-byte array containing the Ethernet address
 *
 * Return true if the address is a multicast address.
 * By definition the broadcast address is also a multicast address.
 */
static inline bool wifi_p2p_is_multicast_ether_addr(const u8 *addr)
{
    return 0x01 & addr[0];
}

static int wifi_p2p_event_convert_connecting_stat(BWIFI_P2P_EVENT_ID evt_id)
{
    if (evt_id == EVENT_P2P_DEVICE_LOST || evt_id == EVENT_P2P_DEVICE_FIND)
        return -1;

    switch (evt_id) {
    case EVENT_P2P_GROUP_REMOVE:
        return WIFI_P2P_CONN_GROUP_REMOVE;
    case EVENT_P2P_GO_NEG_REQ:
        return WIFI_P2P_CONN_GO_NEG_REQ;
    case EVENT_P2P_GO_NEG_COMP:
        return WIFI_P2P_CONN_GO_NEG_COMP;
    case EVENT_P2P_INVITATION_RESULT:
        return WIFI_P2P_CONN_INVITATION_RESULT;
    case EVENT_P2P_SD_REQ:
        return WIFI_P2P_CONN_SD_REQ;
    case EVENT_P2P_SD_RESP:
        return WIFI_P2P_CONN_SD_RESP;
    case EVENT_P2P_SD_PROVISION_DIS:
        return WIFI_P2P_CONN_SD_PROVISION_DIS;
    case EVENT_P2P_GROUP_STARTED:
        return WIFI_P2P_CONN_GROUP_STARTED;
    case EVENT_P2P_GROUP_FORMATION_FAILURE:
        return WIFI_P2P_CONN_GROUP_FORMATION_FAILURE;
    case EVENT_P2P_GROUP_WPS_FAILED:
        return WIFI_P2P_CONN_GROUP_WPS_FAILED;
    case EVENT_P2P_INVITAITON_RECV:
        return WIFI_P2P_CONN_INVITAITON_RECV;
    case EVENT_P2P_CONNECTING:
        return WIFI_P2P_CONN_CONNECTING;
    case EVENT_P2P_WPS_CONNECTED:
        return WIFI_P2P_CONN_WPS_CONNECTED;
    case EVENT_P2P_CONNECTED:
        return WIFI_P2P_CONN_CONNECTED;
    case EVENT_P2P_DISCONNECT:
        return WIFI_P2P_CONN_DISCONNECT;
    case EVENT_P2P_GOTIP:
        return WIFI_P2P_CONN_GOTIP;
    case EVENT_P2P_SCANDONE:
        return WIFI_P2P_CONN_SCANDONE;
    case EVENT_P2P_GC_AUTHED:
        return WIFI_P2P_CONN_GC_AUTHED;
    case EVENT_P2P_GC_DEAUTHED:
        return WIFI_P2P_CONN_GC_DEAUTHED;
    default:
        return -1;
    }
    return -1;
}

static int wifi_p2p_event_convert_find_stat(BWIFI_P2P_EVENT_ID evt_id)
{
    if (evt_id == EVENT_P2P_DEVICE_LOST || evt_id == EVENT_P2P_DEVICE_FIND)
        return -1;
    if (evt_id == EVENT_P2P_FIND_STOP)
        return WIFI_P2P_SEARCH_IDLE;
    return -1;
}

static int wifi_p2p_event_stat_update(BWIFI_P2P_EVENT_ID evt_id)
{
    int find_stat = -1;
    int con_stat = -1;

    if ((find_stat = wifi_p2p_event_convert_find_stat(evt_id)) == -1 &&
        (con_stat = wifi_p2p_event_convert_connecting_stat(evt_id)) != -1) {
        if (find_stat != -1) {
            /* Do nothing */
        }
        if (con_stat != -1)
            wifi_p2p_conn_set_stat(con_stat);
    }
    return 0;
}

static void wifi_p2p_send_event(BWIFI_P2P_EVENT_ID event_id)
{
    BWIFI_SYSTEM_EVENT_T event;

    memset(&event, 0, sizeof(event));
    event.event_id = EVENT_P2PMODE_EVENT;

    if (event_id == EVENT_P2P_GROUP_STARTED) {
        event.event_info.p2p_event.p2p_event_id = EVENT_P2P_GROUP_STARTED;
        event.event_info.p2p_event.p2p_event.p2p_group_start.client = 1;
    } else if (event_id == EVENT_P2P_GROUP_REMOVE) {
        event.event_info.p2p_event.p2p_event_id = EVENT_P2P_GROUP_REMOVE;
        strcpy(event.event_info.p2p_event.p2p_event.p2p_group_remove.role, "client");
    } else {
        WIFI_P2P_TRACE("%s: Invalid event_id=%d\n", __func__, event_id);
        return;
    }
    bwifi_send_event(&event);
}

bool wifi_p2p_event_process(BWIFI_P2P_EVENT_ID evt_id, BWIFI_P2P_EVENT_INFO_U *p2p_event)
{
    bool notify = true;

    WIFI_P2P_TRACE("%s P2P_MODE_EVENT=%d\r\n", __func__, evt_id);
    wifi_p2p_event_stat_update(evt_id);

    switch (evt_id) {
    case EVENT_P2P_CONNECTED:
        WIFI_P2P_TRACE("EVENT_P2P_CONNECTED p2p_mode=%d\r\n", wifi_p2p_cfg_get_p2p_mode());
        wifi_p2p_conn_finish();
        if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_NEGO_GO &&
            wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO) {
            /* When PTK rekey success, wpa_supplicant send EVENT_P2P_CONNECTED to P2P service */
            if (bwifi_p2p_get_current_status() == BWIFI_P2P_STATUS_GOT_IP)
            {
                WIFI_P2P_TRACE("got_ip stat drop connected evt\n");
                return false;
            }
            wifi_p2p_gc_set_flag(WIFI_P2P_GC_CONNECTED);
            bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_CONNECTED);
#if LWIP_SUPPORT
            bwifi_net_link_status_change(WIFI_IF_P2P, LINK_UP);
#endif
            wifi_p2p_cmd_p2p_flush();
            wifi_p2p_cmd_bss_flush();
        } else if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO) {
            wifi_p2p_go_set_flag(WIFI_P2P_GO_START);
        }
        break;

    case EVENT_P2P_CONNECTING:
        WIFI_P2P_EVENT_DBG("EVENT_P2P_CONNECTING state = %d\r\n", p2p_event->connecting.state);
        if (p2p_event->connecting.state == INTER_STATE_AUTH_REJECT ||
            p2p_event->connecting.state == INTER_STATE_AUTH_TIMEOUT ||
            p2p_event->connecting.state == INTER_STATE_ASSOC_REJECT ||
            p2p_event->connecting.state == INTER_STATE_ASSOC_TIMEOUT ||
            p2p_event->connecting.state == INTER_STATE_HANDSHAKE_FAIL) {
            /* Do nothing */
        }
        /* When PTK rekey start, wpa_supplicant will send INTER_STATE_GROUP_HANDSHAKE to P2P service */
        if (bwifi_p2p_get_current_status() == BWIFI_P2P_STATUS_GOT_IP && p2p_event->connecting.state == INTER_STATE_GROUP_HANDSHAKE)
        {
            WIFI_P2P_TRACE("got_ip stat drop 4-way evt\n");
            return false;
        }
        /*
         * Currently, since there is no role negotiation process when connecting through
         * persistent GC, there is no EVENT_P2P_GROUP_STARTED event generated.
         * In order to be consistent with NEGO GC, this event needs to be manually triggered
         */
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC)
            wifi_p2p_send_event(EVENT_P2P_GROUP_STARTED);
        break;

    case EVENT_P2P_GROUP_REMOVE:
    case EVENT_P2P_GROUP_FORMATION_FAILURE:
        /* Add status check, prevent bwifi_p2p_iface_reset repeatedly. */
        if (wifi_p2p_cfg_get_p2p_mode() > P2P_MODE_PST_GC) {
#if LWIP_SUPPORT
            if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO ||
                wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO) {
                bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_IDLE);
                bwifi_dhcpd_stop(WIFI_IF_P2P);
            }
#endif
            if (evt_id == EVENT_P2P_GROUP_FORMATION_FAILURE)
                wifi_p2p_conn_stop();
        }
        break;

    case EVENT_P2P_DISCONNECT:
        if (bwifi_p2p_get_current_status() < BWIFI_P2P_STATUS_CONNECTED) {
            WIFI_P2P_TRACE("Ignore P2P disconnect event when already disconnected\n");
            return false;
        }

        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GC ||
            wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC) {
            bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);
#if LWIP_SUPPORT
            bwifi_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
#endif
        }
        if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO) {
            if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED))
                wifi_p2p_conn_stop();
        }
        /*
         * Currently, since there is no role negotiation process when connecting through
         * persistent GC, there is no EVENT_P2P_GROUP_REMOVE event generated.
         * In order to be consistent with NEGO GC, this event needs to be manually triggered
         */
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC) {
            wifi_p2p_send_event(EVENT_P2P_GROUP_REMOVE);
            if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_ENABLD)) {
                /* Attempt to reconnect */
                wifi_p2p_gc_set_flag(WIFI_P2P_GC_RECONNECT);
                notify = false;
            }
        }
        break;

#if LWIP_SUPPORT
#if LWIP_DHCP
    case EVENT_P2P_DHCP_TIMEOUT:
        if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO)
            wifi_p2p_conn_stop();
        break;
#endif

    case EVENT_P2P_GOTIP:
#if LWIP_DHCP
        if (!bwifi_use_static_ip(WIFI_IF_P2P)) {
            bwifi_dhcp_timer_stop(WIFI_IF_P2P);
        }
#endif
        memcpy(&_p2p_current_ip, &(p2p_event->got_ip), sizeof(struct ip_info));
        WIFI_P2P_TRACE("P2P got ip:%s\n", TR_IPV4(_p2p_current_ip.ip));
        WIFI_P2P_TRACE("P2P got mask:%s\n", TR_IPV4(_p2p_current_ip.netmask));
        WIFI_P2P_TRACE("P2P got gw:%s\n", TR_IPV4(_p2p_current_ip.gw));
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_GOT_IP);
        break;
#endif
    case EVENT_P2P_SD_PROVISION_DIS:
    case EVENT_P2P_INVITAITON_RECV:
    case EVENT_P2P_GO_NEG_REQ:
        if (wifi_p2p_go_check_flag(WIFI_P2P_GO_START)) {
            wifi_p2p_conn_start(0);
            break;
        }

        /* When p2p gc conneted, drop p2p connect flow by other p2p device */
        if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_CONNECTED &&
            (wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED))) {
            if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_CONNECT) == 0)
                break;
        }

        if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED) &&
            wifi_p2p_gc_check_flag(WIFI_P2P_GC_PERSISTENT) == 0) {
            wifi_p2p_conn_stop();
        }

        if (evt_id == EVENT_P2P_GO_NEG_REQ)
            wifi_p2p_conn_set_peer_mac(p2p_event->p2p_go_neg_req.peer);
        else if (evt_id == EVENT_P2P_SD_PROVISION_DIS)
            wifi_p2p_conn_set_peer_mac(p2p_event->p2p_provistion_dis.dev_addr);
        else if (evt_id == EVENT_P2P_INVITAITON_RECV)
            wifi_p2p_conn_set_peer_mac(p2p_event->p2p_invitation_recv.sa);

        if (wifi_p2p_cfg_check_flag(WIFI_P2P_ALLOW_CONNECT) == 0)
            break;

        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_CONNECTING);
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT) == 0 &&
            wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_CONNECTTING) == 0) {
            if (evt_id == EVENT_P2P_GO_NEG_REQ)
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ);
            else if (evt_id == EVENT_P2P_INVITAITON_RECV) {
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION);
                wifi_p2p_conn_set_inv_nid(p2p_event->p2p_invitation_recv.id);
                wifi_p2p_conn_set_inv_op_freq(p2p_event->p2p_invitation_recv.op_freq);
            } else
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION);
            wifi_p2p_conn_start(WIFI_P2P_CONN_PASSIVE_CONN_DELAY);
        } else {
            if (evt_id == EVENT_P2P_GO_NEG_REQ)
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ);
            else if (evt_id == EVENT_P2P_INVITAITON_RECV)
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION);
            else
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION);
        }
        break;

    case EVENT_P2P_GROUP_STARTED:
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO ||
            wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO) {
#if LWIP_SUPPORT
            if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO ||
                wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO)
                bwifi_dhcpd_start(WIFI_IF_P2P);
#endif
            wifi_p2p_cmd_p2p_flush();
            wifi_p2p_cmd_bss_flush();

            bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_GO_DHCPD);
        }
        break;

    case EVENT_P2P_SCANDONE:
        WIFI_P2P_EVENT_DBG("P2P find scan done, ap_num: %d\n", p2p_event->scan_done.ap_num);
        break;

    case EVENT_P2P_GO_NEG_COMP:
        WIFI_P2P_TRACE("GO neg confirm status: %d local role=%s flag=0x%08x\r\n", p2p_event->p2p_go_neg_comp.stat,
                       p2p_event->p2p_go_neg_comp.p2p_role ? "GO" : "GC", wifi_p2p_conn_get_flag());
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_CONNECTTING)) {
            if (wifi_p2p_cfg_get_p2p_mode() > P2P_MODE_PST_GC) {
                if (p2p_event->p2p_go_neg_comp.p2p_role)
                    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO);
                else
                    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GC);
            }
        }

        if (p2p_event->p2p_go_neg_comp.stat == 0) {
            wifi_p2p_conn_finish();
            if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO)
                wifi_p2p_go_connect(0);
        }
        break;
    case EVENT_P2P_INVITATION_RESULT:
        WIFI_P2P_TRACE("P2P-INVITATION-RESULT status=%d "TR_MACSTR"\n",
                       p2p_event->p2p_invitation_res.status,
                       TR_MAC2STR(p2p_event->p2p_invitation_res.bssid));
        break;

    case EVENT_P2P_GC_AUTHED:
        p2p_global_params.go_connect_gc_num++;

        WIFI_P2P_TRACE("[P2P GC AUTHE EVENT] New linked add group, linked GC num: %d mac="TR_MACSTR"\r\n",
                       p2p_global_params.go_connect_gc_num, TR_MAC2STR(p2p_event->gc_auth.mac));
        break;

    case EVENT_P2P_GC_DEAUTHED:
        if (p2p_global_params.go_connect_gc_num > 0) {
            p2p_global_params.go_connect_gc_num--;
            WIFI_P2P_TRACE("[P2P GC DEAUTHE EVENT], linked GC num: %d mac="TR_MACSTR" reason: 0x%04x\n",
                           p2p_global_params.go_connect_gc_num, TR_MAC2STR(p2p_event->gc_deauth.mac), p2p_event->gc_deauth.reason);

            if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO && p2p_global_params.go_connect_gc_num == 0)
                wifi_p2p_conn_stop();
            else {
                if (!wifi_p2p_is_zero_ether_addr(p2p_event->gc_deauth.mac) &&
                    !wifi_p2p_is_multicast_ether_addr(p2p_event->gc_deauth.mac)) {
                    wifi_p2p_conn_set_peer_mac(p2p_event->gc_deauth.mac);
                    wifi_p2p_del_station(p2p_event->gc_deauth.mac);
                }
            }
        }
        break;

    case EVENT_P2P_FIND_STOP:
        break;
    case EVENT_P2P_WPS_CONNECTED:
        wifi_p2p_cmd_reconnect();
        break;
    default:
        break;
    }

    if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_TERMINATE) && evt_id != EVENT_P2P_PST_GC_CONNECT_FAIL) {
        notify = false;
    }
    if (!notify) {
        TRACE(0, "p2p_evt_id %d not notify", evt_id);
    }
    return notify;
}