/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _RWNX_DEBUG_RXF_H_
#define _RWNX_DEBUG_RXF_H_

#include "plat_types.h"

#ifdef __RXF_HELPER__
int rwnx_rxf_enable(u8 en);
int rwnx_rxf_update(u8 *buf, u16 len);
#endif

#ifdef __SET_ARP_OFFLOAD__
int rwnx_rxf_set_arp_offload(u32 ipaddr);
#endif

#ifdef __SET_BEACON_FILTER__
int rwnx_rxf_set_beacon_filter(u8 enable);
#endif

#endif /* _RWNX_DEBUG_RXF_H_ */
