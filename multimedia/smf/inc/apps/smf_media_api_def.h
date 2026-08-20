#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*config*/
typedef struct {
    uint32_t rate;
    uint16_t channel;
    uint16_t bits;
    uint8_t is_monopoly;
    uint32_t rev0:24;
}smf_audio_param_t;

typedef struct {
    uint16_t width;
    uint16_t height;
}smf_video_param_t;

typedef struct {
    void* addr;
    uint32_t size;
}smf_media_buffer_t;

typedef enum {
    SMF_MEDIA_DLL_TYPE_NULL = 0,
    SMF_MEDIA_DLL_ADDR,
    SMF_MEDIA_DLL_PATH,
    SMF_MEDIA_DLL_TYPE_MAX,
}SMF_MEDIA_DLL_TYPE;

typedef enum {
    SMF_MEDIA_DLLPOOL_NULL = 0,
    SMF_MEDIA_DLLPOOL_PSRAM,
    SMF_MEDIA_DLLPOOL_TCM,
    SMF_MEDIA_DLLPOOL_GBL,
    SMF_MEDIA_DLLPOOL_MAX,
}SMF_MEDIA_DLL_POOL;

typedef enum {
    SMF_MEDIA_DLL_ALGO_NULL = 0,
    SMF_MEDIA_NORMAL_ALGO,
    SMF_MEDIA_WAKEUP_ALGO,
    SMF_MEDIA_VAD_ALGO,
    SMF_MEDIA_DLL_ALGO_MAX,
}SMF_MEDIA_DLL_SETTING;

typedef struct{
    const char* dll_name[4];
    uint8_t dll_type[4];
    uint8_t dll_setting[4];
    uint8_t text_pool[4];
    uint8_t data_pool[4];
    union{
        uint32_t dll_addr;
        const char* dll_path;
    }dll_parameter[4];
    uint8_t cpu_id;
    uint32_t rev0:24;
}smf_media_dl_config_t;

typedef struct {
	union {
		struct {
            uint32_t bitrate;
			uint8_t aot;
			uint8_t layer;
			uint8_t package;
			uint8_t vbr;
		}aac;
		struct {
			uint8_t bitPool;
			uint8_t channelMode;
			uint8_t allocMethod;
			uint8_t numBlocks;
			uint8_t numSubBands;
			uint32_t rev0:24;
		}sbc;
        struct {
            uint32_t rev;
        }silk;
        struct {
            uint32_t frameDMs;
            uint32_t application;
            uint32_t bitrate;
            uint32_t lsb_depth;
            uint32_t complexity;
            uint32_t have_head;
        }opus;
        struct {
            uint32_t rev;
        }mp3;
	};
}smf_audio_enc_param_t;

typedef enum {
    SMF_AUDIO_OUTPUT_NULL = 0,
    SMF_AUDIO_OUTPUT_SPK  = 1 << 0,
    SMF_AUDIO_OUTPUT_A2DP = 1 << 1,
    SMF_AUDIO_OUTPUT_I2S  = 1 << 2,
    SMF_AUDIO_OUTPUT_MAX,
}SMF_AUDIO_OUTPUT_TYPE;

typedef enum{
    SMF_AUDIO_PROCESS_TYPE_NULL = 0,
    SMF_AUDIO_PROCESS_TYPE_SW   = 1 << 0,
    SMF_AUDIO_PROCESS_TYPE_HW   = 1 << 1,
    SMF_AUDIO_PROCESS_TYPE_MAX,
}SMF_AUDIO_PROCESS_ALGO_TYPE;

typedef struct {
    smf_audio_param_t params;
    uint8_t audio_process_algo_enable;
    uint8_t type;
    uint8_t third_algo_enable;
    uint8_t rev0;
    const char* path;
}smf_audio_output_speaker_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t kfifo;
    const char* codec;
    smf_audio_enc_param_t enc;
}smf_audio_output_a2dp_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t id;
    uint8_t master;
    uint8_t audio_process_algo_enable;
    uint8_t type;
    uint8_t pa_algo_enable;
    uint32_t pa_algo_keys;
    uint32_t pa_algo_data;
    uint32_t pa_algo_size;
    uint8_t third_algo_enable;
    uint32_t rev0:24;
    const char* path;
}smf_audio_output_i2s_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t id;
    uint8_t master;
    uint8_t slot_cycle;
    uint16_t fs_cycle;
}smf_audio_output_tdm_t;

typedef struct {
    uint8_t algo_enable;
    uint32_t rev0:24;
    const char* dyn_path;
    uint32_t keys;
    void* data;
    uint32_t size;
}smf_audio_output_extra_t;

