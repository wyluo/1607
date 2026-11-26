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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#include "app_tws_ibrt.h"
#include "app_rssi.h"
#include "bt_drv_reg_op.h"
#include "hal_trace.h"
#include "bts_module_if.h"

/* Open for debug */
// #define APP_RSSI_DEBUG



#define APP_RSSI_GET_TWS_HANDLE()       (bts_tws_if_get_tws_acl_handle())
#define APP_RSSI_IS_TWS_CONNECT()       (bts_tws_if_is_tws_link_connected())
#define APP_RSSI_IS_TWS_LEFT_SIDE()     (bts_tws_if_is_local_left_side())


typedef struct {
    int8_t buf[APP_RSSI_WINDOW_SIZE];
    int8_t value;
    int8_t value_min;
    int8_t value_max;
    int16_t value_sum;
    uint8_t size;
    uint8_t head;
    uint8_t tail;
} rssi_window_t;


static void app_rssi_window_init(rssi_window_t *w);
static void app_rssi_window_push(rssi_window_t *w, int8_t value);
static void app_rssi_window_dump(rssi_window_t *w);
static int8_t app_rssi_value_get(rssi_window_t *w);
static int8_t app_rssi_min_value_get(rssi_window_t *w);
static int8_t app_rssi_max_value_get(rssi_window_t *w);


static void app_rssi_read_tws_rssi();
static void app_rssi_dump_tws_rssi();
static void app_rssi_read_mobile_rssi();
static void app_rssi_dump_mobile_rssi();


typedef struct
{
    remote_rssi_t remote_rssi[APP_RSSI_MAX_RECORD_NUM];

    /* local tws rx rssi(per), synced to peer as the nack info */
    app_rssi_t tws_rssi;
} rssi_tws_pkt_t;

#define APP_RSSI_TWS_PKT_COMPAT_LEN    ((uint16_t)offsetof(rssi_tws_pkt_t, tws_rssi))

static void app_rssi_tws_sync_process();
static void app_rssi_send_get_peer_rssi_req(rssi_tws_pkt_t *preq_pkt);
static void app_rssi_send_get_peer_rssi_rsp(uint16_t rsp_seq, rssi_tws_pkt_t *prsp_pkt);

typedef struct
{
    remote_rssi_t rssi;
    rssi_window_t window;

    /* afh channel map of the mobile link, read from controller afh_map */
    afh_chnmap_t local_chnmap;

    /* afh channel map of the mobile link, reported by controller event */
    afh_chnmap_t evt_chnmap;
} remote_rssi_obj_t;

typedef struct
{
    osTimerId sample_timer;
    uint32_t runtime;

    app_rssi_t tws_rssi;
    rssi_window_t tws_window;

    /* afh channel map of the tws link, read from controller afh_map */
    afh_chnmap_t tws_chnmap;

    /* afh channel map of the tws link, reported by controller event */
    afh_chnmap_t tws_evt_chnmap;

    /* peer tws rx rssi(per) synced over tws cmd, used to judge the peer nack */
    app_rssi_t peer_tws_rssi;

    remote_rssi_obj_t remote_rssi_obj[APP_RSSI_MAX_RECORD_NUM];
} rssi_contrl_t;

static rssi_contrl_t rssi_contrl;

static void app_rssi_window_init(rssi_window_t *w)
{
    memset(w, 0x00, sizeof(rssi_window_t));
}

static void app_rssi_window_push(rssi_window_t *w, int8_t value)
{
    w->value_sum += value;

    if (w->size == APP_RSSI_WINDOW_SIZE) {
        w->value_sum -= w->buf[w->head];
        w->head++;
    } else {
        w->size++;
    }

    w->buf[w->tail] = value;
    w->tail++;

    if (w->tail == APP_RSSI_WINDOW_SIZE) {
        w->tail = 0;
    }

    if (w->head == APP_RSSI_WINDOW_SIZE) {
        w->head = 0;
    }

    if (w->size == 1) {
        w->value = value;
        w->value_min = value;
        w->value_max = value;
    } else {
        w->value = (int8_t)(w->value_sum * 1.0 / w->size);
        if (value > w->value_max) {
            w->value_max = value;
        } else if (value < w->value_min) {
            w->value_min = value;
        }
    }
}

