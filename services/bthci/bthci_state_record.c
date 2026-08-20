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

#include <string.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_sdio_device.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
//#include "wifi_sdio_drv.h"
#include "bthci.h"
#include "bthci_state_record.h"
#include "cqueue.h"
#ifdef BTHCI_IO_USB
#include "bthci_usb_io.h"
#elif defined(BTHCI_IO_USB_WIN)
#include "bthci_usb_win_io.h"
#else
#include "bthci_uart_io.h"
#endif

#ifdef BT_COEX_SUPPORT
#include "bt_coex_manager.h"
#endif /* BT_COEX_SUPPORT */

#define BT_STAT_REC_DEBUG

#ifdef BT_STAT_REC_DEBUG
#define BT_STAT_DUMP(str, buf, cnt)          hal_trace_dump(str, sizeof(uint8_t), cnt, buf)
#define BT_STAT_TRACE(n, s, ...)             TRACE(n, s, ##__VA_ARGS__)
#else
#define BT_STAT_DUMP(str, buf, cnt)
#define BT_STAT_TRACE(n, s, ...)             TRACE_DUMMY(n, s, ##__VA_ARGS__)
#endif

#define BT_BD_ADDR_SIZE   (6)
#define CLASS_OF_DEV_SIZE (3)

#define STREAM_TO_UINT8(u8, p) \
    do {                       \
        u8 = (uint8_t)(*(p));  \
        (p) += 1;              \
    } while (0)

#define STREAM_TO_UINT16(u16, p)                                    \
    do {                                                            \
        u16 = ((uint16_t)(*(p)) + (((uint16_t)(*((p) + 1))) << 8)); \
        (p) += 2;                                                   \
    } while (0)

#define BT_INVALID_LINK_ID 0xFF
#define BT_INVALID_DEV_ID 0xFF

#define HCI_LINK_TYPE_SCO 0x00
#define HCI_LINK_TYPE_ACL 0x01
#define HCI_LINK_TYPE_ESCO 0x02

#define HCI_CMD_TYPE         0x01
#define HCI_ACL_TYPE         0x02
#define HCI_SCO_TYPE         0x03
#define HCI_EVT_TYPE         0x04
#define HCI_ISO_TYPE         0x05
#define HCI_DEBUG_TRACE_TYPE 0x06

#define HCI_INQUIRY                0x0401
#define HCI_INQUIRY_CANCEL         0x0402
#define HCI_CREATE_CONNECTION      0x0405
#define HCI_DISCONNECT             0x0406
#define HCI_LINK_KEY_REQ_REPLY     0x040B
#define HCI_LINK_KEY_REQ_NEG_REPLY 0x040C
#define HCI_SETUP_ESCO_CONNECTION  0x0428
#define HCI_RESET                  0x0C03
#define HCI_WRITE_SCAN_ENABLE      0x0C1A
#define HCI_WRITE_VOICE_SETTINGS   0x0C26

#define HCI_WRITE_ADV_ENABLE       0x200A

#define HCI_LE_SET_EXT_ADV_EN  0x2039
#define HCI_LE_SET_EXT_SCAN_EN 0x2042

#define ACL_START    0x02
#define ACL_CONTINUE 0x01

#define HCI_HANDLE_MIN     (0x80)
#define HCI_HANDLE_MAX     (0x83)
#define HCI_INVALID_HANDLE 0xFFFF
#define HCI_STATUS_OK      0x00

#define HCI_EV_INQUIRY_COMPLETE   0x01
#define HCI_EV_CONN_COMPLETE      0x03
#define HCI_EV_CONN_REQUEST       0x04
#define HCI_EV_DISCONN_COMPLETE   0x05
#define HCI_EV_MODE_CHANGE        0x14
#define HCI_EV_LINK_KEY_REQ       0x17
#define HCI_EV_LINK_KEY_NOTIFY    0x18
#define HCI_EV_SYNC_CONN_COMPLETE 0x2c

#define BOTH_SCAN_DISABLE       0
#define INQUIRY_SCAN_ENABLE     1
#define PAGE_SCAN_ENABLE        2
#define BOTH_SCAN_ENABLE        3

#define HCI_MODE_ACTIVE 0x00
#define HCI_MODE_HOLD   0x01
#define HCI_MODE_SNIFF  0x02
#define HCI_MODE_PARK   0x03

#define HCI_LE_META_EVT    0x3E
#define HCI_LE_EV_CONN_COMPLETE 0x01
#define HCI_LE_EV_ADV_REPORT    0x02
#define HCI_LE_EV_ENHANCE_CONN_COMPLETE 0x0A

#define HCI_HANDLE_MASK         0x0FFF
#define HCI_FLAG_PB_MASK        0x3000
#define HCI_FLAG_BROADCAST_MASK 0xC000

#define L2CAP_NULL_CID 0x0000
#define L2CAP_SIG_CID  0x0001

/* command code */
#define L2CAP_SIG_REJ         0x01
#define L2CAP_SIG_CONN_REQ    0x02
#define L2CAP_SIG_CONN_RSP    0x03
#define L2CAP_SIG_CFG_REQ     0x04
#define L2CAP_SIG_CFG_RSP     0x05
#define L2CAP_SIG_DISCONN_REQ 0x06
#define L2CAP_SIG_DISCONN_RSP 0x07
#define L2CAP_SIG_ECHO_REQ    0x08
#define L2CAP_SIG_ECHO_RSP    0x09
#define L2CAP_SIG_INFO_REQ    0x0A
#define L2CAP_SIG_INFO_RSP    0x0B

#define PSM_AVDTP           0x0019

#define AVDTP_MSG_TYPE_COMMAND        0x00
#define AVDTP_MSG_TYPE_GENERAL_REJECT 0x01
#define AVDTP_MSG_TYPE_ACCEPT         0x02
#define AVDTP_MSG_TYPE_REJECT         0x03

#define AVDTP_OPEN    0x06
#define AVDTP_START   0x07
#define AVDTP_CLOSE   0x08
#define AVDTP_SUSPEND 0x09

enum BTHCI_REC_DEV_T {
    BTHCI_REC_DEV_ID_0,
    BTHCI_REC_DEV_ID_1,
    BTHCI_REC_DEV_ID_2,
    BTHCI_REC_DEV_ID_3,

    BTHCI_REC_DEV_QTY,
};

enum BTHCI_DATA_DIR_T {
    DIR_BTH2BTC = 0,
    DIR_BTC2BTH,
};

struct avdtp_header {
    uint32_t message_type : 2;
    uint32_t packet_type : 2;
    uint32_t transaction : 4;
    uint32_t signal_id : 6;
    uint32_t rfa0 : 2;
    // uint32_t unused:16;
} __attribute__((packed));

enum avdtp_session_state {
    AVDTP_SESSION_CLOSE,        /* l2cap connection closed, wait for openning, and then can send out sabm request */
    AVDTP_SESSION_CONNECTING,   /* l2cap channel is connecting */
    AVDTP_SESSION_CONNECTED,    /* l2cap channel created */
    AVDTP_SESSION_OPEN          /* avdtp session open, ready for start stream */
};