typedef struct {
    uint8_t outputType;
    uint32_t rev0:24;
    smf_audio_output_extra_t outputExtra;
    smf_audio_output_speaker_t outputSpk;
    smf_audio_output_a2dp_t outputA2dp;
    smf_audio_output_i2s_t outputI2s;
}smf_audio_output_config_t;

typedef struct {
    uint32_t rate;
    uint16_t channel;
    uint16_t bits;
    uint16_t dms;
    uint16_t rev0;
}smf_audio_mix_config_t;

typedef enum {
    SMF_CPU_NULL   = 0,
	SMF_CPU_HIFI4  = 0x04,
	SMF_CPU_M33_C0 = 0x06,
    SMF_CPU_MAX,
}SMF_CPU_ID;

typedef enum {
    SMF_AUDIO_INPUT = 0,
    SMF_AUDIO_INPUT_MIC  = 1 << 0,//"mic"
    SMF_AUDIO_INPUT_I2S  = 1 << 1,
    SMF_AUDIO_INPUT_TDM  = 1 << 2,//"tdm"
    SMF_AUDIO_INPUT_SPK  = 1 << 3,//spk echo
    SMF_AUDIO_INPUT_MAX,
}SMF_AUDIO_INPUT_TYPE;

typedef struct {
    uint8_t algo_enable;
    uint32_t rev0:24;
    const char* dyn_path;
    uint32_t keys;
    void* data;
    uint32_t size;
}smf_audio_input_extra_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t mic_channel_map;
    uint32_t frame_ms;
    uint8_t tvol;
    uint32_t rev0:24;
}smf_audio_input_mic_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t id;
    uint8_t master;
    uint32_t rev0:24;
    uint32_t frame_ms;
}smf_audio_input_i2s_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t id;
    uint8_t master;
    uint8_t slot_cycle;
    uint16_t fs_cycle;
    uint32_t frame_ms;
}smf_audio_input_tdm_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t frame_ms;
}smf_audio_input_spk_t;

typedef struct {
    uint8_t inputType;
    uint32_t rev0:24;
    smf_audio_input_extra_t inputExtra;
    smf_audio_input_mic_t   inputMic;
    smf_audio_input_i2s_t   inputI2s;
    smf_audio_input_tdm_t   inputTdm;
    smf_audio_input_spk_t   inputSpk;
}smf_audio_input_config_t;

typedef enum {
    SMF_AUDIO_ALGO_NULL = 0,
    SMF_AUDIO_ALGO_MIC,
    SMF_AUDIO_ALGO_SPK,
    SMF_AUDIO_ALGO_I2S_IN,
    SMF_AUDIO_ALGO_I2S_OUT,
    SMF_AUDIO_ALGO_BTSCO_CAPTURE,
    SMF_AUDIO_ALGO_SDMA,
    SMF_AUDIO_ALGO_A2DP,
    SMF_AUDIO_NORMAL_ALGO_MIC,
    SMF_AUDIO_ALGO_MAX,
}SMF_AUDIO_ALGO_TYPE;

typedef struct {
    uint8_t type;
    uint32_t rev0:24;
    uint32_t keys;
    void* data;
    uint32_t data_len;
}smf_audio_algo_set_param_t, smf_audio_algo_get_param_t;

/*player*/

typedef enum {
    SMF_AUDIO_PLAYER_STATUS_NULL = 0,
    SMF_AUDIO_PLAYER_STATUS_START,
    SMF_AUDIO_PLAYER_STATUS_PAUSE,
    SMF_AUDIO_PLAYER_STATUS_RESUME,
    SMF_AUDIO_PLAYER_STATUS_EOS,
    SMF_AUDIO_PLAYER_STATUS_STOP,
    SMF_AUDIO_PLAYER_STATUS_MAX,
}SMF_AUDIO_PLAYER_STATUS;

typedef enum {
    SMF_AUDIO_PLAYER_TYPE_NULL = 0,
    SMF_AUDIO_PLAYER_FILE,
    SMF_AUDIO_PLAYER_A2DP,
    SMF_AUDIO_PLAYER_STREAM,
    SMF_AUDIO_PLAYER_I2S,
    SMF_AUDIO_PLAYER_TYPE_MAX,
}SMF_AUDIO_PLAYER_TYPE;

typedef struct {
    smf_media_buffer_t artist;
    smf_media_buffer_t title;
    smf_media_buffer_t album;
    uint32_t total_pos;
}smf_audio_player_meta_info_t;

