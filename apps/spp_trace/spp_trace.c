/***************************************************************************
 *
 * Copyright 2015-2024 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "kfifo.h"
#include "cmsis_os.h"
#include "app_utils.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "plat_types.h"
#include "spp_trace.h"
#include "btapp.h"
#include "bluetooth_bt_api.h"

#include "bts_bt_if.h"
#include "bts_tws_api.h"

#if 0
#define SPP_TRACE_DEBUG(s, ...) TRACE(0, s, ##__VA_ARGS__)
#else
#define SPP_TRACE_DEBUG(s, ...)
#endif

#if defined(__3M_PACK__)
#define SPP_PACKET_MAX_SIZE     (988)
#else
#define SPP_PACKET_MAX_SIZE     (664)
#endif

#define SPP_SEND_CACHE_PACKET_CNT   (1)

static bool g_log_started = false;
static uint32_t g_lost_frame_cnt = 0;

#define FIFO_BUF_SIZE       (1024 * 8)
static uint8_t g_trace_fifo_buf[FIFO_BUF_SIZE];
static struct kfifo g_trace_fifo;

#define THREAD_STACK_SIZE       (2 * 1024)
#define THREAD_SIGNAL_PUT_DATA  (0x01)
static osThreadId spp_trace_thread_tid = NULL;

static uint8_t g_send_cache_buf[SPP_PACKET_MAX_SIZE * SPP_SEND_CACHE_PACKET_CNT];

/* ------------------------------ SPP Info  ------------------------------ */
static bool g_spp_inited = false;
static bool g_spp_connected = false;
static bt_spp_channel_t *g_spp_device = NULL;

static const uint8_t g_spp_comm_uuid_128[16] = {
    /* Big Endian: 11111111-1111-1111-2233-445566778899 */
    0x99, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11
};

static const U8 _sppClassId[] = {
    SDP_ATTRIB_HEADER_8BIT(17),
    SDP_UUID_128BIT(g_spp_comm_uuid_128),
};

static const U8 _sppProtoDescList[] = {
    SDP_ATTRIB_HEADER_8BIT(12),
    SDP_ATTRIB_HEADER_8BIT(3),
    SDP_UUID_16BIT(PROT_L2CAP),
    SDP_ATTRIB_HEADER_8BIT(5),
    SDP_UUID_16BIT(PROT_RFCOMM),
    SDP_UINT_8BIT(RFCOMM_CHANNEL_20)
};

static const U8 _sppProfileDescList[] = {
    SDP_ATTRIB_HEADER_8BIT(8),
    SDP_ATTRIB_HEADER_8BIT(6),
    SDP_UUID_16BIT(SC_SERIAL_PORT),
    SDP_UINT_16BIT(0x0102)
};

static const U8 _sppServiceName[] = {
    SDP_TEXT_8BIT(6),
    'T', 'R', 'A', 'C', 'E', '\0'
};

static const bt_sdp_record_attr_t _sppSdpAttributes[] = {
    SDP_ATTRIBUTE(AID_SERVICE_CLASS_ID_LIST, _sppClassId),
    SDP_ATTRIBUTE(AID_PROTOCOL_DESC_LIST, _sppProtoDescList),
    SDP_ATTRIBUTE(AID_BT_PROFILE_DESC_LIST, _sppProfileDescList),
    SDP_ATTRIBUTE((AID_SERVICE_NAME + 0x0100), _sppServiceName),
};

/* ------------------------------ SPP Comm ------------------------------ */
static void POSSIBLY_UNUSED spp_comm_entry_active_mode(uint8_t device_id)
{
    TRACE(0, "[%s] device_id: %d", __func__, device_id);

    struct BT_DEVICE_T *dev = app_bt_get_device(device_id);

    if (dev == NULL) {
        TRACE(0, "[%s] dev is NULL", __func__);
        return;
    }

    bts_tws_if_tws_link_exit_sniff_mode();
    bts_bt_if_dev_link_exit_sniff_mode((const bt_bdaddr_t *)&dev->remote);
    app_ibrt_if_prevent_sniff_set((uint8_t *)&dev->remote, AVRCP_STATUS_CHANING);
}

static bool POSSIBLY_UNUSED spp_comm_check_cmd(uint8_t *buf, uint32_t len, const char *cmd)
{
    if ((len >= strlen(cmd)) && !strncmp((const char *)buf, cmd, strlen(cmd))) {
        return true;
    } else {
        return false;
    }
}

