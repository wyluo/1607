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
#undef MODULE_TAG
#define MODULE_TAG "dip"


#include "test.h"

#include "bta_dip.h"
#include "bt_dip_types.h"

#include "test_dip.h"


static void cmd_dip_info_queried_cb(uint8_t *bdaddr, bt_dip_pnp_info_t *pnp_info)
{
    LOG_I(
        "%s dip info queried {addr:%02x%02x~%02x,spec:%d,prd:%d,vdr:%d,ver:%d,rec:%d,src:%d}", LOG_TAG,
        bdaddr[0], bdaddr[1], bdaddr[5], pnp_info->spec_id, pnp_info->vend_id,
        pnp_info->prod_id, pnp_info->prod_ver, pnp_info->prim_rec, pnp_info->vend_id_source
    );
}

static void cmd_bt_dip_query_pnp_info(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    parse_btAddr(p, p_len, &btAddr);
    bta_dip_query_pnp_info(&btAddr);
}

static const cmd_table_item_t cmd_item[  ] = {
    { "bt_dip_query_pnp_info", cmd_bt_dip_query_pnp_info },
};


void cmd_bta_dip_init(void)
{
    bta_register_dip_info_queried_callback(cmd_dip_info_queried_cb);
    test_register_cmd_table(MODULE_TAG, cmd_item, ARRAY_SIZE(cmd_item));
}
