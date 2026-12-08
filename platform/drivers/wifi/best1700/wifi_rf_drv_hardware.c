/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#include "wifi_rf_drv_hardware.h"
#include "wifi_rf_drv_hardware_cfg.h"
#include "hal_gpio.h"
#include "hal_trace.h"
#include "pmu.h"

/********************* outside data ********************/



/********************* inside data *********************/
#if (WIFI_RF_SW_IO_SELECT == 1 || WIFI_RF_SW_IO_SELECT == 2)
// lna reg 0x330~0x348 open init_flag
uint16_t wifi_agc_lna[2][25] =
{
    //0:2g 20m
    {
        //330,     331,    332,    333,    334,    335,    336,    337,    338,    339,    33a,    33b
        0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59D1, 0x59B1, 0x5991,
        //33c,     33d,    33e    33f,    340,    341,    342,    343,    344,    345,    346,    347
        0x5991, 0x5181, 0x5181, 0x5381, 0x5381, 0x5381, 0x538F, 0x538F, 0x538F, 0x638F, 0x638F, 0x638F,
        //348,
        0x638f,
    },
    //2:5g 20m
    {
        //330,     331,    332,    333,    334,    335,    336,    337,    338,    339,    33a,    33b
        0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000,
        //33c,     33d,    33e    33f,    340,    341,    342,    343,    344,    345,    346,    347
        0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x6000, 0x6000, 0x7000,
        //348,
        0x7000,
    },
};

// agc_lna_5g reg 0x369~0x381 open init_flag
uint16_t wifi_agc_lna_5g[2][25] =
{
    //0:2g 20m
    {
        //369,     36a,    36b,    36c,    36d,    36e,    36f,    370,    371,    372,    373,    374
        0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31,
        //375,     376,    377,    378,    379,    37a     37b,    37c     37d,    37e,    37f,    380
        0x5C31, 0x5401, 0x5401, 0x540F, 0x540F, 0x540F, 0x540F, 0x540F, 0x540F, 0x640F, 0x640F, 0x740F,
        //381
        0x738f,
    },
    //2:5g 20m
    {
        //369,     36a,    36b,    36c,    36d,    36e,    36f,    370,    371,    372,    373,    374
        0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x58B1, 0x5991,
        //375,     376,    377,    378,    379,    37a     37b,    37c     37d,    37e,    37f,    380
        0x5981, 0x5181, 0x5181, 0x518F, 0x518F, 0x528F, 0x528F, 0x538F, 0x538F, 0x638F, 0x638F, 0x738F,
        //381
        0x738f,
    },
};

// i2v_inres,lna_s_gm_pu,lna_s_gm_gain reg 0x10d9~0x10f1 open init_flag
uint16_t wifi_agc_i2v_inres[2][25] =
{
    //0:2g 20m
    {
        //10d9,   10da,   10db,   10dc,   10dd,   10de,   10df,   10e0,   10e1,   10e2,   10e3,   10e4,
        0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D82,
        //10e5,   10e6,   10e7,   10e8,   10e9,   10ea,   10eb,   10ec,   10ed,   10ee,   10ef,   10f0,
        0x7D6E, 0x7D5F, 0x7D4B, 0x7D7D, 0x7D6E, 0x7D5F, 0x7D3C, 0x7D2D, 0x7D19, 0x7D14, 0x7D10, 0x7D10,
        //10f1
        0x7D16,
    },

    //2:5g 20m
    {
        //10d9,   10da,   10db,   10dc,   10dd,   10de,   10df,   10e0,   10e1,   10e2,   10e3,   10e4,
        0xbd60, 0xbd60, 0xbd60, 0xbd60, 0xbd60, 0xbd60, 0xbd60, 0xbd60, 0xbd60, 0xbd40, 0xbd40, 0xbd30,
        //10e5,   10e6,   10e7,   10e8,   10e9,   10ea,   10eb,   10ec,   10ed,   10ee,   10ef,   10f0,
        0xbd30, 0xbd40, 0xbd40, 0xbd30, 0xbd30, 0xbd30, 0xbd30, 0xbd30, 0xbd20, 0xbd10, 0xbd05, 0xbd05,
        //10f1
        0xbd0d,
    },
};

