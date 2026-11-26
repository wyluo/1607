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
 * @brief dongle application.
 *
 ****************************************************************************/

/****************************** header include ********************************/
#include <stdint.h>

#include "app_dongle.h"
#ifdef LEA_CUSTOM_CODEC_ENABLE
#include "app_dongle_custom_codec.h"
#endif
#include "bta_dongle.h"
#include "nvrecord_extension.h"
#include "factory_section.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "btdrv_porting.h"

/***************************** external declaration *****************************/
extern void app_dongle_test_init(void);
extern void app_dongle_test_deinit(void);

/***************************** macro defination *******************************/
// Stream existence in computed mode (DONGLE_INTERVAL_US defined): a stream exists
// only if its bitrate was passed via build script; otherwise stock both-on defaults.
#if defined(DONGLE_INTERVAL_US) && !defined(DONGLE_TX_BITRATE_KBPS) && !defined(DONGLE_RX_BITRATE_KBPS)
#error "DONGLE_INTERVAL_US defined but no DONGLE_TX/RX_BITRATE_KBPS: pass at least one bitrate (dongle_tx_bitrate/dongle_rx_bitrate) or drop dongle_interval"
#endif
#ifdef DONGLE_INTERVAL_US
#ifdef DONGLE_TX_BITRATE_KBPS
#define APP_BT_DONGLE_SOURCE            1   // dongle as source send audio to sink
#else
#define APP_BT_DONGLE_SOURCE            0   // no downlink (dongle_tx_bitrate not passed)
#endif
#ifdef DONGLE_RX_BITRATE_KBPS
#define APP_BT_DONGLE_SINK              1   // dongle as sink receiving mic audio
#else
#define APP_BT_DONGLE_SINK              0   // no uplink (dongle_rx_bitrate not passed)
#endif
#else
#define APP_BT_DONGLE_SOURCE            1
#define APP_BT_DONGLE_SINK              1
#endif

#define APP_BT_DONGLE_INPUT_TYPE        BTA_DONGLE_DATA_PATH_USB
#define APP_BT_DONGLE_OUTPUT_TYPE       BTA_DONGLE_DATA_PATH_LEA_UC
#define APP_BT_DONGLE_DEV_NAME          "BES_DONGLE"

#ifdef BT_DEVICE_NUM
#define APP_BT_DONGLE_A2DP_SCO_CONN_MAX BT_DEVICE_NUM
#else
#define APP_BT_DONGLE_A2DP_SCO_CONN_MAX 1
#endif

#define APP_BT_DONGLE_A2DP_AUTO_SWITCH   true

#define APP_BT_DONGLE_BC_SYNC_VOLUM      true
#define APP_BT_DONGLE_BC_COMPANY_ID      0x02B0
#define APP_BT_DONGLE_BC_DEV_ID          0x030201
#define APP_BT_DONGLE_BC_LINK_ENC        false

#define APP_BT_DONGLE_USB_TX_RX_INTE     false

#define APP_BT_DONGLE_UC_CIG_NUM        1
#if defined(BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT) || !defined(BLE_HOST_SUPPORT)
#define APP_BT_DONGLE_UC_CONN_MAX       1
#define APP_BT_DONGLE_UC_CIS_NUM        1
#else
#define APP_BT_DONGLE_UC_CONN_MAX       BLE_CONNECTION_MAX
#define APP_BT_DONGLE_UC_CIS_NUM        2
#endif

#if defined (GSBC_SUPPORT)
#define APP_BT_DONGLE_UC_CODE_TYPE       "\x08\x00\x00\x00\x00"
#elif defined(LEA_LHDC) && defined(HDT_LE_SUPPORT)
#define APP_BT_DONGLE_UC_CODE_TYPE       "\xff\x35\x4c\x05\x3a"
#else
#define APP_BT_DONGLE_UC_CODE_TYPE       "\x06\x00\x00\x00\x00"
#endif

