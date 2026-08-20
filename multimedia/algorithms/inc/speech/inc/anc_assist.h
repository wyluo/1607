#ifndef __ANC_ASSIST_H__
#define __ANC_ASSIST_H__

#include <stdint.h>
#include <stdbool.h>
#include "plat_types.h"
#include "../../../../../utils/heap/custom_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ADAPT_FF_MIC_NUM (1)

#if !defined(FREEMAN_ENABLED_STERO)
#define MAX_FF_CHANNEL_NUM   (1)
#define MAX_FB_CHANNEL_NUM   (1)
#define MAX_TALK_CHANNEL_NUM (1)
#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
#define MAX_REF_CHANNEL_NUM  (2)
#else
#define MAX_REF_CHANNEL_NUM  (1)
#endif
#else
#if (ADAPT_FF_MIC_NUM == 2)
#define MAX_FF_CHANNEL_NUM   (4)
#else
#define MAX_FF_CHANNEL_NUM   (2)
#endif
#define MAX_FB_CHANNEL_NUM   (2)
#define MAX_TALK_CHANNEL_NUM (2)
#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
#define MAX_REF_CHANNEL_NUM  (4)
#else
#define MAX_REF_CHANNEL_NUM  (2)
#endif
#endif

#if defined(ANC_ASSIST_VPU_MIC)
#define MAX_VPU_CHANNEL_NUM  (1)
#else
#define MAX_VPU_CHANNEL_NUM  (0)
#endif

// NOTE: This format is used to extend.
// e.g. Two algos control same gain.
// TODO: Just support one adaptive anc algo
typedef enum {
    ANC_ASSIST_ALGO_ID_NONE 			= 0,
    ANC_ASSIST_ALGO_ID_FF_HOWLING		= (0x1 << 0),
    ANC_ASSIST_ALGO_ID_FB_HOWLING 		= (0x1 << 1),
    ANC_ASSIST_ALGO_ID_HYBRID_HOWLING 	= (0x1 << 2),
    ANC_ASSIST_ALGO_ID_NOISE 			= (0x1 << 3),
    ANC_ASSIST_ALGO_ID_WIND 			= (0x1 << 4),
    ANC_ASSIST_ALGO_ID_PILOT 			= (0x1 << 5),
    ANC_ASSIST_ALGO_ID_NOISE_CLASSIFY 	= (0x1 << 6),
    ANC_ASSIST_ALGO_ID_PNC_SELECT 		= (0x1 << 7),
    ANC_ASSIST_ALGO_ID_PNC 				= (0x1 << 8),
    ANC_ASSIST_ALGO_ID_WSD 				= (0x1 << 9),
    ANC_ASSIST_ALGO_ID_EXTERN_WD 		= (0x1 << 10),
    ANC_ASSIST_ALGO_ID_PSAP_NS 			= (0x1 << 11),
    ANC_ASSIST_ALGO_ID_FFT              = (0x1 << 12),
    ANC_ASSIST_ALGO_ID_FIR_LMS          = (0x1 << 13),
    ANC_ASSIST_ALGO_ID_ADAPTIVE_MODE    = (0x1 << 14),
} anc_assist_algo_id_t;

extern const char *howling_status_str[];
extern const char *noise_status_str[];
extern const char *wind_status_str[];
extern const char *noise_classify_status_str[];
extern const char *env_noise_str[];
extern const char *energy_detection_str[];

// ---------- Assist Status ----------

typedef enum {
    ANC_ASSIST_ALGO_STATUS_NO_CHANGED = 0,
    ANC_ASSIST_ALGO_STATUS_CHANGED
} anc_assist_algo_status_t;

typedef enum {
    HOWLING_STATUS_INVALID = 0,
    HOWLING_STATUS_NORMAL,
    HOWLING_STATUS_HOWLING,
    HOWLING_STATUS_DUALPEAK,
} howling_status_t;

typedef enum {
    PSAP_NS_DELEVEL_CLOSE = 0,
    PSAP_NS_DELEVEL_LOWEST,
    PSAP_NS_DELEVEL_LOW,
    PSAP_NS_DELEVEL_MEDIUM,
    PSAP_NS_DELEVEL_HIGH,
    PSAP_NS_DELEVEL_HIGHER,
    PSAP_NS_DELEVEL_HIGHEST,
} PSAP_NS_DELEVEL_t;

