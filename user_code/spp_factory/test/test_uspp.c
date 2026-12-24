// Host test, see run.sh
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../uspp_cmd.h"
#include "../xzx_cap_test.h"
#include "../xzx_hook.h"

static int g_variant, g_busy, g_checks;
static uint8_t g_side;
static uspp_action_t g_act;
static uint8_t g_last_set;
static uint8_t g_tx[USPP_MAX_FRAME];
static uint32_t g_tx_len;
static int g_frames;

#define CHECK(x) do { g_checks++; if (!(x)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)

uint32_t uspp_crc32(const uint8_t *d, uint32_t len)
{
    uint32_t c = ~0u;
    while (len--) {
        c ^= *d++;
        for (int i = 0; i < 8; i++) {
            c = (c >> 1) ^ (0xEDB88320u & -(c & 1));
        }
    }
    return ~c;
}

// The values of the example frames
static uint8_t m_side(void) { return g_side; }
static bool m_busy(void) { return g_busy; }
static void m_ver(uint8_t v[4]) { memcpy(v, "\x01\x00\x00\x03", 4); }
static void m_date(char d[20]) { memcpy(d, "Dec 23 2026 10:00:00", 20); }
static void m_addr(uint8_t a[6]) { memcpy(a, "\x66\x55\x44\x33\x22\x11", 6); }
static const char *m_name(void) { return "TW24"; }
static void m_factory(bool on) { (void)on; }
static bool m_mode(uint8_t mode) { (void)mode; return true; }
static void m_sched(uspp_action_t act) { g_act = act; }

static uint8_t put(uint8_t *out, const char *v, uint8_t len) { memcpy(out, v, len); return len; }
static uint8_t put_i32(uint8_t *out, const int32_t *v, int n)
{
    out[0] = 1;
    memcpy(out + 1, v, n * 4);
    return 1 + n * 4;
}

static uint8_t m_get(uint8_t id, uint8_t *o)
{
    static const int32_t clear[] = {12000, 12500, 11800, 12200, 20, 25, 15, 18};
    static const int32_t diff[] = {15200, 16300, 12000, 12500, 200, 20, 3000, 150, 300, 25, 3500, 140};
    switch (id) {
    case 0x01: return put(o, "\x50\xA0\x0F\x00", 4);
    case 0x81: m_addr(o); return 6;
    case 0x83: case 0x84: case 0x87: o[0] = 1; return 1;
    case 0x88: return put(o, "TW24001", 7);
    case 0x89:
        if (g_variant) { o[0] = 3; return 1; }
        return put(o, "\x01\x23\x01\x45\x20", 5);
    case 0x8B:
        if (g_variant) { o[0] = 2; return 1; }
        return put_i32(o, clear, 8);
    case 0x8C: return put_i32(o, diff, 12);
    case 0x8F: return put(o, g_variant ? "\x01\x01\x01" : "\x01\x00\x01", 3);
    default: return 0;
    }
}

static uspp_status_t m_set(uint8_t id, const uint8_t *v, uint8_t len)
{
    (void)v; (void)len;
    g_last_set = id;
    if (id == 0x8C && g_variant) {
        return USPP_ERR_BUSY;
    }
    if (id == 0x84 && g_variant) {
        return USPP_ERR_UNSUPPORTED;
    }
    return USPP_OK;
}

static const uspp_ops_t ops = {
    m_side, m_busy, m_ver, m_date, m_addr, m_name, m_factory, m_get, m_set, m_mode, m_sched,
};

static void on_frame(const uspp_frame_t *f, void *ctx)
{
    (void)ctx;
    g_frames++;
    g_tx_len = uspp_cmd_handle(f, g_tx);
}

static uint32_t run(const uint8_t *d, uint32_t len)
{
    uspp_parser_t p = {0};
    g_frames = 0;
    g_tx_len = 0;
    uspp_parser_feed(&p, 0, d, len, on_frame, NULL);
    return g_tx_len;
}

// Send a command, return the reply payload
static const uint8_t *cmd(uint16_t id, const char *pl, uint16_t len)
{
    uint8_t f[USPP_MAX_FRAME];
    if (len) {
        memcpy(f + USPP_HDR_LEN, pl, len);
    }
    uint32_t n = uspp_frame_seal(f, g_side ? 0x21 : 0x11, 7, id, len);
    g_act = USPP_ACT_NONE;
    CHECK(run(f, n) > 0);
    CHECK(g_tx[3] == (g_side ? 0x22 : 0x12) && g_tx[4] == 7 && (g_tx[5] | g_tx[6] << 8) == id);
    return g_tx + USPP_HDR_LEN;
}
#define PLEN (g_tx[7] | g_tx[8] << 8)
#define SET(s) cmd(0x0102, s, sizeof(s) - 1)
#define GET(s) cmd(0x0101, s, sizeof(s) - 1)

