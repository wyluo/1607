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
#include "bwifi_interface.h"
#include "bwifi_mgmt.h"
#include "bwifi_event.h"
#include "bwifi_nan_types.h"
#include "bwifi_nan_interface.h"

int bwifi_nan_init(struct bwifi_nan_event_cb *cb, struct bwifi_nan_storage_ops *ops)
{
    if (!(cb && ops))
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_INIT,
                               &BWIFI_ARGS(cb, ops), NULL);
}

int bwifi_nan_deinit(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_DEINIT, NULL, NULL);
}

int bwifi_nan_get_paired_device_count(uint32_t *count)
{
    if (!count)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_GET_PAIRED_DEV_COUNT,
                               count, NULL);
}

int bwifi_nan_delete_all_paired_device(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_DELETE_ALL_PAIRED_DEV,
                               NULL, NULL);
}

int bwifi_nan_set_cluster_config(struct bwifi_nan_cluster_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_SET_CLUSTER_CONFIG,
                               cfg, NULL);
}

int bwifi_nan_set_schedule_config(struct bwifi_nan_schedule_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_SET_SCHEDULE_CONFIG,
                               cfg, NULL);
}

int bwifi_nan_enable(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_ENABLE, NULL, NULL);
}

int bwifi_nan_disable(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_DISABLE, NULL, NULL);
}

int bwifi_nan_publish(struct bwifi_nan_publish_cfg *cfg, int *publish_id)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_PUBLISH,
                               &BWIFI_ARGS(cfg, publish_id), NULL);
}

int bwifi_nan_publish_cancel(int publish_id)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_PUBLISH_CANCEL,
                               &publish_id, NULL);
}

int bwifi_nan_subscribe(struct bwifi_nan_subscribe_cfg *cfg, int *subscribe_id)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_SUBSCRIBE,
                               &BWIFI_ARGS(cfg, subscribe_id), NULL);
}

int bwifi_nan_subscribe_cancel(int subscribe_id)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_SUBSCRIBE_CANCEL,
                               &subscribe_id, NULL);
}

int bwifi_nan_transmit(struct bwifi_nan_transmit_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_TRANSMIT, cfg, NULL);
}

int bwifi_nan_update_publish(struct bwifi_nan_update_publish_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_UPDATE_PUBLISH, cfg, NULL);
}

int bwifi_nan_bootstrapping_req(struct bwifi_nan_bootstrapping_req_cfg *cfg, int *bp_ins_id)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_BOOTSTRAPPING_REQ,
                               &BWIFI_ARGS(cfg, bp_ins_id), NULL);
}

int bwifi_nan_bootstrapping_resp(struct bwifi_nan_bootstrapping_resp_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_BOOTSTRAPPING_RESP,
                               cfg, NULL);
}

int bwifi_nan_pairing_req(struct bwifi_nan_pairing_req_cfg *cfg, int *pairing_ins_id)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_PAIRING_REQ,
                               &BWIFI_ARGS(cfg, pairing_ins_id), NULL);
}

int bwifi_nan_pairing_resp(struct bwifi_nan_pairing_resp_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_PAIRING_RESP, cfg, NULL);
}

int bwifi_nan_datapath_req(struct bwifi_nan_datapath_req_cfg *cfg, int *ndp_ins_id)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_DATAPATH_REQ,
                               &BWIFI_ARGS(cfg, ndp_ins_id), NULL);
}

int bwifi_nan_datapath_resp(struct bwifi_nan_datapath_resp_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_DATAPATH_RESP, cfg, NULL);
}

int bwifi_nan_datapath_end(struct bwifi_nan_datapath_end_cfg *cfg)
{
    if (!cfg)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_AWARE, BWIFI_REQ_AWARE_DATAPATH_END, cfg, NULL);
}
