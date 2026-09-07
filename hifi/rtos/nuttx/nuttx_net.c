/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <nuttx/config.h>
#if defined(__WIFI_APP_SUPPORT__) && (WIFI_STACK_VER == 1)
#include "bwifi_interface.h"

#define NTS_HEAP_LOW_THROSHOLD      (32*1024)

extern uint32_t nts_get_free_heap_size(void);

uint8_t **bes_wlan_alloc_skb(int if_index, unsigned int len)
{
    if (nts_get_free_heap_size() <= NTS_HEAP_LOW_THROSHOLD) {
        return NULL;
    } else {
        return bwifi_get_data_buf();
    }
}

void bes_wlan_free_skb(uint8_t *data)
{

}

void  bes_wlan_send_skb(int if_index, uint8_t **data, int data_len)
{
    bwifi_send_data_buf(if_index, (uint8_t **)data, data_len);
}

int bes_wlan_set_filter       (int if_index, unsigned int addr, int reconn)
{
    static unsigned int last_ip = 0;

    if( if_index == 0 )
    {
        if((addr != 0 && last_ip != addr) || (reconn == 1 && addr != 0))
        {
            //bwifi_set_ifa_addr(0, &addr);
            last_ip = addr;
        }
    }

    return 0;
}
#endif
