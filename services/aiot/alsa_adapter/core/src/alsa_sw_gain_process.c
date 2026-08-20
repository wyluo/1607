#include "alsa_config.h"
#include "alsa_sw_gain_process.h"
#include "hal_trace.h"

#ifdef ALSA_SW_GAIN_PROCESS_EN
#include "alsa_sw_gain_process.h"
#include "hal_aud.h"
#include "alsa.h"
#include "alsa_os.h"
#include "eq_cfg.h"
#include "hal_codec.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "cmsis.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "af_stream_sw_gain.h"

// #define ALSA_SW_GAIN_PROCESS_STAT_EN

#define ALSA_SW_GAIN_PROCESS_COUNT_EN

#define ALSA_SW_GAIN_PRE_COMPENSATION_EN

#define ALSA_SW_GAIN_FADEOUT_FINISH_SEM_EN

#define ALSA_SW_GAIN_FADE_INOUT_FINISH_PRECISION 10000

#define ALSA_SW_GAIN_INSTANCE_COUNT (ALSA_PLAYBACK_INSTANCE_COUNT + 1)

#define ALSA_USER_SW_GAIN_HANDLE_ID (ALSA_PLAYBACK_INSTANCE_COUNT)

typedef enum
{
    FADE_INOUT_ERROR = -1,
    FADE_INOUT_NONE = 0,
    FADE_IN,
    FADE_OUT_START,
    FADE_OUT_STOP,
} fade_inout_state_t;

typedef struct
{
    uint8_t id;
    float target_coef;
    uint8_t need_notify;

    float coefs_b[3];
    float coefs_a[3];
    float history_x[2];
    float history_y[2];
    float f0;
} sw_gain_iir_t;

struct alsa_sw_gain_handle
{
    uint8_t id;
    uint8_t channels;
    uint8_t bits;
    uint32_t sample_rate;
    sw_gain_iir_t iir;
    uint8_t process_bypass;
    fade_inout_state_t fade_inout_state;
    alsa_sw_gain_fade_inout_finish_notify_t fade_in_finish_notify;
    alsa_sw_gain_fade_inout_finish_notify_t fade_out_finish_notify;
    uint8_t fade_in_skip_zero;
    bool fade_in_out_bypass;
#ifdef ALSA_SW_GAIN_PROCESS_COUNT_EN
    uint32_t process_count;
#endif
#ifdef ALSA_SW_GAIN_PRE_COMPENSATION_EN
    uint8_t pre_compensation_enable;
    float pre_compensation_coef;
#endif
#ifdef ALSA_SW_GAIN_FADEOUT_FINISH_SEM_EN
    alsa_os_semaphore_t fadeout_finish_sem;
#endif
    uint32_t fadeout_remain_sample_count;
    uint32_t fadeout_estimate_sample_count;
    bool in_fadeout;
};

static float alsa_sw_gain_output_coef;

static void alsa_sw_gain_process_open_internal(sw_gain_iir_t *iir, uint32_t sample_rate, uint8_t id);
static void alsa_sw_gain_process_adjust_fade_inout_coef_internal(sw_gain_iir_t *iir, float f0, uint32_t sample_rate);
static void alsa_sw_gain_process_reset_internal(sw_gain_iir_t *iir);
static uint32_t alsa_sw_gain_process_internal(uint8_t *buf, uint32_t size,
                                              enum AUD_BITS_T bits, enum AUD_CHANNEL_NUM_T chans,
                                              sw_gain_iir_t *iir, float coef);
static uint32_t alsa_sw_gain_calcu_zero_data(alsa_sw_gain_t *sw_gain, uint8_t *buf, uint32_t len);

static void alsa_sw_gain_process_internal_fade_bypass(uint8_t *buf, uint32_t size,
                                                      enum AUD_BITS_T bits, enum AUD_CHANNEL_NUM_T chans,
                                                      float coef);

static void alsa_sw_gain_output_gain_changed(float coef);

static fade_inout_state_t alsa_sw_gain_fade_out_notify(alsa_sw_gain_t *sw_gain, float current_coef, uint32_t process_length);

static uint32_t alsa_sw_gain_fade_inout_sample_count_estimate(alsa_sw_gain_t *sw_gain, float target_coef);

#ifdef IIR_LOWPASS_COEF_DEBUG
static void iir_lowpass_coefs_printf(float *coefs, uint8_t coefs_count);
#endif

static alsa_sw_gain_t *get_alsa_sw_gain_by_iir_id(sw_gain_iir_t *iir);

static alsa_os_mutex_t alsa_sw_gain_array_mtx = NULL;
static alsa_sw_gain_t *alsa_sw_gain_array[ALSA_SW_GAIN_INSTANCE_COUNT] = {0};

alsa_sw_gain_t *alsa_get_sw_gain_by_id(uint8_t id)
{
    alsa_sw_gain_t *sw_gain = NULL;
    alsa_os_mutex_wait(alsa_sw_gain_array_mtx, osWaitForever);
    sw_gain = alsa_sw_gain_array[id];
    alsa_os_mutex_release(alsa_sw_gain_array_mtx);
    return sw_gain;
}

