#ifndef __ALEXA_LIB_H__
#define __ALEXA_LIB_H__

#define PRL_BINARY_MODEL_LEN 52000
#define WWE_MODEL_LIB_BUF_SIZE    1024*28

#define CHANNEL_NUM_MAX (1)

#define ALEXA_KWS_THRESHOLD_DEFAUL_VAL  (500)
#define ALEXA_KWS_DEFAULT_START_INDEX   (1000)

#define SAMPLES_PER_FRAME (160)
#define ALEXA_VOICE_KWS_FRAME_SAMP_SIZE    (2)
#define ALEXA_VOICE_KWS_FRAME_NUM   (4)
#define ALEXA_VOICE_KWS_FRAME_PCM_LEN_REQUIRE   (SAMPLES_PER_FRAME*ALEXA_VOICE_KWS_FRAME_NUM*ALEXA_VOICE_KWS_FRAME_SAMP_SIZE)
#define ALEXA_VOICE_KWS_FRAME_SAMPLE_PCM_LEN_REQURE    (ALEXA_VOICE_KWS_FRAME_PCM_LEN_REQUIRE/ALEXA_VOICE_KWS_FRAME_SAMP_SIZE)

typedef enum{
    ALEXA_KWS_INIT_NO_ERR = 0,
    ALEXA_KWS_INIT_ERR = -1,
}ALEXA_KWS_INIT_TYPE_E;

typedef void (*alexa_key_word_handler_t)(void * kws_info,uint16_t len);

#ifdef __cplusplus
extern "C" {
#endif
int alexa_kws_wwe_init(bool init, alexa_key_word_handler_t handler);

uint32_t alexa_kws_data_process(uint8_t * rawDataBuf,uint32_t rawDataLen);

uint32_t app_alexa_voice_read_ind_ptr_get(uint32_t ** read_ind);

void app_alexa_lib_voice_reset(void);


#ifdef __cplusplus
}
#endif


#endif /* __GSOUND_LIB_H__ */