static void factory(bool on)
{
    uspp_cmd_init(&ops);
    if (on) {
        SET("\x8A\x01\x01");
        CHECK(uspp_factory_mode_is_on());
    }
}

static int hex_cell(const char *s, uint8_t *out)
{
    int n = 0;
    unsigned v;
    int used;
    while (*s != '`' && sscanf(s, "%2x%n", &v, &used) == 1) {
        out[n++] = v;
        s += used;
        while (*s == ' ') {
            s++;
        }
    }
    return n;
}

static void test_doc(const char *path)
{
    static char line[8192];
    FILE *fp = fopen(path, "r");
    int pairs = 0, right = 0, rx_only = 0;

    CHECK(fp != NULL);
    while (fgets(line, sizeof(line), fp)) {
        uint8_t f[2][USPP_MAX_FRAME];
        int len[2] = {0}, n = 0;
        if (line[0] != '|') {
            continue;
        }
        for (char *p = line; n < 2 && (p = strstr(p, "`A5 5A ")); n++) {
            len[n] = hex_cell(++p, f[n]);
        }
        if (n == 2) {
            bool ok = false;
            g_side = 0;
            // Normal state, the other values, and not in factory mode
            for (int v = 0; v < 3 && !ok; v++) {
                g_variant = v == 1;
                factory(v != 2);
                run(f[0], len[0]);
                ok = g_tx_len == (uint32_t)len[1] && !memcmp(g_tx, f[1], len[1]);
            }
            if (!ok) {
                printf("doc frame mismatch: %s", line);
            }
            CHECK(ok);
            pairs++;
        } else if (n == 1) {
            // Right side TX, or a lone reply: must be a good frame
            g_side = 1;
            g_variant = 0;
            factory(true);
            run(f[0], len[0]);
            CHECK(g_frames == 1);
            if (f[0][3] == 0x21) {
                CHECK(g_tx_len && g_tx[3] == 0x22 && g_tx[USPP_HDR_LEN] == 0);
                right++;
            } else {
                rx_only++;
            }
        }
    }
    fclose(fp);
    g_side = g_variant = 0;
    printf("doc: %d TX/RX pairs, %d right TX, %d single replies\n", pairs, right, rx_only);
    CHECK(pairs > 30 && right > 30);
}

