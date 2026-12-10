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
#include "hal_iomux.h"
#include "wifi_drv.h"
#include "wifi_drv_switch.h"
#include "stdlib.h"
#include "wifi_drv_cali_common.h"
#include "reg_wifi_best1607.h"

/********************* inside data *********************/
#define WIFI_RF_SW_CFG_NUM                     5
#define WIFI_RX_GAIN_PARAM_NUM                 26

#if (WIFI_RF_SW_IO_SELECT == 2)
#define WIFI_RF_SW_CFG_IDX    WIFI_RF_SW_CFG_SW2

#elif ((5 == WIFI_RF_SW_IO_SELECT) || (6 == WIFI_RF_SW_IO_SELECT) || \
       (7 == WIFI_RF_SW_IO_SELECT))
#define WIFI_RF_SW_CFG_IDX    WIFI_RF_SW_CFG_SW567

#elif (WIFI_RF_SW_IO_SELECT == 8)
#define WIFI_RF_SW_CFG_IDX    WIFI_RF_SW_CFG_SW8

#elif (WIFI_RF_SW_IO_SELECT == 9)
#define WIFI_RF_SW_CFG_IDX    WIFI_RF_SW_CFG_SW9

#elif (WIFI_RF_SW_IO_SELECT == 11)
#define WIFI_RF_SW_CFG_IDX    WIFI_RF_SW_CFG_SW11
#endif

/*
    index0:switch number
    index1:dig_rx_gain_range_left
    index2:dig_rx_gain_range_right
    index3:ana_rx_gain_range_left
    index4:ana_rx_gain_range_right
*/
#if ((2 == WIFI_RF_SW_IO_SELECT) || (5 == WIFI_RF_SW_IO_SELECT) || \
     (6 == WIFI_RF_SW_IO_SELECT) || (7 == WIFI_RF_SW_IO_SELECT) || \
     (8 == WIFI_RF_SW_IO_SELECT) || (9 == WIFI_RF_SW_IO_SELECT) || \
     (11 == WIFI_RF_SW_IO_SELECT))

static const uint8_t g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_NUM][WIFI_RX_GAIN_PARAM_NUM] = {
    [WIFI_RF_SW_CFG_SW2] = {
        //2G FEM
        0x05,
        0x2D, 0x3F, 0x0C, 0x0F,
        //5G FEM
        0x01,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        //6G FEM
        0x2B, 0x3F, 0x0C, 0x0F,
        0x2B, 0x3F, 0x0C, 0x0F,
    },
    [WIFI_RF_SW_CFG_SW567] = {
        //2G FEM
        0x05,
        0x2D, 0x3F, 0x0C, 0x0F,
        //5G FEM
        0x01,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        //6G FEM
        0x2B, 0x3F, 0x0D, 0x0F,
        0x2B, 0x3F, 0x0C, 0x0F,
    },
    [WIFI_RF_SW_CFG_SW8] = {
        //2G FEM
        0x07,
        0x01, 0x01, 0x01, 0x01,
        //5G FEM
        0x04,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        //6G FEM
        0x2B, 0x3F, 0x0C, 0x0F,
        0x2B, 0x3F, 0x0C, 0x0F,
    },
    [WIFI_RF_SW_CFG_SW9] = {
        //2G FEM
        0x03,
        0x01, 0x2A, 0x00, 0x0B,
        //5G FEM
        0x01,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        //6G FEM
        0x2B, 0x3F, 0x0C, 0x0F,
        0x2B, 0x3F, 0x0C, 0x0F,
    },
    [WIFI_RF_SW_CFG_SW11] = {
        //2G FEM
        0x05,
        0x2D, 0x3F, 0x0C, 0x0F,
        //5G FEM
        0x00,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        0x32, 0x3F, 0x0D, 0x0F,
        //6G FEM
        0x32, 0x3F, 0x0D, 0x0F,
        0x31, 0x3F, 0x0D, 0x0F,
    },
};

#define WIFI_2G_FEM_SW_NUM                  g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_2G_FEM_SW]

