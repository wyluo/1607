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
#include <stdio.h>
#include <stdlib.h>
#include "wifi_p2p_main.h"
#if (WIFI_STACK_VER == 2)
#include "bwifi_mgmt.h"
#endif

static osTimerId           wifi_p2p_conn_timer_id = NULL;
static void wifi_p2p_conn_timer_handler(void const *param);
static void wifi_p2p_conn_timer_restart(int time);
osTimerDef(wifi_p2p_conn_timer, wifi_p2p_conn_timer_handler);

#define P2P_FREQ_FOLLOW_STA_FREQ

char wifi_p2p_conn_stat[WIFI_P2P_CONN_MAX + 1][25] = {
    "P2P_DISCONNECT",                 //num 0
    "P2P_GROUP_REMOVE",
    "P2P_GO_NEG_REQ",
    "P2P_GO_NEG_COMP",
    "P2P_INVITATION_RESULT",

    "P2P_SD_REQ",                     //num 5
    "P2P_SD_RESP",
    "P2P_SD_PROVISION_DIS",
    "P2P_GROUP_STARTED",
    "P2P_GROUP_FORMATION_FAIL",

    "P2P_GROUP_WPS_FAILED",           //num 10
    "P2P_INVITAITON_RECV",
    "P2P_CONNECTING",
    "P2P_CONNECTED",
    "P2P_WPS_CONNECTED",

    "P2P_SCANDONE",                   //num 15
    "P2P_GC_AUTHED",
    "P2P_GC_DEAUTHED",
    "P2P_DHCP",
    "P2P_GOTIP",

    "P2P_UNKOWN_EVENT",
};

static int wifi_p2p_conn_process_active(int freq)
{
    int join = 0;
    int method = WIFI_P2P_DEV_PW_PUSHBUTTON;

    if (wifi_p2p_cfg_check_flag(WIFI_P2P_CONNECT_WITH_JOIN))
        join = 1;
    if (wifi_p2p_info_get_peer_group_capab() & P2P_GROUP_CAPAB_GROUP_OWNER) {
        WIFI_P2P_TRACE("connect peer already is GO and join it\n");
        wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GC);
        join = 1;
    }
    if (wifi_p2p_cfg_get_wps_methods() == WIFI_P2P_DEV_PW_PIN)
        method = WIFI_P2P_DEV_PW_PIN;
    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT_SEND) == 0) {
        wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT_SEND);
        wifi_p2p_cmd_ext_connect(wifi_p2p_cfg_get_peer_mac(), freq,
                                 wifi_p2p_cfg_get_go_intent(), method,
                                 join, 1);
        return WIFI_P2P_CONN_ACTIVE_CONNECT_TIMEOUT;
    }
    return -1;
}

