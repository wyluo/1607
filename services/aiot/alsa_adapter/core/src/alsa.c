#include "alsa_config.h"

#include "alsa.h"
#include "alsa_extra.h"
#include <stdlib.h>
#include <string.h>
#include "cmsis.h"
#include "audioflinger.h"
#include "hal_trace.h"
#include "alsa_instance.h"
#include "alsa_deamon.h"
#include "alsa_os.h"
#include "alsa_playback.h"
#include "alsa_capture.h"
#include "alsa_mixer_process.h"
// #ifdef ALSA_RESAMPLE_PROCESS_EN
// #include "alsa_resample_process.h"
// #endif
#ifdef ALSA_SW_GAIN_PROCESS_EN
#include "alsa_sw_gain_process.h"
#endif
#if defined(AUDIO_PROCESS_NORMALIZATION) || defined(AUDIO_SW_GIAN_NORMALIZATION) || defined(AUDIO_USER_FOCUS_CTRL) || defined(ALSA_DUMP_EN)
#include "audio_user_process.h"
#endif
#ifdef AUDIO_SUPPORT_PA_ENVELOPE
#include "alsa_pa_envelope.h"
#endif

struct alsa_handle
{
    alsa_mode_t mode;
    alsa_playback_t *playback;
#ifdef ALSA_SUPPORT_CAPTURE
    alsa_capture_t *capture;
#endif
};

#ifdef AUDIO_SUPPORT_PA_ENVELOPE
audio_process_pa_envelope_if_t audio_process_pa_envelope_if = {
    .open = alsa_pa_envelope_open,
    .close = alsa_pa_envelope_close,
    .run = alsa_pa_envelope_process,
    .stop = alsa_pa_envelope_stop,
    .set_signal = alsa_pa_envelope_timer_start,
    .start = alsa_pa_envelope_start,
    .set_cfg = alsa_pa_envelope_set_ratio_cfg,
    .get_cfg = alsa_pa_envelope_get_ratio_cfg,
};
#endif

static inline bool is_playback_mode(alsa_handle_t *h)
{
    if (h->mode & ALSA_MODE_OUT)
        return true;
    else
        return false;
}

static inline bool is_capture_mode(alsa_handle_t *h)
{
    if (h->mode & ALSA_MODE_IN)
        return true;
    else
        return false;
}

static inline bool is_pull_push_mode(alsa_handle_t *h)
{
    if (h->mode & ALSA_MODE_DATA_PULL_PUSH)
        return true;
    else
        return false;
}

#if defined(ALSA_DUMP_EN)
static int alsa_dump_before_process_for_user(uint8_t *data, uint32_t length);
static int alsa_dump_after_process_for_user(uint8_t *data, uint32_t length);
static int alsa_dump_raw_data_for_user(uint8_t *data, uint32_t length);
static int alsa_dump_raw_data_config_for_usre(uint32_t sample_rate, uint8_t channels, uint8_t bits);
#endif
#ifdef AUDIO_USER_FOCUS_CTRL
int alsa_audio_user_focus_ctrl_acquire(audio_user_focus_ctrl_type_t user);
int alsa_audio_user_focus_ctrl_release(audio_user_focus_ctrl_type_t user);
#endif

#ifdef ALSA_ADC_EN
extern void alsa_adc_init(void);
#endif

alsa_handle_t *alsa_open(alsa_mode_t mode, int sample_rate, int channels, alsa_pcm_format_t format)
{
    alsa_handle_t *h = NULL;
    alsa_playback_t *playback = NULL;
#ifdef ALSA_SUPPORT_CAPTURE
    alsa_capture_t *capture = NULL;
#endif

    h = (alsa_handle_t *)calloc(1, sizeof(alsa_handle_t));
    if (!h)
    {
        TRACE(0, "%s h alloc error", __func__);
        goto error_exit;
    }

    h->mode = mode;

    if (is_playback_mode(h))
    {
        playback = alsa_playback_open(sample_rate, channels, format);
        if (!playback)
        {
            TRACE(0, "%s alsa_playback_open error", __func__);
            goto error_exit;
        }
        h->playback = playback;
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        capture = alsa_capture_open(sample_rate, channels, format);
        if (!capture)
        {
            TRACE(0, "%s alsa_capture_open error", __func__);
            goto error_exit;
        }
        h->capture = capture;
    }
#endif
    else
    {
        TRACE(0, "%s unsupport mode %d", __func__, mode);
        goto error_exit;
    }

    return h;

error_exit:

    if (h)
    {
        free(h);
    }
    if (playback)
    {
        alsa_playback_close(playback);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    if (capture)
    {
        alsa_capture_close(capture);
    }
#endif
    return NULL;
}

int alsa_set_data_pull_psuh_callback(alsa_handle_t *h, alsa_data_pull_push_cb_t cb)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_pull_push_mode(h))
    {
        if (is_playback_mode(h))
            return alsa_playbakc_set_data_push_callback(h->playback, cb);
#ifdef ALSA_SUPPORT_CAPTURE
        if (is_capture_mode(h))
            return alsa_capture_set_data_pull_callback(h->capture, cb);
#endif
    }
    return -1;
}

