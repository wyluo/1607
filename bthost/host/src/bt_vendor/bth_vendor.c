/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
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

#include "bthost_logger.h"
#include "hci_service.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "bth_vendor.h"

/*---------------------------------------------------------------------------
                               MACROS
---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------
                            INTERNAL VARIABLES
---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------
                            EXTERNAL PROCEDURES
---------------------------------------------------------------------------*/

void bt_ven_set_music_link(uint16_t con_hdl)
{
    //also set music id
    if(con_hdl != INVALID_VENDOR_BT_CONHDL)
    {
        uint8_t link_id = btdrv_conhdl_to_linkid(con_hdl);
        bt_drv_reg_op_set_music_link(link_id);
    }
    else
    {
        bt_drv_reg_op_set_music_link(INVALID_VENDOR_BT_CONHDL);
    }
}
