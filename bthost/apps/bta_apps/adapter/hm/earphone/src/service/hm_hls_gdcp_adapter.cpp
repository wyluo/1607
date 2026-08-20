/*
 * Harman GATT Service Implementation - BES Platform Adapter
 * Implements BLE_RX_TX service according to HLS General Device Control Protocol v5.0.7
 *
 * This adapter translates platform-independent Harman definitions to BES SDK APIs.
 */

#ifdef BLE_HOST_SUPPORT

#include <stdint.h>
#include <stdbool.h>
#include <cstring>

#include "cmsis_os.h"

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_logger.h"

#include "bes_hm_adapt_if.h"

#include "bts_api.h"
#include "bta_gatt_api.h"
#include "bta_ble_api.h"


#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_GATT"

// TODO Log Macro

// #include "hm_pairing_lib.h"  // TODO: Enable when pairing module is ready

#ifndef HM_BLE_SUCCESS
#define HM_BLE_SUCCESS 0
#endif

#ifndef HM_BLE_ERROR_FAILED
#define HM_BLE_ERROR_FAILED 1
#endif

#ifndef HM_BLE_ERROR_INVALID_PARAM
#define HM_BLE_ERROR_INVALID_PARAM 2
#endif

/*
 * ============================================================================
 * BES Platform Internal Function Declarations
 * ============================================================================
 */

/*
 * ============================================================================
 * BES Platform Property Mapping
 * Maps Harman abstract properties to BES SDK specific flags
 * ============================================================================
 */
#define BES_MAP_PROPS(hm_props) \
    (((hm_props) & HM_CHAR_PROP_READ ? BT_GATT_PROP_RD_REQ : 0) | \
     ((hm_props) & HM_CHAR_PROP_WRITE ? BT_GATT_PROP_WR_REQ : 0) | \
     ((hm_props) & HM_CHAR_PROP_WRITE_NO_RSP ? BT_GATT_PROP_WR_CMD : 0) | \
     ((hm_props) & HM_CHAR_PROP_NOTIFY ? BT_GATT_PROP_NTF_PROP : 0) | \
     ((hm_props) & HM_CHAR_PROP_INDICATE ? BT_GATT_PROP_IND_PROP : 0))

/*
 * BES security permission mapping
 * Read:   BT_GATT_PERM_RD_ENC (0x08), BT_GATT_PERM_RD_MITM_AUTH (0x02)
 * Write:  BT_GATT_PERM_WR_ENC (0x80), BT_GATT_PERM_WR_MITM_AUTH (0x20)
 * Notify: Uses same as Read permissions in BES
 */
#define BES_MAP_RD_SEC(hm_sec) \
    ((hm_sec) == HM_SEC_NONE ? 0 : \
     (hm_sec) == HM_SEC_ENC ? BT_GATT_PERM_RD_ENC : \
     (hm_sec) == HM_SEC_AUTH ? (BT_GATT_PERM_RD_ENC | BT_GATT_PERM_RD_MITM_AUTH) : \
     (hm_sec) == HM_SEC_AUTHOR ? (BT_GATT_PERM_RD_ENC | BT_GATT_PERM_RD_AUTHOR) : \
     (BT_GATT_PERM_RD_ENC | BT_GATT_PERM_RD_MITM_AUTH))

#define BES_MAP_WR_SEC(hm_sec) \
    ((hm_sec) == HM_SEC_NONE ? 0 : \
     (hm_sec) == HM_SEC_ENC ? BT_GATT_PERM_WR_ENC : \
     (hm_sec) == HM_SEC_AUTH ? (BT_GATT_PERM_WR_ENC | BT_GATT_PERM_WR_MITM_AUTH) : \
     (hm_sec) == HM_SEC_AUTHOR ? (BT_GATT_PERM_WR_ENC | BT_GATT_PERM_WR_AUTHOR) : \
     (BT_GATT_PERM_WR_ENC | BT_GATT_PERM_WR_MITM_AUTH))