typedef struct {
    uint32_t keys;
    uint32_t vals;
}smf_audio_several_tones_t;

typedef struct {
    const char* codec;
    uint32_t kfifo;
    uint8_t weaken_others_vol_scale;
    uint8_t set_volume;
    uint16_t volume;
    smf_audio_output_extra_t outputExtra;
}smf_audio_player_a2dpsink_t;

typedef void (*SmfAudioPlayerCallback) (uint64_t id, SMF_AUDIO_PLAYER_STATUS cmd_id, void* priv);

typedef struct {
    const char* filename;
    uint32_t startpos;
    uint32_t rate;
    uint16_t channel;
    uint16_t bits;
    SmfAudioPlayerCallback callback;
    smf_audio_several_tones_t *tones;
    uint8_t weaken_others_vol_scale;
    uint8_t set_volume;
    uint16_t volume;
    void* priv;
}smf_audio_player_file_t;

typedef void (*SmfAudioStreamPlayerCallback)(void* data, uint32_t *size, uint32_t max_size, uint8_t *eos);

typedef struct {
    const char* codec;
    uint32_t rate;
    uint16_t channel;
    uint16_t bits;
    SmfAudioStreamPlayerCallback stream_callback;
    SmfAudioPlayerCallback status_callback;
    uint8_t weaken_others_vol_scale;
    uint8_t set_volume;
    uint16_t volume;
    void* priv;
}smf_audio_player_stream_t;

typedef struct{
    uint32_t id;
    uint32_t rate;
    uint16_t channel;
    uint16_t bits;
    uint8_t master;
    uint8_t set_volume;
    uint16_t volume;
    uint8_t weaken_others_vol_scale;
    uint32_t rev0:24;
}smf_audio_player_i2s_t;

typedef enum {
    SMF_AUDIO_DEVICE_INTCODEC_RX = 0,
    SMF_AUDIO_DEVICE_INTCODEC_TX,
    SMF_AUDIO_DEVICE_INTCODEC_RX2,
    SMF_AUDIO_DEVICE_INTCODEC_TX2,
    SMF_AUDIO_DEVICE_INTCODEC_RX3,
    SMF_AUDIO_DEVICE_INTCODEC_TX3,
	SMF_AUDIO_DEVICE_BTPCM_RX,
	SMF_AUDIO_DEVICE_BTPCM_TX,
    SMF_AUDIO_DEVICE_I2S0_RX,
    SMF_AUDIO_DEVICE_I2S0_TX,
    SMF_AUDIO_DEVICE_I2S1_RX,
    SMF_AUDIO_DEVICE_I2S1_TX,
	SMF_AUDIO_DEVICE_TDM_I2S0_RX,
	SMF_AUDIO_DEVICE_TDM_I2S0_TX,
	SMF_AUDIO_DEVICE_TDM_I2S1_RX,
	SMF_AUDIO_DEVICE_TDM_I2S1_TX,
	SMF_AUDIO_DEVICE_MAX,
}SMF_AUDIO_DEVICE_TYPE;

typedef enum{
    SMF_AUDIO_DEVICE_STATUS_STOP = 0,
    SMF_AUDIO_DEVICE_STATUS_START,
    SMF_AUDIO_DEVICE_STATUS_MAX,
}SMF_AUDIO_DEVICE_STATUS;

typedef void (*SmfAudioDeviceCallback)(SMF_AUDIO_DEVICE_STATUS status, SMF_AUDIO_DEVICE_TYPE type);

/*recoder*/
typedef void (*SmfAudioRecordCallback) (uint64_t id, void* frame, void* priv); //smf_frame_t

typedef enum {
    SMF_AUDIO_RECORDER_TYPE_NULL = 0,
    SMF_AUDIO_RECORDER_FILE,
    SMF_AUDIO_RECORDER_FUNC,
    SMF_AUDIO_RECORDER_I2S,
    SMF_AUDIO_RECORDER_KFIFO,
    SMF_AUDIO_RECORDER_TYPE_MAX,
}SMF_AUDIO_RECORDER_TYPE;

typedef struct {
    smf_audio_param_t params;
    smf_audio_enc_param_t enc;
    const char* codec;
    const char* filename;
}smf_audio_recorder_file_t;

typedef struct {
    smf_audio_param_t params;
    const char* codec;
    smf_audio_enc_param_t enc;
    SmfAudioRecordCallback callback;
    uint32_t fsize;
    void* priv;
    uint8_t playback_channel_enable;
    uint32_t rev0:24;
}smf_audio_recorder_func_t;

