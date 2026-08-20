#ifndef __APP_BIXBYVOICE_HANDLE_H
#define __APP_BIXBYVOICE_HANDLE_H

#ifdef SV_ENCODE_USE_SBC
#include "voice_sbc.h"

#define VOB_VOICE_ENCODED_DATA_FRAME_SIZE   VOICE_SBC_ENCODED_DATA_SIZE_PER_FRAME
#define VOB_VOICE_CAPTURE_FRAME_CNT         ((uint8_t)(VOICE_SBC_CAPTURE_INTERVAL_IN_MS / VOICE_SBC_FRAME_PERIOD_IN_MS))
#else /// SV_ENCODE_USE_OPUS
#include "voice_opus.h"

#define VOB_VOICE_ENCODED_DATA_FRAME_SIZE   0
#define VOB_VOICE_CAPTURE_FRAME_CNT         0
#endif /// #ifdef SV_ENCODE_USE_SBC

#define VOB_VOICE_XFER_CHUNK_SIZE   (VOB_VOICE_ENCODED_DATA_FRAME_SIZE * VOB_VOICE_CAPTURE_FRAME_CNT)

#ifdef __cplusplus
extern "C" {
#endif

void app_bixby_voice_start_stream(uint32_t readOffset, uint8_t device_id);
void app_bixby_voice_stop_stream(uint8_t device_id);

#ifdef __cplusplus
}
#endif

#endif

