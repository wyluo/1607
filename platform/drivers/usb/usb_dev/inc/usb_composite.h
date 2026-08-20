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
#ifndef _USB__COMPOSITE_H_
#define _USB__COMPOSITE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "usb_composite_desc.h"
#include "hal_usb.h"

#ifndef USB_COPS_VENDOR_ID
#define USB_COPS_VENDOR_ID                  0xBE57
#endif
#define USB_COPS_PRODUCT_ID_BASE            0x1000

#ifndef USB_COPS_PRODUCT_ID
#define USB_COPS_PRODUCT_ID                 (USB_COPS_PRODUCT_ID_BASE + 0x01)
#endif

#define UD_USB_2_0                          0x0200

#define COPS_MAX_CLASS_COUNT                2
#define COPS_MAX_INTERFACE_COUNT            10
#define COPS_MAX_STRING_COUNT               64
#define COPS_CONFIG_MAX_SIZE                512

#define COPS_DEV_MANUFACTURER               0
#define COPS_DEV_PRODUCT                    1
#define COPS_DEFAULT_CONFIGURATION          1

#define CHECK_CLASS_OPS(c, o)               ((c) && ((c)->ops.o))

enum USB_COMPOSITE_CLASS {
    USB_COPS_AUDIO_ID,
    USB_COPS_CDC_ID,

    USB_COPS_ID_QTY
};

/**
 * @brief Usb function adapt composite driver framework
 */
typedef struct composite_class cops_class_t;

/**
 * @brief Composite device driver
 */
typedef struct composite_device cops_dev_t;

struct class_ops
{
    int (*bind) (cops_dev_t *cops, cops_class_t *class);
    uint32_t (*fill_cfg_desc) (void *buf, uint32_t size);
    bool (*setcfg) (uint8_t device_cfg);
    bool (*setitf) (uint16_t itf, uint16_t alternate);
    bool (*setuprecv) (struct EP0_TRANSFER *transfer);
    bool (*datarecv) (struct EP0_TRANSFER *transfer);
    void (*remote_wakeup) (int enable);
    void (*state_change) (enum HAL_USB_STATE_EVENT event, uint32_t param);
    bool (*recv_compl_handler) (uint8_t ep, const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state);
    bool (*send_compl_handler) (uint8_t ep, const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state);
};
typedef struct class_ops class_ops_t;

struct composite_class
{
    uint8_t         id;
    class_ops_t     ops;
};

/**
 * @brief composite function bind class driver
 *
 * @param cops  the composite device
 * @param class the function class
 * @return
 *      - (-1)  fail
 *      - 0     success
 */
static inline int cops_bind_class(cops_dev_t *cops, cops_class_t *class)
{
    if (CHECK_CLASS_OPS(class, bind) && cops)
        return class->ops.bind(cops, class);
    return -1;
}

/**
 * @brief composite class fill its interface & endpoint descriptors
 *
 * @param class the function class
 * @param buf   buffer to fill descriptors
 * @param size  size of the buffer
 * @return
 *      - (-1)      fail
 *      - otherwise the number of bytes actually filled
 */
static inline uint32_t cops_fill_cfg_desc(cops_class_t *class, void *buf, uint32_t size)
{
    if (size == 0 || buf == NULL)
        return 0;

    if (!CHECK_CLASS_OPS(class, fill_cfg_desc))
        return 0;

    return class->ops.fill_cfg_desc(buf, size);
}

/**
 * @brief composite function process setcfg packet
 *
 * @param class the function class
 * @param cfg   the dev cfg
 * @return
 *      - false fail
 *      - true  success
 */
static inline bool cops_setcfg(cops_class_t *class, uint8_t cfg)
{
    if (CHECK_CLASS_OPS(class, setcfg))
        return class->ops.setcfg(cfg);
    return false;
}

/**
 * @brief composite function process set interface packet
 *
 * @param class     the function class
 * @param itf       the setting interface
 * @param alternate the interface alternate
 * @return
 *      - false fail
 *      - true  success
 */
static inline bool cops_setitf(cops_class_t *class, uint16_t itf, uint16_t alternate)
{
    if (CHECK_CLASS_OPS(class, setitf))
        return class->ops.setitf(itf, alternate);
    return false;
}

/**
 * @brief composite function process setup recv packet
 *
 * @param class     the function class
 * @param itf       the ep0 trans data
 * @return
 *      - false fail
 *      - true  success
 */
static inline bool cops_setuprecv(cops_class_t *class, struct EP0_TRANSFER *transfer)
{
    if (CHECK_CLASS_OPS(class, setuprecv))
        return class->ops.setuprecv(transfer);
    return false;
}

/**
 * @brief composite function process setup data recv packet
 *
 * @param class     the function class
 * @param itf       the ep0 trans data
 * @return
 *      - false fail
 *      - true  success
 */
static inline bool cops_datarecv(cops_class_t *class, struct EP0_TRANSFER *transfer)
{
    if (CHECK_CLASS_OPS(class, datarecv))
        return class->ops.datarecv(transfer);
    return false;
}

/**
 * @brief composite function process remote wakeup
 *
 * @param class     the function class
 * @param enable    enable
 */
static inline void cops_remote_wakeup(cops_class_t *class, int enable)
{
    if (CHECK_CLASS_OPS(class, remote_wakeup))
        class->ops.remote_wakeup(enable);
}

/**
 * @brief composite function process state change
 *
 * @param class     the function class
 * @param event     the state event
 * @param param
 */
static inline void cops_state_change(cops_class_t *class,
                                    enum HAL_USB_STATE_EVENT event, uint32_t param)
{
    if (CHECK_CLASS_OPS(class, state_change))
        class->ops.state_change(event, param);
}

/**
 * @brief composite function ep recv complete irq handler
 *
 * @param class     the function class
 * @param data      the recv data
 * @param length    the recv data length
 * @param state     compl state: sucess/err
 */
static inline bool cops_recv_compl_handler(cops_class_t *class, uint8_t ep, const uint8_t *data,
                                            uint32_t length, enum XFER_COMPL_STATE state)
{
    if (CHECK_CLASS_OPS(class, recv_compl_handler))
        return class->ops.recv_compl_handler(ep, data, length, state);
    return false;
}

/**
 * @brief composite function ep send complete irq handler
 *
 * @param class     the function class
 * @param length    the send data length
 * @param state     compl state: sucess/err
 */
static inline bool cops_send_compl_handler(cops_class_t *class, uint8_t ep, const uint8_t *data,
                                            uint32_t length, enum XFER_COMPL_STATE state)
{
    if (CHECK_CLASS_OPS(class, send_compl_handler))
        return class->ops.send_compl_handler(ep, data, length, state);
    return false;
}

/**
 * @brief usb composite dev init
 */
void usb_composite_init(void);

/**
 * @brief usb composite dev deinit
 */
void usb_composite_deinit(void);

/**
 * @brief usb class register, called by usb function class
 */
int cops_class_register(cops_class_t class);

/**
 * @brief usb class assign itf num, called by usb function class
 */
int cops_assign_interface(cops_dev_t *c, cops_class_t *class);

#ifdef USB_AUDIO_CDC_COMPOSITE
/**
 * @brief usb function class init, called by usb_composite_init
 */
void cops_audio_init(void);
/**
 * @brief usb function class init, called by usb_composite_init
 */
void cops_cdc_init(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
