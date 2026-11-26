/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 ****************************************************************************/
#ifndef __OTA_APP_H__
#define __OTA_APP_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CFG_APP_OTAC

typedef bool (*ota_app_upstream_transmit_t)(const uint8_t *data, uint16_t len);

void ota_app_init(void);

bool ota_app_try_claim_local_ota(void);
void ota_app_release_local_ota(void);
bool ota_app_set_relay_source(ota_app_upstream_transmit_t transmit);
void ota_app_clear_relay_source(ota_app_upstream_transmit_t transmit);
bool ota_app_is_relay_source(ota_app_upstream_transmit_t transmit);
bool ota_app_is_relay_active(void);
bool ota_app_relay_packet(ota_app_upstream_transmit_t transmit,
                          const uint8_t *data, uint16_t len);

#endif /* CFG_APP_OTAC */

#ifdef __cplusplus
}
#endif

#endif /* __OTA_APP_H__ */
