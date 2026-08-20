/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "hal_sdio_host.h"
#include "hal_gpio.h"
#include "hal_trace.h"
#include "hal_dma.h"
#include "hal_cache.h"
#include "cmsis_os.h"
#include "hci_sdio_bus.h"

#define SDIO_BUS_LOG_EN                    1

#if SDIO_BUS_LOG_EN
#define SDIO_BUS_LOG(fmt, ...)             TRACE(0, "[HCI SDIO BUS] " fmt, ##__VA_ARGS__)
#else
#define SDIO_BUS_LOG(fmt, ...)
#endif

#define HAL_BUS_WAKE_LOCK_USER_HCI_SDIO HAL_BUS_WAKE_LOCK_USER_23

static HCI_SDIO_BUS_EVT_HANDLER_T hci_sdio_bus_evt_handler;

static void sdio_host_card_detect(void)
{
    SDIO_BUS_LOG("card detected");
}

static void sdio_host_signal_voltage_switch(void)
{
#if defined(CHIP_BEST2002) || defined(CHIP_BEST2005)
    hal_iomux_set_sdio_voltage(HAL_IOMUX_PIN_VOLTAGE_MEM);
#endif
    SDIO_BUS_LOG("signal voltage switching completed");
}

static void sdio_host_error(enum HAL_SDIO_HOST_ERR_T error)
{
    SDIO_BUS_LOG("error:%d", error);
    if (error == HAL_SDIO_HOST_DATA_READ_TIMEOUT_BDS ||
        error == HAL_SDIO_HOST_READ_END_BIT_ERR_WRITE_NOCRC) {
        SDIO_BUS_LOG("WARNING:%s", __func__);
    }
}

static void sdio_host_func_int(enum HAL_SDIO_FUNC_NUM_T func_num)
{
    if (func_num == HAL_SDIO_FUNC_1) {
        if (hci_sdio_bus_evt_handler) {
            hci_sdio_bus_evt_handler(HCI_SDIO_BUS_EVT_RX_START);
        }
    }
}

static void sdio_host_dma_tx_done(uint32_t remain_size, uint32_t error)
{
    if (error) {
        SDIO_BUS_LOG("DMA tx error:%d", error);
    }
    if (hci_sdio_bus_evt_handler) {
        hci_sdio_bus_evt_handler(HCI_SDIO_BUS_EVT_TX_DONE);
    }
}

static void sdio_host_dma_rx_done(uint32_t remain_size, uint32_t error)
{
    if (error) {
        SDIO_BUS_LOG("DMA rx error:%d", error);
    }
    if (hci_sdio_bus_evt_handler) {
        hci_sdio_bus_evt_handler(HCI_SDIO_BUS_EVT_RX_DONE);
    }
}

static struct HAL_SDIO_HOST_CB_T hal_sdio_host_callback = {
    .hal_sdio_host_card_detect = sdio_host_card_detect,
    .hal_sdio_host_signal_voltage_switch = sdio_host_signal_voltage_switch,
    .hal_sdio_host_error = sdio_host_error,
    .hal_sdio_host_func_int = sdio_host_func_int,
    .hal_sdio_host_dma_tx_done = sdio_host_dma_tx_done,
    .hal_sdio_host_dma_rx_done = sdio_host_dma_rx_done,
    .hal_sdio_host_sem_init = NULL,
    .hal_sdio_host_sem_reset = NULL,
    .hal_sdio_host_sem_post = NULL,
    .hal_sdio_host_sem_wait = NULL,
};

static int hci_sdio_bus_open(HCI_SDIO_BUS_EVT_HANDLER_T cb)
{
    struct HAL_SDIO_HOST_CONFIG_T sdio_cfg;
    int ret = 0;

    hci_sdio_bus_evt_handler = cb;

    memset(&sdio_cfg, 0, sizeof(sdio_cfg));
    sdio_cfg.yield = 0;
    sdio_cfg.dma_en = 1;
    sdio_cfg.ddr_mode = 0;//ip does not support
    sdio_cfg.func_en = 1;
    sdio_cfg.send_abort = 1;
    sdio_cfg.func1_only = 1;
    sdio_cfg.async_int_en = 1;
    sdio_cfg.set_func_blks = 1;
    sdio_cfg.volt_switch = 1;
    sdio_cfg.blocking_init_en = 1;
    sdio_cfg.block_size = HCI_SDIO_BLOCK_SIZE;
    sdio_cfg.bus_speed = HCI_SDIO_BUS_SPEED * 1000 * 1000;
    sdio_cfg.bus_width = 4;
    sdio_cfg.callback = &hal_sdio_host_callback;

    ret = hal_sdio_host_open(HAL_SDIO_HOST_ID_0, &sdio_cfg);

    return ret;
}