void alsa_sw_gain_process_init(void)
{
    if (alsa_sw_gain_array_mtx)
        return;

    alsa_sw_gain_array_mtx = alsa_os_mutex_create();
    ASSERT(alsa_sw_gain_array_mtx, "%s alsa_sw_gain_array_mtx create error", __func__);
    hal_codec_set_sw_output_coef_callback(alsa_sw_gain_output_gain_changed);
}

alsa_sw_gain_t *alsa_sw_gain_process_open(uint8_t id, uint8_t channels, uint8_t bits, uint32_t sample_rate)
{
    alsa_sw_gain_t *sw_gain = NULL;

    sw_gain = (alsa_sw_gain_t *)calloc(1, sizeof(alsa_sw_gain_t));
    if (!sw_gain)
    {
        TRACE(0, "%s alloc sw_gain error", __func__);
        goto error_exit;
    }

#ifdef ALSA_SW_GAIN_FADEOUT_FINISH_SEM_EN
    alsa_os_semaphore_t fadeout_finish_sem = alsa_os_semaphore_create(1, 0);
    if (!fadeout_finish_sem)
    {
        TRACE(0, "%s fadeout_finish_sem create error", __func__);
        goto error_exit;
    }
#endif

    sw_gain->channels = channels;
    sw_gain->bits = bits;
    sw_gain->sample_rate = sample_rate;
#ifdef ALSA_SW_GAIN_FADEOUT_FINISH_SEM_EN
    sw_gain->fadeout_finish_sem = fadeout_finish_sem;
#endif
    alsa_os_mutex_wait(alsa_sw_gain_array_mtx, osWaitForever);
    sw_gain->id = id;
    alsa_sw_gain_array[id] = sw_gain;
    alsa_os_mutex_release(alsa_sw_gain_array_mtx);

    alsa_sw_gain_process_open_internal(&sw_gain->iir, sample_rate, id);

#ifdef ALSA_SW_GAIN_PROCESS_COUNT_EN
    sw_gain->process_count = 0;
#endif

    return sw_gain;

error_exit:

    if (sw_gain)
    {
        free(sw_gain);
    }
    return NULL;
}

int alsa_sw_gain_process_reset(alsa_sw_gain_t *sw_gain)
{
    if (sw_gain)
    {
        TRACE(0, "%s %d", __func__, sw_gain->id);
        alsa_sw_gain_process_reset_internal(&sw_gain->iir);
    }
    return 0;
}

int alsa_sw_gain_process_fade_inout_bypass(alsa_sw_gain_t *sw_gain, uint8_t bypass)
{
    if (sw_gain)
    {
        sw_gain->fade_in_out_bypass = bypass;
    }
    return 0;
}

int alsa_sw_gain_process_close(alsa_sw_gain_t *sw_gain)
{
    if (sw_gain)
    {
#ifdef ALSA_SW_GAIN_FADEOUT_FINISH_SEM_EN
        if (sw_gain->fadeout_finish_sem)
        {
            if (0 != alsa_os_semaphore_delete(sw_gain->fadeout_finish_sem))
            {
                TRACE(0, "%s fadeout_finish_sem delete error", __func__);
            }
        }
#endif
        alsa_sw_gain_process_reset_internal(&sw_gain->iir);
        alsa_os_mutex_wait(alsa_sw_gain_array_mtx, osWaitForever);
        alsa_sw_gain_array[sw_gain->id] = NULL;
        alsa_os_mutex_release(alsa_sw_gain_array_mtx);
        free(sw_gain);
    }
    return 0;
}