enum avdtp_media_state {
    MEDIA_STATE_IDLE,
    MEDIA_STATE_ACTIVE,
};

enum avdtp_stream_role {
    AVDTP_ROLE_UNKONWN,
    AVDTP_ROLE_INT,
    AVDTP_ROLE_ACP,
};

struct ble_state_mgr_t {
    uint16_t le_handle;
    uint8_t le_addr[6];
    bool used;
};

struct bt_state_mgr_t {
    uint8_t bd_addr[6];
    uint16_t acl_handle;
    uint16_t sco_handle;
    uint16_t le_handle;
    uint16_t l2cap_loc_cid_avdtp_signal;
    uint16_t l2cap_rem_cid_avdtp_signal;
    uint16_t l2cap_loc_cid_avdtp_media;
    uint16_t l2cap_rem_cid_avdtp_media;
    enum avdtp_stream_role stream_role;
    enum avdtp_session_state signal_session_state;
    enum avdtp_media_state media_state;
    bool used;
};

static struct ble_state_mgr_t ble_state_mgr_list[BTHCI_REC_DEV_QTY];
static struct bt_state_mgr_t bt_state_mgr_list[BTHCI_REC_DEV_QTY];

static uint16_t avdtp_signal_loc_cid_temp = L2CAP_NULL_CID;
static uint16_t avdtp_signal_rem_cid_temp = L2CAP_NULL_CID;
static uint16_t avdtp_media_loc_cid_temp = L2CAP_NULL_CID;
static uint16_t avdtp_media_rem_cid_temp = L2CAP_NULL_CID;

static void bthci_coex_event_notify(APP_WIFI_BT_TS_E event);
static void bthci_state_record_reset(void);

#define BT_COEX_SIG_BUF_SIZE (128)
static uint8_t coex_sig_buf[BT_COEX_SIG_BUF_SIZE];
static CQueue coex_sig_queue;
static osSemaphoreId bt_coex_sema = NULL;
osSemaphoreDef(bt_coex_sema);

osThreadId bt_wifi_coex_thread_id;
static void bt_wifi_coex_thread(void const *argument);
osThreadDef(bt_wifi_coex_thread, osPriorityNormal, 1, (2048), "bt_wifi_coex_thread");

static uint16_t voice_settings;
static enum SCO_CODEC_T codec_type = SCO_CODEC_NONE;

enum SCO_CODEC_T bthci_get_sco_codec_type(void)
{
    return codec_type;
}

uint16_t bthci_get_active_sco_handle(void)
{
    uint16_t active_handle = HCI_INVALID_HANDLE;

    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (bt_state_mgr_list[i].used) {
            active_handle = bt_state_mgr_list[i].sco_handle;
            // BT_STAT_TRACE(0, "HCI_REC bt active_sco_handle:%04x", active_handle);
            return active_handle;
        }
    }

    return active_handle;
}

uint16_t bthci_get_active_acl_handle(void)
{
    uint16_t active_handle = HCI_INVALID_HANDLE;

    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (bt_state_mgr_list[i].used) {
            active_handle = bt_state_mgr_list[i].acl_handle;
            BT_STAT_TRACE(0, "HCI_REC bt active_handle:%04x", active_handle);
            return active_handle;
        }
    }

    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (ble_state_mgr_list[i].used) {
            active_handle = ble_state_mgr_list[i].le_handle;
            BT_STAT_TRACE(0, "HCI_REC ble active_handle:%04x", active_handle);
            return active_handle;
        }
    }

    return active_handle;
}

static void bthci_state_record_reset_dev(uint8_t dev_id)
{
    struct bt_state_mgr_t *state_mgr = &bt_state_mgr_list[dev_id];
    state_mgr->acl_handle = HCI_INVALID_HANDLE;
    state_mgr->sco_handle = HCI_INVALID_HANDLE;
    state_mgr->le_handle = HCI_INVALID_HANDLE;
    state_mgr->l2cap_loc_cid_avdtp_signal = L2CAP_NULL_CID;
    state_mgr->l2cap_rem_cid_avdtp_signal = L2CAP_NULL_CID;
    state_mgr->l2cap_loc_cid_avdtp_media = L2CAP_NULL_CID;
    state_mgr->l2cap_rem_cid_avdtp_media = L2CAP_NULL_CID;
    state_mgr->stream_role = AVDTP_ROLE_UNKONWN;
    state_mgr->signal_session_state = AVDTP_SESSION_CLOSE;
    state_mgr->media_state = MEDIA_STATE_IDLE;
    avdtp_signal_loc_cid_temp = L2CAP_NULL_CID;
    avdtp_signal_rem_cid_temp = L2CAP_NULL_CID;
    avdtp_media_loc_cid_temp = L2CAP_NULL_CID;
    avdtp_media_rem_cid_temp = L2CAP_NULL_CID;
    memset(state_mgr->bd_addr, 0 , BT_BD_ADDR_SIZE);
    state_mgr->used = false;
}

static int get_bt_dev_id_by_addr(const uint8_t* addr)
{
    int dev_id = 0xff;
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if ((bt_state_mgr_list[i].used == true) &&
            (!memcmp(bt_state_mgr_list[i].bd_addr, addr, BT_BD_ADDR_SIZE))) {
            dev_id = i;
            break;
        }
    }

    return dev_id;
}

static int get_bt_dev_id_by_acl_handle(uint16_t acl_handle)
{
    int dev_id = 0xff;
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (acl_handle == bt_state_mgr_list[i].acl_handle) {
            dev_id = i;
            break;
        }
    }

    return dev_id;
}

static int get_bt_dev_id_by_sco_handle(uint16_t sco_handle)
{
    int dev_id = 0xff;
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (sco_handle == bt_state_mgr_list[i].sco_handle) {
            dev_id = i;
            break;
        }
    }

    return dev_id;
}

static int bt_dev_mgr_add_sco(uint16_t sco_handle, const uint8_t *addr)
{
    int dev_id = 0xff;
    dev_id = get_bt_dev_id_by_addr(addr);
    if (dev_id != 0xff) {
        bt_state_mgr_list[dev_id].sco_handle = sco_handle;
    } else {
        BT_STAT_TRACE(0, "HCI_REC warning unknown sco_handle:%04x", sco_handle);
    }

    return dev_id;
}

static int bt_dev_mgr_alloc(uint16_t acl_handle, const uint8_t *addr)
{
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (acl_handle == bt_state_mgr_list[i].acl_handle) {
            BT_STAT_TRACE(0, "HCI_REC warning: acl %04x exist", acl_handle);
            return -1;
        }
    }

    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (bt_state_mgr_list[i].used == false) {
            bt_state_mgr_list[i].acl_handle = acl_handle;
            memcpy(bt_state_mgr_list[i].bd_addr, addr, BT_BD_ADDR_SIZE);
            bt_state_mgr_list[i].used = true;
            BT_STAT_TRACE(0, "HCI_REC bt_mgr_alloc dev[%d]: handle:%04x", i, acl_handle);
            DUMP8("0x%02x ", bt_state_mgr_list[i].bd_addr, BT_BD_ADDR_SIZE);
            break;
        }
    }

    return 0;
}