typedef struct {
    smf_audio_param_t params;
    uint32_t id;
    uint8_t master;
    uint32_t rev0:24;
}smf_audio_recorder_i2s_t;

typedef struct {
    smf_audio_param_t params;
    const char* codec;
    smf_audio_enc_param_t enc;
    uint32_t kfifo;
    char addr[6];
}smf_audio_recorder_kfifo_t;

/*hook*/
typedef void (*SmfMediaHookCallback)(uint32_t id, void* buffer, int size);

typedef enum SMF_HOOK_POINTER {
    SMF_HOOK_POINTER_SPK_I = 0,
    SMF_HOOK_POINTER_MIX_O,
    SMF_HOOK_POINTER_ALGO_EQ_I,
    SMF_HOOK_POINTER_ALGO_EQ_O,
    SMF_HOOK_POINTER_ALGO_PA_IOR,
    SMF_HOOK_POINTER_ALGO_SCO_DOWN_I,
    SMF_HOOK_POINTER_ALGO_SCO_DOWN_O,
    SMF_HOOK_POINTER_ALGO_SCO_UNUSED,
    SMF_HOOK_POINTER_MIC_O,
    SMF_HOOK_POINTER_ALGO_DMA_IO,
    SMF_HOOK_POINTER_ALGO_SDMA_IEO,
    SMF_HOOK_POINTER_ALGO_SCO_UP_I,
    SMF_HOOK_POINTER_ALGO_SCO_UP_O,
    SMF_HOOK_POINTER_ALGO_A2DP_DOWN_IO,
    SMF_HOOK_POINTER_ALGO_SPK_DOWN_IO,
    SMF_HOOK_POINTER_A2DP0_I,
    SMF_HOOK_POINTER_A2DP0_O,
    SMF_HOOK_POINTER_A2DP1_I,
    SMF_HOOK_POINTER_A2DP1_O,
    SMF_HOOK_POINTER_ALGO_VAD_I = 32,
    SMF_HOOK_POINTER_MAX,
}SMF_HOOK_POINTER;

/*wakeup*/
typedef void (*SmfAudioWakeupCallback)(uint32_t res, void* data, uint32_t size);

typedef void (*SmfAudioSencExtCallback)(void* data, uint32_t size);
typedef struct {
    uint32_t rate;
    uint16_t channel;
    uint16_t bits;
    uint32_t keys;
    void* data;
    uint32_t size;
}smf_audio_algo_wakeup_t;

/*vad*/
typedef void (*SmfAudioVadCallback)(int res, void* data, int size);

typedef enum {
    SMF_SOURCE_TYPE_NULL = 0,
    SMF_DUMMY_SOURCE,
    SMF_MIC_SOURCE,
    SMF_DATA_SOURCE,
    SMF_SOURCE_TYPE_MAX,
}SMF_VAD_SOURCE_TYPE;

typedef struct {
    uint8_t type;
    uint32_t rev0:24;
    smf_audio_input_extra_t inputExtra;
    smf_audio_param_t params;
    uint32_t channel_map;
    uint32_t frame_ms;
    void *history;
}smf_audio_algo_vad_t;

/*video*/

typedef enum {
    SMF_VIDEO_SOURCE_TYPE_NULL  = 0,
    SMF_VIDEO_SOURCE_BLE        = 1,
    SMF_VIDEO_SOURCE_LOCAL      = 2,
    SMF_VIDEO_SOURCE_USB        = 3,
    SMF_VIDEO_SOURCE_TYPE_MAX,
}SMF_VIDEO_SOURCE_TYPE;

typedef enum {
    SMF_VIDEO_PLAYER_TYPE_NULL  = 0,
    SMF_VIDEO_PLAYER_MP4_H264   = 1,
    SMF_VIDEO_PLAYER_MP4_JPEG   = 2,
    SMF_VIDEO_PLAYER_H264       = 3,
    SMF_VIDEO_PLAYER_MJPEG      = 4,
    SMF_VIDEO_PLAYER_GIF        = 5,
    SMF_VIDEO_PLAYER_MP4_H265   = 6,
    SMF_VIDEO_PLAYER_TYPE_MAX,
}SMF_VIDEO_PLAYER_TYPE;

typedef enum {
    SMF_VIDEO_FORMAT_NULL       = 0,
    SMF_VIDEO_FORMAT_YUV420P    = 1,
    SMF_VIDEO_FORMAT_YUV420P16  = 2,
    SMF_VIDEO_FORMAT_YUV422P    = 3,
    SMF_VIDEO_FORMAT_YUYV       = 4,
    SMF_VIDEO_FORMAT_VYUY       = 5,
    SMF_VIDEO_FORMAT_UYVY       = 6,
    SMF_VIDEO_FORMAT_PAL8       = 7,
    SMF_VIDEO_FORMAT_MAX,
}SMF_VIDEO_IMAGE_FORMAT;

