/***************************************************************************
 *
 * Copyright 2015-2020 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#if defined(EAUDIO_ON) && defined(EAUDIO_TEST) && defined(UTILS_ESHELL_EN)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eshell.h"

#include "eaudio.h"
#include "eaudio_track.h"
#include "eaudio_device_timer.h"
#include "eaudio_device_a2dp_source_thread_delay.h"

#include "cmsis_os.h"

static eaudio_track_t *audio_track = NULL;
static eaudio_buffer_t track_buffer;
static eaudio_track_param_t track_param;
static char audio_track_running = 0;

static unsigned char track_buff[4096];

#define STACK_SIZE (1024)

static void track_test_thread(void const *argument);
osThreadDef(track_test_thread, osPriorityNormal, 1, STACK_SIZE, "track_test_thread");
osThreadId track_test_thread_id;

static const short tone_1k_samp_48k[] = {
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
    0, 3422, 6785, 10032, 13107, 15958, 18536, 20797, 22702, 24219, 25321, 25990, 26214, 25990,
    25321, 24219, 22702, 20797, 18536, 15958, 13107, 10032, 6785, 3422, 0, -3422, -6785, -10032,
    -13107, -15958, -18536, -20797, -22702, -24219, -25321, -25990, -26214, -25990, -25321, -24219,
    -22702, -20797, -18536, -15958, -13107, -10032, -6785, -3422,
};

static void track_test_thread(void const *argument)
{
    while (1) {
        if (audio_track_running) {
            if (audio_track != NULL) {
                EAUDIO_LOGD("write_track:len=%d", sizeof(tone_1k_samp_48k));
                eaudio_track_write(audio_track, (unsigned char *)tone_1k_samp_48k, sizeof(tone_1k_samp_48k));
            }
            osDelay(1);
        }
        else {
            osDelay(10);
        }
    }
}

static void eaudio_track_callback(eaudio_track_event_t event, eaudio_track_event_param_t *param)
{
    eshell_putstring_nl("eaudio_track_callback:event=0x%x %s", event, eaudio_track_event_2_str(event));
}

static void eaudio_track_test_start_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track test start...");
    eaudio_init();
    eaudio_open();
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_track_test_start", "audio track test start", eaudio_track_test_start_cmd);

static void eaudio_track_open_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_open ...");
    track_buffer.buff     = track_buff;
    track_buffer.buff_len = sizeof(track_buff);

    track_param.name               = "track_test";
    track_param.buf                = &track_buffer;
    track_param.format.bits        = EAUDIO_BITS_16;
    track_param.format.channel_num = EAUDIO_CHANNEL_NUM_2;
    track_param.format.sample_rate = EAUDIO_SAMPLERATE_16000;
    track_param.device_type        = EAUDIO_DEVICE_OUT_PRIMARY;

    audio_track = eaudio_track_alloc(&track_param, eaudio_track_callback, NULL);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_track_open", "audio track open", eaudio_track_open_test_cmd);

static void eaudio_track_start_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_start ...");
    audio_track_running = 1;
    track_test_thread_id = osThreadCreate(osThread(track_test_thread), NULL);
    eaudio_track_start(audio_track);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_track_start", "audio track start", eaudio_track_start_test_cmd);

static void eaudio_track_stop_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_stop ...");
    audio_track_running = 0;
    eaudio_track_stop(audio_track);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_track_stop", "audio track stop", eaudio_track_stop_test_cmd);

static void eaudio_track_close_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_close ...");
    eaudio_track_free(audio_track);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_track_close", "audio track close", eaudio_track_close_test_cmd);

static void eaudio_plugin_timer_device_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_plugin_timer_device ...");
    eaudio_device_register(&eaudio_device_timer);
    eaudio_device_update(EAUDIO_DEVICE_OUT_TIMER, EAUDIO_DEVICE_PLUG_IN);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_plugin_timer_device", "plug in timer device", eaudio_plugin_timer_device_test_cmd);

static void eaudio_plugout_timer_device_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_plugout_timer_device ...");
    eaudio_device_update(EAUDIO_DEVICE_OUT_TIMER, EAUDIO_DEVICE_PLUG_OUT);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_plugout_timer_device", "plug out timer device", eaudio_plugout_timer_device_test_cmd);

static void eaudio_plugin_a2dp_source_device_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_plugin_a2dp_source_device ...");
    eaudio_device_register(&eaudio_device_a2dp_source_thread_delay);
    eaudio_device_update(EAUDIO_DEVICE_OUT_A2DP_SOURCE, EAUDIO_DEVICE_PLUG_IN);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_plugin_a2dp_source_device", "plug in a2dp_source device", eaudio_plugin_a2dp_source_device_test_cmd);

static void eaudio_plugout_a2dp_source_device_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_plugout_a2dp_source_device ...");
    eaudio_device_update(EAUDIO_DEVICE_OUT_A2DP_SOURCE, EAUDIO_DEVICE_PLUG_OUT);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eaudio_plugout_a2dp_source_device", "plug out a2dp_source device", eaudio_plugout_a2dp_source_device_test_cmd);

#endif