// Build-script override: pass per-channel bitrate (kbps) + interval (us),
// app auto-computes octets/channel = per_channel_kbps * interval_us / 8000.
// For 2ch stereo input the per-channel rate (e.g. 96k stereo total -> 48 per ch);
// the 1-CIS stereo path doubles sdu_max at runtime (cis_count==1 branch).
// A stream whose bitrate is not passed is disabled (SOURCE/SINK = 0 above).
// Usage: build_1607_cmd_base.sh ... dongle_tx_bitrate=48 interval=5000
#if defined(DONGLE_TX_BITRATE_KBPS) || defined(DONGLE_RX_BITRATE_KBPS)
#ifndef DONGLE_INTERVAL_US
#error "DONGLE_INTERVAL_US must be defined when DONGLE_TX/RX_BITRATE_KBPS is defined"
#endif
#endif
#ifdef DONGLE_INTERVAL_US
#define APP_BT_DONGLE_UC_SDU_INTERVAL_US      DONGLE_INTERVAL_US
#ifdef DONGLE_TX_BITRATE_KBPS
#define APP_BT_DONGLE_UC_SDU_TX_FRAME_OCTET   (DONGLE_TX_BITRATE_KBPS * DONGLE_INTERVAL_US / 8000)
#else
#define APP_BT_DONGLE_UC_SDU_TX_FRAME_OCTET   0   // stream disabled (SOURCE=0)
#endif
#ifdef DONGLE_RX_BITRATE_KBPS
#define APP_BT_DONGLE_UC_SDU_RX_FRAME_OCTET   (DONGLE_RX_BITRATE_KBPS * DONGLE_INTERVAL_US / 8000)
#else
#define APP_BT_DONGLE_UC_SDU_RX_FRAME_OCTET   0   // stream disabled (SINK=0)
#endif
#else
// Stock defaults (10 ms). Use build-script parameters for other frame durations.
#define APP_BT_DONGLE_UC_SDU_INTERVAL_US 10000
#ifndef APP_BT_DONGLE_UC_SDU_TX_FRAME_OCTET
#define APP_BT_DONGLE_UC_SDU_TX_FRAME_OCTET 160
#endif
#ifndef APP_BT_DONGLE_UC_SDU_RX_FRAME_OCTET
#define APP_BT_DONGLE_UC_SDU_RX_FRAME_OCTET 120
#endif
#endif // DONGLE_TX_BITRATE_KBPS

#define APP_BT_DONGLE_UC_NSE             3

#if (HDTP_LE_SUPPORT)
// Wait for BTC to complete the HDT 4M PHY update during initialization.
#define APP_BT_DONGLE_UC_PHY             0x80
#elif (HDT_LE_SUPPORT)
#define APP_BT_DONGLE_UC_PHY             0x10
#else
#define APP_BT_DONGLE_UC_PHY             0x02
#endif
#define APP_BT_DONGLE_UC_BN              1
#define APP_BT_DONGLE_UC_FT              1

#if (HDT_LE_SUPPORT)
#define APP_BT_DONGLE_UC_HDT_RATES_BF           0x04
#define APP_BT_DONGLE_UC_HDT_MIC_LEN            0x01
// 0x00: prefer btc, 0x01: prefer fmt 0 , 0x02: prefer fmt 1
#define APP_BT_DONGLE_UC_HDT_PKT_FMT            0x00
#define APP_BT_DONGLE_UC_HDT_PLD_WIN_SIZE       0x01
// HDT 5G used bands if not leave it to all zero
#if (HDTP_LE_SUPPORT)
// 5G: \x02\x00\x00\x00\x00\x00\x00\x00
// Since the current 1505 does not support hdt cmd v3, it is necessary to set it to 0 first and wait for 1505 eco
#define APP_BT_DONGLE_UC_HDT_BANDS_REQ          "\x00\x00\x00\x00\x00\x00\x00\x00"
#else
#define APP_BT_DONGLE_UC_HDT_BANDS_REQ          "\x00\x00\x00\x00\x00\x00\x00\x00"
#endif
#endif
/*****************************  config codec parameter ********************************/
#define APP_BT_DONGLE_TX_CHANNEL_NUM       2
#define APP_BT_DONGLE_RX_CHANNEL_NUM       1
#define APP_BT_DONGLE_TX_SAMPLE_RATE      48000
#define APP_BT_DONGLE_RX_SAMPLE_RATE      48000
#define APP_BT_DONGLE_TX_BITS_BYTE       2
#define APP_BT_DONGLE_RX_BITS_BYTE       2


