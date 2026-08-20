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

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <string.h>
#include <stdio.h>
#include "plat_types.h"
#include "hal_trace.h"

#include "hci_transport_if.h"
#include "hci_transport_internal.h"

/*
 * HARDWARE INTERFACE HEADERS
 ****************************************************************************************
 */
#ifdef UTILS_INTERSYSHCI_ENABLE
#include "intersyshci.h"
#endif

#ifdef UTILS_UARTHCI_ENABLE
#include "uarthci.h"
#endif

#ifdef UTILS_SDIOHCI_ENABLE
#include "hci_sdio_bus.h"
#endif

/*
 * DATA STRUCTURES & DEFINES (Internal Only)
 ****************************************************************************************
 */
enum HCITL_IF_ID_T
{
#ifdef UTILS_INTERSYSHCI_ENABLE
    HCITL_INTERSYS_ID_0,
    HCITL_INTERSYS_ID_1,
    HCITL_INTERSYS_ID_LAST = HCITL_INTERSYS_ID_1,
#endif
#ifdef UTILS_UARTHCI_ENABLE
    HCITL_UART_ID,
#endif
#ifdef UTILS_SDIOHCI_ENABLE
    HCITL_SDIO_ID,
#endif
    HCI_TL_ID_QTY
};

struct hcitl_if_entry
{
    enum hcitl_eif_types type;
    bool opened;
    struct {
        enum hcitl_if_rx_user rx_user;
        hcitl_if_rx_data_isr rx_cb;
    } rx_users[HCITL_RX_USER_NUM];
    uint8_t rx_user_cnt;
};

/*
 * VARIABLE DEFINITION
 *****************************************************************************************
 */
#ifdef UTILS_INTERSYSHCI_ENABLE
static const struct hcitl_if_api intersys_if_api = {
    .tx       = hci_intersys0_send_data,
    .open     = hci_intersys0_if_open,
    .close    = hci_intersys0_if_close,
    .flow_on  = NULL,
    .flow_off = NULL,
};
#endif

#ifdef UTILS_UARTHCI_ENABLE
static const struct hcitl_if_api uart_if_api = {
    .tx       = hci_uart_send_data,
    .open     = hci_uart_if_open,
    .close    = hci_uart_if_close,
    .flow_on  = NULL,
    .flow_off = NULL,
};
#endif

#ifdef UTILS_SDIOHCI_ENABLE
static const struct hcitl_if_api sdio_if_api = {
    .tx       = hci_sdio_send_data,
    .open     = hci_sdio_if_open,
    .close    = hci_sdio_if_close,
    .flow_on  = NULL,
    .flow_off = NULL,
};
#endif

POSSIBLY_UNUSED static struct hcitl_if_entry g_hcitl_if_tbl[HCI_TL_ID_QTY];

static const uint8_t h4tl_msgtype2hdrlen[] =
{
    [HCI_CMD_MSG_TYPE]       = HCI_CMD_HDR_LEN,
    [HCI_ACL_MSG_TYPE]       = HCI_ACL_HDR_LEN,
    [HCI_SYNC_MSG_TYPE]      = HCI_SYNC_HDR_LEN,
    [HCI_EVT_MSG_TYPE]       = HCI_EVT_HDR_LEN,
    [HCI_ISO_MSG_TYPE]       = HCI_ISO_HDR_LEN,
    [HCI_CMD_PATCH_MSG_TYPE] = HCI_CMD_PATCH_HDR_LEN,

#ifdef SLE_SUPPORT
    [HCI_SLE_CMD_MSG_TYPE] = HCI_SLE_CMD_HDR_LEN,
    [HCI_SLE_EVT_MSG_TYPE] = HCI_SLE_EVT_HDR_LEN,
    [HCI_SLE_ACL_MSG_TYPE] = HCI_SLE_ACL_HDR_LEN,
#endif

#ifdef ANT_SUPPORT
    [HCI_CMD_ANT_MSG_TYPE] = HCI_ANT_HDR_LEN,
    [HCI_EVT_ANT_MSG_TYPE] = HCI_ANT_HDR_LEN,
#endif

#ifdef SERVICE_OPENTHREAD_ENABLE
    [HCI_OPENTHREAD_MSG_TYPE] = HCI_OPENTHREAD_HDR_LEN,
#endif
};