static void test_rules(void)
{
    const uint8_t *r;

    // Gate
    factory(false);
    r = cmd(0x0001, "", 0);             CHECK(PLEN == 1 && r[0] == 4);
    r = cmd(0x0202, "", 0);             CHECK(PLEN == 1 && r[0] == 4 && g_act == USPP_ACT_NONE);
    r = cmd(0x7777, "", 0);             CHECK(r[0] == 4);
    r = GET("\x01");                    CHECK(PLEN == 1 && r[0] == 4);
    r = SET("\x88\x07TW24001");         CHECK(PLEN == 2 && r[0] == 4 && r[1] == 0x88);
    r = SET("\x80\x01\x02");            CHECK(r[0] == 4 && r[1] == 0x80 && g_act == USPP_ACT_NONE);
    r = SET("\x8A\x01\x01\x01\x00");    CHECK(r[0] == 4 && r[1] == 0x8A && !uspp_factory_mode_is_on());
    r = GET("\x8A\x01");                CHECK(r[0] == 4);
    r = GET("\x8A");                    CHECK(PLEN == 4 && r[0] == 0 && r[3] == 0);
    r = SET("\x8A\x01\x02");            CHECK(r[0] == 3 && r[1] == 0x8A);

    factory(true);
    r = cmd(0x7777, "", 0);             CHECK(r[0] == 1);
    r = cmd(0x0001, "x", 1);            CHECK(r[0] == 2);
    // TLV
    r = SET("");                        CHECK(r[0] == 2 && r[1] == 0xFF);
    g_last_set = 0;
    r = SET("\x8D\x01\x01\x8E\x02\x01"); CHECK(r[0] == 2 && r[1] == 0xFF && g_last_set == 0);
    r = SET("\x8D\x01\x01\x8E\x01\x01"); CHECK(r[0] == 0 && r[1] == 0xFF && g_last_set == 0x8E);
    r = SET("\x8D\x01\x01\x8E\x01\x02"); CHECK(r[0] == 3 && r[1] == 0x8E && g_last_set == 0x8D);
    r = SET("\x8D\x02\x01\x01");        CHECK(r[0] == 2 && r[1] == 0x8D);
    // 80 and 89 alone
    r = SET("\x8D\x01\x01\x80\x01\x01"); CHECK(r[0] == 3 && r[1] == 0x80 && g_act == USPP_ACT_NONE);
    r = SET("\x89\x01\x01\x8D\x01\x01"); CHECK(r[0] == 3 && r[1] == 0x89 && g_act == USPP_ACT_NONE);
    r = SET("\x89\x01\x01");            CHECK(r[0] == 0 && g_act == USPP_ACT_DC_CALIB);
    r = SET("\x89\x01\x00");            CHECK(r[0] == 3);
    r = SET("\x80\x01\x05");            CHECK(r[0] == 3);
    r = SET("\x80\x01\x04");            CHECK(r[0] == 0 && g_act == USPP_ACT_SINGLE_LINE_DLD);
    // Read only, TBD, unknown, value
    r = SET("\x01\x01\x01");            CHECK(r[0] == 3 && r[1] == 1);
    r = SET("\x82\x01\x01");            CHECK(r[0] == 6 && r[1] == 0x82);
    r = SET("\x85\x01\x01");            CHECK(r[0] == 6);
    r = SET("\x70\x01\x01");            CHECK(r[0] == 6);
    r = SET("\x88\x06TW2400");          CHECK(r[0] == 2 && r[1] == 0x88);
    r = SET("\x84\x01\x04");            CHECK(r[0] == 3);
    r = SET("\x8F\x01\x02");            CHECK(r[0] == 3);
    r = GET("\x82\x85\x86\x70");        CHECK(PLEN == 9 && r[0] == 0 && r[1] == 0x82 && r[2] == 0);
    r = GET("");                        CHECK(r[0] == 2);
    r = GET("\x80");                    CHECK(PLEN == 4 && r[3] == 0);
    // Factory reset
    r = cmd(0x0203, "RST!\x02", 5);     CHECK(r[0] == 0 && g_act == USPP_ACT_EXIT_FACTORY);
    r = cmd(0x0203, "RSTx\x02", 5);     CHECK(r[0] == 3 && g_act == USPP_ACT_NONE);
    r = cmd(0x0203, "RST!", 4);         CHECK(r[0] == 2);
    // Call / OTA ongoing: reads still work
    g_busy = 1;
    r = SET("\x8D\x01\x01");            CHECK(r[0] == 4 && r[1] == 0x8D);
    r = cmd(0x0202, "", 0);             CHECK(r[0] == 4 && g_act == USPP_ACT_NONE);
    r = cmd(0x0203, "RST!\x02", 5);     CHECK(r[0] == 4 && g_act == USPP_ACT_NONE);
    r = GET("\x01");                    CHECK(r[0] == 0);
    g_busy = 0;
    // Longest GET_PROP: 32 ids
    char ids[33];
    memset(ids, 0x8C, sizeof(ids));
    r = cmd(0x0101, ids, 32);           CHECK(PLEN == 1 && r[0] == 2);      // reply over 512
    memset(ids, 0x01, sizeof(ids));
    r = cmd(0x0101, ids, 32);           CHECK(PLEN == 1 + 32 * 6 && r[0] == 0);
    r = cmd(0x0101, ids, 33);           CHECK(r[0] == 2);
}