POSSIBLY_UNUSED static void app_rssi_window_dump(rssi_window_t *w)
{
    char str[120];
    int shift = 0;
    int pos = 0;
    char *pstr = str;

    shift = sprintf(pstr, "window:");
    pstr += shift;

    if (w->size == 0) {
        shift = sprintf(pstr, "empty window...");
        pstr += shift;
    }

    for (int8_t i = 0; i < w->size; i++) {
        pos = w->head + i;
        if (w->head + i >= APP_RSSI_WINDOW_SIZE) {
            pos -= APP_RSSI_WINDOW_SIZE;
        }
        shift = sprintf(pstr, "%d ", w->buf[pos]);
        pstr += shift;
    }

    TRACE(0,"dump:%s", str);
}

static int8_t app_rssi_value_get(rssi_window_t *w)
{
    return w->value;
}

static int8_t app_rssi_min_value_get(rssi_window_t *w)
{
    return w->value_min;
}

static int8_t app_rssi_max_value_get(rssi_window_t *w)
{
    return w->value_max;
}

uint16_t app_rssi_get_mobile_acl_handle_by_addr(bt_bdaddr_t *addr)
{
    uint16_t dev_conhandle = bts_bt_if_get_dev_acl_handle(addr);
    uint16_t ibrt_conhandle = bts_ibrt_if_get_dev_ibrt_handle(addr);

    if (dev_conhandle != BT_INVALID_CONN_HANDLE && dev_conhandle != 0)
    {
        return dev_conhandle;
    } 
    else if (ibrt_conhandle != BT_INVALID_CONN_HANDLE && ibrt_conhandle != 0)
    {
        return ibrt_conhandle;
    }
    return BT_INVALID_CONN_HANDLE;
}

uint8_t app_rssi_get_mobile_device_id_by_addr(bt_bdaddr_t *addr)
{
    return btif_me_get_device_id_from_addr(addr);
}

static uint8_t app_rssi_get_link_id(uint16_t handle)
{
    if (handle < APP_RSSI_HCI_HANDLE_MIN || handle > APP_RSSI_HCI_HANDLE_MAX) {
        return APP_RSSI_HCI_LINK_ID_INVALID;
    }

    return (uint8_t)(handle - APP_RSSI_HCI_HANDLE_MIN);
}

static uint8_t app_rssi_get_tws_link_id(void)
{
    return app_rssi_get_link_id(APP_RSSI_GET_TWS_HANDLE());
}

remote_rssi_obj_t *app_rssi_find_and_new_remote_obj(bt_bdaddr_t *addr)
{
    int pos = -1;

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];

        if (memcmp(&cur_obj->rssi.addr, addr, sizeof(bt_bdaddr_t)) == 0) {
            if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) == BT_INVALID_CONN_HANDLE) {
                memset(cur_obj, 0x00, sizeof(remote_rssi_obj_t));
                return NULL;
            }
            return cur_obj;
        }

        if (pos == -1) {
            if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) == BT_INVALID_CONN_HANDLE) {
                pos = i;
            }
        }
    }

    if (pos != -1) {
        remote_rssi_obj_t *obj = &rssi_contrl.remote_rssi_obj[pos];
        memset(obj, 0x00, sizeof(remote_rssi_obj_t));
        memcpy(&obj->rssi.addr, addr, sizeof(bt_bdaddr_t));
        app_rssi_window_init(&obj->window);
        return obj;
    }

    return NULL;
}

static uint8_t app_rssi_afh_avail_count(afh_chnmap_t *chnmap)
{
    uint8_t avail = 0;

    for (uint8_t i = 0; i < APP_AFH_CHNMAP_LEN; i++) {
        if (chnmap->fmt == APP_AFH_MAP_FMT_BITMAP) {
            /* bit(n) == 1 means channel n is available */
            uint8_t mask = chnmap->map[i];
            while (mask) {
                avail += (mask & 0x01);
                mask >>= 1;
            }
        } else {
            /* 2 bits per channel pair: 01=good, 11=bad,
             * the pair is treated as 2 channels when good
             */
            uint8_t val = chnmap->map[i];
            for (uint8_t j = 0; j < 4; j++) {
                if (((val >> (j * 2)) & 0x03) == 0x01) {
                    avail += 2;
                }
            }
        }
    }

    return avail;
}

