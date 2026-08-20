#ifndef __ALSA_MIXER_PROCESS_H__
#define __ALSA_MIXER_PROCESS_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    int alsa_mixer_process_config(uint32_t sample_rate, uint8_t channels, uint8_t bits);

    int alsa_mixer_process(uint8_t *output_buf, uint32_t output_len,
                           uint8_t **input_ptr_1_array, uint32_t *input_len_1_array,
                           uint8_t **input_ptr_2_array, uint32_t *input_len_2_array);

    int alsa_mixer_process_reset(void);

    int alsa_mixer_set_priority(uint8_t instance_id, uint8_t priority);

    bool alsa_mixer_get_fadeout_state(uint8_t instance_id);

#ifdef __cplusplus
}
#endif

#endif