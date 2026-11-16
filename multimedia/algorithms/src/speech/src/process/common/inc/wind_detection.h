#ifndef WIND_DETECTION_H
#define WIND_DETECTION_H

#include <stdint.h>
#include <stdbool.h>
#include "custom_allocator.h"
#include "speech_common.h"

typedef struct
{
    int32_t  wind_band_num;
    int32_t  wind_band_freq[MAX_WIND_NUM];
    float    wind_thd;
    int32_t  wnd_pwr_thd;
    int32_t  state_trans_frame_thd;
    float    block_energy_thd;
    float    wind_mic_switch_thr;
    float    mic_diff_min_thd;
    float    mic_diff_max_thd;
} WindDetectionConfig;

typedef struct
{
    custom_allocator *allocator;

    float    win_rms;
    // FSM
    bool     switch_mic_state;
    int32_t  cur_state;
    int32_t  next_state;
    int32_t  state_cnt;
    
    int32_t  wind_band_num;
    uint32_t wind_band_index[MAX_WIND_NUM];
    float    wind_int[MAX_WIND_NUM];
    int32_t  wind_nfft;

    float    alpha_psd;
    float*   Pf;
    float*   Pb;
    float*   Px;

    int32_t  wnd_pwr_thd;
    float    wind_thd;
    int32_t  state_trans_frame_thd;
    float    block_energy_thd;
    float    wind_mic_switch_thr;
    float    mic_diff_min_thd;
    float    mic_diff_max_thd;
} WindDetectionState;

WindDetectionState *wind_detection_create(float *win, bool half_win, uint32_t nfft, const WindDetectionConfig *cfg, custom_allocator *allocator);

void wind_detection_set_config(WindDetectionState *st, const WindDetectionConfig *cfg);

void wind_detection_destroy(WindDetectionState *st);

void wind_detection_process(WindDetectionState *st, float *ftF, float *ftR, uint32_t nfft);

enum WIND_STATE_E speech_get_wind_state(WindDetectionState *st);

bool speech_get_switch_mic_state(WindDetectionState *st);

int32_t wind_choose_mic(WindDetectionState *st, uint32_t nfft);
#endif