/*****************************  type defination ********************************/
typedef struct
{
    bool scan_enable;
    uint8_t app_dongle_conn_max;
    uint8_t dongle_codec[5];
    uint8_t dongle_input_type;
    uint8_t dongle_output_type;
    app_dongle_cfg_t dongle_param_cfg;
} app_dongle_env_t;


/*****************************  variable defination *****************************/
static app_dongle_env_t app_dongle_env = {0};

/*****************************  function declaration ****************************/

uint8_t* app_dongle_get_codec()
{
    return app_dongle_env.dongle_codec;
}

uint8_t* app_dongle_get_param_cfg()
{
    uint8_t* dongle_codec_ptr = (uint8_t*)&app_dongle_env.dongle_param_cfg;
    return dongle_codec_ptr;
}


void app_dongle_in_out_type_get(uint8_t* input_type, uint8_t* output_type)
{
    *input_type = app_dongle_env.dongle_input_type;
    *output_type = app_dongle_env.dongle_output_type;
}

static void app_dongle_in_out_type_set(uint8_t input_type, uint8_t output_type)
{
    app_dongle_env.dongle_input_type = input_type;
    app_dongle_env.dongle_output_type = output_type;
}

static void app_dongle_prepare_path_param(uint8_t type, bta_dongle_path_param_u* param)
{
    switch (type)
    {
        case BTA_DONGLE_DATA_PATH_LINEIN:
        case BTA_DONGLE_DATA_PATH_I2S:
        case BTA_DONGLE_DATA_PATH_AMIC:
        case BTA_DONGLE_DATA_PATH_DMIC:
        case BTA_DONGLE_DATA_PATH_SPDIF:
        case BTA_DONGLE_DATA_PATH_CUSTOM:
        {
            param->af.capture_bits_byte = APP_BT_DONGLE_RX_BITS_BYTE;
            param->af.capture_ch_num = APP_BT_DONGLE_RX_CHANNEL_NUM;
            param->af.capture_duration_ms = APP_BT_DONGLE_UC_SDU_INTERVAL_US/1000;
            param->af.capture_sample_rate = APP_BT_DONGLE_RX_SAMPLE_RATE;

            param->af.playback_bits_byte = APP_BT_DONGLE_TX_BITS_BYTE;
            param->af.playback_ch_num = APP_BT_DONGLE_TX_CHANNEL_NUM;
            param->af.playback_duration_ms = APP_BT_DONGLE_UC_SDU_INTERVAL_US/1000;
            param->af.playback_sample_rate = APP_BT_DONGLE_TX_SAMPLE_RATE;
        } break;
        case BTA_DONGLE_DATA_PATH_USB:
        {
            param->usb.tx_rx_integrated = APP_BT_DONGLE_USB_TX_RX_INTE;
        } break;
        case BTA_DONGLE_DATA_PATH_A2DP:
        {
            param->a2dp.auto_switch = APP_BT_DONGLE_A2DP_AUTO_SWITCH;
        } break;
        case BTA_DONGLE_DATA_PATH_SCO:
        {
        } break;
        case BTA_DONGLE_DATA_PATH_LEA_UC:
        {
            memcpy(param->lea_uc.codec_id, app_dongle_env.dongle_codec, sizeof(param->lea_uc.codec_id));
            param->lea_uc.cig_count                             = APP_BT_DONGLE_UC_CIG_NUM;
            param->lea_uc.cig_param[0].sdu_interval_us          = APP_BT_DONGLE_UC_SDU_INTERVAL_US;
            param->lea_uc.cig_param[0].iso_interval_us          = APP_BT_DONGLE_UC_SDU_INTERVAL_US;
            param->lea_uc.cig_param[0].ft                       = APP_BT_DONGLE_UC_FT;
            param->lea_uc.cig_param[0].cis_count                = APP_BT_DONGLE_UC_CIS_NUM;
            param->lea_uc.cig_param[0].cis_param[0].nse         = APP_BT_DONGLE_UC_NSE;
            param->lea_uc.cig_param[0].cis_param[0].phy         = APP_BT_DONGLE_UC_PHY;
            param->lea_uc.cig_param[0].cis_param[0].bn          = APP_BT_DONGLE_UC_BN;
            param->lea_uc.cig_param[0].cis_param[0].sdu_max_tx  = APP_BT_DONGLE_UC_SDU_TX_FRAME_OCTET;
            param->lea_uc.cig_param[0].cis_param[0].sdu_max_rx  = APP_BT_DONGLE_UC_SDU_RX_FRAME_OCTET;
            param->lea_uc.cig_param[0].cis_param[0].pdu_max_tx  = APP_BT_DONGLE_UC_SDU_TX_FRAME_OCTET;
            param->lea_uc.cig_param[0].cis_param[0].pdu_max_rx  = APP_BT_DONGLE_UC_SDU_RX_FRAME_OCTET;

#if (HDT_LE_SUPPORT)
            param->lea_uc.cig_param[0].cis_param[0].hdt_rates_bf    = APP_BT_DONGLE_UC_HDT_RATES_BF;
            param->lea_uc.cig_param[0].cis_param[0].hdt_mic_length  = APP_BT_DONGLE_UC_HDT_MIC_LEN;
            param->lea_uc.cig_param[0].cis_param[0].hdt_pkt_fmt     = APP_BT_DONGLE_UC_HDT_PKT_FMT;
            param->lea_uc.cig_param[0].cis_param[0].hdt_pld_window_size = APP_BT_DONGLE_UC_HDT_PLD_WIN_SIZE;
            memcpy(param->lea_uc.cig_param[0].cis_param[0].bands, APP_BT_DONGLE_UC_HDT_BANDS_REQ, 8);
#endif

            if (app_dongle_env.dongle_param_cfg.phy)
            {
                param->lea_uc.cig_param[0].sdu_interval_us          = app_dongle_env.dongle_param_cfg.iso_interval_us;
                param->lea_uc.cig_param[0].iso_interval_us          = app_dongle_env.dongle_param_cfg.iso_interval_us;
                param->lea_uc.cig_param[0].ft                       = app_dongle_env.dongle_param_cfg.ft;
                param->lea_uc.cig_param[0].cis_param[0].nse         = app_dongle_env.dongle_param_cfg.nse;
                param->lea_uc.cig_param[0].cis_param[0].phy         = app_dongle_env.dongle_param_cfg.phy;
                param->lea_uc.cig_param[0].cis_param[0].bn          = app_dongle_env.dongle_param_cfg.bn;
                param->lea_uc.cig_param[0].cis_param[0].sdu_max_tx  = app_dongle_env.dongle_param_cfg.sdu_max_tx;
                param->lea_uc.cig_param[0].cis_param[0].sdu_max_rx  = app_dongle_env.dongle_param_cfg.sdu_max_rx;
                param->lea_uc.cig_param[0].cis_param[0].pdu_max_tx  = app_dongle_env.dongle_param_cfg.pdu_max_tx;
                param->lea_uc.cig_param[0].cis_param[0].pdu_max_rx  = app_dongle_env.dongle_param_cfg.pdu_max_rx;
#if (HDT_LE_SUPPORT)
                param->lea_uc.cig_param[0].cis_param[0].hdt_rates_bf    = app_dongle_env.dongle_param_cfg.hdt_rates;
#endif
            }
            //1.25ms = 4 slot
            bt_drv_reg_op_multi_cis_sch_plan_setting(1, (param->lea_uc.cig_param[0].iso_interval_us/1250) * 4);
            if (param->lea_uc.cig_param[0].cis_count == 1)
            {
                param->lea_uc.cig_param[0].cis_param[0].sdu_max_tx *= 2;
                param->lea_uc.cig_param[0].cis_param[0].pdu_max_tx *= 2;
                param->lea_uc.cig_param[0].cis_param[0].sdu_max_rx *= 1;
                param->lea_uc.cig_param[0].cis_param[0].pdu_max_rx *= 1;
            }
            else if (param->lea_uc.cig_param[0].cis_count == 2)
            {
                memcpy(&param->lea_uc.cig_param[0].cis_param[1],
                    &param->lea_uc.cig_param[0].cis_param[0],
                    sizeof(param->lea_uc.cig_param[0].cis_param[1]));
            }

        } break;
        case BTA_DONGLE_DATA_PATH_LEA_BC:
        {
            param->lea_bc.company_id  = APP_BT_DONGLE_BC_COMPANY_ID;
            param->lea_bc.dev_id      = APP_BT_DONGLE_BC_DEV_ID;
            param->lea_bc.sync_volume = APP_BT_DONGLE_BC_SYNC_VOLUM;
            param->lea_bc.enc         = APP_BT_DONGLE_BC_LINK_ENC;
        } break;
        default:
            break;
    }
}