static void bt_dev_mgr_free(uint8_t dev_id)
{
    BT_STAT_TRACE(0, "HCI_REC bt_mgr_free dev[i]:%d", dev_id);
    bthci_state_record_reset_dev(dev_id);
}

static int get_ble_dev_id_by_acl_handle(uint16_t le_handle)
{
    int dev_id = 0xff;
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (le_handle == ble_state_mgr_list[i].le_handle) {
            dev_id = i;
            break;
        }
    }

    return dev_id;
}

static int ble_dev_mgr_alloc(uint16_t le_handle, const uint8_t *addr)
{
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (le_handle == ble_state_mgr_list[i].le_handle) {
            BT_STAT_TRACE(0, "HCI_REC warning: le dev[%d] exist %04x ", i, le_handle);
            return -1;
        }
    }

    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (ble_state_mgr_list[i].used == false) {
            ble_state_mgr_list[i].le_handle = le_handle;
            memcpy(ble_state_mgr_list[i].le_addr, addr, BT_BD_ADDR_SIZE);
            ble_state_mgr_list[i].used = true;
            BT_STAT_TRACE(0, "HCI_REC ble_mgr_alloc dev[%d]: handle:%04x", i, le_handle);
            DUMP8("0x%02x ", ble_state_mgr_list[i].le_addr, BT_BD_ADDR_SIZE);
            break;
        }
    }

    return 0;
}

POSSIBLY_UNUSED static void ble_dev_mgr_free(uint8_t dev_id)
{
    BT_STAT_TRACE(0, "HCI_REC ble_mgr_free dev[i]:%d", dev_id);
    ble_state_mgr_list[dev_id].le_handle = HCI_INVALID_HANDLE;
    ble_state_mgr_list[dev_id].used = false;
    memset(&ble_state_mgr_list[dev_id].le_addr, 0, BT_BD_ADDR_SIZE);

}

static int get_ble_dev_id_by_handle(uint16_t le_handle)
{
    int dev_id = 0xff;
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
        if (le_handle == ble_state_mgr_list[i].le_handle) {
            dev_id = i;
            break;
        }
    }

    return dev_id;
}

void bthci_conn_event_notify(uint16_t event)
{
    uint8_t need_update = 1;

    if (event == BWIFI_BT_STATUS_DISCONNECTED) {
        for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
            if (bt_state_mgr_list[i].used) {
                need_update = 0;
                break;
            }
        }
    }
    if (need_update) {
        APP_WIFI_BT_TS_E val = 0;
        val = SET_BITFIELD(val, BT_REQUEST_STATUS, event);
        val = SET_BITFIELD(val, BT_REQUEST_EVENT_TYPE, BWIFI_CONN_EVT);
        bthci_coex_event_notify(val);
    }
}

static void bthci_scan_event_notify(uint16_t event)
{
    APP_WIFI_BT_TS_E val = 0;
    val = SET_BITFIELD(val, BT_REQUEST_SCAN, event);
    val = SET_BITFIELD(val, BT_REQUEST_EVENT_TYPE, BWIFI_SCAN_EVT);
    bthci_coex_event_notify(val);
}

static void bthci_audio_event_notify(uint16_t event)
{
    uint8_t need_update = 1;

    if (event == BWIFI_BT_AUDIO_NONE) {
        for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
            if (bt_state_mgr_list[i].media_state == MEDIA_STATE_ACTIVE) {
                need_update = 0;
                break;
            }
        }
    }
    if (need_update) {
        APP_WIFI_BT_TS_E val = 0;
        val = SET_BITFIELD(val, BT_REQUEST_AUDIO, event);
        val = SET_BITFIELD(val, BT_REQUEST_EVENT_TYPE, BWIFI_AUDIO_EVT);
        bthci_coex_event_notify(val);
    }
}

static void bthci_inq_event_notify(uint16_t event)
{
    APP_WIFI_BT_TS_E val = 0;
    val = SET_BITFIELD(val, BT_REQUEST_INQ, event);
    val = SET_BITFIELD(val, BT_REQUEST_EVENT_TYPE, BWIFI_INQ_EVT);
    bthci_coex_event_notify(val);
}

static void bthci_le_scan_event_notify(uint16_t event)
{
    APP_WIFI_BT_TS_E val = 0;
    val = SET_BITFIELD(val, BT_REQUEST_LE_SCAN, event);
    val = SET_BITFIELD(val, BT_REQUEST_EVENT_TYPE, BWIFI_LE_SCAN_EVT);
    bthci_coex_event_notify(val);
}

static void bthci_le_adv_event_notify(uint16_t event)
{
    APP_WIFI_BT_TS_E val = 0;
    val = SET_BITFIELD(val, BT_REQUEST_LE_ADV, event);
    val = SET_BITFIELD(val, BT_REQUEST_EVENT_TYPE, BWIFI_LE_ADV_EVT);
    bthci_coex_event_notify(val);
}

static void bthci_le_conn_event_notify(uint16_t event)
{
    uint8_t need_update = 1;

    if (event == BWIFI_LE_DISCONNECTED) {
        for (int i = 0; i < BTHCI_REC_DEV_QTY; i++) {
            if (ble_state_mgr_list[i].used == true) {
                need_update = 0;
                break;
            }
        }
    }
    if (need_update) {
        APP_WIFI_BT_TS_E val = 0;
        val = SET_BITFIELD(val, BT_REQUEST_LE_STATUS, event);
        val = SET_BITFIELD(val, BT_REQUEST_EVENT_TYPE, BWIFI_LE_CONN_EVT);
        bthci_coex_event_notify(val);
    }
}

static void bthci_coex_event_notify(APP_WIFI_BT_TS_E event)
{
    uint32_t lock;
    int ret;

    lock = int_lock();
    ret = EnCQueue(&coex_sig_queue, (uint8_t *)&event, sizeof(APP_WIFI_BT_TS_E));
    int_unlock(lock);
    if (!ret) {
        osSemaphoreRelease(bt_coex_sema);
    } else {
        BT_STAT_TRACE(0, "enqueue coex event:%d fail", event);
    }
}

