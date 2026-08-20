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
#ifndef __BES_HM_ADAPT_SVC_BASE_H__
#define __BES_HM_ADAPT_SVC_BASE_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HM_ADAPT_SVC_STATE_DISCONNECTED (0)
#define HM_ADAPT_SVC_STATE_CONNECTED    (1)

struct hm_adapt_svc_info
{
    /// bit field, each bit of which is used to indicate certain service connected or not.
    uint16_t svc_bfs;
};

#define HM_ADAPT_SVC_BIT_MASK(bit)   (1 << (bit))

enum hm_adapt_bt_svc_type
{
    // * BT Service     --      0x00 ~ 0x0F
    HM_ADAPT_SVC_TYPE_BT_BASE = 0x00,

    HM_ADAPT_SVC_TYPE_A2DP    = HM_ADAPT_SVC_TYPE_BT_BASE,
    HM_ADAPT_SVC_TYPE_HFP,
    HM_ADAPT_SVC_TYPE_AVRCP,
    // more BT service type

    HM_ADAPT_SVC_TYPE_BT_TOP,

    HM_ADAPT_SVC_TYPE_BT_ROOF = 0x0F,
};

enum hm_adapt_le_svc_type
{
    // * LE Service     --      0x00 ~ 0x0F
    HM_ADAPT_SVC_TYPE_LE_BASE = 0x00,

    HM_ADAPT_SVC_TYPE_MCP     = HM_ADAPT_SVC_TYPE_LE_BASE,
    HM_ADAPT_SVC_TYPE_VCP,
    HM_ADAPT_SVC_TYPE_CCP,
    // more LE service type

    HM_ADAPT_SVC_TYPE_LE_TOP,

    HM_ADAPT_SVC_TYPE_LE_ROOF = 0x0F,
};

#define HM_ADAPT_SVC_TYPE_BT_NUM    (HM_ADAPT_SVC_TYPE_BT_TOP - HM_ADAPT_SVC_TYPE_BT_BASE)
#define HM_ADAPT_SVC_TYPE_LE_NUM    (HM_ADAPT_SVC_TYPE_LE_TOP - HM_ADAPT_SVC_TYPE_LE_BASE)

typedef struct hm_adapt_svc_info hm_adapt_bt_svc_info_t;
extern hm_adapt_bt_svc_info_t g_hm_adapt_bt_svc_info[];

typedef struct hm_adapt_svc_info hm_adapt_le_svc_info_t;
extern hm_adapt_le_svc_info_t g_hm_adapt_le_svc_info[];

// >>>>>> >>>>>>         Service state getter & setter          >>>>>> >>>>>>

#define HM_ADAPT_SVC_STATE_GET(g_svc_info, lid, type) \
    ((g_svc_info[lid].svc_bfs & HM_ADAPT_SVC_BIT_MASK(type)) ? HM_ADAPT_SVC_STATE_CONNECTED : HM_ADAPT_SVC_STATE_DISCONNECTED)
#define HM_ADAPT_SVC_STATE_SET(g_svc_info, lid, type, state) \
    do { \
        g_svc_info[lid].svc_bfs = \
            state   ? (g_svc_info[lid].svc_bfs |  HM_ADAPT_SVC_BIT_MASK(type))  \
                    : (g_svc_info[lid].svc_bfs & ~HM_ADAPT_SVC_BIT_MASK(type)); \
    } while(0)

#define HM_ADAPT_BT_SVC_STATE_GET(device_id, type)          HM_ADAPT_SVC_STATE_GET(g_hm_adapt_bt_svc_info, device_id, type)
#define HM_ADAPT_BT_SVC_STATE_SET(device_id, type, state)   HM_ADAPT_SVC_STATE_SET(g_hm_adapt_bt_svc_info, device_id, type, state)

#define HM_ADAPT_LE_SVC_STATE_GET(con_lid, type)            HM_ADAPT_SVC_STATE_GET(g_hm_adapt_le_svc_info, con_lid, type)
#define HM_ADAPT_LE_SVC_STATE_SET(con_lid, type, state)     HM_ADAPT_SVC_STATE_SET(g_hm_adapt_le_svc_info, con_lid, type, state)
// <<<<<< <<<<<<         Service state getter & setter          <<<<<< <<<<<<


// >>>>>> >>>>>>     Service connected & disconnected checker   >>>>>> >>>>>>

#define HM_ADAPT_SVC_IS_CONNECTED(svc_state_getter, lid, type) \
    (svc_state_getter(lid, type) == HM_ADAPT_SVC_STATE_CONNECTED)
#define HM_ADAPT_SVC_IS_DISCONNECTED(svc_state_getter, lid, type) \
    (svc_state_getter(lid, type) == HM_ADAPT_SVC_STATE_DISCONNECTED)

#define HM_ADAPT_BT_SVC_IS_CONNECTED(device_id, type)       HM_ADAPT_SVC_IS_CONNECTED(HM_ADAPT_BT_SVC_STATE_GET, device_id, type)
#define HM_ADAPT_BT_SVC_IS_DISCONNECTED(device_id, type)    HM_ADAPT_SVC_IS_DISCONNECTED(HM_ADAPT_BT_SVC_STATE_GET, device_id, type)

#define HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, type)         HM_ADAPT_SVC_IS_CONNECTED(HM_ADAPT_LE_SVC_STATE_GET, con_lid, type)
#define HM_ADAPT_LE_SVC_IS_DISCONNECTED(con_lid, type)      HM_ADAPT_SVC_IS_DISCONNECTED(HM_ADAPT_LE_SVC_STATE_GET, con_lid, type)
// <<<<<< <<<<<<     Service connected & disconnected checker   <<<<<< <<<<<<

#ifdef __cplusplus
}
#endif

#endif
