#ifndef __ALSA_RESAMPLE_PROCESS_H__
#define __ALSA_RESAMPLE_PROCESS_H__

#include <stdint.h>

typedef struct alsa_resample alsa_resample_t;

alsa_resample_t *alsa_resample_process_open(uint8_t channels, uint8_t bits, uint32_t sample_rate_src, uint32_t sample_rate_dst);

int alsa_resample_process(alsa_resample_t *resample, uint8_t **in_out_data, uint32_t *in_out_len);

int alsa_resample_process_close(alsa_resample_t *resample);

#endif