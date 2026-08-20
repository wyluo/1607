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

#include "stdint.h"
#include "string_convert.h"

void Utf16ToUtf8(uint16_t* dest_start, uint16_t* dest_end, uint8_t* src_start, uint8_t* src_end)
{
    uint16_t* temp_dest_start = dest_start;
    uint8_t* temp_src_start = src_start;

    while (temp_dest_start < dest_end){
        if (*temp_dest_start <= UTF8_ONE_END && temp_src_start + 1 < src_end){
            //0000 - 007F  0xxxxxxx
            *temp_src_start++ = (uint8_t)*temp_dest_start;
        }
        else if(*temp_dest_start >= UTF8_TWO_START && *temp_dest_start <= UTF8_TWO_END
            && temp_src_start + 2 < src_end){
            //0080 - 07FF 110xxxxx 10xxxxxx
            *temp_src_start++ = (*temp_dest_start >> 6) | 0xC0;
            *temp_src_start++ = (*temp_dest_start & 0x3F) | 0x80;
        }
        else if(*temp_dest_start >= UTF8_THREE_START && *temp_dest_start <= UTF8_THREE_END
            && temp_src_start + 3 < src_end){
            //0800 - FFFF 1110xxxx 10xxxxxx 10xxxxxx
            *temp_src_start++ = (*temp_dest_start >> 12) | 0xE0;
            *temp_src_start++ = ((*temp_dest_start >> 6) & 0x3F) | 0x80;
            *temp_src_start++ = (*temp_dest_start & 0x3F) | 0x80;
        }
        else{
            break;
        }
        temp_dest_start++;
    }
    *temp_src_start = 0;
}

void Utf8ToUtf16(uint8_t* dest_start, uint8_t* dest_end, uint16_t* src_start, uint16_t* src_end)
{
    uint16_t* temp_src_start = src_start;
    uint8_t* temp_dest_start = dest_start;

    while (temp_dest_start < dest_end && temp_src_start+1 < src_end){
        if (*temp_dest_start >= 0xE0 && *temp_dest_start <= 0xEF){
            //0800 - FFFF 1110xxxx 10xxxxxx 10xxxxxx format of 3 bytes
            *temp_src_start |= ((*temp_dest_start++ & 0xEF) << 12);
            *temp_src_start |= ((*temp_dest_start++ & 0x3F) << 6);
            *temp_src_start |= (*temp_dest_start++ & 0x3F);

        }
        else if (*temp_dest_start >= 0xC0 && *temp_dest_start <= 0xDF){
            //0080 - 07FF 110xxxxx 10xxxxxx  format of 2 bytes
            *temp_src_start |= ((*temp_dest_start++ & 0x1F) << 6);
            *temp_src_start |= (*temp_dest_start++ & 0x3F);
        }
        else if(*temp_dest_start >= 0 && *temp_dest_start <= 0x7F){
            //0000 - 007F  0xxxxxxx  format of 1 byte
            *temp_src_start = *temp_dest_start++;
        }
        else{
            break;
        }
        temp_src_start++;
    }
    *temp_src_start = 0;
}