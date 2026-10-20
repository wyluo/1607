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
#ifndef _PIPE_H_
#define _PIPE_H_

#ifdef __cplusplus
extern "C" {
#endif

int pipe_open(int* array);
int pipe_write(int fd, void* buf, int count);
int pipe_read(int fd, void* buf, int count);
int pipe_close(int fd);
int pipe_is_can_read(int fd);
int pipe_is_can_write(int fd);

#ifdef __cplusplus
}
#endif

#endif //_PIPE_H_