static void app_dongle_pairing_check(void)
{
    uint8_t conn_dev_max = 0;
    const bta_dongle_info_t* bta_dongle_info = NULL;

    TRACE(0, "%s, %d", __func__, app_dongle_env.scan_enable);
    if (!app_dongle_env.scan_enable)
    {
        return;
    }

    bta_dongle_get_info(&bta_dongle_info);
    if (!bta_dongle_info)
    {
        return;
    }

    if ((bta_dongle_info->open_param.output_type == BTA_DONGLE_DATA_PATH_A2DP) ||
        (bta_dongle_info->open_param.output_type == BTA_DONGLE_DATA_PATH_SCO))
    {
        conn_dev_max = APP_BT_DONGLE_A2DP_SCO_CONN_MAX;
    }
    else if (bta_dongle_info->open_param.output_type == BTA_DONGLE_DATA_PATH_LEA_UC)
    {
        conn_dev_max = APP_BT_DONGLE_UC_CONN_MAX;
    }

    if (bta_dongle_info->conn_dev_count < conn_dev_max)
    {
        bta_dongle_scan_start();
    }
}

void app_dongle_event_cb(bta_dongle_event_t* event)
{
    uint8_t* local_name = NULL;
    const bta_dongle_info_t* bta_dongle_info = NULL;

    switch (event->event)
    {
        case BTA_DONGLE_EVENT_OPEN:
        {
#ifdef LEA_CUSTOM_CODEC_ENABLE
            app_dongle_custom_codec_open_event();
#endif
            TRACE(0, "[%s][%d]:dongle_open: %d", __func__, __LINE__,
                event->param.open.status);
            /* Dongle is USB-powered with no power constraint. Keep AFH assess
             * always on to enhance hop-channel quality evaluation in idle and
             * connected states, improving link stability and range. */
            bt_drv_reg_op_afh_assess_en(true);
        }
        break;
        case BTA_DONGLE_EVENT_CLOSE:
        {
            TRACE(0, "[%s][%d]:dongle_close: %d", __func__, __LINE__,
                event->param.close.status);
        }
        break;
        case BTA_DONGLE_EVENT_START_SCAN:
        {
            TRACE(0, "[%s][%d]:dongle_scan_start: %d", __func__, __LINE__,
                event->param.start_scan.status);
        }
        break;
        case BTA_DONGLE_EVENT_STOP_SCAN:
        {
            TRACE(0, "[%s][%d]:dongle_scan_stop: %d", __func__, __LINE__,
                event->param.start_scan.status);
        }
        break;
        case BTA_DONGLE_EVENT_SCAN_REPORT:
        {
            TRACE(0, "[%s][%d]:dongle_scan_report: name=%s, rssi=%d", __func__, __LINE__,
                event->param.scan_report.name? event->param.scan_report.name: "dev no name",
                event->param.scan_report.rssi);

            bta_dongle_get_info(&bta_dongle_info);
            if (bta_dongle_info->open_param.output_type == BTA_DONGLE_DATA_PATH_LEA_UC)
            {
                local_name = factory_section_get_ble_name();
            }
            else
            {
                local_name = factory_section_get_bt_name();
            }

            if ((!local_name) || (!event->param.scan_report.name))
            {
                TRACE(0, "[%s][%d]:%p, %p", __func__, __LINE__,
                    local_name, event->param.scan_report.name);
                break;
            }
            else
            {
                TRACE(0, "[%s][%d]:%s, %s", __func__, __LINE__,
                    local_name, event->param.scan_report.name);
            }

            if(!strcmp((char *)local_name, event->param.scan_report.name))
            {
                bta_dongle_scan_stop();
                app_dongle_dev_conn(event->param.scan_report.addr);
            }
        }
        break;
        case BTA_DONGLE_EVENT_DEV_CONN:
        {
            TRACE(0, "[%s][%d]:dongle_conn: %d", __func__, __LINE__,
                event->param.dev_conn.status);
            DUMP8("%02x ", event->param.dev_conn.addr, 6);
            app_dongle_pairing_check();
            //Start stream
            bta_dongle_stream_start_param_t stream_param = {0};
            memcpy(stream_param.addr, event->param.dev_conn.addr, 6);
            stream_param.source = APP_BT_DONGLE_SOURCE;
            stream_param.sink   = APP_BT_DONGLE_SINK;
            stream_param.lea_uc.cig_id = 0;
            // Default use dongle internal context bf
            stream_param.lea_uc.context_type = 0x0000;
            bta_dongle_stream_start(&stream_param);
        }
        break;
        case BTA_DONGLE_EVENT_DEV_DISCONN:
        {
            bta_dongle_stream_stop_param_t stream_stop_param = {0};
            TRACE(0, "[%s][%d]:dongle_disconn: %d", __func__, __LINE__,
                event->param.dev_disconn.status);
            DUMP8("%02x ", event->param.dev_disconn.addr, 6);
            memcpy(stream_stop_param.addr,event->param.dev_disconn.addr,6);
            stream_stop_param.lea_uc.sink = true;
            stream_stop_param.lea_uc.source = true;
            app_dongle_pairing_check();
            bta_dongle_stream_stop(&stream_stop_param);
            /* The lower layer may disable AFH assess on disconnect. Dongle has
             * no power constraint, so re-enable it to keep hop-channel quality
             * evaluation active even in idle state. */
            bt_drv_reg_op_afh_assess_en(true);
        }
        break;
        case BTA_DONGLE_EVENT_STREAM_START:
        {
            TRACE(0, "[%s][%d]:dongle_stream_start", __func__, __LINE__);
        }
        break;
        case BTA_DONGLE_EVENT_STREAM_STOP:
        {
            TRACE(0, "[%s][%d]:dongle_stream_stop", __func__, __LINE__);
            /* The lower audio platform disables AFH assess on stream stop.
             * Dongle has no power constraint, so re-enable it immediately to
             * keep hop-channel quality evaluation active in idle/connected
             * states. */
            bt_drv_reg_op_afh_assess_en(true);
        }
        break;
        default:
        break;
    }
}

