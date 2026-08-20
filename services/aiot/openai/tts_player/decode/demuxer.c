#include "demuxer.h"
#include "player_common.h"
#include "audio_demuxer_common.h"
#include "src.h"
#include "time_utils.h"


#ifdef __cplusplus
extern "C" {
#endif

extern audio_demuxer_op_t audio_demuxer_mp3_op2;


typedef struct {
    char* name;
    audio_demuxer_op_t* demuxer_op;
    DECODER_TYPE decoder_type;
} demuxer_map_t;


demuxer_map_t demuxer_op_map[] = {
    { "mp3", &audio_demuxer_mp3_op2, DECODER_TYPE_MP3 },
    { NULL, NULL, DECODER_TYPE_COUNT},
};

typedef struct {
    hthread_ctx_t* thread_handle;
    hthread_ctx_t* thread_handle_prepare;
    void* source;
    event_listener_t* listener;
    audio_demuxer_op_t* demuxer_op;
    void* demuxer_handle;

    buff_queue_t* queue_data_to_decode;
    media_info_t media_info;
    uint32_t frame_index;
} demuxer_ctx_t;

static int demuxer_parepare(demuxer_ctx_t* ctx, audio_demuxer_rst_t* rst) {
    dprt("start");
    uint8_t buffer[16 * 1024] = {0};
    unsigned int real;
    int eos_flag;
    int success = 0;
    while(hthread_is_running(ctx->thread_handle_prepare)) {

        memset(rst, 0, sizeof(audio_demuxer_rst_t));
        src_peek(ctx->source, buffer, sizeof(buffer), &real);
        if (real == 0) {
            delay_ms(10);
            continue;
        }
        int ret = ctx->demuxer_op->prepare(ctx->demuxer_handle, buffer, real, rst);
        if (ret != 0) {
            // dprt("prepare ret %d used %llu", ret, rst->used_input_lenth);
        }
        if (ret == AUDIO_DEMUXER_SUCC) {
            success = 1;
            break;
        } else if (ret == AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA) {
            src_read(ctx->source, buffer, rst->used_input_lenth, &real, &eos_flag);
            CHECK_RET_BREAK(rst->used_input_lenth != real, "src_read failed %llu %u", rst->used_input_lenth, real);
            if (eos_flag) {
                break;
            }
        } else if (ret == AUDIO_DEMUXER_PREPARE_NEED_SEEK) {
            src_seek(ctx->source, rst->input_need_offset_size);
        } else {
            break;
        }
    }
    if (success) {
        return 0;
    } else {
        eprt("preprare failed");
        return -1;
    }
}

static void demuxer_prepare_thread(void* thread_handle, void *user_data) { // arg2: user data
    if (!thread_handle) { eprt("Err:thread_handle == NULL\n"); return; }
    if (!user_data) { eprt("Err:user_data == NULL\n"); return; }

    dprt("");

	demuxer_ctx_t* ctx = (demuxer_ctx_t*)user_data;
    int file_len = 0;
    audio_demuxer_rst_t rst;
    audio_demuxer_user_arg_t user_arg;
    int type_index = 0;

    while(hthread_is_running((hthread_ctx_t*)thread_handle)) {
        uint32_t filled = 0;
        int ret = src_filled(ctx->source, &filled);
        // dprt("filled:%d", filled);
        if (filled < 256 || ret < 0) {
            delay_ms(10);
            // dprt("%d, wait data...", filled);
            continue;
        }
        
        src_ctl(ctx->source, SRC_CTL_GET_FILE_LENGTH, NULL, 0, &file_len, sizeof(file_len));
        user_arg.file_size = file_len;
        ctx->demuxer_op = demuxer_op_map[type_index].demuxer_op;
        ctx->demuxer_handle = ctx->demuxer_op->open(&user_arg);
        ret = demuxer_parepare(ctx, &rst);
        if (ret == 0) {
            ctx->media_info.frame_duration = rst.frame_duration;
            ctx->media_info.sample_rate = rst.frame_sample_rate;
            ctx->media_info.channel = rst.frame_channels;
            ctx->media_info.decoder_type = demuxer_op_map[type_index].decoder_type;
            dprt("rate %d channel %d", rst.frame_sample_rate, rst.frame_channels);
            if (ctx->listener) {
                ctx->listener->on_event(ctx->listener->param, EVENT_MEDIA_INFO, &ctx->media_info, sizeof(media_info_t));
            }
            break;
        } else {
            if (ctx->demuxer_handle) {
                ctx->demuxer_op->close(ctx->demuxer_handle);
                ctx->demuxer_handle = NULL;
            }
            type_index++;
            if (demuxer_op_map[type_index].name == NULL) {
                eprt("prepare failed");
                break;
            }
        }

    }
}

static int is_eof(demuxer_ctx_t* ctx) {
    unsigned int eof = 0;
    int ret = src_is_eof(ctx->source, &eof);
    if (ret < 0) {
        return 0;
    }
    return eof;
}

static int demuxer_data_output(demuxer_ctx_t* ctx, uint8_t* buffer, int len) {
    frame_info_t frame_info;
    frame_info.frame_buffer = buffer;
    frame_info.frame_length = len;
    frame_info.frame_index = ctx->frame_index;
    // frame_info.frame_timestamp_high = ctx->time_base_high;
    // frame_info.frame_timestamp_low = ctx->time_base_low + ctx->frame_index * ctx->media_info.frame_duration;
    buff_queue_push(ctx->queue_data_to_decode, &frame_info, sizeof(frame_info_t));

    ctx->frame_index++;
    return 0;
}

static void demuxer_thread(void* thread_handle, void *user_data) { // arg2: user data
    if (!thread_handle) { eprt("Err:thread_handle == NULL\n"); return; }
    if (!user_data) { eprt("Err:user_data == NULL\n"); return; }

    // iprt("demuxer_thread run\n");
    uint8_t buffer[16 * 1024];
	demuxer_ctx_t* ctx = (demuxer_ctx_t*)user_data;
    int eof_flag = 0;
    unsigned last_peek_length = 0;

    while(hthread_is_running((hthread_ctx_t*)thread_handle)) {
        // dprt("is running");
        int queue_len = buff_queue_len(ctx->queue_data_to_decode);
        if ( queue_len >= 10) {
            // dprt("queue_len > = 10");
            delay_ms(3);
            continue;
        }

        memset(buffer, 0, sizeof(buffer));
        unsigned int real;
        src_peek(ctx->source, buffer, sizeof(buffer), &real);
        if (real == 0) {
            // dprt("src_peek real == 0");
            if (is_eof(ctx) == 1) {
                eof_flag = 1;
                break;
            }
            delay_ms(10);
            continue;
        }

        audio_demuxer_rst_t rst;
        memset(&rst, 0, sizeof(rst));
        ctx->demuxer_op->process(ctx->demuxer_handle, buffer, real, &rst);
        // dprt("frame len %d used %d", rst.frame_length, rst.used_input_lenth);
        if (rst.frame_length > 0) {
            demuxer_data_output(ctx, rst.frame_buffer, rst.frame_length);
            int drop = rst.used_input_lenth;
            src_read(ctx->source, buffer, drop, &real, &eof_flag);
        } else { // rst.frame_length == 0
            if (rst.used_input_lenth == 0 && last_peek_length == sizeof(buffer) && last_peek_length == real) {
               eprt("used_input_lenth == 0 last_peek_length %d real %d", last_peek_length, real);   
               break;  
            }
        }

        last_peek_length = real;
        if (is_eof(ctx) == 1) {
            eof_flag = 1;
            break;
        }
        // delay_ms(1);
    }

    if (eof_flag == 1) {
        demuxer_data_output(ctx, (uint8_t*)xstrdup("eof"), strlen("eof"));
    }
    dprt("exit");
}


void demuxer_close(void* handle) {
    if (!handle) return;
    demuxer_ctx_t* ctx = (demuxer_ctx_t*) handle;

    demuxer_stop(ctx);
    if (ctx->thread_handle) {
        hthread_close(ctx->thread_handle);
        ctx->thread_handle = NULL;
    }    
    if (ctx->thread_handle_prepare) {
        hthread_close(ctx->thread_handle_prepare);
        ctx->thread_handle_prepare = NULL;
    }  

    if (ctx->demuxer_handle) {
        ctx->demuxer_op->close(ctx->demuxer_handle);
        ctx->demuxer_handle = NULL;
    }

    free(ctx);
    dprt("success");
}

void* demuxer_open(void* source, event_listener_t* listener, buff_queue_t* queue_data_to_decode) {

    demuxer_ctx_t* ctx = NULL;
    do {
        ctx = (demuxer_ctx_t *)malloc(sizeof(demuxer_ctx_t));
        if (!ctx) {
            eprt("Err:malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(demuxer_ctx_t));
        ctx->source = source;
        ctx->listener = listener;
        ctx->queue_data_to_decode = queue_data_to_decode;

        hthread_attr_t attr = hthread_get_attr("demuxer_thread", 64 * 1024, demuxer_thread, ctx);
        ctx->thread_handle = hthread_open(&attr);
        if (!ctx->thread_handle) {
            eprt("Err:hthread_open\n");
            break; 
        }
        return ctx;
    } while(0);

    demuxer_close(ctx);
    return NULL;
}

int demuxer_prepare(void* handle) {
    dprt("");
    demuxer_ctx_t* ctx = (demuxer_ctx_t*) handle;
    hthread_attr_t attr = hthread_get_attr("demuxer_prepare_thread", 64 * 1024, demuxer_prepare_thread, ctx);
    ctx->thread_handle_prepare = hthread_open(&attr);
    CHECK_RET_RETURN(!ctx->thread_handle_prepare, -1, "hthread_open");

    int ret = hthread_start(ctx->thread_handle_prepare);
    CHECK_RET_RETURN(ret < 0, -1, "hthread_start");
    return 0;
}

int demuxer_start(void* handle) {
    if (!handle) return -1;
    demuxer_ctx_t* ctx = (demuxer_ctx_t*) handle;
    if (!ctx->thread_handle) {
        eprt("thread_handle == NULL\n");
        return -1;
    }

    int ret = hthread_start(ctx->thread_handle);
    CHECK_RET_RETURN(ret < 0, -1, "hthread_start");
    
    dprt("success");
    return 0;
}

void demuxer_stop(void* handle) {
    if (!handle) return;
    demuxer_ctx_t* ctx = (demuxer_ctx_t*) handle;
    if (ctx->thread_handle) {
        hthread_stop(ctx->thread_handle);  
    }
    if (ctx->thread_handle_prepare) {
        hthread_stop(ctx->thread_handle_prepare);  
    }
}


int demuxer_seek(void* handle, int time) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    demuxer_ctx_t* ctx = (demuxer_ctx_t*) handle;
    CHECK_RET_RETURN(!ctx->demuxer_handle , -1, "!ctx->demuxer_handle ");
    CHECK_RET_RETURN(!ctx->demuxer_op , -1, "!ctx->demuxer_op ");
    CHECK_RET_RETURN(!ctx->thread_handle , -1, "!ctx->thread_handle ");
    CHECK_RET_RETURN(!ctx->source , -1, "!ctx->source ");

    uint64_t position;
    int ret = ctx->demuxer_op->get_seek_position(ctx->demuxer_handle, 0, time, &position);
    CHECK_RET_RETURN(ret < 0 , -1, "!get_seek_position");

    hthread_stop(ctx->thread_handle);

    buff_queue_flush(ctx->queue_data_to_decode);

    ctx->frame_index = 0;
    src_seek(ctx->source, position);
    ret = hthread_start(ctx->thread_handle);
    CHECK_RET_RETURN(ret < 0, -1, "hthread_start");

    return 0;
}


/****************************** demuxer_unit_test **********************************************/
static int on_event(void* handle, EVENT event, void* buffer, int len) {
    if (event == EVENT_MEDIA_INFO) {
        dprt("EVENT_MEDIA_INFO");
        demuxer_start(handle);
    } else if (event == EVENT_COMPLETE) {
        dprt("EVENT_COMPLETE");
    }
    return 0;
}

void demuxer_unit_test() {
    mh_init_all();
    char* url = "../../40.mp3";
    void* source = NULL;
    void* demuxer_handle = NULL;
    buff_queue_t* queue_data_to_decode = NULL;
    do {
        source = src_open(url);
        CHECK_RET_BREAK(!source, "src_open");

        queue_data_to_decode = buff_queue_open("demuxer_queue");
        CHECK_RET_BREAK(!queue_data_to_decode, "buff_queue_open");

        event_listener_t event_listener;
        event_listener.on_event = on_event;

        demuxer_handle = demuxer_open(source, &event_listener, queue_data_to_decode);
        CHECK_RET_BREAK(!demuxer_handle, "demuxer_open");

        event_listener.param = demuxer_handle;
        demuxer_prepare(demuxer_handle);

        while (1) {
            uint32_t real = 0;
            frame_info_t* frame_info_ptr = NULL;
            buff_queue_front_and_dequeue(queue_data_to_decode, (uint8_t **)&frame_info_ptr, &real);
            if (real == sizeof(frame_info_t)) {
                if (frame_info_ptr->frame_buffer && frame_info_ptr->frame_length > 0) {
                    dprt("frame %d %d", frame_info_ptr->frame_index, frame_info_ptr->frame_length);
                    if (frame_info_ptr->frame_length == strlen("eof") && strncmp((char*)frame_info_ptr->frame_buffer, "eof", strlen("eof")) == 0) {
                        dprt("eof");
                        free(frame_info_ptr->frame_buffer);
                        free(frame_info_ptr);
                        break;
                    }

                    free(frame_info_ptr->frame_buffer);
                }
                if (frame_info_ptr) {
                    free(frame_info_ptr);
                }
            }
        }
    } while(0);
    if (demuxer_handle) {
        demuxer_close(demuxer_handle);
        demuxer_handle = NULL;
    }
    if (queue_data_to_decode) {
        buff_queue_close(queue_data_to_decode);
        queue_data_to_decode = NULL;
    }
    if (source) {
        src_close(source);
        source = NULL;
    }
    mh_free_all();
}

#ifdef __cplusplus
}
#endif
