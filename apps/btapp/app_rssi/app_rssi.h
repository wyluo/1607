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
#ifndef __APP_RSSI_H__
#define __APP_RSSI_H__
#include <stdint.h>
#include "bt_common_define.h"

#define APP_RSSI_WINDOW_SIZE            (15)
#define APP_RSSI_MAX_RECORD_NUM         (2)

#define APP_RSSI_BASE_SAMPLE_INTERVAL   (50)
#define APP_RSSI_TWS_SAMPLE_INTERVAL    (200)

#define APP_RSSI_GET_PEER_RSSI_INTERVAL (3000)
#define APP_RSSI_SAMPLE_TIMEOUT         (15000)


#define APP_RSSI_ALWAYS_TRIGGER         (0)
#define APP_RSSI_EVENT_TRIGGER          (1)

#define APP_RSSI_TRIGGER_MODE           APP_RSSI_EVENT_TRIGGER

#define APP_RSSI_HCI_HANDLE_MIN        (0x80)
#define APP_RSSI_HCI_HANDLE_MAX        (0x8F)
#define APP_RSSI_HCI_LINK_ID_INVALID   (0xFF)

/* AFH channel map: 10 bytes cover 40 channel pairs (80 channels) */
#define APP_AFH_CHNMAP_LEN             (10)
/* 1 bit per channel, bit(n)==1 means channel n is available (controller register) */
#define APP_AFH_MAP_FMT_BITMAP         (0)
/* 2 bits per channel pair: 01=good, 11=bad (controller vendor event) */
#define APP_AFH_MAP_FMT_PAIR           (1)
#define APP_AFH_CHNMAP_AVAIL_INVALID   (0xFF)
/* AFH spec requires at least this many channels available */
#define APP_AFH_MIN_AVAIL_CHN          (20)

typedef struct
{
    uint8_t map[APP_AFH_CHNMAP_LEN];
    uint8_t avail;
    uint8_t fmt;
} afh_chnmap_t;

typedef struct
{
    int8_t rssi;
    int8_t rssi_min;
    int8_t rssi_max;
    uint8_t rxgain;
    uint8_t ser;
} app_rssi_t;

typedef struct
{
    /* remote addr */
    bt_bdaddr_t addr;

    /* local rssi */
    app_rssi_t local_rssi;

    /* !record peer rssi if snoop connect */
    app_rssi_t peer_rssi;
} remote_rssi_t;

typedef struct
{
    /* tws side */
    uint8_t side;

    /* tws rssi */
    app_rssi_t tws_rssi;

    /* remote device num */
    uint8_t remote_num;
    remote_rssi_t remote_rssi[APP_RSSI_MAX_RECORD_NUM];
} rssi_pkt_t;

/* rssi_pkt_t layout is frozen: it is shared with the tota/upper layer consumer,
 * so the AFH maps and the peer PER live in a separate structure below */
typedef struct
{
    bt_bdaddr_t addr;
    afh_chnmap_t local_chnmap;
    afh_chnmap_t evt_chnmap;
} remote_afh_t;

/* extra RF information: peer PER (nack info) plus the AFH maps of the
 * TWS and mobile links */
typedef struct
{
    app_rssi_t peer_tws_rssi;
    afh_chnmap_t tws_chnmap;
    afh_chnmap_t tws_evt_chnmap;
    uint8_t remote_num;
    remote_afh_t remote_afh[APP_RSSI_MAX_RECORD_NUM];
} rssi_rf_info_t;

void app_rssi_init();
void app_rssi_update_date_pkt(rssi_pkt_t *p_pkt);
void app_rssi_update_rf_info_pkt(rssi_rf_info_t *p_pkt);
int app_rssi_get_afh_chnmap(uint16_t handle, afh_chnmap_t *chnmap);
void app_rssi_sample_task_start();
void app_rssi_sample_task_stop();

#endif /*__APP_RSSI_H__ */