static void test_parser(void)
{
    uint8_t f[USPP_MAX_FRAME], buf[4096];
    uspp_parser_t p = {0};
    uint32_t n, total = 0;

    factory(true);
    n = uspp_frame_seal(f, 0x11, 1, 0x0001, 0);
    // Byte by byte
    g_frames = 0;
    for (uint32_t i = 0; i < n; i++) {
        uspp_parser_feed(&p, i, f + i, 1, on_frame, NULL);
    }
    CHECK(g_frames == 1 && p.len == 0);
    // Garbage with fake SOFs, a bad CRC, a wrong version, then 3 good frames in one block
    static const uint8_t junk[] = {0x00, 0xA5, 0xA5, 0x5A, 0x02, 0xA5, 0x5A, 0x01, 0x11, 0x01, 0x01, 0x00, 0xFF, 0xFF};
    memcpy(buf, junk, sizeof(junk));
    total = sizeof(junk);
    memcpy(buf + total, f, n);
    buf[total + n - 1] ^= 1;
    total += n;
    for (int i = 0; i < 3; i++) {
        memcpy(buf + total, f, n);
        total += n;
    }
    CHECK(run(buf, total) && g_frames == 3);
    // Half a frame, timeout, then a good frame
    g_frames = 0;
    uspp_parser_feed(&p, 1000, f, 8, on_frame, NULL);
    uspp_parser_feed(&p, 1501, f, n, on_frame, NULL);
    CHECK(g_frames == 1 && p.len == 0);
    // Largest frame
    memset(buf, 0, sizeof(buf));
    n = uspp_frame_seal(buf, 0x11, 1, 0x0001, 512);
    CHECK(n == USPP_MAX_FRAME && run(buf, n) && g_frames == 1);
    // Sides and types
    n = uspp_frame_seal(f, 0x21, 1, 0x0001, 0);
    CHECK(run(f, n) && g_tx[3] == 0x12 && g_tx[USPP_HDR_LEN] == 9);
    n = uspp_frame_seal(f, 0x01, 1, 0x0001, 0);
    CHECK(run(f, n) && g_tx[USPP_HDR_LEN] == 9);
    n = uspp_frame_seal(f, 0x12, 1, 0x0001, 0);
    CHECK(run(f, n) == 0 && g_frames == 1);
    // Fuzz
    srand(1);
    for (int k = 0; k < 20000; k++) {
        n = rand() % 700;
        for (uint32_t i = 0; i < n; i++) {
            buf[i] = (rand() & 3) ? rand() : (rand() & 1) ? 0xA5 : 0x5A;
        }
        uspp_parser_feed(&p, 5000, buf, n, on_frame, NULL);
    }
}

static void feed(int32_t a, int32_t b, int32_t c, int32_t d)
{
    uint32_t v[4] = {a, b, c, d};
    xzx_cap_frame_hook(v, 4);
}

static void test_cap(void)
{
    uint8_t o[64];
    int32_t v[12];

    CHECK(xzx_cap_clear_get(o) == 1 && o[0] == 0);
    CHECK(!xzx_cap_diff_start());
    xzx_cap_clear_start();
    for (int i = 0; i < 10; i++) {
        CHECK(xzx_cap_clear_get(o) == 1 && o[0] == 2);
        CHECK(!xzx_cap_diff_start());
        xzx_cap_clear_start();          // a resend must not restart
        feed(12000 + i, 12500 - 2 * i, 11800, 12200 + (i & 1));
    }
    CHECK(xzx_cap_clear_get(o) == 33 && o[0] == 1);
    memcpy(v, o + 1, 32);
    CHECK(v[0] == 12004 && v[1] == 12491 && v[2] == 11800 && v[3] == 12200);
    CHECK(v[4] == 9 && v[5] == 18 && v[6] == 0 && v[7] == 1);
    CHECK(xzx_cap_diff_start());
    for (int i = 0; i < 10; i++) {
        feed(15000, 16000, 11800, 12200);
    }
    CHECK(xzx_cap_diff_get(o) == 49 && o[0] == 1);
    memcpy(v, o + 1, 48);
    CHECK(v[4] == 204 && v[5] == 9 && v[6] == 2996 && v[7] == 332);
    CHECK(v[8] == 291 && v[9] == 18 && v[10] == 3509 && v[11] == 194);
    // The second clear starts from scratch and drops the diff result; no noise -> diff fails
    xzx_cap_clear_start();
    CHECK(xzx_cap_diff_get(o) == 1 && o[0] == 0);
    for (int i = 0; i < 10; i++) {
        feed(1, 2, 3, 4);
    }
    CHECK(xzx_cap_diff_start());
    for (int i = 0; i < 10; i++) {
        feed(1, 2, 3, 4);
    }
    CHECK(xzx_cap_diff_get(o) == 1 && o[0] == 3);
}

int main(int argc, char **argv)
{
    test_rules();
    test_parser();
    test_cap();
    if (argc > 1) {
        test_doc(argv[1]);
    }
    printf("all ok, %d checks\n", g_checks);
    return 0;
}