int alsa_sw_gain_process(alsa_sw_gain_t *sw_gain, uint8_t *buf, uint32_t *len)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    if (!len)
    {
        TRACE(0, "%s len NULL error", __func__);
        return -1;
    }

    float coef = alsa_sw_gain_output_coef;
    uint8_t *process_buf = buf;
    uint32_t process_len = *len;

    if (sw_gain->fade_in_out_bypass)
    {
        if (sw_gain->process_bypass)
        {
            coef = 1.0f;
        }
        alsa_sw_gain_process_internal_fade_bypass(process_buf, process_len, sw_gain->bits, sw_gain->channels, coef);
#ifdef ALSA_SW_GAIN_PROCESS_COUNT_EN
        if (sw_gain->process_count % 1000 == 0)
        {
            TRACE(0, "sw_gain_process_count %d(%d) sw_gain_process coef = %08d", sw_gain->process_count, sw_gain->id, (int32_t)(coef * 10000000));
        }
        sw_gain->process_count++;
#endif
        return 0;
    }

    if (sw_gain->fade_inout_state == FADE_IN)
    {
        coef = alsa_sw_gain_output_coef;
        sw_gain->iir.need_notify = 1;
        if (sw_gain->fade_in_skip_zero)
        {
            uint32_t skip_length = alsa_sw_gain_calcu_zero_data(sw_gain, process_buf, process_len);
            if (skip_length > process_len)
            {
                TRACE(0, "fade_in skip_length %d large than process_len %d", skip_length, process_len);
                skip_length = 0;
            }
            if (skip_length != 0 &&
                sw_gain->channels == 2 &&
                skip_length % 2 != 0)
            {
                TRACE(0, "fade_in skip_length %d, but channle is 2. adjust skip_length to %d", skip_length, skip_length - 1);
                skip_length -= 1;
            }
            if (skip_length < process_len)
            {
                TRACE(0, "fade_in skip 0 finish.");
                sw_gain->fade_in_skip_zero = 0;
            }
            process_buf += skip_length;
            process_len -= skip_length;
            if (process_len == 0)
            {
                TRACE(0, "sw_gain fade in process_len 0");
                return 0;
            }
        }
    }

    if (sw_gain->process_bypass)
    {
        coef = 1.0f;
    }

    if (sw_gain->fade_inout_state == FADE_OUT_START)
    {
        bool fadeout = true;
        if (sw_gain->fadeout_estimate_sample_count)
        {
            fadeout = false;
            if (sw_gain->fadeout_remain_sample_count <= sw_gain->fadeout_estimate_sample_count)
                fadeout = true;
        }
        if (sw_gain->in_fadeout)
        {
            fadeout = true;
        }

        if (fadeout)
        {
            coef = 0.0f;
            if (!sw_gain->in_fadeout)
            {
                sw_gain->in_fadeout = true;
                TRACE(0, "in_fadeout 1");
            }
            sw_gain->iir.need_notify = 1;
        }
    }

    if (sw_gain->fade_inout_state == FADE_OUT_STOP)
    {
        // TRACE(0, "in_fadeout 3");
        coef = 0.0f;
    }

    uint32_t sw_gain_process_len =
        alsa_sw_gain_process_internal(process_buf, process_len, sw_gain->bits, sw_gain->channels, &sw_gain->iir, coef);
    if (sw_gain_process_len < process_len)
    {
        *len = sw_gain_process_len;
    }

#ifdef ALSA_SW_GAIN_PROCESS_COUNT_EN
    if (sw_gain->process_count % 1000 == 0)
    {
        TRACE(0, "sw_gain_process_count %d(%d) sw_gain_process coef = %08d", sw_gain->process_count, sw_gain->id, (int32_t)(coef * 10000000));
    }
    sw_gain->process_count++;
#endif
    if (af_stream_sw_gain_get_position(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK) == AF_STREAM_SW_GAIN_POS_NORMAL)
    {
        af_stream_sw_gain_set_position(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_STREAM_SW_GAIN_POS_ALT);
    }

    return 0;
}

int alsa_sw_gain_process_adjust_fade_inout_coef(alsa_sw_gain_t *sw_gain, float coef)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    alsa_sw_gain_process_adjust_fade_inout_coef_internal(&sw_gain->iir, coef, sw_gain->sample_rate);

    return 0;
}

static alsa_sw_gain_t *alsa_user_sw_gain = NULL;

int alsa_user_sw_gain_open(uint8_t channels, uint8_t bits, uint32_t sample_rate, float f0)
{
    alsa_sw_gain_t *sw_gain = NULL;

    if (alsa_user_sw_gain)
    {
        TRACE(0, "%s already open", __func__);
        return 0;
    }

    sw_gain = alsa_sw_gain_process_open(ALSA_USER_SW_GAIN_HANDLE_ID, channels, bits, sample_rate);
    if (!sw_gain)
    {
        return -1;
    }
    else
    {
        alsa_user_sw_gain = sw_gain;
        alsa_sw_gain_process_adjust_fade_inout_coef_internal(&sw_gain->iir, f0, sample_rate);
        return 0;
    }
}

int alsa_user_sw_gain_process(uint8_t *buf, uint32_t len)
{
    if (!alsa_user_sw_gain)
    {
        TRACE(0, "%s alsa_user_sw_gain NULL error", __func__);
        return -1;
    }

    uint32_t process_len = len;

    return alsa_sw_gain_process(alsa_user_sw_gain, buf, &process_len);
}

int alsa_user_sw_gain_close(void)
{
    if (!alsa_user_sw_gain)
    {
        TRACE(0, "%s alsa_user_sw_gain NULL error", __func__);
        return -1;
    }

    alsa_sw_gain_process_close(alsa_user_sw_gain);
    alsa_user_sw_gain = NULL;

    return 0;
}

int alsa_user_sw_gain_fade_in(bool skip_zero_data)
{
    if (!alsa_user_sw_gain)
    {
        TRACE(0, "%s alsa_user_sw_gain NULL error", __func__);
        return -1;
    }

    return alsa_sw_gain_fade_in(alsa_user_sw_gain, skip_zero_data);
}

int alsa_user_sw_gain_fade_out(void)
{
    if (!alsa_user_sw_gain)
    {
        TRACE(0, "%s alsa_user_sw_gain NULL error", __func__);
        return -1;
    }

    return alsa_sw_gain_fade_out(alsa_user_sw_gain, 0);
}

