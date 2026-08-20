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
#ifndef __ESHELL_BTRF_CMD_H__
#define __ESHELL_BTRF_CMD_H__
#ifdef __cplusplus
extern "C" {
#endif

#ifdef UTILS_ESHELL_EN
void eshell_btrf_cmd_event_parse(const uint8_t *data, uint16_t len);
#endif

#ifdef __cplusplus
}
#endif
#endif /*__ESHELL_BTRF_CMD_H__*/
