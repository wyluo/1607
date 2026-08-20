#include "alsa_config.h"

#include "alsa_playback.h"
#include <stdlib.h>
#include <string.h>
#include "audioflinger.h"
#include "alsa.h"
#include "alsa_extra.h"
#include "alsa_os.h"
#include "alsa_deamon.h"
#include "alsa_instance.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "alsa_mixer_process.h"
#ifdef ALSA_RESAMPLE_PROCESS_EN
#include "alsa_resample_process.h"
#endif
#ifdef ALSA_SW_GAIN_PROCESS_EN
#include "alsa_sw_gain_process.h"
#endif
#include "alsa_debug.h"
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
#include "sonic.h"
#endif

struct alsa_playback
{
    alsa_instance_t *instance;
    alsa_instance_id_t id;
    uint32_t sample_rate;
    uint8_t channels;
    alsa_pcm_format_t format;
    alsa_state_t state;
    alsa_os_mutex_t lock;
    alsa_pcm_state_callback_t cb;
    void *cb_arg;
    uint8_t *tmp_pcm_buffer;
    alsa_user_type_t user_type;
    alsa_trigger_level_t trigger_level;
    alsa_data_pull_push_cb_t data_push_cb;
#ifdef ALSA_RESAMPLE_PROCESS_EN
    alsa_resample_t *resample;
#endif
#ifdef ALSA_SW_GAIN_PROCESS_EN
    alsa_sw_gain_t *sw_gain;
#endif
#ifdef ALSA_SW_SINGLE_TONE_DEBUG_EN
    void *sw_single_tone_debug;
#endif
#ifdef ALSA_PLAYBACK_START_DELAY_EN
    int maxdelaytime;
#endif
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    sonicStream sonic_handle;
#endif
};

static uint32_t trigger_size = ALSA_PLAYBACK_QUEUE_TRIGGER_SIZE;
static alsa_trigger_level_t trigger_level = ALSA_TRIGGER_LEVEL_NORMAL;
static uint8_t tmp_pcm_buffer[ALSA_WRITE_DATA_MAX_SIZE * ALSA_PLAYBACK_INSTANCE_COUNT] = {0};

static uint32_t get_trigger_size(alsa_playback_t *playback);
static int alsa_write_internal(alsa_playback_t *playback, uint8_t *buf, uint32_t len);

#ifdef ALSA_SW_GAIN_PROCESS_EN
static int sw_gain_fade_in_finish_notify(uint8_t sw_gain_id);
static int sw_gain_fade_out_finish_notify(uint8_t sw_gain_id);
#endif

#ifdef ALSA_PLAYBACK_START_DELAY_EN
extern void alsa_deamon_set_playback_user_type(alsa_user_type_t type);
extern void alsa_deamon_set_playback_maxdelaytime(int delay_ms);
#endif

#ifdef ALSA_WRITE_CONVERT_MONO_TO_STEREO
extern int alsa_mono_to_stereo_16bit(uint8_t id, uint8_t **buf, uint32_t *len);
#endif

// Interface