/* Characteristic value security (Read + Write) */
#define BES_MAP_VALUE_SEC(rd_sec, wr_sec) \
    (BES_MAP_RD_SEC(rd_sec) | BES_MAP_WR_SEC(wr_sec))

/* CCCD security (Write permission for the descriptor) */
#define BES_MAP_CCCD_SEC(ni_sec) \
    (BES_MAP_WR_SEC(ni_sec))

/* ========== GATT Service and Characteristics Declarations (BES Platform) ========== */

typedef enum hls_gdcp_attr_type
{
    HLS_GDCP_ATTR_TYPE_SERVICE = 0,
    HLS_GDCP_ATTR_TYPE_RX_CHARACTER,
    HLS_GDCP_ATTR_TYPE_RX_CCCD,
    HLS_GDCP_ATTR_TYPE_TX_CHARACTER,
    HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CHARACTER,
    HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CCCD,
    HLS_GDCP_ATTR_TYPE_RW_UPLINK_CHARACTER,
    HLS_GDCP_ATTR_TYPE_RW_UPLINK_CCCD,
    HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CHARACTER,
    HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CCCD,

    HLS_GDCP_ATTR_TYPE_MAX,
} hls_gdcp_attr_type_e;

static bt_attr_mem_t hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_MAX] = {{{0}}};

static bt_gatt_attr_t g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_MAX] = {{0}};

/* Registered callback for TX_CHAR write events */
static hm_adapt_gatt_write_cb_t g_tx_write_callback = NULL;

#define GATT_CHAR_WRITE_CB(connhdl, chara, data, len) \
    do { \
        if (g_tx_write_callback) { \
            g_tx_write_callback(connhdl, chara, data, len); \
        } else { \
            TRACE(0, "TX_CHAR write callback not registered"); \
        } \
    } while(0)

static uint16_t g_cccd_values[BLE_CONNECTION_MAX][HM_GATT_CHAR_MAX_NUM - 1];

#define ZERO_BASED_CONIDX(conidx)   (conidx & 0x0F)

/**
 * @brief GATT Server Callback - handles all GATT events
 * @return true to continue processing, false to stop
 */
