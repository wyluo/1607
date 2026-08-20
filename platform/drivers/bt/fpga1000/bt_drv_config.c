/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "plat_types.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "bt_drv_fpga_internal.h"
#include "bt_drv.h"

//switch sco path
#define HCI_DBG_SET_SCO_SWITCH_CMD_OPCODE             0xFC89

//set sco path
#define HCI_DBG_SET_SYNC_CONFIG_CMD_OPCODE            0xFC8F

struct bt_cmd_chip_config_t g_bt_drv_btstack_chip_config = {
    HCI_DBG_SET_SYNC_CONFIG_CMD_OPCODE,
    HCI_DBG_SET_SCO_SWITCH_CMD_OPCODE,
};

bool btdrv_get_accept_new_mobile_enable(void)
{
    bool ret = true;
    return ret;
}

bool btdrv_get_page_pscan_coex_enable(void)
{
    bool ret = true;
    return ret;
}
void btdrv_switch_agc_mode(enum BT_WORK_MODE_T mode)
{
}

void btdrv_fast_lock_config(bool fastlock_on)
{

}

void btdrv_ecc_enable(bool enable)
{

}

void btdrv_fa_config_rx_gain(bool ecc_rx_gain_en, uint8_t ecc_rx_gain_idx)
{

}

void btdrv_fa_old_mode_corr_thr(uint8_t corr_thr)
{

}

void bt_drv_reg_op_swagc_mode_set(uint8_t mode)
{

}

void btdrv_fa_new_mode_corr_thr(uint8_t corr_thr)
{

}

void bt_drv_bt_tport_type_config(void)
{
    uint32_t tport_type = 0xb1b1;
#ifdef __BT_DEBUG_TPORTS__
    tport_type = TPORT_TYPE;
#endif
    BTDIGITAL_REG(0xd0220050) = tport_type;

    BTDIGITAL_REG(0xd0340000) = 0x23620200;

    BT_DRV_TRACE(1,"BT_DRV: tport type=0x%x",tport_type);
}