/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */
static const struct hcitl_if_api* hcitl_if_get(uint8_t idx)
{
    switch(idx) {
#ifdef UTILS_INTERSYSHCI_ENABLE
        case HCITL_INTERSYS0_TYPE:
        case HCITL_INTERSYS1_TYPE:
            return &intersys_if_api;
#endif
#ifdef UTILS_UARTHCI_ENABLE
        case HCITL_UART_TYPE:
            return &uart_if_api;
#endif
#ifdef UTILS_SDIOHCI_ENABLE
        case HCITL_SDIO_TYPE:
            return &sdio_if_api;
#endif
        default:
            ASSERT(0, "%s: Invalid ID=%d", __func__, idx);
            return NULL;
    }
}

static struct hcitl_if_entry* hcitl_if_entry_get(enum hcitl_eif_types type)
{
    switch (type) {
#ifdef UTILS_INTERSYSHCI_ENABLE
    case HCITL_INTERSYS0_TYPE:
    case HCITL_INTERSYS1_TYPE:
        return &g_hcitl_if_tbl[type];
#endif
#ifdef UTILS_UARTHCI_ENABLE
    case HCITL_UART_TYPE:
        return &g_hcitl_if_tbl[HCITL_UART_ID];
#endif
#ifdef UTILS_SDIOHCI_ENABLE
    case HCITL_SDIO_TYPE:
        return &g_hcitl_if_tbl[HCITL_SDIO_ID];
#endif
    default:
        return NULL;
    }
}

bool h4tl_check_hdr_valid(uint8_t type)
{
    switch (type) {
        case HCI_CMD_MSG_TYPE:
        case HCI_ACL_MSG_TYPE:
        case HCI_SYNC_MSG_TYPE:
        case HCI_EVT_MSG_TYPE:
        case HCI_ISO_MSG_TYPE:
        case HCI_TRC_MSG_TYPE:
        case HCI_CMD_PATCH_MSG_TYPE:
#ifdef SLE_SUPPORT
        case HCI_SLE_CMD_MSG_TYPE:
        case HCI_SLE_EVT_MSG_TYPE:
        case HCI_SLE_ACL_MSG_TYPE:
#endif
#ifdef ANT_SUPPORT
        case HCI_CMD_ANT_MSG_TYPE:
        case HCI_EVT_ANT_MSG_TYPE:
#endif
#ifdef SERVICE_OPENTHREAD_ENABLE
        case HCI_OPENTHREAD_MSG_TYPE:
#endif
            return true;
        default:
            return false;
    }
}

/*
 * EXPORTED CROSS-MODULE FUNCTIONS (Consumed by Transport Drivers)
 ****************************************************************************************
 */

bool h4tl_hci_is_data_packet(uint8_t type)
{
    bool is_data_packet = false;

    switch (type) {
    case HCI_ACL_MSG_TYPE:
    case HCI_ISO_MSG_TYPE:
    #ifdef SLE_SUPPORT
    case HCI_SLE_ACL_MSG_TYPE:
    #endif
        is_data_packet = true;
        break;
    default:
        is_data_packet = false;
        break;
    }

    return is_data_packet;
}

uint8_t h4tl_get_msg_hdr_len(uint8_t type)
{
    if (h4tl_check_hdr_valid(type)) {
        return h4tl_msgtype2hdrlen[type];
    }
    return 0;
}

