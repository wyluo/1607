#ifndef __I2S_CONFIG_H__
#define __I2S_CONFIG_H__
#include "hal_aud.h"
#include "hal_trace.h"
#include "hal_cmu.h"

#define I2S_AUDIO_SYS_FREQ HAL_CMU_FREQ_208M

// audio stream ID
#ifdef I2S_AUDIO_PROD_TEST
/* i2s audio for prodution line test */
#define AF_STREAM_ID_UPSTREAM AUD_STREAM_ID_1
#define AF_STREAM_ID_DNSTREAM AUD_STREAM_ID_2
#define AF_STREAM_ID_MCSTREAM AUD_STREAM_ID_3
#define I2S_AUDIO_16K
#define I2S_RECV_CHAN_NUM (AUD_CHANNEL_NUM_2)
#define I2S_SEND_CHAN_NUM (AUD_CHANNEL_NUM_2)
#define I2S_AUDIO_ADC_2CH
#else
#define AF_STREAM_ID_UPSTREAM AUD_STREAM_ID_0
#define AF_STREAM_ID_DNSTREAM AUD_STREAM_ID_1
#define AF_STREAM_ID_MCSTREAM AUD_STREAM_ID_2
#endif

// I2S recv/send sample rate
#if defined(I2S_AUDIO_192K)
#define I2S_RECV_SAMP_RATE    (192000)
#define I2S_SEND_SAMP_RATE    (192000)
#elif defined(I2S_AUDIO_96K)
#define I2S_RECV_SAMP_RATE    (96000)
#define I2S_SEND_SAMP_RATE    (96000)
#elif defined(I2S_AUDIO_48K)
#define I2S_RECV_SAMP_RATE    (48000)
#define I2S_SEND_SAMP_RATE    (48000)
#elif defined(I2S_AUDIO_32K)
#define I2S_RECV_SAMP_RATE    (32000)
#define I2S_SEND_SAMP_RATE    (32000)
#elif defined(I2S_AUDIO_16K)
#define I2S_RECV_SAMP_RATE    (16000)
#define I2S_SEND_SAMP_RATE    (16000)
#elif defined(I2S_AUDIO_8K)
#define I2S_RECV_SAMP_RATE    (8000)
#define I2S_SEND_SAMP_RATE    (8000)
#else
#define I2S_RECV_SAMP_RATE    (48000)
#define I2S_SEND_SAMP_RATE    (48000)
#endif

#define CODEC_CAP_SAMP_RATE   (I2S_SEND_SAMP_RATE)
#define CODEC_PLAY_SAMP_RATE  (I2S_RECV_SAMP_RATE)

// I2S recv, DAC playback sample bits
#if defined(I2S_AUDIO_DAC_32BIT)
#define I2S_RECV_SAMP_BITS    (32)
#define I2S_RECV_SAMP_SIZE    (4)
#define CODEC_PLAY_SAMP_BITS  (32)
#define CODEC_PLAY_SAMP_SIZE  (4)
#elif defined(I2S_AUDIO_DAC_24BIT)
#define I2S_RECV_SAMP_BITS    (32)
#define I2S_RECV_SAMP_SIZE    (4)
#define CODEC_PLAY_SAMP_BITS  (24)
#define CODEC_PLAY_SAMP_SIZE  (4)
#elif defined(I2S_AUDIO_DAC_16BIT)
#define I2S_RECV_SAMP_BITS    (16)
#define I2S_RECV_SAMP_SIZE    (2)
#define CODEC_PLAY_SAMP_BITS  (16)
#define CODEC_PLAY_SAMP_SIZE  (2)
#elif defined(I2S_AUDIO_DAC_8BIT)
#define I2S_RECV_SAMP_BITS    (8)
#define I2S_RECV_SAMP_SIZE    (1)
#define CODEC_PLAY_SAMP_BITS  (8)
#define CODEC_PLAY_SAMP_SIZE  (1)
#else
#define I2S_RECV_SAMP_BITS    (32)
#define I2S_RECV_SAMP_SIZE    (4)
#define CODEC_PLAY_SAMP_BITS  (I2S_RECV_SAMP_BITS)
#define CODEC_PLAY_SAMP_SIZE  (I2S_RECV_SAMP_SIZE)
#endif

