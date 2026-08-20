#ifndef _decoder_H_
#define _decoder_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "player_common.h"
#include "event_listener.h"


void* decoder_open(void* sink, media_info_t info, buff_queue_t* queue_data_to_decode);
void decoder_close(void* handle);
int decoder_start(void* handle);
void decoder_stop(void* handle);
void decoder_pause(void* handle);
void decoder_resume(void* handle);

void decoder_pause_trigger(void* handle, unsigned int index);

void decoder_set_eventlistener(void* handle, event_listener_t* event_listener);
void decoder_set_time(void* handle, void* sync_time);

#ifdef __cplusplus
}
#endif


#endif /* _decoder_H_ */