// i2v_gain reg 0x10f2~0x110a open init_flag
uint16_t wifi_agc_i2v_gain[2][25] =
{
    //0:2g 20m
    {
        //10f2,   10f3,   10f4,   10f5,   10f6,   10f7,   10f8,   10f9,   10fa,   10fb,   10fc,   10fd,
        0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0804,
        //10fe,   10ff,   1100,   1101,   1102,   1103,   1104,   1105,   1106,   1107,   1108,   1109,
        0x1004, 0x1404, 0x1804, 0x0C07, 0x1007, 0x1407, 0x1C04, 0x2004, 0x2405, 0x2805, 0x2C05, 0x2C07,
        //110a
        0x2C07,
    },

    //2:5g 20m
    {
       //10f2,   10f3,   10f4,   10f5,   10f6,   10f7,   10f8,   10f9,   10fa,   10fb,   10fc,   10fd,
        0x0804, 0x0804, 0x0804, 0x0804, 0x0804, 0x0804, 0x0804, 0x0804, 0x0804, 0x0C04, 0x1004, 0x1404,
        //10fe,   10ff,   1100,   1101,   1102,   1103,   1104,   1105,   1106,   1107,   1108,   1109,
        0x1C04, 0x0C04, 0x1004, 0x0804, 0x0C04, 0x1004, 0x1404, 0x1804, 0x2004, 0x2805, 0x2C05, 0x2C06,
        //110a
        0x2c06,
    },
};

// remapper thr reg 0x72c03ec0~0x72c03ed4
uint32_t wifi_agc_remapper_thr[2][6] =
{
    //0:2g 20m
    {
        //72c03ec0,   72c03ec4,  72c03ec8,   72c03ecc,   72c03ed0,   72c03ed4,
        0x01010100, 0x01010101, 0x07030101, 0x1816120c, 0x2623201E, 0x37342F29,
    },
    //2:5g 20m
    {
        //72c03ec0,   72c03ec4,  72c03ec8,   72c03ecc,   72c03ed0,   72c03ed4,
        0x01010100, 0x01010101, 0x05020101, 0x17141009, 0x221F1C19, 0x38352B25,
    },
};

