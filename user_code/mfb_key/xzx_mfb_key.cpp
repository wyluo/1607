#include <string.h>
#include "cmsis_os2.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "app_key.h"
#include "besbt.h"
#include "btapp.h"
#include "app_bt.h"
#include "hfp_api.h"
#include "bts_am_api.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"
#include "bta_tws_ux_api.h"
#include "ota_control.h"
#include "app_ibrt_keyboard.h"
#include "app_ibrt_customif_cmd.h"
#include "xzx_side.h"
#include "xzx_mfb_key_core.h"
#include "xzx_mfb_key.h"

// Checked again and again while a phone streams. A short notification sound is not reported as "playing"
#define MFB_KEY_MUSIC_CHECK_MS           1500

typedef struct
{
    uint8_t side;
    uint8_t event;
} __attribute__((packed)) mfb_key_pkt_t;

// Everything runs in the BT thread, keys, TWS commands and the timer only post an event
enum
{
    MFB_KEY_EVT_LOCAL_KEY,
    MFB_KEY_EVT_PEER_KEY,
    MFB_KEY_EVT_TICK,
    MFB_KEY_EVT_MUSIC,
};

#define MFB_KEY_PARAM(side, event)       (((uint32_t)(side) << 8) | (event))
#define MFB_KEY_PARAM_SIDE(param)        ((mfb_key_side_t)(((param) >> 8) & 0xFF))
#define MFB_KEY_PARAM_EVENT(param)       ((mfb_key_event_t)((param) & 0xFF))

static osTimerId_t g_tick_timer;
static osTimerId_t g_music_timer;
static bool g_ready;
static mfb_key_side_t g_side;

static void mfb_key_read_state(mfb_key_in_t *in)
{
    memset(in, 0, sizeof(*in));
    in->now_ms = osKernelGetTickCount();     // 1 ms tick, wraps at 32 bits
    in->blocked = ota_is_in_progress();
    in->audio_call_device = bts_am_get_curr_playing_sco();
    in->call_device = bts_am_get_hfp_device_for_user_action();
    in->music_device = bts_am_get_curr_a2dp_device();

    for (uint8_t id = 0; id < BT_DEVICE_NUM && id < MFB_KEY_DEVICE_MAX; id++)
    {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(id);
        mfb_key_device_t *device = &in->device[id];

        if (curr_device == NULL || !curr_device->acl_is_connected)
        {
            continue;
        }
        device->connected = true;
        memcpy(device->address, curr_device->remote.address, sizeof(device->address));
        device->hfp_connected = curr_device->hf_conn_flag;
        device->a2dp_connected = curr_device->a2dp_conn_flag;
        // BES sets the flag with every play / forward / backward key, also if the phone stays paused
        device->playing = curr_device->avrcp_remote_support_playback_status_change_event ?
                          curr_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_PLAYING :
                          curr_device->a2dp_play_pause_flag;
        if (!device->hfp_connected)
        {
            continue;
        }
        device->call_active = curr_device->hfchan_call == BT_HFP_CALL_ACTIVE;
        device->call_audio = curr_device->hf_audio_state == BT_HFP_AUDIO_CON;
        device->assistant = curr_device->hf_channel && btif_hf_is_voice_rec_active(curr_device->hf_channel);
        device->call_setup = curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN ? MFB_KEY_CALL_SETUP_IN :
                             curr_device->hfchan_callSetup >= BT_HFP_CALL_SETUP_OUT ? MFB_KEY_CALL_SETUP_OUT :
                             MFB_KEY_CALL_SETUP_NONE;
        device->call_held = curr_device->hf_callheld == BT_HFP_CALL_HELD_ACTIVE ? MFB_KEY_CALL_HELD_WITH_ACTIVE :
                            curr_device->hf_callheld == BT_HFP_CALL_HELD_NO_ACTIVE ? MFB_KEY_CALL_HELD_ONLY :
                            MFB_KEY_CALL_HELD_NONE;
    }
}

static void mfb_key_log_state(const mfb_key_in_t *in, const char *from, uint32_t param)
{
    TRACE(0, "[XZX_MFB] %s key side=%d event=%d, ota=%d sco=%x hfp=%x a2dp=%x", from,
          MFB_KEY_PARAM_SIDE(param), MFB_KEY_PARAM_EVENT(param), in->blocked, in->audio_call_device,
          in->call_device, in->music_device);
    for (uint8_t id = 0; id < MFB_KEY_DEVICE_MAX; id++)
    {
        const mfb_key_device_t *device = &in->device[id];

        if (device->connected)
        {
            TRACE(0, "[XZX_MFB] d%x hfp=%d a2dp=%d play=%d setup=%d call=%d held=%d sco=%d assistant=%d", id,
                  device->hfp_connected, device->a2dp_connected, device->playing, device->call_setup,
                  device->call_active, device->call_held, device->call_audio, device->assistant);
        }
    }
}