void bt_wifi_clear_event_bitfield(uint8_t event_type, APP_WIFI_BT_TS_E* state)
{
    APP_WIFI_BT_TS_E temp_state = *state;
    switch (event_type)
    {
    case BWIFI_CONN_EVT:
        temp_state = SET_BITFIELD(temp_state, BT_REQUEST_STATUS, 0);
        break;
    case BWIFI_SCAN_EVT:
        temp_state = SET_BITFIELD(temp_state, BT_REQUEST_SCAN, 0);
        break;
    case BWIFI_AUDIO_EVT:
        temp_state = SET_BITFIELD(temp_state, BT_REQUEST_AUDIO, 0);
        break;
    case BWIFI_INQ_EVT:
        temp_state = SET_BITFIELD(temp_state, BT_REQUEST_INQ, 0);
        break;
    case BWIFI_LE_SCAN_EVT:
        temp_state = SET_BITFIELD(temp_state, BT_REQUEST_LE_SCAN, 0);
        break;
    case BWIFI_LE_ADV_EVT:
        temp_state = SET_BITFIELD(temp_state, BT_REQUEST_LE_ADV, 0);
        break;
    case BWIFI_LE_CONN_EVT:
        temp_state = SET_BITFIELD(temp_state, BT_REQUEST_LE_STATUS, 0);
        break;
    default:
        BT_STAT_TRACE(0, "warning clear bitfield unknown evt_type:%d", event_type);
        break;
    }
    *state = temp_state;
}
static void bt_wifi_coex_thread(void const *argument)
{
    APP_WIFI_BT_TS_E bt_new_state;
    uint32_t lock;
    int ret;
    uint8_t event_type;
    uint8_t req_status;
    bool state_changed = false;

    while (1) {
        uint16_t q_len = 0;
        APP_WIFI_BT_TS_E bt_status;
        osSemaphoreWait(bt_coex_sema, osWaitForever);

        lock = int_lock();
        bt_new_state = hci_bt_state_get();

        while (1) {
            q_len = LengthOfCQueue(&coex_sig_queue);
            if(q_len < sizeof(bt_status)) {
                break;
            }

            ret = PeekCQueueToBuf(&coex_sig_queue, (CQItemType *)&bt_status, sizeof(bt_status));
            if (!ret) {
                DeCQueue(&coex_sig_queue, 0, sizeof(bt_status));
                event_type = GET_BITFIELD(bt_status, BT_REQUEST_EVENT_TYPE);
                bt_wifi_clear_event_bitfield(event_type, &bt_new_state);
                bt_new_state |= bt_status;
                bt_new_state = SET_BITFIELD(bt_new_state, BT_REQUEST_EVENT_TYPE, 0);
                state_changed = true;
            }
        }
        int_unlock(lock);

        req_status = GET_BITFIELD(bt_new_state, BT_REQUEST_STATUS);
        if (req_status == BWIFI_BT_STATUS_SHUTDOWN) {
            state_changed = false;
            hci_bt_state_set(BWIFI_BT_STATUS_SHUTDOWN);
            ResetCQueue(&coex_sig_queue);
        } else if (bthci_is_enabled()) {
            if (state_changed) {
                state_changed = false;
                hci_bt_state_set(bt_new_state);
            }
        } else {
            ResetCQueue(&coex_sig_queue);
        }
    }
}

static void bthci_state_l2cap_signal_handle(uint16_t conn_handle, const uint8_t *buf, enum BTHCI_DATA_DIR_T dir)
{
    const uint8_t *data_p = buf;
    uint8_t code;
    POSSIBLY_UNUSED uint8_t identifier;
    POSSIBLY_UNUSED uint16_t code_len;
    POSSIBLY_UNUSED uint16_t psm, dcid, scid, result;
    struct bt_state_mgr_t *state_mgr = NULL;
    uint8_t dev_id;
    dev_id = get_bt_dev_id_by_acl_handle(conn_handle);
    if (dev_id != BT_INVALID_DEV_ID) {
        state_mgr = &bt_state_mgr_list[dev_id];
    } else {
        BT_STAT_TRACE(0, "HCI_REC l2c_sig warning unkonwn handle");
        return;
    }

    STREAM_TO_UINT8(code, data_p);
    STREAM_TO_UINT8(identifier, data_p);
    STREAM_TO_UINT16(code_len, data_p);
    switch (code) {
    case L2CAP_SIG_CONN_REQ:
        STREAM_TO_UINT16(psm, data_p);
        STREAM_TO_UINT16(scid, data_p);
        if (psm == PSM_AVDTP) {
            if (state_mgr->signal_session_state < AVDTP_SESSION_OPEN) {
                if (dir == DIR_BTH2BTC) {
                    avdtp_signal_loc_cid_temp = scid;
                } else {
                    avdtp_signal_rem_cid_temp = scid;
                }
                BT_STAT_TRACE(0, "HCI_REC:DIR:%s L2C_CONN_REQ avdtp_signal scid:%04x",
                                    dir ? "C2H" : "H2C",
                                    scid);
            } else { /* DIR_BTC2BTH */
                if (dir == DIR_BTH2BTC) {
                    avdtp_media_loc_cid_temp = scid;
                } else {
                    avdtp_media_rem_cid_temp = scid;
                }
                BT_STAT_TRACE(0, "HCI_REC:DIR:%s L2C_CONN_REQ avdtp_media scid:%04x",
                                    dir ? "C2H" : "H2C",
                                    scid);
            }
        }
        break;
    case L2CAP_SIG_CONN_RSP:
        STREAM_TO_UINT16(dcid, data_p);
        STREAM_TO_UINT16(scid, data_p);
        STREAM_TO_UINT16(result, data_p);
        if (dir == DIR_BTH2BTC) {
            if ((scid == avdtp_signal_rem_cid_temp) && (avdtp_signal_rem_cid_temp != L2CAP_NULL_CID)) {
                if (!result) {
                    state_mgr->l2cap_rem_cid_avdtp_signal = scid;
                    state_mgr->l2cap_loc_cid_avdtp_signal = dcid;
                    state_mgr->stream_role = AVDTP_ROLE_ACP;
                }
                BT_STAT_TRACE(0, "HCI_REC:DIR:H2C L2C_CONN_RSP avdtp_sig %04x:%04x res:%d",
                                state_mgr->l2cap_loc_cid_avdtp_signal,
                                state_mgr->l2cap_rem_cid_avdtp_signal,
                                result);
            } else if ((scid == avdtp_media_rem_cid_temp) && (avdtp_media_rem_cid_temp != L2CAP_NULL_CID)) {
                if (!result) {
                    state_mgr->l2cap_rem_cid_avdtp_media = scid;
                    state_mgr->l2cap_loc_cid_avdtp_media = dcid;
                }
                BT_STAT_TRACE(0, "HCI_REC:DIR:H2C L2C_CONN_RSP avdtp_media %04x:%04x res:%d",
                                state_mgr->l2cap_loc_cid_avdtp_media,
                                state_mgr->l2cap_rem_cid_avdtp_media,
                                result);
            }
        } else { /* DIR_BTC2BTH */
            if ((scid == avdtp_signal_loc_cid_temp) && (avdtp_signal_loc_cid_temp != L2CAP_NULL_CID)) {
                if (!result) {
                    state_mgr->l2cap_loc_cid_avdtp_signal = scid;
                    state_mgr->l2cap_rem_cid_avdtp_signal = dcid;
                    state_mgr->stream_role = AVDTP_ROLE_INT;
                }
                BT_STAT_TRACE(0, "HCI_REC:DIR:H2C L2C_CONN_RSP avdtp_sig %04x:%04x res:%d",
                                state_mgr->l2cap_loc_cid_avdtp_signal,
                                state_mgr->l2cap_rem_cid_avdtp_signal,
                                result);
            } else if ((scid == avdtp_media_loc_cid_temp) && (avdtp_media_loc_cid_temp != L2CAP_NULL_CID)) {
                if (!result) {
                    state_mgr->l2cap_loc_cid_avdtp_media = scid;
                    state_mgr->l2cap_rem_cid_avdtp_media = dcid;
                }
                BT_STAT_TRACE(0, "HCI_REC:DIR:H2C L2C_CONN_RSP avdtp_media %04x:%04x res:%d",
                                state_mgr->l2cap_loc_cid_avdtp_media,
                                state_mgr->l2cap_rem_cid_avdtp_media,
                                result);
            }
        }
        break;
    case L2CAP_SIG_DISCONN_REQ:
        break;
    case L2CAP_SIG_DISCONN_RSP:
        STREAM_TO_UINT16(dcid, data_p);
        STREAM_TO_UINT16(scid, data_p);
        if (dir == DIR_BTH2BTC) {
            if ((dcid == state_mgr->l2cap_loc_cid_avdtp_signal) && (scid == state_mgr->l2cap_rem_cid_avdtp_signal)) {
                state_mgr->l2cap_loc_cid_avdtp_signal = L2CAP_NULL_CID;
                state_mgr->l2cap_rem_cid_avdtp_signal = L2CAP_NULL_CID;
                avdtp_signal_loc_cid_temp = L2CAP_NULL_CID;
                avdtp_signal_rem_cid_temp = L2CAP_NULL_CID;
                state_mgr->signal_session_state = AVDTP_SESSION_CLOSE;
                state_mgr->stream_role = AVDTP_ROLE_UNKONWN;
            } else if ((dcid == state_mgr->l2cap_loc_cid_avdtp_media) && (scid == state_mgr->l2cap_rem_cid_avdtp_media)) {
                state_mgr->l2cap_loc_cid_avdtp_media = L2CAP_NULL_CID;
                state_mgr->l2cap_rem_cid_avdtp_media = L2CAP_NULL_CID;
                avdtp_media_loc_cid_temp = L2CAP_NULL_CID;
                avdtp_media_rem_cid_temp = L2CAP_NULL_CID;
            }
        } else {
            if ((dcid == state_mgr->l2cap_rem_cid_avdtp_signal) && (scid == state_mgr->l2cap_loc_cid_avdtp_signal)) {
                state_mgr->l2cap_loc_cid_avdtp_signal = L2CAP_NULL_CID;
                state_mgr->l2cap_rem_cid_avdtp_signal = L2CAP_NULL_CID;
                avdtp_signal_loc_cid_temp = L2CAP_NULL_CID;
                avdtp_signal_rem_cid_temp = L2CAP_NULL_CID;
                state_mgr->signal_session_state = AVDTP_SESSION_CLOSE;
                state_mgr->stream_role = AVDTP_ROLE_UNKONWN;
            } else if ((dcid == state_mgr->l2cap_rem_cid_avdtp_media) && (scid == state_mgr->l2cap_loc_cid_avdtp_media)) {
                state_mgr->l2cap_loc_cid_avdtp_media = L2CAP_NULL_CID;
                state_mgr->l2cap_rem_cid_avdtp_media = L2CAP_NULL_CID;
                avdtp_media_loc_cid_temp = L2CAP_NULL_CID;
                avdtp_media_rem_cid_temp = L2CAP_NULL_CID;
            }
        }
        BT_STAT_TRACE(0, "HCI_REC:L2CAP_SIG_DISCONN_RSP scid:%04x dcid:%04x", scid, dcid);
        break;
    default:
        break;
    }
}

