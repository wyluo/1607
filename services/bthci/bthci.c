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
#include <stdint.h>
#include "cqueue.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_intersys.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sleep.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "bt_drv_internal.h"
#include "string.h"
#include "bthci_io.h"
#include "bes_h5.h"
#include "bthci.h"
#include "bthci_debug.h"
#include "hal_phyif.h"
#include "hal_analogif.h"
#include "pmu.h"
#include "hal_uart.h"

#include "factory_section.h"

#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#include "eshell_btrf_cmd.h"
#endif

#if defined(BT_RF_TEST_MODULE) && defined(CONN_DEV_EVENTY_NOTIFY)
#include "device_event_notify.h"
#endif

#include "bthci_factory.h"
#include "bthci_state_record.h"
#include "bthci_ble_test.h"
#include "bthci_filter.h"
#include "bthci_lpm.h"

#ifdef BTHCI_IO_USB
#include "bthci_usb_io.h"
#elif defined(BTHCI_IO_USB_WIN)
#include "bthci_usb_win_io.h"
#else
#include "bthci_uart_io.h"
#endif

#define __BT_HAL_DEBUG__
#define INTERSYS_RAW_DATA_ONLY
#ifdef __BT_HAL_DEBUG__
#define BT_HAL_DEBUG TRACE
#else
#define BT_HAL_DEBUG TRACE_DUMMY
#endif /* __BT_HAL_DEBUG__ */

#define HCI_DUMP_DATA_MAX_LEN              (18)

#define HCI_DBG_TRACE_WARNING_EVT_CODE     (0x01)

/* HCI H4 message type definitions */
#define H4_TYPE_COMMAND                    (1)
#define H4_TYPE_ACL_DATA                   (2)
#define H4_TYPE_SCO_DATA                   (3)
#define H4_TYPE_EVENT                      (4)
#define HCI_VENDOR_PKT                     (0xFF)
#define HCI_EV_VENDOR_EVENT                (0xFF)

#define CFG_SYNC_CONFIG_MAX_BUFFER         (0) /* (e)sco use Packet size */
#define CFG_SYNC_CONFIG_CVSD_BYPASS        (0) /* use pcm over hci */

#define INTERSYS_RX_QUEUE_BUF_MAX          (1024 * 4)
#define INTERSYS_TX_QUEUE_BUF_MAX          ((1024 + 2) * 4)
#define H5_RX_BUF_MAX                      (INTERSYS_RX_QUEUE_BUF_MAX)
#define MAX_BT_PACKET_LEN                  (1024)
// 672 for 2M 980 3M
#define INTERSYS_RX_WATER_LEVEL            (980)

#define HCI_TO_BTH_STACK_SIZE              (1024 * 2)
#define HCI_TO_BTC_STACK_SIZE              (1024 * 2)
#define INTERSYS_TX_BUF_MAX                (1024 + 256)
#define HCI_TX_BUF_MAX                     (1024)
#define HCI_RX_BUF_MAX                     (1024)

#define HCI_VENDOR_PKT_MIN_LEN             (6)

#define BT_CHANNEL_MHZ_MIN                 (2402)
#define BT_CHANNEL_MHZ_MAX                 (2480)
#define SYNC_TRANIN_CHANNELS               (3)
#define BT_CHANNEL_NUM                     (79)
#define BT_CHANNEL_MIN                     (20)

#define INTERSYS_TX_WAIT_TIMEMOUT_MS       (5000)
#define INTERSYS_TX_TIMEOUT_DUMP_DELAY_MS  (5000)

enum BD_ADDR_T {
    BT_ADDR = 0,
    LE_ADDR = 1
};

typedef enum {
    voice_path_btpcm = 0,
    voice_path_vohci = 1
} VOICE_PATH_T;

typedef struct {
    uint32_t freq_start;
    uint32_t freq_end;
} BAD_CH_CLASS_T;

static bool intersys_rx_stop = false;
static uint8_t intersys_rx_queue_buf[INTERSYS_RX_QUEUE_BUF_MAX];
static CQueue intersys_rx_queue;
static uint8_t intersys_tx_queue_buf[INTERSYS_TX_QUEUE_BUF_MAX];
static CQueue intersys_tx_queue;
static uint8_t h5_rx_queue_buf[INTERSYS_TX_QUEUE_BUF_MAX];
static CQueue h5_rx_queue;
/* hci send lock thread id */
static osSemaphoreId bt_tx_wait_sem = NULL;
osSemaphoreDef(bt_tx_wait);
static osSemaphoreId bt_intersys_rx_wait_sem = NULL;
osSemaphoreDef(bt_intersys_rx_wait);
static osSemaphoreId rx_from_host_wait_sem = NULL;
osSemaphoreDef(rx_from_host_wait_sem);

osThreadId hci_send_to_host_thread_id;
osThreadId hci_send_to_btc_thread_id;
void hci_send_to_host_thread(const void *argument);
void hci_send_to_btc_thread(const void *argument);
osThreadDef(hci_send_to_host_thread, osPriorityHigh, 1, HCI_TO_BTH_STACK_SIZE, "hci_send_to_host_thread");
osThreadDef(hci_send_to_btc_thread, osPriorityHigh, 1, HCI_TO_BTC_STACK_SIZE, "hci_send_to_btc_thread");

static uint8_t hci_intersys_tx_buf[INTERSYS_TX_BUF_MAX];
static uint8_t hci_tx_buf[HCI_TX_BUF_MAX];
POSSIBLY_UNUSED static uint8_t hci_rx_buf[HCI_RX_BUF_MAX];
static uint8_t vendor_cmd_buf_header[HCI_VENDOR_PKT_MIN_LEN];
POSSIBLY_UNUSED static uint8_t hci_need_start_rx = false;
static bthci_io_t hci_io_t = {0};
static bool hci_h5_enable_flag = false;
static bool hci_enabled = false;
static APP_WIFI_BT_TS_E bt_state = BWIFI_BT_STATUS_SHUTDOWN;
static VOICE_PATH_T g_voice_path = voice_path_btpcm;
static BAD_CH_CLASS_T bad_chnl_freq;
static bool need_disc_acl_before_hci_reset = false;
static bool init_hci_reset_complete = false;