static bool harman_gatt_server_callback(bt_gatt_svc_t *svc, bt_gatts_event_t event, bt_gatts_callback_param_t param)
{
    HM_LOG_I("Event: %d, conn_idx=%d", event, svc->con_idx);

    uint8_t con_lid = ZERO_BASED_CONIDX(svc->con_idx);
    uint16_t connhdl = bta_ble_get_conhdl_by_conidx(svc->con_idx);

    switch (event)
    {
        case BT_GATTS_EVENT_CONN_OPENED:
        {
            bt_gatts_conn_opened_t *opened = param.opened;

            HM_LOG_I("Conn opened: connhdl=0x%04x, con_idx=%d",
                    connhdl, opened->con_idx);

            break;
        }

        case BT_GATTS_EVENT_CONN_CLOSED:
        {
            bt_gatts_conn_closed_t *closed = param.closed;
            HM_LOG_I("GATT Conn closed: connhdl=0x%04x, reason=0x%02x",
                  connhdl, closed->error_code);

            // TODO: Enable when pairing module is ready
            // hm_pairing_cancel(closed->conn->connhdl);

            // Notify app layer about disconnection
            //hm_adapt_send_message(HM_LIB_MSG_APP_DISCONNECTED,
            //                   (uint32_t)closed->conn->connhdl,
            //                  closed->error_code, 0, 0);

            memset(&g_cccd_values[con_lid], 0, sizeof(uint16_t) * (HM_GATT_CHAR_MAX_NUM - 1));

            break;
        }

        case BT_GATTS_EVENT_CHAR_READ:
        {
            bt_gatts_char_read_t *read = param.char_read;
            HM_LOG_I("CHAR_READ: char=%p, offset=%d", read->char_attr, read->value_offset);
                        // Provide dummy data for testing
            static uint8_t dummy_data[20] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                             0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
                                             0x11, 0x12, 0x13, 0x14};

            // Determine which characteristic was read
            if (read->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RX_CHARACTER])
            {
                HM_LOG_I("RX_CHAR read - sending dummy data");
                bts_gatts_send_read_rsp(connhdl, read->token, 0, dummy_data, sizeof(dummy_data));
                return true;
            }
            else if (read->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CHARACTER])
            {
                HM_LOG_I("RW_AUXILIARY_CHAR read - sending dummy data");
                bts_gatts_send_read_rsp(connhdl, read->token, 0, dummy_data, sizeof(dummy_data));
                return true;
            }
            else if (read->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CHARACTER])
            {
                HM_LOG_I("RW_UPLINK_CHAR read - sending dummy data");
                bts_gatts_send_read_rsp(connhdl, read->token, 0, dummy_data, sizeof(dummy_data));
                return true;
            }
            else if (read->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CHARACTER])
            {
                HM_LOG_I("RW_DOWNLINK_CHAR read - sending dummy data");
                bts_gatts_send_read_rsp(connhdl, read->token, 0, dummy_data, sizeof(dummy_data));
                return true;
            }
            else
            {
                HM_LOG_I("Read Characteristic failed");
                return false;
            }
            break;
        }

        case BT_GATTS_EVENT_CHAR_WRITE:
        {
            bt_gatts_char_write_t *write = param.char_write;
            uint8_t status = BT_ATT_ERR_NO_ERROR;
            HM_LOG_I("CHAR_WRITE: offset=%d, len=%d", write->value_offset, write->value_len);

            // Determine which characteristic was written
            if (write->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_TX_CHARACTER])
            {
                HM_LOG_I("TX_CHAR write (App to Device)");
                // Call registered callback if available
                GATT_CHAR_WRITE_CB(connhdl, HM_GATT_CHAR_TX, write->value, write->value_len);
            }
            else if (write->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CHARACTER])
            {
                HM_LOG_I("RW_AUXILIARY_CHAR write");
                GATT_CHAR_WRITE_CB(connhdl, HM_GATT_CHAR_AUXILIARY, write->value, write->value_len);
            }
            else if (write->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CHARACTER])
            {
                HM_LOG_I("RW_UPLINK_CHAR write");
                GATT_CHAR_WRITE_CB(connhdl, HM_GATT_CHAR_UPLINK, write->value, write->value_len);
            }
            else if (write->char_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CHARACTER])
            {
                HM_LOG_I("RW_DOWNLINK_CHAR write");
                GATT_CHAR_WRITE_CB(connhdl, HM_GATT_CHAR_DOWNLINK, write->value, write->value_len);
            }
            else
            {
                HM_LOG_E("Write Characteristic failed");
                status = BT_ATT_ERR_WR_NOT_PERMITTED;
            }

            bta_gatts_send_write_rsp(connhdl, write->token, status);
            break;
        }

        case BT_GATTS_EVENT_DESC_WRITE:
        {
            hm_gatt_char_e chara = HM_GATT_CHAR_TX;
            bt_gatts_desc_write_t *write = param.desc_write;
            uint16_t cccd_value = write->value[0] | (write->value[1] << 8);

            HM_LOG_I("DESC_WRITE: len=%d, connhdl=0x%04x", write->value_len, connhdl);

            /* Check if CCCD was written (notification enable/disable) */
            if (write->value_len == 2)
            {

                if (write->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RX_CCCD])
                {
                    chara = HM_GATT_CHAR_RX;
                    g_cccd_values[con_lid][HM_GATT_CHAR_RX] = cccd_value;
                }
                else if (write->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CCCD])
                {
                    chara = HM_GATT_CHAR_AUXILIARY;
                    g_cccd_values[con_lid][HM_GATT_CHAR_AUXILIARY - 1] = cccd_value;
                }
                else if (write->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CCCD])
                {
                    chara = HM_GATT_CHAR_UPLINK;
                    g_cccd_values[con_lid][HM_GATT_CHAR_UPLINK - 1] = cccd_value;
                }
                else if (write->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CCCD])
                {
                    chara = HM_GATT_CHAR_DOWNLINK;
                    g_cccd_values[con_lid][HM_GATT_CHAR_DOWNLINK - 1] = cccd_value;
                }
            }

            if (chara != HM_GATT_CHAR_TX)
            {
                HM_ADAPT_SEND_MESSAGE_2(
                    HM_LIB_MSG_BLE_GATT_CCCD_CHANGED,
                    ((connhdl) | (cccd_value << 16)),
                    chara
                );
            }
            else
            {
                HM_LOG_E("Write characteristic failed");
            }

            break;
        }

        case BT_GATTS_EVENT_DESC_READ:
        {
            bt_gatts_desc_read_t *read = param.desc_read;
            uint16_t cccd_config = 0;
            uint8_t status = BT_ATT_ERR_NO_ERROR;

            /* Get current CCCD configuration from lib layer */
            if (read->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RX_CCCD])
            {
                cccd_config = g_cccd_values[con_lid][HM_GATT_CHAR_RX];
                HM_LOG_I("RX_CHAR CCCD read: connhdl=0x%04x, value=0x%04x", connhdl, cccd_config);
            }
            else if (read->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CCCD])
            {
                cccd_config = g_cccd_values[con_lid][HM_GATT_CHAR_AUXILIARY - 1];
                HM_LOG_I("RW_AUXILIARY_CHAR CCCD read: connhdl=0x%04x, value=0x%04x", connhdl, cccd_config);
            }
            else if (read->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CCCD])
            {
                cccd_config = g_cccd_values[con_lid][HM_GATT_CHAR_UPLINK - 1];
                HM_LOG_I("RW_UPLINK_CHAR CCCD read: connhdl=0x%04x, value=0x%04x", connhdl, cccd_config);
            }
            else if (read->desc_attr == (bt_gatt_attr_t *)&g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CCCD])
            {
                cccd_config = g_cccd_values[con_lid][HM_GATT_CHAR_DOWNLINK - 1];
                HM_LOG_I("RW_DOWNLINK_CHAR CCCD read: connhdl=0x%04x, value=0x%04x", connhdl, cccd_config);
            }
            else
            {
                status = BT_ATT_ERR_RD_NOT_PERMITTED;
                HM_LOG_I("CCCD read not allowed: connhdl=0x%04x", connhdl);
            }

            bta_gatts_send_read_rsp(connhdl, read->token, status, (uint8_t *)&cccd_config, sizeof(uint16_t));
            return true;
        }

        case BT_GATTS_EVENT_MTU_CHANGED:
            HM_LOG_I("MTU changed: %d", param.mtu_changed->mtu);
            break;

        case BT_GATTS_EVENT_NTF_TX_DONE:
            HM_LOG_I("Notification sent successfully");
            break;

        default:
            break;
    }

    return true;  // Continue processing
}

