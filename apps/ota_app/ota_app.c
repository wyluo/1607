/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * End-to-end OTA relay based on the VIVO MOTA/OTAC bridge. The relay keeps
 * OTA ownership at the final target: it does not parse the command stream,
 * write a local backup image, or create a second OTA transaction.
 *
 ****************************************************************************/
#ifdef CFG_APP_OTAC

#include "ota_app.h"

#include <string.h>
#include "app_ble_otac.h"
#include "app_usb_earbud_ota.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "ota_bes.h"
#include "ota_control.h"

#define OTA_APP_LOG_TAG                         "[OTA_RELAY]"
#define OTA_APP_LOG_I(str, ...)                 TRACE(0, OTA_APP_LOG_TAG str, ##__VA_ARGS__)
#define OTA_APP_LOG_D(str, ...)                 TRACE(1, OTA_APP_LOG_TAG str, ##__VA_ARGS__)
#define OTA_APP_LOG_E(str, ...)                 TRACE(0, OTA_APP_LOG_TAG " error: " str, ##__VA_ARGS__)

#define OTA_APP_INVALID_CONIDX                  0xFF
#define OTA_APP_DEFAULT_ATT_MTU                 23
#define OTA_APP_ATT_WRITE_OVERHEAD              3
#define OTA_APP_TX_PENDING_MAX                  5
#define OTA_APP_TX_WAIT_INTERVAL_MS             2
#define OTA_APP_TX_WAIT_COUNT                   500
#define OTA_APP_SESSION_IDLE_TIMEOUT_MS         120000
#define OTA_APP_TLV_LENGTH_MASK                 0x3FF

struct ota_app_env {
    bool initialized;
    bool target_ready;
    bool local_ota_reserved;
    uint8_t conidx;
    uint8_t tx_pending;
    uint16_t target_mtu;
    uint32_t last_activity_tick;
    osTimerId session_timer_id;
    ota_app_upstream_transmit_t upstream_transmit;
    app_otac_event_cb_t otac_cb;
};

static struct ota_app_env ota_app_env;

static void ota_app_session_timeout(void const *argument);
osTimerDef(ota_app_session_timer, ota_app_session_timeout);

static void ota_app_touch_session(void)
{
    uint32_t lock = int_lock();
    bool active = ota_app_env.upstream_transmit != NULL;
    if (active) {
        ota_app_env.last_activity_tick = hal_sys_timer_get();
    }
    int_unlock(lock);

    if (active && ota_app_env.session_timer_id != NULL) {
        osTimerStart(ota_app_env.session_timer_id,
                     OTA_APP_SESSION_IDLE_TIMEOUT_MS);
    }
}

static void ota_app_session_timeout(void const *argument)
{
    (void)argument;

    uint32_t restart_ms = 0;
    bool expired = false;
    uint32_t now = hal_sys_timer_get();
    uint32_t timeout_ticks = MS_TO_HWTICKS(OTA_APP_SESSION_IDLE_TIMEOUT_MS);

    uint32_t lock = int_lock();
    if (ota_app_env.upstream_transmit != NULL) {
        uint32_t elapsed = now - ota_app_env.last_activity_tick;
        if (elapsed >= timeout_ticks) {
            ota_app_env.upstream_transmit = NULL;
            ota_app_env.tx_pending = 0;
            expired = true;
        } else {
            restart_ms = HWTICKS_TO_MS(timeout_ticks - elapsed) + 1;
        }
    }
    int_unlock(lock);

    if (expired) {
        OTA_APP_LOG_E("relay session idle timeout");
    } else if (restart_ms && ota_app_env.session_timer_id != NULL) {
        osTimerStart(ota_app_env.session_timer_id, restart_ms);
    }
}

static bool ota_app_is_complete_tlv(const uint8_t *data, uint16_t len,
                                    uint8_t packet_type)
{
    if (data == NULL || len < OTA_TLV_PACKET_HEADER_LEN ||
        data[0] != packet_type) {
        return false;
    }

    uint32_t length_and_rfu = 0;
    memcpy(&length_and_rfu, data + sizeof(uint8_t),
           sizeof(length_and_rfu));
    uint16_t payload_len = length_and_rfu & OTA_APP_TLV_LENGTH_MASK;
    return len == OTA_TLV_PACKET_HEADER_LEN + payload_len;
}

static void ota_app_connected(uint8_t conidx)
{
    OTA_APP_LOG_D(" BLE connected conidx=%d, wait for eligible OTA target",
                  conidx);
}

