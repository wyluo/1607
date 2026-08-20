#include "play_question.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alsa.h"
#include "hal_trace.h"
#include "openai_debug.h"
#include "play_pcm.h"
#include "posix_porting.h"
#include "sink.h"

#define ID_RIFF 0x46464952
#define ID_WAVE 0x45564157
#define ID_FMT 0x20746d66
#define ID_DATA 0x61746164

#define FORMAT_PCM 1

typedef struct {
    int play_wav_is_running;
    uint8_t *wav_buffer;
    int wav_buffer_len;
} play_wav_context_t;

static play_wav_context_t ctx;

//将pcm转成wav
int openai_pcm2wav(int samplerate, int channels, int bits, uint8_t *pcm_buffer, int pcm_buffer_len, uint8_t *wav_buffer, int wav_buffer_len) {
    CHECK_RET_RETURN(samplerate <= 0, -1, "input samplerate error");
    CHECK_RET_RETURN(channels <= 0, -1, "input channels error");
    CHECK_RET_RETURN(bits <= 0, -1, "input channels error");
    CHECK_RET_RETURN(pcm_buffer == NULL, -1, "input null pcm_buffer");
    CHECK_RET_RETURN(wav_buffer == NULL, -1, "input null wav_buffer");
    CHECK_RET_RETURN(pcm_buffer_len <= 0, -1, "input pcm_buffer_len error");
    CHECK_RET_RETURN(wav_buffer_len <= 0, -1, "input wav_buffer_len error");
    CHECK_RET_RETURN(wav_buffer_len < pcm_buffer_len + sizeof(struct wav_header), -1, "wav_buffer too short");

    struct wav_header header;

    header.riff_id = ID_RIFF;
    header.riff_fmt = ID_WAVE;
    header.fmt_id = ID_FMT;
    header.fmt_sz = 16;
    header.audio_format = FORMAT_PCM;
    header.data_id = ID_DATA;

    header.num_channels = channels;
    header.sample_rate = samplerate;
    header.bits_per_sample = bits;
    header.data_sz = pcm_buffer_len;

    header.byte_rate = (header.bits_per_sample / 8) * channels * samplerate;
    header.block_align = channels * (header.bits_per_sample / 8);
    header.riff_sz = header.data_sz + sizeof(header) - 8;

    // 把结构体和数据拷进去
    memcpy(wav_buffer, &header, sizeof(struct wav_header));
    memcpy(wav_buffer + sizeof(struct wav_header), pcm_buffer, pcm_buffer_len);
    return 0;
}

//播放wav，注意需要手动读取wav的采样率等并设置
static int openai_play_wav(uint8_t *wav_buffer, int wav_buffer_len) {
    CHECK_RET_RETURN(wav_buffer == NULL, -1, "input null wav_buffer");
    CHECK_RET_RETURN(wav_buffer_len < sizeof(struct wav_header), -1, "input wav_buffer_len error");

    ctx.play_wav_is_running = 1;

    //这个里面调用同步的，防止卡掉录音
    openai_play_pcm("bin_your_question_is_16k_ch1_s16le_pcm");

    int ret = 0;
    int sink_channels = 0;
    int sink_samplerate = 0;
    int sink_sample_size = 0;
    void *sink_handle = NULL;

    do {
        struct wav_header *header = (struct wav_header *)wav_buffer;
        sink_channels = header->num_channels;
        sink_samplerate = header->sample_rate;
        sink_sample_size = header->fmt_sz;

        sink_handle = sink_open(sink_samplerate, sink_channels, sink_sample_size);
        CHECK_RET_BREAK(sink_handle == NULL, "sink_open fail");
        ret = sink_start(sink_handle);
        CHECK_RET_BREAK(ret != 0, "sink_start fail");
        // dprt("wav play begin");
        sink_write(sink_handle, wav_buffer + sizeof(struct wav_header), wav_buffer_len - sizeof(struct wav_header));
        // dprt("wav play over");
    } while (0);

    if (sink_handle) {
        sink_stop(sink_handle);
        sink_close(sink_handle);
        sink_handle = NULL;
    }
    ctx.play_wav_is_running = 0;
    return 0;
}

static void *work_thread(void *args) {
    osDelay(1000 * 2);
    openai_play_wav(ctx.wav_buffer, ctx.wav_buffer_len);
    return NULL;
}

//异步
int openai_play_question_async(uint8_t *wav_buffer, int wav_buffer_len) {
    CHECK_RET_RETURN(wav_buffer == NULL, -1, "input null wav_buffer");
    CHECK_RET_RETURN(wav_buffer_len < sizeof(struct wav_header), -1, "input wav_buffer_len error");

    while (ctx.play_wav_is_running == 1) {
        osDelay(50);
        if (ctx.play_wav_is_running == 0) {
            break;
        }
    }

    ctx.play_wav_is_running = 0;
    ctx.wav_buffer = wav_buffer;
    ctx.wav_buffer_len = wav_buffer_len;

    PTHREAD_T pid;
    cpthread_attr_t attr;
    memset(&attr, 0, sizeof(attr));
    attr.name = "openai_play_wav_thread";
    attr.detached = 1;

    int ret = pthread_create(&pid, &attr, work_thread, NULL);
    CHECK_RET_RETURN(ret < 0, -1, "cpthread_create");
    return 0;
}