alsa_playback_t *alsa_playback_open(uint32_t sample_rate,
                                    uint8_t channels,
                                    alsa_pcm_format_t format)
{
    enum AUD_SAMPRATE_T real_sample_rate;
    enum AUD_BITS_T real_bits;
    enum AUD_CHANNEL_NUM_T real_ch_num;

    alsa_playback_t *playback = NULL;
    alsa_instance_t *instance = NULL;
    alsa_instance_id_t id = -1;
    alsa_os_mutex_t lock = NULL;
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    sonicStream sonic_handle = NULL;
#endif
#ifdef ALSA_RESAMPLE_PROCESS_EN
    alsa_resample_t *resample = NULL;
#endif
#ifdef ALSA_SW_GAIN_PROCESS_EN
    alsa_sw_gain_t *sw_gain = NULL;
#endif
#ifdef ALSA_SW_SINGLE_TONE_DEBUG_EN
    void *sw_single_tone_debug = NULL;
#endif

#ifndef ALSA_PLAYBACK_PARAMETER_USER_SPECIFIED
    if (format != ALSA_PCM_FORMAT_S16_LE)
    {
        TRACE(0, "playback current just support ALSA_PCM_FORMAT_S16_LE");
        return NULL;
    }
#endif

    playback = (alsa_playback_t *)calloc(1, sizeof(alsa_playback_t));
    if (!playback)
    {
        TRACE(0, "%s playback alloc error", __func__);
        goto error_exit;
    }

    instance = alsa_instance_open(ALSA_INS_PLAYBACK);
    if (!instance)
    {
        TRACE(0, "%s instance open error", __func__);
        goto error_exit;
    }
    playback->instance = instance;
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    sonic_handle = sonicCreateStream(sample_rate, channels);
    if (!sonic_handle)
    {
        TRACE(0, "%s sonic_handle create error", __func__);
        goto error_exit;
    }
    playback->sonic_handle = sonic_handle;
    // by default
    sonicSetSpeed(playback->sonic_handle, 1.0);
    sonicSetPitch(playback->sonic_handle, 1.0);
    sonicSetRate(playback->sonic_handle, 1.0);
#endif

    id = alsa_instance_get_id(instance);
    playback->id = id;
    alsa_instance_set_state(instance, ALSA_STATE_OPEN);

#ifdef ALSA_SUPPORT_THRESHOLD
#ifdef ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE
    alsa_instance_set_threshold(instance, alsa_deamon_get_playback_dma_buffer_size());
#else
    alsa_instance_set_threshold(instance, ALSA_PLAYBACK_DMA_BUFFER_SIZE);
#endif
#endif

    playback->sample_rate = sample_rate;
#ifdef ALSA_PLAYBACK_PARAMETER_USER_SPECIFIED
    real_sample_rate = sample_rate;
#else
    real_sample_rate = ALSA_PLAYBACK_SAMPLE_RATE;
#endif

    playback->format = format;
#ifdef ALSA_PLAYBACK_PARAMETER_USER_SPECIFIED
    switch (format)
    {
    case ALSA_PCM_FORMAT_S16_LE:
        real_bits = AUD_BITS_16;
        break;
    case ALSA_PCM_FORMAT_S24_LE:
        real_bits = AUD_BITS_24;
        break;
    case ALSA_PCM_FORMAT_S32_LE:
        real_bits = AUD_BITS_32;
        break;
    default:
        TRACE(0, "%s format %d error", __func__, format);
        goto error_exit;
    }
#else
    real_bits = ALSA_PLAYBACK_BITS;
#endif

    playback->channels = channels;
#ifdef ALSA_PLAYBACK_PARAMETER_USER_SPECIFIED
    real_ch_num = channels;
#else
    real_ch_num = ALSA_PLAYBACK_CHANNEL_NUM;
#endif

#ifdef ALSA_RESAMPLE_PROCESS_EN
    if (sample_rate != real_sample_rate)
    {
        resample = alsa_resample_process_open(ALSA_RESAMPLE_PROCESS_CHANNEL_NUM, ALSA_WRITE_RESAMPLE_PROCESS_BITS, sample_rate, real_sample_rate);
        if (!resample)
        {
            TRACE(0, "%s resample open error", __func__);
            goto error_exit;
        }
        playback->resample = resample;
    }
#endif

#ifdef ALSA_SW_GAIN_PROCESS_EN
    sw_gain = alsa_sw_gain_process_open(id, ALSA_SW_GAIN_PROCESS_CHANNEL_NUM, ALSA_SW_GAIN_PROCESS_BITS, ALSA_SW_GAIN_PROCESS_SAMPLE_RATE);
    if (!sw_gain)
    {
        TRACE(0, "%s sw_gain open error", __func__);
        goto error_exit;
    }
    playback->sw_gain = sw_gain;
    alsa_sw_gain_fadeinout_finish_notify_register(sw_gain,
                                                  sw_gain_fade_in_finish_notify,
                                                  sw_gain_fade_out_finish_notify);
#endif

#ifdef ALSA_DUMP_EN
#ifdef ALSA_PLAYBACK_PARAMETER_FIXED
    alsa_dump_after_instance_write_config(id, ALSA_PLAYBACK_QUEUE_SAMPLE_RATE, ALSA_PLAYBACK_QUEUE_BITS, ALSA_PLAYBACK_QUEUE_CHANNEL_NUM);
#else
    alsa_dump_after_instance_write_config(id, real_sample_rate, real_bits, real_ch_num);
#endif
#endif

#ifdef ALSA_SW_SINGLE_TONE_DEBUG_EN
    sw_single_tone_debug = alsa_single_tone_debug_open(48000, 2, 16);
    if (!sw_single_tone_debug)
    {
        TRACE(0, "%s sw_single_tone_debug open error", __func__);
        goto error_exit;
    }
    playback->sw_single_tone_debug = sw_single_tone_debug;
#endif

    lock = alsa_os_mutex_create();
    if (!lock)
    {
        TRACE(0, "%s lock create error", __func__);
        goto error_exit;
    }
    playback->lock = lock;

    alsa_os_mutex_wait(playback->lock, osWaitForever);

    playback->tmp_pcm_buffer = &tmp_pcm_buffer[ALSA_WRITE_DATA_MAX_SIZE * id];
    if (0 != alsa_deamon_playback_open(playback->id, (enum AUD_SAMPRATE_T)real_sample_rate, (enum AUD_BITS_T)real_bits, (enum AUD_CHANNEL_NUM_T)real_ch_num))
    {
        TRACE(0, "%s alsa_deamon_playback_open error", __func__);
        goto error_exit;
    }

    playback->state = ALSA_STATE_OPEN;

    alsa_os_mutex_release(playback->lock);

#ifdef ALSA_READABLE_LENGTH_DEBUG
    alsa_internal_buffer_readable_length_test(playback);
#endif

    alsa_instance_id_bind_user_arg(id, playback);

    return playback;

error_exit:

    if (playback)
    {
        free(playback);
    }
    if (instance)
    {
        alsa_instance_close(instance);
    }
    if (lock)
    {
        alsa_os_mutex_delete(lock);
    }
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    if (sonic_handle)
    {
        sonicDestroyStream(sonic_handle);
    }
#endif

#ifdef ALSA_RESAMPLE_PROCESS_EN
    if (resample)
    {
        alsa_resample_process_close(resample);
    }
#endif

#ifdef ALSA_SW_GAIN_PROCESS_EN
    if (sw_gain)
    {
        alsa_sw_gain_process_close(sw_gain);
    }
#endif

#ifdef ALSA_SW_SINGLE_TONE_DEBUG_EN
    if (sw_single_tone_debug)
    {
        alsa_sw_single_tone_debug_close(sw_single_tone_debug);
    }
#endif
    return NULL;
}

