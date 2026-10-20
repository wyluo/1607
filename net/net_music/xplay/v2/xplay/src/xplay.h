/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#ifndef _XPLAY_H_
#define _XPLAY_H_

#ifdef __cplusplus
extern "C" {
#endif

int xplay_run(char* ssid, int gid, char* ch_type);
void xplay_stop();
int xplay_set(char* type, void* arg1, void* arg2, void* arg3);
int xplay_get(char* type, uint8_t* buff, uint32_t buff_len, uint32_t* used);
int xplay_busy_status();

#ifdef __cplusplus
}
#endif

#endif // _XPLAY_H_
