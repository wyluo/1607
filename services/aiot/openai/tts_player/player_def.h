#ifndef _PLAYER_DEF_H_
#define _PLAYER_DEF_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <inttypes.h>

#define CALLBACK_ON_READY "on_ready"
#define CALLBACK_ON_PLAYING "on_playing"
#define CALLBACK_ON_PAUSE "on_pause"
#define CALLBACK_ON_RESUME "on_resume"
#define CALLBACK_ON_DELAY_PAUSE "on_delay_pause"
#define CALLBACK_ON_COMPLETE "on_complete"
#define CALLBACK_ON_ERROR "on_error"
#define CALLBACK_ON_ERROR_SRC "on_error_src"

#define STATE_MACHINE_CMD(var) do {cmd_t cmd; memset(&cmd, 0, sizeof(cmd));cmd.cmd = var; state_machine_send_cmd(ctx->sm, cmd);} while(0)

typedef void (*dlna_player_callback_t)(char* event, char* event_param, int event_param_len, void* param);


typedef enum {
    DEMXUER_TYPE_MP3,
    DEMXUER_TYPE_WAV,
    DEMXUER_TYPE_MP4,
    DEMXUER_TYPE_AAC,
    DEMXUER_TYPE_PCM,
    DEMXUER_TYPE_COUNT,
} DEMXUER_TYPE;

typedef enum {
    DECODER_TYPE_MP3,
    DECODER_TYPE_AAC_ADTS,
    DECODER_TYPE_AAC_MP4,
    DECODER_TYPE_PCM,
    DECODER_TYPE_COUNT,
} DECODER_TYPE;

typedef struct {
    DEMXUER_TYPE demuxer_type;
    DECODER_TYPE decoder_type;
    int sample_rate;
    int channel;
    int frame_duration;
} media_info_t;


typedef struct {
    uint8_t* frame_buffer;
    uint32_t frame_length;
    uint32_t frame_index;
} frame_info_t;


#ifdef __cplusplus
}
#endif


#endif /* _PLAYER_DEF_H_ */