int alsa_playbakc_set_data_push_callback(alsa_playback_t *playback, alsa_data_pull_push_cb_t cb)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    alsa_os_mutex_wait(playback->lock, osWaitForever);
    playback->data_push_cb = cb;
    alsa_os_mutex_release(playback->lock);
    return 0;
}

int alsa_playback_start(alsa_playback_t *playback)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    alsa_os_mutex_wait(playback->lock, osWaitForever);

    if (playback->state != ALSA_STATE_OPEN && playback->state != ALSA_STATE_STOP)
    {
        TRACE(0, "%s state = %d error", __func__, playback->state);
        alsa_os_mutex_release(playback->lock);
        return -1;
    }

    playback->state = ALSA_STATE_START;

#ifdef ALSA_SUPPORT_THRESHOLD
    alsa_instance_threshold_enable(playback->instance, 1);
#endif

#ifdef ALSA_SW_GAIN_PROCESS_EN
    alsa_sw_gain_fade_in(playback->sw_gain, 0);
#endif

    alsa_os_mutex_release(playback->lock);

    return 0;
}

int alsa_playback_pause(alsa_playback_t *playback)
{
    alsa_os_mutex_wait(playback->lock, osWaitForever);
    alsa_instance_flush(playback->instance);
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    sonicFlushStream(playback->sonic_handle);
#endif
    alsa_os_mutex_release(playback->lock);
    return 0;
}

int alsa_playback_stop(alsa_playback_t *playback, alsa_playback_stop_type_t stop_type)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    alsa_os_mutex_wait(playback->lock, osWaitForever);

    if (playback->state != ALSA_STATE_START)
    {
        TRACE(0, "%s state = %d not need stop", __func__, playback->state);
        alsa_os_mutex_release(playback->lock);
        return -1;
    }

    alsa_state_t deamon_state = alsa_deamon_get_playback_state();
    alsa_state_t instance_state = alsa_instance_get_state(playback->instance);
    uint32_t readable_length = alsa_instance_get_readable_length(playback->instance);

    TRACE(0, "%s deamon_state = %d, instance_state = %d, readable_length = %d", __func__, deamon_state, instance_state, readable_length);

#ifdef ALSA_SUPPORT_THRESHOLD
    alsa_instance_threshold_enable(playback->instance, 0);
#endif

#ifdef ALSA_SW_GAIN_PROCESS_EN
    if (stop_type == ALSA_PLAYBACK_STOP_NORMAL)
    {
        alsa_sw_gain_fadeinout_finish_notify_register(playback->sw_gain,
                                                      sw_gain_fade_in_finish_notify,
                                                      NULL);
    }
#endif

    if (stop_type == ALSA_PLAYBACK_STOP_IMMEDIATE)
    {
        alsa_instance_flush(playback->instance);
    }
    else
    {
        if (readable_length != 0 && instance_state == ALSA_STATE_OPEN)
        {
            alsa_instance_set_state(playback->instance, ALSA_STATE_START);
        }

        if (readable_length != 0 && deamon_state != ALSA_STATE_START)
        {
            if (deamon_state == ALSA_STATE_OPEN || deamon_state == ALSA_STATE_STOP)
            {
#ifdef ALSA_SW_GAIN_PROCESS_EN
                alsa_sw_gain_fade_in(playback->sw_gain, 0);
#endif
                if (0 != alsa_deamon_playback_start(playback->id))
                {
                    TRACE(0, "%s FALTA error. alsa_deamon_playback_start error", __func__);
                    alsa_instance_set_state(playback->instance, ALSA_STATE_STOP);
                    alsa_os_mutex_release(playback->lock);
                    return 0;
                }
            }
            else
            {
                ASSERT(0, "%s readable_length = %d deamon_state %d error", __func__, readable_length, deamon_state);
            }
        }

        while (readable_length)
        {
#ifdef ALSA_SW_GAIN_PROCESS_EN
            alsa_sw_gain_fade_out(playback->sw_gain, readable_length / (ALSA_PLAYBACK_QUEUE_BITS == 16 ? 2 : 4));
#endif
            osDelay(10);
            readable_length = alsa_instance_get_readable_length(playback->instance);
        }
        readable_length = alsa_instance_get_readable_length(playback->instance);
        if (readable_length)
        {
            TRACE(0, "%s %d readable_length = %d error", __func__, __LINE__, readable_length);
        }
    }

    alsa_instance_set_state(playback->instance, ALSA_STATE_STOP);
    if (stop_type == ALSA_PLAYBACK_STOP_IMMEDIATE)
    {
        alsa_deamon_playback_stop(playback->id, 1);
    }
    else
    {
        alsa_deamon_playback_stop(playback->id, 0);
    }
    playback->state = ALSA_STATE_STOP;