typedef struct {
    uint32_t buffer;
    uint32_t size;
    uint16_t width;
    uint16_t height;
    uint8_t format;
    uint32_t rev0:24;
}smf_video_image_info_t;

/*mp4*/
typedef enum {
    SMF_MEDIA_MUX_STREAM_TYPE_NULL = 0,
    SMF_MEDIA_MUX_STREAM_VIDEO     = 1 << 0,
    SMF_MEDIA_MUX_STREAM_AUDIO     = 1 << 1,
    SMF_MEDIA_MUX_STREAM_OPTION1   = 1 << 2,
    SMF_MEDIA_MUX_STREAM_OPTION2   = 1 << 3,
    SMF_MEDIA_MUX_STREAM_OPTION3   = 1 << 4,
    SMF_MEDIA_MUX_STREAM_OPTION4   = 1 << 5,
    SMF_MEDIA_MUX_STREAM_OPTION5   = 1 << 6,
    SMF_MEDIA_MUX_STREAM_OPTION6   = 1 << 7,
    SMF_MEDIA_MUX_STREAM_TYPE_MAX,
}SMF_MEDIA_MUX_STREAM_TYPE;

typedef enum {
    SMF_MEDIA_MUX_VIDEO_STREAM_TYPE_NULL = 0,
    SMF_MEDIA_MUX_VIDEO_STREAM_FUNC,
    SMF_MEDIA_MUX_VIDEO_STREAM_UVC,
    SMF_MEDIA_MUX_VIDEO_STREAM_TYPE_MAX,
}SMF_MEDIA_MUX_VIDEO_STREAM_TYPE;

typedef enum {
    SMF_MEDIA_MUX_AUDIO_STREAM_TYPE_NULL = 0,
    SMF_MEDIA_MUX_AUDIO_STREAM_FUNC,
    SMF_MEDIA_MUX_AUDIO_STREAM_MIC,
    SMF_MEDIA_MUX_AUDIO_STREAM_TYPE_MAX,
}SMF_MEDIA_MUX_AUDIO_STREAM_TYPE;

typedef enum {
    SMF_MEDIA_MUX_OPTION_STREAM_TYPE_NULL = 0,
    SMF_MEDIA_MUX_OPTION_STREAM_FUNC,
    SMF_MEDIA_MUX_OPTION_STREAM_TYPE_MAX,
}SMF_MEDIA_MUX_OPTION_STREAM_TYPE;

typedef struct {
    smf_audio_param_t params;
    const char* codec;
    smf_audio_enc_param_t enc;
}smf_media_mux_audio_stream_mic_t;

typedef struct {
    uint8_t stream_type;
    uint32_t rev0:24;
    union {
        // smf_media_mux_audio_stream_func func;
        smf_media_mux_audio_stream_mic_t mic;
    };
}smf_media_mux_audio_stream_param_t;

typedef struct {
    smf_video_param_t params;
    const char* codec;
}smf_media_mux_video_stream_func_t;

typedef struct {
    uint8_t stream_type;
    uint32_t rev0:24;
    union {
        smf_media_mux_video_stream_func_t func;
        // smf_media_mux_video_stream_uac uac;
    };
}smf_media_mux_video_stream_param_t;

typedef struct {
    const char* filename;
    uint32_t timestamp0;
    const char* text;
}smf_media_mux_sink_stream_param_t;

typedef struct {
    uint8_t type;
    uint32_t rev:24;
    smf_media_mux_video_stream_param_t video;
    smf_media_mux_audio_stream_param_t audio;
    // smf_option_stream_type option;
    smf_media_mux_sink_stream_param_t sink;
}smf_media_file_mux_param_t;

typedef struct {
    const char* codec_type;
    void* buffer;
    uint32_t size;
    uint32_t timestamp;
    uint32_t eos;
}smf_media_push_frame_t;

typedef struct {
    const char* filename;
    uint32_t startpos;
    uint8_t type;
    uint32_t rev0:24;
    smf_audio_output_config_t* acfg;
}smf_video_player_file_param_t;

typedef struct {
    uint8_t src_type;
    uint32_t rev0:24;
    const char* v_type;
    uint16_t width;
    uint16_t height;
}smf_video_player_stream_param_t;

#ifdef __cplusplus
}
#endif
