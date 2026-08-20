#pragma once
#ifndef __SMF_LOCAL_PLAYBACK_H__
#define __SMF_LOCAL_PLAYBACK_H__

#include "smf_common.h"
#include "smf_media.h"
#include "smf_error.h"

enum smf_local_playback_mode_e {
	eSmfLocalPlayerModeNull = 0,
	eSmfLocalPlayerModeSingle,
	eSmfLocalPlayerModeSingleLoop,
	eSmfLocalPlayerModeSequence,
	eSmfLocalPlayerModeSequenceSort,
	eSmfLocalPlayerModeReverse,
	eSmfLocalPlayerModeReverseSort,	
	eSmfLocalPlayerModeRandom,
};

enum smf_local_playback_event_e {
	eSmfLocalPlayerEventNull = 0,
	eSmfLocalPlayerEventError,
	eSmfLocalPlayerEventMusicStart,
	eSmfLocalPlayerEventMusicStop,
	eSmfLocalPlayerEventMusicPause,
	eSmfLocalPlayerEventMusicResume,
	eSmfLocalPlayerEventMusicUnsupport,
	eSmfLocalPlayerEventUpdateProgress,
	eSmfLocalPlayerEventUpdateMeta,
	eSmfLocalPlayerEventUpdateMedia,
};

typedef struct smf_local_playback_info_t {
	uint8_t evt;
	uint8_t mode : 4;
	bool mute : 1;
	uint8_t rev : 3;
	uint16_t volume;
	uint16_t index;
	uint16_t count;
	const char* current;
	uint32_t fileIndex;
	smf_meta_info_t meta;
	smf_error_t error;
}smf_local_playback_info_t;

typedef struct smf_local_playback_cb_notify_t {
	uint32_t cycle;
	void* priv;
	void (*cb)(void* priv, smf_local_playback_info_t*info);//   0:SWITCH_MUSIC 1:MUSIC_LIST_NUULL,2:UKNOW_MUSIC 
}smf_local_playback_cb_notify_t;

typedef struct smf_local_playback_cb_algo_t {
	void* priv;
	bool (*start)(void* priv, smf_media_t* media);
	bool (*stop)(void* priv);
	bool (*process)(void* priv, void*data, uint32_t size);
}smf_local_playback_cb_algo_t;

typedef struct smf_local_playback_open_t {
	const char* config_path;//0
	const char* music_path;//1
	const char* playlist_path;//2
	const char* playlist;//3

	uint32_t volume;//4,base 32768	
	uint32_t mode;//5,smf_local_playback_mode_e
	uint32_t mute;//6,true/false

	smf_local_playback_cb_notify_t cb_notify;//7,
	smf_local_playback_cb_algo_t algo;//10,

	uint32_t use_cfg;//14,true/false
	uint32_t recursion;//15,true/false

	const char* extsFilter;//16,filter the ext file name,eg.. mp3-aac-m4a
	uint32_t invoke;//17,true/false,invoke start
	const char* script;
}smf_local_playback_open_t;

typedef struct smf_local_playlist_cb_t {
	void* priv;
	bool (*cb)(void* priv, uint32_t index, const char* filename);
}smf_local_playlist_cb_t;

typedef struct smf_local_playlist_t {
	char* buff;
	uint32_t buffsize;
	const char** filenames;
	uint32_t count;
}smf_local_playlist_t;

EXTERNC bool smf_msg_service_open();
EXTERNC bool smf_msg_service_close();

/*-----------------LOCAL PLAY API------------------*/
EXTERNC bool smf_local_playback_open(smf_local_playback_open_t*);
EXTERNC bool smf_local_playback_close();
//play ctrl
EXTERNC bool smf_local_playback_set_volume(uint32_t vol);
EXTERNC bool smf_local_playback_set_mute(uint32_t mute);
EXTERNC bool smf_local_playback_start(bool is_continue);
EXTERNC bool smf_local_playback_stop();
EXTERNC bool smf_local_playback_pause();
EXTERNC bool smf_local_playback_resume();
EXTERNC bool smf_local_playback_forward(uint32_t second);
EXTERNC bool smf_local_playback_rewind(uint32_t second);
EXTERNC bool smf_local_playback_forward_percentage(uint32_t percentage);
EXTERNC bool smf_local_playback_rewind_percentage(uint32_t percentage);
EXTERNC bool smf_local_playback_jump_to_timepoint(uint32_t second);
EXTERNC bool smf_local_playback_jump_to_percentage(uint32_t percentage);
//playlist ctrl
EXTERNC bool smf_local_playback_set_mode(enum smf_local_playback_mode_e mode);
EXTERNC bool smf_local_playback_next();
EXTERNC bool smf_local_playback_previous();
EXTERNC bool smf_local_playback_switch_to_index(uint32_t index);
EXTERNC bool smf_local_playback_play_music_folder(const char* path);
EXTERNC bool smf_local_playback_play_with_playlist(const char* playlist);
EXTERNC bool smf_local_playback_play_with_playlist_file(const char* fname);
//other
//EXTERNC bool smf_local_playback_register_algo(smf_local_playback_cb_algo_t*);
//EXTERNC bool smf_local_playback_register_notify(smf_local_playback_cb_notify_t*);
EXTERNC smf_local_playback_info_t* smf_local_playback_get_info();
EXTERNC const char* smf_local_playback_get_playlist();
EXTERNC const char* smf_local_playback_get_playlist_file();
EXTERNC bool smf_local_playback_get_playlist_with_callback(smf_local_playlist_cb_t* para);
EXTERNC bool smf_local_playback_get_playlist_with_buffer(smf_local_playlist_t* para);
//
EXTERNC bool smf_local_playback_check(const char* fname, const char** codecs, int count);
#endif