// I2S send, ADC capture sample bits
#if defined(I2S_AUDIO_ADC_32BIT)
#define I2S_SEND_SAMP_BITS    (32)
#define I2S_SEND_SAMP_SIZE    (4)
#define CODEC_CAP_SAMP_BITS   (32)
#define CODEC_CAP_SAMP_SIZE   (4)
#elif defined(I2S_AUDIO_ADC_24BIT)
#define I2S_SEND_SAMP_BITS    (32)
#define I2S_SEND_SAMP_SIZE    (4)
#define CODEC_CAP_SAMP_BITS   (24)
#define CODEC_CAP_SAMP_SIZE   (4)
#elif defined(I2S_AUDIO_ADC_16BIT)
#define I2S_SEND_SAMP_BITS    (16)
#define I2S_SEND_SAMP_SIZE    (2)
#define CODEC_CAP_SAMP_BITS   (16)
#define CODEC_CAP_SAMP_SIZE   (2)
#elif defined(I2S_AUDIO_ADC_8BIT)
#define I2S_SEND_SAMP_BITS    (8)
#define I2S_SEND_SAMP_SIZE    (1)
#define CODEC_CAP_SAMP_BITS   (8)
#define CODEC_CAP_SAMP_SIZE   (1)
#else
#define I2S_SEND_SAMP_BITS    (32)
#define I2S_SEND_SAMP_SIZE    (4)
#define CODEC_CAP_SAMP_BITS   (I2S_SEND_SAMP_BITS)
#define CODEC_CAP_SAMP_SIZE   (I2S_SEND_SAMP_SIZE)
#endif

// I2S recv/send channel number
#if defined(I2S_AUDIO_8CH)
#define I2S_RECV_CHAN_NUM    (8)
#define I2S_SEND_CHAN_NUM    (8)
#elif defined(I2S_AUDIO_4CH)
#define I2S_RECV_CHAN_NUM    (4)
#define I2S_SEND_CHAN_NUM    (4)
#elif defined(I2S_AUDIO_2CH)
#define I2S_RECV_CHAN_NUM    (2)
#define I2S_SEND_CHAN_NUM    (2)
#else
#define I2S_RECV_CHAN_NUM    (4)
#define I2S_SEND_CHAN_NUM    (4)
#endif

#ifdef I2S_AUDIO_I2S_DEVICE
#if (I2S_RECV_CHAN_NUM == 8) || (I2S_RECV_CHAN_NUM == 4)
#error "Invalid I2S_RECV_CHAN_NUM for I2S Device !"
#endif
#if (I2S_SEND_CHAN_NUM == 8) || (I2S_SEND_CHAN_NUM == 4)
#error "Invalid I2S_SEND_CHAN_NUM for I2S Device !"
#endif
#endif

#if (I2S_RECV_CHAN_NUM == 8) || (I2S_RECV_CHAN_NUM == 4)
#if (I2S_RECV_SAMP_RATE == 96000)
#error "Invalid I2S_RECV_CHAN_NUM for 96K sample rate !"
#elif (I2S_RECV_SAMP_RATE == 192000)
#error "Invalid I2S_RECV_CHAN_NUM for 192K sample rate !"
#endif
#endif

#if (I2S_SEND_CHAN_NUM == 8) || (I2S_SEND_CHAN_NUM == 4)
#if (I2S_SEND_SAMP_RATE == 96000)
#error "Invalid I2S_SEND_CHAN_NUM for 96K sample rate !"
#elif (I2S_SEND_SAMP_RATE == 192000)
#error "Invalid I2S_SEND_CHAN_NUM for 192K sample rate !"
#endif
#endif

// DAC playback channel number and channel map
#ifdef I2S_AUDIO_DAC_1CH
#define CODEC_PLAY_CHAN_NUM   (AUD_CHANNEL_NUM_1)
#define CODEC_PLAY_CHAN_MAP   (AUD_CHANNEL_MAP_CH0)
#else
#define CODEC_PLAY_CHAN_NUM   (AUD_CHANNEL_NUM_2)
#define CODEC_PLAY_CHAN_MAP   (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#endif

