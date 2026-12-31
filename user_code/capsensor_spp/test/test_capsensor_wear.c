#include <stdio.h>
#include <stdlib.h>
// The const defaults, normally in capsensor_driver.c
#include "tgt_hardware_capsensor.h"
#include "capsensor_algorithm.c"
#undef cap_wear_config
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", g_name, __LINE__, #c); exit(1); } } while (0)
#define SAMPLES_VALID 11    // 4 for the baseline + 8 for the filters, the last one is used at once

const WearConfig cap_wear_config =
{
    WORKING_CH4, WORKING_CH6, WORKING_CH1, WORKING_CH3,
    CAP_WEAR_THRESHOLD_HIGH1, CAP_WEAR_THRESHOLD_HIGH2, CAP_WEAR_THRESHOLD_LOW1, CAP_WEAR_THRESHOLD_LOW2,
    CAP_WEAR_TWOPAD_THRESHOLD1, CAP_WEAR_TWOPAD_STATE_WIN1, CAP_WEAR_EAR_ON_STATE_WIN, CAP_WEAR_EAR_OFF_STATE_WIN,
    CAP_WEAR_OFFSET0_UPDATE_THRESHOLD, CAP_WEAR_OFFSET1_UPDATE_THRESHOLD,
    CAP_WEAR_JUMP_THRESHOLD1, CAP_WEAR_JUMP_THRESHOLD2, CAP_WEAR_ON_DELAY_COUNT, CAP_WEAR_ON_DELAY_MSE_TH,
    CAP_WEAR_OUT_BOX_COUNT, CAP_WEAR_IN_BOX_COUNT, CAP_WEAR_IN_BOX_DIFF1, CAP_WEAR_IN_BOX_DIFF2, CAP_WEAR_OFFSET_MAX,
    CAP_WEAR_OFFSET0_UPDATE_STD, CAP_WEAR_OFFSET1_UPDATE_STD,
};

static const char *g_name;
const TouchConfig cap_touch_config;    // touch is not used
static int g_on_events, g_off_events, g_reason, g_state;

// touch: signal of the ear on the detect channels, base: detect - reference without ear
static void run(int samples, int touch, int base)
{
    struct capsensor_sample_data data[CAP_CHNUM];
    uint32_t sum[CAP_CHNUM];

    for (int n = 0; n < samples; n++)
    {
        int before = g_state, reason;
        CAP_KEY_STATUS status;

        memset(data, 0, sizeof(data));
        for (int i = 0; i < CAP_CHNUM; i++) data[i].sdm = 300000 + (n % 3) * 10;
        data[4].sdm += base + touch;
        data[6].sdm += base + touch;
        status = capsensor_wear_process(data, CAP_CHNUM, sum, CAP_CHNUM);
        capsensor_get_ear_state(&g_state);
        capsensor_get_offear_rootcase(&reason);
        if (g_state != before)
        {
            // The firmware event and the state must match, or the firmware misses it
            CHECK(status.event == (g_state ? CAP_KEY_EVENT_ON_EAR : CAP_KEY_EVENT_OFF_EAR));
            if (g_state) g_on_events++; else { g_off_events++; g_reason = reason; }
        }
    }
}

int main(void)
{
    WearConfig config = cap_wear_config;
    int offset0, offset1, cur0, cur1, state;

    capsensor_wear_config_init();
    g_name = "power on";
    CHECK(!capsensor_wear_is_baseline_valid());
    run(SAMPLES_VALID - 1, 0, 50000);
    CHECK(!capsensor_wear_is_baseline_valid());
    run(1, 0, 50000);
    CHECK(capsensor_wear_is_baseline_valid());
    run(60, 0, 50000);
    CHECK(g_on_events == 0);

    g_name = "on and off ear";
    run(60, 20000, 50000);
    CHECK(g_on_events == 1 && g_state == 1);
    run(60, 0, 50000);
    CHECK(g_off_events == 1 && g_state == 0 && g_reason != 0);

    g_name = "threshold from the app";
    run(60, 9000, 50000);
    CHECK(g_on_events == 1);            // below the default of pair 1
    run(60, 0, 50000);
    config.cap_wear_threshold_high1 = config.cap_wear_threshold_high2 = 7000;
    config.cap_wear_threshold_low1 = config.cap_wear_threshold_low2 = 5000;
    capsensor_wear_set_config(&config, false);
    run(60, 9000, 50000);
    CHECK(g_on_events == 2 && g_state == 1);
    capsensor_wear_set_config(&cap_wear_config, false);
    run(60, 0, 50000);
    CHECK(g_state == 0 && g_off_events == 2);

    g_name = "recalibrate";
    // The baseline moved up by more than the tracking range: wrong on ear until it is calibrated again
    run(60, 0, 70000);
    CHECK(g_state == 1 && g_on_events == 3);
    capsensor_wear_start_recalibrate();
    CHECK(!capsensor_wear_is_baseline_valid());
    run(1, 0, 70000);
    CHECK(g_state == 0 && g_off_events == 3 && g_reason == 0);
    run(SAMPLES_VALID, 0, 70000);
    CHECK(capsensor_wear_is_baseline_valid());
    run(400, 0, 70000);
    CHECK(g_on_events == 3 && g_state == 0);
    capsensor_get_app_para(&offset0, &offset1, &cur0, &cur1, &state);
    CHECK(abs(offset0 - 70000) < 50 && abs(offset1 - 70000) < 50);
    run(60, 20000, 70000);
    CHECK(g_on_events == 4 && g_state == 1);
    run(60, 0, 70000);
    CHECK(g_state == 0 && g_off_events == 4);

    g_name = "recalibrate twice";
    capsensor_wear_start_recalibrate();
    run(3, 0, 40000);
    capsensor_wear_start_recalibrate();
    run(60, 0, 40000);
    capsensor_get_app_para(&offset0, &offset1, &cur0, &cur1, &state);
    CHECK(abs(offset0 - 40000) < 50 && g_on_events == 4);

    g_name = "start phase after recalibrate";
    config = cap_wear_config;
    config.cap_wear_offset0_update_std = config.cap_wear_offset1_update_std = 0;    // never stable
    config.cap_wear_out_box_count = 200;
    capsensor_wear_set_config(&config, false);
    run(60, 0, 35000);      // the start phase is over: the baseline does not go down
    capsensor_get_app_para(&offset0, &offset1, &cur0, &cur1, &state);
    CHECK(abs(offset0 - 40000) < 50);
    capsensor_wear_start_recalibrate();
    run(SAMPLES_VALID + 1, 0, 40000);
    run(150, 0, 35000);     // now it does, without the stable condition
    capsensor_get_app_para(&offset0, &offset1, &cur0, &cur1, &state);
    CHECK(abs(offset0 - 35000) < 50 && abs(offset1 - 35000) < 50 && g_on_events == 4);
    capsensor_wear_set_config(&cap_wear_config, false);
    capsensor_wear_start_recalibrate();
    run(60, 0, 40000);

    g_name = "on ear delay";
    config = cap_wear_config;
    config.cap_wear_on_delay_mse_th = 0;    // never stable: the delay always runs to the end
    capsensor_wear_set_config(&config, true);
    run(40, 20000, 40000);
    CHECK(g_on_events == 4);
    capsensor_wear_set_config(&cap_wear_config, false);     // switched off while it waits
    run(30, 20000, 40000);
    CHECK(g_on_events == 5 && g_state == 1);

    printf("capsensor wear detection: all tests passed\n");
    return 0;
}
