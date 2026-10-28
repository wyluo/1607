/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
#ifndef __ANCC_H__
#define __ANCC_H__

#include <stdio.h>
#include <bt.h>
#include "anc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ANCC_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS

#define  ANCC_MSG_MAX_LEN     (128)
#define  ANCC_TITLE_MAX_LEN   (64)
#define  ANCC_APPID_MAX_LEN   (64)
#define  ANCC_PARAM_AMX_LEN   (64)

#define  ANCC_MAX_ATT_ID        (10)

typedef struct
{
    uint8_t     event_id;
    uint8_t     event_flags;
    uint8_t     category_id;
    uint8_t     category_count;
    uint32_t    ntf_uid;
} __attribute__((packed)) anc_ntf_event_t;

typedef struct
{
    uint8_t     id;
    uint16_t    length;
    uint8_t*    data;
} anc_attr_t;

typedef struct
{
    ANC_ATTR_ID_E       id;
    uint16_t            size;
} anc_attr_id_t;

// typedef struct
// {
//     uint8_t         cmd_id;
//     uint32_t        ntf_uid;
//     uint8_t         attr_count;
//     anc_attr_id_t   attr_ids[ANCC_MAX_ATT_ID];
// } anc_ntf_attr_cmd_t;

typedef struct
{
    uint32_t        ntf_id;
    uint8_t         attr_count;
    anc_attr_t      attrs[0];
} anc_ntf_attr_rsp_t;

// typedef struct
// {
//     uint8_t         cmd_id;
//     uint32_t        identifier;
//     uint8_t         attr_count;
//     uint8_t         attr_ids[ANCC_MAX_ATT_ID];
// } anc_app_attr_cmd_t;

typedef struct
{
    char*           identifier;
    uint8_t         attr_count;
    anc_attr_t      attrs[0];
} anc_app_attr_rsp_t;

// typedef struct
// {
//     uint8_t         cmd_id;
//     uint32_t        ntf_uid;
//     uint8_t         act_id;
// } __attribute__((packed)) anc_ntf_act_cmd_t;


/*
 * DEFINES
 ****************************************************************************************
 */

typedef void (*ancc_recv_ntf_callback)(uint16_t conn_id, anc_ntf_event_t* ntf_evt);

typedef void (*ancc_get_ntf_attr_callback)(uint16_t conn_id, anc_ntf_attr_rsp_t* rsp);

typedef void (*ancc_get_app_attr_callback)(uint16_t conn_id, anc_app_attr_rsp_t* rsp);

typedef struct
{
    ancc_recv_ntf_callback      recv_ntf_cb;
    ancc_get_ntf_attr_callback  get_ntf_attr_cb;
    ancc_get_app_attr_callback  get_app_attr_cb;
} ancc_callback_t;

/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 *
 * ble_ancc Application Functions
 *
 ****************************************************************************************
 */
/**
 ****************************************************************************************
 * @brief Inialize application and enable ble_ancc profile.
 *
 ****************************************************************************************
 */
void anc_client_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void anc_client_disconnect(uint16_t conn_id);

void anc_client_discover(uint16_t conn_id);

void anc_client_enable_ntf(uint16_t conn_id);

void anc_client_get_notification_attrs(uint16_t conn_id, uint32_t uid, uint8_t attr_cout, anc_attr_id_t* attr_ids);

void anc_client_get_app_attrs(uint16_t conn_id, const char* identifier, uint8_t attr_count, ANC_APP_ATTR_ID_E* attr_ids);

void anc_client_send_notifcation_ctrl_cmd(uint16_t conn_id, uint32_t ntf_uid, ANC_ACTION_ID_E act_id);

/**
 ****************************************************************************************
 * @brief Read ANC attribute from the server with the given connection index and the 
 * attribute handle.
 *
 ****************************************************************************************
 */
void anc_client_read(uint16_t conn_id, uint16_t hdl);

/**
 ****************************************************************************************
 * @brief Write ANC attribute to the server with the given connection index and the 
 * attribute handle.
 *
 ****************************************************************************************
 */
void anc_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len);

bool anc_client_init(bt_instance_t* inst);

void anc_client_deinit(void);

void anc_client_register_callback(ancc_callback_t* callbacks);

#ifdef __cplusplus
    }
#endif
/// @} ANCC

#endif  /* __ANCC_H__ */