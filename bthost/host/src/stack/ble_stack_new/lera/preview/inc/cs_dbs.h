/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __CHANNEL_SOUNDING_DATABASE_H__
#define __CHANNEL_SOUNDING_DATABASE_H__

#include "cs_types.h"

#ifdef __cplusplus
extern "C" {
#endif


#if defined(BLE_RAP_CLIENT_ENABLED)
    #define CS_DBS_MAX_CACHE_NUM    (5)
#else
    #define CS_DBS_MAX_CACHE_NUM    (3)
#endif


typedef uint32_t cs_proc_cb_hdl_t;

#define CS_PROC_HDL_INVALID        0xFFFFFFFF

#define CS_PROC_HDL_MAKE(id, gen)  (((uint32_t)(gen) << 16) | (id))
#define CS_PROC_HDL_ID(h)          ((uint16_t)(h))
#define CS_PROC_HDL_GEN(h)         ((uint16_t)((h) >> 16))

typedef enum {
    CS_DBS_RESULT_IMM, /** A subevent result has been received successfully. */
    CS_DBS_RESULT_ALL, /** All subevent results of a procedure have been received successfully. */
    CS_DBS_RESULT_FLUSH, /** Subevent results of a procedure will be flushed. */
} cs_dbs_result_type_t;


typedef struct cs_procedure
{
    cs_dbs_result_type_t type;

    uint16_t connhdl;
    uint8_t config_id;

    union {
        struct
        {
            bool is_first;
            bool is_last;
            const cs_sub_res_t *p_cs_sr; /** Will be valid until it is flushed. */
        } imm; /** imm ready */
        struct
        {
            const cs_sub_res_t **p_cs_sr_l; /** Will be valid until it is flushed. */
            uint8_t subevent_num;
            cs_role_t role;
            cs_rtt_type_t rtt_type;
        } all;
        struct
        {
            uint16_t proc_counter;
        } flush;
    };
} cs_dbs_result_t;

const char *cs_dbs_result_type_str(cs_dbs_result_type_t type);

typedef void (*cs_dbs_on_result_cb_t)(void *ctx, cs_dbs_result_t *p_result);

cs_proc_cb_hdl_t cs_dbs_register_result_callback(cs_dbs_on_result_cb_t cb, void *ctx);
int cs_dbs_unregister_result_callback(cs_proc_cb_hdl_t hdl);

typedef struct {
    uint16_t proc_counter;
    uint8_t config_id;
    uint8_t num; /** the number of subevent results */
    const cs_sub_res_t **p_cs_sr_l; /** Will be valid until it is flushed. */
    cs_role_t role;
    cs_rtt_type_t rtt_type;
} cs_dbs_info_t;

cs_dbs_info_t cs_dbs_get_info(uint16_t connhdl, uint16_t counter_remainder, uint16_t modulo);


#ifdef __cplusplus
}
#endif

#endif
