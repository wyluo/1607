/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifndef __APP_TEST_CMD_PARSER_H__
#define __APP_TEST_CMD_PARSER_H__


#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Defines supported parameter data types
typedef enum {
    TYPE_U8,
    TYPE_U16,
    TYPE_U32,
    TYPE_U64,
    TYPE_HEX_STREAM // Used for bitmaps or byte arrays (e.g., "AABBCC...")
} field_type_t;

// Structure to map a key to a destination memory address
typedef struct {
    const char *key;      // Parameter name to look for (e.g., "max_tx_power")
    field_type_t type;    // Data type for interpretation
    void *ptr;            // Pointer to the destination variable
    uint16_t max_len;       // Maximum bytes for HEX_STREAM
} field_desc_t;

// Configuration for the parser regarding separators
typedef struct {
    const char *kv_sep;   // Separator between Key-Value pairs (e.g., "\r\n", ",")
    const char *assigner; // Separator between Key and Value (e.g., "=", ":")
} parse_config_t;

/**
 * @brief Parses a string buffer and returns the count of successfully updated fields.
 * @param input        The raw string buffer to parse.
 * @param fields       Array of field descriptions (Schema).
 * @param field_count  Total number of fields defined in the schema.
 * @param config       Parser configuration (separators).
 * @return int         The number of fields successfully parsed.
 */
int universal_parser(const char *input, const field_desc_t *fields, int field_count, parse_config_t config);

#ifdef __cplusplus
}
#endif

#endif
