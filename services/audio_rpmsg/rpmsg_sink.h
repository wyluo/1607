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

#ifndef _RPMSG_SINK_H_
#define _RPMSG_SINK_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void rpmsg_sink_ctl(uint8_t *cmd, int len);
int rpmsg_sink_write(uint8_t *buf, int len);
int rpmsg_sink_state();

#ifdef __cplusplus
}
#endif

#endif // _RPMSG_SINK_H_
