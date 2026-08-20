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
#include <stdio.h>
#include <stdlib.h>

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "ecomm_utils.h"
#include "eplatform_list.h"
#include "ecomm_pack.h"
#include "ecomm.h"

int ecomm_init_internal_pack(ecomm_t *ecomm)
{
    ecomm_setup_pack(ecomm, ECOMM_INTERNAL_CHANNEL, ECOMM_PACK_RECV, ecomm->internal_recv_packs,
        ecomm->internal_recv_pack_buff, sizeof(ecomm->internal_recv_pack_buff), ECOMM_CFG_INTERNAL_RECV_PACK_NUM);
    return 0;
}
