#include "decoder.h"
#include <stdio.h>
#include <stdlib.h>
#include "player_common.h"
#include "sync_time.h"
#include "pipe_buffer.h"
#include "audio_decoder_common.h"
extern audio_decoder_op_t audio_decoder_mp3_op2;
// extern audio_decoder_op_t audio_decoder_aac_mp4_op2;
#ifdef __cplusplus
extern "C" {
#endif

#define EOF_FLAG "eof"
typedef struct {
    media_info_t media_info;
    hthread_ctx_t* thread_handle;
    buff_queue_t* queue_data_to_decode;
    void* decoder_handle;
    event_listener_t* listener;

    audio_decoder_op_t decoder_op;
    void* sync_time;
    void* sink;

    unsigned int thread_exit_by_frame_index; //这个index序号的frame播完了，就退出线程
} decoder_ctx_t;

static int check_thread_exit_by_frame_index(decoder_ctx_t* ctx, int index) {
    CHECK_RET_RETURN(!ctx, 1, "!ctx");
    if (ctx->thread_exit_by_frame_index > 0) {
        if (ctx->thread_exit_by_frame_index <= index) {
            return 1;
        }
    }
    return 0;
}

static int check_thread_exit(decoder_ctx_t* ctx, frame_info_t *frame_info, int* eof) {
    CHECK_RET_RETURN(!ctx, 1, "!ctx");
    CHECK_RET_RETURN(!frame_info, 1, "!frame_info");
    CHECK_RET_RETURN(!eof, 1, "!eof");

    if (hthread_is_running(ctx->thread_handle) == 0) {
        dprt("hthread_is_running == 0");
        return 1;
    }

    if (frame_info->frame_length == strlen(EOF_FLAG) &&
        strncmp((char*)frame_info->frame_buffer, EOF_FLAG, strlen(EOF_FLAG)) == 0) {
        dprt("eof");
        *eof = 1;
        return 1;
    }

    if (check_thread_exit_by_frame_index(ctx, frame_info->frame_index)) {
        dprt("thread_exit_by_frame_index %d", frame_info->frame_index);
        return 1;
    }
    return 0;
}

static void decoder_frame_process(decoder_ctx_t* ctx, frame_info_t *frame_info) {
    CHECK_RET_RETURN_NULL(!ctx, "!ctx");
    CHECK_RET_RETURN_NULL(!frame_info, "!frame_info");

    audio_decoder_rst_t rst;
    int decoder_ret = ctx->decoder_op.process(ctx->decoder_handle,
                                              frame_info->frame_buffer, frame_info->frame_length, &rst);
    // hexdump("pcm", rst.packet_buffer, rst.packet_length);
    // dprt("%d %d", decoder_ret, rst.packet_length);
    if (decoder_ret == 0 && rst.packet_length > 0) {
        if (time_get_pcm_frame_duration(ctx->sync_time) <= 0) {
            time_set_pcm_frame_duration_by_samplerate(ctx->sync_time, ctx->media_info.sample_rate, ctx->media_info.channel, rst.packet_length);
        }
        time_wait_frame_ready(ctx->sync_time, frame_info->frame_index);
        if (ctx->sink) {
            pipe_buffer_write_sync(ctx->sink, rst.packet_buffer, rst.packet_length, 5000);
        }
        free(rst.packet_buffer);
    } else {
        wprt("decoder_op.process %d", decoder_ret);
    }
}

static int get_valid_frame_frome_queue(decoder_ctx_t* ctx, frame_info_t **frame_info_ptr) {
    CHECK_RET_RETURN(!ctx, -1, "!ctx");
    CHECK_RET_RETURN(!frame_info_ptr, -1, "!frame_info_ptr");

    uint32_t real = 0;
    buff_queue_front_and_dequeue(ctx->queue_data_to_decode, (uint8_t **)frame_info_ptr, &real);

    if (real == sizeof(frame_info_t)) {
        return 0;
    } else {
        return -1;
    }
}

static void decoder_thread(void* thread_handle, void *user_data) { // arg2: user data
    if (!thread_handle) { eprt("Err:thread_handle == NULL\n"); return; }
    if (!user_data) { eprt("Err:user_data == NULL\n"); return; }

    decoder_ctx_t* ctx = (decoder_ctx_t*)user_data;
    int eof = 0;
    frame_info_t* frame_info_ptr = NULL;
    while (hthread_is_running((hthread_ctx_t*)thread_handle)) {
        if (frame_info_ptr) {
            free(frame_info_ptr);
            frame_info_ptr = NULL;
        }
        if (get_valid_frame_frome_queue(ctx, &frame_info_ptr) < 0) {
            delay_ms(3);
            continue;
        }
        if (frame_info_ptr->frame_buffer && frame_info_ptr->frame_length > 0) {
            if (check_thread_exit(ctx, frame_info_ptr, &eof)) {
                free(frame_info_ptr->frame_buffer);
                frame_info_ptr->frame_buffer = NULL;
                free(frame_info_ptr);
                frame_info_ptr = NULL;
                break;
            }
            int valid = time_check_frame_valid(ctx->sync_time, frame_info_ptr->frame_index);
            if (valid) {
                decoder_frame_process(ctx, frame_info_ptr);
            } else {
                wprt("index:%d not valid", frame_info_ptr->frame_index);
            }
            free(frame_info_ptr->frame_buffer);
            frame_info_ptr->frame_buffer = NULL;
        }
    }
    if (frame_info_ptr) {
        free(frame_info_ptr);
        frame_info_ptr = NULL;
    }

    if (eof) {
        if (ctx->listener) {
            ctx->listener->on_event(ctx->listener->param, EVENT_COMPLETE, NULL, 0);
        }
    }
}

void decoder_close(void* handle) {
    if (!handle) return;
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;

    decoder_stop(ctx);
    if (ctx->thread_handle) {
        hthread_close(ctx->thread_handle);
        ctx->thread_handle = NULL;
    }    

    if (ctx->decoder_handle) {
        ctx->decoder_op.close(ctx->decoder_handle);
        ctx->decoder_handle = NULL;
    }

    free(ctx);
    dprt("success");
}

void* decoder_open(void* sink, media_info_t info, buff_queue_t* queue_data_to_decode) {
    decoder_ctx_t* ctx = NULL;
    do {
        ctx = (decoder_ctx_t *)malloc(sizeof(decoder_ctx_t));
        CHECK_RET_BREAK(!ctx, "malloc");
        memset(ctx, 0, sizeof(decoder_ctx_t));

        ctx->media_info = info;

        hthread_attr_t attr = hthread_get_attr("decoder_thread", 64 * 1024, decoder_thread, ctx);
        ctx->thread_handle = hthread_open(&attr);
        CHECK_RET_BREAK(!ctx->thread_handle, "hthread_open");

        ctx->queue_data_to_decode = queue_data_to_decode;

        // ctx->sink = sink_open(info.sample_rate, info.channel, 16);
        ctx->sink = sink;
        CHECK_RET_BREAK(!ctx->sink, "!sink");

        if (info.decoder_type == DECODER_TYPE_MP3) {
            ctx->decoder_op = audio_decoder_mp3_op2;
        } else if (info.decoder_type == DECODER_TYPE_AAC_MP4) {
            // ctx->decoder_op = audio_decoder_aac_mp4_op2;    
        }
        ctx->decoder_handle = ctx->decoder_op.open(NULL);
        CHECK_RET_BREAK(!ctx->decoder_handle, "decoder_op.open");

        return ctx;
    } while(0);

    
    decoder_close(ctx);
    return NULL;
}

int decoder_start(void* handle) {
    if (!handle) return -1;
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;
    CHECK_RET_RETURN(!ctx->thread_handle, -1, "!ctx->thread_handle");

    hthread_start(ctx->thread_handle);
    dprt("success");
    return 0;
}

void decoder_stop(void* handle) {
    if (!handle) return;
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;
    if (!ctx->thread_handle) {
        eprt("thread_handle == NULL\n");
        return;
    }
    hthread_stop(ctx->thread_handle);  
}

void decoder_pause(void* handle) {
    if (!handle) { return; }
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;   
    if (ctx->thread_handle) {
        hthread_stop(ctx->thread_handle); 
    }
}


void decoder_pause_trigger(void* handle, unsigned int index) {
    if (!handle) { return; }
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;   

    if (index == 0) {
        decoder_pause(handle);
        return;
    }
    ctx->thread_exit_by_frame_index = index;
    dprt("set thread_exit_by_frame_index %u", ctx->thread_exit_by_frame_index);
    while(hthread_is_running((hthread_ctx_t*)ctx->thread_handle)) {
        // dprt("wait %d...", time_get_frame_index(ctx->sync_time));
        delay_ms(10);
    }
    ctx->thread_exit_by_frame_index = 0;
    dprt("success");
}


void decoder_resume(void* handle) {
    if (!handle) { return; }
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;   
    if (ctx->thread_handle) {
        hthread_start(ctx->thread_handle); 
    }
}

void decoder_set_eventlistener(void* handle, event_listener_t* event_listener) {
    if (!handle) { return; }
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;
    ctx->listener = event_listener;
}

void decoder_set_time(void* handle, void* sync_time) {
    if (!handle) { return; }
    decoder_ctx_t* ctx = (decoder_ctx_t*) handle;
    ctx->sync_time = sync_time;
}



#ifdef __cplusplus
}
#endif