static void bthci_state_avdtp_signal_handle(uint16_t conn_handle, const uint8_t *buf, enum BTHCI_DATA_DIR_T dir)
{
    struct avdtp_header *header = (struct avdtp_header *)buf;
    POSSIBLY_UNUSED uint8_t link_id;
    struct bt_state_mgr_t *state_mgr = NULL;
    uint8_t dev_id;
    dev_id = get_bt_dev_id_by_acl_handle(conn_handle);
    if (dev_id != BT_INVALID_DEV_ID) {
        state_mgr = &bt_state_mgr_list[dev_id];
    } else {
        BT_STAT_TRACE(0, "HCI_REC avdtp_sig warning unkonwn handle");
        return;
    }

    BT_STAT_TRACE(0, "avdtp_signal_handle DIR:%s", dir ? "C2H" : "H2C");
    if (header->message_type == AVDTP_MSG_TYPE_COMMAND) {
        switch (header->signal_id) {
        case AVDTP_OPEN:
            BT_STAT_TRACE(0, "HCI_REC:AVDTP_OPEN");
            break;
        case AVDTP_START:
            BT_STAT_TRACE(0, "HCI_REC:AVDTP_START");
            state_mgr->media_state = MEDIA_STATE_ACTIVE;
            bthci_audio_event_notify(BWIFI_BT_AUDIO_A2DP);
            break;
        case AVDTP_CLOSE:
            BT_STAT_TRACE(0, "HCI_REC:AVDTP_CLOSE");
            break;
        case AVDTP_SUSPEND:
            BT_STAT_TRACE(0, "HCI_REC:AVDTP_SUSPEND");
            break;
        default:
            break;
        }
    } else if (header->message_type == AVDTP_MSG_TYPE_ACCEPT) {
        switch (header->signal_id) {
        case AVDTP_OPEN:
            state_mgr->signal_session_state = AVDTP_SESSION_OPEN;
            BT_STAT_TRACE(0, "HCI_REC:accept AVDTP_OPEN");
            break;
        case AVDTP_START:
            BT_STAT_TRACE(0, "HCI_REC:accept AVDTP_START");
            state_mgr->media_state = MEDIA_STATE_ACTIVE;
            bthci_audio_event_notify(BWIFI_BT_AUDIO_A2DP);
            link_id = btdrv_conhdl_to_linkid(state_mgr->acl_handle);
            if(btdrv_is_link_index_valid(link_id)) {
#ifdef BT_COEX_SUPPORT
#ifdef BTHCI_REG_CFG_AUDIO_LINK
                bt_drv_reg_op_cfg_coex_param(state_mgr->acl_handle, 60);
#else
                /* Using 150ms as defult jitter_buffer set by customer */
                uint8_t policy = COEX_CFG_ENABLE_BIT;
                bt_coex_mgr_set_link_info(policy, state_mgr->acl_handle, 150, false, COEX_MGR_TDD_A2DP_WM);
#endif /* BTHCI_REG_CFG_AUDIO_LINK */
#endif /* WIFI_BT_COEX_VER */
#endif /* WIFI_BT_COEX_SUPPORT */
                bt_drv_reg_op_set_music_link(link_id);
            } else {
                BT_STAT_TRACE(0, "warning! invalid linkid:%d handle:0x%04x",
                              link_id, state_mgr->acl_handle);
            }
            break;
        case AVDTP_CLOSE:
            BT_STAT_TRACE(0, "HCI_REC:accept AVDTP_CLOSE");
#ifdef BT_COEX_SUPPORT
#ifdef BTHCI_REG_CFG_AUDIO_LINK
            bt_drv_reg_op_cfg_coex_param(HCI_INVALID_HANDLE, 60);
#else
            bt_coex_mgr_set_link_info(0, state_mgr->acl_handle, 0, false, COEX_MGR_TDD_A2DP_WM);
#endif /* BTHCI_REG_CFG_AUDIO_LINK */
#endif /* BT_COEX_SUPPORT */
            break;
        case AVDTP_SUSPEND:
            BT_STAT_TRACE(0, "HCI_REC:accept AVDTP_SUSPEND");
            state_mgr->media_state = MEDIA_STATE_IDLE;
#ifdef BT_COEX_SUPPORT
#ifdef BTHCI_REG_CFG_AUDIO_LINK
            bt_drv_reg_op_cfg_coex_param(HCI_INVALID_HANDLE, 60);
#else
            bt_coex_mgr_set_link_info(0, state_mgr->acl_handle, 0, false, COEX_MGR_TDD_A2DP_WM);
#endif /* BTHCI_REG_CFG_AUDIO_LINK */
#endif /* BT_COEX_SUPPORT */
            bthci_audio_event_notify(BWIFI_BT_AUDIO_NONE);
            bt_drv_reg_op_set_music_link(BT_INVALID_LINK_ID);
            break;
        default:
            break;
        }
    } else if (header->message_type == AVDTP_MSG_TYPE_REJECT) {
        if (header->signal_id == AVDTP_START) {
            BT_STAT_TRACE(0, "HCI_REC:reject avdtp start");
            state_mgr->media_state = MEDIA_STATE_IDLE;
            bthci_audio_event_notify(BWIFI_BT_AUDIO_NONE);
            bt_drv_reg_op_set_music_link(BT_INVALID_LINK_ID);
        } else {
            BT_STAT_TRACE(0, "HCI_REC:reject signal id:%d", header->signal_id);
        }
    } else {
        BT_STAT_TRACE(0, "unsupported message type:%d", header->message_type);
    }
}