typedef enum {
    NOISE_STATUS_QUIET_EXTREMELY_ANC = 0,
    NOISE_STATUS_QUIET_ANC,
    NOISE_STATUS_LOWER_ANC,
    NOISE_STATUS_MIDDLE_ANC,
    NOISE_STATUS_STRONG_ANC,
    NOISE_STATUS_QTY,
} noise_status_t;

typedef enum {
    NOISE_STATUS_INDOOR_ANC = 1,
    NOISE_STATUS_OUTDOOR_ANC,
    NOISE_STATUS_TRANSPORT_ANC,
    NOISE_STATUS_PLANE_ANC,
} noise_classify_status_t;

typedef enum {
    NOISE_ENVIRONMENT_INVALID = 0,
    NOISE_ENVIRONMENT_SILENCE,
    NOISE_ENVIRONMENT_VEHICLE,
    NOISE_ENVIRONMENT_BABBLE,
    NOISE_ENVIRONMENT_HIGHFREQ,
} noise_environment_t;

typedef enum {
    WIND_STATUS_INVALID = 0,
    WIND_STATUS_NONE,				// 100%
    WIND_STATUS_SMALL_TO_NONE,		// 75%
    WIND_STATUS_SMALL,				// 50%
    WIND_STATUS_NORMAL_TO_SMALL,	// 25%
    WIND_STATUS_NORMAL,				// 0%
    WIND_STATUS_STRONG_TO_NORMAL,
    WIND_STATUS_STRONG,
} wind_status_t;

typedef enum {
    WD_STATUS_IDLE = 0,
    WD_STATUS_IN_EAR,
    WD_STATUS_OUT_EAR,
} wd_status_t;

typedef enum {
    CUSTOM_LEAK_DETECT_STATUS_WAIT = 0,
    CUSTOM_LEAK_DETECT_STATUS_RUNNING,
    CUSTOM_LEAK_DETECT_STATUS_RESULT,
    CUSTOM_LEAK_DETECT_STATUS_STOP,
    CUSTOM_LEAK_DETECT_STATUS_UNKNOWN
} custom_leak_detect_status_t;

typedef enum {
    PROMPT_LEAK_DETECT_STATUS_CLOSE = 0,
    PROMPT_LEAK_DETECT_STATUS_RUNING,
    PROMPT_LEAK_DETECT_STATUS_RESULT,
    PROMPT_LEAK_DETECT_STATUS_UNKNOWN
} prompt_leak_detect_status_t;


// ---------- Assist Cfg ----------
typedef struct {
	uint32_t	ind0;
	uint32_t	ind1;
	uint32_t	time_thd;
	float		power_thd;
} assist_howling_cfg_t;

#define PSAP_BANK_SIZE (17)
typedef struct {
    int32_t       freq[PSAP_BANK_SIZE];
    float         psap_ns_power_thd;
} assist_psap_ns_cfg_t;

typedef struct {
    uint32_t    init_state;
    float       strong_low_thd;
    float       strong_limit_thd;
    float       lower_low_thd;
    float       lower_mid_thd;
    float		quiet_out_thd;
    float       quiet_thd;
    float       snr_thd;
    int         period;
    int         window_size;
    uint32_t    trans_table[NOISE_STATUS_QTY][NOISE_STATUS_QTY];
    float       band_freq[4];
    float       band_weight[3];
} assist_noise_cfg_t;


typedef struct {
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
    float		gain_normal_to_small;
    float		gain_normal;
    float       gain_strong_to_normal;
    float       gain_strong;
} assist_wind_cfg_t;
typedef struct {
    int  pnc_lower_bound;
    int  pnc_upper_bound;
	int  out_lower_bound;
	int	 out_upper_bound;
    int  cal_period;
	float out_thd;
} assist_pnc_cfg_t;

