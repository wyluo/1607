#ifndef __I2S_AUDIO_APP_H__
#define __I2S_AUDIO_APP_H__

#ifdef __cplusplus
extern "C" {
#endif

int i2s_audio_app_key(enum HAL_KEY_CODE_T code, enum HAL_KEY_EVENT_T event);
void i2s_audio_app_loop(void);
void i2s_audio_app(bool on);

#ifdef __cplusplus
}
#endif

#endif