static void app_rssi_read_afh_chnmap(uint16_t handle, afh_chnmap_t *chnmap)
{
    if (handle == BT_INVALID_CONN_HANDLE || chnmap == NULL) {
        return;
    }

    memset(chnmap, 0x00, sizeof(afh_chnmap_t));
    chnmap->fmt = APP_AFH_MAP_FMT_BITMAP;

    if (bt_drv_reg_op_acl_chnmap(handle, chnmap->map, APP_AFH_CHNMAP_LEN) != 0) {
        chnmap->avail = APP_AFH_CHNMAP_AVAIL_INVALID;
        return;
    }

    chnmap->avail = app_rssi_afh_avail_count(chnmap);
}

static void app_rssi_dump_afh_chnmap(const char *tag, afh_chnmap_t *chnmap)
{
    if (chnmap->avail == APP_AFH_CHNMAP_AVAIL_INVALID) {
        TRACE(0,"%s:afh avail=NA(no reg read, wait for evt)", tag);
        return;
    }

    if (chnmap->avail < APP_AFH_MIN_AVAIL_CHN) {
        TRACE(0,"%s:afh avail=%d(<%d, interference)", tag, chnmap->avail, APP_AFH_MIN_AVAIL_CHN);
    } else {
        TRACE(0,"%s:afh avail=%d", tag, chnmap->avail);
    }
    DUMP8("%02X ", chnmap->map, APP_AFH_CHNMAP_LEN);
}

static void app_rssi_dump_remote_afh(bt_bdaddr_t *addr)
{
    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];

        if (memcmp(&cur_obj->rssi.addr, addr, sizeof(bt_bdaddr_t)) == 0) {
            app_rssi_dump_afh_chnmap("MOB", &cur_obj->local_chnmap);
            app_rssi_dump_afh_chnmap("MOB-EVT", &cur_obj->evt_chnmap);
            return;
        }
    }
}

static void app_rssi_read_tws_rssi()
{
    rx_agc_t agc = {0};

    if (APP_RSSI_IS_TWS_CONNECT()) {
        bt_drv_reg_op_read_rssi_in_dbm(APP_RSSI_GET_TWS_HANDLE(), &agc);

        rssi_contrl.tws_rssi.rxgain = agc.rxgain;
        app_rssi_window_push(&rssi_contrl.tws_window, agc.rssi);
        rssi_contrl.tws_rssi.rssi = app_rssi_value_get(&rssi_contrl.tws_window);
        rssi_contrl.tws_rssi.rssi_min = app_rssi_min_value_get(&rssi_contrl.tws_window);
        rssi_contrl.tws_rssi.rssi_max = app_rssi_max_value_get(&rssi_contrl.tws_window);

        /* read local tws link afh channel map */
        app_rssi_read_afh_chnmap(APP_RSSI_GET_TWS_HANDLE(), &rssi_contrl.tws_chnmap);
    }
}

static void app_rssi_dump_tws_rssi()
{
    if (APP_RSSI_IS_TWS_CONNECT()) {
#ifdef APP_RSSI_DEBUG
        app_rssi_window_dump(&rssi_contrl.tws_window);
#endif
        TRACE(0,"dump:(TWS)gain=%d, rssi=%d, min=%d, max=%d, ser=%d", rssi_contrl.tws_rssi.rxgain, rssi_contrl.tws_rssi.rssi,
              rssi_contrl.tws_rssi.rssi_min, rssi_contrl.tws_rssi.rssi_max, rssi_contrl.tws_rssi.ser);
        app_rssi_dump_afh_chnmap("TWS", &rssi_contrl.tws_chnmap);
        app_rssi_dump_afh_chnmap("TWS-EVT", &rssi_contrl.tws_evt_chnmap);
    }
}

static void app_rssi_read_mobile_rssi()
{
    static bt_bdaddr_t device_addr[BT_DEVICE_NUM];
    uint8_t count = bts_bt_if_get_dev_connected_list(&device_addr[0]);

    for (uint8_t i = 0; i < count; i++) {
        remote_rssi_obj_t *rssi_obj = app_rssi_find_and_new_remote_obj(&device_addr[i]);

        if (rssi_obj != NULL) {
            rx_agc_t agc = {0};
            bt_drv_reg_op_read_rssi_in_dbm(app_rssi_get_mobile_acl_handle_by_addr(&rssi_obj->rssi.addr), &agc);
            rssi_obj->rssi.local_rssi.rxgain = agc.rxgain;
            app_rssi_window_push(&rssi_obj->window, agc.rssi);
            rssi_obj->rssi.local_rssi.rssi = app_rssi_value_get(&rssi_obj->window);
            rssi_obj->rssi.local_rssi.rssi_min = app_rssi_min_value_get(&rssi_obj->window);
            rssi_obj->rssi.local_rssi.rssi_max = app_rssi_max_value_get(&rssi_obj->window);

            /* read local mobile link afh channel map */
            app_rssi_read_afh_chnmap(app_rssi_get_mobile_acl_handle_by_addr(&rssi_obj->rssi.addr),
                                    &rssi_obj->local_chnmap);
        }
    }
}

