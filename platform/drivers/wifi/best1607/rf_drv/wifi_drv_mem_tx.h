/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef __WIFI_DRV_MEM_TX_H__
#define __WIFI_DRV_MEM_TX_H__

#include "wifi_drv.h"
#include "plat_addr_map.h"
#include "wifi_rf_test_def.h"
/***********************   macro   **********************/
#define wifi_rf_delay(delay)       osDelay(delay)
/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/

void wifi_tx_triangle_pre(void);

void wifi_tx_triangle_post(void);

void wifi_triangle_send_test(uint16_t step, uint16_t gain, uint32_t len);

void wifi_mem_tx_pre(void);

void wifi_mem_tx_post(void);

void wifi_drv_mem_tx_test(uint8_t src_data_select, uint8_t mem_mux);

#endif //__WIFI_DRV_MEM_TX_H__