#define WIFI_2G_DIG_RX_GAIN_RANGE0_L        g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_2G_DIG_L]
#define WIFI_2G_DIG_RX_GAIN_RANGE0_H        g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_2G_DIG_H]
#define WIFI_2G_ANA_RX_GAIN_RANGE0_L        g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_2G_ANA_L]
#define WIFI_2G_ANA_RX_GAIN_RANGE0_H        g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_2G_ANA_H]

#define WIFI_5G_FEM_SW_NUM                  g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_FEM_SW]

#define WIFI_5G_SEG1_DIG_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S1_DIG_L]
#define WIFI_5G_SEG1_DIG_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S1_DIG_H]
#define WIFI_5G_SEG1_ANA_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S1_ANA_L]
#define WIFI_5G_SEG1_ANA_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S1_ANA_H]

#define WIFI_5G_SEG2_DIG_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S2_DIG_L]
#define WIFI_5G_SEG2_DIG_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S2_DIG_H]
#define WIFI_5G_SEG2_ANA_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S2_ANA_L]
#define WIFI_5G_SEG2_ANA_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S2_ANA_H]

#define WIFI_5G_SEG3_DIG_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S3_DIG_L]
#define WIFI_5G_SEG3_DIG_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S3_DIG_H]
#define WIFI_5G_SEG3_ANA_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S3_ANA_L]
#define WIFI_5G_SEG3_ANA_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_5G_S3_ANA_H]

#define WIFI_6G_SEG1_DIG_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S1_DIG_L]
#define WIFI_6G_SEG1_DIG_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S1_DIG_H]
#define WIFI_6G_SEG1_ANA_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S1_ANA_L]
#define WIFI_6G_SEG1_ANA_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S1_ANA_H]

#define WIFI_6G_SEG2_DIG_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S2_DIG_L]
#define WIFI_6G_SEG2_DIG_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S2_DIG_H]
#define WIFI_6G_SEG2_ANA_RX_GAIN_RANGE0_L   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S2_ANA_L]
#define WIFI_6G_SEG2_ANA_RX_GAIN_RANGE0_H   g_wifi_rx_lna_cfg[WIFI_RF_SW_CFG_IDX][WIFI_RX_GAIN_6G_S2_ANA_H]

SRAM_DATA_LOC uint16_t wifi_ext_fem_lna_gain_range[6][3] =
{
    {WIFI_2G_FEM_SW_NUM, WIFI_2G_DIG_RX_GAIN_RANGE0_L,      WIFI_2G_DIG_RX_GAIN_RANGE0_H},//2g fem, dig lna range:0x2f~0x3f

    {WIFI_5G_FEM_SW_NUM, WIFI_5G_SEG1_DIG_RX_GAIN_RANGE0_L, WIFI_5G_SEG1_DIG_RX_GAIN_RANGE0_H},//5g fem, dig lna range:0x32~0x3f
    {WIFI_5G_FEM_SW_NUM, WIFI_5G_SEG2_DIG_RX_GAIN_RANGE0_L, WIFI_5G_SEG2_DIG_RX_GAIN_RANGE0_H},//5g fem, dig lna range:0x32~0x3f
    {WIFI_5G_FEM_SW_NUM, WIFI_5G_SEG3_DIG_RX_GAIN_RANGE0_L, WIFI_5G_SEG3_DIG_RX_GAIN_RANGE0_H},//5g fem, dig lna range:0x32~0x3f

    {WIFI_5G_FEM_SW_NUM, WIFI_6G_SEG1_DIG_RX_GAIN_RANGE0_L, WIFI_6G_SEG1_DIG_RX_GAIN_RANGE0_H},//5g fem, 6g seg1 dig lna range:0x32~0x3f
    {WIFI_5G_FEM_SW_NUM, WIFI_6G_SEG2_DIG_RX_GAIN_RANGE0_L, WIFI_6G_SEG2_DIG_RX_GAIN_RANGE0_H},//5g fem, 6g seg2 dig lna range:0x32~0x3f
};

void wifi_ext_fem_lna_umac2lmac_addr(void)
{
#ifndef WIFI_HOOK_MEM_SIZE
    wifi_Hook_cfg->ext_lna_gain_range_table_addr = ADDR_CPU_TO_DEV((uint32_t)wifi_ext_fem_lna_gain_range);
#else
    memcpy((void *)wifi_Hook_cfg->ext_lna_gain_range_table_addr, (void *)wifi_ext_fem_lna_gain_range, sizeof(wifi_ext_fem_lna_gain_range));
#endif
    HOOK_FLAG_SET(patch, WIFI_EXT_FEM_AVAILABLE);
}

