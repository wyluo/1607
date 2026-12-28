#include <string.h>
#include "xzx_case_proto.h"

static const case_ops_t *s_ops;
static uint8_t s_buf[CASE_FRAME_MAX];
static uint32_t s_len;
static uint32_t s_last_ms;

static uint8_t checksum(const uint8_t *data, uint32_t len)
{
    uint8_t sum = 0;

    while (len--) {
        sum += *data++;
    }
    return sum;
}

bool case_addr_is_valid(const uint8_t addr[6])
{
    static const uint8_t zero[6] = {0};
    static const uint8_t ones[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    return memcmp(addr, zero, 6) != 0 && memcmp(addr, ones, 6) != 0;
}

static void reply(uint8_t cmd, const uint8_t *data, uint8_t len)
{
    uint8_t tx[CASE_REPLY_MAX];
    uint8_t n = 5 + len;

    tx[0] = CASE_HEAD;
    tx[1] = s_ops->right ? CASE_TYPE_RSP_RIGHT : CASE_TYPE_RSP_LEFT;
    tx[2] = n + 1 - 3;
    tx[3] = cmd;
    tx[4] = s_ops->battery();
    if (len) {
        memcpy(&tx[5], data, len);
    }
    tx[n] = checksum(tx, n);
    s_ops->send(tx, n + 1);
}

// Local address, stored peer address (all 0 if there is none)
static void reply_close_box(void)
{
    uint8_t addr[12];

    s_ops->local_addr(&addr[0]);
    s_ops->peer_addr(&addr[6]);
    if (!case_addr_is_valid(&addr[6])) {
        memset(&addr[6], 0, 6);
    }
    reply(CASE_CMD_CLOSE_BOX, addr, sizeof(addr));
}

static void exchange_addr(const uint8_t *addr)
{
    uint8_t local[6], peer[6];

    s_ops->local_addr(local);
    s_ops->peer_addr(peer);

    // An invalid address only reads the local one: the case does not know any address at first.
    // Already stored, e.g. the case repeats the command: no write, no restart.
    if (!case_addr_is_valid(addr) || !memcmp(addr, peer, 6)) {
        reply(CASE_CMD_EXCHANGE_ADDR, local, 6);
        return;
    }

    // Our own address: the case did not swap them. The reply has no status, so stay silent.
    if (!memcmp(addr, local, 6) || s_ops->busy()) {
        return;
    }

    s_ops->save_peer(addr);
    reply(CASE_CMD_EXCHANGE_ADDR, local, 6);
    s_ops->action(CASE_ACT_RESTART);
}

static case_action_t test_action(uint8_t item)
{
    switch (item) {
    case CASE_TEST_DUT:
        return CASE_ACT_DUT;
    case CASE_TEST_SINGLE:
        return CASE_ACT_SINGLE;
    case CASE_TEST_PAIRING:
        return CASE_ACT_PAIRING;
    case CASE_TEST_FACTORY_RESET:
        return CASE_ACT_FACTORY_RESET;
    case CASE_TEST_POWER_OFF:
        return CASE_ACT_POWER_OFF;
    case CASE_TEST_SHIP_MODE:
        return CASE_ACT_SHIP_MODE;
    default:
        return CASE_ACT_NONE;
    }
}

static uint8_t request_len(uint8_t cmd)
{
    switch (cmd) {
    case CASE_CMD_OPEN_BOX:
        return 6;
    case CASE_CMD_CLOSE_BOX:
    case CASE_CMD_POWER_OFF:
    case CASE_CMD_STATUS:
    case CASE_CMD_PAIRING:
    case CASE_CMD_FACTORY_RESET:
        return 3;
    case CASE_CMD_EXCHANGE_ADDR:
        return 9;
    case CASE_CMD_FACTORY_TEST:
        return 4;
    default:
        return 0;
    }
}

// f: complete frame with a good checksum. f[4] is the case battery, f[5] the next data byte.
void case_proto_handle(const uint8_t *f)
{
    uint8_t cmd = f[3];
    case_action_t act = CASE_ACT_NONE;

    if (f[1] != (s_ops->right ? CASE_TYPE_REQ_RIGHT : CASE_TYPE_REQ_LEFT) || f[2] != request_len(cmd)) {
        return;
    }

    switch (cmd) {
    case CASE_CMD_OPEN_BOX:
        reply(cmd, NULL, 0);
        s_ops->action(CASE_ACT_OPEN_BOX);
        return;
    case CASE_CMD_STATUS: {
        uint8_t data[2] = {s_ops->state(), s_ops->role()};
        reply(cmd, data, sizeof(data));
        return;
    }
    case CASE_CMD_EXCHANGE_ADDR:
        exchange_addr(&f[5]);
        return;
    case CASE_CMD_CLOSE_BOX:
        act = CASE_ACT_CLOSE_BOX;
        break;
    case CASE_CMD_POWER_OFF:
        act = CASE_ACT_POWER_OFF;
        break;
    case CASE_CMD_PAIRING:
        act = CASE_ACT_PAIRING;
        break;
    case CASE_CMD_FACTORY_RESET:
        act = CASE_ACT_FACTORY_RESET;
        break;
    case CASE_CMD_FACTORY_TEST:
        act = test_action(f[5]);
        break;
    default:
        break;
    }

    if (act == CASE_ACT_NONE || s_ops->busy()) {
        return;
    }
    if (cmd == CASE_CMD_CLOSE_BOX) {
        reply_close_box();
    } else {
        reply(cmd, &f[5], cmd == CASE_CMD_FACTORY_TEST ? 1 : 0);
    }
    s_ops->action(act);
}

static void drop(uint32_t n)
{
    s_len -= n;
    memmove(s_buf, s_buf + n, s_len);
}

// 05 can also be data: a bad candidate costs 1 byte, then search the head again
static void parse(case_frame_cb_t on_frame)
{
    while (s_len) {
        if (s_buf[0] != CASE_HEAD ||
            (s_len > 1 && s_buf[1] != CASE_TYPE_REQ_LEFT && s_buf[1] != CASE_TYPE_REQ_RIGHT) ||
            (s_len > 2 && (s_buf[2] < CASE_LEN_MIN || s_buf[2] > CASE_LEN_MAX))) {
            drop(1);
            continue;
        }
        if (s_len < 3 || s_len < 3u + s_buf[2]) {
            return;
        }

        uint32_t total = 3u + s_buf[2];
        if (checksum(s_buf, total - 1) != s_buf[total - 1]) {
            drop(1);
            continue;
        }
        on_frame(s_buf, (uint8_t)total);
        drop(total);
    }
}

void case_proto_init(const case_ops_t *ops)
{
    s_ops = ops;
    s_len = 0;
}

void case_proto_feed(uint32_t now_ms, const uint8_t *data, uint32_t len, case_frame_cb_t on_frame)
{
    if (s_len && now_ms - s_last_ms > CASE_RX_TIMEOUT_MS) {
        s_len = 0;
    }
    s_last_ms = now_ms;

    // parse() always leaves less than one full frame, so there is room for the next byte
    while (len--) {
        s_buf[s_len++] = *data++;
        parse(on_frame);
    }
}
