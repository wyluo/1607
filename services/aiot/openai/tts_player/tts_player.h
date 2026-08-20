#ifndef _TTS_PLAYER_H__
#define _TTS_PLAYER_H__

typedef void (*tts_player_callback)(char* type, void* param);

void tts_player_stop(void* handle);
void tts_player_close(void* handle);
void* tts_player_open();
int tts_player_start(void* handle);
void tts_player_set_callback(void* handle, tts_player_callback cb, void* param);
int tts_player_is_playing(void* handle);
int tts_player_write(void* handle, char* txt, int txt_len);

int tts_play(char* txt, int txt_len);
void tts_release();
int tts_play_sync(char* txt, int txt_len);

int tts_player_set_type(int input);
int tts_player_set_speed(int input);

#endif  // _TTS_PLAYER_H__