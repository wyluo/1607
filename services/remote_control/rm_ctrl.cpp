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
#include <string.h>
#include "bta_bt_api.h"
#include "rm_ctrl_acl.h"
#include "rm_ctrl_bis.h"
#include "hci_transport_if.h"
#include "hal_gpio.h"

#define ACL_TRIGGER_GPIO           HAL_GPIO_PIN_P4_1

#define ACL_BUTTON_GPIO            HAL_GPIO_PIN_P1_3
#define BIS_BUTTON_GPIO            HAL_GPIO_PIN_P2_5

static struct hci_tl_if_cfg rm_ctrl_hci_cfg;

static void gpio_irq_callback(enum HAL_GPIO_PIN_T pin)
{
    TRACE(7, "gpio_irq_callback: pin %d", pin);
    if (pin == ACL_BUTTON_GPIO)
    {
        rm_ctrl_acl_send_data();
    }
    else if (pin == BIS_BUTTON_GPIO)
    {
        rm_ctrl_bis_send_data();
    }
}

void rm_ctrl_gpio_init(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP out_pins[] = {
        {(enum HAL_IOMUX_PIN_T)ACL_TRIGGER_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(out_pins, ARRAY_SIZE(out_pins));

    for (uint32_t i = 0; i < ARRAY_SIZE(out_pins); i++)
    {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)out_pins[i].pin, HAL_GPIO_DIR_OUT, 0);
    }

    hal_iomux_set_btc_playtime_cap0();

    struct HAL_IOMUX_PIN_FUNCTION_MAP button_pins[] = {
        {(enum HAL_IOMUX_PIN_T)ACL_BUTTON_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {(enum HAL_IOMUX_PIN_T)BIS_BUTTON_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };
    hal_iomux_init(button_pins, ARRAY_SIZE(button_pins));
    for (uint32_t i = 0; i < ARRAY_SIZE(button_pins); i++)
    {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)button_pins[i].pin, HAL_GPIO_DIR_IN, 1);
        struct HAL_GPIO_IRQ_CFG_T gpio_irq_cfg;
        gpio_irq_cfg.irq_enable = true;
        gpio_irq_cfg.irq_debounce = true;
        gpio_irq_cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING;
        gpio_irq_cfg.irq_handler = gpio_irq_callback;
        gpio_irq_cfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
        hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)button_pins[i].pin, &gpio_irq_cfg);
    }
}

static void rm_ctrl_data_cb(const uint8_t *buf, uint16_t len)
{
    uint8_t trigger_flag = 0;

    uint8_t hci_data_type = buf[0];
    if (hci_data_type == HCI_DATA_TYPE_ACL)
    {
        if (len == (sizeof(hci_acl_header_t) + sizeof(l2cap_header_t) + RM_CTRL_DATA_LEN))
        {
            buf += sizeof(hci_acl_header_t) + sizeof(l2cap_header_t);
            if (!memcmp(buf, ACL_CTRL_DATA, sizeof(len)))
            {
                hal_gpio_pin_set(ACL_TRIGGER_GPIO);
                hal_gpio_pin_clr(ACL_TRIGGER_GPIO);
                trigger_flag = 1;
            }
        }
    }
    else if (hci_data_type == HCI_DATA_TYPE_ISO)
    {
        if (len == (sizeof(hci_iso_timestamp_header_t) + RM_CTRL_DATA_LEN))
        {
            buf += sizeof(hci_iso_timestamp_header_t);
            if (!memcmp(buf, BIS_CTRL_DATA, sizeof(len)))
            {
                rm_ctrl_bis_recv_data_callback();
                trigger_flag = 2;
            }
        }
    }

    if (trigger_flag)
    {
        TRACE(1, "rm_ctrl_data_cb, flag:%d", trigger_flag);
    }
}

void rm_ctrl_register_data_callback(void)
{
    int ret = 0;

    memset(&rm_ctrl_hci_cfg, 0, sizeof(rm_ctrl_hci_cfg));
    rm_ctrl_hci_cfg.type    = HCITL_INTERSYS0_TYPE;
    rm_ctrl_hci_cfg.rx_user = HCITL_RX_USER_RM_CTRL;
    rm_ctrl_hci_cfg.rx_cb   = rm_ctrl_data_cb;
    ret = hci_transport_if_open(&rm_ctrl_hci_cfg);
    if(ret)
    {
        TRACE(0, "RM CTRL open fail, ret=%d", ret);
    }
}

int rm_ctrl_send_data(const uint8_t *buf, uint16_t size)
{
    if (!rm_ctrl_hci_cfg.hci_itf)
    {
        TRACE(0, "%s: HCI transport not opened", __func__);
        return -1;
    }

    return hci_transport_send_data(&rm_ctrl_hci_cfg, buf, size);
}