static void bthci_state_acl_rx_handler(uint16_t acl_hdr, const uint8_t *buf, uint16_t data_len)
{
    const uint8_t *data_p = buf;
    uint16_t conn_handle;
    uint8_t packet_boundary;
    struct bt_state_mgr_t *state_mgr = NULL;
    uint8_t dev_id;

    conn_handle = acl_hdr & 0xFFF;
    dev_id= get_ble_dev_id_by_acl_handle(conn_handle);
    if (dev_id != BT_INVALID_DEV_ID) {
        /*bypass ble handle data*/
        return;
    }

    dev_id = get_bt_dev_id_by_acl_handle(conn_handle);
    if (dev_id != BT_INVALID_DEV_ID) {
        state_mgr = &bt_state_mgr_list[dev_id];
    } else {
        BT_STAT_TRACE(0, "HCI_REC acl_rx warning unkonwn handle");
        return;
    }

    packet_boundary = (acl_hdr & HCI_FLAG_PB_MASK) >> 12;
    if (packet_boundary == ACL_START) {
        uint16_t pkt_len, l2c_dcid;
        STREAM_TO_UINT16(pkt_len, data_p);
        STREAM_TO_UINT16(l2c_dcid, data_p);
        if (pkt_len + 4 == data_len) {
            if (l2c_dcid == L2CAP_SIG_CID) {
                bthci_state_l2cap_signal_handle(conn_handle, data_p, DIR_BTC2BTH);
            } else if ((l2c_dcid == state_mgr->l2cap_loc_cid_avdtp_signal) &&
                       (state_mgr->l2cap_loc_cid_avdtp_signal != L2CAP_NULL_CID)) {
                bthci_state_avdtp_signal_handle(conn_handle, data_p, DIR_BTC2BTH);
            }
        }
    }
}