#define PNC_MODE_NUM (11)
typedef struct {
	int dump_en;
    int debug_en;
	int delay;
	int cal_period;
    uint32_t gain_smooth_ms;

	int adaptive_anc_en;
	float thd_on[PNC_MODE_NUM];
	float thd_off[PNC_MODE_NUM];

	int wd_en;
	float off_inear_thd;
	float off_outear_thd;
	float on_inear_thd;
	float on_outear_thd;
	float tt_inear_thd;
	float tt_outear_thd;
	int wear_energy_cmp_num;
	int wear_skip_energy_num;
	int unwear_energy_cmp_num;
	int unwear_skip_energy_num;

	float infra_ratio;

	int custom_leak_detect_en;
	int custom_leak_detect_playback_loop_num;
	const int * custom_pcm_data;
	int custom_pcm_data_len;
	float gain_local_pilot_signal;
} assist_pilot_cfg_t;

#define PROMPT_CURVE_NUM (15)
typedef struct {
	int dump_en;
	int cal_period;
	int curve_num;
	float max_env_energy;
	int start_index;
	int end_index;
	uint32_t freq_point1;
	uint32_t freq_point2;
	uint32_t freq_point3;
	float thd1[PROMPT_CURVE_NUM];
	float thd2[PROMPT_CURVE_NUM];
	float thd3[PROMPT_CURVE_NUM];
} assist_prompt_cfg_t;

#define ASSIST_AUTO_EQ_NUM (6)
typedef struct {
	int delay;
	int cal_period;
	float thd[ASSIST_AUTO_EQ_NUM];
} assist_auto_eq_cfg_t;
typedef struct {
    float       plane_thd;
    float       plane_hold_thd;
    float       transport_thd;
    float       transport_hold_thd;
    float       indoor_thd;
    float       indoor_hold_thd;
    float       snr_thd;
    int         period;
    int         window_size;
    int         strong_count;
    int         normal_count;
    float       band_freq[4];
    float       band_weight[3];
} assist_noise_classify_cfg_t;

#define NOISE_DETECT_BAND_NUM   (3)
typedef struct {
    uint32_t    period_ms;
    float       smooth_factor;
    float       band_freq[NOISE_DETECT_BAND_NUM+1];
    float       band_weight[NOISE_DETECT_BAND_NUM];
    float       speech_detect_prod_th;
    float       inited_noise_db;
} assist_noise_detect_cfg_t;

#define NOISE_GAIN_MAPPING_MAX_NUM_NUM   (30)
typedef struct {
    float   smooth_factor;
    float   gain_db_update_min_diff;
    uint32_t noise_gain_mapping_num;
    float noise_db[NOISE_GAIN_MAPPING_MAX_NUM_NUM];
    float gain_db[NOISE_GAIN_MAPPING_MAX_NUM_NUM];
} assist_noise_gain_cfg_t;

typedef struct {
    bool    debug_en;
    assist_noise_detect_cfg_t noise_detect_cfg;
    assist_noise_gain_cfg_t noise_gain_cfg;
} assist_adaptive_mode_cfg_t;

typedef enum {
    ASSIST_ADAPTIVE_MODE_STATUS_NO_CHANGED = 0,
    ASSIST_ADAPTIVE_MODE_STATUS_CHANGED
} assist_adaptive_mode_status_t;

typedef struct {
    assist_adaptive_mode_status_t status;
    float noise_db;
    float gain_linear;
    float gain_db;
} assist_adaptive_mode_res_t;

typedef struct {
	uint32_t	ff_howling_en;
	uint32_t	fb_howling_en;
	uint32_t	noise_en;
	uint32_t	noise_classify_en;
	uint32_t	wind_en;
	uint32_t    pilot_en;
    uint32_t    custom_leak_en;
	uint32_t	pnc_en;
    uint32_t    stereo_wsd_en;
	uint32_t	wsd_en;
    uint32_t    vpu_wsd_en;
    uint32_t    vpu_aec_en;
    uint32_t    vpu_vad_en;
    uint32_t    conversation_awareness_en;
	uint32_t	extern_kws_en;
    uint32_t    adaptive_mode_en;
    uint32_t    ai_vad_en;
	uint32_t	prompt_adaptive_en;
    uint32_t    extern_adaptive_eq_en;
    uint32_t    extern_adj_eq_en;
	uint32_t 	autp_eq_en;
	uint32_t    fir_lms_en;
    uint32_t    adaptive_volume_en;
    uint32_t 	extern_adj_eq_rev_en;
} assist_enable_list_cfg_t;