/* rssi dig; reg 0x72c0c040~0x72c0c07c */
uint32_t wifi_agc_dig_cfg[2][16] =
{
    //0:2g 20m
    {
        //72c0c040,        44,        48,        4c,
        0x000e010f,0x000f0e11,0x0f0e0d11,0x0d221100,
        //      50,        54,        58,        5c,
        0x11000f0e,0x0e000f0d,0x33221100,0x0f000e0d,
        //      60,        64,        68,        6c,
        0x000f0e00,0x0e000f0e,0x2211000f,0x000f0e33,
        //      70,        74,        78,        7c,
        0x0f0e0d0c,0x00221100,0x44332211,0x00776655,
    },

    //2:5g 20m
    {
        //72c0c040,        44,        48,        4c,
        0x110002ff,0x22110022,0x0b0a0033,0x0f0e0d0c,
        //      50,        54,        58,        5c,
        0x0f0e0d00,0x000f0e00,0x0f0e000f,0x000f0e00,
        //      60,        64,        68,        6c,
        0x0e000f0e,0x0c0b000f,0x00554433,0x44332211,
        //      70,        74,        78,        7c,
        0x0e0d6655,0x2211000f,0x33221100,0x000f5544,
    },
};
#elif (WIFI_RF_SW_IO_SELECT == 3)
// lna reg 0x330~0x348 open init_flag
uint16_t wifi_agc_lna[2][25] =
{
    //0:2g 20m
    {
        //330,     331,    332,    333,    334,    335,    336,    337,    338,    339,    33a,    33b
        0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59F1, 0x59D1, 0x59B1, 0x5991,
        //33c,     33d,    33e    33f,    340,    341,    342,    343,    344,    345,    346,    347
        0x5991, 0x5181, 0x5181, 0x5381, 0x5381, 0x5381, 0x538F, 0x538F, 0x538F, 0x638F, 0x638F, 0x638F,
        //348,
        0x638f,
    },
    //2:5g 20m
    {
        //330,     331,    332,    333,    334,    335,    336,    337,    338,    339,    33a,    33b
        0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000,
        //33c,     33d,    33e    33f,    340,    341,    342,    343,    344,    345,    346,    347
        0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x5000, 0x7000,
        //348,
        0x7000,
    },
};
// agc_lna_5g reg 0x369~0x381 open init_flag
uint16_t wifi_agc_lna_5g[2][25] =
{
    //0:2g 20m
    {
        //369,     36a,    36b,    36c,    36d,    36e,    36f,    370,    371,    372,    373,    374
        0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31, 0x5C31,
        //375,     376,    377,    378,    379,    37a     37b,    37c     37d,    37e,    37f,    380
        0x5C31, 0x5401, 0x5401, 0x540F, 0x540F, 0x540F, 0x540F, 0x540F, 0x540F, 0x640F, 0x640F, 0x740F,
        //381
        0x738f,
    },
    //2:5g 20m
    {
        //369,     36a,    36b,    36c,    36d,    36e,    36f,    370,    371,    372,    373,    374
        0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381,
        //375,     376,    377,    378,    379,    37a     37b,    37c     37d,    37e,    37f,    380
        0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x5381, 0x7381,
        //381
        0x7381,
    },
};
// i2v_inres,lna_s_gm_pu,lna_s_gm_gain reg 0x10d9~0x10f1 open init_flag
uint16_t wifi_agc_i2v_inres[2][25] =
{
    //0:2g 20m
    {
        //10d9,   10da,   10db,   10dc,   10dd,   10de,   10df,   10e0,   10e1,   10e2,   10e3,   10e4,
        0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D91, 0x7D82,
        //10e5,   10e6,   10e7,   10e8,   10e9,   10ea,   10eb,   10ec,   10ed,   10ee,   10ef,   10f0,
        0x7D6E, 0x7D5F, 0x7D4B, 0x7D7D, 0x7D6E, 0x7D5F, 0x7D3C, 0x7D2D, 0x7D19, 0x7D14, 0x7D10, 0x7D10,
        //10f1
        0x7D16,
    },
    //2:5g 20m
    {
        //10d9,   10da,   10db,   10dc,   10dd,   10de,   10df,   10e0,   10e1,   10e2,   10e3,   10e4,
        0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80, 0xBD80,
        //10e5,   10e6,   10e7,   10e8,   10e9,   10ea,   10eb,   10ec,   10ed,   10ee,   10ef,   10f0,
        0xBD80, 0xBD80, 0xBD60, 0xBD40, 0xBD30, 0xBD20, 0xBD18, 0xBD10, 0xBD1e, 0xBD20, 0xBD10, 0xBD10,
        //10f1
        0xBD10,
    },
};
// i2v_gain reg 0x10f2~0x110a open init_flag
uint16_t wifi_agc_i2v_gain[2][25] =
{
    //0:2g 20m
    {
        //10f2,   10f3,   10f4,   10f5,   10f6,   10f7,   10f8,   10f9,   10fa,   10fb,   10fc,   10fd,
        0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0404, 0x0804,
        //10fe,   10ff,   1100,   1101,   1102,   1103,   1104,   1105,   1106,   1107,   1108,   1109,
        0x1004, 0x1404, 0x1804, 0x0C07, 0x1007, 0x1407, 0x1C04, 0x2004, 0x2405, 0x2805, 0x2C05, 0x2C07,
        //110a
        0x2C07,
    },
    //2:5g 20m
    {
       //10f2,   10f3,   10f4,   10f5,   10f6,   10f7,   10f8,   10f9,   10fa,   10fb,   10fc,   10fd,
        0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004,
        //10fe,   10ff,   1100,   1101,   1102,   1103,   1104,   1105,   1106,   1107,   1108,   1109,
        0x0004, 0x0004, 0x0804, 0x1004, 0x1804, 0x1C04, 0x2405, 0x2805, 0x1C04, 0x2004, 0x2804, 0x2806,
        //110a
        0x2806,
    },
};
// remapper thr reg 0x72c03ec0~0x72c03ed4
uint32_t wifi_agc_remapper_thr[2][6] =
{
    //0:2g 20m
    {
        //72c03ec0,   72c03ec4,  72c03ec8,   72c03ecc,   72c03ed0,   72c03ed4,
        0x01010100, 0x01010101, 0x07030101, 0x1816120c, 0x2623201E, 0x37342F29,
    },
    //2:5g 20m
    {
        //72c03ec0,   72c03ec4,  72c03ec8,   72c03ecc,   72c03ed0,   72c03ed4,
        0x02020200, 0x02020202, 0x02020202, 0x08020202, 0x2018140E, 0x332D2923,
    },
};
/* rssi dig; reg 0x72c0c040~0x72c0c07c */
uint32_t wifi_agc_dig_cfg[2][16] =
{
    //0:2g 20m
    {
        //72c0c040,        44,        48,        4c,
        0x000e010f,0x000f0e11,0x0f0e0d11,0x0d221100,
        //      50,        54,        58,        5c,
        0x11000f0e,0x0e000f0d,0x33221100,0x0f000e0d,
        //      60,        64,        68,        6c,
        0x000f0e00,0x0e000f0e,0x2211000f,0x000f0e33,
        //      70,        74,        78,        7c,
        0x0f0e0d0c,0x00221100,0x44332211,0x00776655,
    },
    //2:5g 20m
    {
        //72c0c040,        44,        48,        4c,
        0x0b000f0e,0x0f0e0d0c,0x0d0c0b00,0x0b000f0e,
        //      50,        54,        58,        5c,
        0x0f0e0d0c,0x0f0e0d00,0x33221100,0x77665544,
        //      60,        64,        68,        6c,
        0x00332200,0x44332211,0x0e0d0055,0x2211000f,
        //      70,        74,        78,        7c,
        0x000f0e33,0x44332211,0x0c776655,0x000f0e0d,
    },
};
#endif

