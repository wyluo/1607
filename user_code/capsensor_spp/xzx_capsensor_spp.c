#include <stdio.h>
#include <string.h>
#include "cmsis.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "tgt_hardware_capsensor.h"
#include "capsensor_algorithm.h"
#include "app_spp_uart_debug.h"
#include "xzx_side.h"
#include "xzx_capsensor_spp_core.h"
#include "xzx_capsensor_spp.h"

#define CAPSENSOR_SPP_FULL_SCALE     1048575     // 20 bit SDM value
#define CAPSENSOR_SPP_REVISION       "REV_INFO=" // in sys_build_info: REV_INFO=<git revision>:<target>

#if CAP_CHNUM > CAPSENSOR_SPP_CHANNEL_MAX
#error "The protocol supports up to 8 cap sensor channels"
#endif

extern const char sys_build_info[];
extern void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1, uint8_t *fw_rev_2, uint8_t *fw_rev_3);

static void capsensor_spp_send_callback(uint8_t *data, uint16_t length)
{
    app_spp_server_send_data(data, length);     // copies the data
}

static void capsensor_spp_get_info_callback(capsensor_spp_info_t *info)
{
    uint8_t version[4] = {0};
    const char *revision = strstr(sys_build_info, CAPSENSOR_SPP_REVISION);
    int revision_length = 0;

    info->side = xzx_side_get() == XZX_SIDE_LEFT ? 1 : 2;
    info->channel_num = CAP_CHNUM;
    info->sample_interval_ms = CAP_SAMP_FS;
    info->detect_channel[0] = cap_wear_config.wear_detect_channel_0;
    info->detect_channel[1] = cap_wear_config.wear_detect_channel_1;
    info->reference_channel[0] = cap_wear_config.wear_reference_channel_0;
    info->reference_channel[1] = cap_wear_config.wear_reference_channel_1;
    info->full_scale = CAPSENSOR_SPP_FULL_SCALE;

    // For example "0.0.1.0 12986537"
    system_get_info(&version[0], &version[1], &version[2], &version[3]);
    if (revision != NULL)
    {
        revision += strlen(CAPSENSOR_SPP_REVISION);
        revision_length = (int)strcspn(revision, ":\r\n");
    }
    else
    {
        revision = "";
    }
    snprintf(info->version, sizeof(info->version), "%u.%u.%u.%u %.*s",
             version[0], version[1], version[2], version[3], revision_length, revision);
}

static uint32_t capsensor_spp_lock_callback(void)
{
    return int_lock();
}

static void capsensor_spp_unlock_callback(uint32_t lock)
{
    int_unlock(lock);
}

static const capsensor_spp_ops_t g_capsensor_spp_ops =
{
    .send = capsensor_spp_send_callback,
    .get_info = capsensor_spp_get_info_callback,
    .lock = capsensor_spp_lock_callback,
    .unlock = capsensor_spp_unlock_callback,
};

void xzx_capsensor_spp_init(void)
{
    const int32_t defaults[CAPSENSOR_SPP_PARAM_NUM] =
    {
        [CAPSENSOR_SPP_PARAM_ON_THRESHOLD0]    = cap_wear_config.cap_wear_threshold_high1,
        [CAPSENSOR_SPP_PARAM_ON_THRESHOLD1]    = cap_wear_config.cap_wear_threshold_high2,
        [CAPSENSOR_SPP_PARAM_OFF_THRESHOLD0]   = cap_wear_config.cap_wear_threshold_low1,
        [CAPSENSOR_SPP_PARAM_OFF_THRESHOLD1]   = cap_wear_config.cap_wear_threshold_low2,
        [CAPSENSOR_SPP_PARAM_ON_COUNT]         = cap_wear_config.cap_wear_ear_on_state_win,
        [CAPSENSOR_SPP_PARAM_OFF_COUNT]        = cap_wear_config.cap_wear_ear_off_state_win,
        [CAPSENSOR_SPP_PARAM_SUM_THRESHOLD]    = (int32_t)cap_wear_config.cap_wear_twopad_threshold1,
        [CAPSENSOR_SPP_PARAM_SUM_COUNT]        = cap_wear_config.cap_wear_twopad_state_win1,
        [CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD0]  = cap_wear_config.cap_wear_jump_threshold1,
        [CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD1]  = cap_wear_config.cap_wear_jump_threshold2,
        [CAPSENSOR_SPP_PARAM_BASELINE_TRACK0]  = cap_wear_config.cap_wear_offset0_update_threshold,
        [CAPSENSOR_SPP_PARAM_BASELINE_TRACK1]  = cap_wear_config.cap_wear_offset1_update_threshold,
        [CAPSENSOR_SPP_PARAM_BASELINE_STABLE0] = cap_wear_config.cap_wear_offset0_update_std,
        [CAPSENSOR_SPP_PARAM_BASELINE_STABLE1] = cap_wear_config.cap_wear_offset1_update_std,
        [CAPSENSOR_SPP_PARAM_START_COUNT]      = cap_wear_config.cap_wear_out_box_count,
        [CAPSENSOR_SPP_PARAM_ON_DELAY_ENABLE]  = 0,     // on_ear_delay_enable in capsensor_algorithm.c
        [CAPSENSOR_SPP_PARAM_ON_DELAY_COUNT]   = cap_wear_config.cap_wear_on_delay_count,
        [CAPSENSOR_SPP_PARAM_ON_DELAY_STABLE]  = cap_wear_config.cap_wear_on_delay_mse_th,
    };

    capsensor_spp_core_init(&g_capsensor_spp_ops, defaults);
}

