/***************************************************************************
 *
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
 ****************************************************************************/
#ifndef __FILE_HEADER_H__
#define __FILE_HEADER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tool_msg.h"
#include "norflash_cfg.h"

#define CODE_HEADER_LEN     2048
#define PADDING_LEN         (CODE_HEADER_LEN - sizeof(struct secure_boot_struct_t))
#define UESLESS_CODE_LEN    (sizeof(struct norflash_cfg_struct_t) + \
                             sizeof(struct code_ver_struct_t) + \
                             sizeof(uint32_t) + \
                             sizeof(uint64_t) + PADDING_LEN)

#define HEADER_MAGIC_NUMBER             BOOT_MAGIC_NUMBER
#define EXT_HDR_MAGIC_NUMBER            0x1BADB002
#define BOOT_INFO_MAGIC_NUMBER          0xFEE1F00D
#define VERIFY_SIGN_MAGIC_NUMBER        0xCAFEBABE
#define DONT_VERIFY_SIGN_MAGIC_NUMBER   0xCAFEFA11

#ifdef __cplusplus
}
#endif

#endif