static int wifi_p2p_conn_process_passive(int freq)
{
    int join = -1;
    int provdisc = -1;
    int reinvoke = -1;
    int restart_time = -1;
    int inv_nid = -1;
    bool peer_may_go = false;

    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_JOIN) &&
        wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_JOIN) &&
        wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_PROVDISC) &&
        wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_PROVDISC) &&
        wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_REINVOKE)) {
        WIFI_P2P_TRACE("connect terminate conn timer\n");
        return restart_time;
    }

    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ)) {
        if (wifi_p2p_info_get_peer_oper_freq(wifi_p2p_info_get_cur_peer_mac()) != 0 &&
            strncmp(wifi_p2p_info_get_peer_oper_ssid(wifi_p2p_info_get_cur_peer_mac()), "DIRECT-", 7) == 0) {
            peer_may_go = true;
        }
    }

    inv_nid = wifi_p2p_conn_get_inv_nid();

    /*
     * Passive connection attempts follow the following priority rules:
     * First, attempt the scenario where the other side might be GO.
     * Then, make an attempt for the scenario in which the "provdisc" is received from the other side.
     * Then, make an attempt for the scenario in which the "invitation" is received but wpa supplicant
     * not figure out the peer network id. Otherwise make an attempt to reinvoke the persistent peer.
     * Finally, attempt to send a join request to the other side.
     * If the connection fails after all attempts, the connection timer will be stopped.
     */

    if (peer_may_go == 1) {
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_JOIN) == 0) {
            WIFI_P2P_TRACE("connect with join and peer may go\n");
            join = 1;
        } else if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_JOIN) == 0) {
            WIFI_P2P_TRACE("connect without join and peer may go\n");
            join = 0;
        }
    } else if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION)) {
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_PROVDISC) == 0) {
            WIFI_P2P_TRACE("connect without provdisc\n");
            provdisc = 0;
        } else if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_PROVDISC) == 0) {
            WIFI_P2P_TRACE("connect with provdisc\n");
            provdisc = 1;
        }
    } else if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION)) {
        if (inv_nid == -1) {
            WIFI_P2P_TRACE("inv_nid -1 error\n");
        } else if (inv_nid == 0) {
            WIFI_P2P_TRACE("connect without join and inv_nid 0\n");
            join = 0;
        } else {
            WIFI_P2P_TRACE("connect reinvoke and inv_nid %d\n", inv_nid);
            reinvoke = 1;
        }
    } else {
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ) ||
            wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION) ||
            wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION)) {
            if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_JOIN) == 0) {
                WIFI_P2P_TRACE("connect with join\n");
                join = 1;
            } else if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_JOIN) == 0) {
                WIFI_P2P_TRACE("connect without join\n");
                join = 0;
            }
        }
    }

    if (wifi_p2p_info_get_peer_group_capab() & P2P_GROUP_CAPAB_GROUP_OWNER) {
        WIFI_P2P_TRACE("connect peer already is GO and join it\n");
        wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GC);
        join = 1;
    }

    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ)) {
        restart_time = WIFI_P2P_CONN_NEGO_TIMEOUT;
    }

    if (peer_may_go == 1) {
        if (join) {
            if (restart_time == -1)
                restart_time = WIFI_P2P_CONN_JOIN_TIMEOUT;
            wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_JOIN);
        } else {
            if (restart_time == -1)
                restart_time = WIFI_P2P_CONN_CONNNECT_TIMEOUT;
            wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_JOIN);
        }
    } else if (provdisc != -1) {
        if (restart_time == -1)
            restart_time = WIFI_P2P_CONN_CONNNECT_TIMEOUT;
        if (provdisc)
            wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_PROVDISC);
        else
            wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_PROVDISC);
    } else if (join != -1) {
        if (join) {
            if (restart_time == -1)
                restart_time = WIFI_P2P_CONN_JOIN_TIMEOUT;
            wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_JOIN);
        } else {
            if (restart_time == -1)
                restart_time = WIFI_P2P_CONN_CONNNECT_TIMEOUT;
            wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_JOIN);
        }
    } else if (reinvoke != -1) {
        if (reinvoke) {
            if (restart_time == -1)
                restart_time = WIFI_P2P_CONN_CONNNECT_TIMEOUT;
            wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_REINVOKE);
        }
    }

    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION) &&
        wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION) &&
        wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_PROVDISC)) {
        wifi_p2p_conn_clr_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION);
    }

    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION)) {
        wifi_p2p_conn_clr_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION);
    }

    if (restart_time == -1 || (provdisc == -1 && join == -1 && reinvoke == -1)) {
        WIFI_P2P_TRACE("connect terminate conn timer. %d, %d\n", restart_time, provdisc);
        return -1;
    }

    if (provdisc == -1) {
        provdisc = 0;
    }

    if (join == -1) {
        join = 0;
    }

    if (reinvoke == -1) {
        reinvoke = 0;
    }

    if (reinvoke) {
        int sta_freq = wifi_p2p_channel_to_freq(wifi_p2p_cfg_get_sta_chan());
        int inv_op_freq = wifi_p2p_conn_get_inv_op_freq();
        WIFI_P2P_TRACE("connect reinvoke freq %d, inv_op_freq %d sta_freq %d",
                       freq, inv_op_freq, sta_freq);
#ifdef P2P_FREQ_FOLLOW_STA_FREQ
        if (sta_freq) {
            WIFI_P2P_TRACE("connect reinvoke use sta_freq");
            freq = sta_freq;
        } else
#endif
        {
            if (inv_op_freq) {
                WIFI_P2P_TRACE("connect reinvoke use inv_op_freq");
                freq = inv_op_freq;
            } else {
                freq = 0;
            }
        }
        wifi_p2p_cmd_reinvoke(inv_nid, wifi_p2p_cfg_get_peer_mac(), freq);
    } else {
        wifi_p2p_cmd_ext_connect(wifi_p2p_cfg_get_peer_mac(), freq,
                                 wifi_p2p_cfg_get_go_intent(), WIFI_P2P_DEV_PW_PUSHBUTTON,
                                 join, provdisc);
    }

    return restart_time;
}

