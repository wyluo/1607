/**
 * @file iap2_tws_sync_manager.h
 * @brief TWS synchronization manager for IAP2 service features.
 *
 * This module provides a unified mechanism for IAP2 feature modules
 * (e.g. External Accessory, Accessory Identification) to trigger
 * TWS synchronization with controlled timing. It supports:
 *   - Immediate sync on the first event after link open
 *   - Minimum interval enforcement to prevent sync storms
 *   - Delayed sync via per-device one-shot timers when interval is too short
 *   - Automatic cleanup on link close
 *
 * @note  All functions in this module must be called under
 *        #ifdef BT_SVC_MODULE_IBRT_ENABLED guard at the call site.
 */

#ifndef __IAP2_TWS_SYNC_MANAGER_H__
#define __IAP2_TWS_SYNC_MANAGER_H__

#include <stdint.h>
#include <stdbool.h>
#include "adapter_common_type.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Identifies the origin of a TWS sync request.
 *
 * Different IAP2 features may trigger TWS sync with different policies.
 * This enum allows the manager to apply per-type behavior.
 */
typedef enum {
    IAP2_TWS_SYNC_EA_SESSION_START,   /**< Triggered by EA Session Start event */
    IAP2_TWS_SYNC_IDENT_ACCEPTED,     /**< Triggered by IdentificationAccepted event */
    IAP2_TWS_SYNC_TYPE_MAX,           /**< Boundary value, not a valid type */
} iap2_tws_sync_type_t;

/**
 * @brief Initialize the TWS sync manager.
 *
 * Creates per-device one-shot timers and resets all internal state.
 * Must be called once during IAP2 service initialization, before any
 * other iap2_tws_sync_manager_* functions are invoked.
 */
void iap2_tws_sync_manager_init(void);

/**
 * @brief Notify the manager that an IAP2 link has been opened.
 *
 * Resets the per-device sync context (first-sync flag, timestamp, address)
 * so that the next sync event on this link is treated as the first one.
 *
 * @param[in] link_info  Link information of the newly opened connection.
 */
void iap2_tws_sync_on_link_open(const iap2_link_info_t* link_info);

/**
 * @brief Notify the manager that an IAP2 link has been closed.
 *
 * Stops any running delayed-sync timer for the device and clears
 * the per-device sync context.
 *
 * @param[in] link_info  Link information of the closed connection.
 */
void iap2_tws_sync_on_link_close(const iap2_link_info_t* link_info);

/**
 * @brief Trigger a TWS sync request for the given device.
 *
 * Behavior depends on the sync @p type and internal state:
 *   - If this is the first sync since link open, perform immediate sync.
 *   - If the time since the last sync >= minimum interval, perform immediate sync.
 *   - Otherwise, start a delayed-sync timer that will fire after the
 *     configured timeout.
 *
 * The actual TWS command (APP_TWS_CMD_SYNC_IAP2_INFO) is sent only if
 * the TWS link is connected and not in the middle of a role switch.
 *
 * @param[in] type  The feature that triggers this sync.
 * @param[in] addr  Bluetooth address of the target device.
 */
void iap2_tws_sync_trigger(iap2_tws_sync_type_t type, const bt_bdaddr_t* addr);

#ifdef __cplusplus
}
#endif

#endif /* __IAP2_TWS_SYNC_MANAGER_H__ */