static void bthci_state_hci_event_handler(const uint8_t *buf)
{
    const uint8_t *data_p = buf;
    uint8_t hci_event;
    POSSIBLY_UNUSED uint8_t length;
    POSSIBLY_UNUSED uint16_t conn_handle;
    POSSIBLY_UNUSED uint8_t status;
    POSSIBLY_UNUSED uint8_t link_type, curr_mode;
    POSSIBLY_UNUSED uint8_t reason;
    POSSIBLY_UNUSED uint8_t dev_id;
    POSSIBLY_UNUSED struct bt_state_mgr_t *state_mgr = NULL;

    STREAM_TO_UINT8(hci_event, data_p);
    STREAM_TO_UINT8(length, data_p);
    switch (hci_event) {
    case HCI_EV_INQUIRY_COMPLETE: {
        STREAM_TO_UINT8(status, data_p);
        BT_STAT_TRACE(0, "HCI_REC:HCI_EV_INQUIRY_COMPLETE:%02x", status);
        bthci_inq_event_notify(BWIFI_BT_INQ_STOP);
    }
    break;
    case HCI_EV_CONN_COMPLETE:
        STREAM_TO_UINT8(status, data_p);
        STREAM_TO_UINT16(conn_handle, data_p);
        data_p += BT_BD_ADDR_SIZE;
        STREAM_TO_UINT8(link_type, data_p);
        if (status == HCI_STATUS_OK) {
            if (link_type == HCI_LINK_TYPE_ACL) {
                data_p -= BT_BD_ADDR_SIZE + sizeof(link_type);
                bt_dev_mgr_alloc(conn_handle, data_p);
                bthci_conn_event_notify(BWIFI_BT_STATUS_CONNECTED);
                BT_STAT_TRACE(0, "HCI_REC:acl connected handler:%04x", conn_handle);
            }
        } else {
            BT_STAT_TRACE(0, "HCI_REC:acl connect fail status:%02x type:%d", status, link_type);
        }
        break;
    case HCI_EV_CONN_REQUEST:
        data_p += BT_BD_ADDR_SIZE;
        data_p += CLASS_OF_DEV_SIZE;
        STREAM_TO_UINT8(link_type, data_p);
        bthci_conn_event_notify(BWIFI_BT_STATUS_CONNECTING);
        BT_STAT_TRACE(0, "HCI_REC:remote_conn_req link_type:%d", link_type);
        break;
    case HCI_EV_DISCONN_COMPLETE:
        STREAM_TO_UINT8(status, data_p);
        STREAM_TO_UINT16(conn_handle, data_p);
        STREAM_TO_UINT8(reason, data_p);
        dev_id = get_bt_dev_id_by_acl_handle(conn_handle);
        if (dev_id != BT_INVALID_DEV_ID) {
            bt_dev_mgr_free(dev_id);
            bthci_audio_event_notify(BWIFI_BT_AUDIO_NONE);
            bthci_conn_event_notify(BWIFI_BT_STATUS_DISCONNECTED);
            bt_drv_reg_op_set_music_link(BT_INVALID_LINK_ID);
            BT_STAT_TRACE(0, "HCI_REC:acl disconnected handler:%04x %02x", conn_handle, reason);
        } else {
            dev_id = get_bt_dev_id_by_sco_handle(conn_handle);
            if (dev_id != BT_INVALID_DEV_ID) {
                bt_state_mgr_list[dev_id].sco_handle = HCI_INVALID_HANDLE;
                BT_STAT_TRACE(0, "HCI_REC:sco disconnected handler:%04x", conn_handle);
#ifdef BTHCI_IO_USB_WIN
                bthci_win_usb_sco_stop();
#endif
                codec_type = SCO_CODEC_NONE;
                state_mgr = &bt_state_mgr_list[dev_id];
                state_mgr->media_state = MEDIA_STATE_IDLE;
                bthci_audio_event_notify(BWIFI_BT_AUDIO_NONE);
            } else {
                dev_id = get_ble_dev_id_by_handle(conn_handle);
                if (dev_id != BT_INVALID_DEV_ID) {
                    ble_dev_mgr_free(dev_id);
                    bthci_le_conn_event_notify(BWIFI_LE_DISCONNECTED);
                    BT_STAT_TRACE(0, "HCI_REC:le disconnected handler:%04x", conn_handle);
                } else {
                    BT_STAT_TRACE(0, "HCI_REC: disc other conn_handle:%04x", conn_handle);
                }
            }
        }
        break;
    case HCI_EV_LINK_KEY_REQ:
            BT_STAT_TRACE(0, "HCI_REC:linkkey req");
        break;
    case HCI_EV_LINK_KEY_NOTIFY:
            BT_STAT_TRACE(0, "HCI_REC:linkkey notify");
            DUMP8("%02x ", data_p, 6);
            DUMP8("%02x ", data_p + 6, 16);
        break;
    case HCI_EV_SYNC_CONN_COMPLETE:
        STREAM_TO_UINT8(status, data_p);
        STREAM_TO_UINT16(conn_handle, data_p);
        if (status == HCI_STATUS_OK) {
            bt_dev_mgr_add_sco(conn_handle, data_p);
            BT_STAT_TRACE(0, "HCI_REC:sco connected handler:%04x", conn_handle);
            dev_id = get_bt_dev_id_by_sco_handle(conn_handle);
            if (dev_id != BT_INVALID_DEV_ID) {
                state_mgr = &bt_state_mgr_list[dev_id];
                state_mgr->media_state = MEDIA_STATE_ACTIVE;
            }
            bthci_audio_event_notify(BWIFI_BT_AUDIO_SCO);
            if(!(voice_settings & 0x0003)) {
                codec_type = SCO_CODEC_CVSD;
                TRACE(0, "HCI_REC: SCO_CODEC_CVSD");
            } else{
                //for bes msbc vendor packet
                //lsb is valid. so packet len is 60*2
                codec_type = SCO_CODEC_MSBC;
                TRACE(0, "HCI_REC: SCO_CODEC_MSBC");
            }
#ifdef BTHCI_IO_USB_WIN
            bthci_win_usb_sco_start();
#endif
        } else {
            BT_STAT_TRACE(0, "HCI_REC:sco connect fail status:%02x", status);
        }
        break;
    case HCI_EV_MODE_CHANGE:
        STREAM_TO_UINT8(status, data_p);
        STREAM_TO_UINT16(conn_handle, data_p);
        STREAM_TO_UINT8(curr_mode, data_p);
        BT_STAT_TRACE(0, "HCI_REC:MODE_CHANGE:%d", curr_mode);
        dev_id = get_bt_dev_id_by_acl_handle(conn_handle);
        if (dev_id != BT_INVALID_DEV_ID) {
            if (curr_mode == HCI_MODE_ACTIVE) {
                bthci_conn_event_notify(BWIFI_BT_STATUS_CONNECTED);
            } else if(curr_mode == HCI_MODE_SNIFF) {
                bthci_conn_event_notify(BWIFI_BT_STATUS_CONNECTED_SNIFF);
            } else {
                /* hold/park mode is rarely used and requires fewer slots than sniff mode. */
                bthci_conn_event_notify(BWIFI_BT_STATUS_CONNECTED_SNIFF);
            };
        } else {
            BT_STAT_TRACE(0, "HCI_REC MODE_CHANGE warning unkonwn handle");
        }

        break;
    case HCI_LE_META_EVT: {
        uint8_t subevent;
        STREAM_TO_UINT8(subevent, data_p);
        if ((subevent == HCI_LE_EV_CONN_COMPLETE) ||(subevent == HCI_LE_EV_ENHANCE_CONN_COMPLETE)) {
            STREAM_TO_UINT8(status, data_p);
            STREAM_TO_UINT16(conn_handle, data_p);
            if (status == HCI_STATUS_OK) {
                ble_dev_mgr_alloc(conn_handle, data_p);
                bthci_le_conn_event_notify(BWIFI_LE_CONNECTED);
            }
            BT_STAT_TRACE(0, "HCI_REC:le_conn_complete:%d", status);
        }
    } break;

    default:
        break;
    }
}