int alsa_start(alsa_handle_t *h)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_start(h->playback);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        return alsa_capture_start(h->capture);
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_pause(alsa_handle_t *h)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_pause(h->playback);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        return alsa_capture_pause(h->capture);
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_stop(alsa_handle_t *h)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_stop(h->playback, ALSA_PLAYBACK_STOP_NORMAL);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        return alsa_capture_stop(h->capture);
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}

#if 0
int alsa_stop_immediate(alsa_handle_t *h)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_stop(h->playback, ALSA_PLAYBACK_STOP_IMMEDIATE);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        TRACE(0, "capture not support %s", __func__);
        return -1;
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}
#endif

int alsa_stop_immediate_with_fadeout(alsa_handle_t *h)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_stop(h->playback, ALSA_PLAYBACK_STOP_FADEOUT);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        TRACE(0, "capture not support %s", __func__);
        return -1;
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_flush(alsa_handle_t *h)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_flush(h->playback);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        return alsa_capture_flush(h->capture);
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_flush_with_fade_out(alsa_handle_t *h)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_flush(h->playback);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        return alsa_capture_flush(h->capture);
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_close(alsa_handle_t *h)
{
    int ret = -1;
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return ret;
    }

    if (is_playback_mode(h))
    {
        ret = alsa_playback_close(h->playback);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        ret = alsa_capture_close(h->capture);
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
    }
    free(h);
    return ret;
}

int alsa_write(alsa_handle_t *h, uint8_t *buf, uint32_t length)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (!is_playback_mode(h))
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }

    return alsa_playback_write(h->playback, buf, length);
}

int alsa_read(alsa_handle_t *h, uint8_t *buf, uint32_t length)
{
#ifdef ALSA_SUPPORT_CAPTURE
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }

    return alsa_capture_read(h->capture, buf, length);
#else
    TRACE(0, "ALSA_SUPPORT_CAPTURE not enable. so not support %s", __func__);
    return 0;
#endif
}

int alsa_register_pcm_state_callback(alsa_handle_t *h, alsa_pcm_state_callback_t cb, void *arg)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_register_pcm_state_callback(h->playback, cb, arg);
    }
#ifdef ALSA_SUPPORT_CAPTURE
    else if (is_capture_mode(h))
    {
        return alsa_capture_register_pcm_state_callback(h->capture, cb, arg);
    }
