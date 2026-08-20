/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __FW_LINUX_LOADER_H__
#define __FW_LINUX_LOADER_H__

#ifdef __cplusplus
extern "C" {
#endif

int fw_linux_main(void);

int load_ap_from_emmc(const void *bootinfo, const void *key, uint64_t *loadaddr);

void ap_open(void);

void ap_enter_sleep(void);

void ap_exit_sleep(void);

bool ap_cpu_is_active(void);

void ap_test_key_click(int flag);

#ifdef __cplusplus
}
#endif

#endif

