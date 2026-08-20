#ifndef __I2S_AUDIO_H__
#define __I2S_AUDIO_H__
#include "i2s_config.h"
#include "i2s_sync.h"

enum AUD_SYNC_DATA_T {
    AUD_SYNC_DATA_I2S         = (1 << 0),
    AUD_SYNC_DATA_CODEC       = (1 << 1),
    AUD_SYNC_DATA_ALL         = (AUD_SYNC_DATA_I2S | AUD_SYNC_DATA_CODEC),
};

enum I2S_AUD_STREAM_ID {
    I2S_AS_UP_RECORD = (1<<0),
    I2S_AS_UP_CALL   = (1<<1),
    I2S_AS_UP_ANC    = (1<<2),
    I2S_AS_DN_PLAY   = (1<<3),
    I2S_AS_DN_CALL   = (1<<4),
    I2S_AS_DN_ANC    = (1<<5),
    I2S_AS_LOOP_ADC  = (1<<6),
    I2S_AS_LOOP_DAC  = (1<<7),
    I2S_AS_LOOP_RX   = (1<<8),
    I2S_AS_LOOP_TX   = (1<<9),
};

#define IS_AUD_DNSTREAM(id) ((id)&(I2S_AS_DN_PLAY \
    |I2S_AS_DN_CALL \
    |I2S_AS_DN_ANC \
    ))

#define IS_AUD_UPSTREAM(id) ((id)&(I2S_AS_UP_RECORD \
    |I2S_AS_UP_CALL \
    |I2S_AS_UP_ANC \
    ))

#define IS_AUD_ADDA_LOOP_STREAM(id) ((id)&(I2S_AS_LOOP_ADC|I2S_AS_LOOP_DAC))
#define IS_AUD_RXTX_LOOP_STREAM(id) ((id)&(I2S_AS_LOOP_RX|I2S_AS_LOOP_TX))

struct i2s_audio_state_t {
    uint32_t init    : 1;
    uint32_t on      : 1;
    uint32_t run     : 1;
    uint32_t sstart_recv : 1;
    uint32_t sstart_send : 1;
    uint32_t sstart_cap  : 1;
    uint32_t sstart_play : 1;
    uint32_t rsvd    : 25;
};

struct i2s_audio_debug_t {
    uint32_t heartbeat;
    uint32_t recv_count;
    uint32_t send_count;
    uint32_t capt_count;
    uint32_t play_count;
    uint32_t magic_addr;
};

#define I2S_AUDIO_MAGIC_ADDR (0x20000000)

#define I2S_AUDIO_DEBUG_INIT(c) \
    c->debug.heartbeat  = 0; \
    c->debug.recv_count = 0; \
    c->debug.send_count = 0; \
    c->debug.capt_count = 0; \
    c->debug.play_count = 0; \
    c->debug.magic_addr = I2S_AUDIO_MAGIC_ADDR;

#define I2S_AUDIO_HEARTBEAT_INC(c) (c->debug.heartbeat += 1)
#define I2S_AUDIO_HEARTBEAT_CLR(c) (c->debug.heartbeat = 0)
#define I2S_AUDIO_RECVCNT_INC(c) (c->debug.recv_count += 1)
#define I2S_AUDIO_SENDCNT_INC(c) (c->debug.send_count += 1)
#define I2S_AUDIO_CAPTCNT_INC(c) (c->debug.capt_count += 1)
#define I2S_AUDIO_PLAYCNT_INC(c) (c->debug.play_count += 1)

struct i2s_aud_stream_info_t {
    struct i2s_audio_state_t state;
    struct i2s_audio_debug_t debug;
    struct i2s_aud_stream_cfg_t i2s_recv;
    struct i2s_aud_stream_cfg_t i2s_send;
    struct i2s_aud_stream_cfg_t codec_play;
    struct i2s_aud_stream_cfg_t codec_cap;
    struct i2s_aud_codec_sync_ops_t *ops;
};

struct i2s_aud_dyn_cfg_t {
    const char *name;
    enum I2S_AUD_STREAM_ID id;
    struct i2s_aud_stream_cfg_t i2s_stream;
    struct i2s_aud_stream_cfg_t codec_stream;
};

enum AUD_RS_CHECK_STREAM_ID {
    AUD_RS_CHECK_CODEC_CAP,
    AUD_RS_CHECK_CODEC_PLAY,
    AUD_RS_CHECK_TDM_RECV,
    AUD_RS_CHECK_TDM_SEND,
};

