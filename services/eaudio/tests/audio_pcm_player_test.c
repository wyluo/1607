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
#if defined(EAUDIO_ON) && defined(EAUDIO_TEST) && defined(UTILS_ESHELL_EN) && defined(AUDIO_PCM_PLAYER)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eshell.h"

#include "bluetooth_bt_api.h"
#include "app_bt_audio.h"

static audio_pcm_player_t audio_pcm_player;

static int audio_pcm_player_callback(audio_pcm_player_event_t event, audio_pcm_player_event_param_t *param)
{
    eshell_putstring_nl("audio_pcm_player_callback:event=0x%x", event);

    return 0;
}

static void audio_pcm_player_open_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("audio_pcm_player_open test...");
    audio_pcm_player_open(&audio_pcm_player, audio_pcm_player_callback, NULL);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "audio_pcm_player_open", "audio pcm player open", audio_pcm_player_open_test_cmd);

static void audio_pcm_player_start_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("audio_pcm_player_start test...");
    audio_pcm_player_start(&audio_pcm_player);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "audio_pcm_player_start", "audio pcm player start", audio_pcm_player_start_test_cmd);

static void audio_pcm_player_stop_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("audio_pcm_player_stop test...");
    audio_pcm_player_stop(&audio_pcm_player);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "audio_pcm_player_stop", "audio pcm player stop", audio_pcm_player_stop_test_cmd);

static void audio_pcm_player_close_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("audio_pcm_player_close test...");
    audio_pcm_player_close(&audio_pcm_player);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "audio_pcm_player_close", "audio pcm player close", audio_pcm_player_close_test_cmd);

#endif