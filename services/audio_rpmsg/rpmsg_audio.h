/*
* Copyright 2015-2024 BES.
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
* Date: 2024-01-19
*/

#ifndef __RPMSG_AUDIO_H__
#define __RPMSG_AUDIO_H__

#ifdef __cplusplus
extern "C" {
#endif

void rpmsg_audio_close(void *handle);
void *rpmsg_audio_open(void *rdev, void *platform_data);
int rpmsg_audio_start(void *handle);
void rpmsg_audio_stop(void *handle);

#ifdef __cplusplus
}
#endif

#endif // __RPMSG_AUDIO_H__