static const bt_gatt_attr_t *hls_gdcp_build_attr_list(uint8_t *p_attr_size)
{
    bt_attr_info_t attr_info = {0};

    // Below are (3) 128 bits len attributes
    attr_info.is_128_bits_attr_uuid = true;

    /* Primary Service - using Harman UUID from lib layer */
    attr_info.attr_uuid = HM_SERVICE_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_SERVICE] =
        bta_gatts_build_attr(BT_ATTR_TYPE_PRI_SERVICE, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_SERVICE]);

    /* RX Characteristic - Read/Notify (Device to App) */
    attr_info.attr_prop = BES_MAP_PROPS(HM_RX_CHAR_PROPERTIES);
    attr_info.attr_perm = BES_MAP_VALUE_SEC(HM_RX_CHAR_RD_SECURITY, HM_RX_CHAR_WR_SECURITY);
    attr_info.attr_uuid = HM_RX_CHAR_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RX_CHARACTER] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RX_CHARACTER]);

    /* TX Characteristic - Write (App to Device) */
    attr_info.attr_prop = BES_MAP_PROPS(HM_TX_CHAR_PROPERTIES);
    attr_info.attr_perm = BES_MAP_VALUE_SEC(HM_TX_CHAR_RD_SECURITY, HM_TX_CHAR_WR_SECURITY);
    attr_info.attr_uuid = HM_TX_CHAR_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_TX_CHARACTER] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_TX_CHARACTER]);

    /* RW AUXILIARY Characteristic - Read/Write/Notify (Auxiliary channel) */
    attr_info.attr_prop = BES_MAP_PROPS(HM_RW_AUXILIARY_CHAR_PROPERTIES);
    attr_info.attr_perm = BES_MAP_VALUE_SEC(HM_RW_AUXILIARY_CHAR_RD_SECURITY, HM_RW_AUXILIARY_CHAR_WR_SECURITY);
    attr_info.attr_uuid = HM_RW_AUXILIARY_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CHARACTER] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CHARACTER]);

    /* RW Uplink Characteristic (Read/Write/Notify) */
    attr_info.attr_prop = BES_MAP_PROPS(HM_RW_UPLINK_CHAR_PROPERTIES);
    attr_info.attr_perm = BES_MAP_VALUE_SEC(HM_RW_UPLINK_CHAR_RD_SECURITY, HM_RW_UPLINK_CHAR_WR_SECURITY);
    attr_info.attr_uuid = HM_RW_UPLINK_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CHARACTER] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CHARACTER]);

    /* RW Downlink Data Characteristic - Read/Write/Notify */
    attr_info.attr_prop = BES_MAP_PROPS(HM_RW_DOWNLINK_CHAR_PROPERTIES);
    attr_info.attr_perm = BES_MAP_VALUE_SEC(HM_RW_DOWNLINK_CHAR_RD_SECURITY, HM_RW_DOWNLINK_CHAR_WR_SECURITY);
    attr_info.attr_uuid = HM_RW_DOWNLINK_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CHARACTER] =
        bta_gatts_build_attr(BT_ATTR_TYPE_CHARACTER, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CHARACTER]);

    // Below are (4) 16 bits len attributes
    attr_info.is_128_bits_attr_uuid = false;

    /* RX CCCD - Read/Write (Device to App) */
    attr_info.attr_prop = BES_MAP_PROPS(HM_CHAR_PROP_READ | HM_CHAR_PROP_WRITE);
    attr_info.attr_perm = BES_MAP_CCCD_SEC(HM_RX_CHAR_NI_SECURITY);
    attr_info.attr_uuid = HM_CCCD_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RX_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RX_CCCD]);

    /* RW AUXILIARY CCCD - Read/Write (Auxiliary channel) */
    attr_info.attr_prop = BES_MAP_PROPS(HM_CHAR_PROP_READ | HM_CHAR_PROP_WRITE);
    attr_info.attr_perm = BES_MAP_CCCD_SEC(HM_RW_AUXILIARY_CHAR_NI_SECURITY);
    attr_info.attr_uuid = HM_CCCD_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CCCD]);

    /* RW Uplink CCCD (Read/Write) */
    attr_info.attr_prop = BES_MAP_PROPS(HM_CHAR_PROP_READ | HM_CHAR_PROP_WRITE);
    attr_info.attr_perm = BES_MAP_CCCD_SEC(HM_RW_UPLINK_CHAR_NI_SECURITY);
    attr_info.attr_uuid = HM_CCCD_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CCCD]);

    /* RW Downlink Data CCCD - Read/Write */
    attr_info.attr_prop = BES_MAP_PROPS(HM_CHAR_PROP_READ | HM_CHAR_PROP_WRITE);
    attr_info.attr_perm = BES_MAP_CCCD_SEC(HM_RW_DOWNLINK_CHAR_NI_SECURITY);
    attr_info.attr_uuid = HM_CCCD_UUID_ARRAY;
    g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CCCD] =
        bta_gatts_build_attr(BT_ATTR_TYPE_DESCRIPTOR, &attr_info, &hls_gdcp_attr_mem[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CCCD]);

    *p_attr_size = HLS_GDCP_ATTR_TYPE_MAX;

    return g_hls_gdcp_attr_list;
}