#ifdef WIFI_BT_COEX_SERVICE
extern void wifi_bt_coex_hci_send_bt_stat(uint32_t bt_stat);
#else
extern void mcu_send_bt_status_ind(uint32_t bt_status);
#endif

void hci_bt_state_set(APP_WIFI_BT_TS_E new_state)
{
    TRACE(0, "%s, state:0x%08x", __FUNCTION__, new_state);
    if (bt_state == new_state) {
        return;
    }
#if 0
    uint8_t conn_state = GET_BITFIELD(new_state, BT_REQUEST_STATUS);
    uint8_t scan_state = GET_BITFIELD(new_state, BT_REQUEST_SCAN);
    uint8_t audio_state = GET_BITFIELD(new_state, BT_REQUEST_AUDIO);
    uint8_t inq_state = GET_BITFIELD(new_state, BT_REQUEST_INQ);
    uint8_t lescan_state = GET_BITFIELD(new_state, BT_REQUEST_LE_SCAN);
    uint8_t leadv_state = GET_BITFIELD(new_state, BT_REQUEST_LE_ADV);
    uint8_t leconn_state = GET_BITFIELD(new_state, BT_REQUEST_LE_STATUS);

    TRACE(0, "state:conn:%d scan:%d audio:%d inq:%d", conn_state, scan_state, audio_state, inq_state);
    TRACE(0, "le_state:scan:%d adv:%d conn:%d", lescan_state, leadv_state, leconn_state);
#endif
    bt_state = new_state;
#ifndef BT_RF_TEST_MODULE
#ifdef WIFI_BT_COEX_SERVICE
    wifi_bt_coex_hci_send_bt_stat(new_state);
#else
    mcu_send_bt_status_ind(new_state);
#endif
#endif
}

APP_WIFI_BT_TS_E hci_bt_state_get()
{
    return bt_state;
}

