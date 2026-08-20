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
#ifndef __BTHCI_FILTER_H__
#define __BTHCI_FILTER_H__

#ifdef __cplusplus
extern "C" {
#endif

int hci_cmd_remove_filter_event(uint8_t *data, uint16_t len);
int hci_cmd_filter_add(uint16_t opcode, uint8_t evt_code);
void hci_cmd_filter_init(void);
void hci_cmd_filter_deinit(void);

#ifdef __cplusplus
}
#endif

#endif