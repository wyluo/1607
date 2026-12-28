// Host test, see run.sh. Left 11:22:33:44:55:66, right 11:22:33:44:55:CC, battery 80 %.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xzx_case_proto.h"

#define L "\x66\x55\x44\x33\x22\x11"
#define R "\xCC\x55\x44\x33\x22\x11"
#define Z "\0\0\0\0\0\0"
#define F "\xFF\xFF\xFF\xFF\xFF\xFF"

#define CHECK(x) do { g_checks++; if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static int g_checks, g_sent, g_saved, g_restart;     // g_restart: number of actions
static case_action_t g_act;
static bool g_busy;
static uint8_t g_local[6], g_peer[6], g_tx[CASE_REPLY_MAX], g_tx_len;
static uint32_t g_now;

static uint8_t m_batt(void) { return 80; }
static void m_local(uint8_t a[6]) { memcpy(a, g_local, 6); }
static void m_peer(uint8_t a[6]) { memcpy(a, g_peer, 6); }
static bool m_busy(void) { return g_busy; }
static void m_save(const uint8_t a[6]) { memcpy(g_peer, a, 6); g_saved++; }
static void m_send(const uint8_t *d, uint8_t n) { memcpy(g_tx, d, n); g_tx_len = n; g_sent++; }
static uint8_t m_state(void) { return 0x12; }
static uint8_t m_role(void) { return 1; }
static void m_action(case_action_t act) { CHECK(g_sent == 1); g_act = act; g_restart++; }     // reply first

static case_ops_t ops = { false, m_batt, m_local, m_peer, m_state, m_role, m_busy, m_save, m_send, m_action };

static void setup(bool right, const char *peer)
{
    ops.right = right;
    memcpy(g_local, right ? R : L, 6);
    memcpy(g_peer, peer, 6);
    g_busy = false;
    g_sent = g_saved = g_restart = 0;
    case_proto_init(&ops);
}

static void on_frame(const uint8_t *f, uint8_t len)
{
    CHECK(len == 3 + f[2] && len <= CASE_FRAME_MAX);
    case_proto_handle(f);
}

static uint8_t frame(uint8_t *f, uint8_t type, uint8_t cmd, const char *data, uint8_t n)
{
    uint8_t sum = 0;
    f[0] = 5; f[1] = type; f[2] = n + 2; f[3] = cmd;
    memcpy(f + 4, data, n);
    for (int i = 0; i < 4 + n; i++) sum += f[i];
    f[4 + n] = sum;
    return 5 + n;
}

static void feed(const uint8_t *d, uint32_t len)
{
    case_proto_feed(g_now, d, len, on_frame);
}

static void send(uint8_t type, uint8_t cmd, const char *data, uint8_t n)
{
    uint8_t f[64];
    feed(f, frame(f, type, cmd, data, n));
}

static void expect(int sent, int saved, int restart)
{
    CHECK(g_sent == sent && g_saved == saved && g_restart == restart);
    g_sent = g_saved = g_restart = 0;
}

static void expect_tx(uint8_t type, uint8_t cmd, const char *data, uint8_t n)
{
    uint8_t f[64];
    uint8_t len = frame(f, type, cmd, data, n);
    CHECK(g_tx_len == len && !memcmp(f, g_tx, len));
}

