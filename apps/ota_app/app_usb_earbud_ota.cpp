/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * USB HID TOTA compatibility gateway. Each PC OUT report contains the HID
 * report ID, one target role byte, and a fragment of a TOTA frame. The target
 * role byte is repeated on every report while a TOTA frame is fragmented.
 * Role 'D' is handled by the Dongle OTA state machine and role 'M' is relayed
 * to the connected earbud through OTAC. In direct headset builds, role 'M'
 * aliases the existing local 'D' route; no OTAC client is required.
 *
 ****************************************************************************/
#if (defined(CFG_APP_OTAC) || defined(USB_HID_DIRECT_HEADSET_OTA_ENABLE)) && defined(USB_HID_COMMAND_ENABLE)

#include "app_usb_earbud_ota.h"

#include <string.h>
#include "app_tota.h"
#include "app_tota_cmd_code.h"
#include "app_tota_common.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "cqueue.h"
#include "hal_trace.h"
#ifdef CFG_APP_OTAC
#include "ota_app.h"
#else
#include "ota_bes.h"
#endif
#include "ota_control.h"
#include "usb_hid_app.h"

#define USB_TOTA_GATEWAY_LOG_TAG              "[USB_TOTA_GATEWAY]"
#define USB_TOTA_GATEWAY_LOG_I(str, ...)      TRACE(1, USB_TOTA_GATEWAY_LOG_TAG str, ##__VA_ARGS__)
#define USB_TOTA_GATEWAY_LOG_E(str, ...)      TRACE(0, USB_TOTA_GATEWAY_LOG_TAG " error: " str, ##__VA_ARGS__)

#define USB_TOTA_GATEWAY_RX_QUEUE_SIZE        2048
#define USB_TOTA_GATEWAY_RX_SIGNAL            0x01
#define USB_TOTA_GATEWAY_TX_QUEUE_SIZE        2048
#define USB_TOTA_GATEWAY_TX_SIGNAL            0x02
#define USB_TOTA_GATEWAY_TX_MAX_DATA_SIZE      660
#define USB_TOTA_GATEWAY_TX_CHUNK_SIZE          28
#define USB_TOTA_GATEWAY_TX_INTERVAL_MS           5
#define USB_TOTA_GATEWAY_SESSION_TIMEOUT_MS   120000
#define USB_TOTA_GATEWAY_ROLE_SIZE             1
#define USB_TOTA_GATEWAY_HID_DATA_SIZE         \
    (HID_REPORT_USB_OTA_PAYLOAD_SIZE - USB_TOTA_GATEWAY_ROLE_SIZE)
#define USB_TOTA_GATEWAY_RX_FRAME_SIZE         MAX_SPP_PACKET_SIZE

#define USB_TOTA_ROLE_DONGLE                   0x44
#define USB_TOTA_ROLE_EARBUD                   0x4D
#define USB_TOTA_ROLE_SLAVE_UNSUPPORTED        0x53

enum USB_TOTA_ROUTE_T
{
    USB_TOTA_ROUTE_NONE = 0,
    USB_TOTA_ROUTE_DONGLE,
    USB_TOTA_ROUTE_EARBUD,
};

struct __attribute__((packed)) USB_TOTA_GATEWAY_TX_HEADER_T
{
    uint16_t len;
    uint8_t release_route;
};

static uint8_t usb_tota_gateway_rx_storage[USB_TOTA_GATEWAY_RX_QUEUE_SIZE];
static CQueue usb_tota_gateway_rx_queue;
static uint8_t usb_tota_gateway_tx_storage[USB_TOTA_GATEWAY_TX_QUEUE_SIZE];
static CQueue usb_tota_gateway_tx_queue;
static uint8_t usb_tota_gateway_rx_frame[USB_TOTA_GATEWAY_RX_FRAME_SIZE];
static uint16_t usb_tota_gateway_rx_frame_len;
static uint16_t usb_tota_gateway_rx_frame_expected_len;
static osThreadId usb_tota_gateway_rx_thread_id = NULL;
static osTimerId usb_tota_gateway_session_timer_id = NULL;
static enum USB_TOTA_ROUTE_T usb_tota_gateway_route = USB_TOTA_ROUTE_NONE;
static bool usb_tota_gateway_route_claimed = false;
static bool usb_tota_gateway_initialized = false;

