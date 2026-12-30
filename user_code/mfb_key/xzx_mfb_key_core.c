#include <string.h>
#include "xzx_mfb_key_core.h"

typedef enum
{
    MFB_KEY_NEXT_NONE,
    MFB_KEY_NEXT_ANSWER,
    MFB_KEY_NEXT_SWITCH_AUDIO,
} mfb_key_next_t;

static struct
{
    const mfb_key_ops_t *ops;
    // Two phones: what to do with next_device when the call of ended_device is over
    mfb_key_next_t next;
    uint8_t ended_device;
    uint8_t next_device;
    bool ended;
    bool ended_had_held;    // the phone may go on with its call on hold, that does not count
    uint32_t next_start_ms;
    uint32_t ended_ms;
    bool has_last_played;
    uint8_t last_played_address[MFB_KEY_ADDRESS_LEN];     // another phone may get the same device id later
    // Voice assistant started by key
    uint8_t assistant_device;
    uint32_t assistant_start_ms;
} g_mfb_key;

static bool mfb_key_is_ringing(const mfb_key_in_t *in, uint8_t id)
{
    return in->device[id].connected && in->device[id].call_setup == MFB_KEY_CALL_SETUP_IN;
}

static bool mfb_key_is_in_call(const mfb_key_in_t *in, uint8_t id)
{
    const mfb_key_device_t *device = &in->device[id];

    return device->connected && (device->call_active || device->call_setup == MFB_KEY_CALL_SETUP_OUT);
}

// A call that uses the audio, a call on hold does not
static bool mfb_key_is_talking(const mfb_key_in_t *in, uint8_t id)
{
    return mfb_key_is_in_call(in, id) &&
           (in->device[id].call_setup == MFB_KEY_CALL_SETUP_OUT || in->device[id].call_held != MFB_KEY_CALL_HELD_ONLY);
}

static bool mfb_key_is_assistant(const mfb_key_in_t *in, uint8_t id)
{
    return in->device[id].connected && in->device[id].assistant;
}

// No call and no assistant state from the phone, e.g. some app calls
static bool mfb_key_is_call_audio(const mfb_key_in_t *in, uint8_t id)
{
    return in->device[id].connected && in->device[id].call_audio;
}

static bool mfb_key_is_playing(const mfb_key_in_t *in, uint8_t id)
{
    return in->device[id].connected && in->device[id].a2dp_connected && in->device[id].playing;
}

static bool mfb_key_is_music(const mfb_key_in_t *in, uint8_t id)
{
    return in->device[id].connected && in->device[id].a2dp_connected;
}

static bool mfb_key_is_hfp(const mfb_key_in_t *in, uint8_t id)
{
    return in->device[id].connected && in->device[id].hfp_connected;
}

typedef bool (*mfb_key_match_t)(const mfb_key_in_t *in, uint8_t id);

// The preferred devices first, then any other one except skip
static uint8_t mfb_key_find_device(const mfb_key_in_t *in, mfb_key_match_t match, uint8_t first, uint8_t second, uint8_t skip)
{
    if (first < MFB_KEY_DEVICE_MAX && first != skip && match(in, first))
    {
        return first;
    }
    if (second < MFB_KEY_DEVICE_MAX && second != skip && match(in, second))
    {
        return second;
    }
    for (uint8_t id = 0; id < MFB_KEY_DEVICE_MAX; id++)
    {
        if (id != skip && match(in, id))
        {
            return id;
        }
    }
    return MFB_KEY_DEVICE_NONE;
}

static uint8_t mfb_key_find_call_device(const mfb_key_in_t *in, mfb_key_match_t match, uint8_t skip)
{
    return mfb_key_find_device(in, match, in->audio_call_device, in->call_device, skip);
}

static uint8_t mfb_key_find_last_played(const mfb_key_in_t *in)
{
    for (uint8_t id = 0; id < MFB_KEY_DEVICE_MAX; id++)
    {
        if (g_mfb_key.has_last_played && in->device[id].connected &&
            !memcmp(in->device[id].address, g_mfb_key.last_played_address, MFB_KEY_ADDRESS_LEN))
        {
            return id;
        }
    }
    return MFB_KEY_DEVICE_NONE;
}

