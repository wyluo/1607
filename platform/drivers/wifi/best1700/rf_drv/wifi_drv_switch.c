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

#include <stdio.h>
#include "string.h"
#include <math.h>
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_iomux.h"
// #ifndef BEST2002_BOOT_FOR_DPD
// #include "sdd_22.h"
// #endif
#include "wifi_drv.h"
#include "wifi_rf_test_def.h"
#include "wifi_drv_switch.h"
#include "wifi_rf_drv_hardware.h"

/********************* inside data *********************/
static uint8_t g_sw_matrix_normal_des[] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  0,  1};
static uint8_t g_sw_matrix_on_tx_des[]  = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  0,  1};

uint16_t g_rf_sw_io_select = 0;

uint16_t wifi_rf_switch_io_get(void)
{
    if (g_rf_sw_io_select == 0)
        TRACE(1, "warning, wifi rf switch io does't init");

    return g_rf_sw_io_select;
}

#ifdef WIFI_BT_COEX_SUPPORT
POSSIBLY_UNUSED static int wifi_rf_drv_coex0_matrix(uint8_t matrix[], uint8_t epta_bt_sw)
{
    int i = 0;

    if (epta_bt_sw > 5)
        return -1;

    TRACE(0, "%s epta[0]=%d", __FUNCTION__, epta_bt_sw);
    for (i = 0; i < 32; i++) {
        if ((i>>3) == 0) {
            matrix[i] &= (~(1<<epta_bt_sw));
        } else if ((i>>3) == 1) {
            matrix[i] |= (1<<epta_bt_sw);
        } else if ((i>>3) == 2) {
            matrix[i] &= (~(1<<epta_bt_sw));
        } else {
            matrix[i] |= (1<<epta_bt_sw);
        }
    }
    return 0;
}

POSSIBLY_UNUSED static int wifi_rf_drv_coex1_matrix(uint8_t matrix[], uint8_t epta_wifi_sw)
{
    int i = 0;

    if (epta_wifi_sw > 5)
        return -1;

    TRACE(0, "%s epta[1]==%d", __FUNCTION__, epta_wifi_sw);
    for (i = 0; i < 32; i++) {
        if ((i>>3) == 0) {
            matrix[i] &= (~(1<<epta_wifi_sw));
        } else if ((i>>3) == 1) {
            matrix[i] &= (~(1<<epta_wifi_sw));
        } else if ((i>>3) == 2) {
            matrix[i] |= (1<<epta_wifi_sw);
        } else {
            matrix[i] |= (1<<epta_wifi_sw);
        }
    }
    return 0;
}

#endif

#ifdef WIFI_5G_RF_USE_EXTLNA
void wifi_rf_drv_use_extlna(void)
{
#ifndef WIFI_HOOK_MEM_SIZE
    wifi_Hook_cfg->ext_lna_gain_range_table_addr = ADDR_CPU_TO_DEV((uint32_t)&wifi_ext_fem_lna_gain_range[0]);
#else
    memcpy((void *)wifi_Hook_cfg->ext_lna_gain_range_table_addr, (void *)&wifi_ext_fem_lna_gain_range[0], sizeof(wifi_ext_fem_lna_gain_range));
#endif
    TRACE(1, "%s Line%d ext_lna_gain_range_table_addr:%x", __FUNCTION__, __LINE__, wifi_Hook_cfg->ext_lna_gain_range_table_addr);
    PATCH_FLAG_SET(WIFI_EXT_FEM_AVAILABLE);
}
#endif