static void alsa_sw_gain_output_gain_changed(float coef)
{
    TRACE(0, "%s coef: %08d => %08d", __func__, (int32_t)(alsa_sw_gain_output_coef * 10000000), (int32_t)(coef * 10000000));
    alsa_sw_gain_output_coef = coef;
}

#ifdef IIR_LOWPASS_COEF_DEBUG
static void iir_lowpass_coefs_printf(float *coefs, uint8_t coefs_count)
{
    for (int i = 0; i < coefs_count; i++)
    {
        TRACE(0, "coef[%d] => %d", i, (int32_t)(10000000000 * coefs[i]));
    }
}
#endif

static void alsa_sw_gain_process_open_internal(sw_gain_iir_t *iir, uint32_t sample_rate, uint8_t id)
{
    if (!iir)
    {
        TRACE(0, "%s iir NULL error", __func__);
        return;
    }

    iir->id = id;

    float coefs[6], gain = 0.0f, f0 = 30.0f, Q = 0.5f; // f0 larger means converge faster
    iir_lowspass_coefs_generate(gain, f0 / sample_rate, Q, coefs);

#ifdef IIR_LOWPASS_COEF_DEBUG
    TRACE(0, "f0 = %d", (int32_t)f0);
    iir_lowpass_coefs_printf(coefs, 6);
#endif

    iir->coefs_b[0] = coefs[3];
    iir->coefs_b[1] = coefs[4];
    iir->coefs_b[2] = coefs[5];
    iir->coefs_a[0] = coefs[0];
    iir->coefs_a[1] = coefs[1];
    iir->coefs_a[2] = coefs[2];

    iir->history_x[0] = 0.0f;
    iir->history_x[1] = 0.0f;
    iir->history_y[0] = 0.0f;
    iir->history_y[1] = 0.0f;
    iir->f0 = 30.0f;
}

static void alsa_sw_gain_process_adjust_fade_inout_coef_internal(sw_gain_iir_t *iir, float f0, uint32_t sample_rate)
{
    if (!iir)
    {
        TRACE(0, "%s iir NULL error", __func__);
        return;
    }

    if (!(iir->history_x[0] == 0.0f &&
          iir->history_x[1] == 0.0f &&
          iir->history_y[0] == 0.0f &&
          iir->history_y[1] == 0.0f))
    {
        TRACE(0, "%s not support", __func__);
        return;
    }

    if (iir->f0 == f0)
    {
        TRACE(0, "%s same f0", __func__);
        return;
    }

    float coefs[6], gain = 0.0f, Q = 0.5f;
    iir_lowspass_coefs_generate(gain, f0 / sample_rate, Q, coefs);

#ifdef IIR_LOWPASS_COEF_DEBUG
    TRACE(0, "f0 = %d", (int32_t)f0);
    iir_lowpass_coefs_printf(coefs, 6);
#endif

    iir->coefs_b[0] = coefs[3];
    iir->coefs_b[1] = coefs[4];
    iir->coefs_b[2] = coefs[5];
    iir->coefs_a[0] = coefs[0];
    iir->coefs_a[1] = coefs[1];
    iir->coefs_a[2] = coefs[2];

    TRACE(0, "sw_gain adjust iir coef");
    return;
}

static void alsa_sw_gain_process_reset_internal(sw_gain_iir_t *iir)
{
    iir->history_x[0] = 0.0f;
    iir->history_x[1] = 0.0f;
    iir->history_y[0] = 0.0f;
    iir->history_y[1] = 0.0f;
}

static float sw_gain_fade_out_coef_adjust(alsa_sw_gain_t *sw_gain, uint32_t sample_count, float cur_coef, uint8_t iter_samples)
{
    if (sw_gain->in_fadeout ||
        sw_gain->fadeout_estimate_sample_count == 0 ||
        sw_gain->fadeout_remain_sample_count == 0)
    {
        return cur_coef;
    }

    if (sw_gain->fadeout_remain_sample_count == sw_gain->fadeout_estimate_sample_count ||
        sw_gain->fadeout_remain_sample_count == sw_gain->fadeout_estimate_sample_count + 1)
    {
        sw_gain->in_fadeout = true;
        TRACE(0, "in_fadeout 2 %d %d", sw_gain->fadeout_remain_sample_count, sw_gain->fadeout_remain_sample_count);
        cur_coef = 0.0f;
    }
    sw_gain->fadeout_remain_sample_count -= iter_samples;
    ASSERT(!(sw_gain->fadeout_remain_sample_count % iter_samples), "%s remain %d iter %d", __func__,
           sw_gain->fadeout_remain_sample_count, iter_samples);
    if (sw_gain->fadeout_remain_sample_count == 0)
    {
        sw_gain->in_fadeout = false;
        sw_gain->fadeout_estimate_sample_count = 0;
    }
    return cur_coef;
}