int main(void)
{
    uint8_t f[64];
    uint8_t n;

    // First exchange: read with all 0, then write
    setup(false, Z);
    send(0x5A, 0x10, "\x50" Z, 7);
    expect(1, 0, 0);
    expect_tx(0x5C, 0x10, "\x50" L, 7);
    CHECK(g_tx[2] == 0x09);
    send(0x5A, 0x10, "\x50" R, 7);
    expect(1, 1, 1);
    expect_tx(0x5C, 0x10, "\x50" L, 7);
    CHECK(!memcmp(g_peer, R, 6));
    // Repeated: reply only
    send(0x5A, 0x10, "\x50" R, 7);
    expect(1, 0, 0);
    // All FF reads as well and keeps the stored address
    send(0x5A, 0x10, "\x50" F, 7);
    expect(1, 0, 0);
    CHECK(!memcmp(g_peer, R, 6));
    // Own address, other side, wrong length, other commands: silent
    send(0x5A, 0x10, "\x50" L, 7);
    send(0x5B, 0x10, "\x50" L, 7);
    send(0x5C, 0x10, "\x50" R, 7);
    send(0x5A, 0x10, "\x50" R, 6);
    send(0x5A, 0x03, "\x50\x01", 2);
    send(0x5A, 0x02, "\x50\x01\x02", 3);
    send(0x5A, 0x04, "\x50\x01", 2);
    send(0x5A, 0x05, "\x50", 1);
    send(0x5A, 0x30, "\x50\x05", 2);
    send(0x5A, 0x30, "\x50", 1);
    expect(0, 0, 0);
    // 03 reports both addresses
    send(0x5A, 0x03, "\x50", 1);
    CHECK(g_act == CASE_ACT_CLOSE_BOX);
    expect(1, 0, 1);
    expect_tx(0x5C, 0x03, "\x50" L R, 13);
    CHECK(g_tx[2] == 0x0F);

    // Right earbud, no peer stored (all FF is reported as all 0)
    setup(true, F);
    send(0x5B, 0x03, "\xD0", 1);
    expect(1, 0, 1);
    expect_tx(0x5D, 0x03, "\x50" R Z, 13);
    // Busy: no reply, nothing stored
    g_busy = true;
    send(0x5B, 0x10, "\x50" L, 7);
    expect(0, 0, 0);
    g_busy = false;
    send(0x5B, 0x10, "\x50" L, 7);
    expect(1, 1, 1);
    CHECK(!memcmp(g_peer, L, 6));

    // The other commands, normal and during OTA (only 02, 06 and reading addresses are accepted)
    static const struct { uint8_t cmd; const char *data; uint8_t n; case_action_t act; bool ota_ok; } T[] = {
        {0x02, "\x50\x01\x02\x03", 4, CASE_ACT_OPEN_BOX, true},
        {0x03, "\x50", 1, CASE_ACT_CLOSE_BOX, false},
        {0x04, "\x50", 1, CASE_ACT_POWER_OFF, false},
        {0x06, "\x50", 1, CASE_ACT_NONE, true},
        {0x10, "\x50" Z, 7, CASE_ACT_NONE, true},
        {0x20, "\x50", 1, CASE_ACT_PAIRING, false},
        {0x21, "\x50", 1, CASE_ACT_FACTORY_RESET, false},
        {0x30, "\x50\x01", 2, CASE_ACT_DUT, false},
        {0x30, "\x50\x02", 2, CASE_ACT_SINGLE, false},
        {0x30, "\x50\x03", 2, CASE_ACT_PAIRING, false},
        {0x30, "\x50\x04", 2, CASE_ACT_FACTORY_RESET, false},
        {0x30, "\x50\x10", 2, CASE_ACT_POWER_OFF, false},
        {0x30, "\x50\x20", 2, CASE_ACT_SHIP_MODE, false},
    };
    for (unsigned i = 0; i < sizeof(T) / sizeof(T[0]); i++) {
        for (int right = 0; right < 2; right++) {
            setup(right, Z);
            g_act = CASE_ACT_NONE;
            send(0x5A + right, T[i].cmd, T[i].data, T[i].n);
            CHECK(g_act == T[i].act);
            expect(1, 0, T[i].act != CASE_ACT_NONE);
            if (T[i].cmd == 0x06) {
                expect_tx(0x5C + right, 0x06, "\x50\x12\x01", 3);
            } else if (T[i].cmd == 0x30) {
                expect_tx(0x5C + right, 0x30, T[i].data, 2);
            } else if (T[i].cmd != 0x03 && T[i].cmd != 0x10) {
                expect_tx(0x5C + right, T[i].cmd, "\x50", 1);
            }
            g_busy = true;
            send(0x5A + right, T[i].cmd, T[i].data, T[i].n);
            expect(T[i].ota_ok, 0, T[i].ota_ok && T[i].act != CASE_ACT_NONE);
        }
    }

    // Bad checksum, then resync after garbage that looks like a head
    setup(false, Z);
    n = frame(f, 0x5A, 0x10, "\x05" R, 7);
    f[n - 1]++;
    feed(f, n);
    expect(0, 0, 0);
    feed((const uint8_t *)"\x05\x05\x5A\x01\x05", 5);
    n = frame(f, 0x5A, 0x10, "\x05" R, 7);
    feed(f, n);
    expect(1, 1, 1);

    // Split at every position; a gap over the timeout drops the first part
    for (int i = 1; i < n; i++) {
        setup(false, Z);
        feed(f, i);
        g_now += CASE_RX_TIMEOUT_MS;
        feed(f + i, n - i);
        expect(1, 1, 1);

        setup(false, Z);
        feed(f, i);
        g_now += CASE_RX_TIMEOUT_MS + 1;
        feed(f, n);
        expect(1, 1, 1);
    }

    // Random bytes: must not overflow (address sanitizer)
    srand(1);
    for (int i = 0; i < 1000000; i++) {
        uint8_t b = (rand() & 3) ? (uint8_t)rand() : (uint8_t)"\x05\x5A\x20\x05"[rand() & 3];
        g_sent = 0;
        feed(&b, 1);
    }

    printf("OK, %d checks\n", g_checks);
    return 0;
}