static uint8_t mfb_key_find_music_device(const mfb_key_in_t *in)
{
    uint8_t id = mfb_key_find_device(in, mfb_key_is_playing, in->music_device, MFB_KEY_DEVICE_NONE, MFB_KEY_DEVICE_NONE);

    if (id == MFB_KEY_DEVICE_NONE)
    {
        id = mfb_key_find_device(in, mfb_key_is_music, mfb_key_find_last_played(in), in->music_device, MFB_KEY_DEVICE_NONE);
    }
    return id;
}

void mfb_key_on_music(const mfb_key_in_t *in)
{
    uint8_t id = mfb_key_find_device(in, mfb_key_is_playing, in->music_device, MFB_KEY_DEVICE_NONE, MFB_KEY_DEVICE_NONE);

    if (id != MFB_KEY_DEVICE_NONE)
    {
        g_mfb_key.has_last_played = true;
        memcpy(g_mfb_key.last_played_address, in->device[id].address, MFB_KEY_ADDRESS_LEN);
    }
}

static void mfb_key_stop_next(void)
{
    g_mfb_key.next = MFB_KEY_NEXT_NONE;
    g_mfb_key.ops->set_tick(false);
}

static void mfb_key_hangup_then(const mfb_key_in_t *in, uint8_t ended_device, mfb_key_next_t next, uint8_t next_device)
{
    g_mfb_key.next = next;
    g_mfb_key.ended_device = ended_device;
    g_mfb_key.next_device = next_device;
    g_mfb_key.ended = false;
    g_mfb_key.ended_had_held = in->device[ended_device].call_held == MFB_KEY_CALL_HELD_WITH_ACTIVE;
    g_mfb_key.next_start_ms = in->now_ms;
    g_mfb_key.ops->action(MFB_KEY_ACTION_HANGUP, ended_device);
    g_mfb_key.ops->set_tick(true);
}

static void mfb_key_incoming_call(const mfb_key_in_t *in, uint8_t ringing, mfb_key_event_t event)
{
    uint8_t other = mfb_key_find_call_device(in, mfb_key_is_talking, ringing);

    if (in->device[ringing].call_active)
    {
        // Call waiting on the same phone. The call that is heard now may be on the other phone
        if (event == MFB_KEY_EVENT_CLICK && other != MFB_KEY_DEVICE_NONE &&
            (other == in->audio_call_device || !mfb_key_is_talking(in, ringing)))
        {
            mfb_key_hangup_then(in, other, MFB_KEY_NEXT_ANSWER, ringing);
        }
        else if (event == MFB_KEY_EVENT_CLICK)
        {
            g_mfb_key.ops->action(MFB_KEY_ACTION_RELEASE_AND_ACCEPT, ringing);
        }
        else if (event == MFB_KEY_EVENT_DOUBLE_CLICK)
        {
            g_mfb_key.ops->action(MFB_KEY_ACTION_REJECT_WAITING, ringing);
        }
        return;
    }

    if (event == MFB_KEY_EVENT_CLICK)
    {
        if (other != MFB_KEY_DEVICE_NONE)
        {
            mfb_key_hangup_then(in, other, MFB_KEY_NEXT_ANSWER, ringing);
        }
        else
        {
            g_mfb_key.ops->action(MFB_KEY_ACTION_ANSWER, ringing);
        }
    }
    else if (event == MFB_KEY_EVENT_DOUBLE_CLICK)
    {
        g_mfb_key.ops->action(MFB_KEY_ACTION_HANGUP, ringing);
    }
}

static void mfb_key_calling(const mfb_key_in_t *in, uint8_t current, mfb_key_event_t event)
{
    const mfb_key_device_t *device = &in->device[current];
    uint8_t other;

    if (event != MFB_KEY_EVENT_CLICK)
    {
        return;
    }

    if (device->call_setup != MFB_KEY_CALL_SETUP_OUT && device->call_held == MFB_KEY_CALL_HELD_WITH_ACTIVE)
    {
        g_mfb_key.ops->action(MFB_KEY_ACTION_RELEASE_AND_ACCEPT, current);
        return;
    }
    if (!mfb_key_is_talking(in, current))
    {
        // Only a call on hold, a normal hang up does not end it
        g_mfb_key.ops->action(MFB_KEY_ACTION_RELEASE_HELD, current);
        return;
    }

    other = mfb_key_find_call_device(in, mfb_key_is_talking, current);
    if (other == MFB_KEY_DEVICE_NONE)
    {
        other = mfb_key_find_call_device(in, mfb_key_is_in_call, current);
    }
    if (other != MFB_KEY_DEVICE_NONE)
    {
        mfb_key_hangup_then(in, current, MFB_KEY_NEXT_SWITCH_AUDIO, other);
    }
    else
    {
        g_mfb_key.ops->action(MFB_KEY_ACTION_HANGUP, current);
    }
}