void app_dongle_dev_disconn(uint8_t* addr)
{
    const bta_dongle_info_t* bta_dongle_info = NULL;

    if (addr)
    {
        bta_dongle_disconn_dev(addr);
    }
    else
    {
        bta_dongle_get_info(&bta_dongle_info);
        if (!bta_dongle_info)
        {
            return;
        }

        for (int idx=0; idx < app_dongle_env.app_dongle_conn_max; idx++)
        {
            if (!BTA_DONGLE_ADDR_EMPTY(bta_dongle_info->conn_dev[idx]))
            {
                bta_dongle_disconn_dev((uint8_t*)&bta_dongle_info->conn_dev[idx][0]);
            }
        }
    }
}

void app_dongle_dev_conn(uint8_t* addr)
{
    bta_dongle_conn_dev_param_t conn_param = {0};

    memcpy(conn_param.addr, addr, sizeof(conn_param.addr));
    bta_dongle_conn_dev(&conn_param);
}

void app_dongle_dev_start_stream(uint8_t* addr)
{
    bta_dongle_stream_start_param_t stream_param = {0};

    memcpy(stream_param.addr, addr, sizeof(stream_param.addr));
    stream_param.source = 1;
    stream_param.sink   = 1;
    stream_param.lea_uc.cig_id = 0;
    // Default use dongle internal context bf
    stream_param.lea_uc.context_type = 0x0000;
    bta_dongle_stream_start(&stream_param);
}

