#include <string.h>
#include "xzx_capsensor_spp_core.h"

#define CAPSENSOR_SPP_HEAD0              0xA5
#define CAPSENSOR_SPP_HEAD1              0x5A
#define CAPSENSOR_SPP_VERSION            0x02
#define CAPSENSOR_SPP_HEADER_SIZE        8
#define CAPSENSOR_SPP_CRC_SIZE           4
#define CAPSENSOR_SPP_RESPONSE           0x80
#define CAPSENSOR_SPP_DIVIDER_MAX        100
#define CAPSENSOR_SPP_FEATURES           0x0F    // data, event, set config, recalibrate
#define CAPSENSOR_SPP_CONFIG_ITEM_SIZE   5       // parameter number + value
#define CAPSENSOR_SPP_RESPONSE_MAX       (2 + 9 * CAPSENSOR_SPP_PARAM_NUM)    // GET_CONFIG is the longest one
#define CAPSENSOR_SPP_EVENT_SIZE         16
#define CAPSENSOR_SPP_DATA_SIZE_MAX      (44 + 4 * CAPSENSOR_SPP_CHANNEL_MAX)

#define CAPSENSOR_SPP_V1_COMMAND         "CAPSENSOR_DEBUG"
#define CAPSENSOR_SPP_V1_COMMAND_SIZE    15      // one more byte follows: 1 = start

enum
{
    CAPSENSOR_SPP_TYPE_GET_INFO = 0x01,
    CAPSENSOR_SPP_TYPE_GET_CONFIG = 0x02,
    CAPSENSOR_SPP_TYPE_SET_STREAM = 0x03,
    CAPSENSOR_SPP_TYPE_SET_CONFIG = 0x04,
    CAPSENSOR_SPP_TYPE_RESET_CONFIG = 0x05,
    CAPSENSOR_SPP_TYPE_RECALIBRATE = 0x06,
    CAPSENSOR_SPP_TYPE_DATA = 0x40,
    CAPSENSOR_SPP_TYPE_EVENT = 0x41,
};

typedef enum
{
    CAPSENSOR_SPP_STATUS_OK,
    CAPSENSOR_SPP_STATUS_UNKNOWN_TYPE,
    CAPSENSOR_SPP_STATUS_BAD_LENGTH,
    CAPSENSOR_SPP_STATUS_BAD_PARAM,
    CAPSENSOR_SPP_STATUS_OUT_OF_RANGE,
    CAPSENSOR_SPP_STATUS_BUSY,
} capsensor_spp_status_t;

typedef enum
{
    CAPSENSOR_SPP_STREAM_OFF,
    CAPSENSOR_SPP_STREAM_V1,
    CAPSENSOR_SPP_STREAM_V2,
} capsensor_spp_stream_t;

typedef struct
{
    int32_t min;
    int32_t max;
} capsensor_spp_range_t;

static const capsensor_spp_range_t g_param_range[CAPSENSOR_SPP_PARAM_NUM] =
{
    [CAPSENSOR_SPP_PARAM_ON_THRESHOLD0]    = {0, 1048575},
    [CAPSENSOR_SPP_PARAM_ON_THRESHOLD1]    = {0, 1048575},
    [CAPSENSOR_SPP_PARAM_OFF_THRESHOLD0]   = {0, 1048575},
    [CAPSENSOR_SPP_PARAM_OFF_THRESHOLD1]   = {0, 1048575},
    [CAPSENSOR_SPP_PARAM_ON_COUNT]         = {1, 255},
    [CAPSENSOR_SPP_PARAM_OFF_COUNT]        = {1, 255},
    [CAPSENSOR_SPP_PARAM_SUM_THRESHOLD]    = {0, 2097150},
    [CAPSENSOR_SPP_PARAM_SUM_COUNT]        = {1, 255},
    [CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD0]  = {0, 1048575},
    [CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD1]  = {0, 1048575},
    [CAPSENSOR_SPP_PARAM_BASELINE_TRACK0]  = {0, 32767},
    [CAPSENSOR_SPP_PARAM_BASELINE_TRACK1]  = {0, 32767},
    [CAPSENSOR_SPP_PARAM_BASELINE_STABLE0] = {0, 32767},
    [CAPSENSOR_SPP_PARAM_BASELINE_STABLE1] = {0, 32767},
    [CAPSENSOR_SPP_PARAM_START_COUNT]      = {1, 32767},
    [CAPSENSOR_SPP_PARAM_ON_DELAY_ENABLE]  = {0, 1},
    [CAPSENSOR_SPP_PARAM_ON_DELAY_COUNT]   = {1, 255},
    [CAPSENSOR_SPP_PARAM_ON_DELAY_STABLE]  = {0, 32767},
};