static void usb_tota_gateway_rx_thread(const void *argument);
static void usb_tota_gateway_session_timeout(void const *argument);
static bool usb_tota_gateway_send_ota_upstream(const uint8_t *data, uint16_t len);
static bool usb_tota_gateway_send_ota_data(uint8_t *data, uint32_t len);
static void usb_tota_gateway_process_tx_queue(void);
static bool usb_tota_gateway_get_requested_route(
    uint8_t role, enum USB_TOTA_ROUTE_T *requested);
static bool usb_tota_gateway_append_hid_data(const uint8_t *data,
                                             uint16_t len,
                                             uint16_t *complete_len);

osThreadDef(usb_tota_gateway_rx_thread, osPriorityNormal, 1, 4096,
            "usb_tota_gateway");
osTimerDef(usb_tota_gateway_session_timer, usb_tota_gateway_session_timeout);

static enum USB_TOTA_ROUTE_T usb_tota_gateway_get_route(void)
{
    uint32_t lock = int_lock();
    enum USB_TOTA_ROUTE_T route = usb_tota_gateway_route;
    int_unlock(lock);
    return route;
}

static void usb_tota_gateway_touch_session(void)
{
    if (usb_tota_gateway_session_timer_id != NULL &&
        usb_tota_gateway_get_route() != USB_TOTA_ROUTE_NONE) {
        osTimerStart(usb_tota_gateway_session_timer_id,
                     USB_TOTA_GATEWAY_SESSION_TIMEOUT_MS);
    }
}

static void usb_tota_gateway_release_route(void)
{
    uint32_t lock = int_lock();
    enum USB_TOTA_ROUTE_T route = usb_tota_gateway_route;
    bool route_claimed = usb_tota_gateway_route_claimed;
    usb_tota_gateway_route = USB_TOTA_ROUTE_NONE;
    usb_tota_gateway_route_claimed = false;
    int_unlock(lock);

    if (usb_tota_gateway_session_timer_id != NULL) {
        osTimerStop(usb_tota_gateway_session_timer_id);
    }

    lock = int_lock();
    ResetCQueue(&usb_tota_gateway_rx_queue);
    ResetCQueue(&usb_tota_gateway_tx_queue);
    usb_tota_gateway_rx_frame_len = 0;
    usb_tota_gateway_rx_frame_expected_len = 0;
    int_unlock(lock);

#ifdef CFG_APP_OTAC
    if (route_claimed && route == USB_TOTA_ROUTE_DONGLE) {
        ota_app_release_local_ota();
    } else if (route_claimed && route == USB_TOTA_ROUTE_EARBUD) {
        ota_app_clear_relay_source(usb_tota_gateway_send_ota_upstream);
    }
#else
    if (route_claimed && route == USB_TOTA_ROUTE_DONGLE) {
        ota_control_reset_env(false);
    }
#endif

    app_tota_store_reset();
    app_tota_ctrl_reset();
    tota_rx_queue_deinit();
}

static bool usb_tota_gateway_select_route(enum USB_TOTA_ROUTE_T requested)
{
    uint32_t lock = int_lock();
    bool selected = usb_tota_gateway_route == USB_TOTA_ROUTE_NONE ||
                    usb_tota_gateway_route == requested;
    if (usb_tota_gateway_route == USB_TOTA_ROUTE_NONE) {
        usb_tota_gateway_route = requested;
        usb_tota_gateway_route_claimed = false;
    }
    int_unlock(lock);

    if (selected) {
        usb_tota_gateway_touch_session();
    }
    return selected;
}

