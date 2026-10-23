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
#include "hal_trace.h"
#include "wifi_drv_cali_power.h"
#include "factory_user_api.h"
#include "stdint.h"
#include <string.h>

/**
 * For memory reasons, use int16_t instead of float.
 * Therefore, the value is magnified by a factor of 10, that is,
 * the last digit of the value represents the fractional part, and the step value is 0.1.
 * such as 5 means 0.5, 15 means 1.5
 */
static int16_t g_pwr_tab_a[WIFI_CALI_POWER_TABLE_ROW_NUM][WIFI_CALI_POWER_TABLE_COL_NUM] = {
/*   ch1   ch2   ch3   ch4   ch5   ch6   ch7   ch8   ch9  ch10  ch11  ch12  ch13  ch14  ch36  ch40  ch44  ch48  ch52  ch56  ch60  ch64 ch100 ch104 ch108 ch112 ch116 ch120 ch124 ch128 ch132 ch136 ch140 ch144 ch149 ch153 ch157 ch161 ch165 */
    { 20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,}, /* DSSS1 */
    { 20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,}, /* DSSS2 */
    { 20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,}, /* CCK5.5 */
    { 20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,   20,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,}, /* CCK11 */
    { 10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,}, /* OFDM0/MCS0 */
    { 10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,}, /* OFDM1/MCS1 */
    { 10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,}, /* OFDM2/MCS2 */
    { 10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,}, /* OFDM3/MCS3 */
    { 10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,}, /* OFDM4/MCS4 */
    { 10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,}, /* OFDM5/MCS5 */
    {  0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,}, /* OFDM6/MCS6 */
    {  0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,}, /* OFDM7/MCS7 */
};

/* select default power table */
void wifi_select_table(int16_t **rf_tpc_tab)
{
    *rf_tpc_tab = (int16_t *)&g_pwr_tab_a[0];
    TRACE(0,"slect table a");
}

int wifi_pwr_oft_find_ch_column(uint16_t ch)
{
    /* index of pwr_data_2g */
    if (ch >= 1 && ch <= 14)
        return (ch - 1);

    /**
     * index of pwr_data_5g
     * channel segmentation: 36 ~ 64, 100 ~ 144, 149 ~ 157, 161, 165
     *
     */
    if (ch >= 36 && ch <= 64)
        return (ch - 36) / 4 + BAND_2G_CHAN_NUM;
    else if (ch >= 100 && ch <= 144)
        return (ch - 100) / 4 + 8 + BAND_2G_CHAN_NUM;
    else if (ch >= 149 && ch <= 157)
        return (ch - 149) / 4 + 20 + BAND_2G_CHAN_NUM;
    else if (ch == 161)
        return 23 + BAND_2G_CHAN_NUM;
    else if (ch == 165)
        return 24 + BAND_2G_CHAN_NUM;

    return -1;
}

/**
 * @brief Find the column of power_level_table through the channel
 *
 * @param freq frequency of channel;
 * @return the column if find, otherwise -1;
 */
static int find_ch_column(uint16_t freq)
{
    uint16_t ch;

    if (freq >= 2412 && freq <= 2472) {
        ch = (freq - 2407) / 5;
    } else if (freq == 2484) {
        ch = 14;
    } else if (freq >= 5180 && freq <= 5885) {
        ch = (freq - 5000) / 5;
    } else {
        return -1;
    }

    return wifi_pwr_oft_find_ch_column(ch);
}

int wifi_set_power_offset(uint16_t freq, int16_t *power_oft, uint8_t rate_num)
{
    int ch_column = -1;
    int i;

    if (!power_oft) {
        TRACE(0, "The power offset array is NULL.");
        return -1;
    }

    if (rate_num > WIFI_CALI_POWER_TABLE_ROW_NUM) {
        rate_num = WIFI_CALI_POWER_TABLE_ROW_NUM;
    }

    ch_column = find_ch_column(freq);
    if (ch_column < 0 || ch_column >= WIFI_CALI_POWER_TABLE_COL_NUM) {
        TRACE(0, "Unsupported freq %u", freq);
        return -1;
    }

    for (i = 0; i < rate_num; i++)
        g_pwr_tab_a[i][ch_column] = power_oft[i];

    wifi_drv_power_calc_one_channel(ch_column);

    return 0;
}

int wifi_set_power_table(int16_t *power_table)
{
    return 0;
}

int wifi_get_power_table(int16_t *power_table)
{
    for (int i = 0; i < WIFI_CALI_POWER_TABLE_ROW_NUM; i++) {
        for (int j = 0; j < WIFI_CALI_POWER_TABLE_COL_NUM; j++) {
           *(power_table + j + i * WIFI_CALI_POWER_TABLE_COL_NUM) = g_pwr_tab_a[i][j];
        }
    }

    return 0;
}