uint16_t wifi_ext_fem_lna_ana_gain_range[6][3] =
{
    {WIFI_2G_FEM_SW_NUM, WIFI_2G_ANA_RX_GAIN_RANGE0_L,      WIFI_2G_ANA_RX_GAIN_RANGE0_H},//2g fem, ana lna range: 0x0c~0x0f

    {WIFI_5G_FEM_SW_NUM, WIFI_5G_SEG1_ANA_RX_GAIN_RANGE0_L, WIFI_5G_SEG1_ANA_RX_GAIN_RANGE0_H},//5g fem, ana lna range: 0x0d~0x0f
    {WIFI_5G_FEM_SW_NUM, WIFI_5G_SEG2_ANA_RX_GAIN_RANGE0_L, WIFI_5G_SEG2_ANA_RX_GAIN_RANGE0_H},//5g fem, ana lna range: 0x0d~0x0f
    {WIFI_5G_FEM_SW_NUM, WIFI_5G_SEG3_ANA_RX_GAIN_RANGE0_L, WIFI_5G_SEG3_ANA_RX_GAIN_RANGE0_H},//5g fem, ana lna range: 0x0d~0x0f

    {WIFI_5G_FEM_SW_NUM, WIFI_6G_SEG1_ANA_RX_GAIN_RANGE0_L, WIFI_6G_SEG1_ANA_RX_GAIN_RANGE0_H},//5g fem, 6g seg1 ana lna range: 0x0d~0x0f
    {WIFI_5G_FEM_SW_NUM, WIFI_6G_SEG2_ANA_RX_GAIN_RANGE0_L, WIFI_6G_SEG2_ANA_RX_GAIN_RANGE0_H},//5g fem, 6g seg2 ana lna range: 0x0d~0x0f
};

void wifi_ext_fem_lna_dr_on(void)
{
    uint32_t val_u32;
    val_u32 = HW_READ_REG(0x72c0b6e8);
    val_u32 |= (DIG_REG_CFG_EXT_LNA_EN_DR | DIG_REG_CFG_EXT_LNA_EN);
    HW_WRITE_REG(0x72c0b6e8, val_u32);
}

void wifi_ext_fem_lna_dr_off(void)
{
    uint32_t val_u32;
    val_u32 = HW_READ_REG(0x72c0b6e8);
    val_u32 |= DIG_REG_CFG_EXT_LNA_EN_DR;
    val_u32 &= ~DIG_REG_CFG_EXT_LNA_EN;
    HW_WRITE_REG(0x72c0b6e8, val_u32);
}

void wifi_ext_fem_lna_set(bool enable, uint16_t rx_ana_agc_index, uint16_t channel, uint16_t band)
{
    if (enable) {
        uint16_t range_idx;
        if (channel <= 14 && band == BAND_2G4)
            range_idx = 0;
        else
            range_idx = 1;
        if (HOOK_FLAG_IS_SET(patch, WIFI_EXT_FEM_AVAILABLE)) {
            if (rx_ana_agc_index >= wifi_ext_fem_lna_ana_gain_range[range_idx][1] && rx_ana_agc_index <= wifi_ext_fem_lna_ana_gain_range[range_idx][2]) {
                wifi_ext_fem_lna_dr_on();
            } else {
                wifi_ext_fem_lna_dr_off();
            }
        }
    }
}

void wifi_ext_fem_lna_clr()
{
    uint32_t val_u32;
    val_u32 = HW_READ_REG(0x72c0b6e8);
    val_u32 &= ~(DIG_REG_CFG_EXT_LNA_EN_DR | DIG_REG_CFG_EXT_LNA_EN);
    HW_WRITE_REG(0x72c0b6e8, val_u32);
}

/**
 * @brief Check whether the external FEM (Front-End Module) is enabled.
 *
 * @return true  if external FEM is enabled.
 * @return false if external FEM is disabled (internal PA is used).
 */
bool wifi_ext_fem_enable(void)
{
    return true;
}

#else

