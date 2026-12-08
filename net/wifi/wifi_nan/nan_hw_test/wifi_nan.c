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

#include "wifi_nan.h"
#include "hal_trace.h"
#include <stdlib.h>
#include <string.h>

void convert_with_endianness(const uint8_t* input, uint16_t* output) {
    for (int i = 0; i < 3; i++) {
        output[i] = (input[i*2 + 1] << 8) | input[i*2];
    }
}

int wifi_nan_dw_set(uint16_t pre_time, uint16_t duration, uint16_t interval)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_DW_SET;

    cmd.opt.pre_time = pre_time;
    cmd.opt.duration = duration;
    cmd.opt.interval = interval;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_cluster_set(uint8_t *cluster_id, uint8_t hop_count)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_CLUSTER_SET;

    uint16_t addr[3] = {0};
    convert_with_endianness((const uint8_t*)cluster_id, addr);
    memcpy(cmd.opt.cluster_id, addr, ETH_ALEN);
    cmd.opt.hop_count = hop_count;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_enable(uint8_t enable, int vif_idx)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_ENABLE;
    cmd.opt.enable = enable;
    cmd.opt.vif_idx = vif_idx; //ap interface

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_role_set(uint8_t *anchor_mac, uint8_t role)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_ROLE_SET;

    uint16_t addr[3] = {0};
    convert_with_endianness((const uint8_t*)anchor_mac, addr);
    memcpy(cmd.opt.anchor_mac, addr, ETH_ALEN);
    cmd.opt.role = role;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_send_sync_beacon(BWIFI_INTF_TYPE_T type, uint8_t channel, uint8_t *mac_addr)
{
    struct wifi_nan_req cmd = {0};

    uint8_t beacon[] = {
        0x80, 0x00, 0x00, 0x00,                         // Beacon
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff,             // Da
        0xbe, 0xdd, 0xb9, 0xfb, 0x06, 0x7d,             // Sa, will be refilled by our mac addr
        0x50, 0x6f, 0x9a, 0x01, 0x00, 0x00,             // Cluster id
        0x70, 0x38,                                     // Seq bum

        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // TSF, hw set
        0x00, 0x02,                                     // Beacon interval
        0x20, 0x05,                                     // Capability information

        0xdd, 0x2a, 0x50, 0x6f, 0x9a, 0x13,             // NAN Tag
        0x00, 0x02, 0x00, 0x00, 0x00,                   // Master Indication attribute
        0x01, 0x0d, 0x00, 0xbe, 0xdd, 0xb9, 0xfb, 0x06,
        0x7d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Cluster attribute
        0x0f, 0x09, 0x00, 0x00, 0x09 ,0x04, 0x14, 0x15,
        0x22, 0x88, 0X13, 0X08,                         // Device Capability
        0x0b, 0x02, 0x00, 0x43 ,0x4e,                   // Country Code attribute
    };

    memcpy(&beacon[10], mac_addr, ETH_ALEN);

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_FRAME_SEND;

    cmd.opt.vif_type = type;
    cmd.opt.channel = channel;
    cmd.opt.value = beacon;
    cmd.opt.len = sizeof(beacon);
    cmd.opt.frame_type = NAN_TYPE_SYNC_BEACON;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_send_action(BWIFI_INTF_TYPE_T type, uint8_t channel, uint8_t *mac_addr)
{
    struct wifi_nan_req cmd = {0};

    uint8_t data[] = {
        0xd0, 0x00, 0x00, 0x00,                         // Action
        0x51, 0x6f, 0x9a, 0x01, 0x00, 0x00,             // Da
        0x9e, 0xef, 0x6a, 0x88, 0x51, 0x3b,             // Sa, will be refilled by our mac addr
        0x50, 0x6f, 0x9a, 0x01, 0x00, 0x00,             // Cluster id
        0x40, 0x55,                                     // Seq bum

        0x04, 0x09, 0x50, 0x6f, 0x9a, 0x13, 0x03, 0x09,
        0x00, 0x63, 0x48, 0x7a, 0x70, 0xd3, 0xa0, 0x01,
        0x00, 0x01, 0x0e, 0x09, 0x00, 0x01, 0x00, 0x00,
        0x04, 0x00, 0x50, 0x6f, 0x9a, 0x02, 0x0f, 0x09,
        0x00, 0x00, 0x09, 0x04, 0x14, 0x11, 0x22, 0x88,
        0x13, 0x08, 0x12, 0x17, 0x00, 0x73, 0x30, 0x00,
        0x12, 0x00, 0x01, 0x12, 0x20, 0x00, 0x08, 0xff,
        0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x11,
        0x51, 0x20, 0x00, 0x00, 0x12, 0x17, 0x00, 0x73,
        0x31, 0x00, 0x12, 0x00, 0x01, 0x12, 0x20, 0x00,
        0x08, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0x00,
        0x00, 0x11, 0x80, 0x20, 0x00, 0x01, 0x2b, 0x11,
        0x00, 0x00, 0x1d, 0x90, 0x41, 0x77, 0xc3, 0x8f,
        0x94, 0x3e, 0x6a, 0x63, 0x18, 0xfd, 0x53, 0xf4,
        0xc6, 0xd7, 0x2a, 0x02, 0x00, 0x00, 0x03, 0x2c,
        0x05, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x0b,
        0x02, 0x00, 0x43, 0x4e,
    };

    memcpy(&data[10], mac_addr, ETH_ALEN);

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_FRAME_SEND;

    cmd.opt.vif_type = type;
    cmd.opt.channel = channel;
    cmd.opt.value = data;
    cmd.opt.len = sizeof(data);
    cmd.opt.frame_type = NAN_TYPE_ACTION;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_send_sync_bcast(BWIFI_INTF_TYPE_T type, uint8_t channel, uint8_t *mac_addr)
{
    struct wifi_nan_req cmd = {0};

    uint8_t bcast[] = {
        0x80, 0x00, 0x00, 0x00,                         // Beacon
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff,             // Da
        0xbe, 0xdd, 0xb9, 0xfb, 0x06, 0x7d,             // Sa, will be refilled by our mac addr
        0x50, 0x6f, 0x9a, 0x01, 0x00, 0x00,             // Cluster id
        0xb0, 0x1e,                                     // Seq bum

        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // TSF, hw set
        0x00, 0x02,                                     // Beacon interval
        0x20, 0x05,                                     // Capability information

        0xdd, 0x19, 0x50, 0x6f, 0x9a, 0x13,             // NAN Tag
        0x00, 0x02, 0x00, 0xff, 0x00,                   // Master Indication attribute
        0x01, 0x0d, 0x00, 0xbe, 0x57, 0x00, 0x00, 0x01,
        0x03, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, // Cluster attribute
    };

    memcpy(&bcast[10], mac_addr, ETH_ALEN);

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_FRAME_SEND;

    cmd.opt.vif_type = type;
    cmd.opt.channel = channel;
    cmd.opt.value = bcast;
    cmd.opt.len = sizeof(bcast);
    cmd.opt.frame_type = NAN_TYPE_BCAST;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

static int g_tx_state = 0;//0-close;1-open
static void send_nan_thread(void const *arg)
{
    struct nan_tx_config* input = (struct nan_tx_config*)arg;
    BWIFI_INTF_TYPE_T type = input->type;
    uint8_t channel = input->channel;
    int interval = input->interval;
    uint8_t mac_addr[ETH_ALEN];
    memcpy(mac_addr, input->mac_addr, ETH_ALEN);

    TRACE(0, "start send NAN mgmt");

    while (g_tx_state) {
        wifi_nan_send_sync_beacon(type, channel, mac_addr);
        wifi_nan_send_action(type, channel, mac_addr);
        osDelay(interval);
    }

    osThreadExit();
}

osThreadDef(send_nan_thread, osPriorityNormal, 1, 10 * 1024, "send_nan");

void wifi_nan_send_thread(struct nan_tx_config *input)
{
    struct nan_tx_config *config = (struct nan_tx_config *)malloc(sizeof(struct nan_tx_config));
    if (!config) {
        TRACE(0, "malloc error\n");
        return;
    }

    config->type = input->type;
    config->channel = input->channel;
    memcpy(config->mac_addr, input->mac_addr, ETH_ALEN);
    config->interval = input->interval;
    g_tx_state = 1;

    if (osThreadCreate(osThread(send_nan_thread), config) == NULL) {
        TRACE(0, "create send_nan_thread fail\n");
    }

   free(config);
}

void wifi_nan_send_stop(void)
{
    g_tx_state = 0;
}

int wifi_nan_abs_mode_enable(uint8_t ac, uint32_t duration)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_ABS_MODE;

    cmd.opt.abs_ac = ac;
    cmd.opt.abs_duration = duration;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

static int _channel_to_freq(u8 chan)
{
    int freq = 0;

    if (chan >= 1 && chan <= 13)
        freq = 2407 + chan * 5;
    else if (chan == 14)
        freq = 2484;
    else if (chan >= 182 && chan <= 196)
        freq = 4000 + chan * 5;
    else if (chan >= 36 && chan <= 169)
        freq = 5000 + chan * 5;

    return freq;
}

static uint8_t get_center1_channel(uint8_t pri_channel, uint8_t band_type)
{
    if (band_type == BAND_WIDTH_20M) {
        return pri_channel;
    } else if (band_type == BAND_WIDTH_40M) {
        int offset = 0;

        if (pri_channel >=1 && pri_channel <= 13) {
            offset = pri_channel > 6 ? -1 : 1;
        } else if (pri_channel >= 36 && pri_channel <= 64) {
            offset = (((pri_channel - 36) / 4) & 1) ? -1 : 1;
        } else  if (pri_channel >= 100 && pri_channel <= 144) {
            offset = (((pri_channel - 100) / 4) & 1) ? -1 : 1;
        } else  if (pri_channel >= 149 && pri_channel <= 161) {
            offset = (((pri_channel - 149) / 4) & 1) ? -1 : 1;
        } else {
            TRACE(0, "40MHz channel width not supported on primary channel %d\n",
                  pri_channel);
            return 0;
        }

        return pri_channel + 2 * offset;
    } else if (band_type == BAND_WIDTH_80M) {
        if (pri_channel >= 36 && pri_channel <= 48) {
            return 42;
        } else if (pri_channel >= 52 && pri_channel <= 64) {
            return 58;
        } else if (pri_channel >= 100 && pri_channel <= 112) {
            return 106;
        } else if (pri_channel >= 116 && pri_channel <= 128) {
            return 122;
        } else if (pri_channel >= 132 && pri_channel <= 144) {
            return 138;
        } else if (pri_channel >= 149 && pri_channel <= 161) {
            return 155;
        } else {
            TRACE(0, "80MHz channel width not supported on primary channel %d\n",
                  pri_channel);
            return 0;
        }
    }

    TRACE(0, "Not supported channel width on AP mode now\n");
    return 0;
}

int wifi_nan_faw_set(struct nan_faw_config *input)
{
    struct wifi_nan_req cmd = {0};
    uint8_t bandwidth, band;
    uint16_t prim20_freq, center1_freq;

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_FAW_SET;

    cmd.opt.faw_info.map_id = input->map_id;
    cmd.opt.faw_info.entry_id = input->entry_id;
    cmd.opt.faw_info.bit_duration = input->bit_duration;
    cmd.opt.faw_info.bit_period = input->bit_period;
    cmd.opt.faw_info.start_offset = input->start_offset;
    cmd.opt.faw_info.bitmap_length = input->bitmap_length;
    memcpy(cmd.opt.faw_info.bitmap, input->bitmap, cmd.opt.faw_info.bitmap_length);

    prim20_freq = _channel_to_freq(input->channel);
    bandwidth = input->bandwidth;
    center1_freq = _channel_to_freq(get_center1_channel(input->channel, bandwidth));

    if (prim20_freq ==0 || center1_freq ==0) {
        TRACE(0, "%s: error combination of channel and bandwidth.", __func__);
        return -1;
    }

    if (prim20_freq >= 5000)
        band = BAND_5G;
    else
        band = BAND_2G4;

    cmd.opt.faw_info.chan.band = band;
    cmd.opt.faw_info.chan.type = input->bandwidth;
    cmd.opt.faw_info.chan.prim20_freq = prim20_freq;
    cmd.opt.faw_info.chan.center1_freq = center1_freq;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}


int wifi_nan_ndl_set(struct nan_faw_config *input, uint8_t *sta_addr)
{
    struct wifi_nan_req cmd = {0};
    uint8_t bandwidth, band;
    uint16_t prim20_freq, center1_freq;

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_NDL_SET;

    cmd.opt.faw_info.map_id = input->map_id;
    cmd.opt.faw_info.entry_id = input->entry_id;
    cmd.opt.faw_info.bit_duration = input->bit_duration;
    cmd.opt.faw_info.bit_period = input->bit_period;
    cmd.opt.faw_info.start_offset = input->start_offset;
    cmd.opt.faw_info.bitmap_length = input->bitmap_length;
    memcpy(cmd.opt.faw_info.bitmap, input->bitmap, cmd.opt.faw_info.bitmap_length);

    prim20_freq = _channel_to_freq(input->channel);
    bandwidth = input->bandwidth;
    center1_freq = _channel_to_freq(get_center1_channel(input->channel, bandwidth));

    if (prim20_freq ==0 || center1_freq ==0) {
        TRACE(0, "%s: error combination of channel and bandwidth.", __func__);
        return -1;
    }

    if (prim20_freq >= 5000)
        band = BAND_5G;
    else
        band = BAND_2G4;

    cmd.opt.faw_info.chan.band = band;
    cmd.opt.faw_info.chan.type = input->bandwidth;
    cmd.opt.faw_info.chan.prim20_freq = prim20_freq;
    cmd.opt.faw_info.chan.center1_freq = center1_freq;

    memcpy(cmd.opt.sta_addr, sta_addr, ETH_ALEN);

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_ndc_set(struct nan_faw_config *input)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_NDC_SET;

    cmd.opt.faw_info.map_id = input->map_id;
    cmd.opt.faw_info.entry_id = input->entry_id;
    cmd.opt.faw_info.bit_duration = input->bit_duration;
    cmd.opt.faw_info.bit_period = input->bit_period;
    cmd.opt.faw_info.start_offset = input->start_offset;
    cmd.opt.faw_info.bitmap_length = input->bitmap_length;
    memcpy(cmd.opt.faw_info.bitmap, input->bitmap, cmd.opt.faw_info.bitmap_length);

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_s3_set(struct nan_s3_config *input)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_S3_SET;

    cmd.opt.s3_info.map_id = input->map_id;
    cmd.opt.s3_info.s3_count = input->s3_count;
    cmd.opt.s3_info.s3_id = input->s3_id;
    cmd.opt.s3_info.bit_duration = input->bit_duration;
    cmd.opt.s3_info.bit_period = input->bit_period;
    cmd.opt.s3_info.start_offset = input->start_offset;
    cmd.opt.s3_info.bitmap_length = input->bitmap_length;
    memcpy(cmd.opt.s3_info.bitmap, input->bitmap, cmd.opt.s3_info.bitmap_length);

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_ulw_set(struct nan_ulw_config *input)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_ULW_SET;

    cmd.opt.ulw_info.start_tsf = input->start_tsf;
    cmd.opt.ulw_info.duration_us = input->duration_us;
    cmd.opt.ulw_info.period_us = input->period_us;
    cmd.opt.ulw_info.count_down = input->count_down;
    cmd.opt.ulw_info.schedule_id = input->schedule_id;
    cmd.opt.ulw_info.overwrite_all = input->overwrite_all;
    cmd.opt.ulw_info.map_id = input->map_id;
    cmd.opt.ulw_info.chan = input->chan;
    cmd.opt.ulw_info.chan_avail = input->chan_avail;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int wifi_nan_ps_enable(uint8_t ps_enable)
{
    struct wifi_nan_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_NAN_REQ;
    cmd.hdr.cmd_len = sizeof(struct wifi_nan_req) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.hdr.val = NAN_PS_ENABLE;
    cmd.opt.enable = ps_enable;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}