void xzx_capsensor_spp_on_connection(void)
{
    capsensor_spp_core_on_connection();
}

void xzx_capsensor_spp_on_receive(const uint8_t *data, uint16_t length)
{
    capsensor_spp_core_on_receive(data, length);
}

void xzx_capsensor_spp_before_sample(void)
{
    int32_t values[CAPSENSOR_SPP_PARAM_NUM];

    if (capsensor_spp_core_take_config(values))
    {
        WearConfig config = cap_wear_config;    // the channels stay as they are

        config.cap_wear_threshold_high1 = values[CAPSENSOR_SPP_PARAM_ON_THRESHOLD0];
        config.cap_wear_threshold_high2 = values[CAPSENSOR_SPP_PARAM_ON_THRESHOLD1];
        config.cap_wear_threshold_low1 = values[CAPSENSOR_SPP_PARAM_OFF_THRESHOLD0];
        config.cap_wear_threshold_low2 = values[CAPSENSOR_SPP_PARAM_OFF_THRESHOLD1];
        config.cap_wear_ear_on_state_win = values[CAPSENSOR_SPP_PARAM_ON_COUNT];
        config.cap_wear_ear_off_state_win = values[CAPSENSOR_SPP_PARAM_OFF_COUNT];
        config.cap_wear_twopad_threshold1 = values[CAPSENSOR_SPP_PARAM_SUM_THRESHOLD];
        config.cap_wear_twopad_state_win1 = values[CAPSENSOR_SPP_PARAM_SUM_COUNT];
        config.cap_wear_jump_threshold1 = values[CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD0];
        config.cap_wear_jump_threshold2 = values[CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD1];
        config.cap_wear_offset0_update_threshold = values[CAPSENSOR_SPP_PARAM_BASELINE_TRACK0];
        config.cap_wear_offset1_update_threshold = values[CAPSENSOR_SPP_PARAM_BASELINE_TRACK1];
        config.cap_wear_offset0_update_std = values[CAPSENSOR_SPP_PARAM_BASELINE_STABLE0];
        config.cap_wear_offset1_update_std = values[CAPSENSOR_SPP_PARAM_BASELINE_STABLE1];
        config.cap_wear_out_box_count = values[CAPSENSOR_SPP_PARAM_START_COUNT];
        config.cap_wear_on_delay_count = values[CAPSENSOR_SPP_PARAM_ON_DELAY_COUNT];
        config.cap_wear_on_delay_mse_th = values[CAPSENSOR_SPP_PARAM_ON_DELAY_STABLE];
        capsensor_wear_set_config(&config, values[CAPSENSOR_SPP_PARAM_ON_DELAY_ENABLE] != 0);
        TRACE(0, "[XZX_CAP_SPP] config on:%d/%d off:%d/%d count:%d/%d", config.cap_wear_threshold_high1,
              config.cap_wear_threshold_high2, config.cap_wear_threshold_low1, config.cap_wear_threshold_low2,
              config.cap_wear_ear_on_state_win, config.cap_wear_ear_off_state_win);
    }
    if (capsensor_spp_core_take_recalibrate())
    {
        TRACE(0, "[XZX_CAP_SPP] recalibrate");
        capsensor_wear_start_recalibrate();
    }
}

void xzx_capsensor_spp_after_sample(const struct capsensor_sample_data *data)
{
    capsensor_spp_sample_t sample;
    int baseline[2];
    int current[2];
    int diff[2];
    int min_baseline[2];
    int unused[3];
    int on_ear = 0;
    int off_ear_reason = 0;

    capsensor_get_app_para(&baseline[0], &baseline[1], &current[0], &current[1], &on_ear);
    capsensor_get_diff(&diff[0], &diff[1], &unused[0], &unused[1], &unused[2]);
    capsensor_get_max_offset(&min_baseline[0], &min_baseline[1]);
    capsensor_get_offear_rootcase(&off_ear_reason);

    memset(&sample, 0, sizeof(sample));
    sample.now_ms = GET_CURRENT_MS();
    sample.on_ear = on_ear != 0;
    sample.baseline_valid = capsensor_wear_is_baseline_valid();
    sample.off_ear_reason = (uint8_t)off_ear_reason;
    sample.channel_num = CAP_CHNUM;
    for (uint32_t i = 0; i < CAPSENSOR_SPP_PAIR_NUM; i++)
    {
        sample.baseline[i] = baseline[i];
        sample.current[i] = current[i];
        sample.diff[i] = diff[i];
        sample.min_baseline[i] = min_baseline[i];
    }

    // The driver sorts the samples by channel number
    for (uint32_t i = 0; i < CAP_CHNUM * CAP_REPNUM; i++)
    {
        sample.raw[i / CAP_REPNUM] += data[i].sdm;
    }
    capsensor_spp_core_on_sample(&sample);
}

bool xzx_capsensor_spp_is_v1_on(void)
{
    return capsensor_spp_core_is_v1_on();
}