static int spp_comm_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    SPP_TRACE_DEBUG("[%s] event: %d, device_id: %d, rfcomm: %d, len: %d", __func__,
        event, param->device_id, param->spp_chan->rfcomm_handle, param->rx_data_len);

    if (event == BT_SPP_EVENT_OPENED) {
        TRACE(0, "[%s] BT_SPP_EVENT_OPENED", __func__);
        TRACE(0, "[%s] ch: %d, tx_mtu: %d, rx_credits: %d, free_tx_buf_cnt: %d", __func__,
                param->spp_chan->port->local_server_channel,
                param->spp_chan->tx_mtu,
                param->spp_chan->rx_credits,
                param->spp_chan->free_tx_buf_cnt);

        spp_comm_entry_active_mode(param->device_id);
        g_spp_device = param->spp_chan;
        g_spp_connected = true;
    } else if (event == BT_SPP_EVENT_CLOSED) {
        TRACE(0, "[%s] BT_SPP_EVENT_CLOSED", __func__);
        if (g_spp_device == param->spp_chan) {
            g_spp_connected = false;
        } else {
            TRACE(0, "[%s] WARNING: spp chan is wrong", __func__);
        }
    } else if (event == BT_SPP_EVENT_TX_DONE) {
        SPP_TRACE_DEBUG("[%s] BT_SPP_EVENT_TX_DONE", __func__);
    } else if (event == BT_SPP_EVENT_RX_DATA) {
        TRACE(0, "[%s] BT_SPP_EVENT_RX_DATA", __func__);

        #define CMD_BUF_SIZE    (1024 + 12)
        static uint8_t cmd_buf[CMD_BUF_SIZE];

        if (param->rx_data_len >= CMD_BUF_SIZE) {
            TRACE(0, "[%s] ERROR: rx_data_len(%d) is too large", __func__, param->rx_data_len);
            return -1;
        }

        memset(cmd_buf, 0, CMD_BUF_SIZE);
        memcpy(cmd_buf, param->rx_data_ptr, MIN(param->rx_data_len, CMD_BUF_SIZE - 1));
        TRACE(0, "[%s] cmd: %s, len: %d", __func__, cmd_buf, param->rx_data_len);

        if (spp_comm_check_cmd(cmd_buf, param->rx_data_len, "spp_trace:start")) {
            TRACE(0, "[%s] Start ...", __func__);
            app_sysfreq_req(APP_SYSFREQ_USER_TOTA, APP_SYSFREQ_208M);
            kfifo_init(&g_trace_fifo, g_trace_fifo_buf, FIFO_BUF_SIZE);
            g_lost_frame_cnt = 0;
            g_log_started = true;
        } else if (spp_comm_check_cmd(cmd_buf, param->rx_data_len, "spp_trace:stop")) {
            TRACE(0, "[%s] Stop ...", __func__);
            g_log_started = false;
            app_sysfreq_req(APP_SYSFREQ_USER_TOTA, APP_SYSFREQ_32K);
#ifdef AUDIO_DEBUG_CMD
        } else if (spp_comm_check_cmd(cmd_buf, param->rx_data_len, "audio_test")) {
            TRACE(0, "[%s] audio_test ...", __func__);
            extern uint32_t app_trace_rx_process(uint8_t *buf, uint32_t len);
            app_trace_rx_process(cmd_buf, param->rx_data_len);
#endif
        } else {
            uint32_t ret_len = MIN(param->rx_data_len, CMD_BUF_SIZE - strlen("Buds RSP: ") - 1);
            TRACE(0, "[%s] WARNING: Invalid cmd", __func__);

            // Loop test
            memset(cmd_buf, 0, CMD_BUF_SIZE);
            memcpy(cmd_buf, "Buds RSP: ", strlen("Buds RSP: "));
            memcpy(cmd_buf + strlen("Buds RSP: "), param->rx_data_ptr, ret_len);

            TRACE(0, "[%s] device_id: %d, rsp: %s", __func__, param->device_id, cmd_buf);
            bta_spp_write(param->spp_chan->rfcomm_handle, cmd_buf, ret_len + strlen("Buds RSP: "));
        }
    }

    return 0;
}

static int spp_client_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    TRACE(5, "[%s] event: %d, device_id: %d, rfcomm: %d, len: %d", __func__,
        event, param->device_id, param->spp_chan->rfcomm_handle, param->rx_data_len);

    return 0;
}

