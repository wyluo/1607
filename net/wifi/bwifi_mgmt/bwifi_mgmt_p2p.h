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

#ifndef __BWIFI_MGMT_P2P_H
#define __BWIFI_MGMT_P2P_H

#include "bwifi_event.h"

struct bwifi_req;

void bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_T new_status);

int bwifi_mgmt_p2p_init(struct bwifi_req *req);

int bwifi_mgmt_p2p_deinit(struct bwifi_req *req);

int bwifi_mgmt_p2p_open(struct bwifi_req *req);

int bwifi_mgmt_p2p_close(struct bwifi_req *req);

bool bwifi_mgmt_p2p_event_process(BWIFI_P2P_EVENT_ID evt_id, BWIFI_P2P_EVENT_INFO_U *p2p_event);

void bwifi_mgmt_p2p_set_current_channel(uint8_t chan);

bool bwifi_mgmt_p2p_is_open(void);

uint8_t bwifi_mgmt_p2p_get_p2p_role(void);

/*----------------------- P2P function interface -----------------------------*/

int bwifi_mgmt_p2p_stop_find(struct bwifi_req *req);

int bwifi_mgmt_p2p_flush(struct bwifi_req *req);

int bwifi_mgmt_p2p_concurrent_check(struct bwifi_req *req);

int bwifi_mgmt_p2p_op_set(struct bwifi_req *req);

int bwifi_mgmt_p2p_op_get(struct bwifi_req *req);

int bwifi_mgmt_p2p(struct bwifi_req *req);

#endif /* __BWIFI_MGMT_P2P_H */
