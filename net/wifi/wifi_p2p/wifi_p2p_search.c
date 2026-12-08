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
#include <stdlib.h>
#include "wifi_p2p_main.h"
#if (WIFI_STACK_VER == 2)
#include "bwifi_mgmt.h"
#endif

static osTimerId           wifi_p2p_search_timer_id = NULL;
static void wifi_p2p_search_timer_handler(void const *param);
static void wifi_p2p_search_timer_restart(int time);
osTimerDef(wifi_p2p_search_timer, wifi_p2p_search_timer_handler);

static void wifi_p2p_search_timer_post_handler(void *param)
{
    int timeout = 0;

    WIFI_P2P_TRACE("search timer mode=%d stat[s=%d c=%d] flg [cfg=%02x con=%02x sh=%02x gc=%02x go=%02x]\n",
                   p2p_global_params.cfg_mode, wifi_p2p_search_get_stat(),
                   wifi_p2p_conn_get_stat(), wifi_p2p_cfg_get_flag(), wifi_p2p_conn_get_flag(),
                   wifi_p2p_search_get_flag(), wifi_p2p_gc_get_flag(), wifi_p2p_go_get_flag());

    if (!wifi_p2p_search_can_search()) {
        wifi_p2p_search_set_stat(WIFI_P2P_SEARCH_IDLE);
        return;
    } else if (wifi_p2p_search_check_flag(WIFI_P2P_SEARCH_FLAG_FIND)) {
        wifi_p2p_cmd_stop_find();
        if (wifi_p2p_search_check_flag(WIFI_P2P_SEARCH_FLAG_TIME_SELF_TRIGGER) == 0) {
            wifi_p2p_cmd_find(p2p_global_params.p2p_find_cmd);
            timeout = atoi(p2p_global_params.p2p_find_cmd);
            if (timeout != 0) {
                wifi_p2p_search_set_flag(WIFI_P2P_SEARCH_FLAG_TIME_SELF_TRIGGER);
                wifi_p2p_search_timer_restart(timeout * 1000);
            }
            return;
        }
    } else if (wifi_p2p_search_check_flag(WIFI_P2P_SEARCH_FLAG_LISTEN)) {
        if (wifi_p2p_search_check_flag(WIFI_P2P_SEARCH_FLAG_TIME_SELF_TRIGGER) == 0) {
            if (p2p_global_params.p2p_listen_time != WIFI_P2P_LISTEN_INVALID_VALUE) {
                wifi_p2p_cmd_listen(p2p_global_params.p2p_listen_time);
                wifi_p2p_search_set_flag(WIFI_P2P_SEARCH_FLAG_TIME_SELF_TRIGGER);
                wifi_p2p_search_timer_restart(p2p_global_params.p2p_listen_time * 1000);
                return;
            }
        }
    }

    wifi_p2p_search_clr_all_flag();

    if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_FIND)) {
        wifi_p2p_cmd_find(p2p_global_params.p2p_find_cmd);
        timeout = atoi(p2p_global_params.p2p_find_cmd);
        if (timeout != 0) {
            wifi_p2p_search_timer_restart(timeout * 1000);
        } else {
            wifi_p2p_search_timer_restart(WIFI_P2P_LISTEN_MAX_TIMEOUT * 1000);
        }
    } else if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_LISTEN)) {
        wifi_p2p_cmd_stop_find();
        p2p_global_params.p2p_listen_time = WIFI_P2P_FORCE_LISTEN_FIND_TIME_PERIOD / 1000;
        wifi_p2p_cmd_listen(p2p_global_params.p2p_listen_time);
        wifi_p2p_search_timer_restart(p2p_global_params.p2p_listen_time * 1000);
    } else {
        wifi_p2p_stop_listen();
        wifi_p2p_stop_find();
    }
}

#if (WIFI_STACK_VER == 2)
static void wifi_p2p_search_timer_handler(void const *param)
{
    int ret = bwifi_mgmt_send_nonblock(BWIFI_REQ_P2P, BWIFI_REQ_P2P_TIMER,
                                       (void *)wifi_p2p_search_timer_post_handler);
    if (ret)
        TRACE(0, "%s, send fail: %d", __func__, ret);
}
#else /* WIFI_STACK_VER == 1 */
static void wifi_p2p_search_timer_handler(void const *param)
{
    wifi_p2p_search_timer_post_handler(NULL);
}
#endif