static bool usb_tota_gateway_claim_selected_route(void)
{
    uint32_t lock = int_lock();
    enum USB_TOTA_ROUTE_T route = usb_tota_gateway_route;
    bool route_claimed = usb_tota_gateway_route_claimed;
    int_unlock(lock);

    if (route == USB_TOTA_ROUTE_NONE) {
        return false;
    }
    if (route_claimed) {
        return true;
    }

#ifdef CFG_APP_OTAC
    bool acquired = false;
    if (route == USB_TOTA_ROUTE_DONGLE) {
        acquired = ota_app_try_claim_local_ota();
    } else if (route == USB_TOTA_ROUTE_EARBUD) {
        acquired = ota_app_set_relay_source(
            usb_tota_gateway_send_ota_upstream);
    }

#else
    bool acquired = route == USB_TOTA_ROUTE_DONGLE &&
                    !app_is_in_ota_mode() && !ota_is_in_progress();
#endif

    bool keep_acquired = false;
    if (acquired) {
        lock = int_lock();
        if (usb_tota_gateway_route == route &&
            !usb_tota_gateway_route_claimed) {
            usb_tota_gateway_route_claimed = true;
            keep_acquired = true;
        }
        int_unlock(lock);
    }

#ifdef CFG_APP_OTAC
    if (acquired && !keep_acquired) {
        if (route == USB_TOTA_ROUTE_DONGLE) {
            ota_app_release_local_ota();
        } else {
            ota_app_clear_relay_source(usb_tota_gateway_send_ota_upstream);
        }
    }
#endif
    return keep_acquired;
}

static bool usb_tota_gateway_is_apply_response(const uint8_t *data,
                                                uint32_t len)
{
    return data != NULL && len > 0 && data[0] == OTA_RSP_IMAGE_APPLY;
}

static bool usb_tota_gateway_send_ota_data(uint8_t *data, uint32_t len)
{
    if (data == NULL || len == 0 ||
        len > USB_TOTA_GATEWAY_TX_MAX_DATA_SIZE) {
        return false;
    }

    USB_TOTA_GATEWAY_LOG_I(" send OTA data len=%d", (int)len);
    /*
     * Keep each app_tota_send_data() call within the USB OTA payload size.
     * Otherwise app_tota_send_data() emits a continuation without a fresh
     * OP_TOTA_OTA header, while the PC tool expects every HID report to be a
     * complete TOTA command.
     */
    while (len > USB_TOTA_GATEWAY_TX_CHUNK_SIZE) {
        if (!app_tota_send_data(OP_TOTA_OTA, data,
                                USB_TOTA_GATEWAY_TX_CHUNK_SIZE)) {
            return false;
        }

        data += USB_TOTA_GATEWAY_TX_CHUNK_SIZE;
        len -= USB_TOTA_GATEWAY_TX_CHUNK_SIZE;
    }

    return app_tota_send_data(OP_TOTA_OTA, data, len);
}

static bool usb_tota_gateway_send_ota_upstream(const uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0 ||
        len > USB_TOTA_GATEWAY_TX_MAX_DATA_SIZE) {
        USB_TOTA_GATEWAY_LOG_E("invalid upstream OTA len=%u",
                               (unsigned int)len);
        return false;
    }

    struct USB_TOTA_GATEWAY_TX_HEADER_T header;
    header.len = len;
    header.release_route = usb_tota_gateway_is_apply_response(data, len);
    if (header.release_route &&
        usb_tota_gateway_get_route() == USB_TOTA_ROUTE_DONGLE) {
        bool sent = usb_tota_gateway_send_ota_data((uint8_t *)data, len);
        if (sent) {
            usb_tota_gateway_touch_session();
        }
        usb_tota_gateway_release_route();
        return sent;
    }

    uint32_t record_len = sizeof(header) + len;
    uint32_t lock = int_lock();
    int available = AvailableOfCQueue(&usb_tota_gateway_tx_queue);
    if (available < (int)record_len) {
        int_unlock(lock);
        USB_TOTA_GATEWAY_LOG_E("tx queue overflow available=%d len=%u",
                               available, (unsigned int)len);
        usb_tota_gateway_release_route();
        return false;
    }

    int32_t ret = EnCQueue(&usb_tota_gateway_tx_queue,
                           (CQItemType *)&header, sizeof(header));
    if (ret == CQ_OK) {
        ret = EnCQueue(&usb_tota_gateway_tx_queue, (CQItemType *)data, len);
    }
    int_unlock(lock);
    if (ret != CQ_OK) {
        USB_TOTA_GATEWAY_LOG_E("enqueue upstream OTA failed len=%u",
                               (unsigned int)len);
        usb_tota_gateway_release_route();
        return false;
    }

    usb_tota_gateway_touch_session();
    osSignalSet(usb_tota_gateway_rx_thread_id,
                USB_TOTA_GATEWAY_TX_SIGNAL);
    return true;
}