#ifdef ALSA_SW_GAIN_PROCESS_EN
    if (stop_type == ALSA_PLAYBACK_STOP_NORMAL)
    {
        alsa_sw_gain_fadeinout_finish_notify_register(playback->sw_gain,
                                                      sw_gain_fade_in_finish_notify,
                                                      sw_gain_fade_out_finish_notify);
    }
#endif

    alsa_os_mutex_release(playback->lock);
    return 0;
}

int alsa_playback_flush(alsa_playback_t *playback)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    alsa_os_mutex_wait(playback->lock, osWaitForever);
    alsa_instance_flush(playback->instance);
    alsa_os_mutex_release(playback->lock);
    return 0;
}

int alsa_playback_close(alsa_playback_t *playback)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    alsa_os_mutex_wait(playback->lock, osWaitForever);

    if (playback->state != ALSA_STATE_STOP && playback->state != ALSA_STATE_OPEN)
    {
        TRACE(0, "%s state = %d error", __func__, playback->state);
        alsa_os_mutex_release(playback->lock);
        return -1;
    }

    alsa_deamon_playback_close(playback->id);

#ifdef ALSA_RESAMPLE_PROCESS_EN
    if (playback->resample)
    {
        alsa_resample_process_close(playback->resample);
    }
#endif

#ifdef ALSA_SW_GAIN_PROCESS_EN
    alsa_sw_gain_process_close(playback->sw_gain);
#endif

#ifdef ALSA_SW_SINGLE_TONE_DEBUG_EN
    alsa_sw_single_tone_debug_close(playback->sw_single_tone_debug);
#endif

    alsa_instance_close(playback->instance);

    alsa_os_mutex_release(playback->lock);
    if (0 != alsa_os_mutex_delete(playback->lock))
    {
        TRACE(0, "%s lock delete error", __func__);
    }
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    sonicDestroyStream(playback->sonic_handle);
    playback->sonic_handle = NULL;
#endif

    free(playback);
    return 0;
}

int alsa_playback_write(alsa_playback_t *playback, uint8_t *buf, uint32_t length)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (!buf)
    {
        TRACE(0, "%s buf NULL error", __func__);
        return -1;
    }

    if (!length)
    {
        TRACE(0, "%s length = 0 error", __func__);
        return -1;
    }

    alsa_os_mutex_wait(playback->lock, osWaitForever);

    if (playback->state != ALSA_STATE_START)
    {
        TRACE(0, "%s state = %d error", __func__, playback->state);
        alsa_os_mutex_release(playback->lock);
        return -1;
    }

    if (playback->data_push_cb)
    {
        TRACE(0, "%s current in data push mode, not support write, need use data push callback", __func__);
        alsa_os_mutex_release(playback->lock);
        return -1;
    }

#ifdef ALSA_SW_SINGLE_TONE_DEBUG_EN
    alsa_sw_single_tone_debug_run(playback->sw_single_tone_debug, buf, length);
#endif

    uint32_t remain_len = length;
    uint8_t *write_ptr = buf;
    uint32_t write_len = 0;

    while (remain_len)
    {
        write_len = remain_len > ALSA_WRITE_DATA_MAX_SIZE ? ALSA_WRITE_DATA_MAX_SIZE : remain_len;
        memcpy(playback->tmp_pcm_buffer, write_ptr, write_len);
#ifdef ALSA_DUMP_EN
        alsa_dump_point(ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE, write_ptr, write_len);
#endif
        alsa_write_internal(playback, playback->tmp_pcm_buffer, write_len);
        write_ptr += write_len;
        remain_len -= write_len;
    }

    alsa_os_mutex_release(playback->lock);
    return length;
}