static void wifi_p2p_search_timer_init(void)
{
    if (wifi_p2p_search_timer_id == NULL) {
        wifi_p2p_search_timer_id = osTimerCreate(osTimer(wifi_p2p_search_timer), osTimerOnce, NULL);
    }
}

static void wifi_p2p_search_timer_deinit(void)
{
    if (wifi_p2p_search_timer_id) {
        osTimerStop(wifi_p2p_search_timer_id);
        osTimerDelete(wifi_p2p_search_timer_id);
        wifi_p2p_search_timer_id = NULL;
    }
}

static void wifi_p2p_search_timer_restart(int time)
{
    if (wifi_p2p_search_timer_id) {
        TRACE(0, "%s time=%d\n", __func__, time);
        osTimerStop(wifi_p2p_search_timer_id);
        if (time != 0) {
            osTimerStart(wifi_p2p_search_timer_id, time);
        } else {
            wifi_p2p_search_timer_post_handler(NULL);
        }
    }
}

static void wifi_p2p_search_timer_stop(void)
{
    if (wifi_p2p_search_timer_id) {
        TRACE(0, "%s\n", __func__);
        osTimerStop(wifi_p2p_search_timer_id);
    }
}

int wifi_p2p_search_get_flag(void)
{
    return p2p_global_params.search_flag;
}

void wifi_p2p_search_set_flag(u8 bit)
{
    WIFI_P2P_SEARCH_DBG("%s bit=%d\n", __func__, bit);
    atomic_set32(&p2p_global_params.search_flag, BIT(bit));
}

void wifi_p2p_search_clr_flag(u8 bit)
{
    WIFI_P2P_SEARCH_DBG("%s bit=%d\n", __func__, bit);
    atomic_clr32(&p2p_global_params.search_flag, BIT(bit));
}

void wifi_p2p_search_clr_all_flag(void)
{
    WIFI_P2P_SEARCH_DBG("%s\n", __func__);
    p2p_global_params.search_flag = 0;
}

bool wifi_p2p_search_check_flag(u8 bit)
{
    return !!(p2p_global_params.search_flag & BIT(bit));
}

int wifi_p2p_search_get_stat(void)
{
    return p2p_global_params.search_stat;
}

int wifi_p2p_search_set_stat(int stat)
{
    WIFI_P2P_SEARCH_DBG("%s stat=%d\n", __func__, stat);
    p2p_global_params.search_stat = stat;
    return 0;
}

bool wifi_p2p_search_can_search()
{
    if (wifi_p2p_go_check_flag(WIFI_P2P_GO_START) || wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED))
        return false;
    return true;
}

void wifi_p2p_search_start_listen(void)
{
    wifi_p2p_search_set_stat(WIFI_P2P_SEARCH_START_LISTEN);
    wifi_p2p_search_timer_restart(WIFI_P2P_SEARCH_TIME_DELAY);
}


void wifi_p2p_search_stop_listen(void)
{
    wifi_p2p_cmd_listen(1);
    wifi_p2p_search_set_stat(WIFI_P2P_SEARCH_IDLE);
    wifi_p2p_search_timer_stop();
}

void wifi_p2p_search_start_find(void)
{
    wifi_p2p_search_set_stat(WIFI_P2P_SEARCH_START_FIND);
    wifi_p2p_search_timer_restart(WIFI_P2P_SEARCH_TIME_DELAY);
}

void wifi_p2p_search_stop_find(void)
{
    wifi_p2p_cmd_stop_find();
    wifi_p2p_search_set_stat(WIFI_P2P_SEARCH_IDLE);
    wifi_p2p_search_timer_stop();
}

void wifi_p2p_search_init(void)
{
    WIFI_P2P_SEARCH_DBG("%s\n", __func__);
    wifi_p2p_search_clr_all_flag();
    wifi_p2p_search_timer_init();
    wifi_p2p_search_set_stat(WIFI_P2P_SEARCH_IDLE);
    wifi_p2p_search_stop_find();

}

void wifi_p2p_search_deinit(void)
{
    WIFI_P2P_SEARCH_DBG("%s\n", __func__);
    wifi_p2p_search_stop_find();
    wifi_p2p_search_set_stat(WIFI_P2P_SEARCH_IDLE);
    wifi_p2p_search_timer_deinit();
    wifi_p2p_search_clr_all_flag();
}