static void app_rssi_dump_mobile_rssi()
{
    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];

        if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) != BT_INVALID_CONN_HANDLE) {
#ifdef APP_RSSI_DEBUG
            app_rssi_window_dump(&cur_obj->window);
#endif
            TRACE(0,"dump:(d%d)gain=%d, rssi=%d, min=%d, max=%d, ser=%d", app_rssi_get_mobile_device_id_by_addr(&cur_obj->rssi.addr),
                  cur_obj->rssi.local_rssi.rxgain, cur_obj->rssi.local_rssi.rssi, cur_obj->rssi.local_rssi.rssi_min,
                  cur_obj->rssi.local_rssi.rssi_max, cur_obj->rssi.local_rssi.ser);
            app_rssi_dump_remote_afh(&cur_obj->rssi.addr);
            TRACE(0,"--->peer:gain=%d, rssi=%d, min=%d, max=%d, ser=%d", cur_obj->rssi.peer_rssi.rxgain, cur_obj->rssi.peer_rssi.rssi,
                  cur_obj->rssi.peer_rssi.rssi_min, cur_obj->rssi.peer_rssi.rssi_max, cur_obj->rssi.peer_rssi.ser);
        }
    }
}

void app_rssi_dump_data_pkt(rssi_pkt_t *pkt)
{
    TRACE(0,"app_rssi_dump_data_pkt:size=%d", sizeof(rssi_pkt_t));
    DUMP8("%02X ", (uint8_t *)pkt, sizeof(rssi_pkt_t));

    TRACE(0,"dump:side=%s", pkt->side ? "L" : "R");

    TRACE(0,"dump:(TWS)gain=%d, rssi=%d, min=%d, max=%d, ser=%d", pkt->tws_rssi.rxgain,
          pkt->tws_rssi.rssi, pkt->tws_rssi.rssi_min, pkt->tws_rssi.rssi_max, pkt->tws_rssi.ser);

    TRACE(0,"dump:(TWS)peer:gain=%d, rssi=%d, min=%d, max=%d, ser=%d", rssi_contrl.peer_tws_rssi.rxgain,
          rssi_contrl.peer_tws_rssi.rssi, rssi_contrl.peer_tws_rssi.rssi_min, rssi_contrl.peer_tws_rssi.rssi_max,
          rssi_contrl.peer_tws_rssi.ser);
    app_rssi_dump_afh_chnmap("TWS", &rssi_contrl.tws_chnmap);
    app_rssi_dump_afh_chnmap("TWS-EVT", &rssi_contrl.tws_evt_chnmap);

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_t *remote_rssi = &pkt->remote_rssi[i];

        if (app_rssi_get_mobile_acl_handle_by_addr(&remote_rssi->addr) != BT_INVALID_CONN_HANDLE) {
            TRACE(0,"dump:(d%d)gain=%d, rssi=%d, min=%d, max=%d, ser=%d", app_rssi_get_mobile_device_id_by_addr(&remote_rssi->addr),
                  remote_rssi->local_rssi.rxgain, remote_rssi->local_rssi.rssi, remote_rssi->local_rssi.rssi_min,
                  remote_rssi->local_rssi.rssi_max, remote_rssi->local_rssi.ser);
            app_rssi_dump_remote_afh(&remote_rssi->addr);
            TRACE(0,"--->peer:gain=%d, rssi=%d, min=%d, max=%d, ser=%d", remote_rssi->peer_rssi.rxgain, remote_rssi->peer_rssi.rssi,
                  remote_rssi->peer_rssi.rssi_min, remote_rssi->peer_rssi.rssi_max, remote_rssi->peer_rssi.ser);
        }
    }
}