static int af_codec_sw_gain_process_enabled = 1;
void af_codec_sw_gain_process_disable(void)
{
    if(af_codec_sw_gain_process_enabled)
        af_codec_sw_gain_process_enabled = 0;
}
static void af_codec_sw_gain_process_enable(void)
{
    if(!af_codec_sw_gain_process_enabled)
        af_codec_sw_gain_process_enabled = 1;
}
static inline int af_codec_sw_gain_process_is_enable(void)
{
    return af_codec_sw_gain_process_enabled;
}

static uint32_t alsa_sw_gain_process_internal(uint8_t *buf, uint32_t size,
                                              enum AUD_BITS_T bits, enum AUD_CHANNEL_NUM_T chans,
                                              sw_gain_iir_t *iir, float coef)
{
    af_codec_sw_gain_process_disable();

    uint32_t i, pcm_len;
    int32_t pcm_out_l;
    int32_t pcm_out_r;
    uint32_t process_len = size;

    float output_gain = coef;

#ifdef ALSA_SW_GAIN_PROCESS_STAT_EN
    TRACE(0, "%s coef: %08d", __func__, (int32_t)(coef * 10000000));
#endif

    float coefs_b0, coefs_b1, coefs_b2;
    float coefs_a1, coefs_a2;
    float history_x0, history_x1;
    float history_y0, history_y1;

    coefs_b0 = iir->coefs_b[0];
    coefs_b1 = iir->coefs_b[1];
    coefs_b2 = iir->coefs_b[2];

    coefs_a1 = iir->coefs_a[1];
    coefs_a2 = iir->coefs_a[2];

    history_x0 = iir->history_x[0];
    history_x1 = iir->history_x[1];

    history_y0 = iir->history_y[0];
    history_y1 = iir->history_y[1];

    iir->target_coef = coef;

    alsa_sw_gain_t *sw_gain = get_alsa_sw_gain_by_iir_id(iir);
    ASSERT(sw_gain, "%s sw_gain NULL", __func__);

#ifdef ALSA_SW_GAIN_PROCESS_STAT_EN
    TRACE(0, "chans:%d,bits:%d,size:%d", chans, bits, size);
    uint32_t lock;
    lock = int_lock();
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

    if (chans == AUD_CHANNEL_NUM_1)
    {
        if (bits <= AUD_BITS_16)
        {
            pcm_len = size / sizeof(int16_t);
            int16_t *pcm_buf = (int16_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                coef = sw_gain_fade_out_coef_adjust(sw_gain, i, coef, 1);
                if (iir->target_coef != coef)
                {
                    iir->target_coef = coef;
                }
                output_gain = coef * coefs_b0 + history_x0 * coefs_b1 + history_x1 * coefs_b2 - history_y0 * coefs_a1 - history_y1 * coefs_a2;
                history_y1 = history_y0;
                history_y0 = output_gain;
                history_x1 = history_x0;
                history_x0 = coef;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                if (FADE_OUT_STOP == alsa_sw_gain_fade_out_notify(sw_gain, output_gain, i * sizeof(int16_t)))
                {
                    process_len = i * sizeof(int16_t);
                }
                i++;
            }
        }
        else
        {
            pcm_len = size / sizeof(int32_t);
            int32_t *pcm_buf = (int32_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                coef = sw_gain_fade_out_coef_adjust(sw_gain, i, coef, 1);
                if (iir->target_coef != coef)
                {
                    iir->target_coef = coef;
                }
                output_gain = coef * coefs_b0 + history_x0 * coefs_b1 + history_x1 * coefs_b2 - history_y0 * coefs_a1 - history_y1 * coefs_a2;
                history_y1 = history_y0;
                history_y0 = output_gain;
                history_x1 = history_x0;
                history_x0 = coef;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                if (FADE_OUT_STOP == alsa_sw_gain_fade_out_notify(sw_gain, output_gain, i * sizeof(int32_t)))
                {
                    process_len = i * sizeof(int32_t);
                }
                i++;
            }
        }
    }
    else if (chans == AUD_CHANNEL_NUM_2)
    {
        if (bits <= AUD_BITS_16)
        {
            pcm_len = size / sizeof(int16_t);
            int16_t *pcm_buf = (int16_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                coef = sw_gain_fade_out_coef_adjust(sw_gain, i, coef, 2);
                if (iir->target_coef != coef)
                {
                    iir->target_coef = coef;
                }
                output_gain = coef * coefs_b0 + history_x0 * coefs_b1 + history_x1 * coefs_b2 - history_y0 * coefs_a1 - history_y1 * coefs_a2;
                history_y1 = history_y0;
                history_y0 = output_gain;
                history_x1 = history_x0;
                history_x0 = coef;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 16);
                if (FADE_OUT_STOP == alsa_sw_gain_fade_out_notify(sw_gain, output_gain, i * sizeof(int16_t)))
                {
                    process_len = i * sizeof(int16_t);
                }
                i = i + 2;
            }
        }
        else
        {
            pcm_len = size / sizeof(int32_t);
            int32_t *pcm_buf = (int32_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                coef = sw_gain_fade_out_coef_adjust(sw_gain, i, coef, 2);
                if (iir->target_coef != coef)
                {
                    iir->target_coef = coef;
                }
                output_gain = coef * coefs_b0 + history_x0 * coefs_b1 + history_x1 * coefs_b2 - history_y0 * coefs_a1 - history_y1 * coefs_a2;
                history_y1 = history_y0;
                history_y0 = output_gain;
                history_x1 = history_x0;
                history_x0 = coef;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 24);
                if (FADE_OUT_STOP == alsa_sw_gain_fade_out_notify(sw_gain, output_gain, i * sizeof(int32_t)))
                {
                    process_len = i * sizeof(int32_t);
                }
                i = i + 2;
            }
        }
    }

    iir->history_y[1] = history_y1;
    iir->history_y[0] = history_y0;
    iir->history_x[1] = history_x1;
    iir->history_x[0] = history_x0;

