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
#ifndef __ECOMM_INTERNAL_PACK_H__
#define __ECOMM_INTERNAL_PACK_H__

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "eplatform_list.h"

#if defined(__cplusplus)
extern "C" {
#endif

#define ECOMM_INTERNAL_CODE_RESPONSE         (1)
#define ECOMM_INTERNAL_CODE_FC_UPDATE        (2)

struct ecomm_internal_response {
    unsigned seq_num;
    char status;
    unsigned short response_seq_num;
} __attribute__ ((packed));

struct ecomm_internal_fc_update {
    unsigned seq_num;
    unsigned int inc_num[ECOMM_CFG_CHANNEL_QTY];
} __attribute__ ((packed));

#if defined(__cplusplus)
}
#endif

#endif /* __ECOMM_INTERNAL_PACK_H__ */
