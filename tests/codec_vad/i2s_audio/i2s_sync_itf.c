#include "i2s_sync.h"
#include "hal_aud.h"
#include "i2s_audio.h"
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(a)                   (sizeof(a)/sizeof(a[0]))
#endif

#define _INIT_I2S_AUD_STREAM_ID(_id) \
    .name = #_id, \
    .id = _id

#define INIT_I2S_STREAM_48K_32BIT_4CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_32, \
        .samp_size = 4, \
        .chan_num  = AUD_CHANNEL_NUM_4, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1, \
        .frm_num   = _frm, \
    }

#define INIT_I2S_STREAM_48K_16BIT_4CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_16, \
        .samp_size = 2, \
        .chan_num  = AUD_CHANNEL_NUM_4, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1, \
        .frm_num   = _frm, \
    }


#define INIT_I2S_STREAM_NULL() \
    { \
        .samp_rate = AUD_SAMPRATE_NULL, \
        .samp_bits = AUD_BITS_NULL, \
        .samp_size = 0, \
        .chan_num  = AUD_CHANNEL_NUM_NULL, \
        .chan_map  = AUD_CHANNEL_MAP_CH0, \
        .frm_num   = 0, \
    }


#define INIT_CODEC_STREAM_48K_32BIT_3CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_32, \
        .samp_size = 4, \
        .chan_num  = AUD_CHANNEL_NUM_3, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 | AUD_CHANNEL_MAP_CH2, \
        .frm_num   = _frm, \
    }

#define INIT_CODEC_STREAM_48K_24BIT_3CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_24, \
        .samp_size = 4, \
        .chan_num  = AUD_CHANNEL_NUM_3, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 | AUD_CHANNEL_MAP_CH2, \
        .frm_num   = _frm, \
    }

#define INIT_CODEC_STREAM_48K_16BIT_3CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_16, \
        .samp_size = 2, \
        .chan_num  = AUD_CHANNEL_NUM_3, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 | AUD_CHANNEL_MAP_CH2, \
        .frm_num   = _frm, \
    }

#define INIT_CODEC_STREAM_48K_32BIT_2CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_32, \
        .samp_size = 4, \
        .chan_num  = AUD_CHANNEL_NUM_2, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1, \
        .frm_num   = _frm, \
    }

#define INIT_CODEC_STREAM_48K_24BIT_2CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_24, \
        .samp_size = 4, \
        .chan_num  = AUD_CHANNEL_NUM_2, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1, \
        .frm_num   = _frm, \
    }

#define INIT_CODEC_STREAM_48K_16BIT_2CH(_frm) \
    { \
        .samp_rate = AUD_SAMPRATE_48000, \
        .samp_bits = AUD_BITS_16, \
        .samp_size = 2, \
        .chan_num  = AUD_CHANNEL_NUM_2, \
        .chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1, \
        .frm_num   = _frm, \
    }

#define INIT_CODEC_STREAM_NULL() \
    { \
        .samp_rate = AUD_SAMPRATE_NULL, \
        .samp_bits = AUD_BITS_NULL, \
        .samp_size = 0, \
        .chan_num  = AUD_CHANNEL_NUM_NULL, \
        .chan_map  = AUD_CHANNEL_MAP_CH0, \
        .frm_num   = 0, \
    }


extern struct i2s_aud_codec_sync_ops_t codec_sync_ops_classic;
extern struct i2s_aud_codec_sync_ops_t codec_sync_ops_high_quality;

static struct i2s_aud_codec_sync_ops_t *codec_sync_ops_list[] = {
    &codec_sync_ops_classic,
    &codec_sync_ops_high_quality,
};

struct i2s_aud_codec_sync_ops_t *audio_codec_sync_ops_get(
    enum AUD_CODEC_SYNC_OPS_ID id)
{
    int i;
    struct i2s_aud_codec_sync_ops_t **l = codec_sync_ops_list;