#if defined(UTILS_UARTHCI_ENABLE) || defined(UTILS_SDIOHCI_ENABLE)
uint16_t h4tl_unpacket_data(HCI_BRIDGE_DATA_CB_T *p_cb, const uint8_t *buf_in, uint32_t size)
{
    uint32_t bytes_parsed = 0;
    bool msg_received = false;
    uint16_t msg_len = 0;

    ASSERT(p_cb != NULL, "%s %d err", __func__, __LINE__);

    while (bytes_parsed < size) {
        uint8_t data = buf_in[bytes_parsed];

        switch (p_cb->rcv_state) {
            case H4_RX_MSGTYPE_STATE:
            {
                if (h4tl_check_hdr_valid(data)) {
                    p_cb->rcv_msg_type = data;
                    p_cb->rcv_len = h4tl_msgtype2hdrlen[data];

                    memset(p_cb->buff, 0, HCI_MAX_DATA_LEN);
                    p_cb->buff[0] = data;
                    p_cb->preload_count = 1;

                    p_cb->rcv_state = H4_RX_LEN_STATE;
                    ++bytes_parsed;
                } else {
                    return (size - bytes_parsed);
                }
            } break;
            case H4_RX_LEN_STATE:
            {
                p_cb->buff[p_cb->preload_count++] = data;

                if (p_cb->rcv_len > 0) {
                    p_cb->rcv_len--;
                }
                ++bytes_parsed;

                if (p_cb->rcv_len == 0) {
                    if (p_cb->rcv_msg_type == HCI_ACL_MSG_TYPE) {
                        msg_len = (p_cb->buff[4] << 8) | p_cb->buff[3];
                    } else if (p_cb->rcv_msg_type == HCI_TRC_MSG_TYPE) {
                        msg_len = (p_cb->buff[3] << 8) | p_cb->buff[2];
                    } else if (p_cb->rcv_msg_type == HCI_ISO_MSG_TYPE) {
                        msg_len = ((p_cb->buff[4] & 0x3F) << 8) | p_cb->buff[3];
                    } else {
                        msg_len = data;
                    }

                    p_cb->rcv_len = msg_len;

                    if (msg_len > 0) {
                        p_cb->rcv_state = H4_RX_DATA_STATE;
                    } else {
                        msg_received = true;
                        p_cb->rcv_state = H4_RX_MSGTYPE_STATE;
                    }
                }
            } break;
            case H4_RX_DATA_STATE:
            {
                uint16_t remain_len = size - bytes_parsed;

                if (remain_len >= p_cb->rcv_len) {
                    memcpy(&p_cb->buff[p_cb->preload_count],
                           buf_in + bytes_parsed, p_cb->rcv_len);

                    p_cb->preload_count += p_cb->rcv_len;
                    bytes_parsed += p_cb->rcv_len;
                    p_cb->rcv_len = 0;

                    msg_received = true;
                    p_cb->rcv_state = H4_RX_MSGTYPE_STATE;
                } else {
                    memcpy(&p_cb->buff[p_cb->preload_count],
                           buf_in + bytes_parsed, remain_len);

                    p_cb->preload_count += remain_len;
                    p_cb->rcv_len -= remain_len;
                    bytes_parsed += remain_len;

                    p_cb->rcv_state = H4_RX_DATA_CONTINUE_STATE;
                    return bytes_parsed;
                }
            } break;
            case H4_RX_DATA_CONTINUE_STATE:
            {
                uint16_t remain_len = size - bytes_parsed;

                if (remain_len >= p_cb->rcv_len) {
                    memcpy(&p_cb->buff[p_cb->preload_count],
                           buf_in + bytes_parsed, p_cb->rcv_len);
                    p_cb->preload_count += p_cb->rcv_len;

                    bytes_parsed += p_cb->rcv_len;
                    p_cb->rcv_len = 0;

                    msg_received = true;
                    p_cb->rcv_state = H4_RX_MSGTYPE_STATE;
                } else {
                    memcpy(&p_cb->buff[p_cb->preload_count],
                           buf_in + bytes_parsed, remain_len);

                    p_cb->preload_count += remain_len;
                    p_cb->rcv_len -= remain_len;
                    bytes_parsed += remain_len;

                    return bytes_parsed;
                }
            } break;
            case H4_RX_IGNORE_STATE:
            {
                p_cb->rcv_len = 0;
                bytes_parsed = size;
                p_cb->rcv_state = H4_RX_MSGTYPE_STATE;
                msg_received = true;
            } break;
        }

        if (msg_received) {
            break;
        }
    }

    return bytes_parsed;
}
#endif /* UTILS_UARTHCI_ENABLE || UTILS_SDIOHCI_ENABLE */

