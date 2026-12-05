#ifndef EVENT_DETECTION_CFG_H
#define EVENT_DETECTION_CFG_H

#if defined(CHIP_BEST1702) && defined(FREEMAN_ENABLED_STERO)
#define ENABLE_3FF_ANC
#else
// #define ENABLE_3FF_ANC   // Used for event_detection under the condition of turning on 3 FF-mic
#endif

typedef struct
{
    uint32_t    debug_en;
    uint32_t	scale_size;
    uint32_t    to_none_targettime;
    float       power_thd;
    float       no_thd;
    float       small_thd;
    float       strong_thd;
    float       normal_thd;
    float       gain_none;
    float       gain_small_to_none;
    float       gain_small;
    float       gain_normal_to_small;
    float       gain_normal;
    float       gain_strong_to_normal;
    float       gain_strong;
    uint32_t    lower_stage1_wait_cnt;
    uint32_t    lower_stage2_keep_cnt;
    uint32_t    higher_stage1_wait_cnt;
    uint32_t    higher_stage2_keep_cnt;
} WindIdentifyCfg;

typedef struct
{
    uint32_t    debug_en;
    float       no_wind_thd;
    int32_t     band_num;
    float       seamless_wind_start;
    int32_t     band_step;
    int32_t     wind_levle_update_cnt;
    float       wind_energy_base;
} SeamlessWindCfg;

typedef struct
{
    uint32_t    debug_en;
    uint32_t    init_state;
    uint32_t    first_status_cycle;
    float       energy_offset;
    int         noise_level_update_cnt;
    float       strong_low_thd;
    float       strong_limit_thd;
    float       lower_low_thd;
    float       lower_mid_thd;
    float       quiet_out_thd3;
    float       quiet_thd3;
    float       quiet_out_thd2;
    float       quiet_thd2;
    float       quiet_out_thd;
    float       quiet_thd;
    float       extremely_quiet_out_thd;
    float       extremely_quiet_in_thd;
    float       snr_thd;
    float       trans_table[7][7];
} NoiseLevelDetectionConfig;

typedef enum {
    TONE_STATUS_INVALID = 0,
    TONE_STATUS_NORMAL,
    TONE_STATUS_HOWLING,
    TONE_STATUS_QTY,
} tone_status_t;

typedef struct {
    uint32_t debug_en;
    uint32_t ind0;
    uint32_t ind1;
    uint32_t time_thd;
    float power_thd;
} ToneDetectionConfig;

typedef struct
{
    uint32_t start_freq;
    uint32_t end_freq;

    float gain_fb;

    uint32_t trans_table[TONE_STATUS_QTY][TONE_STATUS_QTY];
} FbHowlingDetectionConfig;

typedef enum
{
    ENV_NOISE_STATUS_SMALL = 0,
    ENV_NOISE_STATUS_QUIET,
    ENV_NOISE_STATUS_MIDDLE,
    ENV_NOISE_STATUS_LARGE,
    ENV_NOISE_STATUS_QTY,
} env_noise_status_t;

typedef struct
{
    uint32_t debug_en;
    float energy_offset;
    int32_t up_thresh;
    int32_t quiet_thresh;
    int32_t low_thresh;
    int32_t thresh_delta;
    int32_t trans_table[ENV_NOISE_STATUS_QTY][ENV_NOISE_STATUS_QTY];
} EnvNoiseDetectionConfig;

typedef struct {
    uint32_t debug_en;
    int32_t timer;
    float up_thresh;
    float low_thresh;
    int32_t normal_period;
} EnergyDetectionConfig;

typedef struct {
    uint32_t debug_en;
    uint32_t wear_noise_frame_num;
    uint32_t wear_change_num;
    uint32_t noise_change_num;
} WeakDectionCfg;

typedef struct {
    uint32_t debug_level;
    int32_t freq_start;
    int32_t freq_end;
    float ref_min_threshold;
    float ref_max_threshold;
    float ff_ref_diff_threshold;
} NmrDetectionConfig;

#define NOISE_ADAPT_CONTROL_INIT_MODE_FLAG (1u << 31)
#define NOISE_ADAPT_LEVEL_CNT  (9)
typedef enum
{
    NOISE_ADAPT_ANC,
    NOISE_ADAPT_PARTIAL_ANC,
    NOISE_ADAPT_PARTIAL_HT,
    NOISE_ADAPT_HT,
    NOISE_ADAPT_DEFAULT,
    CONTROL_MODE_HT,//Reduce background noise in ht

    NOISE_ADAPT_CONTROL_MODE_QTY,
} noise_adapt_control_mode_t;

typedef struct {
    uint32_t debug_en;
    float gain_def;
    int32_t init_count;
    int32_t enter_deep_anc_cnt_thd;
    int32_t exit_deep_anc_cnt_thd;
    float exit_deep_anc_gain_thd;
    float min_gain_thd;
    float noise_smooth;
    float tgt_gain_smooth;
    float return_gain_smooth;
    int32_t return_gain_gap;
    float level_table[NOISE_ADAPT_LEVEL_CNT];
    float gain_table[NOISE_ADAPT_CONTROL_MODE_QTY][NOISE_ADAPT_LEVEL_CNT+1];
} NoiseAdaptControlCfg;

typedef struct {
    uint32_t debug_level;
    float low_freq_threshold;
    float low_energy_ratio_th;
    float high_freq_threshold;
    float high_energy_ratio_th;
    float msc_threshold;
    int32_t low_freq_start;
    int32_t low_freq_end;
    int32_t high_freq_start;
    int32_t high_freq_end;
} NearSpeechDetectionConfig;

typedef struct {
    uint32_t debug_en;
    float pnc_energy_ratio_thd;
    float anc_energy_ratio_thd_quiet;
    float msc_thd_quiet;
    float anc_energy_ratio_thd_middle;
    float msc_thd_middle;
    int32_t detection_cnt_thd;
    uint32_t energy_clac_start;
    uint32_t energy_clac_end;
    float    denoise_thd;

    float noise_thd;
    float   dist;
    float bf_mic_calib_gain;
    int32_t bf_min_frequency;
    int32_t bf_max_frequency;
    float bf_front_back_th;
    float endfire_feature_thd;
    int32_t speech_out_cnt_thd;
} MicrophoneNearSpeechDetectionConfig;

typedef enum {
    WEAR_LEAK_STATUS_INVALID = 0,
    WEAR_LEAK_STATUS_NO_LEAK,
    WEAR_LEAK_STATUS_LOW_LEAK,
    WEAR_LEAK_STATUS_NORMAL_LEAK,
    WEAR_LEAK_STATUS_STRONG_LEAK,
} wear_leak_status_t;

typedef struct
{
    uint32_t bypass;
    WindIdentifyCfg wind_cfg;
    SeamlessWindCfg seamless_wind_cfg;
    NoiseLevelDetectionConfig noise_cfg;
    NoiseAdaptControlCfg adapt_control_cfg;
    FbHowlingDetectionConfig fb_howling_cfg;
    ToneDetectionConfig ff_tone_cfg;
    ToneDetectionConfig fb_tone_cfg;
#ifdef ENABLE_3FF_ANC
    ToneDetectionConfig talk_tone_cfg;
#endif
    EnvNoiseDetectionConfig env_noise_cfg;
    EnergyDetectionConfig energy_detection_cfg;
    WeakDectionCfg weak_fir_cfg;
    NearSpeechDetectionConfig vpu_speech_detection_cfg;
    MicrophoneNearSpeechDetectionConfig mic_speech_detection_cfg;
    NmrDetectionConfig nmr_detection_cfg;
} EventDetectionConfig;
#endif
