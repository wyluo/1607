#ifdef __IAG_BLE_INCLUDE__
#include "cmsis_os.h"
#include "cmsis.h"
#include "ota_ble_adapter.h"
#include "cqueue.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#if defined(BES_OTA) && !defined(OTA_OVER_TOTA_ENABLED)
#include "app_ble.h"
#endif
#include "app_bt_func.h"
#include "ota_control.h"
#include "ota_bes.h"

#ifdef CFG_APP_OTAC
#include "app_ble_mota.h"
#include "ota_app.h"
#endif

extern bool btif_is_gatt_over_br_edr_enabled(void);
extern bool btif_btgatt_is_connected_by_conidx(uint8_t conidx);

#if defined(BES_OTA)
#define OTA_BLE_RX_EVENT_MAX_MAILBOX    16
#define OTA_BLE_RX_BUF_SIZE             (2048)

static uint8_t ota_ble_rx_buf[OTA_BLE_RX_BUF_SIZE];
static CQueue ota_ble_rx_cqueue;

#define VOICEPATH_COMMON_OTA_BUFF_SIZE 4096

/// health thermometer application environment structure
struct ota_ble_env_info
{
    uint8_t connectionIndex;
    uint8_t isNotificationEnabled;
    uint16_t connhdl;
    uint16_t mtu;
};

/// Health Thermomter Application environment
struct ota_ble_env_info ota_ble_env = {0};

#ifdef CFG_APP_OTAC
POSSIBLY_UNUSED static struct ota_ble_env_info mota_ble_env = {0};
POSSIBLY_UNUSED static bool ota_ble_local_claimed = false;
#endif

uint8_t* ota_voicepath_get_common_ota_databuf(void)
{
    static uint8_t voicepath_common_ota_buf[VOICEPATH_COMMON_OTA_BUFF_SIZE];
    return voicepath_common_ota_buf;
}

#ifdef BES_OTA
extern void ota_control_handle_received_data(uint8_t *otaBuf, bool isViaBle,uint16_t dataLenth);
#endif

#ifdef BLE_TOTA_ENABLED
extern uint8_t tota_ble_get_conidx(void);
extern void app_tota_handle_received_data(uint8_t* buffer, uint16_t maxBytes);
#endif

static osThreadId app_ble_rx_thread = NULL;
static bool ble_rx_thread_init_done = false;

extern void gsound_send_control_rx_cfm(uint8_t conidx);
extern void app_ota_send_rx_cfm(uint16_t connhdl);
#if !defined(OTA_OVER_TOTA_ENABLED)
extern bool app_ota_send_notification(uint16_t connhdl, uint8_t *data, uint32_t len);
#endif

static void ota_ble_rx_handler_thread(const void *arg);
osThreadDef(ota_ble_rx_handler_thread, osPriorityNormal, 1, 1024*3, "ota_ble_rx");

osMailQDef (ota_ble_rx_event_mailbox, OTA_BLE_RX_EVENT_MAX_MAILBOX, BLE_RX_EVENT_T);
static osMailQId ota_ble_rx_event_mailbox_id = NULL;

static int32_t ota_ble_rx_event_mailbox_init(void)
{
    ota_ble_rx_event_mailbox_id = osMailCreate(osMailQ(ota_ble_rx_event_mailbox), NULL);
    if (ota_ble_rx_event_mailbox_id == NULL) {
        TRACE(0, "Failed to Create ota_ble_rx_event_mailbox");
        return -1;
    }
    return 0;
}

static void ota_ble_update_init_state(bool state)
{
    ble_rx_thread_init_done = state;
}

static bool ota_ble_get_init_state(void)
{
    return ble_rx_thread_init_done;
}

