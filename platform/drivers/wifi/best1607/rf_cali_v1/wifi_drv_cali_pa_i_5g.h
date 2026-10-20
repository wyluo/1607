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
#ifndef __WIFI_DRV_CALI_PA_I_5G_H__
#define __WIFI_DRV_CALI_PA_I_5G_H__

void wifi_cali_compress_5g_pa(uint16_t channel);

void wifi_cali_compress_5g_pregain_for_1607w(uint16_t channel);

void wifi_cali_pa_i_5g(uint8_t freq_index, uint16_t channel);

void wifi_cali_pa_i_result_record_5g(uint16_t channel, uint16_t rst_index);

#endif //__WIFI_DRV_CALI_PA_I_5G_H__