static void mfb_key_event_handler(uint32_t evt, uint32_t param)
{
    bool slave = bta_tws_get_sync_state() == BTA_TWS_SYNCED && bta_tws_get_ui_role() == BT_IBRT_SLAVE;
    mfb_key_in_t in;

    if (evt == MFB_KEY_EVT_LOCAL_KEY && slave)
    {
        mfb_key_pkt_t pkt = {(uint8_t)MFB_KEY_PARAM_SIDE(param), (uint8_t)MFB_KEY_PARAM_EVENT(param)};

        TRACE(0, "[XZX_MFB] slave, key to master side=%d event=%d", pkt.side, pkt.event);
        tws_ctrl_send_cmd(APP_IBRT_CUSTOM_CMD_XZX_MFB_KEY, (uint8_t *)&pkt, sizeof(pkt));
        return;
    }
    if (evt == MFB_KEY_EVT_PEER_KEY && slave)
    {
        TRACE(0, "[XZX_MFB] role changed, peer key dropped");
        return;
    }

    mfb_key_read_state(&in);
    if (evt == MFB_KEY_EVT_TICK)
    {
        mfb_key_on_tick(&in);
        return;
    }
    if (evt == MFB_KEY_EVT_MUSIC)
    {
        mfb_key_on_music(&in);
        for (uint8_t id = 0; id < BT_DEVICE_NUM; id++)
        {
            // Music may start later on a stream that is already open
            if (app_bt_get_device(id)->acl_is_connected && app_bt_get_device(id)->a2dp_streamming)
            {
                osTimerStart(g_music_timer, MFB_KEY_MUSIC_CHECK_MS);
                break;
            }
        }
        return;
    }
    mfb_key_log_state(&in, evt == MFB_KEY_EVT_LOCAL_KEY ? "local" : "peer", param);
    mfb_key_on_key(&in, MFB_KEY_PARAM_SIDE(param), MFB_KEY_PARAM_EVENT(param));
}

static void mfb_key_post_event(uint32_t evt, uint32_t param)
{
    if (!g_ready)
    {
        return;     // TWS and music can be up before the key init
    }
    app_bt_start_custom_function_in_bt_thread(evt, param, (uint32_t)(uintptr_t)mfb_key_event_handler);
}

static void mfb_key_tick_timer_handler(void *arg)
{
    mfb_key_post_event(MFB_KEY_EVT_TICK, 0);
}

static void mfb_key_music_timer_handler(void *arg)
{
    mfb_key_post_event(MFB_KEY_EVT_MUSIC, 0);
}

static void mfb_key_set_tick_callback(bool on)
{
    if (on)
    {
        osTimerStart(g_tick_timer, MFB_KEY_TICK_MS);
    }
    else
    {
        osTimerStop(g_tick_timer);
    }
}

static void mfb_key_action_callback(mfb_key_action_t action, uint8_t device_id)
{
    static const uint8_t user_action[] =
    {
        [MFB_KEY_ACTION_PLAY] = IBRT_ACTION_PLAY,
        [MFB_KEY_ACTION_PAUSE] = IBRT_ACTION_PAUSE,
        [MFB_KEY_ACTION_FORWARD] = IBRT_ACTION_FORWARD,
        [MFB_KEY_ACTION_BACKWARD] = IBRT_ACTION_BACKWARD,
        [MFB_KEY_ACTION_VOLUME_UP] = IBRT_ACTION_LOCAL_VOLUP,
        [MFB_KEY_ACTION_VOLUME_DOWN] = IBRT_ACTION_LOCAL_VOLDN,
        [MFB_KEY_ACTION_ASSISTANT_OPEN] = IBRT_ACTION_OPEN_VOICE_ASSISTANT,
        [MFB_KEY_ACTION_ASSISTANT_CLOSE] = IBRT_ACTION_CLOSE_VOICE_ASSISTANT,
        [MFB_KEY_ACTION_ANSWER] = IBRT_ACTION_ANSWER,
        [MFB_KEY_ACTION_HANGUP] = IBRT_ACTION_HANGUP,
        [MFB_KEY_ACTION_RELEASE_AND_ACCEPT] = IBRT_ACTION_RELEASE_ACTIVE_ACCEPT_ANOTHER,
        [MFB_KEY_ACTION_REJECT_WAITING] = IBRT_ACTION_3WAY_HUNGUP_INCOMING,
        [MFB_KEY_ACTION_AUDIO_TO_EARPHONE] = IBRT_ACTION_HFSCO_CREATE,
        [MFB_KEY_ACTION_RELEASE_HELD] = IBRT_ACTION_RELEASE_HOLD_CALL,
        [MFB_KEY_ACTION_RESUME_HELD] = IBRT_ACTION_HOLD_ACTIVE_CALL,
        [MFB_KEY_ACTION_HOLD] = IBRT_ACTION_HOLD_ACTIVE_CALL,
    };

    // Same rule as a2dp_handleKey()
    if (action == MFB_KEY_ACTION_PAUSE)
    {
        app_bt_manager.a2dp_last_paused_device = device_id;
    }
    else if (action == MFB_KEY_ACTION_PLAY || action == MFB_KEY_ACTION_FORWARD || action == MFB_KEY_ACTION_BACKWARD)
    {
        app_bt_manager.a2dp_last_paused_device = BT_DEVICE_INVALID_ID;
    }

    TRACE(0, "[XZX_MFB] action=%d d%x", action, device_id);
    app_ibrt_if_start_user_action_v2(device_id, user_action[action], 0, 0);
}