static void ota_ble_rx_mailbox_free(BLE_RX_EVENT_T* rx_event)
{
    osStatus status;

    status = osMailFree(ota_ble_rx_event_mailbox_id, rx_event);
    ASSERT(osOK == status, "Free ble rx event mailbox failed!");
}
#if !defined(OTA_OVER_TOTA_ENABLED)
POSSIBLY_UNUSED static void ota_ble_send_notification(uint8_t *data, uint32_t data_len)
{
    if (ota_ble_env.connhdl == INVALID_CONNHDL) {
        return;
    }
    app_ota_send_notification(ota_ble_env.connhdl, data, data_len);
}

#ifdef CFG_APP_OTAC
POSSIBLY_UNUSED static bool mota_ble_send_notification(const uint8_t *data, uint16_t data_len)
{
    if (mota_ble_env.connectionIndex != INVALID_CONNECTION_INDEX &&
        mota_ble_env.isNotificationEnabled) {
        return app_mota_send_notification(mota_ble_env.connhdl,
                                          (uint8_t *)data, data_len);
    }
    return false;
}

static void mota_ble_event_callback(app_mota_event_param_t *param)
{
    switch (param->event_type) {
    case APP_MOTA_CCC_CHANGED:
        TRACE(2, "%s ccc=%d conidx=%d", __func__, param->param.ntf_en,
              param->conidx);
        mota_ble_env.isNotificationEnabled = param->param.ntf_en > 0;
        if (mota_ble_env.isNotificationEnabled) {
            mota_ble_env.connectionIndex = param->conidx;
            mota_ble_env.connhdl = param->connhdl;
            bes_ble_gap_conn_update_param(param->conidx, 10, 15, 20000, 0);
        } else {
            ota_app_clear_relay_source(mota_ble_send_notification);
        }
        break;
    case APP_MOTA_DIS_CONN_EVENT:
        if (param->conidx == mota_ble_env.connectionIndex) {
            ota_app_clear_relay_source(mota_ble_send_notification);
            mota_ble_env.connectionIndex = INVALID_CONNECTION_INDEX;
            mota_ble_env.isNotificationEnabled = false;
            mota_ble_env.mtu = 0;
        }
        break;
    case APP_MOTA_RECEIVE_DATA:
        if (param->conidx != mota_ble_env.connectionIndex ||
            !mota_ble_env.isNotificationEnabled) {
            TRACE(1, "%s MOTA link is not available", __func__);
            break;
        }
        if (!ota_app_is_relay_source(mota_ble_send_notification)) {
            if (!ota_app_set_relay_source(mota_ble_send_notification)) {
                TRACE(1, "%s OTA relay target/source is busy", __func__);
                break;
            }
        }
        ota_ble_push_rx_data(BLE_RX_DATA_MOTA_RELAY, param->conidx,
                             param->param.receive_data.data,
                             param->param.receive_data.data_len);
        break;
    case APP_MOTA_MTU_UPDATE:
        mota_ble_env.mtu = param->param.mtu;
        break;
    case APP_MOTA_SEND_DONE:
    default:
        break;
    }
}
#endif /* CFG_APP_OTAC */

void ota_ble_update_conn_param_mode(uint8_t conidx, bool enable)
{
    if (conidx == INVALID_CONNECTION_INDEX || conidx != ota_ble_env.connectionIndex ||
        (enable && !ota_ble_env.isNotificationEnabled)) {
        return;
    }

    const uint8_t ble_conidx = gap_zero_based_conidx(conidx);
    if (ble_conidx < BLE_CONNECTION_MAX) {
        const uint16_t connhdl = app_ble_get_conhdl_from_conidx(ble_conidx);
        if (connhdl != GAP_INVALID_CONN_HANDLE && connhdl == ota_ble_env.connhdl) {
            app_ble_update_conn_param_mode_of_specific_connection(ble_conidx, BLE_CONN_PARAM_MODE_OTA, enable);
        }
    }
}

