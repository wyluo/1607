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
#ifndef __UTILS_INTERSYSHCI_H__
#define __UTILS_INTERSYSHCI_H__

/**
 ****************************************************************************************
 * @file intersyshci.h
 * @brief Internal IPC physical layer interface for HCI Transport.
 *
 * @warning
 * THIS IS AN INTERNAL API.
 * Upper layer applications MUST NOT include this header or call these functions
 * directly. All HCI communications should be routed through `hci_transport_if.h`.
 ****************************************************************************************
 */

#include <stdint.h>
#include <stdbool.h>

#if defined(__cplusplus)
extern "C" {
#endif

/*
 * INTERNAL EXPORTED FUNCTIONS (Consumed strictly by hci_transport_if.c)
 ****************************************************************************************
 */

/**
 * @brief Opens and initializes the Intersys IPC hardware interface.
 */
void hci_intersys0_if_open(void);

/**
 * @brief Closes the Intersys IPC hardware interface.
 */
void hci_intersys0_if_close(void);

/**
 * @brief Sends raw HCI data over the Intersys IPC physical interface.
 * @param[in] buf   Pointer to the buffer containing the HCI packet.
 * @param[in] size  Size of the payload in bytes.
 * @return int      0 on success, negative error code on failure.
 */
int hci_intersys0_send_data(const uint8_t *buf, uint16_t size);

#if defined(__cplusplus)
}
#endif

#endif /* __UTILS_INTERSYSHCI_H__ */
