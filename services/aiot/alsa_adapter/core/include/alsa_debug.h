#ifndef __ALSA_DEBUG_H__
#define __ALSA_DEBUG_H__

#include "hal_gpio.h"
#include "alsa.h"

#ifdef __cplusplus
extern "C"
{
#endif

    void alsa_debug_gpio_init(void);

    void alsa_debug_gpio_set(enum HAL_GPIO_PIN_T pin, int val);

    void alsa_debug_gpio_A_set(int val);

    void alsa_debug_gpio_B_set(int val);

    void alsa_start_time_debug_record_first_write(alsa_handle_t *h);

    void alsa_start_time_debug_record_codec_start(void);

    void alsa_hw_single_tone_debug_enable(void);

    void *alsa_single_tone_debug_open(uint32_t sample_rate, uint8_t ch, uint8_t bits);

    int alsa_sw_single_tone_debug_run(void *handle, uint8_t *buf, uint32_t length);

    int alsa_sw_single_tone_debug_close(void *handle);

    void alsa_internal_buffer_readable_length_test(alsa_handle_t *h);

#ifdef __cplusplus
}
#endif

#endif