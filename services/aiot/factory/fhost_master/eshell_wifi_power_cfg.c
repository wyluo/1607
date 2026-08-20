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
#include "hal_trace.h"
#include "eshell.h"
#include "string.h"
#include "stdio.h"
#include "bwifi_interface.h"
#include "wifi_power_offset_table.h"

static void do_wifi_power_cfg(int argc, char *argv[])
{
#if SDIO_WIFI_HOST
#ifdef FHOST_DEVICE_CHIP_BEST2007P
#define RATE_NUM     (30)
#else
#define RATE_NUM     (16) //2005
#endif
#else
#define RATE_NUM     (12) //1700
#endif

    int16_t pwr_cfg[RATE_NUM + 1] = {0};
    int i, ret;

    if (argc == 2 && (strcmp(argv[1], "all_ch") == 0)) {
        ret = bwifi_dat_cmd(DATA_CMD_RF_POWER_CFG_SET_TABLE, (uint8_t *)g_pwr_tab_a, sizeof(g_pwr_tab_a));
        return;
    }

    if (argc <= 2 || argc > RATE_NUM + 2) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("wifi_power_cfg with arguments: freq | power_offset for each rate\r\n");
        return;
    }

    for (i = 0; i < (argc - 1); i++)
        pwr_cfg[i] = (int16_t)atoi(argv[i + 1]);

    ret = bwifi_dat_cmd(DATA_CMD_RF_POWER_CFG_SET_ONE_CHAN, (uint8_t *)pwr_cfg, i * sizeof(int16_t));
    if (ret) {
        eshell_putstring("ERROR_FAILE\r\n");
    } else {
        eshell_putstring("%s OK\r\n", __FUNCTION__);
    }
}

static void do_wifi_get_power_cfg(int argc, char *argv[])
{
#if SDIO_WIFI_HOST
#define BAND_2G_CHAN_NUM              14
#define BAND_5G_CHAN_NUM              52
//07p,07hs,07h,1607,1701
#define WIFI_CALI_POWER_TABLE_ROW_NUM 30  /* g_pwr_tab  each row represents on rate, 24 + 3 + 3 */
#else
#ifdef CHIP_BEST1700
#define BAND_2G_CHAN_NUM              14
#define BAND_5G_CHAN_NUM              25
#define WIFI_CALI_POWER_TABLE_ROW_NUM 30
#endif
#endif
#define WIFI_CALI_POWER_TABLE_COL_NUM (BAND_2G_CHAN_NUM + BAND_5G_CHAN_NUM)

    static int16_t pwr_cfg[WIFI_CALI_POWER_TABLE_ROW_NUM][WIFI_CALI_POWER_TABLE_COL_NUM] = {0};
    int ret;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    if (strcmp(argv[1], "all_ch") == 0) {
        ret = bwifi_dat_cmd(DATA_CMD_RF_POWER_CFG_GET_TABLE, (uint8_t *)pwr_cfg, sizeof(pwr_cfg));

        if (!ret) {
            for (int row = 0; row < WIFI_CALI_POWER_TABLE_ROW_NUM; row++) {
                for (int col = 0; col < WIFI_CALI_POWER_TABLE_COL_NUM; col++) {
                    eshell_putstring("%3d ", pwr_cfg[row][col]);
                }
                eshell_putstring("\r\n");
            }
            eshell_putstring("%s OK\r\n", __FUNCTION__);
        } else {
            eshell_putstring("ERROR_FAILE\r\n");
        }
        return;
    }
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wifi_set_power_cfg", "set wifi power offset cfg", do_wifi_power_cfg);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wifi_get_power_cfg", "set wifi power offset cfg", do_wifi_get_power_cfg);