enum AUD_RS_CHECK_ID {
    AUD_RS_CHECK_UPLINK,
    AUD_RS_CHECK_DNLINK,
};

struct aud_restart_state {
    uint32_t restart   :1;
    uint32_t pending   :1;
    uint32_t uplink_en :1;
    uint32_t dnlink_en :1;
    uint32_t cause     :4;
    uint32_t rsvd      :24;
};

struct aud_eng_rs_ctrl {
    uint32_t tdm_recv_count;
    uint32_t tdm_send_count;
    uint32_t codec_cap_count;
    uint32_t codec_play_count;
    uint32_t uplink_err_thresh;
    uint32_t dnlink_err_thresh;
    uint32_t uplink_frm_ratio;
    uint32_t dnlink_frm_ratio;
    uint32_t uplink_min_count;
    uint32_t dnlink_min_count;
    uint32_t uplink_max_count;
    uint32_t dnlink_max_count;
    uint32_t restart_times;
    struct aud_restart_state state;
};

enum AUD_CMD_T {
    AUD_CMD_START_PLAY = 0,
    AUD_CMD_STOP_PLAY,
    AUD_CMD_START_CAPTURE,
    AUD_CMD_STOP_CAPTURE,
    AUD_CMD_START_CALL,
    AUD_CMD_STOP_CALL,
    AUD_CMD_SET_VOLUME,
    AUD_CMD_SET_CAP_VOLUME,
    AUD_CMD_MUTE_CTRL,
    AUD_CMD_CAP_MUTE_CTRL,
    AUD_CMD_SET_RECV_RATE,
    AUD_CMD_SET_SEND_RATE,
    AUD_CMD_RESET_CODEC,
    AUD_CMD_NOISE_GATING,
    AUD_CMD_NOISE_REDUCTION,
    AUD_CMD_TUNE_RATE,
    AUD_CMD_PERF_TEST_POWER,
    AUD_CMD_PA_ON_OFF,
    AUD_CMD_ADC_PERF_TEST_POWER,
    AUD_CMD_SWITCH_STREAM_TYPE,
    AUD_CMD_ADDA_LOOP_ON,
    AUD_CMD_ADDA_LOOP_OFF,
    AUD_CMD_ITF_TEST_ON,
    AUD_CMD_ITF_TEST_OFF,
};

typedef void (*I2S_AUDIO_ENQUEUE_CMD_CALLBACK)(uint32_t data);

void i2s_audio_setup_enqueue_cmd_callback(I2S_AUDIO_ENQUEUE_CMD_CALLBACK cb);
void i2s_audio_cmd_enqueue_arg(enum AUD_CMD_T cmd, uint8_t seq, uint8_t arg);
void i2s_audio_cmd_enqueue(enum AUD_CMD_T cmd);

int i2s_audio_init(bool init);
int i2s_audio_stream_on(enum I2S_AUD_STREAM_ID id, bool on);

int i2s_audio_on(bool on);
void i2s_audio_run(void);

bool i2s_codec_dac_24bit_mode(void);
bool i2s_codec_adc_24bit_mode(void);

bool i2s_audio_get_dyn_cfg(enum I2S_AUD_STREAM_ID id,
    struct i2s_aud_stream_cfg_t *i2s_cfg, struct i2s_aud_stream_cfg_t *codec_cfg);

enum AUD_STREAM_HANDLER_PRIORITY_T {
    AUD_STREAM_PRIO_0, //lowest
    AUD_STREAM_PRIO_1, //lower
    AUD_STREAM_PRIO_2, //normal
    AUD_STREAM_PRIO_3, //higher
    AUD_STREAM_PRIO_4, //highest
};

typedef uint32_t (*i2s_aud_stream_data_handler_t)(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len, void *priv);

struct i2s_aud_stream_handler_t {
    bool active;
    enum AUD_STREAM_DATA_T type;
    enum AUD_STREAM_HANDLER_PRIORITY_T priority;
    void *priv;
    i2s_aud_stream_data_handler_t handler;
};



#define I2S_AUD_STREAM_HANDLER_NUM 16
int i2s_audio_register_stream_handler(struct i2s_aud_stream_handler_t *h);
int i2s_audio_deregister_stream_handler(struct i2s_aud_stream_handler_t *h);
int i2s_audio_deregister_stream_handler_by_id(int id);
void i2s_audio_enable_stream_handler(int id);
void i2s_audio_disable_stream_handler(int id);

#endif /* __I2S_AUDIO_H__ */