static int hci_sdio_bus_get_busy_status(void)
{
    return (int)hal_sdio_get_data0_busy_status(HAL_SDIO_HOST_ID_0);
}

static int hci_sdio_bus_reopen(HCI_SDIO_BUS_EVT_HANDLER_T cb)
{
    hci_sdio_bus_evt_handler = cb;
    return 0;
}

static int hci_sdio_bus_read_reg(uint32_t reg, uint8_t *val)
{
    return hal_sdio_io_rw_direct(HAL_SDIO_HOST_ID_0, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, reg, 0, val);
}

static int hci_sdio_bus_write_reg(uint32_t reg, uint8_t val)
{
    return hal_sdio_io_rw_direct(HAL_SDIO_HOST_ID_0, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, reg, val, NULL);
}

static int hci_sdio_bus_read_func0_reg(uint32_t reg, uint8_t *val)
{
    return hal_sdio_io_rw_direct(HAL_SDIO_HOST_ID_0, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_0, reg, 0, val);
}

static int hci_sdio_bus_write_func0_reg(uint32_t reg, uint8_t val)
{
    return hal_sdio_io_rw_direct(HAL_SDIO_HOST_ID_0, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_0, reg, val, NULL);
}

static int hci_sdio_bus_read(uint8_t *buf, uint32_t len)
{
    hal_dma_sync_for_cpu((const void *)ADDR_ALIGN_TO_CACHE(buf), LEN_ALIGN_TO_CACHE(len, buf));
    return hal_sdio_io_rw_extended(HAL_SDIO_HOST_ID_0, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, len,
                                    NULL, 1, buf, len);
}

static int hci_sdio_bus_write(uint32_t addr, uint8_t *buf, uint32_t len)
{
    hal_dma_sync_for_device((const void *)ADDR_ALIGN_TO_CACHE(buf), LEN_ALIGN_TO_CACHE(len, buf));
    return hal_sdio_io_rw_extended(HAL_SDIO_HOST_ID_0, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, addr,
                                    NULL, 1, buf, len);
}

static int hci_sdio_bus_close(void)
{
    hci_sdio_bus_evt_handler = NULL;
    hal_sdio_host_close(HAL_SDIO_HOST_ID_0);
    return 0;
}

