#include "sync_time.h"
#include "player_common.h"

typedef struct {
    uint32_t time_base_high;
    uint32_t time_base_low;
    int pcm_frame_duration; //us
    int first;
    int frame_index; // 表示已经播放完成了的序号
} time_ctx;

void time_close(void* handle) {
    if (!handle) return;
    time_ctx* ctx = (time_ctx*)handle;
    free(ctx);
}

void* time_open() { 
    time_ctx* ctx;
    do {
        ctx = (time_ctx *)malloc(sizeof(time_ctx));
        if (!ctx) {
            eprt("Err:malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(time_ctx));
        return ctx;
    } while(0);

    time_close(ctx);
    return NULL;
}


void time_set_basetime(void* handle, uint32_t h, uint32_t l, int ignore_index) {
    if (!handle) return;
    time_ctx* ctx = (time_ctx*)handle;

    if (ignore_index == 1) {
        ctx->time_base_high = h;
        ctx->time_base_low = l;
        dprt("high %u low %u", ctx->time_base_high, ctx->time_base_low);
        return;
    }

    if (ctx->frame_index == 0) {
        ctx->time_base_high = h;
        ctx->time_base_low = l;
    } else if (ctx->frame_index > 0) {
        ctx->time_base_high = h;
        ctx->time_base_low = l - ctx->frame_index * ctx->pcm_frame_duration;
    }

    dprt("high %u low %u", ctx->time_base_high, ctx->time_base_low);
}

int time_get_pcm_frame_duration(void* handle) {
    if (!handle) return 0;
    time_ctx* ctx = (time_ctx*)handle;
    return ctx->pcm_frame_duration;
}

void time_set_pcm_frame_duration(void* handle, int pcm_frame_duration) {
    if (!handle) return;
    time_ctx* ctx = (time_ctx*)handle;
    ctx->pcm_frame_duration = pcm_frame_duration;
}

int time_set_pcm_frame_duration_by_samplerate(void* handle, int sample_rate, int channel, int sample_bytes) {
    if (!handle) return 0;
    if (sample_bytes <= 0 || sample_rate <= 0 || channel <= 0) {
        return 0;
    }
    time_ctx* ctx = (time_ctx*)handle;
    float duration = (sample_bytes * 1000.0) / sample_rate / channel / 2 * 1000;
    ctx->pcm_frame_duration = (int)duration;
    dprt("%d %d %d duration %d", sample_bytes, sample_rate, channel, ctx->pcm_frame_duration);
    return ctx->pcm_frame_duration;
}

int time_check_frame_valid(void* handle, unsigned int index) {
    return 1;
}

int time_wait_frame_ready(void* handle, unsigned int index) {
    if (!handle) return -1;
    time_ctx* ctx = (time_ctx*)handle;

    uint32_t frame_ready_h =  ctx->time_base_high;
    uint32_t frame_ready_l =  ctx->time_base_low + index * ctx->pcm_frame_duration;

    uint32_t high;
    uint32_t low;

#ifdef RTOS
    while(1) {
        get_tfs_time(&high, &low);
        if (high > frame_ready_h) { break; } 
        if (high == frame_ready_h && low > frame_ready_l) { break; } 
        delay_ms(1);
    } 
#endif

    if (index == 0) {
        eprt("%d now:%u %u ex:%u %u\n", index, high, low, frame_ready_h, frame_ready_l);
    }

    return 0;
}

int time_get_position(void* handle) {
    if (!handle) return 0;
    time_ctx* ctx = (time_ctx*)handle;
    return ctx->frame_index  * ctx->pcm_frame_duration / 1000;
}

int time_get_frame_index(void* handle) {
    CHECK_RET_RETURN(!handle, 0, "!handle");
    time_ctx* ctx = (time_ctx*)handle;
    return ctx->frame_index;
}

void time_set_frame_index(void* handle, int index) {
    CHECK_RET_RETURN_NULL(!handle, "!handle");
    time_ctx* ctx = (time_ctx*)handle;
    ctx->frame_index = index;
}