// ADC capture channel number and channel map
#if defined(I2S_AUDIO_ADC_4CH)
#define CODEC_CAP_CHAN_NUM   (4)
#define CODEC_CAP_CHAN_MAP   (AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1|AUD_CHANNEL_MAP_CH2|AUD_CHANNEL_MAP_CH3)
#elif defined(I2S_AUDIO_ADC_3CH)
#define CODEC_CAP_CHAN_NUM   (3)
#define CODEC_CAP_CHAN_MAP   (AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1|AUD_CHANNEL_MAP_CH2)
#elif defined(I2S_AUDIO_ADC_2CH)
#define CODEC_CAP_CHAN_NUM   (2)
#define CODEC_CAP_CHAN_MAP   (AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1)
#elif defined(I2S_AUDIO_ADC_2CH_ECMIC)
#define CODEC_CAP_CHAN_NUM   (2)
#define CODEC_CAP_CHAN_MAP   (AUD_CHANNEL_MAP_ECMIC_CH0|AUD_CHANNEL_MAP_ECMIC_CH1)
#elif defined(I2S_AUDIO_ADC_1CH)
#define CODEC_CAP_CHAN_NUM   (1)
#define CODEC_CAP_CHAN_MAP   (AUD_CHANNEL_MAP_CH0)
#else
#define CODEC_CAP_CHAN_NUM   (2)
#define CODEC_CAP_CHAN_MAP   (AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1)
#endif

#if (CODEC_CAP_CHAN_NUM == 4) || (CODEC_CAP_CHAN_NUM == 3)
#if (I2S_RECV_CHAN_NUM == 2) || (I2S_SEND_CHAN_NUM == 2)
#error "I2S recv/send chan num less than CODEC cap/play chan num !"
#endif
#endif

#define I2S_RECV_FRM_NUM     (20)
#define CODEC_PLAY_FRM_NUM   (10)

#define I2S_SEND_FRM_NUM     (16)
#define CODEC_CAP_FRM_NUM    (8)

#define SAMP_CNT_PER_MS(rate) ((rate+1000-1)/1000)

#define I2S_RECV_BUF_SIZE    (SAMP_CNT_PER_MS(I2S_RECV_SAMP_RATE)*I2S_RECV_SAMP_SIZE*I2S_RECV_CHAN_NUM*I2S_RECV_FRM_NUM)

#define I2S_SEND_BUF_SIZE    (SAMP_CNT_PER_MS(I2S_SEND_SAMP_RATE)*I2S_SEND_SAMP_SIZE*I2S_SEND_CHAN_NUM*I2S_SEND_FRM_NUM)

#define CODEC_PLAY_BUF_SIZE  (SAMP_CNT_PER_MS(CODEC_PLAY_SAMP_RATE)*CODEC_PLAY_SAMP_SIZE*CODEC_PLAY_CHAN_NUM*CODEC_PLAY_FRM_NUM)

#define CODEC_CAP_BUF_SIZE   (SAMP_CNT_PER_MS(CODEC_CAP_SAMP_RATE)*CODEC_CAP_SAMP_SIZE*CODEC_CAP_CHAN_NUM*CODEC_CAP_FRM_NUM)

#define CODEC_CAP_ADC_VOL    (1)

struct i2s_aud_stream_cfg_t {
    enum AUD_SAMPRATE_T    samp_rate;
    enum AUD_BITS_T        samp_bits;
    uint32_t               samp_size;
    enum AUD_CHANNEL_NUM_T chan_num;
    enum AUD_CHANNEL_MAP_T chan_map;
    uint8_t               *buf;
    uint32_t               buf_size;
    uint32_t               frm_num;
};

enum AUD_STREAM_DATA_T {
    AUD_STREAM_DATA_NONE,
    AUD_STREAM_DATA_I2S_RECV,
    AUD_STREAM_DATA_I2S_SEND,
    AUD_STREAM_DATA_CODEC_PLAY,
    AUD_STREAM_DATA_CODEC_CAP
};

#define AUDLOG(str, ...)  TRACE(1, str, ##__VA_ARGS__)

#endif