void app_rssi_update_date_pkt(rssi_pkt_t *p_pkt)
{
    if (p_pkt == NULL) {
        return;
    }

    if (APP_RSSI_TRIGGER_MODE == APP_RSSI_EVENT_TRIGGER) {
        app_rssi_sample_task_start();
    }

    memset(p_pkt, 0x00, sizeof(rssi_pkt_t));

    p_pkt->side = APP_RSSI_IS_TWS_LEFT_SIDE();

    /* tws_rssi is the info of local tws rx */
    p_pkt->tws_rssi = rssi_contrl.tws_rssi;

    int pos = 0;
    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];

        if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) != BT_INVALID_CONN_HANDLE) {
            if (pos < APP_RSSI_MAX_RECORD_NUM) {
                p_pkt->remote_rssi[pos] = cur_obj->rssi;
                pos++;
            }
        }
    }
    p_pkt->remote_num = pos;

#ifdef APP_RSSI_DEBUG
    app_rssi_dump_data_pkt(p_pkt);
#endif
}

void app_rssi_update_rf_info_pkt(rssi_rf_info_t *p_pkt)
{
    if (p_pkt == NULL) {
        return;
    }

    if (APP_RSSI_TRIGGER_MODE == APP_RSSI_EVENT_TRIGGER) {
        app_rssi_sample_task_start();
    }

    memset(p_pkt, 0x00, sizeof(rssi_rf_info_t));

    /* peer tws rx info, used to judge the peer nack */
    p_pkt->peer_tws_rssi = rssi_contrl.peer_tws_rssi;

    /* afh channel map of local tws link */
    p_pkt->tws_chnmap = rssi_contrl.tws_chnmap;
    p_pkt->tws_evt_chnmap = rssi_contrl.tws_evt_chnmap;

    int pos = 0;
    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];

        if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) != BT_INVALID_CONN_HANDLE) {
            if (pos < APP_RSSI_MAX_RECORD_NUM) {
                p_pkt->remote_afh[pos].addr = cur_obj->rssi.addr;
                p_pkt->remote_afh[pos].local_chnmap = cur_obj->local_chnmap;
                p_pkt->remote_afh[pos].evt_chnmap = cur_obj->evt_chnmap;
                pos++;
            }
        }
    }
    p_pkt->remote_num = pos;
}

int app_rssi_get_afh_chnmap(uint16_t handle, afh_chnmap_t *chnmap)
{
    if (chnmap == NULL) {
        return -1;
    }

    if (handle == BT_INVALID_CONN_HANDLE) {
        return -1;
    }

    if (APP_RSSI_IS_TWS_CONNECT() &&
        handle == APP_RSSI_GET_TWS_HANDLE()) {
        /* the event result is the real classification reported by the
         * controller, prefer it over the register read
         */
        if (rssi_contrl.tws_evt_chnmap.avail != APP_AFH_CHNMAP_AVAIL_INVALID) {
            *chnmap = rssi_contrl.tws_evt_chnmap;
        } else {
            *chnmap = rssi_contrl.tws_chnmap;
        }
        return 0;
    }

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];

        if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) == handle) {
            if (cur_obj->evt_chnmap.avail != APP_AFH_CHNMAP_AVAIL_INVALID) {
                *chnmap = cur_obj->evt_chnmap;
            } else {
                *chnmap = cur_obj->local_chnmap;
            }
            return 0;
        }
    }

    return -1;
}

void app_rssi_sample_task_start()
{
    rssi_contrl.runtime = 0;
    if (APP_RSSI_TRIGGER_MODE == APP_RSSI_EVENT_TRIGGER) {
        if (!osTimerIsRunning(rssi_contrl.sample_timer)) {
            osTimerStart(rssi_contrl.sample_timer, APP_RSSI_BASE_SAMPLE_INTERVAL);
        }
    }
}

void app_rssi_sample_task_stop()
{
    if (APP_RSSI_TRIGGER_MODE == APP_RSSI_EVENT_TRIGGER) {
        osTimerStop(rssi_contrl.sample_timer);
    }
}