static struct
{
    const capsensor_spp_ops_t *ops;         // NULL: not initialized, samples are ignored
    int32_t defaults[CAPSENSOR_SPP_PARAM_NUM];

    // Written by the BT thread, read by the cap sensor thread
    int32_t values[CAPSENSOR_SPP_PARAM_NUM];
    bool config_pending;                    // values not taken by the cap sensor thread yet
    bool recalibrate_pending;
    volatile capsensor_spp_stream_t stream;
    volatile uint8_t divider;

    // Written by the cap sensor thread
    volatile bool baseline_valid;
    bool config_changed;                    // the values in use differ from the defaults
    bool on_ear;
    uint16_t report_sequence;
    uint32_t sample_count;
} g_server;

// One buffer per thread
static uint8_t g_rx_buffer[CAPSENSOR_SPP_FRAME_MAX];
static uint16_t g_rx_length;
static uint8_t g_response_buffer[CAPSENSOR_SPP_FRAME_OVERHEAD + CAPSENSOR_SPP_RESPONSE_MAX];
static uint8_t g_report_buffer[CAPSENSOR_SPP_FRAME_OVERHEAD + CAPSENSOR_SPP_DATA_SIZE_MAX];

static uint16_t capsensor_spp_get_u16(const uint8_t *data)
{
    return (uint16_t)(data[0] | (data[1] << 8));
}

static uint32_t capsensor_spp_get_u32(const uint8_t *data)
{
    return capsensor_spp_get_u16(data) | ((uint32_t)capsensor_spp_get_u16(data + 2) << 16);
}

static uint8_t *capsensor_spp_put_u16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
    return data + 2;
}

static uint8_t *capsensor_spp_put_u32(uint8_t *data, uint32_t value)
{
    data = capsensor_spp_put_u16(data, (uint16_t)value);
    return capsensor_spp_put_u16(data, (uint16_t)(value >> 16));
}

// CRC-32 of IEEE 802.3, same as zlib
static uint32_t capsensor_spp_crc32(const uint8_t *data, uint32_t length)
{
    uint32_t crc = 0xFFFFFFFF;

    while (length--)
    {
        crc ^= *data++;
        for (int i = 0; i < 8; i++)
        {
            crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0);
        }
    }
    return ~crc;
}

// The payload is already in the frame, behind the header
static void capsensor_spp_send_frame(uint8_t *frame, uint8_t type, uint16_t sequence, uint16_t payload_length)
{
    frame[0] = CAPSENSOR_SPP_HEAD0;
    frame[1] = CAPSENSOR_SPP_HEAD1;
    frame[2] = CAPSENSOR_SPP_VERSION;
    frame[3] = type;
    capsensor_spp_put_u16(&frame[4], sequence);
    capsensor_spp_put_u16(&frame[6], payload_length);
    capsensor_spp_put_u32(&frame[CAPSENSOR_SPP_HEADER_SIZE + payload_length],
                          capsensor_spp_crc32(&frame[2], CAPSENSOR_SPP_HEADER_SIZE - 2 + payload_length));
    g_server.ops->send(frame, CAPSENSOR_SPP_FRAME_OVERHEAD + payload_length);
}

static void capsensor_spp_update_config(const int32_t values[CAPSENSOR_SPP_PARAM_NUM])
{
    uint32_t lock = g_server.ops->lock();

    memcpy(g_server.values, values, sizeof(g_server.values));
    g_server.config_pending = true;
    g_server.ops->unlock(lock);
}

