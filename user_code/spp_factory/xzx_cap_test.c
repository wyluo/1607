#include <string.h>
#include "xzx_hook.h"
#include "xzx_cap_test.h"

enum {
    ST_IDLE = 0,
    ST_DONE = 1,
    ST_RUNNING = 2,
    ST_FAILED = 3,
};

typedef struct {
    int32_t avg[XZX_CAP_CH_NUM];
    int32_t noise[XZX_CAP_CH_NUM];
} clear_result_t;

typedef struct {
    int32_t avg[XZX_CAP_CH_NUM];
    struct {
        int32_t offset;
        int32_t noise;
        int32_t diff;
        int32_t snr;
    } pad[XZX_CAP_PAD_NUM];
} diff_result_t;

// The status is written last by the cap sensor thread: a result is complete when it reads ST_DONE
static volatile uint8_t s_clear_status;
static volatile uint8_t s_diff_status;
static clear_result_t s_clear;
static diff_result_t s_diff;

// Cap sensor thread only, except s_frames = 0 before a start
static volatile uint32_t s_frames;
static int64_t s_sum[XZX_CAP_CH_NUM];
static int32_t s_min[XZX_CAP_CH_NUM];
static int32_t s_max[XZX_CAP_CH_NUM];

static void finish_clear(void)
{
    for (int i = 0; i < XZX_CAP_CH_NUM; i++) {
        s_clear.avg[i] = (int32_t)(s_sum[i] / XZX_CAP_FRAMES);
        s_clear.noise[i] = s_max[i] - s_min[i];
    }
    __sync_synchronize();
    s_clear_status = ST_DONE;
}

static void finish_diff(void)
{
    uint8_t status = ST_DONE;

    for (int i = 0; i < XZX_CAP_CH_NUM; i++) {
        s_diff.avg[i] = (int32_t)(s_sum[i] / XZX_CAP_FRAMES);
    }
    for (int i = 0; i < XZX_CAP_PAD_NUM; i++) {
        int pad = i, ref = i + XZX_CAP_PAD_NUM;

        s_diff.pad[i].offset = s_clear.avg[pad] - s_clear.avg[ref];
        s_diff.pad[i].noise = s_clear.noise[pad];
        s_diff.pad[i].diff = s_diff.avg[pad] - s_diff.avg[ref] - s_diff.pad[i].offset;
        if (s_diff.pad[i].noise == 0) {
            status = ST_FAILED;
            s_diff.pad[i].snr = 0;
        } else {
            s_diff.pad[i].snr = s_diff.pad[i].diff / s_diff.pad[i].noise;
        }
    }
    __sync_synchronize();
    s_diff_status = status;
}

void xzx_cap_frame_hook(const uint32_t *sdm, uint32_t ch_num)
{
    if (s_clear_status != ST_RUNNING && s_diff_status != ST_RUNNING) {
        return;
    }
    if (ch_num < XZX_CAP_CH_NUM) {
        return;
    }
    for (int i = 0; i < XZX_CAP_CH_NUM; i++) {
        int32_t v = (int32_t)sdm[i];

        if (s_frames == 0) {
            s_sum[i] = 0;
            s_min[i] = s_max[i] = v;
        }
        s_sum[i] += v;
        if (v < s_min[i]) {
            s_min[i] = v;
        }
        if (v > s_max[i]) {
            s_max[i] = v;
        }
    }
    if (++s_frames < XZX_CAP_FRAMES) {
        return;
    }
    if (s_clear_status == ST_RUNNING) {
        finish_clear();
    } else {
        finish_diff();
    }
}

void xzx_cap_clear_start(void)
{
    if (s_clear_status == ST_RUNNING) {
        return;
    }
    // A new clear result makes the old diff result useless
    s_diff_status = ST_IDLE;
    s_frames = 0;
    __sync_synchronize();
    s_clear_status = ST_RUNNING;
}

bool xzx_cap_diff_start(void)
{
    if (s_clear_status != ST_DONE) {
        return false;
    }
    if (s_diff_status != ST_RUNNING) {
        s_frames = 0;
        __sync_synchronize();
        s_diff_status = ST_RUNNING;
    }
    return true;
}

static uint8_t put_result(uint8_t *out, uint8_t status, const void *result, uint8_t size)
{
    out[0] = status;
    if (status != ST_DONE) {
        return 1;
    }
    memcpy(&out[1], result, size);      // i32 LE, same as the CPU
    return 1 + size;
}

uint8_t xzx_cap_clear_get(uint8_t *out)
{
    return put_result(out, s_clear_status, &s_clear, sizeof(s_clear));
}

uint8_t xzx_cap_diff_get(uint8_t *out)
{
    return put_result(out, s_diff_status, &s_diff, sizeof(s_diff));
}