/* ========== Adapter Interface Implementation (called by lib layer) ========== */

uint8_t hm_adapt_ble_app_register_service(void)
{
    static bool is_initialized = false;

    const bt_gatt_attr_t *p_attr_list = NULL;
    uint8_t attr_list_len = 0;

    HM_LOG_I("Registering GATT service via adapter...");

    if (is_initialized == true)
    {
        HM_LOG_E("Already registered, failed to register.");
        return HM_BLE_ERROR_FAILED;
    }

    p_attr_list = hls_gdcp_build_attr_list(&attr_list_len);

    int status = bta_gatts_register_service(
        p_attr_list,
        attr_list_len,
        harman_gatt_server_callback,
        NULL
    );

    if (!status)
    {
        HM_LOG_I("BLE_RX_TX service registered successfully");
        HM_LOG_I("Service contains %d attributes 0x%p", HLS_GDCP_ATTR_TYPE_MAX, p_attr_list);
        return HM_BLE_SUCCESS;
    }
    else
    {
        HM_LOG_E(" Failed to register service, status=0x%02x", status);
        return HM_BLE_ERROR_FAILED;
    }
}

uint8_t hm_adapt_gatt_send_rx_notification(uint16_t connhdl, const uint8_t *data, uint16_t len)
{
    if (!data || len == 0)
    {
        HM_LOG_E(" Invalid notification data");
        return HM_BLE_ERROR_INVALID_PARAM;
    }

    HM_LOG_I("Sending notification via RX_CHAR: connhdl=0x%04x, len=%d", connhdl, len);

    /* Prepare notification structure */
    bt_gatt_char_notify_t notify = {
        .service = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_SERVICE].attr_data,
        .character = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RX_CHARACTER].attr_data,
        .service_inst_id = 0,
        .char_instance_id = 0,
        .dummy = NULL
    };

    /* Send notification via RX characteristic */
    uint8_t status = bta_gatts_send_character_value(
        connhdl,
        true,
        &notify,
        data,
        len
    );

    if (status)
    {
        HM_LOG_E(" Failed to send notification, status=0x%02x", status);
        return HM_BLE_ERROR_FAILED;
    }

    return HM_BLE_SUCCESS;
}

