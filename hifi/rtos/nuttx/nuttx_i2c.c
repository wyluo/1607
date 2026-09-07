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
#include <nuttx/config.h>

#ifdef CONFIG_I2C

#include "plat_types.h"

#include "string.h"
#include "hal_trace.h"
#include "hal_i2c.h"
#include "plat_addr_map.h"

#if !defined(CONFIG_SCL_SDA_DEFINED_AT_DDK)
#include CHIP_SPECIFIC_HDR(hal_iomux)
#include CHIP_SPECIFIC_HDR(reg_iomux)

#if !defined(CHIP_BEST1600)
static struct IOMUX_T * const iomux = (struct IOMUX_T *)IOMUX_BASE;
#endif

void bes_hal_i2c_init(uint8_t id, uint8_t scl_pin, uint8_t sda_pin)
{
#if defined(CHIP_BEST1600)
    if (id == HAL_I2C_ID_0)
        hal_iomux_set_i2c0();
#ifdef I2C1_BASE
    else if (id == HAL_I2C_ID_1)
        hal_iomux_set_i2c1();
#endif
#ifdef I2C2_BASE
    else if (id == HAL_I2C_ID_2)
        hal_iomux_set_i2c2();
#endif
#ifdef I2C3_BASE
    else if (id == HAL_I2C_ID_3)
        hal_iomux_set_i2c3();
#endif
#ifdef I2C4_BASE
    else if (id == HAL_I2C_ID_4)
        hal_iomux_set_i2c4();
#endif
#else /* !CHIP_BEST1600 */
#if !defined(CHIP_SUBSYS_SENS)
    uint32_t i2c_iomux_v = 0;
    if (id == HAL_I2C_ID_0)
        i2c_iomux_v = IOMUX_I2C0_M_SEL_GPIO;
#ifdef I2C1_BASE
    else if (id == HAL_I2C_ID_1)
        i2c_iomux_v = IOMUX_I2C1_M_SEL_GPIO;
#endif
#ifdef I2C2_BASE
    else if (id == HAL_I2C_ID_2)
        i2c_iomux_v = IOMUX_I2C2_M_SEL_GPIO;
#endif
#ifdef I2C3_BASE
    else if (id == HAL_I2C_ID_3)
        i2c_iomux_v = IOMUX_I2C3_M_SEL_GPIO;
#endif
    iomux->REG_050 |= i2c_iomux_v;
#endif
#endif /* CHIP_BEST1600 */
}
#endif

/* simple mode APIs */
uint32_t bes_hal_i2c_open(uint8_t id, uint32_t speed)
{
    struct HAL_I2C_CONFIG_T cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.mode = 1;
    cfg.use_dma = 1;
    cfg.use_sync = 1;
    cfg.speed = speed;
    cfg.as_master = 1;
    if (id >= HAL_I2C_ID_0 && id < HAL_I2C_ID_NUM)
        return hal_i2c_open(id, &cfg);
    return -1;
}

uint32_t bes_hal_i2c_close(uint8_t id)
{
    return hal_i2c_close((enum HAL_I2C_ID_T)id);
}

uint32_t bes_hal_i2c_read(uint8_t id, uint32_t dev_addr,
                          uint8_t *buf, uint32_t len, uint32_t *act_read,
                          uint32_t restart, uint32_t stop, uint32_t yield)
{
    return hal_i2c_mst_read((enum HAL_I2C_ID_T)id, dev_addr,
                          buf, len, act_read,
                          restart, stop, yield);
}

uint32_t bes_hal_i2c_write(uint8_t id, uint32_t dev_addr,
                           const uint8_t *buf, uint32_t len, uint32_t *act_write,
                           uint32_t restart, uint32_t stop, uint32_t yield)
{
    return hal_i2c_mst_write((enum HAL_I2C_ID_T) id, dev_addr,
                           buf, len, act_write,
                           restart, stop, yield);
}

/* task mode APIs */
uint32_t bes_hal_i2c_task_open(uint8_t id, uint32_t speed)
{
    struct HAL_I2C_CONFIG_T cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.mode = 0;
    cfg.use_dma = 1;
    cfg.use_sync = 1;
    cfg.speed = speed;
    cfg.as_master = 1;
    if (id >= HAL_I2C_ID_0 && id < HAL_I2C_ID_NUM)
        hal_i2c_task_open((enum HAL_I2C_ID_T)id, HAL_I2C_TASK_USER_0, &cfg);
    return -1;
}

uint32_t bes_hal_i2c_task_close(uint8_t id)
{
    return hal_i2c_task_close((enum HAL_I2C_ID_T)id, HAL_I2C_TASK_USER_0);
}

typedef void (*NUTTX_I2C_TRANSFER_HANDLER_T)(uint8_t port_id, uint32_t status);
uint32_t bes_hal_i2c_task_recv(uint8_t id, uint32_t dev_addr, const uint8_t *wbuf, uint32_t wlen,
                               uint8_t *rbuf, uint16_t rlen, NUTTX_I2C_TRANSFER_HANDLER_T handler)
{
    return hal_i2c_task_recv((enum HAL_I2C_ID_T)id, dev_addr, wbuf, wlen, rbuf, rlen, 0, (HAL_I2C_TRANSFER_HANDLER_T)handler);
}

uint32_t bes_hal_i2c_task_send(uint8_t id, uint32_t dev_addr, const uint8_t *wbuf, uint32_t wlen,
                               NUTTX_I2C_TRANSFER_HANDLER_T handler)
{
    return hal_i2c_task_send((enum HAL_I2C_ID_T)id, dev_addr, wbuf, wlen, 0, (HAL_I2C_TRANSFER_HANDLER_T)handler);
}

/* gpio mode APIs */
int bes_hal_gpio_i2c_open(void *cfg)
{
    return hal_gpio_i2c_open((struct HAL_GPIO_I2C_CONFIG_T *)cfg);
}

int bes_hal_gpio_i2c_close(void *cfg)
{
    return hal_gpio_i2c_close((struct HAL_GPIO_I2C_CONFIG_T *)cfg);
}

uint32_t bes_hal_gpio_i2c_send(void *cfg, uint32_t device_addr, const uint8_t *tx_buf, uint16_t tx_len)
{
    return hal_gpio_i2c_simple_send((struct HAL_GPIO_I2C_CONFIG_T *)cfg, device_addr, tx_buf, tx_len);
}

uint32_t bes_hal_gpio_i2c_recv(void *cfg, uint32_t device_addr, uint8_t *rx_buf, uint16_t rx_len)
{
    return hal_gpio_i2c_simple_recv((struct HAL_GPIO_I2C_CONFIG_T *)cfg, device_addr, NULL, 0, rx_buf, rx_len);
}
#endif