static void usb_tota_gateway_send_local_ota_response(uint8_t *data,
                                                      uint32_t len)
{
    if (len > UINT16_MAX) {
        USB_TOTA_GATEWAY_LOG_E("local OTA response too long len=%u",
                               (unsigned int)len);
        return;
    }
    (void)usb_tota_gateway_send_ota_upstream(data, (uint16_t)len);
}

static void usb_tota_gateway_send_route_error(
    APP_TOTA_CMD_RET_STATUS_E status)
{
    app_tota_send_rsp(OP_TOTA_OTA, status, NULL, 0);
}

void app_usb_earbud_ota_handle_tota_ota(uint8_t *data, uint32_t len)
{
    if (data == NULL || len == 0 || len > UINT16_MAX) {
        usb_tota_gateway_send_route_error(TOTA_PARAMETER_LENGTH_TOO_SHORT);
        return;
    }

    enum USB_TOTA_ROUTE_T route = usb_tota_gateway_get_route();
    if (route == USB_TOTA_ROUTE_NONE) {
        USB_TOTA_GATEWAY_LOG_E("OTA packet has no target role");
        usb_tota_gateway_send_route_error(TOTA_INVALID_DATA_PACKET);
        return;
    }

    if (!usb_tota_gateway_claim_selected_route()) {
        USB_TOTA_GATEWAY_LOG_E("OTA target is not ready route=%d",
                               (int)route);
        usb_tota_gateway_send_route_error(TOTA_CMD_HANDLING_FAILED);
        usb_tota_gateway_release_route();
        return;
    }

    usb_tota_gateway_touch_session();
    if (route == USB_TOTA_ROUTE_DONGLE) {
        ota_control_register_transmitter(
            usb_tota_gateway_send_local_ota_response);
        ota_control_handle_received_data(data, false, (uint16_t)len);
        return;
    }

#ifdef CFG_APP_OTAC
    if (!ota_app_is_relay_source(usb_tota_gateway_send_ota_upstream) ||
        !ota_app_relay_packet(usb_tota_gateway_send_ota_upstream,
                              data, (uint16_t)len)) {
        USB_TOTA_GATEWAY_LOG_E("OTAC relay failed len=%u",
                               (unsigned int)len);
        usb_tota_gateway_release_route();
        usb_tota_gateway_send_route_error(TOTA_CMD_HANDLING_FAILED);
    }
#endif
}

bool app_usb_earbud_ota_send_tota_frame(uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0 ||
        len > HID_REPORT_USB_OTA_PAYLOAD_SIZE) {
        return false;
    }

    USB_TOTA_GATEWAY_LOG_I(" HID TX complete TOTA frame len=%d", (int)len);
    app_usb_hid_ota_send_data(data, len);
    osDelay(USB_TOTA_GATEWAY_TX_INTERVAL_MS);
    return true;
}

