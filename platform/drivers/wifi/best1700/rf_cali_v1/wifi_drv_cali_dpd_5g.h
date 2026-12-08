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

#ifndef __WIFI_DRV_CALI_DPD_5G_H__
#define __WIFI_DRV_CALI_DPD_5G_H__

void wifi_cali_pa_i_5g(uint8_t freq_index);

void wifi_cali_dpd_1700_5G(uint8_t freq_index, uint8_t band);

void wifi_5g_tx_gain_init(uint16_t channel, int current_centigrade);

void wifi_rf_dpd_5g_search_tpc_gain(void);

#endif