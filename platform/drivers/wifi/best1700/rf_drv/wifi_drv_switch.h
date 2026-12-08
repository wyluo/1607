/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __WIFI_DRV_SWITCH_H__
#define  __WIFI_DRV_SWITCH_H__

/*********************** macro *************************/



/*********************** enum **************************/


/*********************** struct ************************/

/********************** extern *************************/
/********************* interface ***********************/
// void set_Fem(uint8_t *sw_matrix);

void wifi_switch_iomux_cfg(void);

void wifi_switch_matrix_cfg(void);

// uint8_t *wifi_get_rf_matrix_signaling(int *len);
#ifdef WIFI_5G_RF_USE_EXTLNA
void wifi_rf_drv_use_extlna(void);
#endif
void wifi_switch_matrix_on_tx_status(void);

uint16_t wifi_rf_switch_io_get(void);

#endif