static void bthci_state_hci_cmd_handler(const uint8_t *buf)
{
    const uint8_t *data_p = buf;
    uint16_t op_code;
    POSSIBLY_UNUSED uint8_t length;
    POSSIBLY_UNUSED uint16_t conn_handle;
    POSSIBLY_UNUSED uint8_t dev_id;

    STREAM_TO_UINT16(op_code, data_p);
    STREAM_TO_UINT8(length, data_p);
    switch (op_code) {
    case HCI_CREATE_CONNECTION:
        BT_STAT_TRACE(0, "HCI_REC:create_acl_conn:");
        bthci_conn_event_notify(BWIFI_BT_STATUS_CONNECTING);
        break;
    case HCI_DISCONNECT:
        STREAM_TO_UINT16(conn_handle, data_p);
        BT_STAT_TRACE(0, "HCI_REC:dis_conn_req:%02x", conn_handle);
#ifdef BTHCI_IO_USB_WIN
        dev_id = get_bt_dev_id_by_sco_handle(conn_handle);
        if (dev_id != BT_INVALID_DEV_ID) {
            bthci_win_usb_req_sco_stop();
        }
#endif
        break;
    case HCI_LINK_KEY_REQ_REPLY:
        BT_STAT_TRACE(0, "HCI_REC:linkkey req reply:");
        DUMP8("%02x ", data_p, 6);
        DUMP8("%02x ", data_p + 6, 16);
        break;
    case HCI_LINK_KEY_REQ_NEG_REPLY:
        BT_STAT_TRACE(0, "HCI_REC:linkkey_req neg reply");
        break;
    case HCI_WRITE_SCAN_ENABLE: {
        uint8_t scan_enable;
        STREAM_TO_UINT8(scan_enable, data_p);
        if (scan_enable == BOTH_SCAN_DISABLE) {
            bthci_scan_event_notify(BWIFI_BT_BOTHSCAN_DISABLE);
        } else if (scan_enable == INQUIRY_SCAN_ENABLE) {
            bthci_scan_event_notify(BWIFI_BT_ISCAN_ENABLE);
        } else if (scan_enable == PAGE_SCAN_ENABLE) {
            bthci_scan_event_notify(BWIFI_BT_PSCAN_ENABLE);
        } else if (scan_enable == BOTH_SCAN_ENABLE) {
            bthci_scan_event_notify(BWIFI_BT_BOTHSCAN_ENABLE);
        }
        BT_STAT_TRACE(0, "HCI_REC:write_scan_enable:0x%x", scan_enable);
    } break;
    case HCI_INQUIRY:
        BT_STAT_TRACE(0, "HCI_REC:HCI_INQUIRY:");
        bthci_inq_event_notify(BWIFI_BT_INQ_START);
        break;
    case HCI_INQUIRY_CANCEL: {
        BT_STAT_TRACE(0, "HCI_REC:HCI_INQUIRY_CANCEL");
        bthci_inq_event_notify(BWIFI_BT_INQ_STOP);
    } break;
    case HCI_LE_SET_EXT_SCAN_EN: {
        uint8_t enable;
        STREAM_TO_UINT8(enable, data_p);
        BT_STAT_TRACE(0, "HCI_REC:LE_SET_EXT_SCAN_EN:%d", enable);
        if (enable) {
            bthci_le_scan_event_notify(BWIFI_LE_SCAN_START);
        } else {
            bthci_le_scan_event_notify(BWIFI_LE_SCAN_STOP);
        }
    } break;
    case HCI_WRITE_ADV_ENABLE:
    /* fall through */
    case HCI_LE_SET_EXT_ADV_EN:
    {
        uint8_t enable;
        STREAM_TO_UINT8(enable, data_p);
        BT_STAT_TRACE(0, "HCI_REC:LE_SET_ADV_EN:%d", enable);
        if (enable) {
            bthci_le_adv_event_notify(BWIFI_LE_ADV_START);
        }else {
            bthci_le_adv_event_notify(BWIFI_LE_ADV_STOP);
        }
    } break;
    case HCI_RESET:
        BT_STAT_TRACE(0, "HCI_REC:HCI_RESET");
        bthci_state_record_reset();
        bthci_conn_event_notify(BWIFI_BT_STATUS_DISCONNECTED);
        bthci_scan_event_notify(BWIFI_BT_BOTHSCAN_DISABLE);
        bthci_audio_event_notify(BWIFI_BT_AUDIO_NONE);
        bthci_inq_event_notify(BWIFI_BT_INQ_STOP);
        bthci_le_scan_event_notify(BWIFI_LE_SCAN_STOP);
        bthci_le_adv_event_notify(BWIFI_LE_ADV_STOP);
        bthci_le_conn_event_notify(BWIFI_LE_DISCONNECTED);
        break;
    case HCI_WRITE_VOICE_SETTINGS:
        STREAM_TO_UINT16(voice_settings, data_p);
        BT_STAT_TRACE(0, "HCI_REC:WR_VOICE %04x", voice_settings);
        break;
    case HCI_SETUP_ESCO_CONNECTION:
        voice_settings = *(uint16_t*)&buf[15];
        BT_STAT_TRACE(0, "HCI_REC:SETUP_ESCO %04x", voice_settings);
        break;
    default:
        break;
    }
}

void bthci_state_acl_tx_handler(uint16_t acl_hdr, const uint8_t *buf, uint16_t data_len)
{
    const uint8_t *data_p = buf;
    uint8_t dev_id;
    uint16_t conn_handle;
    struct bt_state_mgr_t *state_mgr = NULL;
    uint8_t packet_boundary;
    POSSIBLY_UNUSED uint16_t l2c_len, l2c_dcid;

    conn_handle = acl_hdr & 0xFFF;
    dev_id= get_ble_dev_id_by_acl_handle(conn_handle);
    if (dev_id != BT_INVALID_DEV_ID) {
        /*bypass ble handle data*/
        return;
    }

    dev_id= get_bt_dev_id_by_acl_handle(conn_handle);
    if (dev_id == BT_INVALID_DEV_ID) {
        BT_STAT_TRACE(0, "HCI_REC acl_tx warning unkonwn handle");
        return;
    }

    state_mgr = &bt_state_mgr_list[dev_id];
    packet_boundary = (acl_hdr & HCI_FLAG_PB_MASK) >> 12;
    if ((packet_boundary == 0b00) || (packet_boundary == ACL_START)) {
        STREAM_TO_UINT16(l2c_len, data_p);
        STREAM_TO_UINT16(l2c_dcid, data_p);
        if (l2c_dcid == L2CAP_SIG_CID) {
            bthci_state_l2cap_signal_handle(conn_handle, data_p, DIR_BTH2BTC);
        } else if ((l2c_dcid == state_mgr->l2cap_rem_cid_avdtp_signal) &&
            (state_mgr->l2cap_rem_cid_avdtp_signal != L2CAP_NULL_CID)) {
            bthci_state_avdtp_signal_handle(conn_handle, data_p, DIR_BTH2BTC);
        }
    }
}

static void bthci_state_record_reset(void)
{
    for (int i = 0; i < BTHCI_REC_DEV_QTY; i ++) {
        bthci_state_record_reset_dev(i);
    }
}

void bthci_state_record_rx_handler(const uint8_t *buf, uint32_t len)
{
    const uint8_t *data_p = buf;
    uint8_t pkt_type;

    STREAM_TO_UINT8(pkt_type, data_p);
    if (pkt_type == HCI_EVT_TYPE) {
        bthci_state_hci_event_handler(data_p);
    } else if (pkt_type == HCI_ACL_TYPE) {
        uint16_t acl_hdr, length;
        STREAM_TO_UINT16(acl_hdr, data_p);
        STREAM_TO_UINT16(length, data_p);
        bthci_state_acl_rx_handler(acl_hdr, data_p, length);
    }
}

void bthci_state_record_tx_handler(const uint8_t *buf, uint32_t len)
{
    const uint8_t *data_p = buf;
    uint8_t pkt_type;

    STREAM_TO_UINT8(pkt_type, data_p);
    if (pkt_type == HCI_CMD_TYPE) {
        bthci_state_hci_cmd_handler(data_p);
    } else if (pkt_type == HCI_ACL_TYPE) {
        uint16_t length, acl_hdr;
        STREAM_TO_UINT16(acl_hdr, data_p);
        STREAM_TO_UINT16(length, data_p);
        bthci_state_acl_tx_handler(acl_hdr, data_p, length);
    }
}

void bthci_state_record_init(void)
{
    bthci_state_record_reset();
    InitCQueue(&coex_sig_queue, BT_COEX_SIG_BUF_SIZE, (uint8_t *)&coex_sig_buf);

    if (!bt_coex_sema) {
        bt_coex_sema = osSemaphoreCreate(osSemaphore(bt_coex_sema), 0);
        if (bt_coex_sema == NULL) {
            BT_STAT_TRACE(0, "create bt_coex_sema fail\n");
            return;
        }
    }

    if (bt_wifi_coex_thread_id == NULL) {
        bt_wifi_coex_thread_id = osThreadCreate(osThread(bt_wifi_coex_thread), NULL);
        ASSERT(bt_wifi_coex_thread_id != NULL, "create bt_wifi_coex_thread fail");
    }
}

void bthci_state_record_deinit(void)
{
    bthci_conn_event_notify(BWIFI_BT_STATUS_SHUTDOWN);
    bthci_state_record_reset();
}