void wifi_ext_fem_lna_dr_on(void)
{

}

void wifi_ext_fem_lna_dr_off(void)
{

}

void wifi_ext_fem_lna_set(bool enable __attribute__((unused)),
                           uint16_t rx_ana_agc_index __attribute__((unused)),
                           uint16_t channel __attribute__((unused)),
                           uint16_t band __attribute__((unused)))
{

}

void wifi_ext_fem_lna_clr(void)
{

}

/**
 * @brief Check whether the external FEM (Front-End Module) is enabled.
 *
 * @return true  if external FEM is enabled.
 * @return false if external FEM is disabled (internal PA is used).
 */
bool wifi_ext_fem_enable(void)
{
    return false;
}
#endif

static uint8_t g_sw_matrix_normal_des[] = {0,  1,  2,  3,  4,  5,  6,  7,
                                           0,  1,  2,  3,  4,  5,  6,  7,
                                           0,  1,  2,  3,  4,  5,  6,  7,
                                           0,  1,  2,  3,  4,  5,  6,  7};
static uint8_t g_sw_matrix_on_tx_des[]  = {0,  1,  2,  3,  4,  5,  6,  7,
                                           0,  1,  2,  3,  4,  5,  6,  7,
                                           0,  1,  2,  3,  4,  5,  6,  7,
                                           0,  1,  2,  3,  4,  5,  6,  7};

static uint16_t g_rf_sw_io_select = 0;
/********************* interface ***********************/

uint16_t wifi_rf_switch_io_get(void)
{
    if (g_rf_sw_io_select == 0)
        TRACE(1, "warning, wifi rf switch io does't init");

    return g_rf_sw_io_select;
}

//funtion: config sw matrix.
void set_Fem(uint8_t *sw_matrix)
{
    TRACE(0, "%s Line%d", __FUNCTION__, __LINE__);

    volatile uint32_t *matrix_reg_base = (volatile uint32_t *)0x72c0b6c8;

    uint32_t fem_matrix_word = 0;
    for(uint16_t i = 0; i < 8; i++) {
        fem_matrix_word = 0;
        for(uint16_t j = 0; j < 4; j++) {
            fem_matrix_word |= (sw_matrix[4 * i + j] << (8 * j));
        }
        *(matrix_reg_base + i) = fem_matrix_word;
    }
#if 0 //debug only
    for(uint16_t i = 0; i < 8; i++) {
        TRACE(0, "%s Line%d matrix[%d](%p) is %x\n", __FUNCTION__, __LINE__ ,i , matrix_reg_base+i, HW_READ_REG(matrix_reg_base+i));
    }
#endif
}

//funtion: config sw iomux.
void wifi_switch_iomux_cfg(void)
{
    wifi_drv_switch_matrix_cfg(g_sw_matrix_normal_des, g_sw_matrix_on_tx_des, &g_rf_sw_io_select);
    TRACE(1, "%s Line%d g_rf_sw_io_select:%d", __FUNCTION__, __LINE__, g_rf_sw_io_select);
    wifi_Hook_cfg->switch_control_io = wifi_rf_switch_io_get();
}

//funtion: nonsignaling config sw matrix.
void wifi_switch_matrix_cfg(void)
{
    set_Fem(g_sw_matrix_normal_des);
}

//funtion: cfg sw on tx status when cali.
void wifi_switch_matrix_on_tx_status(void)
{
    set_Fem(g_sw_matrix_on_tx_des);
}

void hal_gen_fem_matrix(uint8_t *fem_matrix, uint8_t (*fem_table)[6]) {
    int i,j;

    for(i=0;i<32;i++){
        *(fem_matrix+i) = 0;
        for(j=0;j<6;j++){
            *(fem_matrix+i) |= fem_table[i][j] << (5-j);
        }
    }
}

void wifi_drv_switch_matrix_table_set(uint8_t (*sw_matrix_normal)[6], uint8_t (*sw_matrix_on_tx)[6])
{
    //epta[1:0]: 0 -> no bt/wf; 01 ->  bt;  10 -> wf;  11 -> bt&wf
    //txon:      0 -> no tx;     1 ->  tx
    //rxon:      0 -> no rx;     1 ->  rx
    //band:      0 -> 2.4g;      1 ->  5g
#ifdef WIFI_RF_SW_IO_SELECT

#if (1 == WIFI_RF_SW_IO_SELECT)
    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    1,    0,    0,   }   //   1         1        1       1       1
    };

    hal_iomux_set_wifi_switch(14);//wifi 5g tx, 0：wifi 5g rx
    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));