/********************* interface ***********************/
#ifdef WIFI_5G_RF_USE_EXTLNA
/*
    WIFI_RX_5G_EXTLNA_EN_PIN will be high when rxagcidx is range (wifi_ext_fem_lna_gain_range[1],wifi_ext_fem_lna_gain_range[2]), wifi_ext_fem_lna_gain_range[0] is sw num.
    wifi_ext_fem_lna_gain_range val need be provided by hardware colleague
*/
#if (WIFI_RF_SW_IO_SELECT == 1 || WIFI_RF_SW_IO_SELECT == 2)
uint16_t wifi_ext_fem_lna_gain_range[3] = {7, 0x0, 0x0};
#elif (WIFI_RF_SW_IO_SELECT == 3)
uint16_t wifi_ext_fem_lna_gain_range[3] = {2, 0x29, 0x3f};
#endif
#endif

void wifi_drv_tgt_hardware_swicth_cfg(uint8_t** sw_normal, uint8_t** sw_tx)
{
#if (WIFI_RF_SW_IO_SELECT == 1 || WIFI_RF_SW_IO_SELECT == 2)
    static uint8_t sw_matrix_normal_src[32] = {0,  0,  0,  0,  0,  0,  0,  0,
                                               16, 16, 16, 16, 16, 16, 16, 16,
                                               0,  0,  0,  0,  0,  12,  0,  0,
                                               0,  0,  0,  0,  0,  12,  0,  0};

    static uint8_t sw_matrix_on_tx_src[32]  = {4,  4,  4,  4,  4,  12,  4,  12,
                                               20, 20, 20, 20, 20,  28, 20,  28,
                                               4,  4,  4,  4,  4,  12,  4,  12,
                                               4,  4,  4,  4,  4,  12,  4,  12};

    hal_iomux_set_wifi_switch(24); //wifi 5g tx and rx swicth
    hal_iomux_set_wifi_switch(25); //wifi 5g tx pa enable
#ifdef WIFI_BT_COEX_SUPPORT
    hal_iomux_set_wifi_switch(26); //wifi 2g and bt load switch
#endif

    *sw_normal = sw_matrix_normal_src;
    *sw_tx = sw_matrix_on_tx_src;

#elif (WIFI_RF_SW_IO_SELECT == 3)
    static uint8_t sw_matrix_normal_src[32] = {0,  0,  0,  0,  0,  0,  0,  0,
                                               2,  2,  2,  2,  2,  2,  2,  2,
                                               0,  0,  0,  0,  0,  1,  0,  1,
                                               0,  0,  0,  0,  0,  1,  0,  1};

    static uint8_t sw_matrix_on_tx_src[32]  = {0,  0,  0,  0,  0,  0,  0,  0,
                                               2,  2,  2,  2,  2,  2,  2,  2,
                                               0,  0,  0,  0,  0,  1,  0,  1,
                                               0,  0,  0,  0,  0,  1,  0,  1};

    hal_iomux_set_wifi_switch(0); //wifi 5g tx and rx swicth
    hal_iomux_set_wifi_switch(2); //wifi 5g tx pa enable
#ifdef WIFI_BT_COEX_SUPPORT
    hal_iomux_set_wifi_switch(1); //wifi 2g and bt load switch
#endif

    *sw_normal = sw_matrix_normal_src;
    *sw_tx = sw_matrix_on_tx_src;

#endif

    TRACE(0, "wifi rf drv use default cfg.");
}

