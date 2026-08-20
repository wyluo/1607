/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __BTHCI_DEBUG_H__
#define __BTHCI_DEBUG_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_timer.h"

#ifdef BTHCI_DEBUG
#define BTHCI_DUMP(str, buf, cnt)           hal_trace_dump(str, sizeof(uint8_t), cnt, buf)
#define BT_HCI_TRACE(n, s, ...)             TRACE(n, s, ##__VA_ARGS__)
#else
#define BTHCI_DUMP(str, buf, cnt)
#define BT_HCI_TRACE(n, s, ...)             TRACE_DUMMY(n, s, ##__VA_ARGS__)
#endif

#ifdef __cplusplus
}
#endif
#endif /*__BTHCI_DEBUG_H__*/