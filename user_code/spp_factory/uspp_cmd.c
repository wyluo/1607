#include <string.h>
#include "uspp_cmd.h"

#define TYPE_REQ_ANY            0x01
#define TYPE_REQ_LEFT           0x11
#define TYPE_REQ_RIGHT          0x21
#define TYPE_RSP_UNKNOWN        0x02
#define TYPE_RSP_LEFT           0x12
#define TYPE_RSP_RIGHT          0x22

#define FAILED_ID_NONE          0xFF
#define GET_PROP_MAX_IDS        32

static const uspp_ops_t *s_ops;
static bool s_factory_mode;

void uspp_cmd_init(const uspp_ops_t *ops)
{
    s_ops = ops;
    s_factory_mode = false;
}

bool uspp_factory_mode_is_on(void)
{
    return s_factory_mode;
}

static uint32_t set_prop_reply(uint8_t *out, uspp_status_t st, uint8_t failed_id)
{
    out[0] = st;
    out[1] = failed_id;
    return 2;
}

static bool only_factory_mode_prop(const uspp_frame_t *req)
{
    if (req->cmd == USPP_CMD_GET_PROP) {
        return req->len == 1 && req->payload[0] == USPP_PROP_FACTORY_MODE;
    }
    if (req->cmd == USPP_CMD_SET_PROP) {
        return req->len >= 2 && req->payload[0] == USPP_PROP_FACTORY_MODE &&
               req->len == 2 + req->payload[1];
    }
    return false;
}

static uint32_t get_info(uint8_t *out)
{
    const char *name = s_ops->bt_name();
    uint8_t name_len = 0;
    uint8_t *p = out;

    while (name && name_len < USPP_NAME_MAX && name[name_len]) {
        name_len++;
    }

    *p++ = USPP_OK;
    *p++ = USPP_VER;
    *p++ = (uint8_t)USPP_MAX_PAYLOAD;
    *p++ = (uint8_t)(USPP_MAX_PAYLOAD >> 8);
    s_ops->fw_version(p);
    p += 4;
    s_ops->build_date((char *)p);
    p += USPP_BUILD_DATE_LEN;
    s_ops->bt_addr(p);
    p += 6;
    *p++ = s_ops->side();
    *p++ = name_len;
    if (name_len) {
        memcpy(p, name, name_len);
        p += name_len;
    }
    return p - out;
}

static uint32_t get_prop(const uspp_frame_t *req, uint8_t *out)
{
    uint32_t n = 1;

    if (req->len == 0 || req->len > GET_PROP_MAX_IDS) {
        out[0] = USPP_ERR_LEN;
        return 1;
    }
    for (uint32_t i = 0; i < req->len; i++) {
        uint8_t id = req->payload[i];
        uint8_t value[USPP_PROP_VALUE_MAX];
        uint8_t len;

        if (id == USPP_PROP_FACTORY_MODE) {
            value[0] = s_factory_mode;
            len = 1;
        } else if (id == USPP_PROP_TEST_MODE) {
            value[0] = 0;
            len = 1;
        } else {
            len = s_ops->prop_get(id, value);
        }
        if (n + 2 + len > USPP_MAX_PAYLOAD) {
            out[0] = USPP_ERR_LEN;
            return 1;
        }
        out[n++] = id;
        out[n++] = len;
        memcpy(&out[n], value, len);
        n += len;
    }
    out[0] = USPP_OK;
    return n;
}

static uspp_status_t set_test_mode(uint8_t mode)
{
    static const uint8_t acts[] = {
        [USPP_TEST_MODE_NON_SIGNALING] = USPP_ACT_NON_SIGNALING,
        [USPP_TEST_MODE_DUT] = USPP_ACT_DUT,
        [USPP_TEST_MODE_FREEMAN] = USPP_ACT_FREEMAN,
        [USPP_TEST_MODE_SINGLE_LINE_DLD] = USPP_ACT_SINGLE_LINE_DLD,
    };

    if (mode == 0) {
        return USPP_OK;
    }
    if (mode >= sizeof(acts)) {
        return USPP_ERR_PARAM;
    }
    if (!s_ops->test_mode_supported(mode)) {
        return USPP_ERR_UNSUPPORTED;
    }
    s_ops->schedule((uspp_action_t)acts[mode]);
    return USPP_OK;
}

static uspp_status_t set_one(uint8_t id, const uint8_t *v, uint8_t len)
{
    uint8_t max;

    switch (id) {
    case USPP_PROP_BATTERY:
    case USPP_PROP_LICENSE_STATE:
        return USPP_ERR_PARAM;          // read only
    case USPP_PROP_BT_ADDR:
        return len == 6 ? s_ops->prop_set(id, v, len) : USPP_ERR_LEN;
    case USPP_PROP_SN:
        return len == 7 ? s_ops->prop_set(id, v, len) : USPP_ERR_LEN;
    case USPP_PROP_TEST_MODE:
        return len == 1 ? set_test_mode(v[0]) : USPP_ERR_LEN;
    case USPP_PROP_FACTORY_MODE:
        if (len != 1) {
            return USPP_ERR_LEN;
        }
        if (v[0] > 1) {
            return USPP_ERR_PARAM;
        }
        if (s_factory_mode != v[0]) {
            s_factory_mode = v[0];
            s_ops->factory_mode(s_factory_mode);
        }
        return USPP_OK;
    case USPP_PROP_DC_CALIB:
        if (len != 1) {
            return USPP_ERR_LEN;
        }
        if (v[0] != 1) {
            return USPP_ERR_PARAM;
        }
        s_ops->schedule(USPP_ACT_DC_CALIB);
        return USPP_OK;
    case USPP_PROP_CAP_CLEAR:
    case USPP_PROP_CAP_DIFF:
        if (len != 1) {
            return USPP_ERR_LEN;
        }
        return v[0] == 1 ? s_ops->prop_set(id, v, len) : USPP_ERR_PARAM;
    case USPP_PROP_MIC_PATH:
        max = 3;
        break;
    case USPP_PROP_KEY_LIMIT:
    case USPP_PROP_EQ_BYPASS:
    case USPP_PROP_TX_ALGO_BYPASS:
    case USPP_PROP_PWR_KEY_TEST:
        max = 1;
        break;
    default:                            // unknown, or TBD (82, 85, 86)
        return USPP_ERR_UNSUPPORTED;
    }
    if (len != 1) {
        return USPP_ERR_LEN;
    }
    return v[0] <= max ? s_ops->prop_set(id, v, len) : USPP_ERR_PARAM;
}