static void ota_ble_event_callback(bes_ble_ota_event_param_t  *param)
{
    switch (param->event_type){
    case BES_BLE_OTA_CCC_CHANGED:
        TRACE(1,"ota data ccc changed to %d", param->param.ntf_en);
        if (param->param.ntf_en > 0)
        {
#ifdef CFG_APP_OTAC
            bool same_local_session = ota_ble_local_claimed &&
                ota_ble_env.connectionIndex == param->conidx;
            if (!same_local_session && !ota_app_try_claim_local_ota()) {
                TRACE(1, "%s OTA relay/local session is active", __func__);
                break;
            }
            ota_ble_local_claimed = true;
#endif
            TRACE(2, "%s %d", __func__, param->conidx);
            if (ota_ble_env.isNotificationEnabled && ota_ble_env.connectionIndex != param->conidx) {
                ota_ble_update_conn_param_mode(ota_ble_env.connectionIndex, false);
            }
            ota_ble_env.isNotificationEnabled = true;
            ota_ble_env.connectionIndex = param->conidx;
            ota_ble_env.connhdl = param->connhdl;
            app_ota_connected(APP_OTA_CONNECTED);
            ota_control_set_datapath_type(DATA_PATH_BLE);
            ota_control_register_transmitter(ota_ble_send_notification);

            if (ota_ble_env.mtu)
            {
                ota_control_update_MTU(ota_ble_env.mtu);
            }
        }
        else if (ota_ble_env.connectionIndex == param->conidx)
        {
            ota_ble_env.isNotificationEnabled = false;
            ota_ble_update_conn_param_mode(param->conidx, false);
#ifdef CFG_APP_OTAC
            if (ota_ble_local_claimed) {
                ota_ble_local_claimed = false;
                ota_ble_env.connectionIndex = INVALID_CONNECTION_INDEX;
                ota_ble_env.mtu = 0;
                app_ota_disconnected(APP_OTA_DISCONNECTED, APP_OTA_LINK_TYPE_BLE);
                ota_app_release_local_ota();
            }
#endif
        }
        break;
    case BES_BLE_OTA_DISCONN:
        if (param->conidx == ota_ble_env.connectionIndex)
        {
            ota_ble_env.connectionIndex = INVALID_CONNECTION_INDEX;
            ota_ble_env.isNotificationEnabled = false;
            ota_ble_env.mtu = 0;
            app_ota_disconnected(APP_OTA_DISCONNECTED, APP_OTA_LINK_TYPE_BLE);
#ifdef CFG_APP_OTAC
            if (ota_ble_local_claimed) {
                ota_ble_local_claimed = false;
                ota_app_release_local_ota();
            }
#endif
        }
        break;
    case BES_BLE_OTA_RECEVICE_DATA:
        TRACE(2, "%s", __func__);
        if (
#ifdef CFG_APP_OTAC
            !ota_ble_local_claimed ||
#endif
            !ota_ble_env.isNotificationEnabled ||
            param->conidx != ota_ble_env.connectionIndex) {
            TRACE(1, "%s drop data from inactive local OTA link", __func__);
            break;
        }
        ota_ble_push_rx_data(BLE_RX_DATA_SELF_OTA, param->conidx,
                             param->param.receive_data.data, param->param.receive_data.data_len);
        break;
    case BES_BLE_OTA_MTU_UPDATE:
        if (param->conidx == ota_ble_env.connectionIndex)
        {
            ota_control_update_MTU(param->param.mtu);
        }
        else
        {
            ota_ble_env.mtu = param->param.mtu;
        }
        break;
    case BES_BLE_OTA_SEND_DONE:
        break;
    default:
        break;
    }
}

uint8_t ota_ble_get_conidx(void)
{
    TRACE(2, "%s %d", __func__, ota_ble_env.connectionIndex);
    return ota_ble_env.connectionIndex;
}
#endif

