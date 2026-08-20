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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "test_logger.h"

#include "args_parser.h"


/**
 * @brief Parses a string buffer and returns the count of successfully updated fields.
 * @param input        The raw string buffer to parse.
 * @param fields       Array of field descriptions (Schema).
 * @param field_count  Total number of fields defined in the schema.
 * @param config       Parser configuration (separators).
 * @return int         The number of fields successfully parsed.
 */
int universal_parser(const char *input, const field_desc_t *fields, int field_count, parse_config_t config) {
    if (!input || !fields || field_count <= 0) {
        LOG_E("Invalid arguments to parser.");
        return 0;
    }

    char *buf = strdup(input);
    if (!buf) {
        LOG_E("Memory allocation failure for input buffer.");
        return -1; // Memory allocation failure
    }

    int successfully_parsed = 0;
    char *saveptr1, *saveptr2;

    // Track which fields have been found to avoid double counting
    bool *found_flags = (bool *)calloc(field_count, sizeof(bool));
    if (!found_flags) {
        LOG_E("Memory allocation failure for tracking flags.");
        free(buf);
        return -1;
    }

    char *line = strtok_r(buf, config.kv_sep, &saveptr1);
    while (line) {
        char *key = strtok_r(line, config.assigner, &saveptr2);
        char *val = strtok_r(NULL, config.assigner, &saveptr2);

        if (key && val) {
            // Trim leading/trailing whitespace from key and value
            while(*key == ' ' || *key == '\t' || *key == '\r' || *key == '\n') key++;
            char *key_end = key + strlen(key) - 1;
            while(key_end > key && (*key_end == ' ' || *key_end == '\t' || *key_end == '\r' || *key_end == '\n')) *key_end-- = '\0';

            bool key_found_in_schema = false;
            for (int i = 0; i < field_count; i++) {
                if (strcmp(key, fields[i].key) == 0) {
                    key_found_in_schema = true;
                    char *endptr;
                    unsigned long long num = strtoull(val, &endptr, 16);

                    // Basic validation: ensure at least some characters were consumed
                    if (endptr == val && fields[i].type != TYPE_HEX_STREAM) {
                        LOG_W("Field '%s' has unparseable value: '%s'", key, val);
                        continue;
                    }

                    switch (fields[i].type) {
                        case TYPE_U8:  *(uint8_t *)fields[i].ptr  = (uint8_t)num;  break;
                        case TYPE_U16: *(uint16_t *)fields[i].ptr = (uint16_t)num; break;
                        case TYPE_U32: *(uint32_t *)fields[i].ptr = (uint32_t)num; break;
                        case TYPE_U64: *(uint64_t *)fields[i].ptr = (uint64_t)num; break;
                        case TYPE_HEX_STREAM: {
                            char *p = strstr(val, "0x") ? strstr(val, "0x") + 2 : val;
                            size_t bytes_done = 0;
                            for (size_t j = 0; j < fields[i].max_len && strlen(p) >= 2; j++) {
                                unsigned int b;
                                if (sscanf(p, "%02x", &b) == 1) {
                                    ((uint8_t *)fields[i].ptr)[j] = (uint8_t)b;
                                    p += 2;
                                    bytes_done++;
                                } else break;
                            }
                            if (bytes_done == 0) {
                                LOG_W("Hex stream for '%s' is empty or invalid", key);
                                continue; // Failed to parse any hex
                            }
                            break;
                        }
                    }

                    if (!found_flags[i]) {
                        found_flags[i] = true;
                        successfully_parsed++;
                    }
                    break;
                }
            }

            // Report if the input key is not defined in the schema
            if (!key_found_in_schema) {
                LOG_I("Unexpected key in input: '%s'", key);
            }
        }
        line = strtok_r(NULL, config.kv_sep, &saveptr1);
    }

    // Diagnostic: Check for missing fields defined in schema but not found in input
    if (successfully_parsed < field_count) {
        for (int i = 0; i < field_count; i++) {
            if (!found_flags[i]) {
                LOG_I("Missing required field from Schema: '%s'", fields[i].key);
            }
        }
    }

    free(found_flags);
    free(buf);
    return successfully_parsed;
}
