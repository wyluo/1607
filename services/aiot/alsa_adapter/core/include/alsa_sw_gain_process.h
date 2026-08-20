#ifndef __ALSA_SW_GAIN_PROCESS_H__
#define __ALSA_SW_GAIN_PROCESS_H__

#include <stdint.h>

#include <stdbool.h>

typedef struct alsa_sw_gain_handle alsa_sw_gain_t;

typedef int (*alsa_sw_gain_fade_inout_finish_notify_t)(uint8_t sw_gain_id);

#ifdef __cplusplus
extern "C"
{
#endif

    void alsa_sw_gain_process_init(void);

    alsa_sw_gain_t *alsa_sw_gain_process_open(uint8_t id, uint8_t channels, uint8_t bits, uint32_t sample_rate);

    int alsa_sw_gain_fadeinout_finish_notify_register(alsa_sw_gain_t *sw_gain,
                                                      alsa_sw_gain_fade_inout_finish_notify_t fade_in_finish_notify,
                                                      alsa_sw_gain_fade_inout_finish_notify_t fade_out_finish_notify);

    int alsa_sw_gain_fadeinout_finish_notify_register_get(alsa_sw_gain_t *sw_gain,
                                                          alsa_sw_gain_fade_inout_finish_notify_t *fade_in_finish_notify,
                                                          alsa_sw_gain_fade_inout_finish_notify_t *fade_out_finish_notify);

    int alsa_sw_gain_process(alsa_sw_gain_t *sw_gain, uint8_t *buf, uint32_t *len);

    int alsa_sw_gain_fade_in(alsa_sw_gain_t *sw_gain, bool skip_zero_data);

    int alsa_sw_gain_fade_out(alsa_sw_gain_t *sw_gain, uint32_t remain_sample_count);

    int alsa_sw_gain_fade_out_finish_release(alsa_sw_gain_t *sw_gain);

    int alsa_sw_gain_fade_out_finish_wait(alsa_sw_gain_t *sw_gain);

    int alsa_sw_gain_process_fade_inout_bypass(alsa_sw_gain_t *sw_gain, uint8_t bypass);

    int alsa_sw_gain_process_reset(alsa_sw_gain_t *sw_gain);

    int alsa_sw_gain_process_close(alsa_sw_gain_t *sw_gain);

    alsa_sw_gain_t *alsa_get_sw_gain_by_id(uint8_t id);

    int alsa_sw_gain_process_bypass(alsa_sw_gain_t *sw_gain, uint8_t bypass);

    int alsa_sw_gain_process_adjust_fade_inout_coef(alsa_sw_gain_t *sw_gain, float coef);

    int alsa_user_sw_gain_open(uint8_t channels, uint8_t bits, uint32_t sample_rate, float f0);

    int alsa_user_sw_gain_process(uint8_t *buf, uint32_t len);

    int alsa_user_sw_gain_close(void);

    int alsa_user_sw_gain_fade_in(bool skip_zero_data);

    int alsa_user_sw_gain_fade_out(void);

    int alsa_sw_gain_pre_compensation_open(alsa_sw_gain_t *sw_gain, float compensation_db);

    int alsa_sw_gain_pre_compensation_process(alsa_sw_gain_t *sw_gain, uint8_t *buf, uint32_t len);

    int alsa_sw_gain_pre_compensation_close(alsa_sw_gain_t *sw_gain);

#ifdef __cplusplus
}
#endif

#endif