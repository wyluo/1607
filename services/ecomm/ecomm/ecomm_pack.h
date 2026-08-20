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
#ifndef __ECOMM_PACK_H__
#define __ECOMM_PACK_H__

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "eplatform_list.h"

#if defined(__cplusplus)
extern "C" {
#endif

#define ECOMM_INTERNAL_CHANNEL    (0)

#define ECOMM_PACK_RECV (0)
#define ECOMM_PACK_SEND (1)

typedef unsigned char ecomm_channel_num_t;

typedef struct ecomm_pack {
    eplatform_list_node_t node;
    ecomm_channel_num_t channel_num;
    unsigned char *buff; /* buff is memory space to hold the packet data including reserve space */
    int buff_len; /* buff_len is length of memory space */
    unsigned char *pack; /* pack is valid pack */
    int pack_len; /* pack_len is finally packet length, including data and appended data */
    unsigned char *data; /* data is valid user data */
    int data_len;
    unsigned char seq_num;
    unsigned char type;
} ecomm_pack_t;


#if defined(__cplusplus)
}
#endif

#endif /* __ECOMM_PACK_H__ */
