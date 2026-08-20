/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#if defined(ECOMM_TRANSPORT_BES_SPI_SLAVE)

#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"

#include "hal_iomux.h"
#include "hal_gpio.h"

#include "ecomm_config.h"
#include "eplatform_log.h"
#include "eplatform_crc32.h"
#include "ecomm_transport.h"
#include "bes_spi_shm.h"

#include "spi_slave_device.h"
#include "spi_device_state_machine.h"

#if defined(CHIP_BEST1501)

#define MASTER_TX_INDICATE_GPIO_PIN          (HAL_GPIO_PIN_P2_1)
#define MASTER_RX_OK_GPIO_PIN                (HAL_GPIO_PIN_P2_0)
#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
#define MASTER_RX_NG_GPIO_PIN
#endif

#define SLAVE_TX_INDICATE_GPIO_PIN           (HAL_GPIO_PIN_P0_2)
#define SLAVE_RX_OK_GPIO_PIN                 (HAL_GPIO_PIN_P0_3)
#if defined(SPI_DEVICE_MASTER_RECV_NG_SIGNAL)
#define SLAVE_RX_NG_GPIO_PIN                 (HAL_GPIO_PIN_P0_1)
#endif

#elif defined(CHIP_BEST2300A)

#endif

static volatile bes_spi_share_memory_struct_t _spi_shm;
static volatile bes_spi_share_memory_struct_t *spi_shm = &_spi_shm;

static unsigned char master_tx_buff[ECOMM_CFG_TRANSPORT_MTU_SIZE];
static unsigned char slave_tx_buff[ECOMM_CFG_TRANSPORT_MTU_SIZE];

static void _spi_device_gpio_irq(enum HAL_GPIO_PIN_T pin)
{
    eplatform_logd("spi_device_gpio_irq:pin=%d", pin);
	if (pin == MASTER_TX_INDICATE_GPIO_PIN) {
        spi_device_run_state_machine(SPI_DEVICE_ACTION_RX_INDICATE);
	}
	else if (pin == MASTER_RX_OK_GPIO_PIN) {
		spi_device_run_state_machine(SPI_DEVICE_ACTION_TX_OK_CONFIRMED);
	}
#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
	else if (pin == MASTER_RX_NG_GPIO_PIN) {
		spi_device_run_state_machine(SPI_DEVICE_ACTION_TX_NG_CONFIRMED);
	}
#endif
}

int spi_device_open(void)
{
    unsigned int crc = 0;
    struct HAL_GPIO_IRQ_CFG_T gpiocfg;

    // spi
    hal_iomux_set_spi_slave();

    // share memory
    spi_shm->master_tx_address = (unsigned int)master_tx_buff;
    spi_shm->master_tx_len = sizeof(master_tx_buff);
    spi_shm->slave_tx_address = (unsigned int)slave_tx_buff;
    spi_shm->slave_tx_len = sizeof(slave_tx_buff);
    crc = eplatform_crc32(0, (unsigned char *)spi_shm, sizeof(*spi_shm)-4);
    spi_shm->crc = crc;

    *((volatile unsigned int *)BEST_SHARE_MEMORY_ADDRESS_POINTER) = (unsigned int)spi_shm;

    // gpio
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_trigger_master_pinmux[] = {
        {MASTER_TX_INDICATE_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {MASTER_RX_OK_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
        {MASTER_RX_NG_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
#endif
        {SLAVE_TX_INDICATE_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {SLAVE_RX_OK_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
#if defined(SPI_DEVICE_MASTER_RECV_NG_SIGNAL)
        {SLAVE_RX_NG_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(gpio_trigger_master_pinmux, ARRAY_SIZE(gpio_trigger_master_pinmux));

    // output pin
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLAVE_TX_INDICATE_GPIO_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLAVE_RX_OK_GPIO_PIN, HAL_GPIO_DIR_OUT, 0);
#if defined(SPI_DEVICE_MASTER_RECV_NG_SIGNAL)
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLAVE_RX_NG_GPIO_PIN, HAL_GPIO_DIR_OUT, 0);
#endif

    // input pin
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)MASTER_TX_INDICATE_GPIO_PIN, HAL_GPIO_DIR_IN, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)MASTER_RX_OK_GPIO_PIN, HAL_GPIO_DIR_IN, 1);
#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)MASTER_RX_NG_GPIO_PIN, HAL_GPIO_DIR_IN, 1);
#endif

    gpiocfg.irq_enable = true;
    gpiocfg.irq_debounce = false;
    gpiocfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    gpiocfg.irq_handler = _spi_device_gpio_irq;
    gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
    hal_gpio_setup_irq(MASTER_TX_INDICATE_GPIO_PIN, &gpiocfg);
    hal_gpio_setup_irq(MASTER_RX_OK_GPIO_PIN, &gpiocfg);
#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
    hal_gpio_setup_irq(MASTER_RX_NG_GPIO_PIN, &gpiocfg);
#endif

    eplatform_logv("bes_spi_slave_open:share_address_content=0x%x,crc=0x%x",
        *((volatile unsigned int *)BEST_SHARE_MEMORY_ADDRESS_POINTER), crc);

    return 0;
}

int spi_device_close(void)
{
    return 0;
}

void spi_device_signal_tx_indicate(char set)
{
    eplatform_logv("spi_signal_tx_indicate:set=%d", set);
	if (set)
		hal_gpio_pin_set(SLAVE_TX_INDICATE_GPIO_PIN);
	else
		hal_gpio_pin_clr(SLAVE_TX_INDICATE_GPIO_PIN);
}

void spi_device_signal_rx_ok(char set)
{
    eplatform_logv("spi_signal_rx_ok:set=%d", set);

	if (set)
		hal_gpio_pin_set(SLAVE_RX_OK_GPIO_PIN);
	else
		hal_gpio_pin_clr(SLAVE_RX_OK_GPIO_PIN);
}

void spi_device_signal_rx_ng(char set)
{
#if defined(SPI_DEVICE_MASTER_RECV_NG_SIGNAL)
    eplatform_logv("spi_signal_rx_ng:set=%d", set);
	if (set)
		hal_gpio_pin_set(SLAVE_RX_NG_GPIO_PIN);
	else
		hal_gpio_pin_clr(SLAVE_RX_NG_GPIO_PIN);
#endif
}

void spi_device_read(unsigned char *buf, unsigned int buf_len)
{
	memcpy(buf, (void *)spi_shm->master_tx_address, buf_len);
}

void spi_device_write(unsigned char *buf, unsigned int buf_len)
{
	memcpy((void *)spi_shm->slave_tx_address, buf, buf_len);
}

#endif /* ECOMM_TRANSPORT_BES_SPI_SLAVE */