typedef enum {
    ASSIST_ALGO_FF_HOWLING,
    ASSIST_ALGO_FB_HOWLING,
    ASSIST_ALGO_NOISE,
    ASSIST_ALGO_NOISE_CLASSIFY,
    ASSIST_ALGO_WIND,
    ASSIST_ALGO_PILOT,
    ASSIST_ALGO_CUSTOM_LEAK,
    ASSIST_ALGO_PNC,
    ASSIST_ALGO_WSD,
    ASSIST_ALGO_CONVERSATION_AWARENESS,
    ASSIST_ALGO_VPU_VAD,
    ASSIST_ALGO_VPU_WSD,
    ASSIST_ALGO_VPU_AEC,
    ASSIST_ALGO_EXTERN_KWS,
    ASSIST_ALGO_PROMPT,
    ASSIST_ALGO_EXTERN_ADAPT_EQ,
    ASSIST_ALGO_EXTERN_ADJ_EQ,
    ASSIST_ALGO_AUTP_EQ,
    ASSIST_ALGO_FIR_LMS,
    ASSIST_ALGO_STEREO_WSD,
    ASSIST_ALGO_ADAPTIVE_MODE,
    ASSIST_ALGO_AI_VAD,
    ASSIST_ALGO_ADAPTIVE_VOLUME,
    ASSIST_ALGO_QTY,
} assist_algo_t;

#define WSD_SENSITIVENESS_LEVEL_NUM (3)
typedef struct {
    bool debug_en;
    uint32_t feat[10];
    float feat_threshold[WSD_SENSITIVENESS_LEVEL_NUM][10];
} assist_stereo_wsd_cfg_t;

typedef struct {
    bool debug_en;
    uint32_t debug_level;
    bool ovad_sp_enable;
    bool talk_vpu_db_gap_judge_en;
    bool talk_db_change_mic_vad_thre_en;

    float vpu_floor_energy;
    float mic_floor_energy;

    float ovad_vpu_vad_prod_thresh;
    float ovad_vpu_vad_energy_thresh;
    float ovad_mic_strong_energy_thresh;
    float ovad_energy_diff_thresh;
    float ovad_ai_vad_prod_thresh;
    float ovad_ai_vad_high_prod_thresh;

    uint32_t ai_vad_delay_len;
    uint32_t sp_delay_len;

    float tvad_ai_vad_prod_low_thresh;
    float tvad_ai_vad_prod_high_thresh;
    float tvad_mic_strong_energy_thresh;
    float tvad_ai_vad_prod_scale_factor;

    uint32_t ovad_win_len;
    uint32_t in_frame_num_thresh;
    uint32_t out_frame_num_thresh;

    uint32_t history_window_len;
    float mic_vad_history_short_threshold;
    float vpu_vad_history_short_threshold;
    float mic_mean_threshold_low;
    float mic_mean_threshold_high;
    float vpu_mean_threshold_low;
    float vpu_mean_threshold_high;

    uint16_t talk_vpu_db_gap_judge_delay_cnt;
    uint16_t talk_vpu_db_gap_cal_delay_cnt;
    float stage2_prob_filter_thre;
    float talk_vpu_db_gap_entry_thre;
    float talk_vpu_db_gap_exit_thre;

    float talk_dbfs_val_thre;
    float mic_vad_thre_change_up_val;

    uint32_t vpu_wsd_force_quit_cnt_len;

} assist_vpu_wsd_cfg_t;

typedef struct {
    bool vpu_wsd_flag_changed;
    bool vpu_wsd_flag;
} assist_vpu_wsd_res_t;

typedef struct {
    bool debug_en;
    float energy_threshold;
    float prod_threshold;
} assist_vpu_vad_cfg_t;

typedef struct {
    bool    debug_en;
    float   ai_vad_prod_threshold;
    uint32_t    in_frame_num;
    uint32_t    out_frame_num;
} assist_conversation_awareness_cfg_t;

typedef assist_vpu_vad_cfg_t assist_vpu_wsd_standalone_cfg_t;

typedef struct {
    uint32_t vad_frame_len;
    float vad_threhold_ancassist;
    short vad_input_gain;
} assist_nn_vad_cfg_t;

