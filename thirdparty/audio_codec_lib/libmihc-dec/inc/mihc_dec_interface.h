#ifndef MIHC_DECODER_INTERFACE_H
#define MIHC_DECODER_INTERFACE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MIHC_DEC_MALLOC_SIZE_MC 165000
#define MIHC_DEC_MALLOC_SIZE_2C 80000 // 67000
#define MIHC_DEC_OUT_INT32      32
#define MIHC_DEC_OUT_UINT8      8
#define MIHC_DEC_OUT_ONLY_L     0
#define MIHC_DEC_OUT_ONLY_R     1
#define MIHC_DEC_OUT_FULL       2

// typedef enum
// {
//     AUDIO_CHANNEL_MONO                = 0x1u,     //00000000000000000001 OUT_FRONT_LEFT
//     AUDIO_CHANNEL_STEREO              = 0x3u,     //00000000000000000011 OUT_FRONT_LEFT | OUT_FRONT_RIGHT
//     AUDIO_CHANNEL_OUT_5POINT1         = 0x3Fu,    //00000000000000111111 OUT_FRONT_LEFT | OUT_FRONT_RIGHT | OUT_FRONT_CENTER | OUT_LOW_FREQUENCY | OUT_BACK_LEFT | OUT_BACK_RIGHT
//     AUDIO_CHANNEL_OUT_5POINT1POINT2   = 0xC003Fu, //11000000000000111111 OUT_5POINT1 | OUT_TOP_SIDE_LEFT | OUT_TOP_SIDE_RIGHT
//     AUDIO_CHANNEL_OUT_5POINT1POINT4   = 0x2D03Fu, //00101101000000111111 OUT_5POINT1 | OUT_TOP_FRONT_LEFT | OUT_TOP_FRONT_RIGHT | OUT_TOP_BACK_LEFT | OUT_TOP_BACK_RIGHT
//     AUDIO_CHANNEL_OUT_7POINT1         = 0x63Fu,   //00000000011000111111 OUT_FRONT_LEFT | OUT_FRONT_RIGHT | OUT_FRONT_CENTER | OUT_LOW_FREQUENCY | OUT_BACK_LEFT | OUT_BACK_RIGHT | OUT_SIDE_LEFT | OUT_SIDE_RIGHT
//     AUDIO_CHANNEL_OUT_7POINT1POINT2   = 0xC063Fu, //11000000011000111111 OUT_7POINT1 | OUT_TOP_SIDE_LEFT | OUT_TOP_SIDE_RIGHT
//     AUDIO_CHANNEL_OUT_7POINT1POINT4   = 0x2D63Fu, //00101101011000111111 OUT_7POINT1 | OUT_TOP_FRONT_LEFT | OUT_TOP_FRONT_RIGHT | OUT_TOP_BACK_LEFT | OUT_TOP_BACK_RIGHT
// } channel_mask_t;

