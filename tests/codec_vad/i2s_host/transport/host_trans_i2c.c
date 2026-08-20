/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifdef HOST_TRANS_I2C
#include <string.h>
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_i2c.h"
#include "host_trans_i2c.h"

/* I2C slave device address */
#define I2C_SLV_DEV_ADDR (0x31)

/* I2C speed */
#ifdef MST_I2C_SPEED_HZ
#define I2C_ITF_SPEED_HZ MST_I2C_SPEED_HZ
#else
#define I2C_ITF_SPEED_HZ 100000
#endif
/*
 * Hardware I2C Driver
 ********************************************************************
 */

static enum HAL_I2C_ID_T hw_i2c_id = HAL_I2C_ID_0;

static uint8_t hw_i2c_addr = I2C_SLV_DEV_ADDR;
static uint32_t hw_i2c_speed_hz = I2C_ITF_SPEED_HZ;

void mst_i2c_setup_speed(uint32_t speed_hz)
{
    hw_i2c_speed_hz = speed_hz;
    TRACE(1,"%s: speed=%d", __func__, speed_hz);
}

void mst_i2c_set_chip_addr(uint8_t addr)
{
    hw_i2c_addr = addr;
    TRACE(1,"%s: addr=%x", __func__, addr);
}

#ifdef I2C1_PIN_NEW_CONFIG
static void i2c1_pin_init(void)
{
    uint32_t regval;
#if defined(CHIP_BEST2300P)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
        {HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_I2C_M1_SCL, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLUP_ENALBE},
        {HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_I2C_M1_SDA, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLUP_ENALBE},
//        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENALBE},
//        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENALBE},
    };
#elif defined(CHIP_BEST1501)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
        {HAL_IOMUX_PIN_P0_6,HAL_IOMUX_FUNC_MCU_I2C_M1_SCL,HAL_IOMUX_PIN_VOLTAGE_MEM,HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_7,HAL_IOMUX_FUNC_MCU_I2C_M1_SDA,HAL_IOMUX_PIN_VOLTAGE_MEM,HAL_IOMUX_PIN_PULLUP_ENABLE},
    };
#else
#error "unsupported CHIP for I2C1 iomux config"
#endif

    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));

    regval = *(volatile uint32_t *)0x40086050;
    regval |=(1<<4);
    *(volatile uint32_t *)0x40086050 = regval;
    //iomux->REG_050 |= IOMUX_I2C1_M_SEL_GPIO;
}
#endif
/*
 * i2c_pin_init - initialize i2c two pins: scl, sda
 */

static void i2c_pin_init(void)
{
    if (hw_i2c_id == HAL_I2C_ID_0) {
        hal_iomux_set_i2c0();
    } else {
#ifdef I2C1_PIN_NEW_CONFIG
        i2c1_pin_init();
#else
        hal_iomux_set_i2c1();
#endif
    }
}

/*
 * i2c_hw_init - initialize i2c hardware module
 */

static void i2c_hw_init(void)
{
    int r;
    struct HAL_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(cfg));

    cfg.mode = HAL_I2C_API_MODE_SIMPLE;
    cfg.use_dma = 0;
    cfg.use_sync = 1;
    cfg.speed = hw_i2c_speed_hz;
    cfg.as_master = 1;

    r = hal_i2c_open(hw_i2c_id, &cfg);
    if (r) {
        TRACE(1,"%s: open failed %d", __func__, r);
        return;
    }
    TRACE(1,"%s: done", __func__);
}

/*
 * i2c_hw_send - send data to i2c interface
 *
 * txbuf: The data buffer will be sent out
 * txlen: The data length whill be sent
 *
 * return: fail(-1) success(0)
 */

int i2c_hw_send(uint8_t *txbuf, uint16_t txlen)
{
    return hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf, txlen, NULL,
                                                        true, true, false);
}


/*
 * i2c_hw_recv - receive data frome i2c interface
 *
 * txbuf: The data buffer will be sent out
 * txlen: The data length whill be sent
 * rxbuf: The data buffer will be received from
 * rxlen: The data length whill be received
 *
 * return: fail(-1) success(0)
 */

int i2c_hw_recv(uint8_t *txbuf, uint16_t txlen,
    uint8_t *rxbuf, uint16_t rxlen)
{
    int ret;

    ret = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf, txlen, NULL,
                                                        true, false, false);
    if (ret) {
        TRACE(1,"%s: mst_write failed: ret=%x", __func__, ret);
        return ret;
    }
    return hal_i2c_mst_read(hw_i2c_id, hw_i2c_addr, rxbuf, rxlen, NULL,
                                                        true, true, false);
}

/*
 * i2c_delay_ms - delay miilisecond
 *
 * ms: value to delay millisecond
 */

void i2c_delay_ms(uint32_t ms)
{
    hal_sys_timer_delay(MS_TO_TICKS(ms));
}

/*
 * Master I2C Driver
 ********************************************************************
 */

/*
 * mst_i2c_init - master i2c initialization
 */

void mst_i2c_init(void)
{
    i2c_pin_init();
    i2c_hw_init();
    TRACE(1,"%s: done", __func__);
}

