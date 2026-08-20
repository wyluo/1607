#ifndef _PLAY_PCM_H_
#define _PLAY_PCM_H_

#include <stdint.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

int openai_play_pcm(char* file_name);
int openai_play_pcm_async(char* file_name);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif  // _PLAY_PCM_H_