#define CHANNEL_OUT_FRONT_LEFT      0x4
#define CHANNEL_OUT_FRONT_RIGHT     0x8
#define CHANNEL_OUT_FRONT_CENTER    0x10
#define CHANNEL_OUT_LOW_FREQUENCY   0x20
#define CHANNEL_OUT_BACK_LEFT       0x40
#define CHANNEL_OUT_BACK_RIGHT      0x80
#define CHANNEL_OUT_SIDE_LEFT       0x800
#define CHANNEL_OUT_SIDE_RIGHT      0x1000
#define CHANNEL_OUT_TOP_SIDE_LEFT   0x100000
#define CHANNEL_OUT_TOP_SIDE_RIGHT  0x200000
#define CHANNEL_OUT_TOP_FRONT_LEFT  0x4000
#define CHANNEL_OUT_TOP_FRONT_RIGHT 0x10000
#define CHANNEL_OUT_TOP_BACK_LEFT   0x20000
#define CHANNEL_OUT_TOP_BACK_RIGHT  0x80000
typedef enum
{
    CHANNEL_OUT_MONO             = CHANNEL_OUT_FRONT_LEFT,
    CHANNEL_OUT_STEREO           = (CHANNEL_OUT_FRONT_LEFT | CHANNEL_OUT_FRONT_RIGHT),
    CHANNEL_OUT_5POINT1          = (CHANNEL_OUT_FRONT_LEFT | CHANNEL_OUT_FRONT_RIGHT | CHANNEL_OUT_FRONT_CENTER | CHANNEL_OUT_LOW_FREQUENCY | CHANNEL_OUT_BACK_LEFT | CHANNEL_OUT_BACK_RIGHT),
    CHANNEL_OUT_5POINT1POINT2    = (CHANNEL_OUT_5POINT1 | CHANNEL_OUT_TOP_SIDE_LEFT | CHANNEL_OUT_TOP_SIDE_RIGHT),
    CHANNEL_OUT_5POINT1POINT4    = (CHANNEL_OUT_5POINT1 | CHANNEL_OUT_TOP_FRONT_LEFT | CHANNEL_OUT_TOP_FRONT_RIGHT | CHANNEL_OUT_TOP_BACK_LEFT | CHANNEL_OUT_TOP_BACK_RIGHT),
    CHANNEL_OUT_7POINT1_SURROUND = (CHANNEL_OUT_FRONT_LEFT | CHANNEL_OUT_FRONT_CENTER | CHANNEL_OUT_FRONT_RIGHT | CHANNEL_OUT_SIDE_LEFT | CHANNEL_OUT_SIDE_RIGHT | CHANNEL_OUT_BACK_LEFT | CHANNEL_OUT_BACK_RIGHT | CHANNEL_OUT_LOW_FREQUENCY),
    CHANNEL_OUT_7POINT1POINT2    = (CHANNEL_OUT_7POINT1_SURROUND | CHANNEL_OUT_TOP_SIDE_LEFT | CHANNEL_OUT_TOP_SIDE_RIGHT),
    CHANNEL_OUT_7POINT1POINT4    = (CHANNEL_OUT_7POINT1_SURROUND | CHANNEL_OUT_TOP_FRONT_LEFT | CHANNEL_OUT_TOP_FRONT_RIGHT | CHANNEL_OUT_TOP_BACK_LEFT | CHANNEL_OUT_TOP_BACK_RIGHT),
} channel_mask_t;
typedef struct {
    int32_t *output_data_itl_int32; // NOTE: mihc_dec_process参数设置为MIHC_DEC_OUT_INT32时，存放输出的buffer
    uint8_t *output_data_itl_uint8; // NOTE: mihc_dec_process参数设置为MIHC_DEC_OUT_UINT8时，存放输出的buffer
    uint32_t output_len;            // NOTE: 输出buffer长度，MIHC_DEC_OUT_INT32时，output_len = 总sample数；MIHC_DEC_OUT_UINT8时，output_len = pcm总byte数
    int32_t  dec_err;               // NOTE: 解码错误码，1表示解码错误，0表示解码正常

    uint32_t bits_per_sample;
    uint32_t sample_rate;
    uint32_t blocksize;

    channel_mask_t channel_type;    // NOTE: 音源格式，具体见channel_mask_t定义
    uint32_t       mainCh;          // NOTE: 平面主声道数。例如，5.1格式mainCh = 5, 7.1.2格式mainCh = 7
    uint32_t       totalCh;         // NOTE: 总声道数。例如，5.1格式totalCh = 6, 7.1.2格式totalCh = 8

    uint32_t  channels;             // NOTE: 外部无用
    int32_t   sc_adpt_lvl;          // NOTE: 外部无用
    int32_t   ch_adpt_lvl;          // NOTE: 外部无用
    int32_t   ch_adpt_type;         // NOTE: 外部无用
    int32_t  *output_data_L;        // NOTE: 外部无用
    int32_t  *output_data_R;        // NOTE: 外部无用
} MIHC_DEC_OUT;

typedef struct {
	uint32_t bits_per_sample;       // NOTE: 位深
	uint32_t sample_rate;           // NOTE: 采样率
	uint32_t blocksize;             // NOTE: 该数值为单个声道长度，total samples = blocksize * totalCh

    uint32_t MCspa_flag;
    uint32_t header_len;

    uint32_t LDspa_flag;            // NOTE: 低延迟头追元数据，开启标志，0表示关闭无低延迟头追元数据，1表示开启有低延迟头追元数据
    int32_t  LDspa_type;            // NOTE: 低延迟头追元数据，头追类型，用于区分杜比或米音
    int32_t  LDspa_rotation;        // NOTE: 低延迟头追元数据，角度信息
    uint32_t LDspa_data_len;        // NOTE: 暂时头追用不上

    channel_mask_t channel_type;    // NOTE: 音源格式，具体见channel_mask_t定义
    uint32_t       mainCh;          // NOTE: 平面主声道数。例如，5.1格式mainCh = 5, 7.1.2格式mainCh = 7
    uint32_t       totalCh;         // NOTE: 总声道数。例如，5.1格式totalCh = 6, 7.1.2格式totalCh = 8
    int            dec_ver;
} MIHC_DEC_INFO;

uint32_t mihc2_dec_get_malloc_size(int channel_num); 

int mihc1_dec_parse_header(uint8_t test_input[], MIHC_DEC_INFO *mihc_dec_info); // 用于1.0版本解码
int mihc2_dec_parse_header(uint8_t test_input[], MIHC_DEC_INFO *mihc_dec_info); // 用于2.0版本解码

void *mihc2_dec_init_and_set(void *mihc_mem_ptr, MIHC_DEC_INFO *mihc_dec_info, uint8_t mihc_dec_input[]);

int mihc1_get_stream_len(uint8_t test_input[]); // 用于1.0版本解码
int mihc2_get_stream_len(uint8_t test_input[]); // 用于2.0版本解码

MIHC_DEC_OUT *mihc_dec2_process(uint8_t mihc_dec_input[], int mihc_input_len, void *Decoder_in, MIHC_DEC_INFO *mihc_dec_info, int output_format, int channel_mode);
// channel_mode为降运算量新增参数
// MIHC_DEC_OUT_ONLY_L 仅输出左声道
// MIHC_DEC_OUT_ONLY_R 仅输出右声道
// MIHC_DEC_OUT_FULL   表示输出所有声道

#ifdef __cplusplus
}
#endif

#endif