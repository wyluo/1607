#ifndef _audio_transcriptions_H_
#define _audio_transcriptions_H_

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char text[256];
} response_audio_transcriptions_t;

// 用于生成发送数据
typedef struct {
    char file[64];
    char model[32];
    // curl_mime_data 指定输入参数为 char *
    uint8_t* buffer;
    size_t bufferlen;
} request_audio_transcriptions_t;

void audio_transcriptions_show(response_audio_transcriptions_t* info);

#endif  // _audio_transcriptions_H_