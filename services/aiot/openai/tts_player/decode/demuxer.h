#ifndef _DEMUXER_H_
#define _DEMUXER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "event_listener.h"
#include "player_common.h"

void* demuxer_open(void* source, event_listener_t* listener, buff_queue_t* queue_data_to_decode);
void demuxer_close(void* handle);
int demuxer_start(void* handle);
void demuxer_stop(void* handle);
int demuxer_prepare(void* handle);
int demuxer_seek(void* handle, int time);

void demuxer_unit_test();
#ifdef __cplusplus
}
#endif


#endif /* _DEMUXER_H_ */