static uint8_t mfb_key_find_assistant(const mfb_key_in_t *in)
{
    uint8_t id = mfb_key_find_call_device(in, mfb_key_is_assistant, MFB_KEY_DEVICE_NONE);

    if (id == MFB_KEY_DEVICE_NONE)
    {
        id = mfb_key_find_call_device(in, mfb_key_is_call_audio, MFB_KEY_DEVICE_NONE);
    }
    if (id == MFB_KEY_DEVICE_NONE && g_mfb_key.assistant_device != MFB_KEY_DEVICE_NONE &&
        in->now_ms - g_mfb_key.assistant_start_ms < MFB_KEY_ASSISTANT_START_MS &&
        mfb_key_is_hfp(in, g_mfb_key.assistant_device))
    {
        id = g_mfb_key.assistant_device;
    }
    return id;
}

static void mfb_key_music(const mfb_key_in_t *in, mfb_key_side_t side, mfb_key_event_t event)
{
    uint8_t music = mfb_key_find_music_device(in);

    if (event == MFB_KEY_EVENT_FOUR_CLICK)
    {
        uint8_t id = mfb_key_find_device(in, mfb_key_is_hfp, music, in->call_device, MFB_KEY_DEVICE_NONE);

        if (id != MFB_KEY_DEVICE_NONE)
        {
            g_mfb_key.assistant_device = id;
            g_mfb_key.assistant_start_ms = in->now_ms;
            g_mfb_key.ops->action(MFB_KEY_ACTION_ASSISTANT_OPEN, id);
        }
        return;
    }

    if (music == MFB_KEY_DEVICE_NONE)
    {
        return;
    }
    if (event == MFB_KEY_EVENT_DOUBLE_CLICK)
    {
        g_mfb_key.ops->action(in->device[music].playing ? MFB_KEY_ACTION_PAUSE : MFB_KEY_ACTION_PLAY, music);
    }
    else if (event == MFB_KEY_EVENT_TRIPLE_CLICK)
    {
        g_mfb_key.ops->action(side == MFB_KEY_SIDE_RIGHT ? MFB_KEY_ACTION_FORWARD : MFB_KEY_ACTION_BACKWARD, music);
    }
}

static bool mfb_key_is_connected(const mfb_key_in_t *in, uint8_t id)
{
    return in->device[id].connected;
}

void mfb_key_core_init(const mfb_key_ops_t *ops)
{
    memset(&g_mfb_key, 0, sizeof(g_mfb_key));
    g_mfb_key.ops = ops;
    g_mfb_key.assistant_device = MFB_KEY_DEVICE_NONE;
}

void mfb_key_on_key(const mfb_key_in_t *in, mfb_key_side_t side, mfb_key_event_t event)
{
    uint8_t id = mfb_key_find_call_device(in, mfb_key_is_connected, MFB_KEY_DEVICE_NONE);

    if (in->blocked || id == MFB_KEY_DEVICE_NONE)
    {
        return;
    }
    mfb_key_on_music(in);

    if (event == MFB_KEY_EVENT_VOLUME)
    {
        // BES picks call or music volume by the running audio, the device only decides which earphone does it
        g_mfb_key.ops->action(side == MFB_KEY_SIDE_RIGHT ? MFB_KEY_ACTION_VOLUME_UP : MFB_KEY_ACTION_VOLUME_DOWN, id);
        return;
    }

    if (g_mfb_key.next != MFB_KEY_NEXT_NONE)
    {
        return;     // still changing from one phone to the other
    }

    id = mfb_key_find_call_device(in, mfb_key_is_ringing, MFB_KEY_DEVICE_NONE);
    if (id != MFB_KEY_DEVICE_NONE)
    {
        mfb_key_incoming_call(in, id, event);
        return;
    }

    id = mfb_key_find_call_device(in, mfb_key_is_talking, MFB_KEY_DEVICE_NONE);
    if (id == MFB_KEY_DEVICE_NONE)
    {
        id = mfb_key_find_call_device(in, mfb_key_is_in_call, MFB_KEY_DEVICE_NONE);
    }
    if (id != MFB_KEY_DEVICE_NONE)
    {
        mfb_key_calling(in, id, event);
        return;
    }

    id = mfb_key_find_assistant(in);
    if (id != MFB_KEY_DEVICE_NONE)
    {
        if (event == MFB_KEY_EVENT_DOUBLE_CLICK)
        {
            g_mfb_key.assistant_device = MFB_KEY_DEVICE_NONE;
            g_mfb_key.ops->action(MFB_KEY_ACTION_ASSISTANT_CLOSE, id);
        }
        return;
    }

    mfb_key_music(in, side, event);
}