#endif
    else
    {
        TRACE(0, "%s mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_pcm_sate_changed(alsa_stream_t stream, alsa_pcm_state_t pcm_state, uint8_t instance_id)
{
    void *user_handle = alsa_instance_get_user_arg_by_id(instance_id);
    TRACE(0, "%s stream %d, state %d , id %d, handle %p", __func__, stream, pcm_state, instance_id, user_handle);

    if (stream == ALSA_STREAM_PLAYBACK)
    {
        return alsa_playback_pmc_state_changed((alsa_playback_t *)user_handle, pcm_state);
    }
    else
    {
        TRACE(0, "%s current not support", __func__);
        return -1;
    }
}

void alsa_init(void)
{
    static int alsa_inited = 0;
    if (alsa_inited)
    {
        return;
    }

    alsa_instance_init();

#ifdef ALSA_SW_GAIN_PROCESS_EN
    alsa_sw_gain_process_init();
#endif

#ifdef ALSA_MIXER_PROCESS_EN
    alsa_mixer_process_config(ALSA_MIXER_PROCESS_SAMPLE_RATE, ALSA_MIXER_PROCESS_CHANNEL_NUM, ALSA_MIXER_PROCESS_BITS);
#endif

#ifdef ALSA_SUPPORT_CAPTURE
    alsa_deamon_init(alsa_playback_data_from_user,
                     alsa_capture_data_to_user,
                     alsa_pcm_sate_changed);
#else
    alsa_deamon_init(alsa_playback_data_from_user,
                     NULL,
                     alsa_pcm_sate_changed);
#endif

#ifdef ALSA_SUPPORT_AUDIO_USER_PROCESS
#ifdef AUDIO_PROCESS_NORMALIZATION
    audio_user_process_t audio_user_process = {
        .open = alsa_audio_process_open,
        .close = alsa_audio_process_close,
        .run = alsa_audio_process,
    };
    audio_user_process_register(&audio_user_process);
#endif

#ifdef AUDIO_SW_GIAN_NORMALIZATION
    audio_user_sw_gain_process_t sw_gain_process = {
        .open = alsa_user_sw_gain_open,
        .process = alsa_user_sw_gain_process,
        .close = alsa_user_sw_gain_close,
        .fade_in = alsa_user_sw_gain_fade_in,
        .fade_out = alsa_user_sw_gain_fade_out,
    };
    audio_user_sw_gain_process_register(&sw_gain_process);
#endif

#ifdef ALSA_DUMP_EN
    audio_user_dump_t alsa_dump = {
        .dump_raw_data = alsa_dump_raw_data_for_user,
        .dump_raw_data_config = alsa_dump_raw_data_config_for_usre,
        .dump_before_process = alsa_dump_before_process_for_user,
        .dump_after_process = alsa_dump_after_process_for_user,
    };
    audio_user_dump_register(&alsa_dump);
#endif

#ifdef AUDIO_USER_FOCUS_CTRL
    audio_user_focus_ctrl_t audio_user_focus_ctrl = {
        .acquire = alsa_audio_user_focus_ctrl_acquire,
        .release = alsa_audio_user_focus_ctrl_release,
    };
    audio_user_focus_ctrl_register(&audio_user_focus_ctrl);
#endif

#endif // ALSA_SUPPORT_AUDIO_USER_PROCESS

#ifdef AUDIO_SUPPORT_PA_ENVELOPE
    alsa_pa_envelope_init();
    audio_process_pa_envelope_register_if(&audio_process_pa_envelope_if);
    audio_process_pa_envelope_enable();
#endif

#ifdef ALSA_ADC_EN
    alsa_adc_init();
#endif
}

int alsa_set_user_type(alsa_handle_t *h, alsa_user_type_t type)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_set_user_type(h->playback, type);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_set_maxdelaytime(alsa_handle_t *h, int delay_ms)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_set_maxdelaytime(h->playback, delay_ms);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_set_speed(alsa_handle_t *h, float speed, float pitch, float rate)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }
    if (is_playback_mode(h))
    {
        return alsa_set_playback_speed(h->playback, speed, pitch, rate);
    }
    else
    {
        return -1;
    }
}

int alsa_set_trigger_level(alsa_handle_t *h, alsa_trigger_level_t level)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_set_trigger_level(h->playback, level);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_set_threshold(alsa_handle_t *h, uint32_t threshold)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_set_threshold(h->playback, threshold);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_set_playback_dma_buffer_size(uint32_t dma_buffer_size)
{
    return alsa_playback_set_dma_buffer_size(dma_buffer_size);
}

int alsa_set_capture_dma_buffer_size(uint32_t dma_buffer_size)
{
    return alsa_capture_set_dma_buffer_size(dma_buffer_size);
}

int alsa_sw_gain_bypass(alsa_handle_t *h, uint8_t bypass)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_sw_gain_bypass(h->playback, bypass);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_sw_gain_fade_inout_bypass(alsa_handle_t *h, uint8_t bypass)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_sw_gain_fade_inout_bypass(h->playback, bypass);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_sw_gain_fade_inout_coef(alsa_handle_t *h, float coef)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_sw_gain_fade_inout_coef(h->playback, coef);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}
int alsa_sw_gain_pre_compensation_enable(alsa_handle_t *h, uint8_t enable, float compensation_db)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_sw_gain_pre_compensation_enable(h->playback, enable, compensation_db);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_internal_buffer_get_total_length(alsa_handle_t *h, uint32_t *length)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_internal_buffer_get_total_length(h->playback, length);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_internal_buffer_get_readable_length(alsa_handle_t *h, uint32_t *length)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_internal_buffer_get_readable_length(h->playback, length);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_internal_buffer_get_writeable_length(alsa_handle_t *h, uint32_t *length)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_internal_buffer_get_writeable_length(h->playback, length);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_internal_buffer_get_readable_length_with_dma(alsa_handle_t *h, uint32_t *length)
{
    if (!h)
    {
        TRACE(0, "%s h NULL error", __func__);
        return -1;
    }

    if (is_playback_mode(h))
    {
        return alsa_playback_internal_buffer_get_readable_length_with_dma(h->playback, length);
    }
    else
    {
        TRACE(0, "%s current mode %d not support", __func__, h->mode);
        return -1;
    }
}

int alsa_dma_buffer_get_total_length(uint32_t *length)
{
    return alsa_playback_dma_buffer_get_total_length(length);
}

int alsa_dma_buffer_get_readable_length(uint32_t *length)
{
    return alsa_playback_dma_buffer_get_readable_length(length);
}

// internal interface
#if defined(ALSA_DUMP_EN)
static int alsa_dump_before_process_for_user(uint8_t *data, uint32_t length)
{
    return alsa_dump_point(ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS, data, length);
}

