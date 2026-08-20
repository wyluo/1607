#ifndef __AUDIO_DEMUXER_COMMON_H__
#define __AUDIO_DEMUXER_COMMNO_H__

#include <stdint.h>
enum
{
    AUDIO_DEMUXER_PREPARE_UNMATCHED_FORMAT = -2,
    AUDIO_DEMUXER_ERROR = -1,
    AUDIO_DEMUXER_SUCC = 0,
    AUDIO_DEMUXER_PROCESS_NEED_MORE_DATA,
    AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA,
    AUDIO_DEMUXER_PREPARE_NEED_SEEK,
    AUDIO_DEMUXER_SEEK_NEED_MORE_DATA,
};

typedef struct
{
    uint64_t used_input_lenth;
    uint8_t *frame_buffer;
    uint32_t frame_length;

    uint64_t input_need_offset_size;
    
    uint32_t frame_bitrate_kbps;
    uint8_t frame_channels;
    uint32_t frame_sample_rate;
    uint32_t frame_duration;
} audio_demuxer_rst_t;

typedef struct
{
    uint32_t file_size;
    void *priv;
} audio_demuxer_user_arg_t;

typedef void audio_demuxer_handle_t;

typedef audio_demuxer_handle_t *(*audio_demuxer_open_t)(audio_demuxer_user_arg_t *user_arg);
typedef int (*audio_demxuer_close_t)(audio_demuxer_handle_t *handle);
typedef int (*audio_demuxer_prepare_t)(audio_demuxer_handle_t *handle, uint8_t *input_buffer, uint32_t input_len, audio_demuxer_rst_t *rst);
typedef int (*audio_demuxer_process_t)(audio_demuxer_handle_t *handle, uint8_t *input_buffer, uint32_t input_len, audio_demuxer_rst_t *rst);
typedef int (*audio_demuxer_seek_t)(audio_demuxer_handle_t *handle, uint32_t pos, uint8_t *input_buffer, uint32_t input_len, audio_demuxer_rst_t *rst);
typedef int (*audio_demuxer_get_seek_position_t)(audio_demuxer_handle_t *handle, uint32_t total_time_s, uint32_t target_time_s, uint64_t *pos);
typedef int (*audio_demuxer_free_frame_t)(uint8_t *frame);

typedef struct
{
    audio_demuxer_open_t open;
    audio_demxuer_close_t close;
    audio_demuxer_prepare_t prepare;
    audio_demuxer_process_t process;
    audio_demuxer_seek_t seek;
    audio_demuxer_get_seek_position_t get_seek_position;
    audio_demuxer_free_frame_t free_frame;
} audio_demuxer_op_t;

#endif