#ifdef HCI_SDIO_HOST_PWRON_DEV
static int hci_sdio_bus_power_on(void)
{
#if (HCI_SDIO_HOST_PWRON_IO == 0)
#define POWER_EN_GPIO   HAL_IOMUX_PIN_P0_0
#define POWER_RST_GPIO  HAL_IOMUX_PIN_P0_1
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_gpio[] = {
        {POWER_EN_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {POWER_RST_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux_gpio, ARRAY_SIZE(pinmux_gpio));
    hal_gpio_pin_set_dir(pinmux_gpio[1].pin, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set_dir(pinmux_gpio[0].pin, HAL_GPIO_DIR_OUT, 1);
    osDelay(1000);
#endif
    return 0;
}

static int hci_sdio_bus_power_off(void)
{
    hal_sdio_host_close(HAL_SDIO_HOST_ID_0);
    hal_gpio_pin_clr(POWER_EN_GPIO);
    osDelay(1000);
    return 0;
}
#endif

#ifdef HCI_SDIO_HOST_WAKEUP_DEV
enum HCI_SDIO_DEVICE_STATUS {
    HCI_SDIO_DEVICE_IDLE,
    HCI_SDIO_DEVICE_AWAKE
};

#if (HOST_WAKEUP_DEVICE_IOMUX == 30)
#define WAKEUP_DEVICE_GPIO HAL_GPIO_PIN_P3_0
#endif
static struct HAL_IOMUX_PIN_FUNCTION_MAP host_wakeup_device_gpio = {
    WAKEUP_DEVICE_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL
};

static int hci_sdio_bus_host_wakeup_device(bool wakeup)
{
    if (wakeup) {
        if (hal_gpio_pin_get_val(host_wakeup_device_gpio.pin) == 0) {
            SDIO_BUS_LOG("%s %d", __func__, wakeup);
            hal_gpio_pin_set(host_wakeup_device_gpio.pin);
            hal_sys_timer_delay(MS_TO_TICKS(2));
        }
    } else {
        hal_gpio_pin_clr(host_wakeup_device_gpio.pin);
    }
    return 0;
}

static int hci_sdio_bus_host_wakeup_device_init(void)
{
    SDIO_WAKEUP_TRACE(0, "%s", __func__);
    hal_iomux_init(&host_weakup_device_gpio, 1);
    hal_gpio_pin_set_dir(host_wakeup_device_gpio.pin, HAL_GPIO_DIR_OUT, 1);
    hci_sdio_bus_host_wakeup_device(true);
    return 0;
}

static int hci_sdio_bus_get_device_status(void)
{
    int status = 0;

    if (hal_gpio_pin_get_val(host_wakeup_device_gpio.pin) == 0) {
        status = HCI_SDIO_DEVICE_IDLE;
    } else {
        status = HCI_SDIO_DEVICE_AWAKE;
    }

    return status;
}
#endif

#ifdef HCI_SDIO_DEVICE_WAKEUP_HOST
#if (DEVICE_WAKEUP_HOST_IOMUX == 31)
#define WAKEUP_HOST_GPIO HAL_GPIO_PIN_P3_1
#endif

static void hci_sdio_bus_host_wakeup_irq_handler(enum HAL_GPIO_PIN_T pin)
{
    struct HAL_GPIO_IRQ_CFG_T cfg;
    uint8_t val = hal_gpio_pin_get_val(pin);
    SDIO_BUS_LOG("irq: gpio %d, val %d", pin, val);

    cfg.irq_debounce = 1;
    cfg.irq_enable = 1;
    cfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
    cfg.irq_handler = hci_sdio_bus_host_wakeup_irq_handler;

    if (val) {
        hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_HCI_SDIO);
        cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING;
        SDIO_BUS_LOG(0, "quit deep sleep");
    } else {
        SDIO_BUS_LOG(0, "enter deep sleep");
        cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
        hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_HCI_SDIO);
    }

    hal_gpio_setup_irq(pin, &cfg);
}

static int hci_sdio_bus_device_wakeup_host_init(void)
{
    SDIO_BUS_LOG(0, "%s", __func__);

    struct HAL_IOMUX_PIN_FUNCTION_MAP device_wakeup_host_gpio = {
        WAKEUP_HOST_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL
    };

    hal_iomux_init(&device_wakeup_host_gpio, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)device_wakeup_host_gpio.pin, HAL_GPIO_DIR_IN, 1);
    sdio_bus_drv_host_wakeup_irq_handler((enum HAL_GPIO_PIN_T)device_wakeup_host_gpio.pin);

    return 0;
}
#endif

const struct hci_sdio_bus_ops hci_sdio = {
    .open = hci_sdio_bus_open,
    .get_busy_status = hci_sdio_bus_get_busy_status,
    .read_reg = hci_sdio_bus_read_reg,
    .write_reg = hci_sdio_bus_write_reg,
    .read_func0_reg = hci_sdio_bus_read_func0_reg,
    .write_func0_reg = hci_sdio_bus_write_func0_reg,
    .read = hci_sdio_bus_read,
    .write = hci_sdio_bus_write,
    .close = hci_sdio_bus_close,
    .reopen = hci_sdio_bus_reopen,
#ifdef HCI_SDIO_HOST_PWRON_DEV
    .power_on = hci_sdio_bus_power_on,
    .power_off = hci_sdio_bus_power_off,
#else
    .power_on = NULL,
    .power_off = NULL,
#endif
#ifdef HCI_SDIO_HOST_WAKEUP_DEV
    .wakeup_dev_init = hci_sdio_bus_host_wakeup_device_init,
    .wakeup_dev = hci_sdio_bus_host_wakeup_device,
    .get_dev_status = hci_sdio_bus_get_device_status,
#else
    .wakeup_dev_init = NULL,
    .wakeup_dev = NULL,
    .get_dev_status = NULL,
#endif
#ifdef HCI_SDIO_DEVICE_WAKEUP_HOST
    .wakeup_host_init = hci_sdio_bus_device_wakeup_host_init,
#else
    .wakeup_host_init = NULL,
#endif
};
