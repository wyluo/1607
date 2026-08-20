/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

#ifndef __BT_SVC_LEA_UC_CLIENT_ASE_STM_H__
#define __BT_SVC_LEA_UC_CLIENT_ASE_STM_H__
#include "ble_aob_common.h"
#include "bes_aob_api.h"

#ifdef AOB_MOBILE_ENABLED

typedef enum
{
    LEA_ASE_STATE_IDLE,
    LEA_ASE_STATE_CODEC_CONFIGUED,
    LEA_ASE_STATE_QOS_CONFIGUED,
    LEA_ASE_STATE_ENABLING,
    LEA_ASE_STATE_STREAMING,
    LEA_ASE_STATE_DISABLING, /// 5
    LEA_ASE_STATE_RELEASING,

    LEA_ASE_STATE_UNKNOW,
} LEA_ASE_STM_STATE_E;

typedef enum
{
    LEA_REQ_ASE_START,
    LEA_REQ_ASE_CODEC_CONFIGURE,
    LEA_REQ_ASE_QOS_CONFIGURE,
    LEA_REQ_ASE_ENABLE,
    LEA_REQ_ASE_DISABLE,
    LEA_REQ_ASE_RELEASE, /// 5

    LEA_EVT_ASE_CODEC_CONFIGURED,
    LEA_EVT_ASE_UC_GRP_CREATED,
    LEA_EVT_ASE_QOS_CONFIGURED,
    LEA_EVT_ASE_ENABLED,
    LEA_EVT_ASE_DISABLED, /// 10
    LEA_EVT_ASE_RELEASED,
    LEA_EVT_ASE_IDLE,
    LEA_EVT_ASE_INVALD,
    LEA_EVT_ASE_UC_GRP_REMOVED,

    LEA_EVT_ASE_TIMEOUT,

    LEA_EVT_ASE_RECFG_UC_GRP,

    LEA_ASE_EVENT_MAX,
} LEA_ASE_STM_EVENT_E;

typedef struct
{
    uint8_t                         cig_lid;
    uint8_t                         cis_lid;
    uint8_t                       direction;
    AOB_CODEC_ID_T                 codec_id;
    AOB_BAP_CFG_T                 codec_cfg;
    uint16_t                   context_type;
} LEA_ASE_STM_CFG_INFO_T;

void bt_svc_lea_uc_client_ase_stm_init(bool auto_prepare);
void bt_svc_lea_uc_client_ase_stm_deinit(void);

void bt_svc_lea_uc_client_ase_stm_send_msg(uint8_t ase_lid, LEA_ASE_STM_EVENT_E event, uint32_t para0, uint32_t para1);
void bt_svc_lea_uc_client_send_cig_grp_state(uint8_t grp_lid, bool created, uint16_t status);

bool bt_svc_lea_uc_cli_stream_all_cmp(bool streaming);

uint8_t bt_svc_lea_uc_client_ase_stream_start(uint8_t con_lid, uint8_t direction, LEA_ASE_STM_CFG_INFO_T* pInfo_local);
void bt_svc_lea_uc_client_set_ase_info(uint8_t con_lid, LEA_ASE_STM_CFG_INFO_T* rx_info, LEA_ASE_STM_CFG_INFO_T* tx_info);

#endif

#endif
