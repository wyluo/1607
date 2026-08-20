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
#ifdef HOST_TRANS_SPI
#include <string.h>
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_spi.h"
#include "host_trans_spi.h"
#include "board_config.h"

//#define MST_SPI_DEBUG

//#define SPI_TX_32BIT_WORKAROUND

#ifndef MST_SPI_SPEED_HZ
#define MST_SPI_SPEED_HZ 1000000
#endif

#if defined(CHIP_BEST2300P)
#define MST_SPI1_USED
#else
#define MST_SPI0_USED
#endif

static uint32_t spi_speed_hz = MST_SPI_SPEED_HZ;

////////////////////////////////// HW SPI Driver ///////////////////////////

void spi_test_gpio_pulse(void)
{
#define GPIO_TST_PIN HAL_GPIO_PIN_P1_4 //
//#define GPIO_TST_PIN HAL_GPIO_PIN_P9_2 //[50020000]18
//#define GPIO_TST_PIN HAL_GPIO_PIN_P9_3 //[50020000]19
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP iomux_pin[] = {
        {GPIO_TST_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(iomux_pin, ARRAY_SIZE(iomux_pin));
    hal_gpio_pin_set_dir(GPIO_TST_PIN, HAL_GPIO_DIR_OUT, 0);
    while (1) {
        hal_gpio_pin_set(GPIO_TST_PIN);
        hal_sys_timer_delay(MS_TO_TICKS(4));
        hal_gpio_pin_clr(GPIO_TST_PIN);
        hal_sys_timer_delay(MS_TO_TICKS(4));
    }
}

void spi_pin_init(void)
{
#if defined(CHIP_BEST2300P)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[4] = {
        {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_SPILCD_DI0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_SPILCD_DIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_SPILCD_CS0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_SPILCD_CLK, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux_spi_4wire, ARRAY_SIZE(pinmux_spi_4wire));
#elif defined(CHIP_BEST1501)
#if 0
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[4] = {
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_MCU_SPI_CLK, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_MCU_SPI_CS0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_MCU_SPI_DI0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_MCU_SPI_DIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };
#else
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[4] = {
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_MCU_SPI_CLK, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_MCU_SPI_CS0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_MCU_SPI_DI0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_MCU_SPI_DIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };
#endif
    hal_iomux_init(pinmux_spi_4wire, ARRAY_SIZE(pinmux_spi_4wire));
#elif defined(CHIP_BEST2003)
#if 0
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[4] = {
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_SPI_CLK, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_SPI_CS0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_SPI_DI0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_SPI_DIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };
#else
//    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[4] = {
//        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_SPI_DI0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
//        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_SPI_CLK, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
//        {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_SPI_CS0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
//        {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_SPI_DIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
//    };
#endif
//    hal_iomux_init(pinmux_spi_4wire, ARRAY_SIZE(pinmux_spi_4wire));
    hal_iomux_set_spi();
#elif defined(CHIP_BEST1600)
    hal_iomux_set_spi();
#elif defined(CHIP_BEST1501P)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[4] = {
        {DEV_SPI_CLK_PIN,  HAL_IOMUX_FUNC_MCU_SPI_CLK, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {DEV_SPI_CS_PIN,   HAL_IOMUX_FUNC_MCU_SPI_CS0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {DEV_SPI_MISO_PIN, HAL_IOMUX_FUNC_MCU_SPI_DI0, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {DEV_SPI_MOSI_PIN, HAL_IOMUX_FUNC_MCU_SPI_DIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux_spi_4wire, ARRAY_SIZE(pinmux_spi_4wire));
#if 0
    hal_iomux_set_io_drv(HAL_IOMUX_PIN_P1_4, 3);
    hal_iomux_set_io_drv(HAL_IOMUX_PIN_P1_5, 3);
    hal_iomux_set_io_drv(HAL_IOMUX_PIN_P1_6, 3);
    hal_iomux_set_io_drv(HAL_IOMUX_PIN_P1_7, 3);
#endif
#else
#error "unsuport SPI iomux"
#endif
}

extern uint32_t spi_tx_32bit_en;

void spi_hw_init(void)
{
   static struct HAL_SPI_CFG_T lcdcfg = {
       .rate = MST_SPI_SPEED_HZ,
       .clk_delay_half = true,
       .clk_polarity = true,
       .slave = false,
       .dma_rx = false,
       .dma_tx = false,
       .rx_sep_line = false,
       .cs = 0,
       .tx_bits = 32,
       .rx_bits = 32,
    };
    lcdcfg.rate = spi_speed_hz;

    TRACE(1,"%s: spi speed: %d Hz", __func__, spi_speed_hz);

#if defined(CHIP_BEST1501P) && defined(SPI_TX_32BIT_WORKAROUND)
    spi_tx_32bit_en = 1;
#endif

#ifdef MST_SPI1_USED
    hal_spilcd_open((const struct HAL_SPI_CFG_T *)&lcdcfg);
#else
    hal_spi_open((const struct HAL_SPI_CFG_T *)&lcdcfg);
#endif
}

static int spi_hw_send(const void *pd, uint32_t len)
{
#ifdef MST_SPI1_USED
    return hal_spilcd_send(pd, len);
#else
    return hal_spi_send(pd, len);
#endif
}

static int spi_hw_recv(const void *cmd, void *rxbuf, uint32_t len)
{
#ifdef MST_SPI1_USED
    return hal_spilcd_recv(cmd, rxbuf, len);
#else
    return hal_spi_recv(cmd, rxbuf, len);
#endif
}

/////////////////////////// Master SPI Driver ///////////////////////////
#define MST_SPI_BUF_SIZE (1024 * 4)
static uint8_t mst_spi_buf[MST_SPI_BUF_SIZE + 4] __attribute__ ((aligned(4)));

#define MST_SPI_WR (0<<30)
#define MST_SPI_RD (1<<30)

#define MST_SPI_ADDR_WR(a) (((a)>>2)|MST_SPI_WR)
#define MST_SPI_ADDR_RD(a) (((a)>>2)|MST_SPI_RD)
#define MST_SPI_DUMMY_DATA (0xDEADBEEF)

void mst_spi_setup_speed(uint32_t hz)
{
    spi_speed_hz = hz;
    TRACE(1,"%s: spi_speed_hz=%d hz", __func__, hz);
}

void mst_spi_set_chip_addr(uint8_t addr)
{
}

void mst_spi_init(void)
{
    spi_pin_init();
    spi_hw_init();
    TRACE(1,"%s: done", __func__);
}

void mst_spi_deinit(void)
{
#ifdef MST_SPI1_USED
    hal_spilcd_close(0);
#else
    hal_spi_close(0);
#endif
}

int mst_spi_write32(uint32_t addr, uint32_t val)
{
    uint32_t txbuf[4];
    int ret;

    txbuf[0] = MST_SPI_ADDR_WR(addr);
    txbuf[1] = val;

#ifdef MST_SPI_DEBUG
    TRACE(1,"SPI:WRITE32-Tx:addr=%08x,val=%08x,txbuf=[%08x %08x]", addr, val, txbuf[0], txbuf[1]);
#endif

    ret = spi_hw_send((const void *)txbuf,2*4);
    if (ret) {
        TRACE(1,"%s: failed %d", __func__, ret);
        return ret;
    }

    return 0;
}

int mst_spi_read32(uint32_t addr, uint32_t *val)
{
    uint32_t txbuf[4];
    uint32_t rxbuf[4]={0};
    int ret;

    txbuf[0] = MST_SPI_ADDR_RD(addr);
    txbuf[1] = MST_SPI_DUMMY_DATA;
    txbuf[2] = MST_SPI_DUMMY_DATA;

#ifdef MST_SPI_DEBUG
    TRACE(0, "SPI:READ32-Tx: addr=%08x,txbuf=[%08x %08x %08x]", addr, txbuf[0], txbuf[1], txbuf[2]);
#endif

    ret = spi_hw_recv((const void *)txbuf, (void *)rxbuf, 3*4);
    if (ret) {
        TRACE(1,"%s: recv data fail %d", __func__, ret);
        return ret;
    }
    *val = rxbuf[2];

#ifdef MST_SPI_DEBUG
    TRACE(0, "SPI:READ32-Rx: addr=%08x,rxbuf=[%08x %08x %08x],val=%08x", addr, rxbuf[0], rxbuf[1], rxbuf[2], *val);
#endif

    return 0;
}

int mst_spi_read16(uint32_t addr, uint16_t *val)
{
    int ret = 0;
    uint32_t waddr = addr & (~3);
    uint32_t wval = 0;

    ret = mst_spi_read32(waddr, &wval);
    if (ret) {
        return ret;
    }
    if (addr & 2) {
        wval = wval >> 16;
    } else {
        wval = (wval << 16) >> 16;
    }
    if (val) {
        *val = (uint16_t)wval;
    }
    return ret;
}

int mst_spi_read8(uint32_t addr, uint8_t *val)
{
    int ret = 0;
    uint32_t waddr = addr & (~3);
    uint32_t wval = 0;

    ret = mst_spi_read32(waddr, &wval);
    if (ret) {
        return ret;
    }
    addr &= 3;
    if (addr == 0) {
        wval = wval & 0xFF;
    } else if (addr == 1) {
        wval = (wval >> 8) & 0xFF;
    } else if (addr == 2) {
        wval = (wval >> 16) & 0xFF;
    } else if (addr == 3) {
        wval = (wval >> 24) & 0xFF;
    }
    if (val) {
        *val = (uint8_t)wval;
    }
    return ret;
}

int mst_spi_write16(uint32_t addr, uint16_t val)
{
    uint32_t waddr = addr & (~3);
    uint32_t wval = 0;
    uint32_t tval = val;
    int ret = 0;

    ret = mst_spi_read32(waddr, &wval);
    if (ret) {
        return ret;
    }
    if (addr & 2) {
        wval = ((wval << 16) >> 16) | (tval << 16);
    } else {
        wval = ((wval >> 16) << 16) | tval;
    }
    ret = mst_spi_write32(waddr, wval);
    if (ret) {
        return ret;
    }
    return ret;
}

int mst_spi_write8(uint32_t addr, uint8_t val)
{
    uint32_t waddr = addr & (~3);
    uint32_t wval = 0;
    uint32_t tval = val;
    int ret = 0;

    ret = mst_spi_read32(waddr, &wval);
    if (ret) {
        return ret;
    }
    addr &= 3;
    if (addr == 0) {
        wval = (wval & 0xFFFFFF00) | (tval << 0);
    } else if (addr == 1) {
        wval = (wval & 0xFFFF00FF) | (tval << 8);
    } else if (addr == 2) {
        wval = (wval & 0xFF00FFFF) | (tval << 16);
    } else if (addr == 3) {
        wval = (wval & 0x00FFFFFF) | (tval << 24);
    }
    ret = mst_spi_write32(waddr, wval);
    if (ret) {
        return ret;
    }
    return ret;
}

int mst_spi_write32_array(uint32_t addr, const uint32_t *pbuf, uint32_t word_size)
{
    uint32_t *txbuf = (uint32_t *)mst_spi_buf;
    const uint32_t *pdata = pbuf;
    uint32_t block, last, i, b_size;
    int r;

    b_size  = MST_SPI_BUF_SIZE;
    block = (word_size * 4) / b_size;
    last  = (word_size * 4) % b_size;

    TRACE(1,"block size %d, word_size %d last  %d", b_size, word_size, last);
    for(i = 0; i < block; i++) {
        txbuf[0] = (addr>>2)|(0<<30);
        memcpy((void *)&txbuf[1], (void *)pdata, b_size);
        r = spi_hw_send((const void *)txbuf, b_size + 4);
        if (r) {
            TRACE(1,"block spi wr error:addr=%08x,block=%d,size=%d",addr,i,b_size);
            return -1;
        }
        TRACE(1,"block spi wr: addr=%08x,block=%4d,size=%4d", addr, i, b_size);
        addr  += b_size;
        pdata += b_size/4;
    }
    if (last) {
        txbuf[0] = (addr>>2)|(0<<1);
        memcpy((void *)&txbuf[1], (void *)pdata, last);
        r = spi_hw_send((const void *)txbuf, last + 4);
        if (r) {
            TRACE(1,"last spi wr:addr=%08x,last=%4d",addr, last);
            return -2;
        }
        TRACE(1,"last spi wr: addr=%08x,last=%4d,", addr, last);
    }

    return 0;
}

int mst_spi_read32_array(uint32_t addr, uint32_t *pbuf, uint32_t word_size)
{
    int r;
    uint32_t *pd32 = (uint32_t *)pbuf, i;

    for(i = 0; i < word_size / 4; i++) {
        r = mst_spi_read32(addr, &pd32[i]);
        if (r) {
            TRACE(1,"%s: read [%x] failed", __func__, addr);
            return -1;
        }
        addr += 4;
    }
    return 0;
}

int mst_spi_rw32_test(void)
{
//#define SPI_RW_TEST_ADDR 0xFFFC0004
#define SPI_RW_TEST_ADDR 0x20000000
    static volatile uint32_t spi_tval = 1;

    uint32_t addr = SPI_RW_TEST_ADDR;
    uint32_t val = 0;
    int ret = 0;

    mst_spi_write32(addr, spi_tval);
    TRACE(0, "[SPI_WRITE]: [%x]=%x", addr, spi_tval);

    mst_spi_read32(addr, &val);
    TRACE(0, "[SPI_READ ]: [%x]=%x", addr, val);

    if (spi_tval == val) {
        TRACE(0, "[SPI_RW32_TEST]: SUCCESS");
    } else {
        TRACE(0, "[SPI_RW32_TEST]: ERROR");
        ret = -1;
    }

//    spi_tval++;

    return ret;
}

#endif