void mfb_key_on_tick(const mfb_key_in_t *in)
{
    uint8_t next_device = g_mfb_key.next_device;
    mfb_key_action_t action;
    bool wanted;

    if (g_mfb_key.next == MFB_KEY_NEXT_NONE)
    {
        g_mfb_key.ops->set_tick(false);
        return;
    }

    wanted = g_mfb_key.next == MFB_KEY_NEXT_ANSWER ? mfb_key_is_ringing(in, next_device) :
             mfb_key_is_in_call(in, next_device) &&
             (!in->device[next_device].call_audio || !mfb_key_is_talking(in, next_device));
    if (g_mfb_key.next == MFB_KEY_NEXT_SWITCH_AUDIO && !mfb_key_is_talking(in, next_device) &&
        mfb_key_is_ringing(in, next_device))
    {
        wanted = false;         // CHLD=2 would answer the new call, leave it to the next key
    }
    if (!wanted || in->blocked)
    {
        mfb_key_stop_next();    // the caller gave up, or the audio is already back
        return;
    }

    if (!g_mfb_key.ended &&
        (!mfb_key_is_talking(in, g_mfb_key.ended_device) ||
         (g_mfb_key.ended_had_held && in->device[g_mfb_key.ended_device].call_held != MFB_KEY_CALL_HELD_WITH_ACTIVE)))
    {
        g_mfb_key.ended = true;
        g_mfb_key.ended_ms = in->now_ms;
    }

    if (in->now_ms - g_mfb_key.next_start_ms >= MFB_KEY_NEXT_CALL_TIMEOUT_MS)
    {
        // Call audio that stays without a call does not block the next one
        if (!g_mfb_key.ended)
        {
            mfb_key_stop_next();
            return;
        }
    }
    else if (!g_mfb_key.ended ||
             (in->device[g_mfb_key.ended_device].call_audio && !g_mfb_key.ended_had_held) ||
             (g_mfb_key.next == MFB_KEY_NEXT_SWITCH_AUDIO &&
              in->now_ms - g_mfb_key.ended_ms < MFB_KEY_SWITCH_CALL_DELAY_MS))
    {
        return;
    }

    if (g_mfb_key.next == MFB_KEY_NEXT_ANSWER)
    {
        action = in->device[next_device].call_active ? MFB_KEY_ACTION_RELEASE_AND_ACCEPT : MFB_KEY_ACTION_ANSWER;
        mfb_key_stop_next();
        if (g_mfb_key.ended_had_held && mfb_key_is_talking(in, g_mfb_key.ended_device))
        {
            // The phone went on with its call on hold by itself: back on hold, only one call at a time
            g_mfb_key.ops->action(MFB_KEY_ACTION_HOLD, g_mfb_key.ended_device);
        }
        g_mfb_key.ops->action(action, next_device);
        return;
    }

    mfb_key_stop_next();
    if (!mfb_key_is_talking(in, next_device))
    {
        g_mfb_key.ops->action(MFB_KEY_ACTION_RESUME_HELD, next_device);
    }
    if (!in->device[next_device].call_audio)
    {
        g_mfb_key.ops->action(MFB_KEY_ACTION_AUDIO_TO_EARPHONE, next_device);
    }
}