void wifi_external_pa_bias_en(bool pa_bias_en)
{
#if (0 == WIFI_EXTERNAL_PA_BIAS_EN)
//do nothing
#else
    enum HAL_IOMUX_PIN_T wifi_external_pa_bias_en_gpio = HAL_IOMUX_PIN_NUM;
    enum PMU_CHIP_TYPE_T pmu_type = pmu_get_chip_type();
    if (pmu_type == PMU_CHIP_TYPE_1810) {
        wifi_external_pa_bias_en_gpio = HAL_IOMUX_PIN_P2_7;
    } else if(pmu_type == PMU_CHIP_TYPE_1809){
        wifi_external_pa_bias_en_gpio = HAL_IOMUX_PIN_P9_2;
    } else if(pmu_type == PMU_CHIP_TYPE_1806) {
        wifi_external_pa_bias_en_gpio = HAL_IOMUX_PIN_P10_1;
    }
    if (wifi_external_pa_bias_en_gpio != HAL_IOMUX_PIN_NUM) {
        struct HAL_IOMUX_PIN_FUNCTION_MAP wifi_external_pa_bias_en_gpio_cfg[] = {
            {wifi_external_pa_bias_en_gpio, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        };
        hal_iomux_init(wifi_external_pa_bias_en_gpio_cfg, ARRAY_SIZE(wifi_external_pa_bias_en_gpio_cfg));
        if (pa_bias_en == true) { // pa_bias en
            hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)wifi_external_pa_bias_en_gpio, HAL_GPIO_DIR_OUT, 1);
        } else {             // pa_bias disable
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)wifi_external_pa_bias_en_gpio);
        }
    }
#endif
}