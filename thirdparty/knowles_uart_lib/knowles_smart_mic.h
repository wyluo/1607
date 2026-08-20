/*******************************************************************************
 * @file  knowles_smart_mic.h
 *
 * @copyright
 * Copyright  Knowles Corporation. All rights reserved.
 *
 ******************************************************************************/
#ifndef __KNOWLES_SMART_MIC_H__
#define __KNOWLES_SMART_MIC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "knowles_memory.h"
#include "knowles_config.h"

int8 smart_mic_irq_enable_register(void (* cb)(void));
int8 smart_mic_irq_disable_register(void (* cb)(void));
int8 smart_mic_power_ctrl_register(void (* cb)(bool));

struct iacore_priv* iacore_get_priv_struc();
int8 iacore_init(void);
void iacore_exit(void);
void iacore_set_fw_state(uint8 state);
int8 iacore_get_kw_markers(uint32_t *kw_start_index, uint32_t *kw_end_index);
void iacore_handle_usecase(uint8 current_usecase);
int8 iacore_event_status();
uint8 iacore_get_usecase();
void iacore_power_ctrl(bool value);
void iacore_get_nextchunk_cmd(uint8 *nextchunk_cmd);

void knowles_stream_header_parser_init(uint32 framesize);
int8 knowles_stream_header_parser( uint8 *inBuf, uint8 *outBuf, uint32 inBufSize, uint8 * found, uint32 * kw_start_index, uint32 * kw_end_index, bool *is_markers_read_done);


enum {
    EOK = 0,
    EIO = 1,
    EINVAL,
    EBUSY,
    ENOMEM,
    ENODEV
};

/* chip Power On Off */
enum {
    IA_POWER_OFF,
    IA_POWER_ON
};

enum iacore_message {
    IA61X_NONE,
    IA61X_IDLE,
    IA61X_MUSIC,
    IA61X_CALL,
    IA61X_STDMIC,
    IA61X_BURSTING,
    BES_KEYWORD,
    IA61X_TOP
};

enum usecase {
    NONE,
    IDLE,
    MUSIC,
    CALL,
    STDMIC,
    BURSTING,
};

/*IDLE keywords */
enum {
    IDLE_KWD_MIN = 0,
#ifdef  IDLE_ALEXA_KWD
#if defined (VOICEWAKE_ALGO_ID_A5)
    IDLE_ALEXA_SEARCH,
    IDLE_ALEXA,
#elif defined (VOICEWAKE_ALGO_ID_AE)
    IDLE_ALEXA,
#else
    IDLE_ALEXA,
#endif
#endif
    IDLE_KWD_MAX
};
/*KW Id's for IDLE usecase */
enum {
    KW_ID_ALEXA = 1
};


/*MUSIC keywords*/
enum {
    MUSIC_KWD_MIN = 0,
    MUSIC_KWD_MAX
};
/* KW Id's for MUSIC usecase */
//no keyword's defined for MUSIC usecase

/*CALL keywords*/
enum {
    CALL_KWD_MIN = 0,
#ifdef CALL_ANSWER_IGNORE_KWD
#if defined (VOICEWAKE_ALGO_ID_A5)
    CALL_ANSWER_IGNORE_SEARCH,
    CALL_ANSWER_IGNORE,
#elif defined (VOICEWAKE_ALGO_ID_AE)
    CALL_ANSWER_IGNORE,
#else
    CALL_ANSWER,
    CALL_IGNORE,
#endif
#endif
    CALL_KWD_MAX
};
/* KW Id's for CALL usecase */
enum {
    KW_ID_ANSWER = 2,
    KW_ID_IGNORE = 3
};

enum iacore_fw_state {
    POWER_OFF,
    SBL,
    FW_LOADED,
    HW_BYPASS,
    FW_HW_BYPASS,
    SW_BYPASS,
    IO_STREAMING,
    VS_MODE,
    VS_SLEEP,
    VS_BURSTING,
    FW_SLEEP,
    //PROXY_MODE, /* moving to this state is only possible through ioctl */
    FW_MIN = POWER_OFF,
    FW_MAX = FW_SLEEP
};

#define FALSE 0
#define TRUE 1

struct iacore_priv {
    struct iacore_uart_device *dev_data;
    struct iacore_voice_sense *voice_sense;
    uint8 fw_state;
    uint8 bypass_mode;
    uint8 event_id;
    bool use_preset;
    bool active_route_set;
    bool low_latency_route_set;
    uint16 multimic;
    bool alexa_playback_active;
    uint8 usecase;
};

enum {
    ONE_MIC = 0,
    SEPERATE_TWO_MIC,
    SHARED_TWO_MIC,
    COMBINED_TWO_MIC
};

#ifdef __cplusplus
}
#endif
#endif // __KNOWLES_SMART_MIC_H__

