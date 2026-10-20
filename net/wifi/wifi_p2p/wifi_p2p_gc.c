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
#include "wifi_p2p_main.h"

int wifi_p2p_gc_get_flag(void)
{
    return p2p_global_params.gc_flag;
}

void wifi_p2p_gc_set_flag(u8 bit)
{
    WIFI_P2P_GC_DBG("%s %d %d", __func__, __LINE__, bit);
    atomic_set32(&p2p_global_params.gc_flag, BIT(bit));
}

void wifi_p2p_gc_clr_flag(u8 bit)
{
    WIFI_P2P_GC_DBG("%s bit=%d\n", __func__, bit);
    atomic_clr32(&p2p_global_params.gc_flag, BIT(bit));
}

void wifi_p2p_gc_clr_all_flag(void)
{
    WIFI_P2P_GC_DBG("%s\n", __func__);
    p2p_global_params.gc_flag = 0;
}

bool wifi_p2p_gc_check_flag(u8 bit)
{
    return !!(p2p_global_params.gc_flag & BIT(bit));
}

int wifi_p2p_gc_connect(void)
{
    WIFI_P2P_GC_DBG("%s\n", __func__);

    if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_ENABLD) || wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED))
        return -1;
    wifi_p2p_gc_set_flag(WIFI_P2P_GC_ENABLD);
    return wifi_p2p_cmd_persistent_connect(&p2p_global_params.p2p_config);
}

int wifi_p2p_gc_disconnect(void)
{
    WIFI_P2P_GC_DBG("%s\n", __func__);

    // to do clear wpa_supplicant info
    wifi_p2p_gc_clr_flag(WIFI_P2P_GC_ENABLD);
    wifi_p2p_gc_clr_flag(WIFI_P2P_GC_CONNECTED);
    wifi_p2p_cmd_disconnect();
    return 0;
}

int wifi_p2p_gc_init(void)
{
    wifi_p2p_gc_clr_all_flag();
    return 0;
}

int wifi_p2p_gc_deinit(void)
{
    wifi_p2p_gc_clr_all_flag();
    wifi_p2p_gc_disconnect();
    return 0;
}