int mst_i2c_write8(uint8_t addr, uint8_t val)
{
    uint8_t txbuf[8];
    uint16_t txlen = 0;
    int r;

//    TRACE(1,"i2c wr8: [%02x]=%02x", addr, val);

    txbuf[txlen++] = 0xFF & addr;
    txbuf[txlen++] = 0xFF & val;
    r = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf, txlen, NULL,
                                                    true, true, false);
    if (r) {
        TRACE(1,"%s: write addr failed %x", __func__, r);
        return r;
    }
    return 0;
}

int mst_i2c_read8(uint8_t addr, uint8_t *val)
{
    uint8_t txbuf[8], rxbuf[8] = {0};
    uint16_t txlen = 0, rxlen = 0;
    uint32_t tmp;
    int r;

    txbuf[txlen++] = 0xFF & (addr);

    rxlen = 1;
    r = i2c_hw_recv(txbuf, txlen, rxbuf, rxlen);
    if (r) {
        TRACE(1,"%s: failed %x", __func__, r);
        return r;
    }
    tmp = rxbuf[0];
    *val = tmp;

//    TRACE(1,"i2c rd32: [%08x]=%08x", addr, *val);
    return 0;
}


/*
 * mst_i2c_write32 - write one word to i2c interface
 *
 * addr: The memory/register address will be written to
 * val:  The value will written to
 *
 * return: fail(!0) success(0)
 */

int mst_i2c_write32(uint32_t addr, uint32_t val)
{
    uint8_t txbuf[8];
    uint16_t txlen = 0;
    int r;

    if (addr & 0x3) {
        addr &= ~0x3; //4B aligned
    }

#ifdef MST_I2C_DEBUG
    TRACE(1,"I2C:WRITE32: [%08x]=%08x", addr, val);
#endif

    /*
     * Write address into memory
     * [ST][A3][A2][A1][A0]
     * ST: start bit
     * A3: address[31:24]
     * A2: address[23:16]
     * A1: address[15:8]
     * A0: address[7:0]
     */
    txlen = 0;
    txbuf[txlen++] = 0xFF & (addr>>24);
    txbuf[txlen++] = 0xFF & (addr>>16);
    txbuf[txlen++] = 0xFF & (addr>>8);
    txbuf[txlen++] = 0xFF & (addr);
    r = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf, txlen, NULL, true, false, false);
    ASSERT(r==0,"[%s]: write addr failed %x", __func__, r);

    /*
     * Write data into memory
     * [RS][D3][D2][D1][D0][SP]
     * RS: restart bit
     * D3: data[31:24]
     * D2: data[23:16]
     * D1: data[15:8]
     * D0: data[7:0]
     * SP: stop bit
     */
    txlen = 0;
    txbuf[txlen++] = 0xFF & (val>>24);
    txbuf[txlen++] = 0xFF & (val>>16);
    txbuf[txlen++] = 0xFF & (val>>8);
    txbuf[txlen++] = 0xFF & (val);
    r = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf, txlen, NULL, true, true, false);
    ASSERT(r==0,"[%s]: write data failed %x", __func__, r);
    return 0;
}


int mst_i2c_write32_array(uint32_t addr, const uint32_t *pbuf, uint32_t word_size)
{
#define MST_I2C_DATA_SIZE (64)
#define MST_I2C_ADDR_SIZE (4)
#define MST_I2C_BUFF_SIZE (MST_I2C_ADDR_SIZE + MST_I2C_DATA_SIZE)

    int r;
    uint32_t i, j, v, len;
    uint32_t *src;
    uint32_t blk_size = MST_I2C_DATA_SIZE;
    uint32_t blk_cnt = word_size * 4 / blk_size;
    uint32_t remain = word_size * 4 % blk_size;

    uint8_t txbuf[MST_I2C_BUFF_SIZE];

    /*
     *must aligned to 4bytes;
     */
    if ((addr & 0x3) || ((uint32_t)pbuf & 0x3)) {
        ASSERT(0, "[%s]: Bad param: addr=%x, pbuf=%x", __func__, addr, (int)pbuf);
    }
    TRACE(1, "[%s]: addr=%x, pbuf=%x, word_size=%d", __func__, addr, (int)pbuf, word_size);

    TRACE(1, "I2C WRITE START ...");
    src = (uint32_t *)pbuf;
    for (i = 0; i < blk_cnt; i++) {
        len = 0;
        txbuf[len++] = 0xFF & (addr>>24);
        txbuf[len++] = 0xFF & (addr>>16);
        txbuf[len++] = 0xFF & (addr>>8);
        txbuf[len++] = 0xFF & (addr);
        for (j = 0; j < blk_size; j += 4) {
            v = *src++;
            txbuf[len++] = 0xFF & (v >> 24);
            txbuf[len++] = 0xFF & (v >> 16);
            txbuf[len++] = 0xFF & (v >> 8);
            txbuf[len++] = 0xFF & (v);
        }
#ifdef MST_I2C_DEBUG
        TRACE(1, "I2C:BLK WR: addr=0x%x, blk_size=0x%x", addr, blk_size);
#endif
        addr += blk_size;

        //write address, restart=1, stop=0
        r = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf, 4, NULL, true, false, false);
        ASSERT(r == 0, "[%s]: write addr error, r=%d", __func__, r);

        //write N data, restart=1, stop=1
        r = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf + 4, len - 4 , NULL, true, true, false);
        ASSERT(r == 0, "[%s]: write data error, r=%d", __func__, r);
    }
    for (i = 0; i < remain; i += 4) {
        len = 0;
        txbuf[len++] = 0xFF & (addr>>24);
        txbuf[len++] = 0xFF & (addr>>16);
        txbuf[len++] = 0xFF & (addr>>8);
        txbuf[len++] = 0xFF & (addr);

        v = *src++;
        txbuf[len++] = 0xFF & (v >> 24);
        txbuf[len++] = 0xFF & (v >> 16);
        txbuf[len++] = 0xFF & (v >> 8);
        txbuf[len++] = 0xFF & (v);
#ifdef MST_I2C_DEBUG
        TRACE(1, "I2C:WR 4B: addr=0x%x", addr);
#endif
        //write address, restart=1, stop=0
        r = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf, 4, NULL, true, false, false);
        ASSERT(r == 0, "[%s]: write addr error, r=%d", __func__, r);

        //write N data, restart=1, stop=1
        r = hal_i2c_mst_write(hw_i2c_id, hw_i2c_addr, txbuf + 4, len - 4 , NULL, true, true, false);
        ASSERT(r == 0, "[%s]: write data error, r=%d", __func__, r);

        addr += 4;
    }
    TRACE(1, "I2C WRITE DONE");
    return 0;
}
/*
 * mst_i2c_read32 - read one word from i2c interface
 *
 * addr: The memory/register address will be read from
 * val:  The value will be read from
 *
 * return: fail(!0) success(0)
 */

