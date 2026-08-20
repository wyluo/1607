#include "alsa_config.h"
#include "alsa_extra.h"
#include "hal_trace.h"

#ifdef ALSA_ULTRASOUND_EN
#include "alsa.h"
#include "alsa_os.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// #define ULTRASOUND_DUMP
// #define ULTRASOUND_ADD_SILENCE
#define ULTRASOUND_USE_DYNAMIC_MEMORY

#define SAMPLES 48000
#define ULTRASOUND_FREQ 21000
#define SOUND_SIZE 2
#define MAX_SHORT 32767
#define ULTRASOUND_TONE_SIZE (SAMPLES * SOUND_SIZE)

#ifndef ULTRASOUND_USE_DYNAMIC_MEMORY
static char ultrasound_tone[ULTRASOUND_TONE_SIZE] = {0};
static double ultrasound_sample_data[SAMPLES] = {0};
#else
static char *ultrasound_tone = NULL;
static double *ultrasound_sample_data = NULL;
#endif

#ifdef ULTRASOUND_ADD_SILENCE
static char silence_tone[ULTRASOUND_TONE_SIZE] = {0};
#endif

#ifndef ULTRASOUND_USE_DYNAMIC_MEMORY
static uint8_t ultrasound_tone_gen = 0;
#endif

static alsa_handle_t *ultrasound_alsa_handle = NULL;
static alsa_os_thread_t ultrasound_thread = NULL;

static int get_ultrasound_tone(void)
{
#ifdef ULTRASOUND_USE_DYNAMIC_MEMORY
    if (!ultrasound_tone)
    {
        TRACE(0, "%s alloc ultrasound_tone, size = %d", __func__, ULTRASOUND_TONE_SIZE * sizeof(char));
        ultrasound_tone = (char *)calloc(ULTRASOUND_TONE_SIZE, sizeof(char));
        if (!ultrasound_tone)
        {
            TRACE(0, "%s alloc ultrasound_tone error", __func__);
            return -1;
        }
    }

    if (!ultrasound_sample_data)
    {
        TRACE(0, "%s alloc ultrasound_sample_data, size = %d", __func__, SAMPLES * sizeof(double));
        ultrasound_sample_data = (double *)calloc(SAMPLES, sizeof(double));
        if (!ultrasound_sample_data)
        {
            TRACE(0, "%s alloc ultrasound_sample_data error", __func__);
            return -1;
        }
    }
#endif

    for (int i = 0; i < SAMPLES; i++)
    {
        ultrasound_sample_data[i] = sin(2 * (double)M_PI * i / ((double)SAMPLES / ULTRASOUND_FREQ));
    }

    int idx = 0;

    for (int i = 0; i < SAMPLES; i++)
    {
        short val = (short)(ultrasound_sample_data[i] * MAX_SHORT);
        ultrasound_tone[idx++] = (char)(val & 0x00ff);
        ultrasound_tone[idx++] = (char)((val & 0xff00) >> 8);
    }

    return 0;
}

#ifdef ULTRASOUND_USE_DYNAMIC_MEMORY
static int del_ultrasound_tone(void)
{
    if (ultrasound_tone)
    {
        free(ultrasound_tone);
        ultrasound_tone = NULL;
    }

    if (ultrasound_sample_data)
    {
        free(ultrasound_sample_data);
        ultrasound_sample_data = NULL;
    }

    return 0;
}
#endif