static void wifi_p2p_conn_timer_post_handler(void *param)
{
    int freq, start_time = 0;

    WIFI_P2P_TRACE("conn timer mode=%d stat[s=%d c=%d] flg [cfg=%02x con=%02x sh=%02x gc=%02x go=%02x]\n",
                   p2p_global_params.cfg_mode, wifi_p2p_search_get_stat(),
                   wifi_p2p_conn_get_stat(), wifi_p2p_cfg_get_flag(), wifi_p2p_conn_get_flag(),
                   wifi_p2p_search_get_flag(), wifi_p2p_gc_get_flag(), wifi_p2p_go_get_flag());

    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_CONNECTTING)) {
        /* When sta connected AP: P2P channel follow station channel,
         * but may lead to P2P_SC_FAIL_NO_COMMON_CHANNELS.
         */
        int sta_freq = wifi_p2p_channel_to_freq(wifi_p2p_cfg_get_sta_chan());
        int peer_op_freq = wifi_p2p_info_get_peer_oper_freq(wifi_p2p_cfg_get_peer_mac());
        int cfg_op_freq = wifi_p2p_channel_to_freq(wifi_p2p_cfg_get_op_chan());
        WIFI_P2P_TRACE("conn timer sta_freq %d, peer_op_freq %d, cfg_op_freq %d",
                       sta_freq, peer_op_freq, cfg_op_freq);
#ifdef P2P_FREQ_FOLLOW_STA_FREQ
        if (sta_freq) {
            WIFI_P2P_TRACE("conn timer use sta_freq");
            freq = sta_freq;
        } else
#endif
        {
            if (peer_op_freq) {
                WIFI_P2P_TRACE("conn timer use peer_op_freq");
                freq = peer_op_freq;
            } else if (cfg_op_freq) {
                WIFI_P2P_TRACE("conn timer use cfg_op_freq");
                freq = cfg_op_freq;
            } else {
                freq = 0;
            }
        }

        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT)) {
            start_time = wifi_p2p_conn_process_active(freq);
            return;
        } else {
            start_time = wifi_p2p_conn_process_passive(freq);
        }

        if (start_time > 0) {
            wifi_p2p_conn_timer_restart(start_time);
            return;
        }
    } else {
        if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_PERSISTENT) && wifi_p2p_gc_check_flag(WIFI_P2P_GC_ENABLD)) {
            u32 pst_gc_connect_timeout = wifi_p2p_cfg_get_pst_gc_connect_timeout();
            pst_gc_connect_timeout -= WIFI_P2P_CONN_PST_GC_CONNECT_TIMER_PERIOD;
            wifi_p2p_cfg_set_pst_gc_connect_timeout(pst_gc_connect_timeout);
            if (pst_gc_connect_timeout <= 0) {
                BWIFI_SYSTEM_EVENT_T event;
                memset(&event, 0, sizeof(event));
                event.event_id = EVENT_P2PMODE_EVENT;
                event.event_info.p2p_event.p2p_event_id = EVENT_P2P_PST_GC_CONNECT_FAIL;
                wifi_p2p_gc_set_flag(WIFI_P2P_GC_TERMINATE);
                bwifi_send_event(&event);
            } else {
                if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_RECONNECT)) {
                    wifi_p2p_gc_clr_flag(WIFI_P2P_GC_RECONNECT);
                    wifi_p2p_gc_clr_flag(WIFI_P2P_GC_ENABLD);
                    wifi_p2p_gc_connect();
                }
                wifi_p2p_conn_timer_restart(WIFI_P2P_CONN_PST_GC_CONNECT_TIMER_PERIOD);
                return;
            }
        }
    }
    WIFI_P2P_TRACE("conn timer terminate");
    wifi_p2p_conn_cancel();
    wifi_p2p_cmd_disconnect();
    wifi_p2p_conn_finish();
    if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_TERMINATE)) {
        wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO_GC);
    }
}

