/***************************************************************************
 *
 * Copyright 2025 BES.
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
#ifndef __WIFI_DRV_CALI_TX_CAP_H__
#define __WIFI_DRV_CALI_TX_CAP_H__

void wifi_cali_tx_cap_start_2g(uint8_t freq_index, uint16_t channel);

void wifi_cali_tx_cap_search_max_power_2g(uint16_t channel);

void wifi_cali_2g_cap_result_enable(void);

void wifi_cali_tx_cap_2g(void);

#endif //__WIFI_DRV_CALI_TX_CAP_H__