static void mfb_key_handler(APP_KEY_STATUS *status, void *param)
{
    mfb_key_event_t event;

    switch (status->event)
    {
        case APP_KEY_EVENT_CLICK:
            event = MFB_KEY_EVENT_CLICK;
            break;
        case APP_KEY_EVENT_DOUBLECLICK:
            event = MFB_KEY_EVENT_DOUBLE_CLICK;
            break;
        case APP_KEY_EVENT_TRIPLECLICK:
            event = MFB_KEY_EVENT_TRIPLE_CLICK;
            break;
        case APP_KEY_EVENT_ULTRACLICK:
            event = MFB_KEY_EVENT_FOUR_CLICK;
            break;
        case APP_KEY_EVENT_LONGPRESS:
        case APP_KEY_EVENT_REPEAT:
            event = MFB_KEY_EVENT_VOLUME;
            break;
        default:
            return;
    }
    mfb_key_post_event(MFB_KEY_EVT_LOCAL_KEY, MFB_KEY_PARAM(g_side, event));
}

void xzx_mfb_key_init(void)
{
    static const mfb_key_ops_t ops =
    {
        .action = mfb_key_action_callback,
        .set_tick = mfb_key_set_tick_callback,
    };
    // Keys that are not listed do nothing, e.g. five clicks and the 5 s press (BES: power off)
    static const APP_KEY_HANDLE key_cfg[] =
    {
        {{APP_KEY_CODE_PWR, APP_KEY_EVENT_CLICK}, "mfb key", mfb_key_handler, NULL},
        {{APP_KEY_CODE_PWR, APP_KEY_EVENT_DOUBLECLICK}, "mfb key", mfb_key_handler, NULL},
        {{APP_KEY_CODE_PWR, APP_KEY_EVENT_TRIPLECLICK}, "mfb key", mfb_key_handler, NULL},
        {{APP_KEY_CODE_PWR, APP_KEY_EVENT_ULTRACLICK}, "mfb key", mfb_key_handler, NULL},
        {{APP_KEY_CODE_PWR, APP_KEY_EVENT_LONGPRESS}, "mfb key", mfb_key_handler, NULL},
        {{APP_KEY_CODE_PWR, APP_KEY_EVENT_REPEAT}, "mfb key", mfb_key_handler, NULL},
    };

    if (!g_ready)
    {
        g_side = xzx_side_get() == XZX_SIDE_RIGHT ? MFB_KEY_SIDE_RIGHT : MFB_KEY_SIDE_LEFT;
        g_tick_timer = osTimerNew(mfb_key_tick_timer_handler, osTimerPeriodic, NULL, NULL);
        g_music_timer = osTimerNew(mfb_key_music_timer_handler, osTimerOnce, NULL, NULL);
        ASSERT(g_tick_timer && g_music_timer, "[XZX_MFB] no timer");
        mfb_key_core_init(&ops);
        g_ready = true;
    }

    app_key_handle_clear();
    for (uint8_t i = 0; i < ARRAY_SIZE(key_cfg); i++)
    {
        app_key_handle_registration(&key_cfg[i]);
    }
    TRACE(0, "[XZX_MFB] init, side=%d", g_side);
}

void xzx_mfb_key_music_started(void)
{
    if (g_ready)
    {
        osTimerStart(g_music_timer, MFB_KEY_MUSIC_CHECK_MS);
    }
}

void xzx_mfb_key_tws_cmd_send(uint8_t *p_buff, uint16_t length)
{
    bts_tws_if_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_XZX_MFB_KEY, p_buff, length);
}

void xzx_mfb_key_tws_cmd_received(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    mfb_key_pkt_t pkt;

    if (length < sizeof(pkt))
    {
        return;
    }
    memcpy(&pkt, p_buff, sizeof(pkt));
    mfb_key_post_event(MFB_KEY_EVT_PEER_KEY, MFB_KEY_PARAM(pkt.side, pkt.event));
}