#if (WIFI_STACK_VER == 2)
static void wifi_p2p_conn_timer_handler(void const *param)
{
    int ret = bwifi_mgmt_send_nonblock(BWIFI_REQ_P2P, BWIFI_REQ_P2P_TIMER,
                                       (void *)wifi_p2p_conn_timer_post_handler);
    if (ret)
        TRACE(0, "%s, send fail: %d", __func__, ret);
}
#else /* WIFI_STACK_VER == 1 */
static void wifi_p2p_conn_timer_handler(void const *param)
{
    wifi_p2p_conn_timer_post_handler(NULL);
}
#endif

static void wifi_p2p_conn_timer_init(void)
{
    if (wifi_p2p_conn_timer_id == NULL) {
        wifi_p2p_conn_timer_id = osTimerCreate(osTimer(wifi_p2p_conn_timer), osTimerOnce, NULL);
    }
}

static void wifi_p2p_conn_timer_deinit(void)
{
    if (wifi_p2p_conn_timer_id) {
        osTimerStop(wifi_p2p_conn_timer_id);
        osTimerDelete(wifi_p2p_conn_timer_id);
        wifi_p2p_conn_timer_id = NULL;
    }
}

static void wifi_p2p_conn_timer_restart(int time)
{
    if (wifi_p2p_conn_timer_id) {
        TRACE(0, "%s time=%d\n", __func__, time);
        osTimerStop(wifi_p2p_conn_timer_id);
        if (time != 0) {
            osTimerStart(wifi_p2p_conn_timer_id, time);
        } else {
            wifi_p2p_conn_timer_post_handler(NULL);
        }
    }
}

static void wifi_p2p_conn_timer_stop(void)
{
    if (wifi_p2p_conn_timer_id) {
        TRACE(0, "%s\n", __func__);
        osTimerStop(wifi_p2p_conn_timer_id);
    }
}

static char *wifi_p2p_conn_string(int stat)
{
    if (stat >= 0 && stat < WIFI_P2P_CONN_MAX) {
        return wifi_p2p_conn_stat[stat];
    }

    WIFI_P2P_TRACE("Unknown p2p service event!\n");
    return wifi_p2p_conn_stat[WIFI_P2P_CONN_MAX];
}

void wifi_p2p_conn_set_stat(u8 stat)
{
    p2p_global_params.con_stat = stat;
    WIFI_P2P_TRACE("%s stat=%d[%s]\r\n", __func__, stat, wifi_p2p_conn_string(stat));
}

int wifi_p2p_conn_get_stat(void)
{
    return p2p_global_params.con_stat;
}

int wifi_p2p_conn_get_flag(void)
{
    WIFI_P2P_CONN_DBG("%s\n", __func__);
    return p2p_global_params.con_flag;
}

void wifi_p2p_conn_set_flag(u8 bit)
{
    WIFI_P2P_CONN_DBG("%s bit=%d\n", __func__, bit);
    atomic_set32(&p2p_global_params.con_flag, BIT(bit));
}

void wifi_p2p_conn_clr_flag(u8 bit)
{
    WIFI_P2P_CONN_DBG("%s bit=%d\n", __func__, bit);
    atomic_clr32(&p2p_global_params.con_flag, BIT(bit));
}

void wifi_p2p_conn_clr_all_flag(void)
{
    WIFI_P2P_CONN_DBG("%s\n", __func__);
    p2p_global_params.con_flag = 0;
}

bool wifi_p2p_conn_check_flag(u8 bit)
{
    bool v = !!(p2p_global_params.con_flag & BIT(bit));
    WIFI_P2P_CONN_DBG("%s bit=%d, v=%d\n", __func__, bit, v);
    return v;
}

void wifi_p2p_conn_set_peer_mac(u8 *mac)
{
    WIFI_P2P_CONN_DBG("%s\n", __func__);

    wifi_p2p_cfg_set_peer_mac(mac);
    if (mac == NULL) {
        memset(p2p_global_params.con_peer_mac, 0, 6);
        wifi_p2p_info_deinit();
    } else {
        char buf[512];
        char pmac[20];
        int ret = 0;

        memcpy(p2p_global_params.con_peer_mac, mac, 6);
        wifi_p2p_info_init();

        ret = snprintf(pmac, sizeof(pmac), MACSTR, MAC2STR(mac));
        if (ret < 0 || ret >= sizeof(pmac))
            return;
        if (wifi_p2p_cmd_peer(pmac, buf, 512) == BWIFI_R_OK) {
            wifi_p2p_info_set_peer(mac, buf);
        }
    }
}