uint32_t alsa_playback_data_from_user(uint8_t *data, uint32_t length)
{
    alsa_instance_info_t instance_info;
    alsa_instance_t *alsa_instance = NULL;
    POSSIBLY_UNUSED alsa_playback_t *playback = NULL;
    alsa_instance_id_t id = -1;

    memset(data, 0, length);
    memset(&instance_info, 0, sizeof(alsa_instance_info_t));
    alsa_get_all_instance_info(&instance_info, ALSA_INS_PLAYBACK);

    if (instance_info.target_instance_count == 0)
    {
        return 0;
    }
#ifndef ALSA_MIXER_LIMITER_EN
    else if (instance_info.target_instance_count == 1)
    {
        id = get_lsb_pos(instance_info.target_instance_bit_map);
        alsa_instance = alsa_get_instance_by_id(id);
        playback = alsa_instance_get_user_arg_by_id(id);
        if (playback->data_push_cb)
        {
            playback->data_push_cb(data, length);
            return length;
        }
        ASSERT(playback, "%s get playback handle error", __func__);
        alsa_instance_read(alsa_instance, data, length);
#ifdef ALSA_SW_GAIN_PROCESS_EN
        if (0 != alsa_instance_lock(alsa_instance, 1))
        {
            TRACE(0, "%s instance error", __func__);
            memset(data, 0, length);
            return length;
        }
        uint32_t sw_gain_process_len = length;
#ifdef ALSA_MIXER_PRIORITY_EN
        if (alsa_mixer_get_fadeout_state(id) &&
            ALSA_STATE_START == alsa_instance_get_state(alsa_instance))
        {
            alsa_sw_gain_fadeinout_finish_notify_register(playback->sw_gain,
                                                          sw_gain_fade_in_finish_notify,
                                                          sw_gain_fade_out_finish_notify);
            alsa_sw_gain_fade_in(playback->sw_gain, 0);
            alsa_instance_mixer_fadeout_state_reset(id);
        }
#endif
        alsa_sw_gain_pre_compensation_process(playback->sw_gain, data, sw_gain_process_len);
        alsa_sw_gain_process(playback->sw_gain, data, &sw_gain_process_len);
#ifdef ALSA_DUMP_EN
        alsa_dump_point(ALSA_DUMP_POINT_AFTER_SW_GAIN, data, length);
#endif
        alsa_instance_lock(alsa_instance, 0);
        if (sw_gain_process_len < length)
        {
            return sw_gain_process_len;
        }
#endif
        return length;
    }
#endif
    else
    {
        id = get_lsb_pos(instance_info.target_instance_bit_map);
        playback = alsa_instance_get_user_arg_by_id(id);
        if (playback->data_push_cb)
        {
            playback->data_push_cb(data, length);
        }
#ifndef ALSA_MIXER_PROCESS_EN
        ASSERT(0, "%s %d current not support mixer need define ALSA_MIXER_PROCESS_EN", __func__, __LINE__);
#else
#ifdef ALSA_SW_GAIN_PROCESS_EN
        alsa_all_instance_sw_gain_process(&instance_info, length);
#endif
        alsa_all_instance_mixer_process(&instance_info, data, length);
#endif
        return length;
    }
}

int alsa_playback_register_pcm_state_callback(alsa_playback_t *playback,
                                              alsa_pcm_state_callback_t cb,
                                              void *arg)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }
    alsa_os_mutex_wait(playback->lock, osWaitForever);
    playback->cb = cb;
    playback->cb_arg = arg;
    alsa_os_mutex_release(playback->lock);
    return 0;
}

int alsa_playback_set_user_type(alsa_playback_t *playback, alsa_user_type_t type)
{
    if (playback)
    {
        playback->user_type = type;
#ifdef ALSA_PLAYBACK_START_DELAY_EN
        alsa_deamon_set_playback_user_type(playback->user_type);
#endif
    }
    return 0;
}

int alsa_playback_get_user_type(alsa_playback_t *playback, alsa_user_type_t *type)
{
    if (playback)
    {
        *type = playback->user_type;
        return 0;
    }

    *type = 0;
    return -1;
}

int alsa_playback_set_maxdelaytime(alsa_playback_t *playback, int delay_ms)
{
#ifdef ALSA_PLAYBACK_START_DELAY_EN
    if (playback)
    {
        playback->maxdelaytime = delay_ms;
        alsa_deamon_set_playback_maxdelaytime(playback->maxdelaytime);
    }
#endif
    return 0;
}

int alsa_set_playback_speed(alsa_playback_t *playback, float speed, float pitch, float rate)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    sonicSetSpeed(playback->sonic_handle, speed);
    sonicSetPitch(playback->sonic_handle, 1.0);
    sonicSetRate(playback->sonic_handle, 1.0);
    return 0;
#else
    TRACE(0, "%s not support set speed", __func__);
    return -1;
#endif
}

int alsa_playback_sw_gain_bypass(alsa_playback_t *playback, uint8_t bypass)
{
#ifdef ALSA_SW_GAIN_PROCESS_EN
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (bypass != 0)
    {
        bypass = 1;
    }

    return alsa_sw_gain_process_bypass(playback->sw_gain, bypass);
#else
    TRACE(0, "%s need define ALSA_SW_GAIN_PROCESS_EN, current not support", __func__);
    return -1;
#endif
}

int alsa_playback_sw_gain_fade_inout_bypass(alsa_playback_t *playback, uint8_t bypass)
{
#ifdef ALSA_SW_GAIN_PROCESS_EN
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (bypass != 0)
    {
        bypass = 1;
    }

    return alsa_sw_gain_process_fade_inout_bypass(playback->sw_gain, bypass);
#else
    TRACE(0, "%s need define ALSA_SW_GAIN_PROCESS_EN, current not support", __func__);
    return -1;
#endif
}

int alsa_playback_sw_gain_fade_inout_coef(alsa_playback_t *playback, float coef)
{
#ifdef ALSA_SW_GAIN_PROCESS_EN
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    return alsa_sw_gain_process_adjust_fade_inout_coef(playback->sw_gain, coef);
#else
    TRACE(0, "%s need define ALSA_SW_GAIN_PROCESS_EN, current not support", __func__);
    return -1;
#endif
}