typedef struct {
    int32_t     bypass;
    uint32_t	debug_en;
    uint32_t    howling_debug_en;
    uint32_t    wind_debug_en;
    uint32_t    noise_debug_en;
    uint32_t    psap_ns_en;

    // FF Howling
    assist_enable_list_cfg_t enable_list_cfg;

	assist_howling_cfg_t	ff_howling_cfg;
	assist_howling_cfg_t	fb_howling_cfg;
	assist_noise_cfg_t		noise_cfg;
	assist_noise_classify_cfg_t	noise_classify_cfg;
    assist_adaptive_mode_cfg_t adaptive_mode_cfg;
    assist_noise_detect_cfg_t	ada_volume_detect_cfg;
	assist_wind_cfg_t		wind_cfg;
	assist_pilot_cfg_t 		pilot_cfg;
	assist_pnc_cfg_t  		pnc_cfg;
    assist_stereo_wsd_cfg_t stereo_wsd_cfg;
	assist_prompt_cfg_t     prompt_cfg;
	assist_auto_eq_cfg_t    auto_eq_cfg;
    assist_psap_ns_cfg_t    psap_ns_cfg;
    assist_vpu_wsd_cfg_t    vpu_wsd_cfg;
    assist_conversation_awareness_cfg_t conversation_awareness_cfg;
    assist_vpu_vad_cfg_t    vpu_vad_cfg;
    assist_nn_vad_cfg_t     nn_vad_cfg;
} AncAssistConfig;

typedef struct {
    uint32_t frame_cnt;
	uint8_t ff_ch_num;
	uint8_t fb_ch_num;
    uint8_t talk_ch_num;

	// Status changed flag
	uint32_t	ff_gain_changed[MAX_FF_CHANNEL_NUM];
	uint32_t	fb_gain_changed[MAX_FB_CHANNEL_NUM];
	uint32_t	curve_changed[MAX_FB_CHANNEL_NUM];

	// Who change gain or curve
    anc_assist_algo_id_t	ff_gain_id[MAX_FF_CHANNEL_NUM];
	anc_assist_algo_id_t 	fb_gain_id[MAX_FB_CHANNEL_NUM];
	anc_assist_algo_id_t 	curve_id[MAX_FB_CHANNEL_NUM];

	// Gain or curve
	float		ff_gain[MAX_FF_CHANNEL_NUM];
	float		fb_gain[MAX_FB_CHANNEL_NUM];
	uint32_t	curve_index[MAX_FB_CHANNEL_NUM];
    float		psap_band_gain[PSAP_BANK_SIZE];

    // Result from every algo
    uint32_t    ff_howling_status[MAX_FF_CHANNEL_NUM];
    uint32_t    fb_howling_status[MAX_FB_CHANNEL_NUM];
    uint32_t    hybrid_howling_status[MAX_FB_CHANNEL_NUM];
    uint32_t    noise_classify_status;
    uint32_t    noise_environment;
    uint32_t    wind_status;

    //noise
    uint32_t    noise_status[MAX_FF_CHANNEL_NUM];
    uint32_t    noise_adapt_changed[MAX_FF_CHANNEL_NUM];
    float       noise_energy[MAX_FF_CHANNEL_NUM];

    assist_adaptive_mode_res_t adaptive_mode_res;

	// NOISE DETECTION
	float	ada_volume_noise_energy;
	float	ref_detect_energy;
	anc_assist_algo_status_t ada_volume_noise_status;

	// WD
	uint32_t	wd_changed[MAX_FB_CHANNEL_NUM];
	wd_status_t	wd_status[MAX_FB_CHANNEL_NUM];

	// extern WD
	float      custom_leak_detect_result[MAX_FB_CHANNEL_NUM];
	custom_leak_detect_status_t custom_leak_detect_status[MAX_FB_CHANNEL_NUM];

	// prompt
    int32_t     prompt_leak_detect_result[MAX_FB_CHANNEL_NUM];
    prompt_leak_detect_status_t prompt_leak_detect_status[MAX_FB_CHANNEL_NUM];

    bool stereo_wsd_flag_changed;
    bool stereo_wsd_flag;

	// Special result
	// WSD
    short   wsd_flag;
    short   wsd_trigger_probability;
    short   wsd_trigger_count;

    // VPU WSD
    bool vpu_wsd_flag;
    bool vpu_wsd_flag_changed;

    // vpu vad
    bool vpu_vad_flag;
    bool vpu_vad_flag_changed;

    // conversation awareness
    bool conversation_awareness_flag;
    bool conversation_awareness_flag_changed;
} AncAssistRes;

