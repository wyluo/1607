#ifndef MIHC_ENC_INTERFACE
#define MIHC_ENC_INTERFACE

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* set the delay mode of codec*/
#define MIHC_LOW_DELAY  	   1000
#define MIHC_NORMAL     	   1001
#define MIHC_ENC_MALLOC_SIZE   180000
#define MIHC_ENC_MTU_SIZE      480*(16/8)*12 + 50

/* channel_maskv1 */
// typedef enum
// {
//     AUDIO_CHANNEL_MONO                = 0x1u,     //00000000000000000001 OUT_FRONT_LEFT
//     AUDIO_CHANNEL_STEREO              = 0x3u,     //00000000000000000011 OUT_FRONT_LEFT | OUT_FRONT_RIGHT
//     AUDIO_CHANNEL_OUT_5POINT1         = 0x3Fu,    //00000000000000111111 OUT_FRONT_LEFT | OUT_FRONT_RIGHT | OUT_FRONT_CENTER | OUT_LOW_FREQUENCY | OUT_BACK_LEFT | OUT_BACK_RIGHT
//     // AUDIO_CHANNEL_OUT_5POINT1_SIDE    = 0x60Fu,   //00000000011000001111 OUT_FRONT_LEFT | OUT_FRONT_RIGHT | OUT_FRONT_CENTER | OUT_LOW_FREQUENCY | OUT_SIDE_LEFT | OUT_SIDE_RIGHT
//     AUDIO_CHANNEL_OUT_5POINT1POINT2   = 0xC003Fu, //11000000000000111111 OUT_5POINT1 | OUT_TOP_SIDE_LEFT | OUT_TOP_SIDE_RIGHT
//     AUDIO_CHANNEL_OUT_5POINT1POINT4   = 0x2D03Fu, //00101101000000111111 OUT_5POINT1 | OUT_TOP_FRONT_LEFT | OUT_TOP_FRONT_RIGHT | OUT_TOP_BACK_LEFT | OUT_TOP_BACK_RIGHT
//     // AUDIO_CHANNEL_OUT_6POINT1         = 0x13Fu,   //00000000000100111111 OUT_FRONT_LEFT | OUT_FRONT_RIGHT | OUT_FRONT_CENTER | OUT_LOW_FREQUENCY | OUT_BACK_LEFT | OUT_BACK_RIGHT | OUT_BACK_CENTER
//     AUDIO_CHANNEL_OUT_7POINT1         = 0x63Fu,   //00000000011000111111 OUT_FRONT_LEFT | OUT_FRONT_RIGHT | OUT_FRONT_CENTER | OUT_LOW_FREQUENCY | OUT_BACK_LEFT | OUT_BACK_RIGHT | OUT_SIDE_LEFT | OUT_SIDE_RIGHT
//     AUDIO_CHANNEL_OUT_7POINT1POINT2   = 0xC063Fu, //11000000011000111111 OUT_7POINT1 | OUT_TOP_SIDE_LEFT | OUT_TOP_SIDE_RIGHT
//     AUDIO_CHANNEL_OUT_7POINT1POINT4   = 0x2D63Fu, //00101101011000111111 OUT_7POINT1 | OUT_TOP_FRONT_LEFT | OUT_TOP_FRONT_RIGHT | OUT_TOP_BACK_LEFT | OUT_TOP_BACK_RIGHT
// } channel_mask_t;
/* -------------- */

/* channel_maskv2 */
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
/* -------------- */

typedef struct {
    uint8_t        *buffer_out;
    size_t          packt_bytes_out;  // 整个packet包含的字节数
    size_t          frame_bytes_out;  // 在外部frame_bytes_out无用
    uint32_t        packt_frame_num;  // packet包含多少帧
    uint32_t        encoded_samples;
    int             mihc_success;
} mihc_enc_out;

uint32_t mihc2_enc_get_malloc_size();

void *mihc2_enc_set_input_info(int sample_rate, int bits_per_sample, channel_mask_t channel_type, int input_samples, int bit_rate, int delay_mode, void *mihc_enc_mem_prt);

void *mihc2_enc_init(void *mihc_enc_input_in);

int32_t mihc2_enc_get_bitrate(uint32_t mihc_abr_table[], uint32_t *bit_rate, int new_mode); // 目前 new_mode = 1 ~ 7，根据lhdcv5_abr_mtk_algo_process函数逻辑获取

int32_t mihc2_enc_set_bitrate(void *mihc_enc_input_in, uint32_t bit_rate, int delay_mode, int mode);

int32_t mihc2_enc_set_mtu_size(void *mihc_enc_input_in, uint32_t mtu_size);

int32_t mihc2_enc_set_input_len(void *mihc_enc_input_in, uint32_t input_size);

int32_t mihc2_enc_set_ldspa(void *mihc_enc_input_in, uint32_t mihc2_ldspa_mode, uint8_t *mihc2_ldspa_data, uint32_t mihc2_ldspa_data_len);

void mihc2_enc_process(void *mihc_enc_in, void *mihc_enc_input_in, void *mihc_enc_output_in, void *pcm_enc);

#ifdef __cplusplus
}
#endif

#endif // MIHC_ENC_INTERFACE