#elif (2 == WIFI_RF_SW_IO_SELECT)
    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       1       1
        {  0,    1,    0,    1,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    1,    1,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    1,    1,    0,   },  //   1         0        0       1       1
        {  0,    1,    0,    1,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    1,    0,    1,   },  //   1         0        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    1,    1,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    1,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       1       1

        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       1       1

        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       1       1

        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        1       1       0
        {  0,    1,    0,    1,    0,    1,   }   //   1         1        1       1       1
    };

    //5g FEM
    hal_iomux_set_wifi_switch(0);//sw0 5g pa en
    hal_iomux_set_wifi_switch(1);//sw1 5g lna en
    //2g fem
#ifdef WIFI_BT_COEX_SUPPORT
    hal_iomux_set_wifi_switch(02);//sw2 2g trx switch
    hal_iomux_set_wifi_switch(04);//sw4 wifi 2g/bt pa en
    hal_iomux_set_wifi_switch(05);//sw5 wifi 2g/bt lna en
#endif

    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));

    wifi_ext_fem_lna_umac2lmac_addr();
#elif (3 == WIFI_RF_SW_IO_SELECT)
    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    0,    1,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    0,    1,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    0,    1,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    0,    1,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        0       1       1
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        1       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    1,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    1,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    1,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    1,   }   //   1         1        1       1       1
    };

    hal_iomux_set_wifi_switch(12);//wifi 5g tx, 0：wifi 5g rx
    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));
#elif (4 == WIFI_RF_SW_IO_SELECT)
    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    1,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    1,    0,    0,   }   //   1         1        1       1       1
    };

    hal_iomux_set_wifi_switch(14);//wifi 5g tx, 0：wifi 5g rx
    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));
#elif ((5 == WIFI_RF_SW_IO_SELECT) || (6 == WIFI_RF_SW_IO_SELECT) || (7 == WIFI_RF_SW_IO_SELECT))

    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       1       1
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    0,    0,    1,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        0       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        0       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        0       1       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        0       1       1
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        1       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        1       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        1       1       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         0        1       1       1

        {  0,    1,    0,    0,    0,    1,   },  //   0         1        0       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         1        0       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   0         1        0       1       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         1        0       1       1
        {  0,    1,    0,    0,    0,    1,   },  //   0         1        1       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         1        1       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   0         1        1       1       0
        {  0,    1,    0,    0,    0,    1,   },  //   0         1        1       1       1

        {  0,    1,    0,    0,    0,    1,   },  //   1         0        0       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   1         0        0       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   1         0        0       1       0
        {  0,    1,    0,    0,    0,    1,   },  //   1         0        0       1       1
        {  0,    1,    0,    0,    0,    1,   },  //   1         0        1       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   1         0        1       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   1         0        1       1       0
        {  0,    1,    0,    0,    0,    1,   },  //   1         0        1       1       1

        {  0,    1,    0,    0,    0,    1,   },  //   1         1        0       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   1         1        0       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   1         1        0       1       0
        {  0,    1,    0,    0,    0,    1,   },  //   1         1        0       1       1
        {  0,    1,    0,    0,    0,    1,   },  //   1         1        1       0       0
        {  0,    1,    0,    0,    0,    1,   },  //   1         1        1       0       1
        {  0,    1,    0,    0,    0,    1,   },  //   1         1        1       1       0
        {  0,    1,    0,    0,    0,    1,   }   //   1         1        1       1       1
    };

    //5g FEM
    hal_iomux_set_wifi_switch(0);//sw0 5g pa en
    hal_iomux_set_wifi_switch(1);//sw1 5g lna en
#if (7 == WIFI_RF_SW_IO_SELECT)
    hal_iomux_set_wifi_switch(2);//double antenna ctrl
#endif
    //2g fem
#ifdef WIFI_BT_COEX_SUPPORT
    hal_iomux_set_wifi_switch(04);//sw4 wifi 2g/bt pa en
    hal_iomux_set_wifi_switch(05);//sw5 wifi 2g/bt lna en
