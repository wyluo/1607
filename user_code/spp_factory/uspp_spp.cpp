#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "spp_service.h"
#include "besbt.h"
#include "bts_bt_if.h"
#include "uspp_spp.h"

#define USPP_CHANNEL            RFCOMM_CHANNEL_CUSTOM_1     // 30
#define USPP_RX_CREDIT_BUF      1024
#define USPP_RING_SIZE          2048                        // power of 2
// Own bit, see enum app_ibrt_if_prevent_sniff
#define USPP_PREVENT_SNIFF      0x1000

// 040ad1c4-f608-4f80-bf9a-e78ca5cc437d, reversed: SDP_UUID_128BIT() sends uuid[15] first
static constexpr uint8_t uspp_uuid[16] = {
    0x7D, 0x43, 0xCC, 0xA5, 0x8C, 0xE7, 0x9A, 0xBF, 0x80, 0x4F, 0x08, 0xF6, 0xC4, 0xD1, 0x0A, 0x04,
};

// No SC_SERIAL_PORT (0x1101) in this record: OTA tools find TOTA (channel 12) by it
static const U8 s_class_id[] = {
    SDP_ATTRIB_HEADER_8BIT(17),
    SDP_UUID_128BIT(uspp_uuid),
};

static const U8 s_proto_desc[] = {
    SDP_ATTRIB_HEADER_8BIT(12),
    SDP_ATTRIB_HEADER_8BIT(3),
    SDP_UUID_16BIT(PROT_L2CAP),
    SDP_ATTRIB_HEADER_8BIT(5),
    SDP_UUID_16BIT(PROT_RFCOMM),
    SDP_UINT_8BIT(USPP_CHANNEL),
};

static const U8 s_profile_desc[] = {
    SDP_ATTRIB_HEADER_8BIT(22),
    SDP_ATTRIB_HEADER_8BIT(20),
    SDP_UUID_128BIT(uspp_uuid),
    SDP_UINT_16BIT(0x0102),
};

static const U8 s_service_name[] = {
    SDP_TEXT_8BIT(13),
    'T', 'W', '2', '4', '_', 'F', 'A', 'C', 'T', 'O', 'R', 'Y', '\0',
};

// Attribute ids in ascending order
static const bt_sdp_record_attr_t s_sdp_attrs[] = {
    SDP_ATTRIBUTE(AID_SERVICE_CLASS_ID_LIST, s_class_id),
    SDP_ATTRIBUTE(AID_PROTOCOL_DESC_LIST, s_proto_desc),
    SDP_ATTRIBUTE(AID_BT_PROFILE_DESC_LIST, s_profile_desc),
    SDP_ATTRIBUTE((AID_SERVICE_NAME + 0x0100), s_service_name),
};

static struct {
    const uspp_spp_cb_t *cb;
    volatile bool connected;
    uint32_t handle;
    bt_bdaddr_t remote;
    // BT thread writes, app thread reads
    uint8_t ring[USPP_RING_SIZE];
    volatile uint32_t wr;
    volatile uint32_t rd;
    volatile bool rx_posted;
} s_spp;

static void call_app(void (*fn)(void))
{
    app_bt_call_func_in_app_thread(0, 0, 0, 0, (uint32_t)fn);
}

static void on_opened(void)
{
    if (s_spp.connected) {
        s_spp.cb->opened();
    }
}

static void on_closed(void)
{
    s_spp.cb->closed();
}

static void on_rx(void)
{
    // Clear first: data written from here on posts again
    s_spp.rx_posted = false;
    __DMB();
    while (s_spp.rd != s_spp.wr) {
        uint32_t pos = s_spp.rd & (USPP_RING_SIZE - 1);
        uint32_t len = s_spp.wr - s_spp.rd;

        if (len > USPP_RING_SIZE - pos) {
            len = USPP_RING_SIZE - pos;
        }
        s_spp.cb->received(&s_spp.ring[pos], len);
        s_spp.rd += len;
    }
}

static void rx_data(const uint8_t *data, uint32_t len)
{
    uint32_t pos = s_spp.wr & (USPP_RING_SIZE - 1);
    uint32_t first = USPP_RING_SIZE - pos;

    if (len > USPP_RING_SIZE - (s_spp.wr - s_spp.rd)) {
        // One request at a time never gets here. The peer resends after its timeout.
        TRACE(0, "[USPP] rx overflow, drop %d", len);
        return;
    }
    if (first > len) {
        first = len;
    }
    memcpy(&s_spp.ring[pos], data, first);
    memcpy(s_spp.ring, data + first, len - first);
    __DMB();
    s_spp.wr += len;
    __DMB();
    if (!s_spp.rx_posted) {
        s_spp.rx_posted = true;
        call_app(on_rx);
    }
}

// BT thread: only store and forward
static int spp_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    uint32_t handle = param->spp_chan ? param->spp_chan->rfcomm_handle : 0;

    switch (event) {
    case BT_SPP_EVENT_OPENED:
        TRACE(0, "[USPP] opened handle=0x%x, busy=%d", handle, s_spp.connected);
        if (s_spp.connected) {
            break;                      // one tester at a time, the second one gets no reply
        }
        if (!param->spp_chan) {
            break;
        }
        s_spp.handle = handle;
        s_spp.remote = param->spp_chan->remote;
        s_spp.connected = true;
        if (bts_bt_if_get_dev_link_mode(&s_spp.remote) == IBRT_SNIFF_MODE) {
            bts_bt_if_dev_link_exit_sniff_mode(&s_spp.remote);
        }
        app_ibrt_if_prevent_sniff_set(s_spp.remote.address, USPP_PREVENT_SNIFF);
        call_app(on_opened);
        break;
    case BT_SPP_EVENT_CLOSED:
        TRACE(0, "[USPP] closed handle=0x%x", handle);
        if (!s_spp.connected || handle != s_spp.handle) {
            break;
        }
        s_spp.connected = false;
        app_ibrt_if_prevent_sniff_clear(s_spp.remote.address, USPP_PREVENT_SNIFF);
        call_app(on_closed);
        break;
    case BT_SPP_EVENT_RX_DATA:
        if (s_spp.connected && handle == s_spp.handle) {
            rx_data(param->rx_data_ptr, param->rx_data_len);
        }
        break;
    default:
        break;
    }
    return 0;
}

void uspp_spp_init(const uspp_spp_cb_t *cb)
{
    bt_status_t r1, r2, r3;

    s_spp.cb = cb;
    r1 = bta_spp_create_port(USPP_CHANNEL, s_sdp_attrs, ARRAY_SIZE(s_sdp_attrs));
    r2 = bta_spp_set_callback(USPP_CHANNEL, USPP_RX_CREDIT_BUF, spp_callback, NULL);
    r3 = bt_adapter_spp_listen(USPP_CHANNEL, true, NULL);
    TRACE(0, "[USPP] init: port=%d callback=%d listen=%d", r1, r2, r3);
}

bool uspp_spp_send(const uint8_t *data, uint16_t len)
{
    bt_status_t ret;

    if (!s_spp.connected) {
        return false;
    }
    ret = bta_spp_write(s_spp.handle, data, len);
    // PENDING: queued, sent by the BT thread
    if (ret != BT_STS_SUCCESS && ret != BT_STS_PENDING) {
        TRACE(0, "[USPP] tx %d failed: %d", len, ret);
        return false;
    }
    return true;
}

bool uspp_spp_get_remote(bt_bdaddr_t *addr)
{
    *addr = s_spp.remote;
    return s_spp.connected;
}