static void app_rssi_tws_sync_process()
{
    rssi_tws_pkt_t req_pkt = {0};
    int pos = 0;

    if (!APP_RSSI_IS_TWS_CONNECT()) {
        /* tws link is gone: clear the peer per and the tws afh maps so they
         * are not reported as stale data before the link comes back */
        memset(&rssi_contrl.peer_tws_rssi, 0, sizeof(rssi_contrl.peer_tws_rssi));
        rssi_contrl.tws_chnmap.avail = APP_AFH_CHNMAP_AVAIL_INVALID;
        rssi_contrl.tws_evt_chnmap.avail = APP_AFH_CHNMAP_AVAIL_INVALID;
        return;
    }

    if (bts_core_get_ui_role() != BT_IBRT_MASTER) {
        return;
    }

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];
        if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) != BT_INVALID_CONN_HANDLE) {
            if (pos < APP_RSSI_MAX_RECORD_NUM) {
                req_pkt.remote_rssi[pos] = cur_obj->rssi;
                pos++;
            }
        }
    }

    req_pkt.tws_rssi = rssi_contrl.tws_rssi;

    /* always send the request: the peer's tws per is needed to judge the
     * peer nack even when there is no mobile link to sync */
    app_rssi_send_get_peer_rssi_req(&req_pkt);
}

static void app_rssi_send_get_peer_rssi_req(rssi_tws_pkt_t *preq_pkt)
{
    /* the payload must outlive this call: tws_ctrl_send_cmd() only queues the
     * pointer and the tws ctrl thread copies it later, and with a non-zero
     * response timeout the message is also cached for retransmission. a stack
     * buffer would already be dangling by then.
     *
     * two slots are used so that the ctrl thread never reads the slot the
     * producer is writing: the slot alternates on every request, so a slot is
     * left untouched for a full request period (3s) before being reused.
     */
    static rssi_tws_pkt_t peer_req_pkt[2];
    static uint8_t peer_req_slot;
    rssi_tws_pkt_t *p_req = &peer_req_pkt[peer_req_slot];

    peer_req_slot = (uint8_t)(peer_req_slot ^ 0x01);

    *p_req = *preq_pkt;
    tws_ctrl_send_cmd(APP_TWS_CMD_GET_PEER_MOBILE_RSSI, (uint8_t *)p_req, sizeof(rssi_tws_pkt_t));
}

void app_rssi_get_peer_rssi_handle(uint16_t rsp_seq, rssi_tws_pkt_t *prcv_pkt, bool has_tws_rssi)
{
    rssi_tws_pkt_t rsp_pkt = {0};
    int rsp_pos = 0;

    if (APP_RSSI_TRIGGER_MODE == APP_RSSI_EVENT_TRIGGER) {
        app_rssi_sample_task_start();
    }

    if (has_tws_rssi) {
        rssi_contrl.peer_tws_rssi = prcv_pkt->tws_rssi;
    }

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_t *pprssi = &prcv_pkt->remote_rssi[i];
        if (app_rssi_get_mobile_acl_handle_by_addr(&pprssi->addr) != BT_INVALID_CONN_HANDLE) {
            for (int j = 0; j < APP_RSSI_MAX_RECORD_NUM; j++) {
                remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[j];

                if (memcmp(&pprssi->addr, &cur_obj->rssi.addr, sizeof(bt_bdaddr_t)) == 0) {
                    cur_obj->rssi.peer_rssi = pprssi->local_rssi;
                    /* the nested loop can match the same link twice, so the
                     * index must be clamped or the stack gets overwritten
                     */
                    if (rsp_pos < APP_RSSI_MAX_RECORD_NUM) {
                        rsp_pkt.remote_rssi[rsp_pos] = cur_obj->rssi;
                        rsp_pos++;
                    }
                }
            }
        }
    }

    rsp_pkt.tws_rssi = rssi_contrl.tws_rssi;

    /* always answer, even when no mobile link matched: the request side now
     * tracks a response timeout, so staying silent would leave peer_tws_rssi
     * stale. rsp_pkt is zero initialised, so an empty answer is harmless.
     */
    TRACE(0,"rcv_peer:update rssi,pos=%d", rsp_pos);
#ifdef APP_RSSI_DEBUG
    app_rssi_dump_mobile_rssi();
#endif
    app_rssi_send_get_peer_rssi_rsp(rsp_seq, &rsp_pkt);
}

static void app_rssi_send_get_peer_rssi_rsp(uint16_t rsp_seq, rssi_tws_pkt_t *prsp_pkt)
{
    /* unlike tws_ctrl_send_cmd(), tws_ctrl_send_rsp() copies the payload
     * synchronously (bts_tws_ctrl_send_rsp memcpy's it before it returns), so
     * the caller's stack rsp_pkt stays valid here */
    tws_ctrl_send_rsp(APP_TWS_CMD_GET_PEER_MOBILE_RSSI, rsp_seq, (uint8_t *)prsp_pkt, sizeof(rssi_tws_pkt_t));
}