void app_dongle_dev_stop_stream(uint8_t* addr)
{
    bta_dongle_stream_stop_param_t stream_stop_param = {0};

    memcpy(stream_stop_param.addr, addr, sizeof(stream_stop_param.addr));
    stream_stop_param.lea_uc.sink = true;
    stream_stop_param.lea_uc.source = true;
    bta_dongle_stream_stop(&stream_stop_param);
}

void app_dongle_stop_scan(void)
{
    bta_dongle_scan_stop();
    app_dongle_env.scan_enable = false;
}

void app_dongle_start_scan(void)
{
    app_dongle_env.scan_enable = true;
    bta_dongle_scan_start();
}

void app_dongle_close(void)
{
    int ret;

    ret = bta_dongle_close();
    if (ret != BTA_DONGLE_ERROR_NO)
    {
        memset(&app_dongle_env, 0, sizeof(app_dongle_env));
    }
}

void app_dongle_open(uint8_t input_type, uint8_t output_type)
{
    int ret;
    bta_dongle_open_t open_param = {0};

    open_param.input_type  = input_type;
    open_param.output_type = output_type;
    open_param.event_cb    = app_dongle_event_cb;

    app_dongle_in_out_type_set(input_type, output_type);

    app_dongle_prepare_path_param(open_param.input_type, &open_param.input_param);
    app_dongle_prepare_path_param(open_param.output_type, &open_param.output_param);

    if(output_type == BTA_DONGLE_DATA_PATH_A2DP || output_type == BTA_DONGLE_DATA_PATH_SCO)
    {
        app_dongle_env.app_dongle_conn_max = APP_BT_DONGLE_A2DP_SCO_CONN_MAX;
    }
    else if(output_type == BTA_DONGLE_DATA_PATH_LEA_UC || output_type == BTA_DONGLE_DATA_PATH_LEA_BC)
    {
        app_dongle_env.app_dongle_conn_max = APP_BT_DONGLE_UC_CONN_MAX;
    }
#ifdef LEA_CUSTOM_CODEC_ENABLE
    const bool previous_custom_pending = app_dongle_custom_codec_open_begin();
#endif
    ret = bta_dongle_open(&open_param);
    if(ret != BTA_DONGLE_ERROR_NO)
    {
#ifdef LEA_CUSTOM_CODEC_ENABLE
        app_dongle_custom_codec_open_failed(previous_custom_pending);
#endif
        TRACE(0, "[%s][%d]:open fail, ret=%d!", __func__, __LINE__, ret);
    }
}

