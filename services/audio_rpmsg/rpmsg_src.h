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

#ifndef _RPMSG_SRC_H_
#define _RPMSG_SRC_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void rpmsg_src_close(void *handle);
void *rpmsg_src_open(void *rdev, void *platform_data);
int rpmsg_src_start(void *handle);
void rpmsg_src_stop(void *handle);
int rpmsg_src_read_data(void *handle, uint8_t *data, int len, int *used);
int rpmsg_src_read_cmd(void *handle, uint8_t **cmd, uint32_t *len);
int rpmsg_src_write_data(void *handle, uint8_t *data, int len);

#ifdef __cplusplus
}
#endif

#endif // _RPMSG_SRC_H_
