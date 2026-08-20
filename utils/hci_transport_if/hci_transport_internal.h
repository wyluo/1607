/***************************************************************************
 *
 * Copyright 2015-2026 BES.
 * All rights reserved. All unpublished rights reserved.
 ****************************************************************************/
#ifndef __HCI_TRANSPORT_INTERNAL_H__
#define __HCI_TRANSPORT_INTERNAL_H__

#include <stdint.h>
#include <stdbool.h>
#include "hci_transport_if.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/** @brief H4 RX State Machine States */
typedef enum
{
    H4_RX_MSGTYPE_STATE,
    H4_RX_LEN_STATE,
    H4_RX_DATA_STATE,
    H4_RX_DATA_CONTINUE_STATE,
    H4_RX_IGNORE_STATE
} HCI_BRIDGE_RCV_STATE_T;

/** @brief H4 Transport Parsing Control Block */
typedef struct
{
    uint16_t rcv_len;                   /* Size of current incoming message */
    uint16_t preload_count;             /* Count numbers of preload bytes */
    uint8_t rcv_msg_type;               /* Current incoming message type */
    HCI_BRIDGE_RCV_STATE_T rcv_state;   /* Receive state of current rx message */
    uint8_t buff[HCI_MAX_DATA_LEN];     /* Internal reassembly buffer */
} HCI_BRIDGE_DATA_CB_T;

/*
 * INTERNAL ROUTING & PARSING INTERFACES
 ****************************************************************************************
 */

bool h4tl_check_hdr_valid(uint8_t type);

uint8_t h4tl_get_msg_hdr_len(uint8_t type);

bool h4tl_hci_is_data_packet(uint8_t type);

unsigned int hci_tl_rx_dispatch(enum hcitl_eif_types type, const unsigned char *p_data, unsigned int len);

uint16_t h4tl_unpacket_data(HCI_BRIDGE_DATA_CB_T *p_cb, const uint8_t *buf_in, uint32_t size);

#if defined(__cplusplus)
}
#endif

#endif /* __HCI_TRANSPORT_INTERNAL_H__ */
