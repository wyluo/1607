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

#ifndef __EDECODETASK_H__
#define __EDECODETASK_H__

#ifdef __cplusplus
extern "C" {
#endif

int ep_decode_task_start(void *arg);
int ep_decode_task_stop(void);
int ep_decode_task_wait(void);
int ep_decode_task_kick(void);
void *ep_decode_task_get_id(void);

#ifdef __cplusplus
}
#endif


#endif // __EDECODETASK_H__
