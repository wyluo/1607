#pragma once
#include "smf_stream_api.h"
enum smf_stream_e{
	//audio downward output	
	SMF_STREAM_SPK0 = 0x00,	
	SMF_STREAM_SPK1 = 0x01,

	//audio downward input
	SMF_STREAM_LOCAL_PLAY0 = 0x02,
	SMF_STREAM_LOCAL_PLAY1 = 0x03,	
	SMF_STREAM_PROMPT_PLAY0 = 0x04,
	SMF_STREAM_PROMPT_PLAY1 = 0x05,
    SMF_STREAM_STREAM_PLAY = 0x06,
	SMF_STREAM_I2S_PLAY = 0x07,

	SMF_STREAM_BUTTON_PLAY0 = 0x08,
	SMF_STREAM_BUTTON_PLAY1,
	SMF_STREAM_BUTTON_PLAY2,//0x0a
	SMF_STREAM_BUTTON_PLAY3,

	SMF_STREAM_PLAYER0 = 0x0e,
	SMF_STREAM_PLAYER1 = 0x0f,

	//audio upward input
	SMF_STREAM_MIC0 = 0x10,
	SMF_STREAM_MIC1,

	//audio upward output
	SMF_STREAM_LOCAL_RECORD0 = 0x12,
	SMF_STREAM_LOCAL_RECORD1 = 0x13,
	SMF_STREAM_UP0 = 0x14,
	SMF_STREAM_UP1 = 0x15,
    SMF_STREAM_AUDIO_BRIDGE0 = 0x16,
    SMF_STREAM_AUDIO_BRIDGE1 = 0x17,
	SMF_STREAM_WARKUP = 0x18,
	SMF_STREAM_VAD = 0x19,
	SMF_STREAM_AIVOICE = 0x1a,    

	//video play
    SMF_STREAM_DISPLAY = 0x20,
	SMF_STREAM_VIDEO_PLAY = 0x21,

	//video record
    SMF_STREAM_CAMERA = 0x22,
	SMF_STREAM_VIDEO_RECORD = 0x23,

    //ble
    SMF_STREAM_BLE_DOWN = 0x24,
    SMF_STREAM_BLE_UP,

    //a2dp
    SMF_STREAM_A2DP_DOWN = 0x26,
    SMF_STREAM_A2DP_UP,

    //sco
    SMF_STREAM_SCO_DOWN = 0x28,
    SMF_STREAM_SCO_UP,

    //ims
    SMF_STREAM_IMS_DOWN = 0x2a,
    SMF_STREAM_IMS_UP,
    SMF_STREAM_IMS_DOWN_TO_SCO = 0x2c,
    SMF_STREAM_IMS_UP_FROM_SCO,
    //video ims
    SMF_STREAM_IMS_DOWN_VIDEO = 0x2e,
    SMF_STREAM_IMS_UP_VIDEO,

	//rtsp server
	SMF_STREAM_RTSP_SERVER = 0x30,
	SMF_STREAM_RTSP_CLIENT = 0x31,
	SMF_STREAM_AV_PLAY = 0x32,
	SMF_STREAM_AV_RECORD = 0x33,

    //customer 0x38
	//
	SMF_STREAM_END = 0x40,
};

enum smf_stream_set_e {
    SMF_STREAM_SET_NULL = 0x00,
    //
	SMF_STREAM_GET_STATUS = 0x10,
	SMF_STREAM_GET_MEDIA = 0x11,
	SMF_STREAM_GET_PROGRESS = 0x12,
	SMF_STREAM_GET_META = 0x10,
    //
    SMF_STREAM_SETID_END = 0x40,
};

enum smf_stream_hook_e {
	SMF_STREAM_HOOK_SCODOWN_ALGO_IO = 0x00,
	SMF_STREAM_HOOK_SCOUP_ALGO_IEO = 0x01,

    SMF_STREAM_HOOK_END = 0x40,
};

typedef struct {
    uint32_t rate;
    uint32_t channels;
    uint32_t bits;
    uint32_t width;
}smf_stream_audio_t;

typedef struct {
    uint64_t codec;//smf_stream_codec_e
    union {
        struct {
            uint32_t rate;
            uint32_t channels;
            uint32_t bits;
            uint32_t width;
        }pcm;
        struct {
            uint32_t bitrate;
            uint32_t aot;
            uint32_t layer;
            uint32_t package;
            uint32_t vbr;
        }aac;
        struct {
            uint32_t bitPool;
            uint32_t channelMode;
            uint32_t allocMethod;
            uint32_t numBlocks;
            uint32_t numSubBands;
        }sbc;
        struct {
            uint32_t rev;
        }msbc;
        struct {
            uint32_t rev;
        }cvsd;
        struct {
            uint32_t rev;
        }lc3;
        struct {
            uint32_t bitrate;
            uint32_t frameDMs;
            uint32_t application;            
            uint32_t lsb_depth;
            uint32_t complexity;
            uint32_t have_head;
        }opus;
        struct {
            uint32_t rev;
        }silk;
        struct {
            uint32_t rev;
        }mp3;
    };
}smf_stream_encode_t;

//local play
typedef struct {
    uint32_t volume;//6
    uint32_t revs;//7
    char url[40];//8
    smf_stream_encode_t codec;//18
}smf_stream_local_play_t;

typedef struct {
    uint32_t volume;//6
    uint32_t revs;//7
    uint64_t callback;//8,CbFrame
    uint64_t callback_priv;//10,void*    
    smf_stream_encode_t codec;//12
}smf_stream_callback_play_t;

typedef struct {
    uint32_t volume;//6
    uint32_t revs;//7
    smf_stream_encode_t codec;//8
}smf_stream_stream_play_t;

typedef struct {
    uint32_t volume;//6
    uint32_t keys;//7
    uint32_t duration;//8
}smf_stream_button_play_t;

//local record
typedef struct {
    char url[40];//6
    smf_stream_audio_t fmt;//16
    smf_stream_encode_t enc;//20
}smf_stream_local_recode_t;

typedef struct {
    uint64_t callback;//6,CbFrame
    uint64_t callback_priv;//8,void*   
    smf_stream_audio_t fmt;//10
    smf_stream_encode_t enc;//14
}smf_stream_callback_record_t;

typedef struct {
    smf_stream_audio_t fmt;//6
    smf_stream_encode_t enc;//10
}smf_stream_stream_record_t;

//a2dp
typedef struct {
    uint64_t kfifo;//6,addr
    uint64_t codec;//8
}smf_stream_a2dp_down_t;

typedef struct {
    uint64_t kfifo;//6,addr
    smf_stream_audio_t fmt;//8
    smf_stream_encode_t enc;//12
}smf_stream_a2dp_up_t;

//btsco
typedef struct {
    uint64_t codec;//6
    uint32_t down_volume;
}smf_stream_btsco_t;

//agsco
typedef struct {
    uint32_t down_volume;//6
}smf_stream_agsco_t;

//rtsp client
typedef struct {
    char url[40];//6
}smf_stream_rtsp_client_t;

