#include "alsa_config.h"
#include "alsa_resample_process.h"
#include "hal_trace.h"

#ifdef ALSA_RESAMPLE_PROCESS_EN
#include "audio_resample_ex.h"
#include "resample_coef.h"
#include <stdlib.h>
#include <string.h>

#ifdef ALSA_RESAMPLE_IN_CP
#include "cp_server.h"
#include "hal_location.h"
#endif

#define ALSA_RESAMPLE_DEBUG_EN 1

#define ALSA_RESAMPLE_BUF_SIZE (12 * 1024)

#if (ALSA_RESAMPLE_PROCESS_CHANNEL_NUM == 1)
#define ALSA_RESAMPLE_TMP_BUF_SIZE (664)
#else
#define ALSA_RESAMPLE_TMP_BUF_SIZE (664 * 2)
#endif

#define ALSA_RESAMPLE_INSTANCE_COUNT (ALSA_PLAYBACK_INSTANCE_COUNT + 1)

#ifdef ALSA_RESAMPLE_IN_CP
CP_BSS_LOC
#endif
static uint8_t alsa_resample_tmp_buf[ALSA_RESAMPLE_TMP_BUF_SIZE * ALSA_RESAMPLE_INSTANCE_COUNT];

#ifdef ALSA_RESAMPLE_IN_CP
CP_BSS_LOC
#endif
static RESAMPLE_ID alsa_resample_id_array[ALSA_RESAMPLE_INSTANCE_COUNT];

#ifdef ALSA_RESAMPLE_IN_CP
CP_BSS_LOC
#endif
static uint8_t alsa_resample_map[ALSA_RESAMPLE_INSTANCE_COUNT] = {0};

#ifdef ALSA_RESAMPLE_IN_CP
CP_BSS_LOC
#endif
static uint8_t alsa_resample_out_buf[ALSA_RESAMPLE_BUF_SIZE * ALSA_RESAMPLE_INSTANCE_COUNT];

#ifdef ALSA_RESAMPLE_IN_CP
static void CP_TEXT_SRAM_LOC resample_process_cp_task(void *param)
{
    int ret = 0;
    uint32_t in_size = 0, out_size = 0;
    CP_MSG_RESAMP_T *resample_msg = (CP_MSG_RESAMP_T *)param;
    ret = audio_resample_ex_run((RESAMPLE_ID)resample_msg->handler_addr, (struct RESAMPLE_IO_BUF_T *)resample_msg->io_addr, &in_size, &out_size);
    resample_msg->out_size = out_size;
    resample_msg->in_size = in_size;
    resample_msg->result = ret;
}

static int audio_resample_send_to_cp(RESAMPLE_ID id, struct RESAMPLE_IO_BUF_T *io, uint32_t *in_size_ptr, uint32_t *out_size_ptr)
{
    CP_MSG_RESAMP_T resample_msg;
    resample_msg.handler_addr = (uint32_t)id;
    resample_msg.io_addr = (uint32_t)io;
    cp_server_send_msg_to_cp(CP_SRV_ID_RESAMP, (void *)&resample_msg);
    *in_size_ptr = resample_msg.in_size;
    *out_size_ptr = resample_msg.out_size;
    return resample_msg.result;
}

static int audio_resample_in_cp_init(void)
{
    static uint8_t audio_resample_in_cp_inited = 0;
    if (audio_resample_in_cp_inited)
        return 0;
    cp_server_register_task(CP_SRV_ID_RESAMP, resample_process_cp_task);
    audio_resample_in_cp_inited = 1;
    return 0;
}
#endif