uint8_t hm_adapt_gatt_send_auxiliary_notification(uint16_t connhdl, const uint8_t *data, uint16_t len)
{
    if (!data || len == 0)
    {
        HM_LOG_E(" Invalid auxiliary notification data");
        return HM_BLE_ERROR_INVALID_PARAM;
    }

    HM_LOG_I("Sending notification via RW_AUXILIARY_CHAR: connhdl=0x%04x, len=%d", connhdl, len);

    /* Prepare notification structure */
    bt_gatt_char_notify_t notify = {
        .service = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_SERVICE].attr_data,
        .character = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_AUXILIARY_CHARACTER].attr_data,
        .service_inst_id = 0,
        .char_instance_id = 0,
        .dummy = NULL
    };

    /* Send notification via RW_AUXILIARY characteristic */
    int status = bta_gatts_send_character_value(
        connhdl,
        true,
        &notify,
        data,
        len
    );

    if (status)
    {
        HM_LOG_E(" Failed to send auxiliary notification, status=0x%02x", status);
        return HM_BLE_ERROR_FAILED;
    }

    return HM_BLE_SUCCESS;
}

uint8_t hm_adapt_gatt_send_uplink_notification(uint16_t connhdl, const uint8_t *data, uint16_t len)
{
    if (!data || len == 0)
    {
        HM_LOG_E(" Invalid uplink notification data");
        return HM_BLE_ERROR_INVALID_PARAM;
    }

    HM_LOG_I("Sending notification via RW_UPLINK_CHAR: connhdl=0x%04x, len=%d", connhdl, len);

    /* Prepare notification structure */
    bt_gatt_char_notify_t notify = {
        .service = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_SERVICE].attr_data,
        .character = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_UPLINK_CHARACTER].attr_data,
        .service_inst_id = 0,
        .char_instance_id = 0,
        .dummy = NULL
    };

    /* Send notification via RW_UPLINK characteristic */
    int status = bta_gatts_send_character_value(
        connhdl,
        true,
        &notify,
        data,
        len
    );

    if (status)
    {
        HM_LOG_E(" Failed to send uplink notification, status=0x%02x", status);
        return HM_BLE_ERROR_FAILED;
    }

    return HM_BLE_SUCCESS;
}