int mst_i2c_read32(uint32_t addr, uint32_t *val)
{
    uint8_t txbuf[8], rxbuf[8] = {0};
    uint16_t txlen = 0, rxlen = 0;
    uint32_t tmp;
    int r;

    txbuf[txlen++] = 0xFF & (addr>>24);
    txbuf[txlen++] = 0xFF & (addr>>16);
    txbuf[txlen++] = 0xFF & (addr>>8);
    txbuf[txlen++] = 0xFF & (addr);

    rxlen = 8;
    r = i2c_hw_recv(txbuf, txlen, rxbuf, rxlen);
    if (r) {
        TRACE(1,"%s: failed %x", __func__, r);
        return r;
    }
    tmp = (rxbuf[0]<<24) | (rxbuf[1]<<16) | (rxbuf[2]<<8) | (rxbuf[3]);
    *val = tmp;

//    TRACE(1,"i2c rd32: [%08x]=%08x", addr, *val);
    return 0;
}

/*
static void dump_data(uint8_t *buf)
{
    int i;
    for (i = 0; i < 256; i += 8) {
        TRACE(1,"%x %x %x %x %x %x %x %x",buf[i], buf[i + 1], buf[i + 2], buf[i + 3],
                                buf[i + 4], buf[i + 5], buf[i + 6], buf[i + 7]);
    }
}
*/

int mst_i2c_read32_array(uint32_t addr, uint32_t *pbuf, uint32_t size)
{
    uint32_t * tmp_buf = pbuf;
    uint32_t val;
    int r;

    for (int i = 0; i < size / 4; i++){
        r = mst_i2c_read32(addr + 4*i, &val);
        if (r) {
            TRACE(1,"%s: failed %x", __func__, r);
            return r;
        }
        *tmp_buf = val;
        tmp_buf++;
    }

    /* dump_data((uint8_t *)pbuf); */
    return 0;
}

/*
 * Check the slave device
 */
int i2c_device_check(uint32_t start_addr, uint32_t orign_val)
{
#define I2C_MARK_VAL 0x12345678
#define I2C_TEST_CNT1 1
    uint32_t i, addr;
    uint32_t rxbuf[I2C_TEST_CNT1];
    uint32_t txbuf[I2C_TEST_CNT1];

    TRACE(1,"%s: start " ,__func__);

    txbuf[0] = I2C_MARK_VAL;

    addr = start_addr;
    for (i = 0; i < I2C_TEST_CNT1; i++) {
        mst_i2c_write32(addr, txbuf[i]);
        addr+=4;
    }
    i2c_delay_ms(5);

    addr = start_addr;
    for(i = 0; i < I2C_TEST_CNT1; i++) {
        mst_i2c_read32(addr, &rxbuf[i]);
        addr+=4;
    }

    addr = start_addr;
    for(i = 0; i < I2C_TEST_CNT1; i++) {
        if (rxbuf[i] != txbuf[i]) {
            TRACE(1,"data error at [%08x] = %08x, should be %08x",
                addr, rxbuf[i], txbuf[i]);
            return -1;
        }
        addr+=4;
    }

    TRACE(1,"%s: done !!!" ,__func__);
    return 0;
}

#endif
