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
#include "wifi_drv_agc.h"
#include "wifi_drv.h"
/********************* outside data ********************/



/********************* inside data *********************/

SRAM_DATA_LOC uint32_t g_wifi_rx_rssi_offset[6][8] =
{
   //Channel 2G 0-14       2720HP 2720W  2721HP
    {0,   14,  0x72c0b3dc, 0x000, 0x006, 0x008, 0x3ff, 0},
    //Channel 5G 32-65
    {32,  65,  0x72c0b3dc, 0x008, 0x018, 0x010, 0x3ff, 0},
    //Channel 5G 99-128
    {99,  128, 0x72c0b3dc, 0x006, 0x01A, 0x010, 0x3ff, 0},
    //Channel 5G 129-177
    {129, 177, 0x72c0b3dc, 0x008, 0x018, 0x010, 0x3ff, 0},
    //Channel 6G 1-53
    {191, 243, 0x72c0b3dc, 0x008, 0x010, 0x010, 0x3ff, 0},
    //Channel 6G 55-101
    {245, 291, 0x72c0b3dc, 0x008, 0x01c, 0x010, 0x3ff, 0},
 };

/********************* interface ***********************/