struct AncAssistState_;
typedef struct AncAssistState_ AncAssistState;

typedef enum {
    ANC_ASSIST_NOTIFY_FREQ,
    ANC_ASSIST_NOTIFY_QTY
} anc_assist_notify_t;
typedef void (*anc_assist_notify_func_t)(anc_assist_notify_t msg, void *data, uint32_t value);

static POSSIBLY_UNUSED inline bool any_of_algo_status(anc_assist_algo_status_t *status, uint32_t len, anc_assist_algo_status_t expected_status)
{
	for (uint32_t i = 0; i < len; i++) {
		if (status[i] == expected_status)
			return true;
	}

	return false;
}

static POSSIBLY_UNUSED bool any_of_algo_id(anc_assist_algo_id_t *id, uint32_t num, anc_assist_algo_id_t expected_id)
{
    for (uint32_t i = 0; i < num; i++) {
        if (id[i] == expected_id)
            return true;
    }

    return false;
}

static POSSIBLY_UNUSED inline bool any_of_u32(uint32_t *status, uint32_t len, uint32_t expected_status)
{
	for (uint32_t i = 0; i < len; i++) {
		if (status[i] == expected_status)
			return true;
	}

	return false;
}

static POSSIBLY_UNUSED inline bool all_of_u32(uint32_t *status, uint32_t len, uint32_t expected_status)
{
	for (uint32_t i = 0; i < len; i++) {
		if (status[i] != expected_status)
			return false;
	}

	return true;
}


static POSSIBLY_UNUSED inline bool any_of_bool(bool *status, uint32_t len, bool expected_status)
{
	for (uint32_t i = 0; i < len; i++) {
		if (status[i] == expected_status)
			return true;
	}

	return false;
}

static POSSIBLY_UNUSED inline bool all_of_bool(bool *status, uint32_t len, bool expected_status)
{
	for (uint32_t i = 0; i < len; i++) {
		if (status[i] != expected_status)
			return false;
	}

	return true;
}

AncAssistState *anc_assist_create(int sample_rate, int sample_bits, int ch_num, int frame_size, const AncAssistConfig *cfg, anc_assist_notify_func_t callback, custom_allocator *allocator);
int32_t anc_assist_destroy(AncAssistState *st);
AncAssistRes anc_assist_process(AncAssistState *st, float **ff_mic, uint8_t ff_ch_num, float **fb_mic, uint8_t fb_ch_num, float **talk_mic, uint8_t talk_ch_num, float **ref, uint8_t ref_ch_num, float *vpu_mic, uint32_t frame_len);
int32_t anc_assist_set_cfg_sync(AncAssistState *st, AncAssistConfig *cfg);
int32_t anc_assist_set_cfg(AncAssistState *st, AncAssistConfig *cfg);

void anc_assist_set_anc_working_status(AncAssistState *st, int32_t on);
void anc_assist_reset_pilot_state(AncAssistState *st);
int32_t anc_assist_pilot_get_play_data(AncAssistState *st, float *pcm_buf, uint32_t pcm_len);
int32_t anc_assist_pilot_set_play_fadeout(AncAssistState *st);
int32_t anc_assist_pilot_set_play_sample_rate(AncAssistState *st, int32_t sample_rate);

int32_t anc_assist_get_required_mips(AncAssistState *st);

// private function for prompt adaptive anc
int32_t anc_assist_get_prompt_anc_index(AncAssistState *st,int32_t * default_anc_index, float *band1, float *band2, float *band3, int channel_idx);
int32_t anc_assist_set_prompt_anc_calib(AncAssistState *st,int channel_idx, float band1_calib, float band2_calib, float band3_calib);

int32_t anc_assist_auto_eq_selection_set_working_status(AncAssistState *st,int32_t status,int channel_idx);
int32_t anc_assist_auto_eq_selection_get_eq_index(AncAssistState *st,int channel_idx);

int32_t assist_prompt_set_working_status(uint32_t status);
int32_t anc_assist_algo_reset_impl(AncAssistState *st, AncAssistConfig *cfg);
void anc_assist_set_custom_leak_working_status(int32_t status);
#ifdef __cplusplus
}
#endif

#endif
