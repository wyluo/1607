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

#ifndef __CSCP_H__
#define __CSCP_H__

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
#define CSCP_SERVICE_UUID              0x1816
#define CSCP_CHAR_MEAS_UUID            0x2A5B
#define CSCP_CHAR_FEAT_UUID            0x2A5C
#define CSCP_CHAR_SEN_LOC_UUID         0x2A5D
#define CSCP_CHAR_SC_CTRL_POINT_UUID   0x2A55
#define CSCP_DESC_CCCD_UUID            0x2902

#define CSCP_NTF_EN                            (0x01)
#define CSCP_IND_EN                            (0x02)


#define CSCP_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS

/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 *
 * ble_cscpc Application Functions
 *
 ****************************************************************************************
 */

void cscp_client_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void cscp_client_disconnect(uint16_t conn_id);

void cscp_client_read(uint16_t conn_id, uint16_t hdl);

void cscp_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len);

void cscp_client_discover(uint16_t conn_id);

void cscp_client_enable_meas_ntf(uint16_t conn_id);

void cscp_client_enable_sc_cp_ind(uint16_t conn_id);


/**
 ****************************************************************************************
 * @brief Inialize application and enable ble_cscpc profile.
 *
 ****************************************************************************************
 */
bool cscp_client_init(bt_instance_t* inst);

#ifdef __cplusplus
    }
#endif

#endif //__CSCP_H__