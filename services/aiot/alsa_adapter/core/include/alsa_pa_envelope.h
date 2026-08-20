#ifndef _ALSA_PA_ENVELOPE_H_
#define _ALSA_PA_ENVELOPE_H_

#include <stdint.h>

#include "audio_process_pa_envelope.h"

int alsa_pa_envelope_init(void);

int alsa_pa_envelope_open(int sample_rate, int channels, int bits, uint32_t half_dma_size, uint32_t envelope_sample_num);

int alsa_pa_envelope_start(void);

int alsa_pa_envelope_process(const uint8_t *input, uint32_t len);

int alsa_pa_envelope_timer_start(int delay_time);

int alsa_pa_envelope_stop(void);

int alsa_pa_envelope_close(void);

int alsa_pa_envelope_get_ratio_cfg(audio_process_pa_envelope_cfg_t *out_cfg);

int alsa_pa_envelope_set_ratio_cfg(audio_process_pa_envelope_cfg_t *in_cfg);

#endif