#ifdef ALSA_RESAMPLE_IN_CP
CP_TEXT_SRAM_LOC
#endif
int new_alsa_resample(enum AUD_CHANNEL_NUM_T channels, enum AUD_BITS_T bits,
                      uint32_t sample_rate_src, uint32_t sample_rate_dst)
{
    int i;
    int id = -1;
    int ret;

    for (i = 0; i < ALSA_RESAMPLE_INSTANCE_COUNT; i++)
    {
        if (alsa_resample_map[i] == 0)
        {
            id = i;
            break;
        }
    }
    if (id == -1)
        return -1;

#ifdef ALSA_RESAMPLE_IN_CP
    audio_resample_in_cp_init();
#endif

    RESAMPLE_ID resample_id = alsa_resample_id_array[id];
    uint8_t *resample_buf = &alsa_resample_tmp_buf[id * ALSA_RESAMPLE_TMP_BUF_SIZE];
    struct RESAMPLE_CFG_T cfg;
    cfg.chans = channels;
    cfg.bits = bits;
    cfg.buf = resample_buf;
    cfg.size = ALSA_RESAMPLE_TMP_BUF_SIZE;
    cfg.coef = &resample_coef_any_up256_64;
    cfg.ratio_step = (float)sample_rate_src / sample_rate_dst;
    ret = audio_resample_ex_open(&cfg, &resample_id);
    if (ret != 0)
    {
        TRACE(0, "%s: audio_resample_ex_open error %d", __func__, ret);
        alsa_resample_map[id] = 0;
        return -1;
    }
    else
    {
#if ALSA_RESAMPLE_DEBUG_EN
        TRACE(0, "%s, new resample_id %p, id %d", __func__, resample_id, id);
#endif
        alsa_resample_map[id] = 1;
        alsa_resample_id_array[id] = resample_id;
        return id;
    }
}

void del_alsa_resample(int id)
{
    RESAMPLE_ID resample_id = alsa_resample_id_array[id];
#if ALSA_RESAMPLE_DEBUG_EN
    TRACE(0, "%s, resample_id %p, id %d", __func__, resample_id, id);
#endif
    audio_resample_ex_close(resample_id);
    alsa_resample_map[id] = 0;
    alsa_resample_id_array[id] = 0;
}

#ifdef ALSA_RESAMPLE_IN_CP
CP_TEXT_SRAM_LOC
#endif
static int alsa_resample_process_internal(int id, const int16_t *data_in, int16_t **data_out, uint32_t *in_out_len)
{
    RESAMPLE_ID resample_id = alsa_resample_id_array[id];
    if (resample_id == NULL)
    {
        TRACE(0, "%s: %d  resample_id %p is error", __func__, id, resample_id);
        return -1;
    }

#ifdef ALSA_RESAMPLE_IN_CP
    struct RESAMPLE_IO_BUF_T *io = (struct RESAMPLE_IO_BUF_T *)cp_heap_malloc(sizeof(struct RESAMPLE_IO_BUF_T));
    if (!io)
    {
        TRACE(0, "cp alloc resample_io_buf error");
        return -1;
    }
#else
    struct RESAMPLE_IO_BUF_T io_static;
    struct RESAMPLE_IO_BUF_T *io = &io_static;
#endif
    io->out_cyclic_start = NULL;
    io->out_cyclic_end = NULL;
    int ret;
    uint32_t in_len = *in_out_len;
    io->in_size = in_len;

#ifdef ALSA_RESAMPLE_IN_CP
    uint8_t *data_in_cp = (uint8_t *)cp_heap_malloc(in_len);
    memcpy(data_in_cp, (uint8_t *)data_in, in_len);
    io->in = (int16_t *)data_in_cp;
#else
    io->in = data_in;
#endif
    io->out = &alsa_resample_out_buf[id * ALSA_RESAMPLE_BUF_SIZE];
    io->out_size = ALSA_RESAMPLE_BUF_SIZE;
    uint32_t in_size, out_size;
#ifdef ALSA_RESAMPLE_IN_CP
    ret = audio_resample_send_to_cp(resample_id, io, &in_size, &out_size);
#else
    ret = audio_resample_ex_run(resample_id, io, &in_size, &out_size);
#endif

#if 0 /* use resample_any_up384_filter2 should not compensate gain */
    // Compensate resample gain loss
    int16_t *pcm = (int16_t *)io->out;
    for (int i = 0; i < out_size / sizeof(int16_t); i++) {
        int32_t tmp = (int32_t)roundf(pcm[i] * 1.0814f);
        pcm[i] = __SSAT(tmp, 16);
    }
#endif

#if ALSA_RESAMPLE_DEBUG_EN
    // TRACE(0, "%s: resample ret=%d, in_size=%u out_size=%u", __FUNCTION__, ret, in_size, out_size);
    // TRACE(0, "%s: after resample io->out_cyclic_start @ %p, io->out_cyclic_end @ %p, io->out @ %p, io->out + out_size @ %p",
    //   __FUNCTION__, io->out_cyclic_start, io->out_cyclic_end, &alsa_resample_out_buf[id * ALSA_RESAMPLE_BUF_SIZE], &alsa_resample_out_buf[id * ALSA_RESAMPLE_BUF_SIZE + out_size]);
    // ASSERT(out_size <= ALSA_RESAMPLE_BUF_SIZE, "alsa resample exceed out buf. %d %d", out_size, ALSA_RESAMPLE_BUF_SIZE);
#endif
    ASSERT(ret == RESAMPLE_STATUS_OUT_FULL || ret == RESAMPLE_STATUS_IN_EMPTY ||
               ret == RESAMPLE_STATUS_DONE,
           "Bad resample ret=%d resample_id %p, id %d, magic = %0x", ret, resample_id, id, *(uint32_t *)(resample_id));
#ifdef ALSA_RESAMPLE_IN_CP
    if (data_in_cp)
        cp_heap_free(data_in_cp);
    if (io)
        cp_heap_free(io);
#endif
    *data_out = (int16_t *)&alsa_resample_out_buf[id * ALSA_RESAMPLE_BUF_SIZE];
    *in_out_len = out_size;
    return 0;
}

