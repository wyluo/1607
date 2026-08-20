#ifndef _OPENAI_AUDIO_H
#define _OPENAI_AUDIO_H

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include "stdint.h"

int record_to_pcm(int samplerate, int channels, int bits, uint8_t* pcm_buffer, int pcm_buffer_len, int* pcm_buffer_used, int* stop_flag);

void openai_audio_close(void* handle);
void* openai_audio_open();
int openai_audio_start(void* handle);
void openai_audio_stop(void* handle);
void openai_audio_record_finish(void* handle);

void openai_stop();
int openai_start();
int openai_record_finish();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif  // _OPENAI_AUDIO_H