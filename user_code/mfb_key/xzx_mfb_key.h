// MFB key functions (docs/key_func.md). Hooks called by BES files.
#ifndef __XZX_MFB_KEY_H__
#define __XZX_MFB_KEY_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Replaces the BES key table. App thread, the first call samples GPIO34 for about 50 ms
void xzx_mfb_key_init(void);

// A2DP stream of a phone started
void xzx_mfb_key_music_started(void);

// TWS command, table in apps/earbuds/conn/app_ibrt_customif_cmd.cpp
void xzx_mfb_key_tws_cmd_send(uint8_t *p_buff, uint16_t length);
void xzx_mfb_key_tws_cmd_received(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

#ifdef __cplusplus
}
#endif

#endif