static void ota_app_disconnected(uint8_t conidx)
{
    uint32_t lock = int_lock();
    if (ota_app_env.conidx != conidx) {
        int_unlock(lock);
        return;
    }

    ota_app_env.target_ready = false;
    ota_app_env.conidx = OTA_APP_INVALID_CONIDX;
    ota_app_env.target_mtu = OTA_APP_DEFAULT_ATT_MTU;
    ota_app_env.tx_pending = 0;
    ota_app_env.upstream_transmit = NULL;
    int_unlock(lock);
    OTA_APP_LOG_I(" target disconnected conidx=%d", conidx);
}

static void ota_app_mtu_changed(uint8_t conidx, uint16_t mtu)
{
    uint32_t lock = int_lock();
    if (ota_app_env.conidx == conidx && mtu > OTA_APP_ATT_WRITE_OVERHEAD) {
        ota_app_env.target_mtu = mtu;
    }
    int_unlock(lock);
    OTA_APP_LOG_D(" target mtu conidx=%d mtu=%d", conidx, mtu);
}

static void ota_app_discover_done(uint8_t conidx, uint16_t mtu)
{
    uint32_t lock = int_lock();
    if (ota_app_env.target_ready && ota_app_env.conidx != conidx) {
        int_unlock(lock);
        OTA_APP_LOG_I(" ignore additional OTA target conidx=%d", conidx);
        return;
    }

    ota_app_env.conidx = conidx;
    ota_app_env.target_ready = true;
    ota_app_env.target_mtu = mtu > OTA_APP_ATT_WRITE_OVERHEAD ?
                             mtu : OTA_APP_DEFAULT_ATT_MTU;
    ota_app_env.tx_pending = 0;
    int_unlock(lock);
    OTA_APP_LOG_I(" target OTA service ready conidx=%d mtu=%d", conidx,
                  ota_app_env.target_mtu);
}

static void ota_app_notification_disabled(uint8_t conidx)
{
    uint32_t lock = int_lock();
    if (ota_app_env.conidx != conidx) {
        int_unlock(lock);
        return;
    }

    ota_app_env.target_ready = false;
    ota_app_env.upstream_transmit = NULL;
    int_unlock(lock);
    OTA_APP_LOG_I(" target notifications disabled conidx=%d", conidx);
}

static void ota_app_tx_done(uint8_t conidx, uint8_t err_code)
{
    uint32_t lock = int_lock();
    if (ota_app_env.conidx == conidx && ota_app_env.tx_pending > 0) {
        ota_app_env.tx_pending--;
    }
    int_unlock(lock);

    if (err_code) {
        OTA_APP_LOG_E("target tx done conidx=%d err=%d", conidx, err_code);
    }
}

static void ota_app_rx_data(uint8_t conidx, const uint8_t *data, uint16_t len)
{
    ota_app_upstream_transmit_t transmit = NULL;

    uint32_t lock = int_lock();
    if (ota_app_env.target_ready && ota_app_env.conidx == conidx) {
        transmit = ota_app_env.upstream_transmit;
    }
    int_unlock(lock);

    if (transmit == NULL || data == NULL || len == 0) {
        OTA_APP_LOG_E("drop target response conidx=%d len=%d", conidx, len);
        return;
    }

    if (!transmit(data, len)) {
        OTA_APP_LOG_E("upstream tx failed len=%d", len);
    }

    ota_app_touch_session();

    /* Apply is only a relay-session boundary; the TLV remains untouched. */
    if (ota_app_is_complete_tlv(data, len, OTA_RSP_IMAGE_APPLY)) {
        ota_app_clear_relay_source(transmit);
    }
}

bool ota_app_try_claim_local_ota(void)
{
    uint32_t lock = int_lock();
    bool available = !ota_app_env.local_ota_reserved &&
                     ota_app_env.upstream_transmit == NULL &&
                     !app_is_in_ota_mode();
    if (available) {
        ota_app_env.local_ota_reserved = true;
    }
    int_unlock(lock);

    if (!available) {
        OTA_APP_LOG_E("cannot reserve local OTA: relay/local OTA busy");
    }
    return available;
}

void ota_app_release_local_ota(void)
{
    uint32_t lock = int_lock();
    ota_app_env.local_ota_reserved = false;
    int_unlock(lock);
}

bool ota_app_set_relay_source(ota_app_upstream_transmit_t transmit)
{
    if (transmit == NULL) {
        return false;
    }

    uint32_t lock = int_lock();
    bool available = ota_app_env.target_ready &&
                     !ota_app_env.local_ota_reserved &&
                     !app_is_in_ota_mode() &&
                     !ota_is_in_progress() &&
                     (ota_app_env.upstream_transmit == NULL ||
                      ota_app_env.upstream_transmit == transmit);
    if (available) {
        ota_app_env.upstream_transmit = transmit;
    }
    int_unlock(lock);

    if (!available) {
        OTA_APP_LOG_E("cannot select upstream: target/local OTA busy");
    } else {
        ota_app_touch_session();
    }
    return available;
}

