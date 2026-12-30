// MFB key functions (docs/key_func.md): decision logic, no BES dependency.
// Runs on the TWS master or on a single earphone. All functions must be called from one thread.
#ifndef __XZX_MFB_KEY_CORE_H__
#define __XZX_MFB_KEY_CORE_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MFB_KEY_DEVICE_MAX               3
#define MFB_KEY_DEVICE_NONE              0xFF
#define MFB_KEY_ADDRESS_LEN              6

#define MFB_KEY_TICK_MS                  100
#define MFB_KEY_NEXT_CALL_TIMEOUT_MS     3000    // the ended call must be gone after this time
#define MFB_KEY_SWITCH_CALL_DELAY_MS     500     // BES may bring back the audio of the other call by itself
#define MFB_KEY_ASSISTANT_START_MS       3000    // voice assistant started by key, no audio or state from the phone yet

typedef enum
{
    MFB_KEY_SIDE_LEFT,
    MFB_KEY_SIDE_RIGHT,
} mfb_key_side_t;

typedef enum
{
    MFB_KEY_EVENT_CLICK = 1,
    MFB_KEY_EVENT_DOUBLE_CLICK,
    MFB_KEY_EVENT_TRIPLE_CLICK,
    MFB_KEY_EVENT_FOUR_CLICK,
    MFB_KEY_EVENT_VOLUME,                // long press and every repeat of it
} mfb_key_event_t;

typedef enum
{
    MFB_KEY_CALL_SETUP_NONE,
    MFB_KEY_CALL_SETUP_IN,
    MFB_KEY_CALL_SETUP_OUT,              // dialing or alerting
} mfb_key_call_setup_t;

typedef enum
{
    MFB_KEY_CALL_HELD_NONE,
    MFB_KEY_CALL_HELD_WITH_ACTIVE,       // one call active, one on hold
    MFB_KEY_CALL_HELD_ONLY,              // call on hold, none active
} mfb_key_call_held_t;

typedef enum
{
    MFB_KEY_ACTION_PLAY,
    MFB_KEY_ACTION_PAUSE,
    MFB_KEY_ACTION_FORWARD,
    MFB_KEY_ACTION_BACKWARD,
    MFB_KEY_ACTION_VOLUME_UP,
    MFB_KEY_ACTION_VOLUME_DOWN,
    MFB_KEY_ACTION_ASSISTANT_OPEN,
    MFB_KEY_ACTION_ASSISTANT_CLOSE,
    MFB_KEY_ACTION_ANSWER,
    MFB_KEY_ACTION_HANGUP,               // also rejects an incoming call
    MFB_KEY_ACTION_RELEASE_AND_ACCEPT,   // same phone, CHLD=1: end the active call, accept the waiting or held one
    MFB_KEY_ACTION_REJECT_WAITING,       // same phone, CHLD=0: reject the waiting call, keep the active one
    MFB_KEY_ACTION_AUDIO_TO_EARPHONE,    // connect the call audio
    MFB_KEY_ACTION_RELEASE_HELD,         // CHLD=0: end the call on hold, none is active
    MFB_KEY_ACTION_RESUME_HELD,          // CHLD=2: go on with the call on hold
    MFB_KEY_ACTION_HOLD,                 // CHLD=2: put the active call on hold
} mfb_key_action_t;

typedef struct
{
    uint8_t address[MFB_KEY_ADDRESS_LEN];
    bool connected;
    bool hfp_connected;
    bool a2dp_connected;
    bool playing;
    bool call_active;                    // at least one call, active or on hold
    bool call_audio;                     // SCO connected
    bool assistant;                      // reported by the phone
    mfb_key_call_setup_t call_setup;
    mfb_key_call_held_t call_held;
} mfb_key_device_t;

// State of the phones, read again before every call
typedef struct
{
    uint32_t now_ms;
    bool blocked;                        // OTA in progress: no key works
    uint8_t audio_call_device;           // its call audio is played now
    uint8_t call_device;                 // BES choice for call keys
    uint8_t music_device;                // current music device
    mfb_key_device_t device[MFB_KEY_DEVICE_MAX];
} mfb_key_in_t;

typedef struct
{
    void (*action)(mfb_key_action_t action, uint8_t device_id);
    void (*set_tick)(bool on);           // periodic, MFB_KEY_TICK_MS
} mfb_key_ops_t;

void mfb_key_core_init(const mfb_key_ops_t *ops);
void mfb_key_on_key(const mfb_key_in_t *in, mfb_key_side_t side, mfb_key_event_t event);
void mfb_key_on_tick(const mfb_key_in_t *in);
void mfb_key_on_music(const mfb_key_in_t *in);       // while a phone streams: remember the last used phone

#ifdef __cplusplus
}
#endif

#endif
