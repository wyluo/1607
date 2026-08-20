/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifdef UTILS_ESHELL_EN
#ifdef WIFI_BT_COEX_ESHELL_SUPPORT
#include "eshell.h"
#include "bt_common_define.h"
#include "btapp.h"
#ifdef APP_SPP_DEMO
#include "app_spp.h"
#endif
#ifdef APP_SPP_DEMO
static void coex_eshell_bt_service_spp_test(int argc, char *argv[])
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(BT_DEVICE_ID_1);
    if (!curr_device)
    {
        return;
    }
    app_spp_main(NULL);
}

static void coex_eshell_bt_client_spp_test(int argc, char *argv[])
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(BT_DEVICE_ID_1);
    if (!curr_device)
    {
        return;
    }
    app_spp_main(&curr_device->remote);
}

static uint8_t test_data[]={'s', 'e', 'n', 'd', ' ', '5', '0', '0', ' ', 'A', 'S', 'C', 'I', 'I', ' ', 'c', 'h', 'a', 'r', 'a',
                            't', 'e', 'r', 's', ' ', 't', 'h', 'r', 'o', 'u', 'g', 'h', ' ', 'S', 'P', 'P', ':', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a',
                            '\0'};

static void coex_eshell_bt_spp_send_data_test(int argc, char *argv[])
{

    struct BT_DEVICE_T *curr_device = app_bt_get_device(BT_DEVICE_ID_1);
    if (!curr_device)
    {
        return;
    }
    app_spp_serial_port_send_data(&curr_device->remote, &test_data[0], 500);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bt_service_spp_test", "launch bt spp service terminal", coex_eshell_bt_service_spp_test);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bt_client_spp_test", "launch bt spp client terminal", coex_eshell_bt_client_spp_test);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bt_spp_send_data_test", "send data to remote device", coex_eshell_bt_spp_send_data_test);
#endif /* APP_SPP_DEMO */
#else
#ifdef WIFI_BT_COEX_HCI
#include "eshell.h"
#include <stdlib.h>
extern void wifi_bt_coex_hci_send_bt_stat(uint32_t bt_stat);
extern void wifi_bt_coex_hci_init(void);
extern void wifi_bt_coex_hci_deinit(void);
static void do_coex_hci_stat(int argc, char *argv[])
{
    int bt_stat = 0;
    if (argc < 2) {
        goto err_args;
    }

    bt_stat = atoi(argv[1]);
    wifi_bt_coex_hci_send_bt_stat(bt_stat);
    eshell_putstring("%s success\r\n", __func__);
    return;
err_args:
    eshell_putstring("%s ERROR_ARG(argc=%d, argv[%s])\r\n", __func__, argc, argv[0]);
}

static void do_coex_hci_init(int argc, char *argv[])
{
    wifi_bt_coex_hci_init();
    eshell_putstring("%s success\r\n", __func__);
    return;
}
static void do_coex_hci_deinit(int argc, char *argv[])
{
    wifi_bt_coex_hci_deinit();
    eshell_putstring("%s success\r\n", __func__);
    return;
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "coex_hci_stat", "coex hci stat", do_coex_hci_stat);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "coex_hci_init", "coex hci init", do_coex_hci_init);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "coex_hci_deinit", "coex hci deinit", do_coex_hci_deinit);
#endif /* WIFI_BT_COEX_HCI */
#endif /* WIFI_BT_COEX_ESHELL_SUPPORT */
#endif /* UTILS_ESHELL_EN */