#endif

    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));

    wifi_ext_fem_lna_umac2lmac_addr();
#elif (8 == WIFI_RF_SW_IO_SELECT)

    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    1,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    1,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    1,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    1,    0,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        0       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        0       1       1
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        1       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    1,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    1,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    1,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    1,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    1,    0,    0,    0,   }   //   1         1        1       1       1
    };

    //5g FEM
    hal_iomux_set_wifi_switch(3);//sw3 5g pa en
    hal_iomux_set_wifi_switch(4);//sw4 5g lna en cfg in fw
    hal_iomux_set_wifi_switch(13);//sw1 static double antenna ctrl

    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));

    wifi_ext_fem_lna_umac2lmac_addr();
#elif (9 == WIFI_RF_SW_IO_SELECT)

    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  1,    0,    0,    1,    0,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       0       1
        {  1,    0,    0,    1,    0,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        0       1       1
        {  0,    1,    0,    1,    0,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    1,    0,    1,   },  //   1         0        1       0       1
        {  1,    0,    0,    1,    0,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         0        1       1       1

        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   0         1        1       1       1

        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         0        1       1       1

        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       1       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        0       1       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        1       0       0
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        1       0       1
        {  0,    1,    0,    1,    0,    1,   },  //   1         1        1       1       0
        {  0,    1,    0,    1,    0,    1,   }   //   1         1        1       1       1
    };

    //5g FEM
    hal_iomux_set_wifi_switch(00);//sw0 5g pa en
    hal_iomux_set_wifi_switch(01);//sw1 5g lna en cfg in fw
    //2g FEM
#ifdef WIFI_BT_COEX_SUPPORT
    hal_iomux_set_wifi_switch(02);//sw2 2g wifi/bt switch
    hal_iomux_set_wifi_switch(03);//sw3 2g lna bypass
    hal_iomux_set_wifi_switch(04);//sw4 2g pa en
    hal_iomux_set_wifi_switch(05);//sw5 2g rx lna en
#endif
    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));

    wifi_ext_fem_lna_umac2lmac_addr();
#elif (10 == WIFI_RF_SW_IO_SELECT)

    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    1,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    1,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       1       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    1,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    1,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    1,    1,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    1,    1,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    1,    1,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    1,    1,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        0       1       1
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        1       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    1,    1,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    1,    1,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    1,    1,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    1,    1,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    1,    1,   }   //   1         1        1       1       1
    };

    //5g sw
    hal_iomux_set_wifi_switch(00);//sw0 5g tx on
    hal_iomux_set_wifi_switch(01);//sw1 Power the switch

    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));
