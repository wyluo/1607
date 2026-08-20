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

#ifndef __CPP_H__
#define __CPP_H__

#include <stdint.h>
#include <stdbool.h>
#include <bt.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * DEFINES
 ****************************************************************************************
 */
#define CPP_SERVICE_UUID           0x1818
#define CPP_CHAR_FEAT_UUID         0x2A65
#define CPP_CHAR_MEAS_UUID         0x2A63
#define CPP_CHAR_SEN_LOC_UUID      0x2A5D
#define CPP_CHAR_CTRL_POINT_UUID   0x2A66
#define CPP_CHAR_VCT_UUID          0x2A64
#define CPP_DESC_CCCD_UUID         0x2902

#define CPP_NTF_EN                            (0x01)
#define CPP_IND_EN                            (0x02)


#define CPP_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS

/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 *
 * ble_cppc Application Functions
 *
 ****************************************************************************************
 */

void cpp_client_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void cpp_client_disconnect(uint16_t conn_id);

void cpp_client_read(uint16_t conn_id, uint16_t hdl);

void cpp_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len);

void cpp_client_discover(uint16_t conn_id);

void cpp_client_enable_meas_ntf(uint16_t conn_id);

void cpp_client_enable_cp_ind(uint16_t conn_id);

void cpp_client_enable_vct_ntf(uint16_t conn_id);

/**
 ****************************************************************************************
 * @brief Inialize application and enable ble_cppc profile.
 *
 ****************************************************************************************
 */
bool cpp_client_init(bt_instance_t* inst);

#ifdef __cplusplus
    }
#endif

#endif //__CPP_H__