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
#ifndef __HCI_SDIO_BUS_H__
#define __HCI_SDIO_BUS_H__

/**
 ****************************************************************************************
 * @file hci_sdio_bus.h
 * @brief Internal SDIO physical layer and bus interface for HCI Transport.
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
 * MACROS & DEFINES
 ****************************************************************************************
 */
#define HCI_SDIO_BLOCK_SIZE             (256)

/*
 * ENUMERATIONS & TYPE DEFINITIONS
 ****************************************************************************************
 */
enum HCI_SDIO_BUS_EVT_T
{
    HCI_SDIO_BUS_EVT_RX_START,
    HCI_SDIO_BUS_EVT_RX_DONE,
    HCI_SDIO_BUS_EVT_TX_DONE,
};

typedef void (*HCI_SDIO_BUS_EVT_HANDLER_T)(enum HCI_SDIO_BUS_EVT_T evt);

/*
 * HARDWARE ABSTRACTION LAYER (HAL) OPERATIONS
 ****************************************************************************************
 */
struct hci_sdio_bus_ops
{
    int (*open)(HCI_SDIO_BUS_EVT_HANDLER_T cb);
    int (*get_busy_status)(void);
    int (*read_reg)(uint32_t reg, uint8_t *rsp);
    int (*write_reg)(uint32_t reg, uint8_t val);
    int (*read_func0_reg)(uint32_t reg, uint8_t *rsp);
    int (*write_func0_reg)(uint32_t reg, uint8_t val);
    int (*read)(uint8_t *buf, uint32_t len);
    int (*write)(uint32_t addr, uint8_t *buf, uint32_t len);
    int (*close)(void);
    int (*reopen)(HCI_SDIO_BUS_EVT_HANDLER_T cb);
    int (*power_on)(void);
    int (*power_off)(void);
    int (*wakeup_dev_init)(void);
    int (*wakeup_dev)(bool);
    int (*get_dev_status)(void);
    int (*wakeup_host_init)(void);
};

/*
 * EXPORTED VARIABLES & HELPER MACROS
 ****************************************************************************************
 */
extern const struct hci_sdio_bus_ops hci_sdio;

#define HCI_SDIO_BUS(func, ...)         (hci_sdio.func ? (int)hci_sdio.func(__VA_ARGS__) : -1)

/*
 * INTERNAL EXPORTED FUNCTIONS (Consumed strictly by hci_transport_if.c)
 ****************************************************************************************
 */

/**
 * @brief Opens and initializes the SDIO hardware interface for HCI.
 */
void hci_sdio_if_open(void);

/**
 * @brief Closes the SDIO hardware interface and releases associated resources.
 */
void hci_sdio_if_close(void);

/**
 * @brief Sends HCI data over the SDIO physical interface.
 *
 * @param[in] buf   Pointer to the buffer containing the HCI packet.
 * @param[in] size  Size of the payload in bytes.
 * @return int      0 on success, negative error code on failure.
 */
int hci_sdio_send_data(const uint8_t *buf, uint16_t size);

#if defined(__cplusplus)
}
#endif

#endif /* __HCI_SDIO_BUS_H__ */
