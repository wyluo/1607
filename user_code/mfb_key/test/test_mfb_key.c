#include <stdio.h>
#include <stdlib.h>
#include "../xzx_mfb_key_core.c"

#define L MFB_KEY_SIDE_LEFT
#define R MFB_KEY_SIDE_RIGHT
#define NONE MFB_KEY_DEVICE_NONE
#define A(a) MFB_KEY_ACTION_##a
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", name, __LINE__, #c); exit(1); } } while (0)
// Key, then exactly one action / no action
#define ONE(s, e, a, d) do { key(s, MFB_KEY_EVENT_##e); CHECK(count == 1 && last == A(a) && last_device == (d)); } while (0)
#define NO(e) do { key(L, MFB_KEY_EVENT_##e); CHECK(count == 0); key(R, MFB_KEY_EVENT_##e); CHECK(count == 0); } while (0)
#define BOTH(e, a, d) do { ONE(L, e, a, d); ONE(R, e, a, d); } while (0)

static mfb_key_in_t in;
static int count;
static mfb_key_action_t first, last;
static uint8_t last_device;
static bool tick;
static const char *name;

static void action(mfb_key_action_t a, uint8_t d) { if (!count++) first = a; last = a; last_device = d; }
static void set_tick(bool on) { tick = on; }
static const mfb_key_ops_t ops = {action, set_tick};

static void key(mfb_key_side_t s, mfb_key_event_t e) { count = 0; mfb_key_on_key(&in, s, e); }
static void run(uint32_t ms)
{
    count = 0;
    for (uint32_t t = 0; t < ms && tick; t += MFB_KEY_TICK_MS) { in.now_ms += MFB_KEY_TICK_MS; mfb_key_on_tick(&in); }
}
static void connect(int id)
{
    in.device[id].address[0] = (uint8_t)(id + 1);
    in.device[id].connected = in.device[id].hfp_connected = in.device[id].a2dp_connected = true;
}
static void begin(const char *n, int phones)
{
    name = n;
    memset(&in, 0, sizeof(in));
    in.now_ms = 0xFFFFFF00u;    // wraps during the test
    in.audio_call_device = in.call_device = in.music_device = NONE;
    for (int i = 0; i < phones; i++) connect(i);
    tick = false;
    mfb_key_core_init(&ops);
}
static void incoming(int id) { in.device[id].call_setup = MFB_KEY_CALL_SETUP_IN; }
static void outgoing(int id) { in.device[id].call_setup = MFB_KEY_CALL_SETUP_OUT; }
static void active(int id) { in.device[id].call_active = in.device[id].call_audio = true; in.audio_call_device = id; }
static void end(int id)
{
    in.device[id].call_active = false; in.device[id].call_setup = MFB_KEY_CALL_SETUP_NONE;
    in.device[id].call_held = MFB_KEY_CALL_HELD_NONE;
}
// The call of a phone is on hold, its audio is off
static void hold(int id) { in.device[id].call_active = true; in.device[id].call_held = MFB_KEY_CALL_HELD_ONLY; }
static void all_none(void) { NO(CLICK); NO(DOUBLE_CLICK); NO(TRIPLE_CLICK); NO(FOUR_CLICK); }

