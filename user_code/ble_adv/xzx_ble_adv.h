/* TW24 connectable BLE advertising: device name + TOTA service UUID, so a phone app can find the
 * earbud for OTA over TOTA v2.
 */
#ifndef __XZX_BLE_ADV_H__
#define __XZX_BLE_ADV_H__

#ifdef __cplusplus
extern "C" {
#endif

// Once, in thread context, after the BT host and BLE are initialized
void xzx_ble_adv_init(void);

#ifdef __cplusplus
}
#endif

#endif