#ifdef ULTRASOUND_DUMP
static void ultrasound_tone_dump(void)
{
    int16_t *ultrasound_data_ptr = (int16_t *)ultrasound_tone;
    int i = 0;

    while (i < SAMPLES)
    {
        TRACE(0, "i = %d", i);

        TRACE(0, "|%d|%d|%d|%d|%d|%d|%d|%d|\r\n",
              ultrasound_data_ptr[i], ultrasound_data_ptr[i + 1], ultrasound_data_ptr[i + 2], ultrasound_data_ptr[i + 3],
              ultrasound_data_ptr[i + 4], ultrasound_data_ptr[i + 5], ultrasound_data_ptr[i + 6], ultrasound_data_ptr[i + 7]);
        i += 8;

        TRACE(0, "|%d|%d|%d|%d|%d|%d|%d|%d|\r\n",
              ultrasound_data_ptr[i], ultrasound_data_ptr[i + 1], ultrasound_data_ptr[i + 2], ultrasound_data_ptr[i + 3],
              ultrasound_data_ptr[i + 4], ultrasound_data_ptr[i + 5], ultrasound_data_ptr[i + 6], ultrasound_data_ptr[i + 7]);
        i += 8;

        TRACE(0, "|%d|%d|%d|%d|%d|%d|%d|%d|\r\n",
              ultrasound_data_ptr[i], ultrasound_data_ptr[i + 1], ultrasound_data_ptr[i + 2], ultrasound_data_ptr[i + 3],
              ultrasound_data_ptr[i + 4], ultrasound_data_ptr[i + 5], ultrasound_data_ptr[i + 6], ultrasound_data_ptr[i + 7]);
        i += 8;

        TRACE(0, "|%d|%d|%d|%d|%d|%d|%d|%d|\r\n",
              ultrasound_data_ptr[i], ultrasound_data_ptr[i + 1], ultrasound_data_ptr[i + 2], ultrasound_data_ptr[i + 3],
              ultrasound_data_ptr[i + 4], ultrasound_data_ptr[i + 5], ultrasound_data_ptr[i + 6], ultrasound_data_ptr[i + 7]);
        i += 8;

        TRACE(0, "|%d|%d|%d|%d|%d|%d|%d|%d|\r\n",
              ultrasound_data_ptr[i], ultrasound_data_ptr[i + 1], ultrasound_data_ptr[i + 2], ultrasound_data_ptr[i + 3],
              ultrasound_data_ptr[i + 4], ultrasound_data_ptr[i + 5], ultrasound_data_ptr[i + 6], ultrasound_data_ptr[i + 7]);
        i += 8;

        TRACE(0, "|%d|%d|%d|%d|%d|%d|%d|%d|\r\n",
              ultrasound_data_ptr[i], ultrasound_data_ptr[i + 1], ultrasound_data_ptr[i + 2], ultrasound_data_ptr[i + 3],
              ultrasound_data_ptr[i + 4], ultrasound_data_ptr[i + 5], ultrasound_data_ptr[i + 6], ultrasound_data_ptr[i + 7]);
        i += 8;
        osDelay(10);
    }
}
#endif

static void alsa_ultrasound_thread(void *arg)
{
    while (1)
    {
        if (ultrasound_alsa_handle)
        {
            alsa_write(ultrasound_alsa_handle, (uint8_t *)ultrasound_tone, ULTRASOUND_TONE_SIZE);
#ifdef ULTRASOUND_ADD_SILENCE
            alsa_write(ultrasound_alsa_handle, (uint8_t *)silence_tone, ULTRASOUND_TONE_SIZE);
#endif
        }
        else
        {
            TRACE(0, "ultrasound_alsa_handle NULL error");
            osDelay(1000);
        }
    }
}

#endif // ALSA_ULTRASOUND_EN

int alsa_ultrasound_start(void)
{
#ifndef ALSA_ULTRASOUND_EN
    TRACE(0, "%s need define ALSA_ULTRASOUND_EN, current not support", __func__);
    return -1;
#else
#ifdef ULTRASOUND_USE_DYNAMIC_MEMORY
    if (0 != get_ultrasound_tone())
    {
        TRACE(0, "%s gen ultrasound_tone error", __func__);
        return -1;
    }
#else
    if (ultrasound_tone_gen == 0)
    {
        get_ultrasound_tone();
        ultrasound_tone_gen = 1;
#ifdef ULTRASOUND_DUMP
        ultrasound_tone_dump();
#endif
    }
#endif

    if (ultrasound_alsa_handle == NULL)
    {
        ultrasound_alsa_handle = alsa_open(ALSA_MODE_OUT, 48000, 1, ALSA_PCM_FORMAT_S16_LE);
        if (!ultrasound_alsa_handle)
        {
            TRACE(0, "%s alsa_open error", __func__);
            goto error_exit;
        }

#ifdef ALSA_SW_GAIN_PROCESS_EN
        alsa_sw_gain_bypass(ultrasound_alsa_handle, 1);
        // alsa_playback_sw_gain_fade_inout_bypass(ultrasound_alsa_handle, 1);
        // alsa_playback_sw_gain_fade_inout_coef(ultrasound_alsa_handle, 60.0f);
#endif

#ifdef ALSA_AUDIO_PROCESS_RENDER_EN
        alsa_audio_process_render_set_bypass_state(1);
#endif

        if (0 != alsa_start(ultrasound_alsa_handle))
        {
            TRACE(0, "%s alsa_start error", __func__);
            goto error_exit;
        }
    }

    if (ultrasound_thread == NULL)
    {
        ultrasound_thread = alsa_os_thread_create(alsa_ultrasound_thread, "ultrasound", 4 * 1024, osPriorityNormal, NULL);
        if (!ultrasound_thread)
        {
            TRACE(0, "%s thread create error", __func__);
            goto error_exit;
        }
    }

    TRACE(0, "ULTRASOUND START");

    return 0;

error_exit:

    if (ultrasound_alsa_handle)
    {
        alsa_stop(ultrasound_alsa_handle);
        alsa_close(ultrasound_alsa_handle);
        ultrasound_alsa_handle = NULL;
    }
    if (ultrasound_thread)
    {
        alsa_os_thread_delete(ultrasound_thread);
        ultrasound_thread = NULL;
    }
    return -1;
#endif
}

