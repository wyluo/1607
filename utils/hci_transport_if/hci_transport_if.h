/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __UTILS_HCI_TRANSPORT_IF_H__
#define __UTILS_HCI_TRANSPORT_IF_H__

/**
 ****************************************************************************************
 * @file hci_transport_if.h
 * @brief Common Transport Interface for the HCI module.
 *
 * The HCI Transport is the common physical layer abstraction used to transmit HCI data
 * between upper layer stacks (BT/SLE/ANT/15.4) and baseband controllers.
 * Upper layers MUST ONLY use the generic APIs defined in this header.
 ****************************************************************************************
 */

#include <stdint.h>
#include <stdbool.h>

#if defined(__cplusplus)
extern "C" {
#endif

/*
 * MACROS & DEFINES
 ****************************************************************************************
 */
#define HCI_TX_TIMEOUT                      (5000)

#ifndef HCI_MAX_DATA_LEN
#define HCI_MAX_DATA_LEN                    (1024)
#endif

#ifndef HCI_BTC_TRACE_HEADER
#define HCI_BTC_TRACE_HEADER                (0x5)
#endif

/* HCI Packet Header Definitions */
#define HCI_ACL_HDR_DATA_LEN_LEN            (2)
#define HCI_ACL_HDR_HDL_FLAGS_LEN           (2)
#define HCI_ACL_HDR_LEN                     (HCI_ACL_HDR_HDL_FLAGS_LEN + HCI_ACL_HDR_DATA_LEN_LEN)

#define HCI_SYNC_HDR_HDL_FLAGS_LEN          (2)
#define HCI_SYNC_HDR_DATA_LEN_LEN           (1)
#define HCI_SYNC_HDR_LEN                    (HCI_SYNC_HDR_HDL_FLAGS_LEN + HCI_SYNC_HDR_DATA_LEN_LEN)

#define HCI_ISO_HDR_HDL_FLAGS_LEN           (2)
#define HCI_ISO_HDR_ISO_DATA_LOAD_LEN_LEN   (2)
#define HCI_ISO_HDR_LEN                     (HCI_ISO_HDR_HDL_FLAGS_LEN + HCI_ISO_HDR_ISO_DATA_LOAD_LEN_LEN)

#define HCI_CMD_OPCODE_LEN                  (0x02)
#define HCI_EVT_CODE_LEN                    (0x01)
#define HCI_CMDEVT_PARLEN_LEN               (0x01)
#define HCI_CMD_HDR_LEN                     (HCI_CMD_OPCODE_LEN + HCI_CMDEVT_PARLEN_LEN)
#define HCI_EVT_HDR_LEN                     (HCI_EVT_CODE_LEN + HCI_CMDEVT_PARLEN_LEN)

#define HCI_DBGEVT_EXTLEN_LEN               (0x02)
#define HCI_DBG_EVT_EXT_LEN_HDR_LEN         (HCI_EVT_CODE_LEN + HCI_DBGEVT_EXTLEN_LEN)

#define HCI_CMD_PATCH_HDR_LEN               (0x04)

#ifdef ANT_SUPPORT
#define HCI_ANT_HDR_LEN                     (0x02)
#define HCI_ANT_EVT_CODE_LEN                (0x01)
#define HCI_ANT_EVT_EXT_LEN                 (0x3)
#endif

#ifdef SERVICE_OPENTHREAD_ENABLE
#define HCI_OPENTHREAD_HDR_LEN              (0x02)
#endif

/* Vendor Specific Offsets */
#define HCI_VENDOR_EXT_LEN_EVENT            (0xFE)
#define HCI_VENDOR_EVENT                    (0xFF)
#define HCI_SUB_EVENT_OFFSET                (0x1)
#define HCI_VENDOR_EVENT_TYPE_OFFSET        (0x3)
#define HCI_BTC_TRACE_PAYLOAD_OFFSET        (HCI_BTC_TRACE_HEADER)
#define HCI_BTC_TRACE_PACKET                (0x1)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/** @brief Standard and vendor-specific HCI message types */
enum hci_msg_type{
    HCI_CMD_MSG_TYPE                           = 0x01,
    HCI_ACL_MSG_TYPE                           = 0x02,
    HCI_SYNC_MSG_TYPE                          = 0x03,
    HCI_EVT_MSG_TYPE                           = 0x04,
    HCI_ISO_MSG_TYPE                           = 0x05,
    HCI_TRC_MSG_TYPE                           = 0x06,
    HCI_CMD_PATCH_MSG_TYPE                     = 0x10,
#ifdef SLE_SUPPORT
    HCI_SLE_CMD_MSG_TYPE                       = 0xA1,
    HCI_SLE_EVT_MSG_TYPE                       = 0xA2,
    HCI_SLE_ACL_MSG_TYPE                       = 0xA3,
#endif
#ifdef ANT_SUPPORT
    HCI_CMD_ANT_MSG_TYPE                       = 0xA4,
    HCI_EVT_ANT_MSG_TYPE                       = 0xA5,
#endif
#ifdef SERVICE_OPENTHREAD_ENABLE
    HCI_OPENTHREAD_MSG_TYPE                    = 0x54,
#endif
};

/** @brief Hardware transport interface types */
enum hcitl_eif_types {
    HCITL_INTERSYS0_TYPE = 0,
    HCITL_INTERSYS1_TYPE = 1,
    HCITL_UART_TYPE      = 2,
    HCITL_SDIO_TYPE      = 3,

    HCITL_TYPE_MAX,
};

/** @brief Transport interface RX callback registration IDs */
enum hcitl_if_rx_user {
    HCITL_RX_USER_BT_STACK = 0,
#ifdef RM_CTRL_ENABLE
    HCITL_RX_USER_RM_CTRL,
#endif
    HCITL_RX_USER_BTC_INFO,
#ifdef SUB_BTC_SUPPORT
    HCITL_RX_USER_RELAY,
#endif
#ifdef ANT_SUPPORT
    HCITL_RX_USER_ANT,
#endif
#ifdef SLE_SUPPORT
    HCITL_RX_USER_SLE,
#endif
#ifdef SERVICE_OPENTHREAD_ENABLE
    HCITL_RX_USER_OPENTHREAD,
#endif
    HCITL_RX_USER_NUM,
};

/*
 * DATA STRUCTURES

 ****************************************************************************************
 */

typedef void (*hcitl_if_rx_data_isr)(const uint8_t *data, uint16_t len);

/**
 * Transport layer communication interface.
 */
struct hcitl_if_api {
    int  (*tx)(const uint8_t *buf, uint16_t size);

    void (*open)(void);

    void (*close)(void);

    void (*flow_on)(void);

    bool (*flow_off)(void);
};
/** * @brief HCI Transport Interface Configuration.
 * Allocated and maintained by the upper protocol layer.
 */
struct hci_tl_if_cfg {
    enum hcitl_eif_types type;
    enum hcitl_if_rx_user rx_user;
    void (*rx_cb)(const uint8_t *data, uint16_t len);
    const struct hcitl_if_api* hci_itf;
};

/*
 * PUBLIC API DECLARATIONS
 ****************************************************************************************
 */

/**
 * @brief Opens the HCI transport interface and registers the RX callback.
 * * @param[in,out] cfg Pointer to the transport configuration structure.
 * @return int 0 on success, negative error code on failure.
 */
int hci_transport_if_open(struct hci_tl_if_cfg *cfg);

/**
 * @brief Closes the HCI transport interface for the specified user.
 * * @param[in,out] cfg Pointer to the transport configuration structure.
 */
void hci_transport_if_close(struct hci_tl_if_cfg *cfg);

/**
 * @brief Sends data over the configured HCI transport interface.
 * * @param[in] cfg  Pointer to the transport configuration (must be opened).
 * @param[in] buf  Pointer to the buffer containing data.
 * @param[in] size Size of the data to send in bytes.
 * @return int 0 on success, negative error code on failure.
 */
int hci_transport_send_data(struct hci_tl_if_cfg *cfg, const uint8_t *buf, uint16_t size);

#if defined(__cplusplus)
}
#endif

#endif /* __UTILS_HCI_TRANSPORT_IF_H__ */
