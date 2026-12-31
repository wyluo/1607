// Power on pairing and pairing after a disconnect (docs/bt_prd.md). Hooks called by BES files.
#ifndef __XZX_POWER_ON_PAIRING_H__
#define __XZX_POWER_ON_PAIRING_H__

#include <stdint.h>
#include "bta_tws_ux_api.h"

#ifdef __cplusplus
extern "C" {
#endif

void xzx_power_on_pairing_init(void);
void xzx_power_on_pairing_box_changed(bta_tws_box_state_t box_state);
void xzx_power_on_pairing_tws_changed(void);                     // TWS state or UI role
void xzx_power_on_pairing_phone_link_changed(const bt_bdaddr_t *addr, bta_tws_bt_link_event_t event,
                                             bt_ibrt_role_t role, uint8_t reason);

// TWS command, table in apps/earbuds/conn/app_ibrt_customif_cmd.cpp
void xzx_power_on_pairing_tws_cmd_send(uint8_t *p_buff, uint16_t length);
void xzx_power_on_pairing_tws_cmd_received(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

#ifdef __cplusplus
}
#endif

#endif