#ifdef ALSA_SW_GAIN_PROCESS_STAT_EN
    uint32_t end_ticks = hal_fast_sys_timer_get();
    int_unlock(lock);
    TRACE(0, "[%s] takes %d us", __func__, FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return process_len;
}

int alsa_sw_gain_process_bypass(alsa_sw_gain_t *sw_gain, uint8_t bypass)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    sw_gain->process_bypass = bypass;
    return 0;
}

static alsa_sw_gain_t *get_alsa_sw_gain_by_iir_id(sw_gain_iir_t *iir)
{
    return alsa_get_sw_gain_by_id(iir->id);
}

static fade_inout_state_t alsa_sw_gain_fade_out_notify(alsa_sw_gain_t *sw_gain, float current_coef, uint32_t process_length)
{
    if (!sw_gain)
        return FADE_INOUT_ERROR;

    if (sw_gain->iir.need_notify == 0)
    {
        return FADE_INOUT_NONE;
    }

    if (sw_gain->in_fadeout == false)
    {
        return FADE_INOUT_NONE;
    }

    if (sw_gain->fade_inout_state == FADE_OUT_STOP)
    {
        sw_gain->fade_inout_state = FADE_INOUT_NONE;
    }

    if (sw_gain->fade_inout_state == FADE_INOUT_NONE)
    {
        return FADE_INOUT_NONE;
    }

    fade_inout_state_t state = FADE_INOUT_NONE;
    int32_t current_coef_i32 = (int32_t)(current_coef * ALSA_SW_GAIN_FADE_INOUT_FINISH_PRECISION);
    int32_t target_coef_i32 = (int32_t)(sw_gain->iir.target_coef * ALSA_SW_GAIN_FADE_INOUT_FINISH_PRECISION);

    if (current_coef_i32 == target_coef_i32)
    {
        if (sw_gain->fade_inout_state == FADE_OUT_START)
        {
            sw_gain->fade_inout_state = FADE_OUT_STOP;
            TRACE(0, "FADE_OUT_STOP. coef = %d. process_length = %d", target_coef_i32, process_length);
            if (sw_gain->fade_out_finish_notify)
            {
                sw_gain->fade_out_finish_notify(sw_gain->id);
                alsa_sw_gain_process_reset(sw_gain);
                state = FADE_OUT_STOP;
            }
            sw_gain->iir.need_notify = 0;
        }
    }

    return state;
}

int alsa_sw_gain_fade_in(alsa_sw_gain_t *sw_gain, bool skip_zero_data)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    if (!(sw_gain->fade_inout_state == FADE_OUT_STOP || sw_gain->fade_inout_state == FADE_INOUT_NONE))
    {
        TRACE(0, "fadein state %d => %d", sw_gain->fade_inout_state, FADE_IN);
    }

    alsa_sw_gain_process_reset(sw_gain);
    sw_gain->fade_inout_state = FADE_IN;
    sw_gain->fade_in_skip_zero = skip_zero_data;
    TRACE(0, "FADE_IN");
    return 0;
}

int alsa_sw_gain_fade_out(alsa_sw_gain_t *sw_gain, uint32_t remain_sample_count)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    if (sw_gain->fade_inout_state == FADE_OUT_START ||
        sw_gain->fade_inout_state == FADE_OUT_STOP ||
        sw_gain->fade_inout_state == FADE_INOUT_NONE)
    {
        return 0;
    }

    sw_gain->fade_inout_state = FADE_OUT_START;
    TRACE(0, "FADE_OUT_START.");

    if (remain_sample_count && sw_gain->fadeout_estimate_sample_count == 0)
    {
        sw_gain->fadeout_remain_sample_count = remain_sample_count;
        sw_gain->fadeout_estimate_sample_count = alsa_sw_gain_fade_inout_sample_count_estimate(sw_gain, 0.0f);
        TRACE(0, "fadeout estimate %d, remain %d",
              sw_gain->fadeout_estimate_sample_count,
              sw_gain->fadeout_remain_sample_count);
    }

    return 0;
}