void ota_ble_adapter_init(void)
{
    if (!ota_ble_get_init_state())
    {
        InitCQueue(&ota_ble_rx_cqueue, OTA_BLE_RX_BUF_SIZE, ( CQItemType * )ota_ble_rx_buf);
        ota_ble_rx_event_mailbox_init();

        app_ble_rx_thread = osThreadCreate(osThread(ota_ble_rx_handler_thread), NULL);
        ota_ble_update_init_state(true);

#if !defined(OTA_OVER_TOTA_ENABLED)
        // Reset the environment
        ota_ble_env.connectionIndex =  INVALID_CONNECTION_INDEX;
        ota_ble_env.isNotificationEnabled = false;
        ota_ble_env.mtu = 0;
#ifdef XZX_CODE
        // The 1607_16 prebuilt lib has no bes_ble_ota_*(), which only forward to app_ota_*().
        // app_ota_event_param_t has the same layout and event values as bes_ble_ota_event_param_t.
        app_ota_event_reg((app_ota_event_callback)ota_ble_event_callback);
#else
        bes_ble_ota_event_reg(ota_ble_event_callback);
#endif
#ifdef CFG_APP_OTAC
        mota_ble_env.connectionIndex = INVALID_CONNECTION_INDEX;
        mota_ble_env.isNotificationEnabled = false;
        mota_ble_env.mtu = 0;
        ota_ble_local_claimed = false;
        app_mota_event_reg(mota_ble_event_callback);
#endif
#endif
    }
    else
    {
        TRACE(0, "rx already initialized");
    }
}

void ota_ble_push_rx_data(uint8_t flag, uint8_t conidx, uint8_t* ptr, uint16_t len)
{
#if defined(CFG_APP_OTAC) && !defined(OTA_OVER_TOTA_ENABLED)
    BLE_RX_EVENT_T* event =
        (BLE_RX_EVENT_T*)osMailAlloc(ota_ble_rx_event_mailbox_id, 0);
    if (event == NULL) {
        if (flag == BLE_RX_DATA_MOTA_RELAY) {
            TRACE(1, "%s drop MOTA packet: event mailbox full len=%d",
                  __func__, len);
            return;
        }
        ASSERT(0, "event is null");
    }

    uint32_t lock = int_lock();
    int32_t ret = EnCQueue(&ota_ble_rx_cqueue, ptr, len);
    int_unlock(lock);
    if (ret != CQ_OK) {
        osMailFree(ota_ble_rx_event_mailbox_id, event);
        if (flag == BLE_RX_DATA_MOTA_RELAY) {
            TRACE(2, "%s drop MOTA packet: rx buffer full available=%d len=%d",
                  __func__, AvailableOfCQueue(&ota_ble_rx_cqueue), len);
            return;
        }
        ASSERT(0, "BLE rx buffer overflow! %d,%d",
               AvailableOfCQueue(&ota_ble_rx_cqueue), len);
    }

    event->flag = flag;
    event->conidx = conidx;
    event->ptr = ptr;
    event->len = len;
    osStatus status = osMailPut(ota_ble_rx_event_mailbox_id, event);
    ASSERT(status == osOK, "put ble rx event failed %d", status);
#else
    uint32_t lock = int_lock();
    int32_t ret = EnCQueue(&ota_ble_rx_cqueue, ptr, len);
    int_unlock(lock);
    ASSERT(CQ_OK == ret, "BLE rx buffer overflow! %d,%d",AvailableOfCQueue(&ota_ble_rx_cqueue),len);

    BLE_RX_EVENT_T* event = (BLE_RX_EVENT_T*)osMailAlloc(ota_ble_rx_event_mailbox_id, 0);
    ASSERT(event, "event is null");
    event->flag = flag;
    event->conidx = conidx;
    event->ptr = ptr;
    event->len = len;
    osMailPut(ota_ble_rx_event_mailbox_id, event);
#endif
}

static int32_t ota_ble_rx_mailbox_get(BLE_RX_EVENT_T** rx_event)
{
    osEvent evt;
    evt = osMailGet(ota_ble_rx_event_mailbox_id, osWaitForever);
    if (evt.status == osEventMail) {
        *rx_event = (BLE_RX_EVENT_T *)evt.value.p;
        TRACE(0, "flag %d ptr %p len %d", (*rx_event)->flag,
            (*rx_event)->ptr, (*rx_event)->len);
        return 0;
    }
    return -1;
}

