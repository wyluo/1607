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

#ifndef __BTHCI_STATE_RECORD_H__
#define __BTHCI_STATE_RECORD_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stdint.h"
#include "stdbool.h"

/*******************
 * SCO Codec Types
 *******************/
enum SCO_CODEC_T {
  SCO_CODEC_NONE = 0x0000,
  SCO_CODEC_CVSD = 0x0001,
  SCO_CODEC_MSBC = 0x0002,
};

enum SCO_CODEC_T bthci_get_sco_codec_type(void);
uint16_t bthci_get_active_sco_handle(void);
uint16_t bthci_get_active_acl_handle(void);
void bthci_state_record_rx_handler(const uint8_t *buf, uint32_t len);
void bthci_state_record_tx_handler(const uint8_t *buf, uint32_t len);
void bthci_state_record_init(void);
void bthci_state_record_deinit(void);
void bthci_conn_event_notify(uint16_t event);

#if defined(__cplusplus)
}
#endif

#endif /* __BTHCI_STATE_RECORD_H__ */