int alsa_playback_sw_gain_pre_compensation_enable(alsa_playback_t *playback, uint8_t enable, float compensation_db)
{
#ifdef ALSA_SW_GAIN_PROCESS_EN
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (enable)
        return alsa_sw_gain_pre_compensation_open(playback->sw_gain, compensation_db);
    else
        return alsa_sw_gain_pre_compensation_close(playback->sw_gain);
#else
    TRACE(0, "%s need define ALSA_SW_GAIN_PROCESS_EN, current not support", __func__);
    return -1;
#endif
}

int alsa_playback_set_trigger_level(alsa_playback_t *playback, alsa_trigger_level_t level)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (!(level >= ALSA_TRIGGER_LEVEL_LOW && ALSA_TRIGGER_LEVEL_LOW <= ALSA_TRIGGER_LEVEL_HIGH))
    {
        TRACE(0, "tr_lvl %d not support", level);
        return -1;
    }

    TRACE(0, "tr_lvl %d", level);

    if (playback == NULL)
    {
        trigger_level = level;
    }
    else
    {
        playback->trigger_level = level;
    }

    return 0;
}

int alsa_playback_set_dma_buffer_size(uint32_t dma_buffer_size)
{
#ifdef ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE
    return alsa_deamon_set_playback_dma_buffer_size(dma_buffer_size);
#else
    TRACE(0, "%s need define ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE, current not support", __func__);
    return -1;
#endif
}

int alsa_playback_set_threshold(alsa_playback_t *playback, uint32_t threshold)
{
#ifdef ALSA_SUPPORT_THRESHOLD
    return alsa_instance_set_threshold(playback->instance, threshold);
#else
    TRACE(0, "%s need define ALSA_SUPPORT_THRESHOLD, current not support", __func__);
    return -1;
#endif
}

int alsa_playback_internal_buffer_get_total_length(alsa_playback_t *playback, uint32_t *length)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (!length)
    {
        TRACE(0, "%s length NULL error", __func__);
        return -1;
    }

    *length = ALSA_PLAYBACK_QUEUE_SIZE;
    return 0;
}

int alsa_playback_internal_buffer_get_readable_length(alsa_playback_t *playback, uint32_t *length)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (!length)
    {
        TRACE(0, "%s length NULL error", __func__);
        return -1;
    }

    int readable_len = alsa_instance_get_readable_length(playback->instance);
    if (readable_len < 0)
    {
        TRACE(0, "%s alsa_instance_get_readable_length error", __func__);
        return -1;
    }

    *length = (uint32_t)readable_len;
    return 0;
}

int alsa_playback_internal_buffer_get_writeable_length(alsa_playback_t *playback, uint32_t *length)
{
    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (!length)
    {
        TRACE(0, "%s length NULL error", __func__);
        return -1;
    }

    int writeable_len = alsa_instance_get_writeable_length(playback->instance);
    if (writeable_len < 0)
    {
        TRACE(0, "%s alsa_instance_get_writeable_length error", __func__);
        return -1;
    }

    *length = (uint32_t)writeable_len;
    return 0;
}

