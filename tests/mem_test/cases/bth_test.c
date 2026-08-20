/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#if defined(BTH_BT_TEST) || defined(BTH_MEM_TEST)
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "bt_host_test.h"

static POSSIBLY_UNUSED uint32_t bth_tst_result = 0;

#ifdef BTH_BT_TEST
static uint32_t bt_rx_data_handler(const void *data, unsigned int len)
{
    uint32_t *p = (uint32_t *)data;

    if (p[0] == 0xB7B7) {
        if (p[1] != 0) {
            bth_tst_result |= 0x1;
            TRACE(0, "[%s]: ERROR: len=%d, param=%x/%x", __func__, len, p[0],p[1]);
        } else {
            TRACE(0, "BTH_BT_TEST SUCCESS");
        }
        return len;
    }
    return 0;
}
#endif

#ifdef BTH_MEM_TEST
static uint32_t mt_rx_data_handler(const void *data, unsigned int len)
{
    uint32_t *p = (uint32_t *)data;

    if (p[0] == 0xB8B8) {
        if (p[1] != 0x9A55) {
            bth_tst_result |= 0x2;
            TRACE(0, "[%s]: ERROR: len=%d, param=%x/%x/%x/%x/%x",
                __func__, len, p[0],p[1],p[2],p[3],p[4]);
        } else {
            TRACE(0, "BTH_MEM_TEST SUCCESS");
        }
        return len;
    }
    return 0;
}
#endif

int bth_test(void)
{
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_PMU, HAL_IOMUX_ISPI_OWNER_BTH);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ANA, HAL_IOMUX_ISPI_OWNER_BTH);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RF, HAL_IOMUX_ISPI_OWNER_BTH);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_XTAL, HAL_IOMUX_ISPI_OWNER_BTH);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RC, HAL_IOMUX_ISPI_OWNER_BTH);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ITNPMU, HAL_IOMUX_ISPI_OWNER_BTH);

#ifdef BTH_BT_TEST
    bt_host_setup_rx_data_handler(BTH_RX_DATA_HDLR_BT, bt_rx_data_handler);
#endif
#ifdef BTH_MEM_TEST
    bt_host_setup_rx_data_handler(BTH_RX_DATA_HDLR_MT, mt_rx_data_handler);
#endif
    bt_host_test();

    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_PMU, HAL_IOMUX_ISPI_OWNER_SYS);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ANA, HAL_IOMUX_ISPI_OWNER_SYS);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RF, HAL_IOMUX_ISPI_OWNER_SYS);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_XTAL, HAL_IOMUX_ISPI_OWNER_SYS);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RC, HAL_IOMUX_ISPI_OWNER_SYS);
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ITNPMU, HAL_IOMUX_ISPI_OWNER_SYS);

    return bth_tst_result;
}
#endif
