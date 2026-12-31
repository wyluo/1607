#include <stdio.h>
#include <stdlib.h>
#include "../xzx_capsensor_spp_core.c"

#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", g_name, __LINE__, #c); exit(1); } } while (0)

static const char *g_name;
static uint8_t g_sent[2048];
static uint32_t g_sent_length;
static uint32_t g_frames;
static int g_locked;

static void send_callback(uint8_t *data, uint16_t length)
{
    CHECK(g_sent_length + length <= sizeof(g_sent));
    memcpy(g_sent + g_sent_length, data, length);
    g_sent_length += length;
    g_frames++;
}
// Same content as the GET_INFO example of the protocol document
static void info_callback(capsensor_spp_info_t *info)
{
    info->side = 1; info->channel_num = 8; info->sample_interval_ms = 50; info->full_scale = 1048575;
    info->detect_channel[0] = 4; info->reference_channel[0] = 1;
    info->detect_channel[1] = 6; info->reference_channel[1] = 3;
    strcpy(info->version, "1.0.0");
}
static uint32_t lock_callback(void) { CHECK(!g_locked); g_locked = 1; return 7; }
static void unlock_callback(uint32_t lock) { CHECK(g_locked && lock == 7); g_locked = 0; }
static const capsensor_spp_ops_t g_ops = {send_callback, info_callback, lock_callback, unlock_callback};
static const int32_t g_defaults[CAPSENSOR_SPP_PARAM_NUM] =
    {8000, 12000, 6000, 10000, 15, 12, 12000, 12, 200000, 200000, 1500, 1500, 200, 200, 30, 0, 50, 200};

static void clear(void) { g_sent_length = 0; g_frames = 0; }
static void begin(const char *name)
{
    g_name = name;
    capsensor_spp_core_init(&g_ops, g_defaults);
    capsensor_spp_core_on_connection();
    clear();
}
static uint16_t from_hex(const char *hex, uint8_t *out)
{
    uint16_t length = 0;
    unsigned value;
    int used;

    while (sscanf(hex, "%2x%n", &value, &used) == 1) { out[length++] = (uint8_t)value; hex += used; }
    return length;
}
static void receive_hex(const char *hex)
{
    uint8_t data[1024];
    uint16_t length = from_hex(hex, data);

    clear();
    capsensor_spp_core_on_receive(data, length);
}
static bool is_sent(const char *hex)
{
    uint8_t data[1024];
    uint16_t length = from_hex(hex, data);

    return length == g_sent_length && memcmp(data, g_sent, length) == 0;
}
static uint16_t make(uint8_t *frame, uint8_t type, const uint8_t *payload, uint16_t length)
{
    frame[0] = 0xA5; frame[1] = 0x5A; frame[2] = 2; frame[3] = type; frame[4] = 9; frame[5] = 0;
    capsensor_spp_put_u16(&frame[6], length);
    if (length) memcpy(&frame[8], payload, length);
    capsensor_spp_put_u32(&frame[8 + length], capsensor_spp_crc32(&frame[2], 6 + length));
    return 12 + length;
}
// Returns the status of the response, *param is the byte behind it
static int request(uint8_t type, const uint8_t *payload, uint16_t length, int *param)
{
    uint8_t frame[CAPSENSOR_SPP_FRAME_MAX];
    uint16_t size = make(frame, type, payload, length);

    clear();
    capsensor_spp_core_on_receive(frame, size);
    CHECK(g_frames == 1 && g_sent[3] == (type | 0x80) && g_sent[4] == 9);
    if (param) *param = capsensor_spp_get_u16(&g_sent[6]) > 1 ? g_sent[9] : -1;
    return g_sent[8];
}
static int set2(uint8_t a, int32_t va, uint8_t b, int32_t vb, int *param)
{
    uint8_t p[11] = {b ? 2 : 1, a};

    capsensor_spp_put_u32(&p[2], (uint32_t)va);
    p[6] = b;
    capsensor_spp_put_u32(&p[7], (uint32_t)vb);
    return request(4, p, b ? 11 : 6, param);
}
static capsensor_spp_sample_t sample(void)
{
    capsensor_spp_sample_t s = {1000, true, true, 0, 8, {50000, 51000}, {60000, 64000}, {9000, 12500}, {49000, 50500},
        {300000, 300001, 300002, 300003, 300004, 300005, 300006, 300007}};
    return s;
}
static void stream(uint8_t on, uint8_t divider)
{
    uint8_t p[2] = {on, divider};
    CHECK(request(3, p, 2, NULL) == 0);
    clear();
}