static void ota_ble_rx_handler_thread(void const *argument)
{
    while (true)
    {
        BLE_RX_EVENT_T* rx_event = NULL;
        if (!ota_ble_rx_mailbox_get(&rx_event))
        {
            uint8_t tmpData[L2CAP_CFG_MTU];
            if (rx_event->len > L2CAP_CFG_MTU) {
                ASSERT(0, "%s, len:%d err", __func__, rx_event->len);
            }

            uint32_t lock = int_lock();
            DeCQueue(&ota_ble_rx_cqueue, tmpData, rx_event->len);
            int_unlock(lock);
            switch (rx_event->flag)
            {
                #if defined(BES_OTA) && !defined(OTA_OVER_TOTA_ENABLED)
                case BLE_RX_DATA_SELF_OTA:
                    if (!ota_ble_env.isNotificationEnabled ||
                        rx_event->conidx != ota_ble_env.connectionIndex) {
                        break;
                    }
                    #if defined(IBRT)
                    #ifdef IBRT_OTA
                    #if defined(__GATT_OVER_BR_EDR__)
                    if (btif_is_gatt_over_br_edr_enabled() && app_btgatt_is_connected_by_conidx(ota_ble_env.connectionIndex))
                    {
                        ota_control_handle_received_data(tmpData, false, rx_event->len);
                    }
                    else
                    #endif
                    {
                        ota_control_handle_local_ble_received_data(tmpData, rx_event->len, rx_event->conidx);
                    }

                    // TODO: freddie comment: should not send confirm here
#ifdef XZX_CODE
                    app_ota_send_rx_cfm(ota_ble_env.connhdl);
#else
                    bes_ble_ota_send_rx_cfm(rx_event->conidx);
#endif
                    #endif
                    #else
                        ota_control_handle_local_ble_received_data(tmpData, rx_event->len, rx_event->conidx);
                    #endif
                    break;
#ifdef CFG_APP_OTAC
                case BLE_RX_DATA_MOTA_RELAY:
                    if (ota_app_is_relay_source(mota_ble_send_notification)) {
                        if (!ota_app_relay_packet(mota_ble_send_notification,
                                                  tmpData, rx_event->len)) {
                            TRACE(1, "%s MOTA relay failed len=%d",
                                  __func__, rx_event->len);
                            ota_app_clear_relay_source(mota_ble_send_notification);
                        }
                    } else {
                        TRACE(1, "%s drop inactive MOTA relay data len=%d",
                              __func__, rx_event->len);
                    }
                    break;
#endif
                #endif
                #ifdef BLE_TOTA_ENABLED
                case BLE_RX_DATA_SELF_TOTA:
                #if !defined(TOTA_v2) // enabled when TOTA v2 BLE is ready
                    app_tota_handle_received_data(tmpData, rx_event->len);
                #endif
                    break;
                #if defined(TOTA_v2)
                case BLE_RX_DATA_SELF_TOTA_OTA:
                    #if defined(IBRT)
                    #ifdef IBRT_OTA
                    #if defined(__GATT_OVER_BR_EDR__)
                    if (btif_is_gatt_over_br_edr_enabled() && app_btgatt_is_connected_by_conidx(tota_ble_get_conidx()))
                    {
                        ota_control_handle_received_data(tmpData, false, rx_event->len);
                    }
                    else
                    #endif
                    {
                        ota_control_handle_received_data(tmpData, true, rx_event->len);
                    }
                    #endif
                    #else
                        ota_control_handle_received_data(tmpData, true, rx_event->len);
                    #endif
                #endif
                #endif

                default:
                    break;
            }
            ota_ble_rx_mailbox_free(rx_event);
        }
    }
}
#endif //__IAG_BLE_INCLUDE__
#endif //BES_OTA
