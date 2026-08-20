#ifndef __I2S_SYNC_H__
#define __I2S_SYNC_H__
#include "i2s_config.h"

enum STREAM_SYNC_DATA_TYPE_T {
    STREAM_SYNC_DATA_I2S_RECV    = (1 << 0),
    STREAM_SYNC_DATA_I2S_SEND    = (1 << 1),
    STREAM_SYNC_DATA_CODEC_PLAY  = (1 << 2),
    STREAM_SYNC_DATA_CODEC_CAP   = (1 << 3),
};

enum AUD_CODEC_SYNC_OPS_ID {
    AUD_CODEC_SYNC_OPS_ID_0,
    AUD_CODEC_SYNC_OPS_ID_1,
};

struct i2s_aud_stream_sync_info_t {
    struct i2s_aud_stream_cfg_t i2s_recv;
    struct i2s_aud_stream_cfg_t i2s_send;
    struct i2s_aud_stream_cfg_t codec_play;
    struct i2s_aud_stream_cfg_t codec_cap;
};

struct i2s_aud_codec_sync_ops_t {
    enum AUD_CODEC_SYNC_OPS_ID id;
    const char *name;
    int (*codec_sync_init)(bool init);
    int (*codec_sync_play_stream_open)(struct i2s_aud_stream_cfg_t *i2s_recv, struct i2s_aud_stream_cfg_t *codec_play);
    int (*codec_sync_play_stream_close)(void);
    int (*codec_sync_cap_stream_open)(struct i2s_aud_stream_cfg_t *i2s_send, struct i2s_aud_stream_cfg_t *codec_cap);
    int (*codec_sync_cap_stream_close)(void);
    int (*codec_sync_run)(void);
    uint32_t (*codec_sync_data_handler)(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len, void *priv);
};

struct i2s_aud_codec_sync_ops_t *audio_codec_sync_ops_get(enum AUD_CODEC_SYNC_OPS_ID id);
#endif