static int alsa_dump_after_process_for_user(uint8_t *data, uint32_t length)
{
    return alsa_dump_point(ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS, data, length);
}

static int alsa_dump_raw_data_for_user(uint8_t *data, uint32_t length)
{
    return alsa_dump_point(ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE, data, length);
}

static int alsa_dump_raw_data_config_for_usre(uint32_t sample_rate, uint8_t channels, uint8_t bits)
{
    return alsa_dump_after_instance_write_config(3, sample_rate, bits, channels);
}
#endif // defined(ALSA_DUMP_EN)

#ifdef AUDIO_USER_FOCUS_CTRL
static int audio_focus_ctrl_inited = 0;
#ifndef KERNEL_FREERTOS
static
#endif
    osMutexDef(audio_focus_ctrl_user_mtx);
static osMutexId audio_focus_ctrl_user_mtx_id = NULL;
static alsa_audio_focus_user_t alsa_audio_focus_current_user = ALSA_AUDIO_FOCUS_USER_IDLE;
static int alsa_audio_user_focus_ctrl_init(void)
{
    if (audio_focus_ctrl_inited == 0) {
        audio_focus_ctrl_user_mtx_id = osMutexCreate(osMutex(audio_focus_ctrl_user_mtx));
        if (audio_focus_ctrl_user_mtx_id == NULL) {
            TRACE(0, "%s audio_focus_ctrl_user_mtx_id create error", __func__);
            return -1;
        }
        audio_focus_ctrl_inited = 1;
    }

    return 0;
}

static alsa_audio_focus_user_t to_alsa_focus_user(audio_user_focus_ctrl_type_t type)
{
    alsa_audio_focus_user_t user = ALSA_AUDIO_FOCUS_USER_UNKNOWN;

    switch (type)
    {
    case AUDIO_USER_FOCUS_TYPE_IDLE:
        user = ALSA_AUDIO_FOCUS_USER_IDLE;
        break;
    case ADUIO_USER_FOCUS_TYPE_A2DP:
        user = ALSA_AUDIO_FOCUS_USER_BT_A2DP;
        break;
    case AUDIO_USER_FOCUS_TYPE_SCO:
        user = ALSA_AUDIO_FOCUS_USER_BT_SCO;
        break;
    case ADUIO_USER_FOCUS_TYPE_BIS:
        user = ALSA_AUDIO_FOCUS_USER_BT_BIS;
        break;
    case AUDIO_USER_FOCUS_TYPE_ALSA:
        user = ALSA_AUDIO_FOCUS_USER_WIFI;
        break;
    default:
        break;
    }

    return user;
}

int alsa_audio_user_focus_ctrl_acquire(audio_user_focus_ctrl_type_t user)
{
    alsa_audio_focus_user_t in_user = to_alsa_focus_user(user);
    alsa_audio_focus_user_t current_user;

    if (audio_focus_ctrl_inited == 0) {
        if (0 != alsa_audio_user_focus_ctrl_init()) {
            TRACE(0, "%s %d error", __func__, __LINE__);
            return -1;
        }
    }

    while (1) {
        osMutexAcquire(audio_focus_ctrl_user_mtx_id, osWaitForever);
        current_user = alsa_audio_focus_current_user;
        TRACE(0, "%s current_user = %d in_user %d", __func__, current_user, in_user);
        osMutexRelease(audio_focus_ctrl_user_mtx_id);
        if (current_user == in_user) {
            TRACE(0, "WARNING: %s current user %d same with new userr %d", __func__, current_user, in_user);
            break;
        }
        if (current_user != ALSA_AUDIO_FOCUS_USER_IDLE) {
            TRACE(0, "wait last in_user finish... last_user %d, new_user %d", current_user, in_user);
            osDelay(100);
        } else {
            break;
        }
    }

    osMutexAcquire(audio_focus_ctrl_user_mtx_id, osWaitForever);
    alsa_audio_focus_current_user = in_user;
    osMutexRelease(audio_focus_ctrl_user_mtx_id);

    return 0;
}

int alsa_audio_user_focus_ctrl_release(audio_user_focus_ctrl_type_t user)
{
    alsa_audio_focus_user_t in_user = to_alsa_focus_user(user);
    osMutexAcquire(audio_focus_ctrl_user_mtx_id, osWaitForever);
    if (in_user != alsa_audio_focus_current_user)
    {
        TRACE(0, "%s in_user %d current_user %d error", __func__, in_user, alsa_audio_focus_current_user);
        osMutexRelease(audio_focus_ctrl_user_mtx_id);
        return -1;
    }

    TRACE(0, "%s in_user %d", __func__, alsa_audio_focus_current_user);
    alsa_audio_focus_current_user = ALSA_AUDIO_FOCUS_USER_IDLE;
    osMutexRelease(audio_focus_ctrl_user_mtx_id);
}
#endif