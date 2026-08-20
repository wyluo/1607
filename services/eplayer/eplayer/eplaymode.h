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

#ifndef __EPLAYMODE_H__
#define __EPLAYMODE_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ep_play_mode {
    EP_PLAY_MODE_ONE_TIME = 0,
    EP_PLAY_MODE_ONE_CIRCLE,
    EP_PLAY_MODE_LIST_ORDER,
    EP_PLAY_MODE_LIST_RAMDOM,
} ep_play_mode_t;

#ifdef __cplusplus
}
#endif


#endif // __EPLAYMODE_H__