static void usb_tota_gateway_receive_hid_report(uint8_t *data, uint16_t len)
{
    if (data == NULL || len != HID_REPORT_USB_OTA_PAYLOAD_SIZE) {
        USB_TOTA_GATEWAY_LOG_E("invalid HID payload len=%d", len);
        return;
    }

    USB_TOTA_GATEWAY_LOG_I(" HID RX callback len=%d bytes=%02x %02x %02x %02x %02x %02x %02x %02x",
                           (int)len, (unsigned int)data[0],
                           (unsigned int)data[1], (unsigned int)data[2],
                           (unsigned int)data[3], (unsigned int)data[4],
                           (unsigned int)data[5], (unsigned int)data[6],
                           (unsigned int)data[7]);

    uint32_t lock = int_lock();
    int32_t ret = EnCQueue(&usb_tota_gateway_rx_queue, data, len);
    int_unlock(lock);
    if (ret != CQ_OK) {
        USB_TOTA_GATEWAY_LOG_E("rx queue overflow available=%d",
                               AvailableOfCQueue(
                                   &usb_tota_gateway_rx_queue));
        lock = int_lock();
        ResetCQueue(&usb_tota_gateway_rx_queue);
        int_unlock(lock);
        usb_tota_gateway_release_route();
        return;
    }

    lock = int_lock();
    uint16_t queued = LengthOfCQueue(&usb_tota_gateway_rx_queue);
    uint16_t free_len = AvailableOfCQueue(&usb_tota_gateway_rx_queue);
    int_unlock(lock);
    int32_t signal_ret = osSignalSet(usb_tota_gateway_rx_thread_id,
                                     USB_TOTA_GATEWAY_RX_SIGNAL);
    USB_TOTA_GATEWAY_LOG_I(" HID RX queued ret=%d queued=%d free=%d signal_prev_or_err=%d",
                           (int)ret, (int)queued, (int)free_len, (int)signal_ret);
}

static bool usb_tota_gateway_get_requested_route(
    uint8_t role, enum USB_TOTA_ROUTE_T *requested)
{
    if (requested == NULL) {
        return false;
    }

    if (role == USB_TOTA_ROLE_DONGLE) {
        *requested = USB_TOTA_ROUTE_DONGLE;
    } else if (role == USB_TOTA_ROLE_EARBUD) {
#ifdef USB_HID_DIRECT_HEADSET_OTA_ENABLE
        *requested = USB_TOTA_ROUTE_DONGLE;
#else
        *requested = USB_TOTA_ROUTE_EARBUD;
#endif
    } else if (role == USB_TOTA_ROLE_SLAVE_UNSUPPORTED) {
        USB_TOTA_GATEWAY_LOG_E("slave role is not supported");
        usb_tota_gateway_send_route_error(TOTA_INVALID_DATA_PACKET);
        return false;
    } else {
        USB_TOTA_GATEWAY_LOG_E("invalid target role=0x%02x",
                               (unsigned int)role);
        usb_tota_gateway_send_route_error(TOTA_INVALID_DATA_PACKET);
        return false;
    }
    return true;
}

static bool usb_tota_gateway_append_hid_data(const uint8_t *data,
                                             uint16_t len,
                                             uint16_t *complete_len)
{
    if (data == NULL || len == 0 || complete_len == NULL) {
        return false;
    }

    *complete_len = 0;

    if (usb_tota_gateway_rx_frame_len == 0 &&
        len >= TOTA_HEAD_SIZE && memcmp(data, TOTA_HEAD, TOTA_HEAD_SIZE)) {
        USB_TOTA_GATEWAY_LOG_E("invalid TOTA head in HID fragment");
        return false;
    }

    if (usb_tota_gateway_rx_frame_len >= USB_TOTA_GATEWAY_RX_FRAME_SIZE) {
        USB_TOTA_GATEWAY_LOG_E("TOTA reassembly buffer is full");
        return false;
    }

    uint16_t copy_len = len;
    if (usb_tota_gateway_rx_frame_expected_len != 0) {
        if (usb_tota_gateway_rx_frame_len >=
            usb_tota_gateway_rx_frame_expected_len) {
            return false;
        }
        uint16_t remaining = usb_tota_gateway_rx_frame_expected_len -
                             usb_tota_gateway_rx_frame_len;
        if (copy_len > remaining) {
            copy_len = remaining;
        }
    }

    if (copy_len > USB_TOTA_GATEWAY_RX_FRAME_SIZE -
                   usb_tota_gateway_rx_frame_len) {
        return false;
    }

    memcpy(usb_tota_gateway_rx_frame + usb_tota_gateway_rx_frame_len,
           data, copy_len);
    usb_tota_gateway_rx_frame_len += copy_len;

    if (usb_tota_gateway_rx_frame_expected_len == 0 &&
        usb_tota_gateway_rx_frame_len >= TOTA_HEAD_SIZE + TOTA_LEN_SIZE) {
        uint32_t payload_len = 0;
        memcpy(&payload_len,
               usb_tota_gateway_rx_frame + TOTA_PACKET_LEN_OFFSET,
               sizeof(payload_len));
        if (payload_len < TOTA_DATA_HEAD_SIZE ||
            payload_len > USB_TOTA_GATEWAY_RX_FRAME_SIZE -
                          TOTA_PACKET_VERIFY_SIZE) {
            USB_TOTA_GATEWAY_LOG_E("invalid TOTA payload len=%u",
                                   (unsigned int)payload_len);
            return false;
        }
        uint32_t total_len = TOTA_PACKET_TOTAL_SIZE(payload_len);
        usb_tota_gateway_rx_frame_expected_len = (uint16_t)total_len;
        USB_TOTA_GATEWAY_LOG_I(" RX TOTA expected len=%d",
                               (int)usb_tota_gateway_rx_frame_expected_len);
    }

    if (usb_tota_gateway_rx_frame_expected_len != 0 &&
        usb_tota_gateway_rx_frame_len >=
            usb_tota_gateway_rx_frame_expected_len) {
        *complete_len = usb_tota_gateway_rx_frame_expected_len;
    }
    return true;
}