int alsa_ultrasound_stop(void)
{
#ifndef ALSA_ULTRASOUND_EN
    TRACE(0, "%s need define ALSA_ULTRASOUND_EN, current not support", __func__);
    return -1;
#else
    if (ultrasound_alsa_handle)
    {
        alsa_stop(ultrasound_alsa_handle);
        alsa_close(ultrasound_alsa_handle);
        ultrasound_alsa_handle = NULL;
    }

    if (ultrasound_thread)
    {
        alsa_os_thread_delete(ultrasound_thread);
        ultrasound_thread = NULL;
    }

    TRACE(0, "ULTRASOUND STOP");

#ifdef ULTRASOUND_USE_DYNAMIC_MEMORY
    del_ultrasound_tone();
#endif

    return 0;
#endif
}

#if 0
static int alsa_user_data_ultra_sound_check(alsa_handle_t *h)
{
    alsa_mode_t mode = h->mode;
    if ((mode & ALSA_MODE_ULTRASONIC) == ALSA_MODE_ULTRASONIC)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int alsa_check_only_ultra_playing(void)
{
    int i = 0;
    alsa_mode_t mode[ALSA_PLAYBACK_INSTANCE_COUNT] = {0};
    alsa_state_t state[ALSA_PLAYBACK_INSTANCE_COUNT] = {0};
    for (i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
    {
        lock_alsa_instance(&alsa_instance[i]);
        mode[i] = alsa_instance[i].mode;
        state[i] = alsa_instance[i].ctr.state;
        unlock_alsa_instance(&alsa_instance[i]);
        if (mode[i] == ALSA_MODE_OUT && state[i] != ALSA_STATE_CLOSE)
        {
            return 0;
        }
    }

    for (i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
    {
        if (mode[i] == (ALSA_MODE_OUT | ALSA_MODE_ULTRASONIC))
            return 1;
    }
    return 0;
}

#ifdef ALSA_SUPPORT_ULTRASOUND
    static uint8_t only_ultra_playing = 0;
#endif

#ifdef ALSA_SUPPORT_ULTRASOUND
    /* check if is only ultrasonic is playing and modify adc gain */
    if (alsa_check_only_ultra_playing())
    {
#ifdef ALSA_DEBUG_DETAIL_EN
        TRACE(0, "OU %d", only_ultra_playing);
#endif
        if (0 == only_ultra_playing)
        {
            only_ultra_playing = 1;
            alsa_modify_adc_gain_for_ultra(1);
        }
    }
    else
    {
#ifdef ALSA_DEBUG_DETAIL_EN
        TRACE(0, "NOU %d", only_ultra_playing);
#endif
        if (1 == only_ultra_playing)
        {
            only_ultra_playing = 0;
            alsa_modify_adc_gain_for_ultra(0);
        }
    }
#endif

#ifdef ALSA_SUPPORT_ULTRASOUND
int alsa_modify_adc_gain_for_ultra(uint8_t only_ultra_playing)
{
    TRACE(0, "only_ultra_playing = %d", only_ultra_playing);
    uint8_t *only_ultra_play_state = (uint8_t *)calloc(1, sizeof(uint8_t));
    if (!only_ultra_play_state)
        return -1;
    memcpy(only_ultra_play_state, &only_ultra_playing, sizeof(uint8_t));
    if (0 != alsa_deamon_send_msg(ALSA_DEAMON_MSG_MODIFY_DAC_GAIN_FOR_ULTRA, only_ultra_play_state))
    {
        free(only_ultra_play_state);
        return -1;
    }
    return 0;
}
#endif

uint8_t alsa_is_playing_state_internal(alsa_state_t state, uint8_t force)
{
    alsa_state_t current_state = alsa_state_internal_get();
    if (force)
    {
        current_state = state;
    }

    if (ALSA_STATE_START == current_state)
    {
#ifdef ALSA_SUPPORT_ULTRASOUND
        if (!alsa_check_only_ultra_playing())
        {
#endif
#ifdef ALSA_DEBUG_DETAIL_EN
            TRACE(0, "current_state %d, is PLAYING state", current_state);
#endif
            return 1;
#ifdef ALSA_SUPPORT_ULTRASOUND
        }
#endif
    }
#ifdef ALSA_DEBUG_DETAIL_EN
    TRACE(0, "current_state %d, is NOT PLAYING state", current_state);
#endif
    return 0;
}
#ifdef ALSA_SUPPORT_ULTRASOUND
            else if (msg->type == ALSA_DEAMON_MSG_MODIFY_DAC_GAIN_FOR_ULTRA)
            {
                uint8_t *only_ultra_playing = (uint8_t *)msg->arg;
                if (*only_ultra_playing)
                {
                    TRACE(0, "only_ultra_playing");
                }
                else
                {
                    TRACE(0, "Not only_ultra_playing");
                }
                alsa_volume_config_internal(ALSA_STATE_START, 1);
                free(msg->arg);
            }
#endif
#endif