#ifndef __ALSA_A2DP_SOURCE_DEAMON_H__
#define __ALSA_A2DP_SOURCE_DEAMON_H__

#include <stdint.h>
#include "hal_aud.h"
#include "alsa.h"

typedef enum alsa_a2dp_source_stream
{
    ALSA_A2DP_STREAM_UNKONWN = 0,
    ALSA_A2DP_STREAM_PLAYBACK,
    ALSA_A2DP_STREAM_CAPTURE,
    ALSA_A2DP_STREAM_MAX,
} alsa_a2dp_source_stream_t;

typedef uint32_t (*alsa_a2dp_source_playback_frome_user_callback_t)(uint8_t *, uint32_t);
typedef uint32_t (*alsa_a2dp_source_capture_to_user_callback_t)(uint8_t *, uint32_t);
typedef int (*alsa_a2dp_source_pcm_state_changed_callback_t)(alsa_a2dp_source_stream_t stream, alsa_pcm_state_t, uint8_t);

#ifdef __cplusplus
extern "C"
{
#endif


alsa_state_t alsa_a2dp_deamon_get_playback_state(void);


void alsa_a2dp_source_deamon_init(alsa_a2dp_source_playback_frome_user_callback_t playback_from_user_cb,
                      alsa_a2dp_source_capture_to_user_callback_t capture_to_user_cb,
                      alsa_a2dp_source_pcm_state_changed_callback_t pcm_state_changed_cb);


int alsa_a2dp_source_deamon_playback_open(uint8_t user_id,
                              enum AUD_SAMPRATE_T sample_rate,
                              enum AUD_BITS_T bits,
                              enum AUD_CHANNEL_NUM_T ch_num,
                              uint8_t codec_type,
                              uint8_t bitpool);

int alsa_a2dp_source_deamon_playback_start(uint8_t user_id);

int alsa_a2dp_source_deamon_playback_stop(uint8_t user_id, uint8_t immediate);

int alsa_a2dp_source_deamon_playback_close(uint8_t user_id);

typedef void (*pm_lock_func)(void);

typedef uint64_t (*get_hwtimer_us)(void);

void alsa_a2dp_register_take_pm_lock(pm_lock_func cb);

void alsa_a2dp_register_release_pm_lock(pm_lock_func cb);

void alsa_playback_register_get_us(get_hwtimer_us cb);

// int alsa_player_set_a2dp_start();

// int alsa_player_set_a2dp_stop();
#ifdef __cplusplus
}
#endif


#endif