unsigned int hci_tl_rx_dispatch(enum hcitl_eif_types type, const unsigned char *p_data, unsigned int len)
{
    if (type >= HCITL_TYPE_MAX) {
        ASSERT(0, "%s: Type error %d", __func__, type);
        return len;
    }

    struct hcitl_if_entry *entry = hcitl_if_entry_get(type);
    if (!entry || !entry->opened) {
        TRACE(0, "%s: Type=%d, drop data", __func__, type);
        return len;
    }

    uint8_t rx_type = *p_data;
    uint8_t sub_event = *(p_data + HCI_SUB_EVENT_OFFSET);
    uint8_t vendor_evt_type = *(p_data + HCI_VENDOR_EVENT_TYPE_OFFSET);
    hcitl_if_rx_data_isr p_isr = NULL;

    switch (rx_type) {
        case HCI_EVT_MSG_TYPE:
        {
            if (sub_event == HCI_VENDOR_EVENT) {
                //BTC trace, prase directly
                if (HCI_BTC_TRACE_PACKET == vendor_evt_type) {
                    if (len > HCI_BTC_TRACE_HEADER) {
                        TRACE_OUTPUT(p_data + HCI_BTC_TRACE_PAYLOAD_OFFSET, len - HCI_BTC_TRACE_HEADER);
                    }
                    return len;
                }
            } else if (sub_event == HCI_VENDOR_EXT_LEN_EVENT) {
                //BTC vendor info
                p_isr = entry->rx_users[HCITL_RX_USER_BTC_INFO].rx_cb;
                if (p_isr) {
                    p_isr(p_data, len);
                    return len;
                } else {
                    //distribute to stack layer
                }
            }
        } break;
#ifdef ANT_SUPPORT
        case HCI_CMD_ANT_MSG_TYPE:
        {
            p_isr = entry->rx_users[HCITL_RX_USER_ANT].rx_cb;
            if (p_isr) {
                p_isr(p_data, len);
            }
            return len;
        } break;
#endif
#ifdef RM_CTRL_ENABLE
        case HCI_ACL_MSG_TYPE:
        case HCI_ISO_MSG_TYPE:
        {
            p_isr = entry->rx_users[HCITL_RX_USER_RM_CTRL].rx_cb;
            if (p_isr) {
                p_isr(p_data, len);
            }
        } break;
#endif
        //add other protocols here
        default:
        {
        } break;
    }

    p_isr = entry->rx_users[HCITL_RX_USER_BT_STACK].rx_cb;
    if (p_isr) {
        p_isr(p_data, len);
    } else {
        TRACE(0, "%s: Interface type=%d, drop data", __func__, type);
    }

    return len;
}

/*
 * PUBLIC API IMPLEMENTATION (Consumed by Protocol Stack)
 ****************************************************************************************
 */

int hci_transport_if_open(struct hci_tl_if_cfg *cfg)
{
    if (!cfg || cfg->type >= HCITL_TYPE_MAX) {
        TRACE(2, "[HCITL] Invalid cfg or type=%d", cfg ? cfg->type : -1);
        return -1;
    }

    const struct hcitl_if_api *api = hcitl_if_get(cfg->type);
    if (!api || !api->open) {
        TRACE(1, "[HCITL] No valid interface for type=%d", cfg->type);
        return -2;
    }

    struct hcitl_if_entry *entry = hcitl_if_entry_get(cfg->type);
    if (!entry) return -3;

    entry->type = cfg->type;
    ASSERT(entry->rx_user_cnt < HCITL_RX_USER_NUM, "[HCITL] rx_user overflow");

    for (int i = 0; i < entry->rx_user_cnt; i++) {
        if (entry->rx_users[i].rx_user == cfg->rx_user) {
            TRACE(2, "[HCITL] rx_user=%d already exists", cfg->rx_user);
            return 0;
        }
    }

    entry->rx_users[entry->rx_user_cnt].rx_user = cfg->rx_user;
    entry->rx_users[entry->rx_user_cnt].rx_cb   = cfg->rx_cb;
    entry->rx_user_cnt++;

    if (!entry->opened) {
        api->open();
        entry->opened = true;
        TRACE(3, "[HCITL] Hardware opened: type=%d", cfg->type);
    }

    cfg->hci_itf = api;
    TRACE(3, "[HCITL] Register user: type=%d, rx_user=%d", cfg->type, cfg->rx_user);

    return 0;
}

void hci_transport_if_close(struct hci_tl_if_cfg *cfg)
{
    if (!cfg || !cfg->hci_itf)
        return;

    struct hcitl_if_entry *entry = hcitl_if_entry_get(cfg->type);
    if (!entry || !entry->opened || !cfg->hci_itf->close)
        return;

    for (int i = 0; i < entry->rx_user_cnt; i++) {
        if (entry->rx_users[i].rx_user == cfg->rx_user) {
            for (int j = i; j < entry->rx_user_cnt - 1; j++) {
                entry->rx_users[j] = entry->rx_users[j + 1];
            }
            entry->rx_user_cnt--;
            TRACE(2, "[HCITL] Unregister rx_user=%d type=%d", cfg->rx_user, cfg->type);
            break;
        }
    }

    if (entry->rx_user_cnt == 0) {
        cfg->hci_itf->close();
        entry->opened = false;
        TRACE(2, "[HCITL] Hardware closed: type=%d", cfg->type);
    }
    cfg->hci_itf = NULL;
}

int hci_transport_send_data(struct hci_tl_if_cfg *cfg, const uint8_t *buf, uint16_t size)
{
    if (!cfg || !cfg->hci_itf || !cfg->hci_itf->tx || !buf || size == 0) {
        TRACE(1, "[HCITL] TX Invalid Parameter");
        return -1;
    }

    return cfg->hci_itf->tx(buf, size);
}