int main(void)
{
    capsensor_spp_sample_t s = sample();
    int32_t values[CAPSENSOR_SPP_PARAM_NUM];
    uint8_t frame[CAPSENSOR_SPP_FRAME_MAX];
    uint8_t big[600];
    int param;

    g_name = "before init";
    capsensor_spp_core_on_sample(&s);
    CHECK(!capsensor_spp_core_take_config(values) && !capsensor_spp_core_take_recalibrate() && g_frames == 0);
    CHECK(capsensor_spp_crc32((const uint8_t *)"123456789", 9) == 0xCBF43926);

    begin("document vectors");
    receive_hex("A5 5A 02 01 01 00 00 00 7D 4E D6 79");
    CHECK(is_sent("A5 5A 02 81 01 00 1A 00 00 01 08 00 32 00 00 02 04 01 06 03 FF FF 0F 00 0F 00 00 00 05 31 2E 30 2E 30 "
                  "EF E1 26 DE"));
    receive_hex("A5 5A 02 03 02 00 02 00 01 01 DE AA 32 9F");
    CHECK(is_sent("A5 5A 02 83 02 00 01 00 00 76 91 D5 E9"));
    receive_hex("A5 5A 02 04 03 00 0B 00 02 01 58 1B 00 00 03 88 13 00 00 E6 1D 8E 11");
    CHECK(g_sent[8] == 0 && g_sent[9] == 0 && g_sent_length == 14);
    CHECK(capsensor_spp_core_take_config(values) && values[0] == 7000 && values[2] == 5000 && values[1] == 12000);
    CHECK(!capsensor_spp_core_take_config(values));
    CHECK(set2(1, 1048576, 0, 0, &param) == 4 && param == 1);
    g_sent[4] = 3;
    capsensor_spp_put_u32(&g_sent[10], capsensor_spp_crc32(&g_sent[2], 8));
    CHECK(is_sent("A5 5A 02 84 03 00 02 00 04 01 42 59 A8 64"));

    begin("document data and event");
    stream(1, 1);
    g_server.sample_count = 19;
    g_server.report_sequence = 7;
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 2 && is_sent(
        "A5 5A 02 41 07 00 10 00 E8 03 00 00 01 00 00 00 28 23 00 00 D4 30 00 00 12 04 49 E7 "
        "A5 5A 02 40 08 00 4C 00 E8 03 00 00 14 00 00 00 01 01 08 00 50 C3 00 00 38 C7 00 00 60 EA 00 00 00 FA 00 00 "
        "28 23 00 00 D4 30 00 00 68 BF 00 00 44 C5 00 00 E0 93 04 00 E1 93 04 00 E2 93 04 00 E3 93 04 00 E4 93 04 00 "
        "E5 93 04 00 E6 93 04 00 E7 93 04 00 67 06 86 55"));

    begin("byte stream");
    {
        uint8_t two[64] = {0xA5, 0xA5, 0x5A, 0x02, 0x01, 0, 0, 0xFF, 0xFF, 0xA5};
        uint16_t size = 10;

        size += make(&two[size], 1, NULL, 0);
        size += make(&two[size], 2, NULL, 0);
        for (uint16_t i = 0; i < size; i++) capsensor_spp_core_on_receive(&two[i], 1);
        CHECK(g_frames == 2);
        clear();
        capsensor_spp_core_on_receive(two, size);
        CHECK(g_frames == 2 && g_rx_length == 0);
        make(two, 1, NULL, 0);
        two[8] ^= 1;
        clear();
        capsensor_spp_core_on_receive(two, 12);
        CHECK(g_frames == 0);
        make(two, 1, NULL, 0);
        capsensor_spp_core_on_receive(two, 12);
        CHECK(g_frames == 1);
    }
    memset(big, 0xA5, sizeof(big));
    capsensor_spp_core_on_receive(big, sizeof(big));
    CHECK(request(1, NULL, 0, NULL) == 0);
    // Longest frame, not complete before the last byte
    memset(big, 0, sizeof(big));
    CHECK(request(4, big, 512, &param) == 2 && param == 0);
    CHECK(make(frame, 1, NULL, 0) == 12);
    capsensor_spp_core_on_receive(frame, 6);
    capsensor_spp_core_on_connection();     // the rest of the old connection must not stay
    CHECK(request(1, NULL, 0, NULL) == 0);

    begin("bad requests");
    CHECK(request(0x07, NULL, 0, &param) == 1 && param == -1);
    CHECK(request(0x40, big, 3, NULL) == 1);
    CHECK(request(1, big, 1, &param) == 2 && param == -1);
    CHECK(request(2, big, 1, NULL) == 2 && request(5, big, 1, NULL) == 2 && request(6, big, 1, NULL) == 2);
    CHECK(request(3, big, 1, NULL) == 2);
    CHECK(request(3, (const uint8_t[]){1, 0}, 2, NULL) == 4 && request(3, (const uint8_t[]){1, 101}, 2, NULL) == 4);
    CHECK(request(3, (const uint8_t[]){2, 1}, 2, NULL) == 4 && request(3, (const uint8_t[]){0, 0}, 2, NULL) == 0);
    CHECK(request(4, NULL, 0, &param) == 2 && param == 0);
    CHECK(set2(0, 1, 0, 0, &param) == 3 && param == 0);
    CHECK(set2(0x13, 1, 0, 0, &param) == 3 && param == 0x13);
    CHECK(set2(5, 20, 5, 21, &param) == 3 && param == 5);
    CHECK(set2(5, 0, 0, 0, &param) == 4 && param == 5);
    CHECK(set2(1, -1, 0, 0, &param) == 4 && param == 1);
    CHECK(set2(5, 20, 0x10, 2, &param) == 4 && param == 0x10);      // nothing changed by the good one
    CHECK(set2(3, 8001, 0, 0, &param) == 4 && param == 3);          // off above on
    CHECK(set2(2, 9999, 0, 0, &param) == 4 && param == 2);
    CHECK(!capsensor_spp_core_take_config(values));
    make(frame, 0x81, NULL, 0);
    clear();
    capsensor_spp_core_on_receive(frame, 12);
    CHECK(g_frames == 0);

    begin("config");
    CHECK(set2(3, 9000, 1, 9000, &param) == 0 && param == 0);       // checked after all changes
    CHECK(request(2, NULL, 0, NULL) == 0 && g_sent_length == 12 + 164 && g_sent[9] == 18);
    CHECK(g_sent[10] == 1 && capsensor_spp_get_u32(&g_sent[11]) == 9000 && capsensor_spp_get_u32(&g_sent[15]) == 8000);
    CHECK(capsensor_spp_core_take_config(values));
    capsensor_spp_core_on_connection();                             // kept when disconnected
    stream(1, 1);
    capsensor_spp_core_on_sample(&s);
    CHECK(g_sent[28 + 8 + 9] == 3);
    CHECK(request(5, NULL, 0, NULL) == 0 && capsensor_spp_core_take_config(values) && values[0] == 8000);
    clear();
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 1 && g_sent[8 + 9] == 1);

    begin("stream");
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 0);
    stream(1, 5);
    for (int i = 0; i < 20; i++) capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 4);
    clear();
    s.on_ear = false; s.off_ear_reason = 3;
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 1 && g_sent[3] == 0x41 && g_sent[12] == 2 && g_sent[13] == 3);
    stream(0, 0);
    for (int i = 0; i < 20; i++) capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 0);
    stream(1, 1);
    capsensor_spp_core_on_connection();
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 0);
    s.channel_num = 4;
    stream(1, 1);
    capsensor_spp_core_on_sample(&s);
    CHECK(g_sent_length == 12 + 60);
    s.channel_num = 8;

    begin("v1");
    capsensor_spp_core_on_receive((const uint8_t *)"CAPSENSOR_DEBUG\x01", 16);
    CHECK(capsensor_spp_core_is_v1_on());
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 0);
    stream(1, 1);
    CHECK(!capsensor_spp_core_is_v1_on());
    capsensor_spp_core_on_receive((const uint8_t *)"CAPSENSOR_DEBUG\x01", 16);
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 0 && capsensor_spp_core_is_v1_on());
    stream(0, 0);
    CHECK(!capsensor_spp_core_is_v1_on());
    stream(1, 1);
    capsensor_spp_core_on_receive((const uint8_t *)"CAPSENSOR_DEBUG\0", 16);
    capsensor_spp_core_on_sample(&s);
    CHECK(g_frames == 0);

    begin("recalibrate");
    CHECK(request(6, NULL, 0, NULL) == 0 && !capsensor_spp_core_take_recalibrate());    // still the first one
    capsensor_spp_core_on_sample(&s);
    CHECK(request(6, NULL, 0, NULL) == 0 && request(6, NULL, 0, NULL) == 0);
    CHECK(capsensor_spp_core_take_recalibrate() && !capsensor_spp_core_take_recalibrate());
    CHECK(request(6, NULL, 0, NULL) == 0 && !capsensor_spp_core_take_recalibrate());

    printf("capsensor spp protocol: all tests passed\n");
    return 0;
}