// All or nothing. bad_param: parameter number of the error, 0 if there is none
static capsensor_spp_status_t capsensor_spp_set_config(const uint8_t *payload, uint16_t length, uint8_t *bad_param)
{
    int32_t values[CAPSENSOR_SPP_PARAM_NUM];
    uint32_t seen = 0;
    uint8_t count;

    *bad_param = 0;
    if (length < 1 || payload[0] == 0 || length != 1 + payload[0] * CAPSENSOR_SPP_CONFIG_ITEM_SIZE)
    {
        return CAPSENSOR_SPP_STATUS_BAD_LENGTH;
    }

    memcpy(values, g_server.values, sizeof(values));
    count = payload[0];
    payload++;
    for (uint8_t i = 0; i < count; i++, payload += CAPSENSOR_SPP_CONFIG_ITEM_SIZE)
    {
        uint8_t number = payload[0];
        int32_t value = (int32_t)capsensor_spp_get_u32(&payload[1]);

        if (number < 1 || number > CAPSENSOR_SPP_PARAM_NUM || (seen & (1UL << number)))
        {
            *bad_param = number;
            return CAPSENSOR_SPP_STATUS_BAD_PARAM;
        }
        if (value < g_param_range[number - 1].min || value > g_param_range[number - 1].max)
        {
            *bad_param = number;
            return CAPSENSOR_SPP_STATUS_OUT_OF_RANGE;
        }
        seen |= 1UL << number;
        values[number - 1] = value;
    }

    for (uint8_t i = 0; i < CAPSENSOR_SPP_PAIR_NUM; i++)
    {
        uint8_t on = CAPSENSOR_SPP_PARAM_ON_THRESHOLD0 + i;
        uint8_t off = CAPSENSOR_SPP_PARAM_OFF_THRESHOLD0 + i;

        if (values[off] > values[on])
        {
            *bad_param = (seen & (1UL << (off + 1))) ? off + 1 : on + 1;
            return CAPSENSOR_SPP_STATUS_OUT_OF_RANGE;
        }
    }

    capsensor_spp_update_config(values);
    return CAPSENSOR_SPP_STATUS_OK;
}

static capsensor_spp_status_t capsensor_spp_set_stream(const uint8_t *payload, uint16_t length)
{
    if (length != 2)
    {
        return CAPSENSOR_SPP_STATUS_BAD_LENGTH;
    }
    if (payload[0] == 0)
    {
        g_server.stream = CAPSENSOR_SPP_STREAM_OFF;
        return CAPSENSOR_SPP_STATUS_OK;
    }
    if (payload[0] != 1 || payload[1] < 1 || payload[1] > CAPSENSOR_SPP_DIVIDER_MAX)
    {
        return CAPSENSOR_SPP_STATUS_OUT_OF_RANGE;
    }
    g_server.divider = payload[1];
    g_server.stream = CAPSENSOR_SPP_STREAM_V2;
    return CAPSENSOR_SPP_STATUS_OK;
}

static void capsensor_spp_recalibrate(void)
{
    uint32_t lock = g_server.ops->lock();

    // Not again while it is running, e.g. for a repeated request
    if (g_server.baseline_valid)
    {
        g_server.recalibrate_pending = true;
    }
    g_server.ops->unlock(lock);
}

static uint8_t *capsensor_spp_put_info(uint8_t *out)
{
    capsensor_spp_info_t info;
    uint8_t version_length;

    memset(&info, 0, sizeof(info));
    g_server.ops->get_info(&info);
    info.version[CAPSENSOR_SPP_VERSION_MAX] = '\0';
    version_length = (uint8_t)strlen(info.version);

    *out++ = info.side;
    *out++ = info.channel_num;
    *out++ = 0;
    out = capsensor_spp_put_u16(out, info.sample_interval_ms);
    out = capsensor_spp_put_u16(out, CAPSENSOR_SPP_PAYLOAD_MAX);
    for (uint8_t i = 0; i < CAPSENSOR_SPP_PAIR_NUM; i++)
    {
        *out++ = info.detect_channel[i];
        *out++ = info.reference_channel[i];
    }
    out = capsensor_spp_put_u32(out, info.full_scale);
    out = capsensor_spp_put_u32(out, CAPSENSOR_SPP_FEATURES);
    *out++ = version_length;
    memcpy(out, info.version, version_length);
    return out + version_length;
}

static uint8_t *capsensor_spp_put_config(uint8_t *out)
{
    *out++ = CAPSENSOR_SPP_PARAM_NUM;
    for (uint8_t i = 0; i < CAPSENSOR_SPP_PARAM_NUM; i++)
    {
        *out++ = i + 1;
        out = capsensor_spp_put_u32(out, (uint32_t)g_server.values[i]);
        out = capsensor_spp_put_u32(out, (uint32_t)g_server.defaults[i]);
    }
    return out;
}

