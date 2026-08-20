#ifndef _SRC_TTS_H_
#define _SRC_TTS_H_

void src_tts_close(void* handle);
void* src_tts_open();
int src_tts_start(void* handle);
void src_tts_stop(void* handle);
int src_tts_is_complete(void* handle);

#endif // _SRC_TTS_H_