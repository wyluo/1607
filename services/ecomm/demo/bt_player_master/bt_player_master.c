#include <stdio.h>
#include <stdlib.h>

#include "evf.h"

#include "eplatform_log.h"
#include "comm_master.h"

#include "stream_pusher.h"

comm_master_t comm_master;
comm_master_t *g_comm_master = &comm_master;
evfile_t *current_file = NULL;

stream_pusher_t stream_pusher;

#define STREAM_PACK_SIZE_MAX  (6144)

static int _stream_pusher_event_callback(stream_pusher_event_t event, stream_pusher_event_param_t *param)
{
    int ret = 0;
    evfile_t *file = NULL;
    stream_pusher_t *pusher = param->pusher;
    comm_master_t *comm_master = (comm_master_t *)pusher->priv;

    switch (event) {
    	case STREAM_PUSHER_EVT_SEEK:
    	{
    		if (current_file != NULL) {
    			evf_fseek(current_file, param->p.seek.offset, SEEK_SET);
    		}
    	}
    	break;
        case STREAM_PUSHER_EVT_SEND:
        {
			param->p.send.ret = -1;
			if (current_file != NULL) {
				if (comm_master_can_send_stream(comm_master)) {
                    ecomm_pack_t *pack = comm_master_alloc_stream_pack(comm_master);
                    if (pack != NULL) {
                        unsigned int offset = evf_foffset(current_file);
                        ret = evf_fread(pack->data+4, 1, STREAM_PACK_SIZE_MAX-4, current_file);
                        if (ret > 0) {
                            *((unsigned int *)pack->data) = offset;
                            eplatform_logd("push offset=%d", offset);
                            pack->data_len = ret+4;
                            ret = comm_master_send_stream_pack(comm_master, pack);
                            if (ret == 0) {
                                param->p.send.ret = 0;
                            }
                        }
                    }
				}
			}
        }
        break;
        default:
        break;
    }
    return 0;
}

static int _comm_master_event_callback(comm_master_event_t event, comm_master_event_param_t *param)
{
    eplatform_logd("comm_master_callback:event=%d %s, param=%p", event, comm_master_event_2_str(event), param);

    switch (event) {
        case COMM_MASTER_EVENT_START_STREAM:
            stream_pusher_start(&stream_pusher);
        break;
        case COMM_MASTER_EVENT_SEEK_STREAM:
            stream_pusher_seek(&stream_pusher, param->p.seek_stream.offset);
        break;
        case COMM_MASTER_EVENT_PING_STREAM:
            stream_pusher_kick(&stream_pusher);
        break;
        case COMM_MASTER_EVENT_FETCH_STREAM:
        break;
        case COMM_MASTER_EVENT_FLOW_CONTROL_UPDATE:
            stream_pusher_kick(&stream_pusher);
        break;
        default:
        break;
    }
    return 0;
}

int bt_player_master_open(void)
{
    stream_pusher.priv = g_comm_master;
    stream_pusher_open(&stream_pusher, _stream_pusher_event_callback);

    comm_master_open(g_comm_master, _comm_master_event_callback);

    return 0;
}

int bt_player_master_test_start_play_file(const char *filename)
{
    current_file = evf_fopen(filename, "rb");

    if (current_file != NULL) {
        comm_master_send_start_play(g_comm_master, 0x12345678, filename, evf_flength(current_file));
    }

    return 0;
}