static void usb_tota_gateway_process_queue(void)
{
    while (true) {
        uint8_t report[HID_REPORT_USB_OTA_PAYLOAD_SIZE];
        uint32_t lock = int_lock();
        uint16_t available = LengthOfCQueue(&usb_tota_gateway_rx_queue);
        if (available < sizeof(report)) {
            USB_TOTA_GATEWAY_LOG_I(" RX worker incomplete available=%d need=%d",
                                   (int)available, (int)sizeof(report));
            int_unlock(lock);
            break;
        }
        DeCQueue(&usb_tota_gateway_rx_queue, report, sizeof(report));
        int_unlock(lock);

        USB_TOTA_GATEWAY_LOG_I(" RX worker report role=%02x bytes=%02x %02x %02x %02x %02x %02x %02x",
                               (unsigned int)report[0],
                               (unsigned int)report[1], (unsigned int)report[2],
                               (unsigned int)report[3], (unsigned int)report[4],
                               (unsigned int)report[5], (unsigned int)report[6],
                               (unsigned int)report[7]);

        enum USB_TOTA_ROUTE_T requested = USB_TOTA_ROUTE_NONE;
        if (!usb_tota_gateway_get_requested_route(report[0], &requested)) {
            usb_tota_gateway_release_route();
            continue;
        }

        if (!usb_tota_gateway_select_route(requested)) {
            USB_TOTA_GATEWAY_LOG_E("route switch rejected requested=%d active=%d",
                                   (int)requested,
                                   (int)usb_tota_gateway_get_route());
            usb_tota_gateway_send_route_error(TOTA_CMD_HANDLING_FAILED);
            usb_tota_gateway_release_route();
            continue;
        }

        uint16_t frame_len = 0;
        if (!usb_tota_gateway_append_hid_data(
                report + USB_TOTA_GATEWAY_ROLE_SIZE,
                USB_TOTA_GATEWAY_HID_DATA_SIZE, &frame_len)) {
            usb_tota_gateway_release_route();
            continue;
        }

        USB_TOTA_GATEWAY_LOG_I(" RX worker fragment stored=%d expected=%d",
                               (int)usb_tota_gateway_rx_frame_len,
                               (int)usb_tota_gateway_rx_frame_expected_len);
        if (frame_len != 0) {
            USB_TOTA_GATEWAY_LOG_I(" RX worker dispatch TOTA frame_len=%d",
                                   (int)frame_len);
            app_tota_handle_received_data(usb_tota_gateway_rx_frame,
                                          frame_len);
            USB_TOTA_GATEWAY_LOG_I(" RX worker dispatch returned");
            usb_tota_gateway_rx_frame_len = 0;
            usb_tota_gateway_rx_frame_expected_len = 0;
        }
    }
}

