#ifndef __I2S_HOST_H__
#define __I2S_HOST_H__

#ifdef __cplusplus
extern "C" {
#endif

enum I2S_HOST_STREAM_T {
    I2S_HOST_PLAY_STREAM    = 0,
    I2S_HOST_RECORD_STREAM  = 1,
    I2S_HOST_CALL_STREAM    = 2,

    I2S_HOST_STREAM_QTY
};

struct I2S_HOST_STREAM_CFG_T {
    uint32_t sample_rate; //16,32,48,96,192,384
    uint32_t channel_map; //
    uint8_t  channel_num; //
    uint8_t  bits;        //16, 24, 32
};

typedef uint32_t (*I2S_AUD_STREAM_HANDLER_T)(uint8_t *buf, uint32_t len);

int i2s_host_open(void);

int i2s_host_close(void);

void i2s_host_thread(void const *argument);

int i2s_host_stream_open(enum I2S_HOST_STREAM_T stream, struct I2S_HOST_STREAM_CFG_T *cfg);

int i2s_host_stream_close(enum I2S_HOST_STREAM_T stream);

int i2s_host_stream_start(enum I2S_HOST_STREAM_T stream);

int i2s_host_stream_stop(enum I2S_HOST_STREAM_T stream);

int i2s_host_stream_setup_data_handler(enum I2S_HOST_STREAM_T stream, I2S_AUD_STREAM_HANDLER_T hdlr);

int i2s_host_call_stream_setup_data_handler(I2S_AUD_STREAM_HANDLER_T rx_hdlr,
    I2S_AUD_STREAM_HANDLER_T tx_hdlr);

void i2s_host_test(void);

#ifdef __cplusplus
}
#endif

#endif
