/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 ****************************************************************************/
#ifndef __APP_USB_EARBUD_OTA_H__
#define __APP_USB_EARBUD_OTA_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if (defined(CFG_APP_OTAC) || defined(USB_HID_DIRECT_HEADSET_OTA_ENABLE)) && defined(USB_HID_COMMAND_ENABLE)
void app_usb_earbud_ota_init(void);
void app_usb_earbud_ota_handle_tota_ota(uint8_t *data, uint32_t len);
bool app_usb_earbud_ota_send_tota_frame(uint8_t *data, uint16_t len);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __APP_USB_EARBUD_OTA_H__ */