static uint32_t set_prop(const uspp_frame_t *req, uint8_t *out)
{
    const uint8_t *p = req->payload;
    uint32_t i;
    uint32_t count = 0;
    uint8_t alone = 0;

    // Check the whole TLV list first: a bad format executes nothing
    for (i = 0; i + 2 <= req->len && i + 2 + p[i + 1] <= req->len; i += 2 + p[i + 1]) {
        if (!alone && (p[i] == USPP_PROP_TEST_MODE || p[i] == USPP_PROP_DC_CALIB)) {
            alone = p[i];
        }
        count++;
    }
    if (i != req->len || count == 0) {
        return set_prop_reply(out, USPP_ERR_LEN, FAILED_ID_NONE);
    }
    if (alone && count > 1) {
        return set_prop_reply(out, USPP_ERR_PARAM, alone);
    }

    for (i = 0; i < req->len; i += 2 + p[i + 1]) {
        uspp_status_t st = set_one(p[i], &p[i + 2], p[i + 1]);
        if (st != USPP_OK) {
            return set_prop_reply(out, st, p[i]);
        }
    }
    return set_prop_reply(out, USPP_OK, FAILED_ID_NONE);
}

static uspp_status_t factory_reset(const uspp_frame_t *req)
{
    static const uint8_t magic[4] = {0x52, 0x53, 0x54, 0x21};

    if (req->len != 5) {
        return USPP_ERR_LEN;
    }
    if (memcmp(req->payload, magic, sizeof(magic)) != 0) {
        return USPP_ERR_PARAM;
    }
    if (req->payload[4] != 2) {
        return req->payload[4] > 2 ? USPP_ERR_PARAM : USPP_ERR_UNSUPPORTED;
    }
    s_ops->schedule(USPP_ACT_EXIT_FACTORY);
    return USPP_OK;
}

static uint32_t dispatch(const uspp_frame_t *req, uint8_t *out)
{
    uspp_action_t act = USPP_ACT_NONE;

    if (!s_factory_mode && !only_factory_mode_prop(req)) {
        if (req->cmd == USPP_CMD_SET_PROP) {
            return set_prop_reply(out, USPP_ERR_BUSY, req->len ? req->payload[0] : FAILED_ID_NONE);
        }
        out[0] = USPP_ERR_BUSY;
        return 1;
    }

    switch (req->cmd) {
    case USPP_CMD_GET_INFO:
        if (req->len) {
            break;
        }
        return get_info(out);
    case USPP_CMD_GET_PROP:
        return get_prop(req, out);
    case USPP_CMD_SET_PROP:
        if (s_ops->busy()) {
            return set_prop_reply(out, USPP_ERR_BUSY, req->len ? req->payload[0] : FAILED_ID_NONE);
        }
        return set_prop(req, out);
    case USPP_CMD_FACTORY_RESET:
        out[0] = s_ops->busy() ? USPP_ERR_BUSY : factory_reset(req);
        return 1;
    case USPP_CMD_REBOOT:
        act = USPP_ACT_REBOOT;
        break;
    case USPP_CMD_POWER_OFF:
        act = USPP_ACT_POWER_OFF;
        break;
    case USPP_CMD_SHIP_MODE:
        act = USPP_ACT_SHIP_MODE;
        break;
    default:
        out[0] = USPP_ERR_CMD;
        return 1;
    }

    if (req->len) {
        out[0] = USPP_ERR_LEN;
    } else if (s_ops->busy()) {
        out[0] = USPP_ERR_BUSY;
    } else {
        s_ops->schedule(act);
        out[0] = USPP_OK;
    }
    return 1;
}

uint32_t uspp_cmd_handle(const uspp_frame_t *req, uint8_t *tx)
{
    uint8_t side = s_ops->side();
    uint8_t rsp = side == USPP_SIDE_LEFT ? TYPE_RSP_LEFT :
                  side == USPP_SIDE_RIGHT ? TYPE_RSP_RIGHT : TYPE_RSP_UNKNOWN;
    uint8_t expect = side == USPP_SIDE_LEFT ? TYPE_REQ_LEFT :
                     side == USPP_SIDE_RIGHT ? TYPE_REQ_RIGHT : 0;
    uint8_t *out = &tx[USPP_HDR_LEN];
    uint32_t len;

    if (req->type != TYPE_REQ_ANY && req->type != TYPE_REQ_LEFT && req->type != TYPE_REQ_RIGHT) {
        return 0;                       // a reply or an undefined type
    }
    if (req->type != expect) {
        out[0] = USPP_ERR_SIDE;
        len = 1;
    } else {
        len = dispatch(req, out);
    }
    return uspp_frame_seal(tx, rsp, req->seq, req->cmd, (uint16_t)len);
}