static uint32_t alsa_sw_gain_fade_inout_sample_count_estimate(alsa_sw_gain_t *sw_gain, float target_coef)
{
    float output_gain = 0.0f;
    float coefs_b0, coefs_b1, coefs_b2;
    float coefs_a1, coefs_a2;
    float history_x0, history_x1;
    float history_y0, history_y1;

    uint32_t sample_count = 0;
    sw_gain_iir_t *iir = &sw_gain->iir;

    coefs_b0 = iir->coefs_b[0];
    coefs_b1 = iir->coefs_b[1];
    coefs_b2 = iir->coefs_b[2];
    coefs_a1 = iir->coefs_a[1];
    coefs_a2 = iir->coefs_a[2];

    history_x0 = iir->history_x[0];
    history_x1 = iir->history_x[1];
    history_y0 = iir->history_y[0];
    history_y1 = iir->history_y[1];

    while (1)
    {
        output_gain = target_coef * coefs_b0 +
                      history_x0 * coefs_b1 +
                      history_x1 * coefs_b2 -
                      history_y0 * coefs_a1 -
                      history_y1 * coefs_a2;

        history_y1 = history_y0;
        history_y0 = output_gain;
        history_x1 = history_x0;
        history_x0 = target_coef;

        int32_t output_gain_int = (int32_t)(output_gain * ALSA_SW_GAIN_FADE_INOUT_FINISH_PRECISION);
        int32_t target_gain_int = (int32_t)(target_coef * ALSA_SW_GAIN_FADE_INOUT_FINISH_PRECISION);

#if 0
        if (sample_count % 1000 == 0)
        {
            TRACE(0, "ESTIMATE %d, %d, %d", sample_count, output_gain_int, target_gain_int);
        }
#endif
        if (output_gain_int == target_gain_int)
        {
            break;
        }

        sample_count++;
    }

    // TRACE(0, "%s sample_count=%d", __func__, sample_count);

    return sample_count;
}

int alsa_sw_gain_fade_out_finish_release(alsa_sw_gain_t *sw_gain)
{
#ifdef ALSA_SW_GAIN_FADEOUT_FINISH_SEM_EN
    return alsa_os_semaphore_release(sw_gain->fadeout_finish_sem);
#else
    TRACE(0, "%s not support", __func__);
    return -1;
#endif
}

int alsa_sw_gain_fade_out_finish_wait(alsa_sw_gain_t *sw_gain)
{
#ifdef ALSA_SW_GAIN_FADEOUT_FINISH_SEM_EN
    return alsa_os_semaphore_acquire(sw_gain->fadeout_finish_sem, 100);
#else
    TRACE(0, "%s not support", __func__);
    return -1;
#endif
}

int alsa_sw_gain_fadeinout_finish_notify_register(alsa_sw_gain_t *sw_gain,
                                                  alsa_sw_gain_fade_inout_finish_notify_t fade_in_finish_notify,
                                                  alsa_sw_gain_fade_inout_finish_notify_t fade_out_finish_notify)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    sw_gain->fade_in_finish_notify = fade_in_finish_notify;
    sw_gain->fade_out_finish_notify = fade_out_finish_notify;

    return 0;
}

int alsa_sw_gain_fadeinout_finish_notify_register_get(alsa_sw_gain_t *sw_gain,
                                                      alsa_sw_gain_fade_inout_finish_notify_t *fade_in_finish_notify,
                                                      alsa_sw_gain_fade_inout_finish_notify_t *fade_out_finish_notify)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    *fade_in_finish_notify = sw_gain->fade_in_finish_notify;
    *fade_out_finish_notify = sw_gain->fade_out_finish_notify;

    return 0;
}

static void alsa_sw_gain_process_internal_fade_bypass(uint8_t *buf, uint32_t size,
                                                      enum AUD_BITS_T bits, enum AUD_CHANNEL_NUM_T chans,
                                                      float coef)

{
    af_codec_sw_gain_process_disable();

    uint32_t i, pcm_len;
    int32_t pcm_out_l;
    int32_t pcm_out_r;

    float output_gain = coef;

#ifdef ALSA_SW_GAIN_PROCESS_STAT_EN
    TRACE(0, "%s:%d", __func__, (int32_t)(coef * 1000));
    TRACE(0, "chans:%d,bits:%d,size:%d", chans, bits, size);
    uint32_t lock;
    lock = int_lock();
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

    if (chans == AUD_CHANNEL_NUM_1)
    {
        if (bits <= AUD_BITS_16)
        {
            pcm_len = size / sizeof(int16_t);
            int16_t *pcm_buf = (int16_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                i++;
#ifdef SW_GAIN_OPTI_MIPS_FOR_ALIGN_4
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                i++;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                i++;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                i++;
#endif
            }
        }
        else
        {
            pcm_len = size / sizeof(int32_t);
            int32_t *pcm_buf = (int32_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                i++;
#ifdef SW_GAIN_OPTI_MIPS_FOR_ALIGN_4
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                i++;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                i++;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                i++;
#endif
            }
        }
    }
    else if (chans == AUD_CHANNEL_NUM_2)
    {
        if (bits <= AUD_BITS_16)
        {
            pcm_len = size / sizeof(int16_t);
            int16_t *pcm_buf = (int16_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 16);
                i = i + 2;
#ifdef SW_GAIN_OPTI_MIPS_FOR_ALIGN_4
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 16);
                i = i + 2;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 16);
                i = i + 2;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 16);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 16);
                i = i + 2;