int main(void)
{
    begin("no phone", 0);
    all_none(); NO(VOLUME);

    begin("ota", 1);
    in.device[0].playing = true; in.blocked = true;
    all_none(); NO(VOLUME);

    begin("music", 1);
    NO(CLICK);
    BOTH(DOUBLE_CLICK, PLAY, 0);
    in.device[0].playing = true;
    BOTH(DOUBLE_CLICK, PAUSE, 0);
    ONE(L, TRIPLE_CLICK, BACKWARD, 0);
    ONE(R, TRIPLE_CLICK, FORWARD, 0);
    ONE(L, VOLUME, VOLUME_DOWN, 0);
    ONE(R, VOLUME, VOLUME_UP, 0);

    begin("assistant by key", 1);
    ONE(L, FOUR_CLICK, ASSISTANT_OPEN, 0);
    NO(CLICK); NO(TRIPLE_CLICK); NO(FOUR_CLICK);
    ONE(R, DOUBLE_CLICK, ASSISTANT_CLOSE, 0);
    ONE(R, DOUBLE_CLICK, PLAY, 0);
    ONE(R, FOUR_CLICK, ASSISTANT_OPEN, 0);
    in.now_ms += MFB_KEY_ASSISTANT_START_MS;        // the phone never started it
    ONE(R, DOUBLE_CLICK, PLAY, 0);

    begin("assistant by phone", 1);
    in.device[0].assistant = in.device[0].playing = true;
    NO(CLICK); NO(TRIPLE_CLICK); NO(FOUR_CLICK);
    BOTH(DOUBLE_CLICK, ASSISTANT_CLOSE, 0);
    ONE(R, VOLUME, VOLUME_UP, 0);

    begin("audio without state", 1);
    in.device[0].call_audio = true; in.audio_call_device = 0;
    NO(CLICK); NO(TRIPLE_CLICK); NO(FOUR_CLICK);
    BOTH(DOUBLE_CLICK, ASSISTANT_CLOSE, 0);

    begin("no hfp", 1);
    in.device[0].hfp_connected = false;
    NO(FOUR_CLICK);
    BOTH(DOUBLE_CLICK, PLAY, 0);

    begin("no a2dp", 1);
    in.device[0].a2dp_connected = false;
    NO(DOUBLE_CLICK); NO(TRIPLE_CLICK);
    ONE(R, VOLUME, VOLUME_UP, 0);
    ONE(R, FOUR_CLICK, ASSISTANT_OPEN, 0);

    begin("incoming", 1);
    incoming(0);
    NO(TRIPLE_CLICK); NO(FOUR_CLICK);
    BOTH(CLICK, ANSWER, 0);
    BOTH(DOUBLE_CLICK, HANGUP, 0);
    ONE(L, VOLUME, VOLUME_DOWN, 0);

    begin("outgoing", 1);
    outgoing(0);
    NO(DOUBLE_CLICK); NO(TRIPLE_CLICK); NO(FOUR_CLICK);
    BOTH(CLICK, HANGUP, 0);

    begin("calling", 1);
    active(0);
    NO(DOUBLE_CLICK); NO(TRIPLE_CLICK); NO(FOUR_CLICK);
    BOTH(CLICK, HANGUP, 0);
    ONE(R, VOLUME, VOLUME_UP, 0);
    CHECK(!tick);

    begin("call waiting, same phone", 1);
    active(0); incoming(0);
    NO(TRIPLE_CLICK); NO(FOUR_CLICK);
    BOTH(CLICK, RELEASE_AND_ACCEPT, 0);
    BOTH(DOUBLE_CLICK, REJECT_WAITING, 0);

    begin("active and held, same phone", 1);
    active(0); in.device[0].call_held = MFB_KEY_CALL_HELD_WITH_ACTIVE;
    NO(DOUBLE_CLICK);
    BOTH(CLICK, RELEASE_AND_ACCEPT, 0);

    begin("held only", 1);
    active(0); in.device[0].call_held = MFB_KEY_CALL_HELD_ONLY;
    NO(DOUBLE_CLICK);
    BOTH(CLICK, RELEASE_HELD, 0);
    outgoing(0);                                    // second call is dialed
    BOTH(CLICK, HANGUP, 0);

    begin("active and held, other phone rings, held call goes on", 2);
    active(0); in.device[0].call_held = MFB_KEY_CALL_HELD_WITH_ACTIVE; incoming(1);
    ONE(L, CLICK, HANGUP, 0);
    run(500); CHECK(count == 0 && tick);
    in.device[0].call_held = MFB_KEY_CALL_HELD_NONE; run(300);
    CHECK(count == 2 && first == A(HOLD) && last == A(ANSWER) && last_device == 1 && !tick);

    begin("active and held, other phone rings, held call stays", 2);
    active(0); in.device[0].call_held = MFB_KEY_CALL_HELD_WITH_ACTIVE; incoming(1);
    ONE(L, CLICK, HANGUP, 0);
    in.device[0].call_held = MFB_KEY_CALL_HELD_ONLY; run(300);
    CHECK(count == 1 && last == A(ANSWER) && last_device == 1 && !tick);

    for (int audio = 0; audio < 2; audio++)
    {
        begin("calling, other phone has a call on hold", 2);
        active(0); hold(1);
        ONE(L, CLICK, HANGUP, 0);
        end(0); in.device[0].call_audio = false;
        run(200); in.device[1].call_audio = audio; run(1000);
        CHECK(last_device == 1 && !tick);
        CHECK(first == A(RESUME_HELD));
        CHECK(audio ? count == 1 && last == A(RESUME_HELD) : count == 2 && last == A(AUDIO_TO_EARPHONE));
    }

    begin("changing to a call on hold, a new call comes in there", 2);
    active(0); hold(1);
    ONE(L, CLICK, HANGUP, 0);
    end(0); in.device[0].call_audio = false; run(200);
    incoming(1); run(1000);
    CHECK(count == 0 && !tick);                     // not answered by itself
    ONE(L, CLICK, RELEASE_AND_ACCEPT, 1);

    begin("calling, other phone has a call on hold and rings", 2);
    active(0); hold(1); incoming(1);
    BOTH(DOUBLE_CLICK, REJECT_WAITING, 1);
    ONE(L, CLICK, HANGUP, 0);
    end(0); in.device[0].call_audio = false; run(300);
    CHECK(count == 1 && last == A(RELEASE_AND_ACCEPT) && last_device == 1 && !tick);

    begin("call waiting, other phone talks in the background", 2);
    active(1); in.device[1].call_audio = false; active(0); incoming(0);
    ONE(L, CLICK, RELEASE_AND_ACCEPT, 0);
    CHECK(!tick);

    // Phone 1 talks or dials, phone 0 rings, and the other way round
    for (int out = 0; out < 2; out++)
    {
        for (int ring = 0; ring < 2; ring++)
        {
            int talk = !ring;

            begin(out ? "dialing, other phone rings" : "calling, other phone rings", 2);
            if (out) outgoing(talk); else active(talk);
            incoming(ring);
            NO(TRIPLE_CLICK); NO(FOUR_CLICK);
            BOTH(DOUBLE_CLICK, HANGUP, ring);
            CHECK(!tick);
            ONE(L, CLICK, HANGUP, talk);
            CHECK(tick);
            NO(CLICK); NO(DOUBLE_CLICK);            // ignored until the change is done
            ONE(R, VOLUME, VOLUME_UP, out ? 0 : talk);
            run(500); CHECK(count == 0 && tick);
            end(talk); run(300);
            if (!out)
            {
                CHECK(count == 0 && tick);          // audio of the ended call still there
                in.device[talk].call_audio = false; run(300);
            }
            CHECK(count == 1 && last == A(ANSWER) && last_device == ring && !tick);
        }
    }

    begin("other phone rings, never ended", 2);
    active(0); incoming(1);
    ONE(L, CLICK, HANGUP, 0);
    run(10000); CHECK(count == 0 && !tick);
    ONE(L, CLICK, HANGUP, 0);                       // works again

    begin("other phone rings, audio stays", 2);
    active(0); incoming(1);
    ONE(L, CLICK, HANGUP, 0);
    end(0); run(10000);
    CHECK(count == 1 && last == A(ANSWER) && last_device == 1 && !tick);

    begin("other phone rings, caller gives up", 2);
    active(0); incoming(1);
    ONE(L, CLICK, HANGUP, 0);
    end(1); run(10000); CHECK(count == 0 && !tick);

    begin("both phones in a call", 2);
    active(0); active(1);
    in.device[0].call_audio = false;
    NO(DOUBLE_CLICK);
    ONE(R, CLICK, HANGUP, 1);
    end(1); in.device[1].call_audio = false;
    run(400); CHECK(count == 0);
    run(1000); CHECK(count == 1 && last == A(AUDIO_TO_EARPHONE) && last_device == 0 && !tick);

    begin("both phones in a call, audio comes back by itself", 2);
    active(0); active(1);
    in.device[0].call_audio = false;
    ONE(R, CLICK, HANGUP, 1);
    end(1); in.device[1].call_audio = false; run(200);
    in.device[0].call_audio = true; run(1000);
    CHECK(count == 0 && !tick);

    begin("both phones ring", 2);
    incoming(0); incoming(1);
    in.call_device = 1;
    BOTH(CLICK, ANSWER, 1);
    BOTH(DOUBLE_CLICK, HANGUP, 1);
    in.audio_call_device = 0;                       // ring tone of phone 0 is played
    BOTH(CLICK, ANSWER, 0);
    active(0); in.device[0].call_setup = MFB_KEY_CALL_SETUP_NONE;
    ONE(L, DOUBLE_CLICK, HANGUP, 1);

    begin("two phones, music", 2);
    in.music_device = 0;
    ONE(L, DOUBLE_CLICK, PLAY, 0);
    in.device[0].playing = true;
    ONE(L, DOUBLE_CLICK, PAUSE, 0);
    in.device[0].playing = false; in.music_device = 1;
    ONE(L, DOUBLE_CLICK, PLAY, 0);                  // paused by key
    in.device[1].playing = true; mfb_key_on_music(&in);
    in.device[1].playing = false; in.music_device = 0;
    ONE(L, DOUBLE_CLICK, PLAY, 1);                  // played and paused on phone 1 since then
    mfb_key_on_music(&in);                          // nothing plays: no change
    ONE(L, DOUBLE_CLICK, PLAY, 1);
    in.device[1].connected = false;
    ONE(L, DOUBLE_CLICK, PLAY, 0);
    in.device[1].connected = true;
    ONE(L, DOUBLE_CLICK, PLAY, 1);                  // the same phone again
    in.device[1].address[0] = 9;
    ONE(L, DOUBLE_CLICK, PLAY, 0);                  // another phone with the same device id
    in.device[1].playing = true;
    ONE(R, TRIPLE_CLICK, FORWARD, 1);
    ONE(R, FOUR_CLICK, ASSISTANT_OPEN, 1);

    begin("two phones, call before music", 2);
    in.device[0].playing = true; in.music_device = 0; incoming(1);
    ONE(L, CLICK, ANSWER, 1);
    NO(TRIPLE_CLICK);

    printf("all passed\n");
    return 0;
}
