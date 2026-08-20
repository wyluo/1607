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
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "bthci_filter.h"
#include "bthci_debug.h"

#define HCI_NODE_NUM (10)

typedef struct {
    uint16_t opcode;
    uint8_t evt_code;
    bool used;
} HCI_NODE_T;

typedef struct {
    uint8_t used_cnt;
    HCI_NODE_T pkt[HCI_NODE_NUM];
} HCI_PKT_LIST_T;

HCI_PKT_LIST_T hci_filter_list;

void hci_cmd_filter_dump(void)
{
    TRACE(0, "used_cnt:%d", hci_filter_list.used_cnt);
    for (int i = 0; i < HCI_NODE_NUM; i++) {
        TRACE(0, "%d opcode:%04x %02x", hci_filter_list.pkt[i].used, \
                                   hci_filter_list.pkt[i].opcode, \
                                   hci_filter_list.pkt[i].evt_code);
    }
}

int hci_cmd_filter_add(uint16_t opcode, uint8_t evt_code)
{
    uint32_t lock;

    lock = int_lock();
    if (hci_filter_list.used_cnt >= HCI_NODE_NUM) {
        TRACE(0, "filter list full");
        int_unlock(lock);
        return -1;
    }

    for (int i = 0; i < HCI_NODE_NUM; i++) {
        if (hci_filter_list.pkt[i].used == false) {
            hci_filter_list.pkt[i].opcode = opcode;
            hci_filter_list.pkt[i].evt_code = evt_code;
            hci_filter_list.pkt[i].used = true;
            hci_filter_list.used_cnt++;
            break;
        }
    }

    int_unlock(lock);
    return 0;
}

int hci_cmd_remove_filter_event(uint8_t *data, uint16_t len)
{
    uint16_t opcode;
    uint8_t evt_code;
    POSSIBLY_UNUSED uint32_t lock;

    if (data[0] != 0x04) {
        return -1;
    }

    lock = int_lock();
    if (hci_filter_list.used_cnt <= 0) {
        // TRACE(0, "filter list empty");
        int_unlock(lock);
        return -1;
    }

    for (int i = 0; i < HCI_NODE_NUM; i++) {
        if (hci_filter_list.pkt[i].used == false) {
            continue;
        }
        opcode = hci_filter_list.pkt[i].opcode;
        evt_code = hci_filter_list.pkt[i].evt_code;
        if ((evt_code == 0x0e) && (evt_code == data[1])) {
            if (opcode == *(uint16_t*)(data + 4)) {
                TRACE(0, "filter opcode:%04x evt", opcode);
                memset(&hci_filter_list.pkt[i], 0, sizeof(HCI_NODE_T));
                hci_filter_list.used_cnt--;
                int_unlock(lock);
                return 0;
            }
        }
    }

    int_unlock(lock);
    return -1;
}

void hci_cmd_filter_init(void)
{
    memset(&hci_filter_list, 0 , sizeof(HCI_PKT_LIST_T));
}

void hci_cmd_filter_deinit(void)
{
    memset(&hci_filter_list, 0 , sizeof(HCI_PKT_LIST_T));
}
