#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alsa.h"
#include "hal_trace.h"
#include "openai_audio.h"
#include "openai_debug.h"
#include "sink.h"

#define RECORDER_BUF_LEN (10 * 16000 * 1 * 2)  // 10s

#include "play_wav.h"
int test_record_file_to_wav(int argc, char *argv[]) {
    uint8_t *pcm_buffer = NULL;
    uint8_t *wav_buffer = NULL;
    pcm_buffer = (uint8_t *)malloc(RECORDER_BUF_LEN);
    CHECK_RET_RETURN(pcm_buffer == NULL, -1, "pcm_buffer malloc fail");
    wav_buffer = (uint8_t *)malloc(RECORDER_BUF_LEN + sizeof(struct wav_header));
    CHECK_RET_RETURN(wav_buffer == NULL, -1, "wav_buffer malloc fail");

    int ret;
    int record_running = 0;
    int used = 0;
    ret = record_to_pcm(16000, 1, 16, pcm_buffer, RECORDER_BUF_LEN, &used, &record_running);
    CHECK_RET_RETURN(ret != 0, -1, "record_to_pcm fail");
    ret = openai_pcm2wav(16000, 1, 16, pcm_buffer, RECORDER_BUF_LEN, wav_buffer, RECORDER_BUF_LEN + sizeof(struct wav_header));
    CHECK_RET_RETURN(ret != 0, -1, "openai_pcm2wav fail");
    ret = openai_play_wav(wav_buffer, RECORDER_BUF_LEN + sizeof(struct wav_header));
    CHECK_RET_RETURN(ret != 0, -1, "openai_play_wav fail");

    if (pcm_buffer) {
        free(pcm_buffer);
        pcm_buffer = NULL;
    }
    if (wav_buffer) {
        free(wav_buffer);
        wav_buffer = NULL;
    }
    return 0;
}

#include "audio_transcriptions.h"
#include "openai_api/api.h"
int test_record_to_audio_transcription(int argc, char *argv[]) {
    uint8_t *pcm_buffer = NULL;
    uint8_t *wav_buffer = NULL;
    pcm_buffer = (uint8_t *)malloc(RECORDER_BUF_LEN);
    CHECK_RET_RETURN(pcm_buffer == NULL, -1, "pcm_buffer malloc fail");
    wav_buffer = (uint8_t *)malloc(RECORDER_BUF_LEN + sizeof(struct wav_header));
    CHECK_RET_RETURN(wav_buffer == NULL, -1, "wav_buffer malloc fail");

    int ret;
    int record_running = 0;
    int used = 0;
    ret = record_to_pcm(16000, 1, 16, pcm_buffer, RECORDER_BUF_LEN, &used, &record_running);
    CHECK_RET_RETURN(ret != 0, -1, "record_to_pcm fail");
    ret = openai_pcm2wav(16000, 1, 16, pcm_buffer, RECORDER_BUF_LEN, wav_buffer, RECORDER_BUF_LEN + sizeof(struct wav_header));
    CHECK_RET_RETURN(ret != 0, -1, "openai_pcm2wav fail");

    request_audio_transcriptions_t content;
    api_defalut_userdata("audio_transcriptions", &content);
    content.buffer = wav_buffer;
    content.bufferlen = RECORDER_BUF_LEN + sizeof(struct wav_header);

    api_set_proxy("192.168.3.231", 808);
    response_audio_transcriptions_t info;
    api_request("audio_transcriptions", &content, &info, NULL);
    audio_transcriptions_show(&info);

    if (pcm_buffer) {
        free(pcm_buffer);
        pcm_buffer = NULL;
    }
    if (wav_buffer) {
        free(wav_buffer);
        wav_buffer = NULL;
    }
    return 0;
}

#include "chat_completions.h"
#include "play_pcm.h"
int test_audio_chat(int argc, char *argv[]) {
    uint8_t *pcm_buffer = NULL;
    uint8_t *wav_buffer = NULL;
    pcm_buffer = (uint8_t *)malloc(RECORDER_BUF_LEN);
    CHECK_RET_RETURN(pcm_buffer == NULL, -1, "pcm_buffer malloc fail");
    wav_buffer = (uint8_t *)malloc(RECORDER_BUF_LEN + sizeof(struct wav_header));
    CHECK_RET_RETURN(wav_buffer == NULL, -1, "wav_buffer malloc fail");

    int ret;
    int record_running = 0;
    int used = 0;
    ret = record_to_pcm(16000, 1, 16, pcm_buffer, RECORDER_BUF_LEN, &used, &record_running);
    CHECK_RET_RETURN(ret != 0, -1, "record_to_pcm fail");
    ret = openai_pcm2wav(16000, 1, 16, pcm_buffer, RECORDER_BUF_LEN, wav_buffer, RECORDER_BUF_LEN + sizeof(struct wav_header));
    CHECK_RET_RETURN(ret != 0, -1, "openai_pcm2wav fail");

    request_audio_transcriptions_t content;
    api_defalut_userdata("audio_transcriptions", &content);
    content.buffer = wav_buffer;
    content.bufferlen = RECORDER_BUF_LEN + sizeof(struct wav_header);

    api_set_proxy("192.168.3.231", 808);
    response_audio_transcriptions_t info;
    openai_play_pcm("bin_converte_start_16k_ch1_s16le_pcm");
    api_request("audio_transcriptions", &content, &info, NULL);
    openai_play_pcm("bin_converte_stop_16k_ch1_s16le_pcm");
    audio_transcriptions_show(&info);

    if (pcm_buffer) {
        free(pcm_buffer);
        pcm_buffer = NULL;
    }
    if (wav_buffer) {
        free(wav_buffer);
        wav_buffer = NULL;
    }

    request_chat_completions_t req;
    api_defalut_userdata("chat_completions", &req);
    strncpy(req.content, info.text, sizeof(req.content));

    response_chat_completions_t rsp;
    openai_play_pcm("bin_request_start_16k_ch1_s16le_pcm");
    api_request("chat_completions", &req, &rsp, NULL);
    openai_play_pcm("bin_request_stop_16k_ch1_s16le_pcm");
    chat_completion_show(&rsp);

    return 0;
}
