#ifndef _SYNC_TIME_H_
#define _SYNC_TIME_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "player_common.h"

void* time_open();
void time_close(void* handle);
void time_set_basetime(void* handle, uint32_t h, uint32_t l, int ignore_index);
int time_get_pcm_frame_duration(void* handle);
void time_set_pcm_frame_duration(void* handle, int pcm_frame_duration);
int time_set_pcm_frame_duration_by_samplerate(void* handle, int sample_rate, int channel, int sample_bytes);
int time_check_frame_valid(void* handle, unsigned int index);
int time_wait_frame_ready(void* handle, unsigned int index);
int time_get_position(void* handle);
int time_get_frame_index(void* handle);
void time_set_frame_index(void* handle, int index);

#ifdef __cplusplus
}
#endif

#endif /* _SYNC_TIME_H_ */