/********************* interface ***********************/
//param@ sw_matrix_normal_src : dynamic trx switch.(normal mode)
//param@ sw_matrix_on_tx_src  : only static tx when wifi cali and single tone.(cali mode and test mode)
//function : config switch iomux and matrix.
void wifi_rf_drv_cfg_wifi_switch(uint8_t sw_matrix_normal_des[], uint8_t sw_matrix_on_tx_des[], uint16_t *rf_sw_io_select)
{
#ifdef WIFI_RF_SW_IO_SELECT
    TRACE(1, "%s line %d WIFI_RF_SW_IO_SELECT:%d ", __FUNCTION__, __LINE__, WIFI_RF_SW_IO_SELECT);

    uint8_t* sw_matrix_normal_src = NULL;
    uint8_t* sw_matrix_on_tx_src = NULL;

    wifi_drv_tgt_hardware_swicth_cfg(&sw_matrix_normal_src, &sw_matrix_on_tx_src);

    DUMP8("%d ", sw_matrix_normal_src, 32);
    DUMP8("%d ", sw_matrix_on_tx_src, 32);

#else
    TRACE(1, "%s line%d error: no sw matrix ", __FUNCTION__, __LINE__);
    uint8_t sw_matrix_normal_src[32] = {0};
    uint8_t sw_matrix_on_tx_src[32]  = {0};
#endif
    /* select sw4 for bt switch and sw5 for wifi switch.
       wf_fem_sw4, match epta[0], high level - pta grant bt
       wf_fem_sw5, match epta[1], high level - pta grant wifi
       set gpio fem mode. for example GPIO26/27
            shell: mw 4008600c 0x66xxxxxx; GPIO 27 match bit[31-29];GPIO 26 match bit[27-24]
            can read 0x4008600c with eshell: md 4008600c
     */

#ifdef WIFI_BT_COEX_SUPPORT
    wifi_rf_drv_coex0_matrix(sw_matrix_normal_src, 4);
    wifi_rf_drv_coex1_matrix(sw_matrix_normal_src, 5);
    wifi_rf_drv_coex0_matrix(sw_matrix_on_tx_src, 4);
    wifi_rf_drv_coex1_matrix(sw_matrix_on_tx_src, 5);
#endif
    memcpy(sw_matrix_normal_des, sw_matrix_normal_src, 32);
    memcpy(sw_matrix_on_tx_des, sw_matrix_on_tx_src, 32);
    *rf_sw_io_select = WIFI_RF_SW_IO_SELECT;

}

void set_Fem(uint8_t *sw_matrix)
{
    volatile uint32_t* matrix_reg_base = (volatile uint32_t*)0x72c0b6c8;
    uint32_t fem_matrix_word = 0;
    for(uint16_t i = 0; i < 8; i++){
        fem_matrix_word = 0;
        for(uint16_t j = 0; j < 4; j++){
            fem_matrix_word |= (sw_matrix[4*i+j] << (8*j));
        }
        *(matrix_reg_base+i) = fem_matrix_word;
    }
#if 0
    for(uint16_t i = 0; i < 8; i++){
        TRACE(0, "%s Line%d matrix[%d](%p) is %x\n", __FUNCTION__, __LINE__ ,i,matrix_reg_base+i,HW_READ_REG(matrix_reg_base+i));
    }
#endif
}
//funtion: config sw iomux and matrix.
void wifi_switch_iomux_cfg(void)
{
    //iomux
    wifi_rf_drv_cfg_wifi_switch(g_sw_matrix_normal_des, g_sw_matrix_on_tx_des, &g_rf_sw_io_select);
    TRACE(1, "%s Line%d g_rf_sw_io_select:%d", __FUNCTION__, __LINE__, g_rf_sw_io_select);
}

//funtion: nonsignaling config sw matrix.
void wifi_switch_matrix_cfg(void)
{
    set_Fem(g_sw_matrix_normal_des);
}

// uint8_t *wifi_get_rf_matrix_signaling(int *len)
// {
//     *len = sizeof(g_sw_matrix_normal_des);
//     return g_sw_matrix_normal_des;
// }

//funtion: cfg sw on tx status when cali.
void wifi_switch_matrix_on_tx_status(void)
{
    set_Fem(g_sw_matrix_on_tx_des);
}