void app_rssi_get_peer_rssi_rsp_handle(rssi_tws_pkt_t *prcv_pkt, bool has_tws_rssi)
{
    if (has_tws_rssi) {
        rssi_contrl.peer_tws_rssi = prcv_pkt->tws_rssi;
    }

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_t *pprssi = &prcv_pkt->remote_rssi[i];
        if (app_rssi_get_mobile_acl_handle_by_addr(&pprssi->addr) != BT_INVALID_CONN_HANDLE) {
            for (int j = 0; j < APP_RSSI_MAX_RECORD_NUM; j++) {
                remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[j];

                if (memcmp(&pprssi->addr, &cur_obj->rssi.addr, sizeof(bt_bdaddr_t)) == 0) {
                    cur_obj->rssi.peer_rssi = pprssi->local_rssi;
                }
            }
        }
    }
    TRACE(0,"rcv_rsp:update rssi");
    app_rssi_dump_tws_rssi();
    app_rssi_dump_mobile_rssi();
}

void app_rssi_get_peer_rssi_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(0,"tws_rcv_hdl:len=%d", length);

    if (length < APP_RSSI_TWS_PKT_COMPAT_LEN) {
        TRACE(0,"tws_rcv_hdl:short pkt %d<%d, ignore", length, (int)APP_RSSI_TWS_PKT_COMPAT_LEN);
        return;
    }

    app_rssi_get_peer_rssi_handle(rsp_seq, (rssi_tws_pkt_t *)p_buff, length >= sizeof(rssi_tws_pkt_t));
}

void app_rssi_get_peer_rssi_rsp_handle(uint8_t *p_buff, uint16_t length)
{
    TRACE(0,"tws_rsp_hdl:len=%d", length);

    if (length < APP_RSSI_TWS_PKT_COMPAT_LEN) {
        TRACE(0,"tws_rsp_hdl:short pkt %d<%d, ignore", length, (int)APP_RSSI_TWS_PKT_COMPAT_LEN);
        return;
    }

    app_rssi_get_peer_rssi_rsp_handle((rssi_tws_pkt_t *)p_buff, length >= sizeof(rssi_tws_pkt_t));
}

static void app_rssi_vender_ll_monitor_callback(uint16_t handle, uint8_t ser)
{
    if (APP_RSSI_IS_TWS_CONNECT()) {
        if (APP_RSSI_GET_TWS_HANDLE() == handle) {
            rssi_contrl.tws_rssi.ser = ser;
            return;
        }
    }

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];
        if (app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr) == handle) {
            cur_obj->rssi.local_rssi.ser = ser;
        }
    }
}

static void app_rssi_vender_afh_chnmap_callback(uint8_t link_id, const uint8_t *chnmap, uint8_t len)
{
    afh_chnmap_t info = {0};

    if (chnmap == NULL) {
        return;
    }

    len = (len < APP_AFH_CHNMAP_LEN) ? len : APP_AFH_CHNMAP_LEN;
    memcpy(info.map, chnmap, len);
    /* the event reports 2 bits per channel pair, 01=good, 11=bad */
    info.fmt = APP_AFH_MAP_FMT_PAIR;
    info.avail = app_rssi_afh_avail_count(&info);

    /* spec requires at least APP_AFH_MIN_AVAIL_CHN channels available for afh */
    if (info.avail < APP_AFH_MIN_AVAIL_CHN) {
        TRACE(0,"afh_evt:link_id=%d avail=%d(<%d, interference)", link_id, info.avail, APP_AFH_MIN_AVAIL_CHN);
    } else {
        TRACE(0,"afh_evt:link_id=%d avail=%d", link_id, info.avail);
    }
    DUMP8("%02X ", info.map, APP_AFH_CHNMAP_LEN);

    /* keep the latest report of the link for the dump/upload path:
     * link_id is the controller link index, the tws link is updated
     * directly while the mobile links are matched by acl handle
     */
    if (APP_RSSI_IS_TWS_CONNECT() &&
        link_id == app_rssi_get_tws_link_id()) {
        /* keep the event result apart from tws_chnmap, otherwise it would be
         * overwritten by the sample timer before it can be reported
         */
        rssi_contrl.tws_evt_chnmap = info;
        return;
    }

    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        remote_rssi_obj_t *cur_obj = &rssi_contrl.remote_rssi_obj[i];
        uint16_t handle = app_rssi_get_mobile_acl_handle_by_addr(&cur_obj->rssi.addr);

        if (handle != BT_INVALID_CONN_HANDLE &&
            link_id == app_rssi_get_link_id(handle)) {
            cur_obj->evt_chnmap = info;
        }
    }
}

