/**
 * @file app_rs.c
 * @author BES SH team
 * @version 0.1
 * @date 2023-12-15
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

/*****************************header include********************************/
#include "heap_api.h"
#include "string.h"
#include "cmsis_os.h"
#include "hal_trace.h"

#include "app_rs.h"

static rs_param_t rs_env[RS_UESR_NUM];

uint8_t *app_rs_encode(rs_user_t user, uint8_t *data_vector)
{
    // data_vector Copy of original data in vectors, length: data_shard * block_size
    // the first total_data_bytes (systematic bytes) are copied from origin
    memcpy(rs_env[user].code_vector, data_vector, rs_env[user].total_data_bytes);
    // initialize the rest bytes (parity) as 0
    // each symbol occupies one byte, thus (code_vector + total_data_bytes)
    // points to the first byte of parity
    memset(rs_env[user].code_vector + rs_env[user].total_data_bytes, 0, rs_env[user].total_code_bytes - rs_env[user].total_data_bytes);
    if (rs_env[user].parity_shard)
    {
        for (int i = 0; i < rs_env[user].code_shard; i++)
        {
            // total of code_shard pointers,
            // each points to block_size byte at the same position
            rs_env[user].code_block[i] = rs_env[user].code_vector + i * rs_env[user].block_size;
        }
        // R-S code to generate parity blocks
        reed_solomon_encode2(rs_env[user].rs, rs_env[user].code_block, rs_env[user].code_shard, rs_env[user].block_size);
    }

    return rs_env[user].code_vector;
}

uint8_t *app_rs_decode(rs_user_t user, uint8_t *encode_vector, uint8_t *erase_pattern)
{
    // before RS reconstruct
    memcpy(rs_env[user].code_vector, encode_vector, rs_env[user].total_code_bytes);
    memcpy(rs_env[user].erase_pattern, erase_pattern, rs_env[user].code_shard);

    for (int i = 0; i < rs_env[user].code_shard; i++)
    {
        // total of code_shard pointers,
        // each points to block_size byte at the same position
        rs_env[user].code_block[i] = rs_env[user].code_vector + i * rs_env[user].block_size;
    }

    int decoding_err_flag = reed_solomon_reconstruct(rs_env[user].rs, rs_env[user].code_block, rs_env[user].erase_pattern, rs_env[user].code_shard, rs_env[user].block_size);
    TRACE(0, "RS decoder decoding_err_flag %d", decoding_err_flag);

    return rs_env[user].code_vector;
}

void app_rs_init(rs_user_t user, uint8_t data_shard, uint8_t parity_shard, uint8_t block_size)
{
    rs_env[user].data_shard = data_shard;                             // Systematic data_shard symbols from different packets
    rs_env[user].parity_shard = parity_shard;                           // Parity parity_shard symbols to generate additional packets
    rs_env[user].code_shard = rs_env[user].data_shard + rs_env[user].parity_shard;     // codeword length
    rs_env[user].block_size = block_size;                           // number of bytes in one packet (error pattern does not change across these bytes)
    rs_env[user].total_data_bytes = rs_env[user].data_shard * rs_env[user].block_size; // total number of coded bytes for transmission
    rs_env[user].total_code_bytes = rs_env[user].code_shard * rs_env[user].block_size; // total number of coded bytes for transmission

    TRACE(0, "%s uesr %d RS %d + %d", __func__, user, rs_env[user].data_shard, rs_env[user].parity_shard);

    // initialize R-S code
    fec_init();
    // R-S code structure for the specific configuration
    rs_env[user].rs = reed_solomon_new(rs_env[user].data_shard, rs_env[user].parity_shard);

    // initialize code_block
    syspool_get_buff((uint8_t**)&(rs_env[user].code_block), rs_env[user].code_shard * sizeof(unsigned char **));
    syspool_get_buff(&rs_env[user].erase_pattern, rs_env[user].code_shard);
    syspool_get_buff(&rs_env[user].encoded_data, rs_env[user].total_data_bytes);
    syspool_get_buff(&rs_env[user].code_vector, rs_env[user].total_code_bytes);
}