void app_dongle_init(uint8_t mode)
{
    memcpy(app_dongle_env.dongle_codec, APP_BT_DONGLE_UC_CODE_TYPE, sizeof(app_dongle_env.dongle_codec));

    bt_drv_reg_op_afh_assess_en(true);

    switch (mode)
    {
        case NV_APP_DONGLE_A2DP:
        {
            app_dongle_open(APP_BT_DONGLE_INPUT_TYPE, BTA_DONGLE_DATA_PATH_A2DP);
            app_dongle_start_scan();
        } break;
        case NV_APP_DONGLE_SCO:
        {
            app_dongle_open(APP_BT_DONGLE_INPUT_TYPE, BTA_DONGLE_DATA_PATH_SCO);
            app_dongle_start_scan();
        } break;
        case NV_APP_DONGLE_LEA_UC:
        {
            app_dongle_open(APP_BT_DONGLE_INPUT_TYPE, BTA_DONGLE_DATA_PATH_LEA_UC);
            app_dongle_start_scan();
        } break;
        case NV_APP_DONGLE_LEA_BC:
        {
            app_dongle_open(APP_BT_DONGLE_INPUT_TYPE, BTA_DONGLE_DATA_PATH_LEA_BC);
            app_dongle_start_scan();
        } break;
        default:
        break;
    }

    app_dongle_test_init();
}

void app_dongle_deinit(void)
{
    app_dongle_test_deinit();
}