static void spp_comm_send(uint8_t *buf, uint32_t len)
{
    int8_t try = 0;
    bt_status_t ret;

    while (try < 10) {
        if ((g_spp_device != NULL) && g_spp_connected) {
            ret = bta_spp_write(g_spp_device->rfcomm_handle, buf, len);

            if ((ret == BT_STS_SUCCESS) || (ret == BT_STS_PENDING)) {
                SPP_TRACE_DEBUG("[%s] Send data len: %d", __func__, len);
                return;
            }
        }

        try++;
        SPP_TRACE_DEBUG("[%s] Try: %d", __func__, try);
        osDelay(5);
    }

    TRACE(2, "[%s] WARNING: Can not send data. len: %d",__func__, len);
}

static void spp_comm_init(void)
{
    bt_status_t ret = BT_STS_SUCCESS;

    if (g_spp_inited) {
        TRACE(1, "[%s] WARNING: Already initialized", __func__);
        return;
    }
    g_spp_device = NULL;
    g_spp_connected = false;

    ret |= bta_spp_create_port(RFCOMM_CHANNEL_20, _sppSdpAttributes, ARRAY_SIZE(_sppSdpAttributes));
    ret |= bta_spp_set_callback(RFCOMM_CHANNEL_20, 1024, spp_comm_callback, spp_client_callback);
    ret |= bt_adapter_spp_listen(RFCOMM_CHANNEL_20, false, NULL);

    TRACE(0, "[%s] Create SPP ret: %d", __func__, ret);
    if ((ret == BT_STS_SUCCESS) || (ret == BT_STS_PENDING)) {
        g_spp_inited = true;
    }
}

static bool is_spp_trace_thread(void)
{
    return (osThreadGetId() == spp_trace_thread_tid);
}

static void spp_trace_thread(void const *argument)
{
    osEvent evt;
    uint32_t signals = 0;
    uint32_t send_len = 0;

    TRACE(0, "[%s] Start ...", __func__);
    while (1) {
        evt = osSignalWait(0x0, osWaitForever);
        signals = evt.value.signals;

        if (evt.status == osEventSignal) {
            if (signals & THREAD_SIGNAL_PUT_DATA) {
                while (kfifo_len(&g_trace_fifo) > 0) {
                    send_len = MIN(kfifo_len(&g_trace_fifo), SPP_PACKET_MAX_SIZE);

                    kfifo_get(&g_trace_fifo, g_send_cache_buf, send_len);
                    spp_comm_send(g_send_cache_buf, send_len);
                }
            } else {
                TRACE(2, "[%s] ERROR: signals = 0x%x", __func__, signals);
            }
        } else {
            TRACE(2, "[%s] ERROR: evt.status = %d", __func__, evt.status);
        }
    }
}

static void spp_trace_output_handler(const uint8_t *buf, uint32_t len)
{
    if (g_log_started == false) {
        return;
    }

    // SPP Trace will go through these threads. Must filter out the log in these threads.
    if (app_bt_is_besbt_thread() || is_spp_trace_thread()) {
        return;
    }

    if (kfifo_get_free_space(&g_trace_fifo) >= len) {
        if (g_lost_frame_cnt) {
            buf = (uint8_t *)"LogLost\n";
            len = strlen("LogLost\n");
            g_lost_frame_cnt = 0;
        }
        kfifo_put(&g_trace_fifo, (uint8_t *)buf, len);
        osSignalSet(spp_trace_thread_tid, THREAD_SIGNAL_PUT_DATA);
    } else {
        g_lost_frame_cnt++;
    }
}

/* ------------------------------ API ------------------------------ */
int32_t spp_trace_init(void)
{
    osThreadAttr_t _threadAttr;

    if (spp_trace_thread_tid != NULL) {
        TRACE(1, "[%s] spp_trace_thread_tid != NULL", __func__);
        return -1;
    }

    TRACE(1, "[%s] ...", __func__);

    g_lost_frame_cnt = 0;
    g_spp_inited = false;
    spp_comm_init();

    memset(&_threadAttr, 0, sizeof(osThreadAttr_t));
    _threadAttr.name = "spp_trace";
    _threadAttr.attr_bits = osThreadDetached;
    _threadAttr.stack_size = THREAD_STACK_SIZE;
    _threadAttr.priority = osPriorityHigh;
    spp_trace_thread_tid = osThreadNew((osThreadFunc_t)spp_trace_thread,
                                                    NULL, &_threadAttr);

    hal_trace_app_register(HAL_TRACE_APP_REG_ID_1, NULL, (HAL_TRACE_APP_OUTPUT_T)spp_trace_output_handler);

    return 0;
}