#endif
            }
        }
        else
        {
            pcm_len = size / sizeof(int32_t);
            int32_t *pcm_buf = (int32_t *)buf;
            for (i = 0; i < pcm_len;)
            {
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 24);
                i = i + 2;
#ifdef SW_GAIN_OPTI_MIPS_FOR_ALIGN_4
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 24);
                i = i + 2;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 24);
                i = i + 2;
                pcm_out_l = (int32_t)(pcm_buf[i] * output_gain);
                pcm_out_r = (int32_t)(pcm_buf[i + 1] * output_gain);
                pcm_buf[i] = __SSAT(pcm_out_l, 24);
                pcm_buf[i + 1] = __SSAT(pcm_out_r, 24);
                i = i + 2;
#endif
            }
        }
    }

#ifdef ALSA_SW_GAIN_PROCESS_STAT_EN
    uint32_t end_ticks = hal_fast_sys_timer_get();
    int_unlock(lock);
    TRACE(0, "[%s] takes %d us", __func__, FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif
}

static uint32_t alsa_sw_gain_calcu_zero_data(alsa_sw_gain_t *sw_gain, uint8_t *buf, uint32_t len)
{
    uint32_t zero_sample_len = 0;
    uint32_t sample_count = 0;
    uint32_t zero_sample_count = 0;
    if (sw_gain->channels == 1)
    {
        if (sw_gain->bits == 16)
        {
            int16_t *sample_16 = (int16_t *)buf;
            sample_count = len / sizeof(int16_t);
            for (int i = 0; i < sample_count; i++)
            {
                if (sample_16[i] == 0)
                    zero_sample_count++;
                else
                    break;
            }
            zero_sample_len = zero_sample_count * sizeof(int16_t);
        }
        else if (sw_gain->bits == 24 || sw_gain->bits == 32)
        {
            int32_t *samples_32 = (int32_t *)buf;
            sample_count = len / sizeof(int32_t);
            for (int i = 0; i < sample_count; i++)
            {
                if (samples_32[i] == 0)
                    zero_sample_count++;
                else
                    break;
            }
            zero_sample_len = zero_sample_count * sizeof(int32_t);
        }
    }
    else
    {
        if (sw_gain->bits == 16)
        {
            len &= ~0x03;
            int16_t *sample_16 = (int16_t *)buf;
            sample_count = len / sizeof(int16_t);
            for (int i = 0; i < sample_count; i += 2)
            {
                if (sample_16[i] == 0 && sample_16[i + 1] == 0)
                    zero_sample_count++;
                else
                    break;
            }
            zero_sample_len = zero_sample_count * sizeof(int16_t) * 2;
        }
        else if (sw_gain->bits == 24 || sw_gain->bits == 32)
        {
            len &= ~0x07;
            int32_t *samples_32 = (int32_t *)buf;
            sample_count = len / sizeof(int32_t);
            for (int i = 0; i < sample_count; i += 2)
            {
                if (samples_32[i] == 0 && samples_32[i + 1] == 0)
                    zero_sample_count++;
                else
                    break;
            }
            zero_sample_len = zero_sample_count * sizeof(int32_t) * 2;
        }
    }

    // TRACE(0, "zero_sample_count %d, zero_sample_len = %d", zero_sample_count, zero_sample_len);
    return zero_sample_len;
}

int alsa_sw_gain_pre_compensation_open(alsa_sw_gain_t *sw_gain, float compensation_db)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    float coef = db_to_float(compensation_db);
    TRACE(0, "%s coef: %08d", __func__, (int32_t)(coef * 10000000));

    if (coef < 1.0f)
    {
        coef = 1.0f;
    }

    sw_gain->pre_compensation_enable = 1;
    sw_gain->pre_compensation_coef = coef;

    return 0;
}

int alsa_sw_gain_pre_compensation_process(alsa_sw_gain_t *sw_gain, uint8_t *buf, uint32_t len)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    if (!sw_gain->pre_compensation_enable)
    {
        return -1;
    }

    if (sw_gain->pre_compensation_coef == 1.0f)
    {
        return 0;
    }

    if (sw_gain->pre_compensation_coef < 1.0f)
    {
        TRACE(0, "%s coef: %08d. less than 1.0f error", __func__, (int32_t)(sw_gain->pre_compensation_coef * 10000000));
        return -1;
    }

    alsa_sw_gain_process_internal_fade_bypass(buf, len, sw_gain->bits, sw_gain->channels, sw_gain->pre_compensation_coef);

    return 0;
}

int alsa_sw_gain_pre_compensation_close(alsa_sw_gain_t *sw_gain)
{
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain NULL error", __func__);
        return -1;
    }

    sw_gain->pre_compensation_enable = 0;
    sw_gain->pre_compensation_coef = 1.0f;

    return 0;
}

#endif // ALSA_SW_GAIN_PROCESS_EN