#elif (11 == WIFI_RF_SW_IO_SELECT)

    static const uint8_t sw_matrix_normal_src_table [32][6] = {
        //sw5   sw4   sw3   sw2   sw1   sw0         epta[1]   epta[0]   txon    rxon    band
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       0       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        0       1       1
        {  0,    1,    1,    0,    1,    0,   },  //   1         0        1       0       0
        {  0,    0,    0,    1,    0,    0,   },  //   1         0        1       0       1
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        1       1       0
        {  0,    0,    0,    0,    1,    0,   },  //   1         0        1       1       1

        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    0,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    0,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    static const uint8_t sw_matrix_on_tx_src_table [32][6] = {
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        0       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        0       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        0       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        0       1       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        1       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        1       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        1       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         0        1       1       1

        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        0       1       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   0         1        1       1       1

        {  0,    1,    0,    0,    0,    0,   },  //   1         0        0       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        0       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        0       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        0       1       1
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        1       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        1       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        1       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   1         0        1       1       1

        {  0,    1,    0,    0,    0,    0,   },  //   1         1        0       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   1         1        0       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   1         1        0       1       0
        {  0,    1,    0,    0,    0,    0,   },  //   1         1        0       1       1
        {  0,    1,    0,    0,    0,    0,   },  //   1         1        1       0       0
        {  0,    1,    0,    0,    0,    0,   },  //   1         1        1       0       1
        {  0,    1,    0,    0,    0,    0,   },  //   1         1        1       1       0
        {  0,    1,    0,    0,    0,    0,   }   //   1         1        1       1       1
    };

    const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_gpio[] = {
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux_gpio, ARRAY_SIZE(pinmux_gpio));

    hal_gpio_pin_set_dir(HAL_GPIO_PIN_P2_1, HAL_GPIO_DIR_OUT, 1);//2G RF SWITCH ENABLE VDD
    hal_gpio_pin_set_dir(HAL_GPIO_PIN_P0_7, HAL_GPIO_DIR_OUT, 1);//Enable ext DCDC 3p3v for 2G and 5G FEM VDD

#ifdef WIFI_BT_COEX_SUPPORT
    //2g fem
    /* Set GPIO03 to GPIO function bypass FEM en */
    hal_iomux_bypass_2g_ext_fem_init();

    hal_iomux_set_wifi_switch(04);//sw4 wifi 2g/bt pa en
    hal_iomux_set_wifi_switch(05);//sw5 wifi 2g/bt lna en
#endif
    //5g fem
    hal_iomux_set_wifi_switch(00);//sw0 wifi 5g/bt pa en
    hal_iomux_set_wifi_switch(01);//sw1 wifi 5g/bt lna en
    /* Set GPIO02 to GPIO function bypass FEM en */
    hal_iomux_set_function(HAL_GPIO_PIN_P0_2, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_OP_CLEAN_OTHER_FUNC_BIT);


    memcpy(sw_matrix_normal, sw_matrix_normal_src_table, sizeof(sw_matrix_normal_src_table));
    memcpy(sw_matrix_on_tx, sw_matrix_on_tx_src_table, sizeof(sw_matrix_on_tx_src_table));

    wifi_ext_fem_lna_umac2lmac_addr();
#else
    #error "Unsupported WIFI_RF_SW_IO_SELECT"
#endif
#endif
}

/*
param@ sw_matrix_normal_src : dynamic trx switch.(normal mode)
param@ sw_matrix_on_tx_src : only static tx when wifi cali and single tone.(cali mode and test mode)
function : config switch iomux and matrix.
*/
void wifi_drv_switch_matrix_cfg(uint8_t sw_matrix_normal_des[], uint8_t sw_matrix_on_tx_des[], uint16_t *rf_sw_io_select)
{
#ifdef WIFI_RF_SW_IO_SELECT

    uint8_t (*sw_matrix_normal_src_table)[6] = malloc(sizeof(uint8_t) * 32 * 6);
    if (sw_matrix_normal_src_table == NULL) {
        TRACE(0, "malloc sw_matrix_normal_src_table fail");
        return;
    }
    uint8_t (*sw_matrix_on_tx_src_table)[6] = malloc(sizeof(uint8_t) * 32 * 6);
    if (sw_matrix_on_tx_src_table == NULL) {
        TRACE(0, "malloc sw_matrix_on_tx_src_table fail");
        free(sw_matrix_normal_src_table);
        return;
    }

    TRACE(1, "%s line %d WIFI_RF_SW_IO_SELECT:%d ", __FUNCTION__, __LINE__, WIFI_RF_SW_IO_SELECT);

    wifi_drv_switch_matrix_table_set(sw_matrix_normal_src_table, sw_matrix_on_tx_src_table);

    uint8_t sw_matrix_normal_src_temp[32] = {0};

    uint8_t g_sw_matrix_on_tx_src_temp[32] = {0};

    hal_gen_fem_matrix(sw_matrix_normal_src_temp, sw_matrix_normal_src_table);
    hal_gen_fem_matrix(g_sw_matrix_on_tx_src_temp, sw_matrix_on_tx_src_table);

    memcpy(sw_matrix_normal_des, sw_matrix_normal_src_temp, sizeof(sw_matrix_normal_src_temp));
    memcpy(sw_matrix_on_tx_des, g_sw_matrix_on_tx_src_temp, sizeof(g_sw_matrix_on_tx_src_temp));

    free(sw_matrix_normal_src_table);
    free(sw_matrix_on_tx_src_table);

    *rf_sw_io_select = WIFI_RF_SW_IO_SELECT;
#endif

    DUMP8("%d ", sw_matrix_normal_des, 32);
    DUMP8("%d ", sw_matrix_on_tx_des, 32);

}
