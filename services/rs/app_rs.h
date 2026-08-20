/**
 * @file app_rs.h
 * @author BES SH team
 * @version 0.1
 * @date 2023-12-31
 *
 * @copyright Copyright (c) 2015-2023 BES Technic.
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
 */

#ifndef __APP_RS_H__
#define __APP_RS_H__

#ifdef __cplusplus
extern "C" {
#endif
#include "rs.h"
#ifdef __cplusplus
}
#endif

typedef enum
{
    RS_PLAYBACK_USER,
    RS_CAPTURE_USER,
    RS_UESR_NUM,
} rs_user_t;

typedef struct
{
    reed_solomon *rs; // R-S code structure
    uint8_t *encoded_data;
    int data_shard;                             // Systematic data_shard symbols from different packets
    int parity_shard;                           // Parity parity_shard symbols to generate additional packets
    int code_shard;     // codeword length
    int block_size;                           // number of bytes in one packet (error pattern does not change across these bytes)
    int total_data_bytes; // total number of coded bytes for transmission
    int total_code_bytes; // total number of coded bytes for transmission
    unsigned char **code_block;   // code blocks [code_shard][block_size]
    unsigned char *erase_pattern; // erasure pattern: mark which symbols are erased [code_shard]
    unsigned char *code_vector;   // code_vector pointer to code in vectors, length: code_shard * block_size
} rs_param_t;

uint8_t *app_rs_encode(rs_user_t user, uint8_t *data_vector);
uint8_t *app_rs_decode(rs_user_t user, uint8_t *encode_vector, uint8_t *erase_pattern);
void app_rs_init(rs_user_t user, uint8_t data_shard, uint8_t parity_shard, uint8_t block_size);

#endif