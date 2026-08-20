#ifndef __GSOUND_LIB_H__
#define __GSOUND_LIB_H__


#define GS_VOICE_KWS_FRAME_SAMP_SIZE    (2)
#define GS_VOICE_KWS_FRAME_PCM_LEN_REQUIRE   (1536)
#define GS_VOICE_KWS_FRAME_SAMPLE_PCM_LEN_REQURE    (GS_VOICE_KWS_FRAME_PCM_LEN_REQUIRE/GS_VOICE_KWS_FRAME_SAMP_SIZE)

typedef void (*gs_key_word_handler_t)(void * kws_info,uint16_t len);

int gsound_lib_init(bool init, gs_key_word_handler_t handler);

uint32_t gsound_lib_parse(uint8_t * rawDataBuf,uint32_t rawDataLen);

void app_gsound_lib_env_set_up(void * modeInfo);

uint32_t app_gsound_voice_read_ind_ptr_get(uint32_t ** read_ind);

void app_gsound_lib_voice_reset(void);

#endif /* __GSOUND_LIB_H__ */