int alsa_playback_internal_buffer_get_readable_length_with_dma(alsa_playback_t *playback, uint32_t *length)
{
    uint32_t instance_readable_len, dma_readable_length;
    int dma_pos;
    alsa_playback_cb_position_t dma_position, play_position;
#ifdef ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE
    uint32_t dma_pcm_buffer_size = alsa_deamon_get_playback_dma_buffer_size();
#else
    uint32_t dma_pcm_buffer_size = ALSA_PLAYBACK_DMA_BUFFER_SIZE;
#endif
    uint32_t dma_half_size = dma_pcm_buffer_size / 2;

    if (!playback)
    {
        TRACE(0, "%s playback NULL error", __func__);
        return -1;
    }

    if (!length)
    {
        TRACE(0, "%s length NULL error", __func__);
        return -1;
    }

    alsa_deamon_playback_cb_lock();

    play_position = alsa_deamon_playback_cb_get_position();

    if (0 != alsa_playback_internal_buffer_get_readable_length(playback, &instance_readable_len))
    {
        TRACE(0, "%s get instance readable length error", __func__);
        alsa_deamon_playback_cb_unlock();
        return -1;
    }

    dma_pos = af_stream_get_cur_dma_pos(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    if (dma_pos < 0)
    {
        TRACE(0, "%s get dma cur_dma_pos error", __func__);
        alsa_deamon_playback_cb_unlock();
        return -1;
    }

    if (dma_pos > dma_half_size)
    {
        dma_position = POSITION_PANG;
    }
    else
    {
        /* contain dma_pos == dma_half_size and dma_pos < dma_half_size */
        dma_position = POSITION_PING;
    }

    if (dma_position == POSITION_PING)
    {
        if (play_position == POSITION_PING)
        {
            /* ===================================
            play_position        |   P   |       |
            dma_position         |+++D+++|+++++++|
            dma_readable_length      |---|
            ====================================== */
            dma_readable_length = dma_half_size - dma_pos;
        }
        else
        {
            /* ===================================
            play_position        |       |   P   |
            dma_position         |+++D+++|+++++++|
            dma_readable_length      |--- -------|
            ====================================== */
            dma_readable_length = 2 * dma_half_size - dma_pos;
        }
    }
    else
    {
        if (play_position == POSITION_PANG)
        {
            /* ===================================
            play_position        |       |   P   |
            dma_position         |+++++++|+++D+++|
            dma_readable_length              |---|
            ====================================== */
            dma_readable_length = 2 * dma_half_size - dma_pos;
        }
        else
        {
            /* ===================================
            play_position        |   P   |       |
            dma_position         |+++++++|+++D+++|
            dma_readable_length  |-------|   |---|
            ====================================== */
            dma_readable_length = 3 * dma_half_size - dma_pos;
        }
    }

    *length = instance_readable_len + dma_readable_length;

#if 0
    TRACE(0, "instance_readable_length %d, dma_pos %d, dma_readable_legnth %d, length %d, dma_position %s, play_position %s",
          instance_readable_len, dma_pos,
          dma_readable_length,
          *length,
          dma_position == POSITION_PING ? "PING" : "PANG",
          play_position == POSITION_PING ? "PING" : "PANG");
#endif

    alsa_deamon_playback_cb_unlock();

    return 0;
}

int alsa_playback_dma_buffer_get_total_length(uint32_t *length)
{
    if (!length)
    {
        TRACE(0, "%s length NULL error", __func__);
        *length = 0;
        return -1;
    }

#ifdef ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE
    *length = alsa_deamon_get_playback_dma_buffer_size();
#else
    *length = ALSA_PLAYBACK_DMA_BUFFER_SIZE;
#endif
    return 0;
}

int alsa_playback_dma_buffer_get_readable_length(uint32_t *length)
{
    if (!length)
    {
        TRACE(0, "%s length NULL error", __func__);
        *length = 0;
        return -1;
    }

    int dma_pos = af_stream_get_cur_dma_pos(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    if (dma_pos < 0)
    {
        TRACE(0, "%s get dma cur_dma_pos error", __func__);
        *length = 0;
        return -1;
    }

#ifdef ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE
    uint32_t dma_pcm_buffer_size = alsa_deamon_get_playback_dma_buffer_size();
#else
    uint32_t dma_pcm_buffer_size = ALSA_PLAYBACK_DMA_BUFFER_SIZE;
#endif

    *length = dma_pcm_buffer_size - dma_pos;
    return 0;
}

// internal functions

static uint32_t get_trigger_size(alsa_playback_t *playback)
{
    uint32_t trigger_size = trigger_size;
#ifdef ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE
    uint32_t dma_pcm_buffer_size = alsa_deamon_get_playback_dma_buffer_size();
#else
    uint32_t dma_pcm_buffer_size = ALSA_PLAYBACK_DMA_BUFFER_SIZE;
#endif
    uint32_t queue_size_size = ALSA_PLAYBACK_QUEUE_SIZE;
    alsa_trigger_level_t trigger_level = trigger_level;

    if (trigger_level != playback->trigger_level)
    {
        trigger_level = playback->trigger_level;
    }

    switch (trigger_level)
    {
    case ALSA_TRIGGER_LEVEL_LOW:
        trigger_size = queue_size_size / 4 * 1;
        break;
    case ALSA_TRIGGER_LEVEL_NORMAL:
        trigger_size = queue_size_size / 4 * 2;
        break;
    case ALSA_TRIGGER_LEVEL_MEDIUM:
        trigger_size = queue_size_size / 4 * 3;
        break;
    case ALSA_TRIGGER_LEVEL_HIGH:
        trigger_size = queue_size_size;
        break;
    default:
        break;
    }

    if (trigger_size > queue_size_size)
    {
        TRACE(0, "%s level %d size %d error", __func__, trigger_level, trigger_size);
        trigger_size = dma_pcm_buffer_size;
    }

    return trigger_size;
}

#ifdef ALSA_SW_GAIN_PROCESS_EN
static int sw_gain_fade_in_finish_notify(uint8_t sw_gain_id)
{
    TRACE(0, "%s", __func__);
    return 0;
}

static int sw_gain_fade_out_finish_notify(uint8_t sw_gain_id)
{
    TRACE(0, "%s", __func__);
    alsa_instance_t *alsa_instance = alsa_get_instance_by_id(sw_gain_id);
    alsa_instance_flush(alsa_instance);
    return 0;
}
#endif // ALSA_SW_GAIN_PROCESS_EN

static int alsa_write_internal(alsa_playback_t *playback, uint8_t *buf, uint32_t len)
{
    uint32_t remain_len = len;
    uint8_t *ptr = buf;
    uint32_t trigger_size = get_trigger_size(playback);
#ifdef ALSA_WRITE_CONVERT_16BIT_TO_24BIT
    uint8_t *new_buf = NULL;
#endif

#ifdef ALSA_WRITE_CONVERT_STEREO_TO_MONO
    if (playback->channels == AUD_CHANNEL_NUM_2)
    {
        alsa_stereo_to_mono_16bit(ptr, &remain_len);
    }
#endif

#ifdef ALSA_WRITE_CONVERT_MONO_TO_STEREO
    if (playback->channels == AUD_CHANNEL_NUM_1)
    {
        alsa_mono_to_stereo_16bit(playback->id, &ptr, &remain_len);
    }
#endif

#ifdef ALSA_RESAMPLE_PROCESS_EN
    if (playback->resample)
    {
        if (0 != alsa_resample_process(playback->resample, &ptr, &remain_len))
        {
            TRACE(0, "%s resample error", __func__);
            goto exit;
        }
    }
#endif

#ifdef ALSA_WRITE_CONVERT_16BIT_TO_24BIT
    uint32_t convert_16to24_buf_size = remain_len * 2;
    new_buf = (uint8_t *)malloc(convert_16to24_buf_size);
    if (!new_buf)
    {
        TRACE(0, "%s alloc 24bit convert alloc error, need %d", __func__, convert_16to24_buf_size);
        goto exit;
    }
    memset(new_buf, 0, convert_16to24_buf_size);
    memcpy(new_buf, ptr, remain_len);
    alsa_convert_16bit_to_24bit((int32_t *)new_buf, (int16_t *)new_buf, &remain_len);
    if (!(remain_len <= convert_16to24_buf_size))
    {
        TRACE(0, "%d, new_buf too small for 24bit convert", remain_len);
        goto exit;
    }
    ptr = new_buf;
#endif
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    int samples_num = remain_len / playback->channels / sizeof(short);
    sonicWriteShortToStream(playback->sonic_handle, (const short *)ptr, samples_num);
    int available_samples = sonicSamplesAvailable(playback->sonic_handle);
    uint32_t available_len = available_samples * playback->channels * sizeof(short);
    short *data_buf = NULL;
    if (available_len) {
        data_buf = (short *)malloc(available_len);
        if (!data_buf) {
            TRACE(0, "%s data buf malloc error", __func__);
            goto exit;
        }
        memset(data_buf, 0, available_len);
        sonicReadShortFromStream(playback->sonic_handle, data_buf, available_len);
    }

    remain_len = available_len;
    uint8_t *data = (uint8_t *)data_buf;
#else
    uint8_t *data = (uint8_t *)ptr;
#endif

    uint32_t write_len, readable_length;
    alsa_state_t deamon_state, instance_state, user_state;
    while (remain_len)
    {
        write_len = alsa_instance_write(playback->instance, data, remain_len);
        if (write_len == -1)
        {
            TRACE(0, "instance wirte error");
            goto exit;
        }
        deamon_state = alsa_deamon_get_playback_state();
        instance_state = alsa_instance_get_state(playback->instance);
        user_state = alsa_deamon_get_playback_user_state(playback->id);
        readable_length = alsa_instance_get_readable_length(playback->instance);
        // TRACE(0, "write_len %d, deamon_state = %d, instance_state = %d, readable_length = %d", write_len, deamon_state, instance_state, readable_length);
        if (readable_length >= trigger_size && instance_state != ALSA_STATE_START)
        {
            if (write_len == 0)
            {
                TRACE(0, "%s WARNING: instance wirte_len == 0 readable_length %d, instance_state = %d", __func__, readable_length, instance_state);
            }
            if (instance_state == ALSA_STATE_OPEN || instance_state == ALSA_STATE_STOP)
            {
                alsa_instance_set_state(playback->instance, ALSA_STATE_START);
            }
            else
            {
                TRACE(0, "%s instance_state %d error", __func__, instance_state);
            }
        }
        if ((write_len == 0 || readable_length >= trigger_size) && user_state != ALSA_STATE_START)
        {
            if (write_len == 0)
            {
                TRACE(0, "%s WARNING: instance wirte_len == 0 readable_length %d deamon_state = %d", __func__, readable_length, deamon_state);
            }
            if (0 != alsa_deamon_playback_start(playback->id))
            {
                TRACE(0, "%s FATAL error . alsa_deamon_playback_start error", __func__);
                goto exit;
            }
        }
        if (write_len == 0)
        {
            osDelay(10);
            deamon_state = alsa_deamon_get_playback_state();
            if (deamon_state != ALSA_STATE_START)
            {
                TRACE(0, "%s WARNING: deamon_state %d discard data.", __func__, deamon_state);
                goto exit;
            }
        }
        remain_len -= write_len;
        data += write_len;
    }
#ifdef AUDIO_SINK_SUPPORT_SET_PLAYBACK_SPEED
    if (data_buf)
    {
        free(data_buf);
    }
#endif

exit:

#ifdef ALSA_WRITE_CONVERT_16BIT_TO_24BIT
    if (new_buf)
    {
        free(new_buf);
        new_buf = NULL;
    }
#endif

    return len;
}

int alsa_playback_pmc_state_changed(alsa_playback_t *playback, alsa_pcm_state_t pcm_state)
{
    if (playback)
    {
        if (playback->state == ALSA_STATE_START)
        {
            if (playback->cb)
            {
                TRACE(0, "pcm_state %d, cb@%p", pcm_state, playback->cb);
                playback->cb(pcm_state, playback->cb_arg, NULL);
            }
        }
        else
        {
            TRACE(0, "%s state = %d, pcm_state = %d", __func__, playback->state, pcm_state);
        }
    }
    else
    {
        TRACE(0, "%s playback NULL, pcm_state = %d", __func__, pcm_state);
    }
    return 0;
}