void ota_app_clear_relay_source(ota_app_upstream_transmit_t transmit)
{
    uint32_t lock = int_lock();
    if (ota_app_env.upstream_transmit == transmit) {
        ota_app_env.upstream_transmit = NULL;
    }
    int_unlock(lock);
}

bool ota_app_is_relay_source(ota_app_upstream_transmit_t transmit)
{
    uint32_t lock = int_lock();
    bool active = transmit != NULL && ota_app_env.upstream_transmit == transmit;
    int_unlock(lock);
    return active;
}

bool ota_app_is_relay_active(void)
{
    uint32_t lock = int_lock();
    bool active = ota_app_env.upstream_transmit != NULL;
    int_unlock(lock);
    return active;
}

bool ota_app_relay_packet(ota_app_upstream_transmit_t transmit,
                          const uint8_t *data, uint16_t len)
{
    if (transmit == NULL || data == NULL || len == 0 ||
        !ota_app_is_relay_source(transmit)) {
        return false;
    }

    uint8_t conidx = OTA_APP_INVALID_CONIDX;
    uint16_t target_mtu = OTA_APP_DEFAULT_ATT_MTU;
    uint32_t wait_count = 0;
    bool reserved = false;

    while (!reserved) {
        uint32_t lock = int_lock();
        if (!ota_app_env.target_ready ||
            ota_app_env.upstream_transmit != transmit) {
            int_unlock(lock);
            return false;
        }
        conidx = ota_app_env.conidx;
        target_mtu = ota_app_env.target_mtu;
        if (ota_app_env.tx_pending < OTA_APP_TX_PENDING_MAX) {
            ota_app_env.tx_pending++;
            reserved = true;
        }
        int_unlock(lock);

        if (!reserved) {
            if (wait_count++ >= OTA_APP_TX_WAIT_COUNT) {
                OTA_APP_LOG_E("target tx window timeout");
                return false;
            }
            osDelay(OTA_APP_TX_WAIT_INTERVAL_MS);
        }
    }

    if (target_mtu <= OTA_APP_ATT_WRITE_OVERHEAD) {
        uint32_t lock = int_lock();
        if (ota_app_env.tx_pending > 0) {
            ota_app_env.tx_pending--;
        }
        int_unlock(lock);
        OTA_APP_LOG_E("invalid target mtu=%d", target_mtu);
        return false;
    }

    uint16_t payload_max = target_mtu - OTA_APP_ATT_WRITE_OVERHEAD;
    if (conidx == OTA_APP_INVALID_CONIDX || len > payload_max ||
        !app_otac_send_data_via_write_command(conidx, (uint8_t *)data, len)) {
        uint32_t lock = int_lock();
        if (ota_app_env.tx_pending > 0) {
            ota_app_env.tx_pending--;
        }
        int_unlock(lock);
        OTA_APP_LOG_E("target tx failed conidx=%d len=%d max=%d",
                      conidx, len, payload_max);
        return false;
    }

    ota_app_touch_session();
    return true;
}

void ota_app_init(void)
{
    if (ota_app_env.initialized) {
        return;
    }

    ota_app_env.conidx = OTA_APP_INVALID_CONIDX;
    ota_app_env.target_mtu = OTA_APP_DEFAULT_ATT_MTU;
    ota_app_env.session_timer_id =
        osTimerCreate(osTimer(ota_app_session_timer), osTimerOnce, NULL);
    ASSERT(ota_app_env.session_timer_id,
           "create OTA relay session timer failed");
    ota_app_env.otac_cb.otac_connected_done_cb = ota_app_connected;
    ota_app_env.otac_cb.otac_disconnected_done_cb = ota_app_disconnected;
    ota_app_env.otac_cb.otac_mtu_exchanged_done_cb = ota_app_mtu_changed;
    ota_app_env.otac_cb.otac_discover_done_cb = ota_app_discover_done;
    ota_app_env.otac_cb.otac_notification_disabled_cb =
        ota_app_notification_disabled;
    ota_app_env.otac_cb.otac_data_received_cb = ota_app_rx_data;
    ota_app_env.otac_cb.otac_tx_done_cb = ota_app_tx_done;
    app_otac_register_callback(&ota_app_env.otac_cb);
    /* Dongle products do not call app_ble_mgr_init(). */
    app_ble_otac_init();

#if defined(USB_HID_COMMAND_ENABLE)
    app_usb_earbud_ota_init();
#endif

    ota_app_env.initialized = true;
    OTA_APP_LOG_I(" initialized");
}

#endif /* CFG_APP_OTAC */