static void usb_tota_gateway_process_tx_queue(void)
{
    while (true) {
        struct USB_TOTA_GATEWAY_TX_HEADER_T header;
        uint8_t data[USB_TOTA_GATEWAY_TX_MAX_DATA_SIZE];
        uint32_t lock = int_lock();
        uint16_t available = LengthOfCQueue(&usb_tota_gateway_tx_queue);
        if (available < sizeof(header)) {
            int_unlock(lock);
            break;
        }

        PeekCQueueToBuf(&usb_tota_gateway_tx_queue,
                        (CQItemType *)&header, sizeof(header));
        if (header.len == 0 ||
            header.len > USB_TOTA_GATEWAY_TX_MAX_DATA_SIZE) {
            ResetCQueue(&usb_tota_gateway_tx_queue);
            int_unlock(lock);
            USB_TOTA_GATEWAY_LOG_E("invalid queued OTA len=%d",
                                   (int)header.len);
            usb_tota_gateway_release_route();
            break;
        }

        uint32_t record_len = sizeof(header) + header.len;
        if (available < record_len) {
            int_unlock(lock);
            break;
        }
        DeCQueue(&usb_tota_gateway_tx_queue, NULL, sizeof(header));
        DeCQueue(&usb_tota_gateway_tx_queue, data, header.len);
        int_unlock(lock);

        bool sent = usb_tota_gateway_send_ota_data(data, header.len);

        if (!sent) {
            usb_tota_gateway_release_route();
            break;
        }
        usb_tota_gateway_touch_session();
        if (header.release_route) {
            usb_tota_gateway_release_route();
            break;
        }
    }
}

static void usb_tota_gateway_rx_thread(const void *argument)
{
    (void)argument;
    USB_TOTA_GATEWAY_LOG_I(" RX worker started");
    while (true) {
        osEvent evt = osSignalWait(0, osWaitForever);
        USB_TOTA_GATEWAY_LOG_I(" RX worker event status=%d signals=0x%x",
                               (int)evt.status,
                               (unsigned int)evt.value.signals);
        if (evt.status == osEventSignal) {
            if (evt.value.signals & USB_TOTA_GATEWAY_RX_SIGNAL) {
                usb_tota_gateway_process_queue();
            }
            if (evt.value.signals & USB_TOTA_GATEWAY_TX_SIGNAL) {
                usb_tota_gateway_process_tx_queue();
            }
        }
    }
}

static void usb_tota_gateway_session_timeout(void const *argument)
{
    (void)argument;
    USB_TOTA_GATEWAY_LOG_E("session timeout route=%d",
                           (int)usb_tota_gateway_get_route());
    usb_tota_gateway_release_route();
}

void app_usb_earbud_ota_init(void)
{
    if (usb_tota_gateway_initialized) {
        return;
    }

    InitCQueue(&usb_tota_gateway_rx_queue,
               USB_TOTA_GATEWAY_RX_QUEUE_SIZE,
               (CQItemType *)usb_tota_gateway_rx_storage);
    InitCQueue(&usb_tota_gateway_tx_queue,
               USB_TOTA_GATEWAY_TX_QUEUE_SIZE,
               (CQItemType *)usb_tota_gateway_tx_storage);
    usb_tota_gateway_session_timer_id =
        osTimerCreate(osTimer(usb_tota_gateway_session_timer),
                      osTimerOnce, NULL);
    ASSERT(usb_tota_gateway_session_timer_id,
           "create USB TOTA session timer failed");
    usb_tota_gateway_rx_thread_id =
        osThreadCreate(osThread(usb_tota_gateway_rx_thread), NULL);
    ASSERT(usb_tota_gateway_rx_thread_id,
           "create USB TOTA gateway thread failed");

    tota_common_init();
    tota_set_connect_status(TOTA_CONNECTED);
    tota_set_connect_path(APP_TOTA_VIA_USB);
    app_usb_hid_ota_receive_data_register(
        usb_tota_gateway_receive_hid_report);
    usb_tota_gateway_initialized = true;
    USB_TOTA_GATEWAY_LOG_I(" initialized roles D/M, slave rejected");
}

#endif /* USB HID TOTA gateway */
