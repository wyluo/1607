#ifndef __AUDIO_SWITCH_H__
#define __AUDIO_SWITCH_H__

#include "hal_aud.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AUDIO_SWITCH_CHANNEL_SELECT_STEREO,
    AUDIO_SWITCH_CHANNEL_SELECT_LRMERGE,
    AUDIO_SWITCH_CHANNEL_SELECT_LCHNL,
    AUDIO_SWITCH_CHANNEL_SELECT_RCHNL,
} AUDIO_SWITCH_CHANNEL_SELECT_E;

bool audio_switch_init(enum AUD_STREAM_ID_T stream_id,
    int samplerate, int channels, int bits, int ch_sel,
    int (*discard_samples)(uint32_t));

bool audio_switch_deinit(enum AUD_STREAM_ID_T stream_id);

enum AUD_STREAM_ID_T audio_swith_get_front_stream_id();

enum AUD_STREAM_ID_T audio_swith_get_back_stream_id();

bool audio_switch_process(enum AUD_STREAM_ID_T stream_id,
    void *data, uint32_t samples);

void audio_switch_register_switch_done_callback(void (*done_callback)());

void auido_switch_enable();

void auido_switch_disable();

bool audio_switch_get_status();

bool audio_switch_need_disbale_tune();

int audio_switch_get_front_frame_seq();

int audio_switch_get_back_frame_seq();

void auido_switch_match_threshold_set(int threshold);

int auido_switch_match_threshold_get(void);

bool audio_switch_set_delay_samples(uint32_t samples);

uint32_t audio_switch_get_delay_samples();

#ifdef __cplusplus
}
#endif

#endif