static void capsensor_spp_request_handler(uint8_t type, uint16_t sequence, const uint8_t *payload, uint16_t length)
{
    uint8_t *response = &g_response_buffer[CAPSENSOR_SPP_HEADER_SIZE];
    uint8_t *out = response + 1;            // response[0] is the status
    capsensor_spp_status_t status = (length == 0) ? CAPSENSOR_SPP_STATUS_OK : CAPSENSOR_SPP_STATUS_BAD_LENGTH;

    if (type & CAPSENSOR_SPP_RESPONSE)
    {
        return;     // not a request
    }

    switch (type)
    {
        case CAPSENSOR_SPP_TYPE_GET_INFO:
            if (status == CAPSENSOR_SPP_STATUS_OK)
            {
                out = capsensor_spp_put_info(out);
            }
            break;
        case CAPSENSOR_SPP_TYPE_GET_CONFIG:
            if (status == CAPSENSOR_SPP_STATUS_OK)
            {
                out = capsensor_spp_put_config(out);
            }
            break;
        case CAPSENSOR_SPP_TYPE_SET_STREAM:
            status = capsensor_spp_set_stream(payload, length);
            break;
        case CAPSENSOR_SPP_TYPE_SET_CONFIG:
            status = capsensor_spp_set_config(payload, length, out);
            out++;
            break;
        case CAPSENSOR_SPP_TYPE_RESET_CONFIG:
            if (status == CAPSENSOR_SPP_STATUS_OK)
            {
                capsensor_spp_update_config(g_server.defaults);
            }
            break;
        case CAPSENSOR_SPP_TYPE_RECALIBRATE:
            if (status == CAPSENSOR_SPP_STATUS_OK)
            {
                capsensor_spp_recalibrate();
            }
            break;
        default:
            status = CAPSENSOR_SPP_STATUS_UNKNOWN_TYPE;
            break;
    }

    response[0] = status;
    capsensor_spp_send_frame(g_response_buffer, type | CAPSENSOR_SPP_RESPONSE, sequence, (uint16_t)(out - response));
}

static void capsensor_spp_drop_rx(uint16_t length)
{
    g_rx_length -= length;
    memmove(g_rx_buffer, g_rx_buffer + length, g_rx_length);
}

static void capsensor_spp_parse_rx(void)
{
    while (g_rx_length > 0)
    {
        uint16_t skip = 0;
        uint16_t payload_length;
        uint16_t crc_offset;

        // A single A5 at the end can be the first half of a frame head
        while (skip < g_rx_length && !(g_rx_buffer[skip] == CAPSENSOR_SPP_HEAD0 &&
               (skip + 1 == g_rx_length || g_rx_buffer[skip + 1] == CAPSENSOR_SPP_HEAD1)))
        {
            skip++;
        }
        capsensor_spp_drop_rx(skip);
        if (g_rx_length < CAPSENSOR_SPP_HEADER_SIZE)
        {
            return;
        }

        payload_length = capsensor_spp_get_u16(&g_rx_buffer[6]);
        if (g_rx_buffer[2] != CAPSENSOR_SPP_VERSION || payload_length > CAPSENSOR_SPP_PAYLOAD_MAX)
        {
            capsensor_spp_drop_rx(1);
            continue;
        }
        if (g_rx_length < CAPSENSOR_SPP_FRAME_OVERHEAD + payload_length)
        {
            return;
        }

        crc_offset = CAPSENSOR_SPP_HEADER_SIZE + payload_length;
        if (capsensor_spp_crc32(&g_rx_buffer[2], crc_offset - 2) != capsensor_spp_get_u32(&g_rx_buffer[crc_offset]))
        {
            capsensor_spp_drop_rx(1);
            continue;
        }
        capsensor_spp_request_handler(g_rx_buffer[3], capsensor_spp_get_u16(&g_rx_buffer[4]),
                                      &g_rx_buffer[CAPSENSOR_SPP_HEADER_SIZE], payload_length);
        capsensor_spp_drop_rx(crc_offset + CAPSENSOR_SPP_CRC_SIZE);
    }
}

void capsensor_spp_core_init(const capsensor_spp_ops_t *ops, const int32_t defaults[CAPSENSOR_SPP_PARAM_NUM])
{
    memset(&g_server, 0, sizeof(g_server));
    memcpy(g_server.defaults, defaults, sizeof(g_server.defaults));
    memcpy(g_server.values, defaults, sizeof(g_server.values));
    g_server.divider = 1;
    g_rx_length = 0;
    g_server.ops = ops;     // last: the cap sensor thread is already running
}

void capsensor_spp_core_on_connection(void)
{
    g_server.stream = CAPSENSOR_SPP_STREAM_OFF;
    g_rx_length = 0;
}