static void rssi_mnt_sample_timer_callback(void const *param);
osTimerDef(RSSI_SAMPLE_TIMER, rssi_mnt_sample_timer_callback);

static void rssi_mnt_sample_timer_callback(void const *param)
{
    static int cnt = 0;
    static int tws_cnt = 0;

    if ((tws_cnt++) * APP_RSSI_BASE_SAMPLE_INTERVAL >= APP_RSSI_TWS_SAMPLE_INTERVAL) {
        tws_cnt = 0;
        app_rssi_read_tws_rssi();
    }

    app_rssi_read_mobile_rssi();

    if ((cnt++) * APP_RSSI_BASE_SAMPLE_INTERVAL >= APP_RSSI_GET_PEER_RSSI_INTERVAL) {
        cnt = 0;
#ifdef APP_RSSI_DEBUG
        app_rssi_dump_tws_rssi();
        app_rssi_dump_mobile_rssi();
#endif
        app_rssi_tws_sync_process();
    }

    rssi_contrl.runtime += APP_RSSI_BASE_SAMPLE_INTERVAL;

    if (APP_RSSI_TRIGGER_MODE == APP_RSSI_EVENT_TRIGGER) {
        if (rssi_contrl.runtime >= APP_RSSI_SAMPLE_TIMEOUT) {
            app_rssi_sample_task_stop();
        }
    }
}

void app_rssi_get_peer_mobile_rssi(uint8_t *p_buff, uint16_t length)
{
    bts_tws_if_send_cmd_without_rsp(APP_TWS_CMD_GET_PEER_MOBILE_RSSI, p_buff, length);
}

void app_rssi_get_peer_mobile_rssi_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(1, "[%s]", __func__);
}

void app_rssi_get_peer_mobile_rssi_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_rssi_get_peer_rssi_rsp_handle(p_buff, length);
}

static const bt_tws_cmd_instance_t g_rssi_cmd_handler_table[]=
{
    {
        APP_TWS_CMD_GET_PEER_MOBILE_RSSI,                        "GET_MOBILE_RSSI",
        app_rssi_get_peer_mobile_rssi,
        app_rssi_get_peer_rssi_handle,                           0,
        app_rssi_get_peer_mobile_rssi_rsp_timeout_handler,       app_rssi_get_peer_mobile_rssi_rsp_handler,
        NULL,
        APP_TWS_CMD_REFRESH_MASK
    },
};

void app_rssi_init()
{
    TRACE(0,"init...");

    rssi_contrl.tws_chnmap.avail = APP_AFH_CHNMAP_AVAIL_INVALID;
    rssi_contrl.tws_evt_chnmap.avail = APP_AFH_CHNMAP_AVAIL_INVALID;
    for (int i = 0; i < APP_RSSI_MAX_RECORD_NUM; i++) {
        rssi_contrl.remote_rssi_obj[i].local_chnmap.avail = APP_AFH_CHNMAP_AVAIL_INVALID;
        rssi_contrl.remote_rssi_obj[i].evt_chnmap.avail = APP_AFH_CHNMAP_AVAIL_INVALID;
    }

    rssi_contrl.sample_timer = osTimerCreate(osTimer(RSSI_SAMPLE_TIMER), osTimerPeriodic, NULL);

    bts_tws_if_add_cmd_table(APP_TWS_CMD_RSSI_USER,
                                ARRAY_SIZE(g_rssi_cmd_handler_table),
                                (const bt_tws_cmd_instance_t *)&g_rssi_cmd_handler_table);

    bts_bt_if_register_vender_ll_monitor_handle(app_rssi_vender_ll_monitor_callback);
    bts_bt_if_register_vender_afh_chnmap_handle(app_rssi_vender_afh_chnmap_callback);

    if (APP_RSSI_TRIGGER_MODE == APP_RSSI_ALWAYS_TRIGGER) {
        osTimerStart(rssi_contrl.sample_timer, APP_RSSI_BASE_SAMPLE_INTERVAL);
    }
}
