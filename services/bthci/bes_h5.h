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
#ifndef __BES_H5_H__
#define __BES_H5_H__

#ifdef __cplusplus
extern "C" {
#endif

void h5_init(void);
void h5_close(void);
bool bes_h5_recv(uint8_t *data, int count);
uint16_t h5_transmit_data_to_host(uint8_t *data, uint16_t total_length);

#ifdef __cplusplus
}
#endif

#endif