void capsensor_spp_core_on_receive(const uint8_t *data, uint16_t length)
{
    // V1 command, always sent alone
    if (length > CAPSENSOR_SPP_V1_COMMAND_SIZE &&
        memcmp(data, CAPSENSOR_SPP_V1_COMMAND, CAPSENSOR_SPP_V1_COMMAND_SIZE) == 0)
    {
        g_server.stream = (data[CAPSENSOR_SPP_V1_COMMAND_SIZE] == 1) ? CAPSENSOR_SPP_STREAM_V1 : CAPSENSOR_SPP_STREAM_OFF;
        g_rx_length = 0;
        return;
    }

    while (length > 0)
    {
        uint16_t part = CAPSENSOR_SPP_FRAME_MAX - g_rx_length;

        if (part > length)
        {
            part = length;
        }
        memcpy(&g_rx_buffer[g_rx_length], data, part);
        g_rx_length += part;
        data += part;
        length -= part;
        capsensor_spp_parse_rx();   // a full buffer always holds a complete frame or garbage, so there is room again
    }
}

bool capsensor_spp_core_take_config(int32_t values[CAPSENSOR_SPP_PARAM_NUM])
{
    uint32_t lock;
    bool pending;

    if (g_server.ops == NULL)
    {
        return false;
    }

    lock = g_server.ops->lock();
    pending = g_server.config_pending;
    if (pending)
    {
        g_server.config_pending = false;
        memcpy(values, g_server.values, sizeof(g_server.values));
    }
    g_server.ops->unlock(lock);

    if (pending)
    {
        g_server.config_changed = memcmp(values, g_server.defaults, sizeof(g_server.defaults)) != 0;
    }
    return pending;
}

bool capsensor_spp_core_take_recalibrate(void)
{
    uint32_t lock;
    bool pending;

    if (g_server.ops == NULL)
    {
        return false;
    }

    lock = g_server.ops->lock();
    pending = g_server.recalibrate_pending;
    g_server.recalibrate_pending = false;
    if (pending)
    {
        g_server.baseline_valid = false;
    }
    g_server.ops->unlock(lock);
    return pending;
}

static void capsensor_spp_send_event(const capsensor_spp_sample_t *sample)
{
    uint8_t *payload = &g_report_buffer[CAPSENSOR_SPP_HEADER_SIZE];
    uint8_t *out = capsensor_spp_put_u32(payload, sample->now_ms);

    *out++ = sample->on_ear ? 1 : 2;
    *out++ = sample->on_ear ? 0 : sample->off_ear_reason;
    out = capsensor_spp_put_u16(out, 0);
    out = capsensor_spp_put_u32(out, (uint32_t)sample->diff[0]);
    capsensor_spp_put_u32(out, (uint32_t)sample->diff[1]);
    capsensor_spp_send_frame(g_report_buffer, CAPSENSOR_SPP_TYPE_EVENT, g_server.report_sequence++,
                             CAPSENSOR_SPP_EVENT_SIZE);
}

static void capsensor_spp_send_data(const capsensor_spp_sample_t *sample)
{
    const int32_t *const pairs[] = {sample->baseline, sample->current, sample->diff, sample->min_baseline};
    uint8_t *payload = &g_report_buffer[CAPSENSOR_SPP_HEADER_SIZE];
    uint8_t *out = capsensor_spp_put_u32(payload, sample->now_ms);

    out = capsensor_spp_put_u32(out, g_server.sample_count);
    *out++ = sample->on_ear;
    *out++ = (uint8_t)(sample->baseline_valid | (g_server.config_changed << 1));
    *out++ = sample->channel_num;
    *out++ = 0;
    for (uint8_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++)
    {
        out = capsensor_spp_put_u32(out, (uint32_t)pairs[i][0]);
        out = capsensor_spp_put_u32(out, (uint32_t)pairs[i][1]);
    }
    for (uint8_t i = 0; i < sample->channel_num; i++)
    {
        out = capsensor_spp_put_u32(out, sample->raw[i]);
    }
    capsensor_spp_send_frame(g_report_buffer, CAPSENSOR_SPP_TYPE_DATA, g_server.report_sequence++,
                             (uint16_t)(out - payload));
}

void capsensor_spp_core_on_sample(const capsensor_spp_sample_t *sample)
{
    bool wear_changed;

    if (g_server.ops == NULL)
    {
        return;
    }

    g_server.sample_count++;
    g_server.baseline_valid = sample->baseline_valid;
    wear_changed = sample->on_ear != g_server.on_ear;
    g_server.on_ear = sample->on_ear;

    if (g_server.stream != CAPSENSOR_SPP_STREAM_V2)
    {
        return;
    }
    if (wear_changed)
    {
        capsensor_spp_send_event(sample);
    }
    if (g_server.sample_count % g_server.divider == 0)
    {
        capsensor_spp_send_data(sample);
    }
}

bool capsensor_spp_core_is_v1_on(void)
{
    return g_server.stream == CAPSENSOR_SPP_STREAM_V1;
}