    for (i = 0; i < ARRAY_SIZE(codec_sync_ops_list); i++, l++) {
        struct i2s_aud_codec_sync_ops_t *p = *l;
        if (id == p->id) {
            AUDLOG("%s: find ops(%x) name: %s, id=%d", __func__,
                (int)p, p->name, p->id);
            return p;
        }
    }
    AUDLOG("%s: not find ops with id=%d", __func__, id);
    return NULL;
}

uint32_t i2s_audio_calc_buf_size(enum AUD_SAMPRATE_T sr, uint32_t samp_size,
    enum AUD_CHANNEL_NUM_T chnum, uint32_t frm_num)
{
    uint32_t len = sr/1000 * chnum * samp_size * frm_num;
    return len;
}

#ifdef I2S_AUDIO_DYN_CFG
static struct i2s_aud_dyn_cfg_t i2s_aud_dyn_cfg_list[] = {
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_UP_RECORD),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(10),
        .codec_stream = INIT_CODEC_STREAM_48K_32BIT_3CH(4),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_DN_PLAY),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(20),
        .codec_stream = INIT_CODEC_STREAM_48K_32BIT_2CH(8),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_UP_CALL),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(10),
        .codec_stream = INIT_CODEC_STREAM_48K_32BIT_3CH(4),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_DN_CALL),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(20),
        .codec_stream = INIT_CODEC_STREAM_48K_32BIT_2CH(8),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_UP_ANC),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(10),
        .codec_stream = INIT_CODEC_STREAM_48K_32BIT_3CH(4),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_DN_ANC),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(20),
        .codec_stream = INIT_CODEC_STREAM_48K_32BIT_2CH(8),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_LOOP_ADC),
        .i2s_stream = INIT_I2S_STREAM_NULL(),
        .codec_stream = INIT_CODEC_STREAM_48K_16BIT_2CH(10),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_LOOP_DAC),
        .i2s_stream = INIT_I2S_STREAM_NULL(),
        .codec_stream = INIT_CODEC_STREAM_48K_16BIT_2CH(4),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_LOOP_TX),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(4),
        .codec_stream = INIT_CODEC_STREAM_NULL(),
    },
    {
        _INIT_I2S_AUD_STREAM_ID(I2S_AS_LOOP_RX),
        .i2s_stream = INIT_I2S_STREAM_48K_32BIT_4CH(10),
        .codec_stream = INIT_CODEC_STREAM_NULL(),
    },
};

bool i2s_audio_get_dyn_cfg(enum I2S_AUD_STREAM_ID id,
    struct i2s_aud_stream_cfg_t *i2s_cfg, struct i2s_aud_stream_cfg_t *codec_cfg)
{
    struct i2s_aud_dyn_cfg_t *l = i2s_aud_dyn_cfg_list;
    int i,n = ARRAY_SIZE(i2s_aud_dyn_cfg_list);
    bool success = false;

    AUDLOG("%s: start, id=0x%x", __func__, id);
    for (i = 0; i < n; i++, l++) {
        if (l->id == id) {
            if (i2s_cfg) {
                *i2s_cfg = l->i2s_stream;
                i2s_cfg->buf_size = i2s_audio_calc_buf_size(
                    i2s_cfg->samp_rate,
                    i2s_cfg->samp_size,
                    i2s_cfg->chan_num,
                    i2s_cfg->frm_num);
            }
            if (codec_cfg) {
                *codec_cfg = l->codec_stream;
                codec_cfg->buf_size = i2s_audio_calc_buf_size(
                    codec_cfg->samp_rate,
                    codec_cfg->samp_size,
                    codec_cfg->chan_num,
                    codec_cfg->frm_num);
            }
            success = true;
            AUDLOG("%s: find stream id[%s][%d] cfg", __func__, l->name, l->id);
            break;
        }
    }
    ASSERT(success, "%s: not find stream id 0x%x cfg", __func__, id);
    return success;
}
#endif

