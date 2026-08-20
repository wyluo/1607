#pragma once
#include "smf_common.h"
#include "smf_media.h"
#define SMF_STREAM_MAX 64
#define SMF_STREAM_SETID_MAX 32
#define SMF_STREAM_NOTIFY_MAX 32
#define SMF_STREAM_HOOK_MAX 64
//message
typedef enum {
	SMF_STREAM_InValid = 0xff,
	SMF_STREAM_All = 0xfe,
}smf_stream_reserve_e;
typedef enum{
	SMF_STREAM_MESSAGE_begin = 0,
	SMF_STREAM_MESSAGE_eos,		//0x01
	SMF_STREAM_MESSAGE_error,	//0x02
	SMF_STREAM_MESSAGE_done,	//0x03
	SMF_STREAM_MESSAGE_status,	//0x04
	SMF_STREAM_MESSAGE_progress,//0x05
	SMF_STREAM_MESSAGE_meta,	//0x06
	SMF_STREAM_MESSAGE_media,	//0x07
	SMF_STREAM_MESSAGE_vad,		//0x08
	SMF_STREAM_MESSAGE_wakeup,	//0x09
	SMF_STREAM_MESSAGE_aivioce,	//0x0a
	SMF_STREAM_MESSAGE_end,		//
}smf_stream_message_e;
typedef enum {
	SMF_STREAM_AudioPlayer = 0x080,
	SMF_STREAM_AudioRecord = 0x090,
	SMF_STREAM_StreamServer = 0x0a0,
}smf_stream_service_e;
typedef enum {
	SMF_STREAM_STATUS_null = 0,
	SMF_STREAM_STATUS_ready,//1
	SMF_STREAM_STATUS_play,//2
	SMF_STREAM_STATUS_pause,//3
}smf_stream_status_e;
typedef struct {
	uint8_t msgid;
	uint8_t stream;
	uint16_t data_size;
	void* data;
}smf_stream_message_t;
typedef void(*smf_stream_message_cb)(smf_stream_message_t* msg, void* priv);
//
EXTERNC bool smf_stream_register(smf_stream_message_cb cb, void* priv);
//
EXTERNC bool smf_stream_start(uint32_t stream);
EXTERNC bool smf_stream_start_params(uint32_t stream, const void* param, uint32_t size);
EXTERNC bool smf_stream_stop(uint32_t stream);
EXTERNC bool smf_stream_pause(uint32_t stream);
EXTERNC bool smf_stream_resume(uint32_t stream);
EXTERNC bool smf_stream_set(uint32_t stream, uint32_t keys, void* data, uint32_t size);
EXTERNC bool smf_stream_get(uint32_t stream, uint32_t keys, void* data, uint32_t max, uint32_t timeout);
EXTERNC bool smf_stream_get_async(uint32_t stream, uint32_t keys, smf_cb_data cb, void* priv);
EXTERNC bool smf_stream_push(uint32_t stream, smf_frame_t* frm);
EXTERNC bool smf_stream_pull(uint32_t stream, smf_frame_t*& frm);
//
EXTERNC bool smf_stream_hook_register(smf_stream_message_cb cb, void* priv);
EXTERNC bool smf_stream_hook_start(uint32_t stream, uint32_t pointer);
EXTERNC bool smf_stream_hook_stop(uint32_t stream, uint32_t pointer);
//
EXTERNC bool smf_stream_set32(uint32_t stream, uint32_t keys, uint32_t value);
EXTERNC bool smf_stream_get32(uint32_t stream, uint32_t keys, uint32_t* value, uint32_t timeout);
EXTERNC bool smf_stream_set_volume(uint32_t stream, uint32_t value);
EXTERNC bool smf_stream_set_mute(uint32_t stream, bool mute);
//
EXTERNC bool smf_stream_store_param(const char* name, void* data, int size);
EXTERNC const char* smf_stream_get_name(uint32_t stream);