static void bthci_set_afh_host_channel_classification(uint8_t *ch_map)
{
    int res;
    uint32_t lock;
    uint8_t cmd_buff[] = {0x01, 0x3f, 0x0c, 0x0a, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

    TRACE(0, "bthci_set_afh_host_channel_classification");
    DUMP8("%02X", ch_map, 10);

    memcpy(&cmd_buff[4], ch_map, 10);
    lock = int_lock();
    res = EnCQueue(&intersys_tx_queue, cmd_buff, sizeof(cmd_buff));
    int_unlock(lock);
    if (!res) {
        hci_cmd_filter_add(0x0c3f, 0x0e);
        osSemaphoreRelease(rx_from_host_wait_sem);
    } else {
        TRACE(0, "enqueue channel freq config fail");
    }
}

void hci_bt_set_bad_channel_classification(uint32_t freq_start, uint32_t freq_end)
{
    uint32_t i;
    uint32_t ch_start, ch_end, pos, shift;
    uint8_t ch_map[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

    TRACE(0, "bad channel. freq:%u-%u", freq_start, freq_end);

    if ((bad_chnl_freq.freq_start == freq_start) && (bad_chnl_freq.freq_end == freq_end)) {
        return;
    } else {
        bad_chnl_freq.freq_start = freq_start;
        bad_chnl_freq.freq_end = freq_end;
    }

    if (hci_enabled == false) {
        return;
    }

    if (freq_end  > BT_CHANNEL_MHZ_MAX) {
        freq_end = BT_CHANNEL_MHZ_MAX;
    }
    if (freq_start < BT_CHANNEL_MHZ_MIN) {
        freq_start = BT_CHANNEL_MHZ_MIN;
    }
    if (freq_start <= freq_end) {
        if ((freq_end - freq_start + 1) > (BT_CHANNEL_NUM - BT_CHANNEL_MIN - SYNC_TRANIN_CHANNELS)) {
            bthci_set_afh_host_channel_classification(ch_map);
            return;
        }

        ch_start = freq_start - BT_CHANNEL_MHZ_MIN;
        ch_end = freq_end - BT_CHANNEL_MHZ_MIN;
        for (i = ch_start; i <= ch_end; i++) {
            pos = i / 8;
            shift = i % 8;
            ch_map[pos] &= ~(1 << shift);
        }
    }
    bthci_set_afh_host_channel_classification(ch_map);

}

void hci_register_io(bthci_io_t *io)
{
    if (io) {
        hci_io_t.io_init = io->io_init;
        hci_io_t.io_open = io->io_open;
        hci_io_t.io_close = io->io_close;
        hci_io_t.rx_from_host = io->rx_from_host;
        hci_io_t.send_to_host = io->send_to_host;
        hci_io_t.send_done = io->send_done;
    }
}

void hci_set_h5_enable(bool enable)
{
    hci_h5_enable_flag = enable;
}

void hci_reset_force_disc_active_link(uint16_t handle)
{
    TRACE(0, "force_disc_active_link:%04x", handle);

    uint8_t exit_sniff[] = {0x01, 0x04, 0x08, 0x02, 0xff, 0xff};
    exit_sniff[4] = handle & 0xFF;
    exit_sniff[5] = (handle>> 8) & 0xFF;
    bthci_save_data_to_btc_queue(exit_sniff, sizeof(exit_sniff));

    uint8_t disc_acl[] = {0x01, 0x06, 0x04, 0x03, 0xff, 0xff, 0x13};
    disc_acl[4] = handle & 0xFF;
    disc_acl[5] = (handle>> 8) & 0xFF;
    bthci_save_data_to_btc_queue(disc_acl, sizeof(disc_acl));

    need_disc_acl_before_hci_reset = true;
}

POSSIBLY_UNUSED static void bthci_sleep_config(bool sleep_en)
{
    int res;
    uint32_t lock;
    uint8_t  sleep_param[] = {
        0x01, 0x77, 0xfc, 8,
        0,    // sleep_en;
        1,    // exwakeup_en;
        0xd0,0x7,    //  lpo_calib_interval;   lpo calibration interval
        0x32,0,0,0,    // lpo_calib_time;  lpo count lpc times
    };

    sleep_param[4] = sleep_en;

    lock = int_lock();
    res = EnCQueue(&intersys_tx_queue, sleep_param, sizeof(sleep_param));
    int_unlock(lock);
    if (!res) {
        hci_cmd_filter_add(0xfc77, 0x0e);
        osSemaphoreRelease(rx_from_host_wait_sem);
    } else {
        TRACE(0, "enqueue sleep config fail");
    }
}

static void bthci_pcm_vohci_config(void)
{
    int res;
    unsigned char data[8] = {0x01, 0x8f, 0xfc, 0x04, 0, 0, 0, 0};
    uint32_t lock = 0;

    TRACE(0, "send vohci hci cmd");

    lock = int_lock();
    res = EnCQueue(&intersys_tx_queue, (unsigned char *)data, 8);
    int_unlock(lock);
    if (!res) {
        hci_cmd_filter_add(0xfc8f, 0x0e);
        osSemaphoreRelease(rx_from_host_wait_sem);
    } else {
        TRACE(0, "enqueue vohci cmd fail");
    }
}

static void bthci_set_bt_addr(enum BD_ADDR_T type, uint8_t *addr)
{
    int res;
    unsigned char data[11] = {0x01, 0x72, 0xfc, 0x07, 0, 0, 0, 0, 0, 0, 0};
    uint32_t lock = 0;

    if (addr == NULL) {
        return;
    }
    TRACE(0, "send set %s addr hci cmd", type ? "LE" : "BT");
    DUMP8("%02x ", addr, 6);
    data[4] = type;

    for (int i = 0; i < 6; i++) {
        data[5 + i] = addr[5 - i];
    }

    lock = int_lock();
    res = EnCQueue(&intersys_tx_queue, (unsigned char *)data, sizeof(data));
    int_unlock(lock);
    if (!res) {
        hci_cmd_filter_add(0xfc72, 0x0e);
        osSemaphoreRelease(rx_from_host_wait_sem);
    } else {
        TRACE(0, "enqueue set %s addr hci cmd", type ? "BT" : "LE");
    }
}

static void bthci_config_addr(void)
{
    uint8_t* addr;

    addr = bthci_factory_get_bt_address();
    /* bt addr and le addr should be the same to compatible host stack of linux/windows */
    if (addr) {
        bthci_set_bt_addr(BT_ADDR, addr);
        bthci_set_bt_addr(LE_ADDR, addr);
    }
}

static POSSIBLY_UNUSED void bthci_config_voice_setting(void)
{
    int res;
    unsigned char data[6] = {0x01, 0x26, 0x0c, 0x02, 0x60, 00};
    uint32_t lock = 0;

    TRACE(0, "send vocset hci cmd");

    lock = int_lock();
    res = EnCQueue(&intersys_tx_queue, (unsigned char *)data, 6);
    int_unlock(lock);
    if (!res) {
        hci_cmd_filter_add(0x0c26, 0x0e);
        osSemaphoreRelease(rx_from_host_wait_sem);
    } else {
        TRACE(0, "enqueue vocset cmd fail");
    }
}

static void wait_init_hci_reset_complete(void)
{
    int count = 0;

    while (!init_hci_reset_complete) {
        osDelay(50);
        count++;
        if (count > 20) {
            TRACE(0, "wait hci reset timeout");
            break;
        }
    }
}

static unsigned int hci_intersys_rx(const unsigned char *data, unsigned int len)
{
    uint16_t packet_len;
    int nRet = 0;
    uint32_t lock;
    POSSIBLY_UNUSED uint8_t hci_cmd_buf[16];
    static uint16_t conn_handle = 0x00;
    if ((data[0] == H4_TYPE_EVENT) && (data[1] == HCI_EV_VENDOR_EVENT)) {
        if (data[3] == HCI_DBG_TRACE_WARNING_EVT_CODE) {
            hal_trace_output(&data[4], len - 4);
            return len;
        } else {
#ifdef INTERSYS_RAW_DATA_ONLY
            BT_HCI_TRACE(0, "[RX]:");
            BTHCI_DUMP("%02x ", data, len);
#endif
            return len;
        }
    }

#ifdef INTERSYS_RAW_DATA_ONLY
    {
        BT_HCI_TRACE(0, "[intersys rx]:");
        BTHCI_DUMP("%02x ", data, len > HCI_DUMP_DATA_MAX_LEN ? HCI_DUMP_DATA_MAX_LEN : len);
    }
#endif

    if((data[0] == 0x04) && (data[1] == 0x18)){ // linkkey notification
        TRACE(3, "rx linkkey:");
        DUMP8("%02x ", &data[9], 16);
    }

    if ((data[0] == 0x04) && (data[1] == 0x0e)) {
        if ((data[4] == 0x03) && (data[5] == 0x0c)) {
            // sleep config must be sent after receiving hci event of hci_reset
            bthci_sleep_config(true);
            hci_bt_set_bad_channel_classification(bad_chnl_freq.freq_start, bad_chnl_freq.freq_end);
            //  voice path cmd is sent by host(bluez), reset to btpcm after hci reset is sent.
            if (g_voice_path == voice_path_vohci) {
                bthci_pcm_vohci_config();
            }
            bthci_config_addr();
            bthci_config_voice_setting();
            /* complete state of insert hci reset */
            if (!init_hci_reset_complete) {
                init_hci_reset_complete = true;
            }
        }
    }

    lock = int_lock();
    packet_len = len;
    if ((data[0] == 0x04) && (data[1] == 0x13)) {
        nRet = EnCQueueFront(&intersys_rx_queue, (uint8_t *)data, len);
        if (!nRet) {
            nRet = EnCQueueFront(&intersys_rx_queue, (uint8_t*)&packet_len, sizeof(packet_len));
            if (nRet) {
                DeCQueue(&intersys_rx_queue, NULL, len);
            }
        }
    } else {
        nRet = EnCQueue(&intersys_rx_queue, (uint8_t*)&packet_len, sizeof(packet_len));
        if (!nRet) {
            nRet = EnCQueue(&intersys_rx_queue, (uint8_t *)data, len);
            if (nRet) {
                DeCQueue(&intersys_rx_queue, NULL, sizeof(packet_len));
            }
        }
    }

    int_unlock(lock);

    if (AvailableOfCQueue(&intersys_rx_queue) < INTERSYS_RX_WATER_LEVEL) {
        intersys_rx_stop = true;
        hal_intersys_stop_recv(HAL_INTERSYS_ID_0);
        BT_HCI_TRACE(0, "stop intersys");
    }

    if ((data[0] == 0x04) && (data[1] == 0x10)) {
        bt_drv_reg_op_crash_dump();
    }

    // event
    if (data[0] == 0x04) {
        if (data[1] == 0x0e) {
            if ((data[4] == 0x03) && (data[5] == 0x0c)) {
                // set inquiry scan activity
                bt_drv_reg_op_set_inquiry_scan_activity();
            }
        } else if ((data[1] == 0x2c) && (data[3] == 0x00)) {  // Synchronous Connection Complete event and status is succ
            if (g_voice_path == voice_path_btpcm) {
                bt_drv_reg_op_pcm_set_stereo_normal_8k16bit();
                bt_drv_reg_op_set_btpcm_trig_flag(1); // new add
                hal_iomux_set_bt_pcm();
                TRACE(0, "set pcm");
            } else {
                // btdrv_reg_voice_bits_wide_cvsd_codec_config();
                TRACE(0, "set vohci");
            }
        } else if ((data[1] == 0x03) && (data[3] == 0x00)) { //connection complete
            conn_handle = data[4] | ((uint16_t)data[5] << 8);
        }
        else if ((g_voice_path == voice_path_btpcm) && (data[1] == 0x0b) && (data[3] == 0x00)) { // read remote support features complete and success
            uint8_t link_policy_setting[] = {0x01, 0x0d, 0x08, 0x04, 0x80, 0x00, 0x04, 0x00};
            link_policy_setting[4] = conn_handle & 0xff;
            link_policy_setting[5] = (conn_handle >> 8) & 0xff;
            hci_cmd_filter_add(0x080d, 0x0e);
            lock = int_lock();
            EnCQueue(&intersys_tx_queue, link_policy_setting, sizeof(link_policy_setting));
            int_unlock(lock);
            osSemaphoreRelease(rx_from_host_wait_sem);
        }
    }// event

    osSemaphoreRelease(bt_intersys_rx_wait_sem);
    return len;
}

void bthci_send_to_host(uint8_t *data, uint16_t length)
{
    if (hci_io_t.send_to_host) {
        BT_HCI_TRACE(1, "TX:");
        BTHCI_DUMP(" %02x", data, length > 32 ? 32 : length);
        hci_io_t.send_to_host(data, length);
    }
}

void hci_send_to_host_thread(const void *argument)
{
    while (1) {
        uint16_t q_len = 0, pkt_len = 0;
        uint32_t lock = 0;

        osSemaphoreAcquire(bt_intersys_rx_wait_sem, osWaitForever);
        while (1) {
            uint16_t frame_len = 0;
            lock = int_lock();
            q_len = LengthOfCQueue(&intersys_rx_queue);
            if (q_len <= 2) {
                int_unlock(lock);
                break;
            }

            PeekCQueueToBuf(&intersys_rx_queue, (CQItemType *)&frame_len, sizeof(frame_len));
            if (frame_len > sizeof(hci_tx_buf)) {
                int_unlock(lock);
                TRACE(0, "Error, frame len:%u", frame_len);
                break;
            }
            if (frame_len + sizeof(frame_len) > q_len) {
                int_unlock(lock);
                TRACE(0, "Error, frame len:%u, rx qlen:%u", frame_len, q_len);
                break;
            }
            DeCQueue(&intersys_rx_queue, 0, sizeof(frame_len));
            DeCQueue(&intersys_rx_queue, hci_tx_buf, frame_len);
            pkt_len = frame_len;
            int_unlock(lock);

            bthci_state_record_rx_handler(hci_tx_buf, pkt_len);
            bthci_lpm_rx_handler();
#ifdef UTILS_ESHELL_EN
            eshell_btrf_cmd_event_parse(hci_tx_buf, pkt_len);
#endif
            if (!hci_cmd_remove_filter_event(hci_tx_buf, pkt_len)) {
                /* do not send to host if event is genernate by internal hci cmd. */
                break;
            }
            // print factory mode event
            bthci_print_factory_event(hci_tx_buf, pkt_len);
            if ((need_disc_acl_before_hci_reset) &&
                ((hci_tx_buf[0] == 0x04) && (hci_tx_buf[1] == 0x05))) {
                if (bthci_get_active_acl_handle() == 0xFFFF) {
                    need_disc_acl_before_hci_reset = false;
                }
                uint8_t hci_reset[] = {0x01, 0x03, 0x0c, 0x00};
                bthci_save_data_to_btc_queue(hci_reset, sizeof(hci_reset));
            }

            if (hci_h5_enable_flag) {
                h5_transmit_data_to_host(hci_tx_buf, pkt_len);
            } else if (bthci_ble_nosig_is_start()) {
                ble_test_uart_send_to_cmw(hci_tx_buf, pkt_len);
            } else {
                if (hci_io_t.send_to_host) {
                    hci_io_t.send_to_host(hci_tx_buf, pkt_len);
                }
            }
        }
        if (intersys_rx_stop) {
            if (AvailableOfCQueue(&intersys_rx_queue) >= INTERSYS_RX_WATER_LEVEL) {
                intersys_rx_stop = false;
                hal_intersys_start_recv(HAL_INTERSYS_ID_0);
                BT_HCI_TRACE(0, "start intersys again");
            }
        }
    }
}

void bthci_save_data_to_bth_queue(uint8_t* buf, uint16_t len)
{
    int ret;
    uint32_t lock = 0;
    lock = int_lock();

    ret = EnCQueue(&intersys_rx_queue, buf, len);
    if (!ret) {
        osSemaphoreRelease(bt_intersys_rx_wait_sem);
    } else {
        TRACE(0, "save_data_to_bth_queue fail");
    }
    int_unlock(lock);

    // print factory mode event
    bthci_print_factory_event(buf, len);
}

void bthci_save_data_to_btc_queue(uint8_t *data, uint16_t length)
{
    uint32_t lock = 0;
    int ret;

    BT_HCI_TRACE(1, "rx from host:%d", length);
    BTHCI_DUMP(" %02x", data, length > HCI_DUMP_DATA_MAX_LEN ? HCI_DUMP_DATA_MAX_LEN : length);
    if (length > 32) {
        BTHCI_DUMP(" %02x", data + length - 5, 5);
    }
    if (length > 0) {
        lock = int_lock();
        if (hci_h5_enable_flag) {
            EnCQueue(&h5_rx_queue, data, length);
        } else {
            ret = EnCQueue(&intersys_tx_queue, data, length);
            if(ret) {
                TRACE(0, "save_data_to_btc_queue failed");
            }
        }
        int_unlock(lock);
        osSemaphoreRelease(rx_from_host_wait_sem);
    }
}

uint32_t bthci_btc_queue_available_len(void)
{
    int len = 0;
    uint32_t lock = int_lock();
    if (hci_h5_enable_flag) {
        len = AvailableOfCQueue(&h5_rx_queue);
    } else {
        len = AvailableOfCQueue(&intersys_tx_queue);
    }
    int_unlock(lock);
    return len;
}

void bthci_save_data_to_btc_tx_queue(uint8_t *data, uint16_t length)
{
    uint32_t lock = int_lock();
    EnCQueue(&intersys_tx_queue, data, length);
    int_unlock(lock);
}

void hci_send_to_btc_thread(const void *argument)
{
    int ret = 0;
    uint8_t * hci_tx_buffer = NULL, head_length = 0;
    uint16_t frame_len = 0;
    uint32_t frame_start_time = 0;
    bool frame_pending = false;
    POSSIBLY_UNUSED uint16_t tx_free_num = 0;
    uint32_t lock = 0;

    if(hci_io_t.rx_from_host){
        hci_io_t.rx_from_host(NULL, 0);
    }

    while (1) {
        head_length = 0;
        frame_len = 0;
        hci_tx_buffer = hci_intersys_tx_buf;

        // wait data received
        osSemaphoreAcquire(rx_from_host_wait_sem, osWaitForever);
        if (hci_h5_enable_flag) {
            while (1) {
                int space_len = 0;
                lock = int_lock();
                space_len = AvailableOfCQueue(&intersys_tx_queue);
                if (space_len >= MAX_BT_PACKET_LEN) {
                    space_len = LengthOfCQueue(&h5_rx_queue);
                    if (space_len > 0) {
                        space_len = (space_len > MAX_BT_PACKET_LEN) ? MAX_BT_PACKET_LEN : space_len;
                        PeekCQueueToBuf(&h5_rx_queue, (CQItemType *)hci_intersys_tx_buf, space_len);
                        DeCQueue(&h5_rx_queue, NULL, space_len);
                        int_unlock(lock);
                        bes_h5_recv(hci_intersys_tx_buf, space_len);
                    } else {
                        int_unlock(lock);
                        break;
                    }
                } else {
                    int_unlock(lock);
                    break;
                }
            }
        }

        // BT_HCI_TRACE(0, "tx qLen:%d", LengthOfCQueue(&intersys_tx_queue));

        while (1) {
            lock = int_lock();
            if (LengthOfCQueue(&intersys_tx_queue) >= 4) {
                PeekCQueueToBuf(&intersys_tx_queue, (CQItemType *)hci_tx_buffer, 4);

                if ( (hci_tx_buffer[0] == H4_TYPE_COMMAND) && ((hci_tx_buffer[1] != 0XFF) || (hci_tx_buffer[2] != 0XFF)) ) {
                    head_length = 4;
                    frame_len = hci_tx_buffer[3] + head_length;
                    if (!frame_pending) {
                        frame_pending = true;
                        frame_start_time = hal_sys_timer_get();
                    }
                } else if (hci_tx_buffer[0] == H4_TYPE_ACL_DATA) {
                    head_length = 5;
                    if (LengthOfCQueue(&intersys_tx_queue) >= head_length) {
                        PeekCQueueToBuf(&intersys_tx_queue, (CQItemType *)(hci_tx_buffer), head_length);
                    } else {
                        int_unlock(lock);
                        break;
                    }
                    frame_len = (hci_tx_buffer[3] | (hci_tx_buffer[4] << 8)) + head_length;
                    if (!frame_pending) {
                        frame_pending = true;
                        frame_start_time = hal_sys_timer_get();
                    }
                } else if (hci_tx_buffer[0] == H4_TYPE_SCO_DATA) {
                    head_length = 4;
                    frame_len = hci_tx_buffer[3] + head_length;
                    if (!frame_pending) {
                        frame_pending = true;
                        frame_start_time = hal_sys_timer_get();
                    }
                } else if ((hci_tx_buffer[0] == H4_TYPE_COMMAND) && (hci_tx_buffer[1] == 0XFF) && (hci_tx_buffer[2] == 0XFF)) {
                    head_length = 4;
                    if (LengthOfCQueue(&intersys_tx_queue) < HCI_VENDOR_PKT_MIN_LEN + 3) {
                        int_unlock(lock);
                        break;
                    }
                    frame_len = hci_tx_buffer[3];
                    if (!frame_pending) {
                        frame_pending = true;
                        frame_start_time = hal_sys_timer_get();
                    }
                    if (LengthOfCQueue(&intersys_tx_queue) >= frame_len + head_length) {
                        DeCQueue(&intersys_tx_queue, (CQItemType *)(vendor_cmd_buf_header), head_length + 1);
                        frame_len -= 1;
                        BT_HCI_TRACE(1, "HCI_VENDOR_CMD_PKT:0x%02x, qlen:%d flen:%d", vendor_cmd_buf_header[4],
                                    LengthOfCQueue(&intersys_tx_queue), frame_len);
                        ASSERT(LengthOfCQueue(&intersys_tx_queue) < sizeof(hci_intersys_tx_buf),
                                    "HCI_VENDOR_CMD_PKT len too long:%d", LengthOfCQueue(&intersys_tx_queue));
                        PeekCQueueToBuf(&intersys_tx_queue, (CQItemType *)(hci_intersys_tx_buf), frame_len);
                        bthci_vendor_frame_process(vendor_cmd_buf_header[4], hci_intersys_tx_buf, &frame_len);
                        if (frame_len == 0) {
#if (defined(BTHCI_IO_USB)||defined(BTHCI_IO_USB_WIN)) && defined(BT_RF_TEST_MODULE)
                            uint8_t vendor_id = vendor_cmd_buf_header[1];
#endif
                            ResetCQueue(&intersys_tx_queue);
                            int_unlock(lock);
#if (defined(BTHCI_IO_USB)||defined(BTHCI_IO_USB_WIN)) && defined(BT_RF_TEST_MODULE)
                            if (vendor_id == bt_reboot_mcu) {
                                TRACE(0, "SYSTEM RESET");
                                osDelay(100);
                                hal_usb_close();
                                hal_cmu_sys_reboot();
                            }
#endif
                            break;
                        }
                    } else {
                        int_unlock(lock);
                        break;
                    }
                } else if (hci_tx_buffer[0] == HCI_VENDOR_PKT) {
                    head_length = 2;
                    if (LengthOfCQueue(&intersys_tx_queue) < HCI_VENDOR_PKT_MIN_LEN) {
                        int_unlock(lock);
                        break;
                    }

                    PeekCQueueToBuf(&intersys_tx_queue, (CQItemType *)(vendor_cmd_buf_header), HCI_VENDOR_PKT_MIN_LEN);
                    frame_len = hci_get_vendor_cmd_frame_len(vendor_cmd_buf_header, HCI_VENDOR_PKT_MIN_LEN);
                    if (!frame_pending) {
                        frame_pending = true;
                        frame_start_time = hal_sys_timer_get();
                    }
                    if (LengthOfCQueue(&intersys_tx_queue) >= (head_length + frame_len)) {
                        DeCQueue(&intersys_tx_queue, (CQItemType *)(vendor_cmd_buf_header), head_length);
                        BT_HCI_TRACE(1, "HCI_VENDOR_PKT:0x%02x, qlen:%d flen:%d", vendor_cmd_buf_header[1],
                                     LengthOfCQueue(&intersys_tx_queue), frame_len);

                        ASSERT(LengthOfCQueue(&intersys_tx_queue) < sizeof(hci_intersys_tx_buf),
                               "HCI_VENDOR_PKT len too long:%d", LengthOfCQueue(&intersys_tx_queue) + 2);

                        PeekCQueueToBuf(&intersys_tx_queue, (CQItemType *)(hci_intersys_tx_buf), frame_len);

                        bthci_vendor_frame_process(vendor_cmd_buf_header[1], hci_intersys_tx_buf, &frame_len);
                        if (frame_len == 0) {
#if (defined(BTHCI_IO_USB)||defined(BTHCI_IO_USB_WIN)) && defined(BT_RF_TEST_MODULE)
                            uint8_t vendor_id = vendor_cmd_buf_header[1];
#endif
                            ResetCQueue(&intersys_tx_queue);
                            int_unlock(lock);
#if (defined(BTHCI_IO_USB)||defined(BTHCI_IO_USB_WIN)) && defined(BT_RF_TEST_MODULE)
                            if (vendor_id == bt_reboot_mcu) {
                                TRACE(0, "SYSTEM RESET");
                                osDelay(100);
                                hal_usb_close();
                                hal_cmu_sys_reboot();
                            }
#endif
                            break;
                        }
                    } else {
                        int_unlock(lock);
                        break;
                    }
                } else {
                    uint32_t print_length = (LengthOfCQueue(&intersys_tx_queue) > sizeof(hci_intersys_tx_buf))
                                                ? sizeof(hci_intersys_tx_buf)
                                                : LengthOfCQueue(&intersys_tx_queue);
                    PeekCQueueToBuf(&intersys_tx_queue, (CQItemType *)(hci_intersys_tx_buf), print_length);
                    BTHCI_DUMP(" %02x", hci_intersys_tx_buf, print_length);
#if 1
                    TRACE(0, "Invalid packet type:%02x. queue len:%d", hci_tx_buffer[0],
                                 LengthOfCQueue(&intersys_tx_queue));
                    ResetCQueue(&intersys_tx_queue);
                    int_unlock(lock);
                    continue;
#else
                    uint32_t print_length = (LengthOfCQueue(&intersys_tx_queue) > sizeof(hci_intersys_tx_buf))
                                                ? sizeof(hci_intersys_tx_buf)
                                                : LengthOfCQueue(&intersys_tx_queue);
                    PeekCQueueToBuf(&intersys_tx_queue, (CQItemType *)(hci_intersys_tx_buf), print_length);
                    int_unlock(lock);
                    ASSERT(0, "Invalid packet type:%02x", hci_tx_buffer[0]);
#endif
                }

                ASSERT((frame_len < sizeof(hci_intersys_tx_buf)), "tx length invalid:%d", frame_len);

                if (LengthOfCQueue(&intersys_tx_queue) >= frame_len) {
                    DeCQueue(&intersys_tx_queue, (CQItemType *)hci_tx_buffer, frame_len);
                    frame_pending = false;
                } else {
                    // wait more data from host
                    if (TICKS_TO_MS(hal_sys_timer_get() - frame_start_time) > 500) {
                        TRACE(0, "warning: frame timeout, drop it");
                        ResetCQueue(&intersys_tx_queue);
                        frame_pending = false;
                    }
                    int_unlock(lock);
                    break;
                }
                int_unlock(lock);

                if (hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x5b && hci_tx_buffer[2] == 0xfd) {
                    TRACE(0, "host wait cmd rsp time out");
                }

#ifdef BTHCI_IO_USB_WIN
                /* voice setting must be 0x43 */
                if (frame_len >= 4 && frame_len < 36 && hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x28 && hci_tx_buffer[2] == 0x04) {
                    uint16_t voice_setting = hci_tx_buffer[16] | ((uint16_t)hci_tx_buffer[17] << 8);
                    if (voice_setting & 0x03) {
                        TRACE(0, "SETUP_ESCO:voice_setting:%04x", voice_setting);
                        hci_tx_buffer[16] = 0x43;
                    }
                }
#endif

#ifdef INTERSYS_RAW_DATA_ONLY
                // if(hci_intersys_tx_buf[0] == 0x01)
                BT_HCI_TRACE(0, "send to btc:%d", frame_len);
                BTHCI_DUMP("%02x ", hci_tx_buffer, frame_len > HCI_DUMP_DATA_MAX_LEN ? HCI_DUMP_DATA_MAX_LEN : frame_len);
#endif
                if (frame_len == 4 && hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x3b && hci_tx_buffer[2] == 0x20 && hci_tx_buffer[3] == 0x0) {
                    TRACE(0, "HCI LE Read Number of Support Advertising");
                    uint16_t packet_len = 8;
                    uint8_t data[8] = {0x04, 0x0e, 0x05, 0x05, 0x3b, 0x20, 0x00, 0x07};
                    lock = int_lock();
                    ret = EnCQueue(&intersys_rx_queue, (uint8_t*)&packet_len, sizeof(packet_len));
                    if (!ret) {
                        ret = EnCQueue(&intersys_rx_queue, (uint8_t *)data, packet_len);
                        if (ret) {
                            DeCQueue(&intersys_rx_queue, NULL, sizeof(packet_len));
                        }
                    }
                    int_unlock(lock);
                    osSemaphoreRelease(bt_intersys_rx_wait_sem);
                    continue;
                }

                if (frame_len >= 4 && frame_len < 36 && hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x08 && hci_tx_buffer[2] == 0x20) {
                    uint8_t i;
                    uint8_t len = hci_tx_buffer[3];
                    TRACE(0, "HCI LE Set Advertising Data len:%u", len);
                    for (i = len + 4; i < 36; ++i)
                        hci_tx_buffer[i] = 0;
                    hci_tx_buffer[3] = 0x20;
                    frame_len = 36;
                }
                if (frame_len >= 4 && frame_len < 36 && hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x09 && hci_tx_buffer[2] == 0x20) {
                    uint8_t i;
                    uint8_t len = hci_tx_buffer[3];
                    TRACE(0, "HCI LE Set Scan Response Data:%u", len);
                    for (i = len + 4; i < 36; ++i)
                        hci_tx_buffer[i] = 0;
                    hci_tx_buffer[3] = 0x20;
                    frame_len = 36;
                }

                /*if bthci closed, should not send data to btc */
                if (!hci_enabled) {
                    continue;
                }

                if (frame_len == 4 && hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x03 && hci_tx_buffer[2] == 0x0c) {
                    uint16_t acl_handle = bthci_get_active_acl_handle();
                    if (acl_handle != 0xFFFF) {
                        hci_reset_force_disc_active_link(acl_handle);
                        continue;
                    }
                }
                bthci_state_record_tx_handler(hci_tx_buffer, frame_len);
                bthci_lpm_tx_handler();
                ret = hal_intersys_send(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI, hci_tx_buffer, frame_len);
                ret = osSemaphoreWait(bt_tx_wait_sem, INTERSYS_TX_WAIT_TIMEMOUT_MS);
                if (ret <= 0) {
                    bt_drv_reg_op_crash_dump();
                    osDelay(INTERSYS_TX_TIMEOUT_DUMP_DELAY_MS);
                    ASSERT(0, "%s osEventTimeout", __func__)
                } else {
                    if (hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x8f && hci_tx_buffer[2] == 0xfc) {
                        if(hci_tx_buffer[4] == 0x11){
                            g_voice_path = voice_path_btpcm;
                        }else{
                            g_voice_path = voice_path_vohci;
                        }
                        TRACE(0, "%s set voice path g_voice_path =%d", __func__, g_voice_path);
                    }
                    if(hci_tx_buffer[0] == 0x01 && hci_tx_buffer[1] == 0x0b && hci_tx_buffer[2] == 0x04){ // linkkey req reply
                        TRACE(3, "tx linkkey:");
                        DUMP8("%02x ", &hci_tx_buffer[10], 16);
                    }
                }
            } else {
                int_unlock(lock);
                break;
            }
        }

        if(hci_io_t.rx_from_host){
            hci_io_t.rx_from_host(NULL, 0);
        }
    }
    BT_HCI_TRACE(0, "hci_send_to_btc_thread finished");
}

static void hci_intersys_tx(const unsigned char *data, unsigned int len)
{
    if(bt_tx_wait_sem){
        BT_HCI_TRACE(0, "intersys tx done");
        osSemaphoreRelease(bt_tx_wait_sem);
    }
}

void hci_bt_init()
{
    BT_HCI_TRACE(0, "hci_bt_init");

    //pmu_vpa_enable(VPA_USER_BT, true);
    btdrv_start_bt();
    bt_drv_extra_config_after_init();
    // HAL_SYSFREQ_USER_BT is 32K now. SLEEP disabled by UART RX DMA
    TR_INFO(TR_MOD(MAIN), "CPU freq: %u", hal_sys_timer_calc_cpu_freq(5, 0));
}

void hci_bt_close()
{
    BT_HCI_TRACE(0, "hci_bt_close");

    btdrv_stop_bt();
    //pmu_vpa_enable(VPA_USER_BT, false);
}

bool bthci_is_enabled(void)
{
    return hci_enabled;
}

void hci_open()
{
    int ret = 0;
    bool flowctrl = false;

    TRACE(0, "hci_open");

    if (hci_enabled == true)
        return;

    need_disc_acl_before_hci_reset = false;

#ifdef BT_RF_TEST_MODULE
    hal_iomux_init_wifi_switch(false);
#endif

#ifdef UTILS_ESHELL_EN
    memset(&hci_io_t, 0 , sizeof(bthci_io_t));
#elif defined(BTHCI_IO_UART)
    bthci_uart_register_io();
#elif defined(BTHCI_IO_USB)
    g_voice_path = voice_path_vohci;
    bthci_usb_register_io();
#elif defined(BTHCI_IO_USB_WIN)
    g_voice_path = voice_path_vohci;
    bthci_win_usb_register_io();
#endif
    ble_test_env_init();

    hci_bt_init();

    bthci_state_record_init();
    bthci_lpm_init();
    hci_cmd_filter_init();

#ifdef USE_CALIB_DATA
#ifdef USE_CALIB_DATA_FROM_EFUSE
    bthci_config_power_cali_from_efuse();
    bthci_config_freq_calib_from_efuse();
#elif defined(USE_CALIB_DATA_FROM_FLASH)
    bthci_config_power_cali_from_flash();
    bthci_config_freq_calib_from_flash();
#elif defined(USE_CALIB_DATA_FROM_LINUX)
    bthci_config_factory_cali_from_linux();
#endif
#endif /* USE_CALIB_DATA */

    InitCQueue(&intersys_rx_queue, INTERSYS_RX_QUEUE_BUF_MAX, (uint8_t *)&intersys_rx_queue_buf);
    InitCQueue(&intersys_tx_queue, INTERSYS_TX_QUEUE_BUF_MAX, (uint8_t *)&intersys_tx_queue_buf);
    InitCQueue(&h5_rx_queue, H5_RX_BUF_MAX, (uint8_t *)&h5_rx_queue_buf);
    ret = hal_intersys_open(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI, hci_intersys_rx, hci_intersys_tx, flowctrl);
    if (ret) {
        TRACE(1, "Failed to open intersys");
        return;
    }

    if (!bt_tx_wait_sem) {
        bt_tx_wait_sem = osSemaphoreCreate(osSemaphore(bt_tx_wait), 0);
        if (bt_tx_wait_sem == NULL) {
            TRACE(0, "create bt_tx_wait_sem fail\n");
            return;
        }
    }
    /* force clear bt_tx_wait_sem */
    while (osSemaphoreGetCount(bt_tx_wait_sem)) {
        osStatus_t status = osSemaphoreAcquire(bt_tx_wait_sem, 100);
        if (status != osOK) {
            TRACE(0, "reset bt_tx_wait_sem fail,%d", status);
            break;
        }
    }

    if (!bt_intersys_rx_wait_sem) {
        bt_intersys_rx_wait_sem = osSemaphoreCreate(osSemaphore(bt_intersys_rx_wait), 0);
        if (bt_intersys_rx_wait_sem == NULL) {
            TRACE(0, "create bt_intersys_rx_wait_sem fail\n");
            return;
        }
    }

    if (!rx_from_host_wait_sem) {
        rx_from_host_wait_sem = osSemaphoreCreate(osSemaphore(rx_from_host_wait_sem), 0);
        if (rx_from_host_wait_sem == NULL) {
            TRACE(0, "create rx_from_host_wait_sem fail\n");
            return;
        }
    }

    if (hci_h5_enable_flag) {
        h5_init();
    }

    intersys_rx_stop = false;
    if (hci_send_to_host_thread_id == NULL) {
        hci_send_to_host_thread_id = osThreadCreate(osThread(hci_send_to_host_thread), NULL);
        ASSERT(hci_send_to_host_thread_id != NULL, "create host thread fail");
    }
    if (hci_send_to_btc_thread_id == NULL) {
        hci_send_to_btc_thread_id = osThreadCreate(osThread(hci_send_to_btc_thread), NULL);
        ASSERT(hci_send_to_btc_thread_id != NULL, "create btc thread fail");
    }

    if (hci_io_t.io_init) {
        hci_io_t.io_init();
    }

    hci_enabled = true;

    /* insert hci reset */
    uint8_t hci_reset[] = {0x01, 0x03, 0x0c, 0x00};
    hci_cmd_filter_add(0x0c03, 0x0e);
    bthci_save_data_to_btc_queue(hci_reset, sizeof(hci_reset));

    // bt_drv_reg_op_set_music_link(0);

    bt_state = BWIFI_BT_STATUS_SHUTDOWN;
    bthci_conn_event_notify(BWIFI_BT_STATUS_DISCONNECTED);

    hal_intersys_start_recv(HAL_INTERSYS_ID_0);

    wait_init_hci_reset_complete();

    if (hci_io_t.io_open) {
        hci_io_t.io_open();
    }

    /* need be placed last */
#if defined(BT_RF_TEST_MODULE) && defined(CONN_DEV_EVENTY_NOTIFY)
    /* used by connectivity, bt test mode set mcu ready status */
    device_event_notify_init_with_bt_only();
#endif
}

void hci_close(void)
{
    TRACE(0, "hci_close");

    if (hci_enabled == false)
         return;

    intersys_rx_stop = true;
    hal_intersys_close(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI);

    if (hci_io_t.io_close) {
        hci_io_t.io_close();
    }

    hci_bt_close();

    /* force release sema to avoid hci send timeout crash */
    osSemaphoreRelease(bt_tx_wait_sem);

    bthci_state_record_deinit();
    bthci_lpm_deinit();
    hci_cmd_filter_deinit();

    hci_enabled = false;
    init_hci_reset_complete = false;
}