uint8_t hm_adapt_gatt_send_downlink_notification(uint16_t connhdl, const uint8_t *data, uint16_t len)
{
    if (!data || len == 0)
    {
        HM_LOG_E(" Invalid downlink notification data");
        return HM_BLE_ERROR_INVALID_PARAM;
    }

    HM_LOG_I("Sending notification via RW_DOWNLINK_CHAR: connhdl=0x%04x, len=%d", connhdl, len);

    /* Prepare notification structure */
    bt_gatt_char_notify_t notify = {
        .service = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_SERVICE].attr_data,
        .character = g_hls_gdcp_attr_list[HLS_GDCP_ATTR_TYPE_RW_DOWNLINK_CHARACTER].attr_data,
        .service_inst_id = 0,
        .char_instance_id = 0,
        .dummy = NULL
    };

    /* Send notification via RW_DOWNLINK characteristic */
    int status = bta_gatts_send_character_value(
        connhdl,
        true,
        &notify,
        data,
        len
    );

    if (status)
    {
        HM_LOG_E(" Failed to send downlink notification, status=0x%02x", status);
        return HM_BLE_ERROR_FAILED;
    }

    return HM_BLE_SUCCESS;
}

uint8_t hm_adapt_gatt_send_write_rsp(uint16_t connhdl, uint32_t token, uint8_t status)
{
    HM_LOG_I("Sending async write response: connhdl=0x%04x, token=%u, status=%d",
          connhdl, token, status);

    return (bta_gatts_send_write_rsp(connhdl, token, status) == 0) ? HM_BLE_SUCCESS : HM_BLE_ERROR_FAILED;
}

uint8_t hm_adapt_gatt_send_notification(uint8_t conhdl, hm_gatt_char_e chara, const uint8_t *data, uint16_t len)
{
    uint8_t status = 0xFF;

    switch (chara)
    {
    case HM_GATT_CHAR_RX:
    {
        status = hm_adapt_gatt_send_rx_notification(conhdl, data, len);
    }
    break;
    case HM_GATT_CHAR_AUXILIARY:
    {
        status = hm_adapt_gatt_send_auxiliary_notification(conhdl, data, len);
    }
    break;
    case HM_GATT_CHAR_UPLINK:
    {
        status = hm_adapt_gatt_send_uplink_notification(conhdl, data, len);
    }
    break;
    case HM_GATT_CHAR_DOWNLINK:
    {
        status = hm_adapt_gatt_send_downlink_notification(conhdl, data, len);
    }
    break;
    case HM_GATT_CHAR_TX:
    default:
    {
        HM_LOG_E("Cannnot send notification for Char %d", chara);
    }
    break;
    }

    return status;
}

void hm_adapt_gatt_register_tx_write_cb(hm_adapt_gatt_write_cb_t callback)
{
    g_tx_write_callback = callback;
    HM_LOG_D("TX_CHAR write callback registered: %p", callback);
}

#endif
