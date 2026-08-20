/***************************************************************************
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
 ***************************************************************************/

#ifndef __STRING_CONVERT_H__
#define __STRING_CONVERT_H__

#include <stdbool.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UTF8_ONE_START      (0xOOO1)
#define UTF8_ONE_END        (0x007F)
#define UTF8_TWO_START      (0x0080)
#define UTF8_TWO_END        (0x07FF)
#define UTF8_THREE_START    (0x0800)
#define UTF8_THREE_END      (0xFFFF)

void Utf16ToUtf8(uint16_t* dest_start, uint16_t* dest_end, uint8_t* src_start, uint8_t* src_end);
void Utf8ToUtf16(uint8_t* dest_start, uint8_t* dest_end, uint16_t* src_start, uint16_t* src_end);


#ifdef __cplusplus
    }
#endif

#endif

