/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#include "eshell.h"
#include "net_misc.h"
#include <string.h>
#include "stdlib.h"
#include "wifi_nan.h"

static uint8_t eshell_strtoul(char *str)
{
    int base = 10;
    if (strstr(str, "0x"))
        base = 16;
    return (uint8_t)strtoul(str, NULL, base);
}

void do_nan_cfg(int argc, char *argv[])
{
    int ret;
    uint8_t mac_addr[6] = {0};

    if (argc < 2) {
        eshell_putstring("error arg\n");
        return;
    }

    if (!strcmp(argv[1], "dw")) {
        uint16_t pre_time;
        uint16_t duration;
        uint16_t interval;

        if (argc < 5) {
            eshell_putstring("ERROR PARAMS, input: NAN DW params!!!\n");
            eshell_putstring("DW params: @1 - pre_time; @2 - duration; @3 - interval \n");
            return;
        }

        pre_time = atoi(argv[2]);
        duration = atoi(argv[3]);
        interval = atoi(argv[4]);

        ret = wifi_nan_dw_set(pre_time, duration, interval);

        eshell_putstring("NAN set DW %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "cluster")) {
        uint8_t hop_count;

        if (argc < 4) {
            eshell_putstring("ERROR PARAMS, input: NAN cluster id and hop count!!!\r\n");
            return;
        }

        str2mac(argv[2], mac_addr);
        hop_count = atoi(argv[3]);

        ret = wifi_nan_cluster_set(mac_addr, hop_count);

        eshell_putstring("NAN set cluster %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "enable")) {
        uint8_t enable;
        int vif_idx;

        if (argc < 4) {
            eshell_putstring("ERROR PARAMS, input: NAN enable and interface index!!!\r\n");
            return;
        }

        enable = atoi(argv[2]);
        vif_idx = atoi(argv[3]);
        ret = wifi_nan_enable(enable, vif_idx);

        eshell_putstring("NAN enable %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "role")) {
        uint8_t role;

        if (argc < 4) {
            eshell_putstring("ERROR PARAMS, input: NAN anchor maser mac and device role !!!\r\n");
            return;
        }

        str2mac(argv[2], mac_addr);
        role = atoi(argv[3]);

        ret = wifi_nan_role_set(mac_addr, role);

        eshell_putstring("NAN set role %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "beacon")) {
        BWIFI_INTF_TYPE_T type;
        uint8_t channel;

        if (argc < 4) {
            eshell_putstring("ERROR PARAMS, input: vif_type and channel !!!\r\n");
            return;
        }

        type = (BWIFI_INTF_TYPE_T)atoi(argv[2]);
        if (type < WIFI_IF_STATION || type > WIFI_IF_SOFTAP) {
            eshell_putstring("error interface type, must be 0~1: STA = 0, SOFTAP = 1\r\n");
            return;
        }

        channel = atoi(argv[3]);

        if (bwifi_get_dev_mac(type, mac_addr) || net_is_zero_mac(mac_addr)) {
            eshell_putstring("error mac address, interface is not ready!\r\n");
            return;
        }

        ret = wifi_nan_send_sync_beacon(type, channel, mac_addr);

        eshell_putstring("send NAN sync beacon %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "bcast")) {
        BWIFI_INTF_TYPE_T type;
        uint8_t channel;

        if (argc < 4) {
            eshell_putstring("ERROR PARAMS, input: vif_type and channel !!!\r\n");
            return;
        }

        type = (BWIFI_INTF_TYPE_T)atoi(argv[2]);
        if (type < WIFI_IF_STATION || type > WIFI_IF_SOFTAP) {
            eshell_putstring("error interface type, must be 0~1: STA = 0, SOFTAP = 1\r\n");
            return;
        }

        channel = atoi(argv[3]);

        if (bwifi_get_dev_mac(type, mac_addr) || net_is_zero_mac(mac_addr)) {
            eshell_putstring("error mac address, interface is not ready!\r\n");
            return;
        }

        ret = wifi_nan_send_sync_bcast(type, channel, mac_addr);

        eshell_putstring("send NAN Broadcast %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "action")) {
        BWIFI_INTF_TYPE_T type;
        uint8_t channel;

        if (argc < 4) {
            eshell_putstring("ERROR PARAMS, input: vif_type and channel !!!\r\n");
            return;
        }

        type = (BWIFI_INTF_TYPE_T)atoi(argv[2]);
        if (type < WIFI_IF_STATION || type > WIFI_IF_SOFTAP) {
            eshell_putstring("error interface type, must be 0~1: STA = 0, SOFTAP = 1\r\n");
            return;
        }

        channel = atoi(argv[3]);

        if (bwifi_get_dev_mac(type, mac_addr) || net_is_zero_mac(mac_addr)) {
            eshell_putstring("error mac address, interface is not ready!\r\n");
            return;
        }

        ret = wifi_nan_send_action(type, channel, mac_addr);

        eshell_putstring("send NAN action %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "send_thread")) {
        struct nan_tx_config input = {0};

        if (argc < 5) {
            eshell_putstring("ERROR PARAMS, input: vif_type channel and send interval!!!\r\n");
            return;
        }

        input.type = (BWIFI_INTF_TYPE_T)atoi(argv[2]);
        if (input.type < WIFI_IF_STATION || input.type > WIFI_IF_SOFTAP) {
            eshell_putstring("error interface type, must be 0~1: STA = 0, SOFTAP = 1\r\n");
            return;
        }

        input.channel = atoi(argv[3]);
        input.interval = atoi(argv[4]);

        if (bwifi_get_dev_mac(input.type, mac_addr) || net_is_zero_mac(mac_addr)) {
            eshell_putstring("error mac address, interface is not ready!\r\n");
            return;
        }

        memcpy(input.mac_addr, mac_addr, ETH_ALEN);

        eshell_putstring("start send nan\r\n");
        wifi_nan_send_thread(&input);
    } else if (!strcmp(argv[1], "stop_thread")) {
        wifi_nan_send_stop();
    } else if (!strcmp(argv[1], "abs_mode")) {
        uint8_t ac;
        uint32_t duration;

        if (argc < 4) {
            eshell_putstring("ERROR PARAMS, input: NAN abs mode params!!!\n");
            eshell_putstring("abs mode params: @1 - ac; @2 - duration \n");
            return;
        }

        ac = atoi(argv[2]);
        duration = atoi(argv[3]);

        ret = wifi_nan_abs_mode_enable(ac, duration);

        eshell_putstring("NAN enable abs mode %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "faw")) {
        struct nan_faw_config input = {0};

        if (argc < 10) {
            eshell_putstring("ERROR PARAMS, input: NAN FAW params!!!\n");
            eshell_putstring("FAW params:@1 - map id; @2 - entry id; @3 - duration; @4 - period; @5 - start_offset; @6 - channel; @7 - bandwidth; @8 - bitmap length; @9 - bitmap; \n");
            return;
        }

        input.map_id = atoi(argv[2]);
        input.entry_id = atoi(argv[3]);
        input.bit_duration = atoi(argv[4]);
        input.bit_period =  atoi(argv[5]);
        input.start_offset = atoi(argv[6]);
        input.channel = atoi(argv[7]);
        input.bandwidth = atoi(argv[8]);
        input.bitmap_length = atoi(argv[9]);

        if (argc < (10 + input.bitmap_length)) {
            eshell_putstring("ERROR PARAMS, input: NAN FAW bit map params!!!\n");
            return;
        }

        for (int i = 0; i < input.bitmap_length; i++) {
            input.bitmap[i] = eshell_strtoul(argv[10 + i]);
            eshell_putstring("NAN bit map[%d]=%x ", i, input.bitmap[i]);
        }

        ret = wifi_nan_faw_set(&input);

        eshell_putstring("NAN set FAW %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "ndl")) {
        struct nan_faw_config input = {0};
        uint8_t sta_addr[ETH_ALEN];

        if (argc < 10) {
            eshell_putstring("ERROR PARAMS, input: NAN NDL params!!!\n");
            eshell_putstring("NDL params:@1 - sta index; @2 - map id; @3 - entry id; @4 - duration; @5 - period; @6 - start_offset; @7 - channel; @8 - bandwidth; @9 - bitmap length; @10 - bitmap; \n");
            return;
        }

        str2mac(argv[2], sta_addr);
        input.map_id = atoi(argv[3]);
        input.entry_id = atoi(argv[4]);
        input.bit_duration = atoi(argv[5]);
        input.bit_period =  atoi(argv[6]);
        input.start_offset = atoi(argv[7]);
        input.channel = atoi(argv[8]);
        input.bandwidth = atoi(argv[9]);
        input.bitmap_length = atoi(argv[10]);

        if (argc < (11 + input.bitmap_length)) {
            eshell_putstring("ERROR PARAMS, input: NAN NDL bit map params!!!\n");
            return;
        }

        for (int i = 0; i < input.bitmap_length; i++) {
            input.bitmap[i] = eshell_strtoul(argv[11 + i]);
            eshell_putstring("NAN bit map[%d]=%x ", i, input.bitmap[i]);
        }

        ret = wifi_nan_ndl_set(&input, sta_addr);

        eshell_putstring("NAN set NDL %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "ndc")) {
        struct nan_faw_config input = {0};

        if (argc < 8) {
            eshell_putstring("ERROR PARAMS, input: NAN NDC params!!!\n");
            eshell_putstring("NDC params:@1 - map id; @2 - entry id; @3 - duration; @4 - period; @5 - start_offset; @6 - bitmap length; @7 - bitmap; \n");
            return;
        }

        input.map_id = atoi(argv[2]);
        input.entry_id = atoi(argv[3]);
        input.bit_duration = atoi(argv[4]);
        input.bit_period =  atoi(argv[5]);
        input.start_offset = atoi(argv[6]);
        input.bitmap_length = atoi(argv[7]);

        if (argc < (8 + input.bitmap_length)) {
            eshell_putstring("ERROR PARAMS, input: NAN NDC bit map params!!!\n");
            return;
        }

        for (int i = 0; i < input.bitmap_length; i++) {
            input.bitmap[i] = eshell_strtoul(argv[8 + i]);
            eshell_putstring("NAN bit map[%d]=%x ", i, input.bitmap[i]);
        }

        ret = wifi_nan_ndc_set(&input);

        eshell_putstring("NAN set NDC %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "s3")) {
        struct nan_s3_config input = {0};

        if (argc < 9) {
            eshell_putstring("ERROR PARAMS, input: NAN S3 params!!!\n");
            eshell_putstring("S3 params:@1 - map id; @2 - s3 count; @3 - s3 id; @4 - duration; @5 - period; @6 - start_offset; @7 - bitmap length; @8 - bitmap \n");
            return;
        }

        input.map_id = atoi(argv[2]);
        input.s3_count = atoi(argv[3]);
        input.s3_id = atoi(argv[4]);
        input.bit_duration = atoi(argv[5]);
        input.bit_period =  atoi(argv[6]);
        input.start_offset = atoi(argv[7]);
        input.bitmap_length = atoi(argv[8]);

        if (argc < (9 + input.bitmap_length)) {
            eshell_putstring("ERROR PARAMS, input: NAN S3 bit map params!!!\n");
            return;
        }

        for (int i = 0; i < input.bitmap_length; i++) {
            input.bitmap[i] = eshell_strtoul(argv[9 + i]);
            eshell_putstring("NAN bit map[%d]=%x ", i, input.bitmap[i]);
        }

        ret = wifi_nan_s3_set(&input);

        eshell_putstring("NAN set S3 %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "ulw")) {
        struct nan_ulw_config input = {0};

        if (argc < 11) {
            eshell_putstring("ERROR PARAMS, input: NAN ulw params!!!\n");
            eshell_putstring("ulw params: @1 - start tsf; @2 - duration; @3 - period; @4 - count_down; @5 - schedule_id;  @6 - overwrite_all; @7 - map_id;  @8 - chan; @9 - chan avail \n");
            return;
        }

        input.start_tsf = atoi(argv[2]);
        input.duration_us = atoi(argv[3]);
        input.period_us =  atoi(argv[4]);
        input.count_down = atoi(argv[5]);
        input.schedule_id = atoi(argv[6]);
        input.overwrite_all = atoi(argv[7]);
        input.map_id = atoi(argv[8]);
        input.chan = atoi(argv[9]);
        input.chan_avail = atoi(argv[10]);

        ret = wifi_nan_ulw_set(&input);

        eshell_putstring("NAN set ulw %s\r\n", ret ? "FAIL" : "OK");
    } else if (!strcmp(argv[1], "ps")) {
        uint8_t ps_enable;

        if (argc < 3) {
            eshell_putstring("ERROR PARAMS, input: NAN power save enable/disable!!!\r\n");
            return;
        }

        ps_enable = atoi(argv[2]);
        ret = wifi_nan_ps_enable(ps_enable);

        eshell_putstring("NAN PS enable %s\r\n", ret ? "FAIL" : "OK");
    } else {
        eshell_putstring("error arg\n");
    }
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nan", "nan config", do_nan_cfg);
#endif