u8 *wifi_p2p_conn_get_peer_mac(void)
{
    WIFI_P2P_CONN_DBG("%s\n", __func__);
    return p2p_global_params.con_peer_mac;
}

void wifi_p2p_conn_set_inv_nid(int nid)
{
    p2p_global_params.inv_nid = nid;
}

int wifi_p2p_conn_get_inv_nid(void)
{
    return p2p_global_params.inv_nid;
}

void wifi_p2p_conn_set_inv_op_freq(int inv_op_freq)
{
    p2p_global_params.inv_op_freq = inv_op_freq;
}

int wifi_p2p_conn_get_inv_op_freq(void)
{
    return p2p_global_params.inv_op_freq;
}

int wifi_p2p_conn_start(int restart_time)
{
    WIFI_P2P_CONN_DBG("%s flag gc=0x%02x go=0x%02x\n", __func__, wifi_p2p_gc_get_flag(), wifi_p2p_go_get_flag());

    if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_PERSISTENT)) {
        /* Persistent gc connect flow */
        wifi_p2p_gc_connect();
        wifi_p2p_cfg_set_pst_gc_connect_timeout(restart_time);
        wifi_p2p_conn_timer_restart(WIFI_P2P_CONN_PST_GC_CONNECT_TIMER_PERIOD);
    } else if (wifi_p2p_go_check_flag(WIFI_P2P_GO_PERSISTENT) || wifi_p2p_go_check_flag(WIFI_P2P_GO_START)) {
        /* Persistent go or go start connect flow */
        wifi_p2p_go_connect(restart_time);
    } else {
        /* P2p nego flow */
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_CONNECTTING)) {
            WIFI_P2P_TRACE("%s reject by flag=0x%08x\r\n", __func__, wifi_p2p_conn_get_flag());
            return -1;
        }
        wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_CONNECTTING);
        wifi_p2p_conn_timer_restart(restart_time);
    }
    return 0;
}

int wifi_p2p_conn_cancel(void)
{
    WIFI_P2P_CONN_DBG("%s\n", __func__);
    wifi_p2p_conn_clr_all_flag();
    return wifi_p2p_cmd_cancel();
}

int wifi_p2p_conn_stop(void)
{
    WIFI_P2P_CONN_DBG("%s flag gc=0x%02x go=0x%02x\n", __func__, wifi_p2p_gc_get_flag(), wifi_p2p_go_get_flag());

    wifi_p2p_conn_cancel();
    /* Persistent gc connect flow */
    if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_PERSISTENT)) {
        wifi_p2p_gc_disconnect();
    } else if (wifi_p2p_go_check_flag(WIFI_P2P_GO_PERSISTENT) || wifi_p2p_go_check_flag(WIFI_P2P_GO_START)) {
        wifi_p2p_go_stop();
    } else {
        wifi_p2p_gc_disconnect();
    }

    /* Disconnect restart main timer */
    wifi_p2p_conn_timer_restart(0);
    wifi_p2p_process_disconnect();
    return 0;
}

int wifi_p2p_conn_finish(void)
{
    WIFI_P2P_CONN_DBG("%s\n", __func__);
    wifi_p2p_conn_clr_all_flag();
    wifi_p2p_conn_timer_stop();
    return 0;
}

int wifi_p2p_conn_init(void)
{
    wifi_p2p_gc_init();
    wifi_p2p_go_init();
    WIFI_P2P_CONN_DBG("%s\n", __func__);
    wifi_p2p_conn_set_stat(WIFI_P2P_CONN_DISCONNECT);
    wifi_p2p_conn_set_peer_mac(NULL);
    wifi_p2p_conn_set_inv_nid(-1);
    wifi_p2p_conn_clr_all_flag();
    wifi_p2p_conn_timer_init();
    return 0;
}

int wifi_p2p_conn_deinit(void)
{
    WIFI_P2P_CONN_DBG("%s\n", __func__);
    wifi_p2p_conn_stop();
    wifi_p2p_conn_set_stat(WIFI_P2P_CONN_DISCONNECT);
    wifi_p2p_conn_set_peer_mac(NULL);
    wifi_p2p_conn_clr_all_flag();
    wifi_p2p_conn_timer_deinit();
    wifi_p2p_go_deinit();
    wifi_p2p_gc_deinit();
    return 0;
}
