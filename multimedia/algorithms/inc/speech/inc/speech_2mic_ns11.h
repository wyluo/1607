#ifndef __SPEECH_2MIC_NS11_H__
#define __SPEECH_2MIC_NS11_H__

#include <stdint.h>
#include "custom_allocator.h"
#include "speech_common.h"
#include "speech_eq_cfg.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t     bypass;

    int32_t     wind_supp_enable;
    int32_t     wind_band_num;
    int32_t     wind_band_freq[MAX_WIND_NUM];
    float       wind_mic_switch_thr;
    float       block_energy_thd;
    float       mic_diff_min_thd;
    float       mic_diff_max_thd;

    int32_t     echo_af_enable;
    int32_t     echo_supp_enable;
    int32_t     ref_delay;
	float       gamma;
    float       wind_gamma;
	int32_t     echo_band_start;
	int32_t     echo_band_end;
    int32_t     high_echo_band_start;
    int32_t     high_echo_band_end;
	float       min_ovrd;
    float       reset_ec_thd;
    int32_t     target_supp;

    float       bf_ns_nowind_gain;
    float       bf_ns_wind_gain;
    float       post_gain;

    int32_t     post_supp_enable;
    float       pcen_ratio;
    float       denoise_dB;

    int32_t     wdrc_enable;
    float       wdrc_CT;
    float       wdrc_CS;
    float       wdrc_ET;
    float       wdrc_ES;
    int32_t     eq_enable;
    EqConfig    eq;
} Speech2MicNs11Config;

struct Speech2MicNs11State_;

typedef struct Speech2MicNs11State_ Speech2MicNs11State;

Speech2MicNs11State *speech_2mic_ns11_create(void *modeldata, int32_t sample_rate, int32_t frame_size, Speech2MicNs11Config *cfg, custom_allocator *allocator);

int32_t speech_2mic_ns11_destroy(Speech2MicNs11State *st);

int32_t speech_2mic_ns11_process(Speech2MicNs11State *st, int16_t *pcm_buf, int16_t *ref_buf, int32_t pcm_len, int16_t *out_buf);

float speech_2mic_ns11_get_required_mips(Speech2MicNs11State *st);

float speech_2mic_ns11_get_required_ram(Speech2MicNs11State *st);

int32_t speech_2mic_ns11_set_config(Speech2MicNs11State *st, const Speech2MicNs11Config *cfg, void *modeldata);
int32_t speech_2mic_ns11_get_delay(Speech2MicNs11State *st);

void speech_2mic_ns11_set_af_state(Speech2MicNs11State *st, void *af, FILTER_RESET_HANDLER handler);

#ifdef __cplusplus
}
#endif

#endif