#endif // ALSA_RESAMPLE_PROCESS_EN

struct alsa_resample
{
    int resample_id;
};

alsa_resample_t *alsa_resample_process_open(uint8_t channels, uint8_t bits, uint32_t sample_rate_src, uint32_t sample_rate_dst)
{
#ifndef ALSA_RESAMPLE_PROCESS_EN
    TRACE(0, "%s need define ALSA_RESAMPLE_PROCESS_EN, current not support", __func__);
    return NULL;
#else
    if (bits == 24 || bits == 32)
    {
        ASSERT(0, "%s cuurent not support", __func__);
    }

    alsa_resample_t *resample = NULL;
    int resample_id = -1;

    resample = (alsa_resample_t *)calloc(1, sizeof(alsa_resample_t));
    if (!resample)
    {
        TRACE(0, "%s resample alloc error", __func__);
        goto error_exit;
    }

    resample_id = new_alsa_resample(channels, bits, sample_rate_src, sample_rate_dst);
    if (resample_id < 0)
    {
        TRACE(0, "%s resample create error", __func__);
        goto error_exit;
    }

    resample->resample_id = resample_id;

    return resample;

error_exit:

    if (resample)
    {
        free(resample);
    }
    if (resample_id > -1)
    {
        del_alsa_resample(resample_id);
    }
    return NULL;
#endif
}

int alsa_resample_process(alsa_resample_t *resample, uint8_t **in_out_data, uint32_t *in_out_len)
{
#ifndef ALSA_RESAMPLE_PROCESS_EN
    TRACE(0, "%s need define ALSA_RESAMPLE_PROCESS_EN, current not support", __func__);
    return -1;
#else
    if (!resample)
    {
        TRACE(0, "%s resample NULL error", __func__);
        return -1;
    }

    int16_t *data_in = (int16_t *)(*in_out_data);
    int16_t *data_out = NULL;
    uint32_t data_length = *in_out_len;
    if (0 != alsa_resample_process_internal(resample->resample_id, data_in, &data_out, &data_length))
    {
        TRACE(0, "%s process error", __func__);
        return -1;
    }

    *in_out_len = data_length;
    *in_out_data = (uint8_t *)data_out;

    return 0;
#endif
}

int alsa_resample_process_close(alsa_resample_t *resample)
{
#ifndef ALSA_RESAMPLE_PROCESS_EN
    TRACE(0, "%s need define ALSA_RESAMPLE_PROCESS_EN, current not support", __func__);
    return -1;
#else
    if (!resample)
    {
        TRACE(0, "%s resample NULL error", __func__);
        return -1;
    }

    if (resample->resample_id > -1)
    {
        TRACE(0, "%s %d", __func__, __LINE__);
        del_alsa_resample(resample->resample_id);
        TRACE(0, "%s %d", __func__, __LINE__);
    }

    free(resample);

    return 0;
#endif
}

#ifdef ALSA_RESAMPLE_USER_HOOK_EN
static void alsa_resample_invoke_user_callback(uint8_t state)
{
    if (alsa_resample_user_cb)
    {
        alsa_resample_user_cb(state, alsa_resample_user_cb_arg);
    }
}

void alsa_resample_user_hook_register(alsa_resample_user_cb_t cb, void *arg)
{
    alsa_resample_user_cb = cb;
    alsa_resample_user_cb_arg = arg;
}
#endif