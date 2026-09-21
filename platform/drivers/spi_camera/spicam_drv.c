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
#include "plat_addr_map.h"

#if defined (SPICAM0_BASE) && !defined (CAMERA_I2C_DEV_NULL)
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "hal_i2c.h"
#include "hal_gpio.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_spicam.h"
#include "hwtimer_list.h"
#include "spicam_drv.h"
#include "spicam_cfg.h"
#if defined (CAMERA_I2C_DEV_GC032A)
#include "spicam_gc032a.h"
#elif defined (CAMERA_I2C_DEV_GC0310)
#include "spicam_gc0310.h"
#elif defined (CAMERA_I2C_DEV_GC6133)
#include "spicam_gc6133.h"
#elif defined (CAMERA_I2C_DEV_OC0TB1B)
#include "spicam_oc0tb1b.h"
#elif defined (CAMERA_I2C_DEV_OS04E10)
#include "spicam_os04e10.h"
#endif

#define CAMERA_INFO(n, s, ...)     TRACE(n, "[INFO] " s, ##__VA_ARGS__)

#ifdef CAMERA_SENSOR_DEBUG
#define CAMERA_DEBUG(n, s, ...)     TRACE(n, "[DEBUG] " s, ##__VA_ARGS__)
#define CAMERA_ERROR(n, s, ...)     TRACE(n, "[ERROR] " s, ##__VA_ARGS__)
#define CAMERA_ASSERT(n, s, ...)    ASSERT(n, s , ##__VA_ARGS__)
#else
#define CAMERA_DEBUG(n, s, ...)     TRACE_DUMMY(n, s, ##__VA_ARGS__)
#define CAMERA_ERROR(n, s, ...)     TRACE_DUMMY(n, s , ##__VA_ARGS__)
#define CAMERA_ASSERT(n, s, ...)    ASSERT(n, s , ##__VA_ARGS__)
#endif

#ifndef CAMERA_I2C_DEV_SIM
static struct CAMERA_I2C_DEV camera_sensor_dev = {
    .name           = CAMERA_SENSOR_NAME,
    .bus            = CAMERA_SENSOR_I2C_ID,
    .dev_addr       = CAMERA_SENSOR_I2C_ADDR,
    .speed          = CAMERA_SENSOR_I2C_FREQ,
    .camera_init    = CAMERA_SENSOR_CFG(_Init_PowerOn),
    .camera_deinit  = CAMERA_SENSOR_CFG(_Deinit_PowerDown),
};

static int camera_i2c_open(void)
{
    struct HAL_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(cfg));

#ifdef CAMERA_SENSOR_I2C_TASK_MODE
    cfg.mode = HAL_I2C_API_MODE_TASK;
    cfg.use_dma = 1;
    cfg.use_sync = 1;
#else
    cfg.mode = HAL_I2C_API_MODE_SIMPLE;
    cfg.use_dma = 0;
    cfg.use_sync = 0;
#endif
    cfg.speed = camera_sensor_dev.speed;
    cfg.as_master = 1;

    return hal_i2c_open(camera_sensor_dev.bus, &cfg);
}

static int camera_i2c_close(void)
{
    return hal_i2c_close(camera_sensor_dev.bus);
}

static inline uint32_t get_sensor_reg_addr(uint32_t reg_len, uint8_t *reg_addr)
{
    if(reg_len == 0x1) {
        return (uint32_t)*reg_addr;
    } else if (reg_len == 0x2) {
        return (uint32_t)((*reg_addr << 8) | *(reg_addr + 1));
    } else {
        return 0xFFFFFFFF;
    }
}

static int camera_i2c_read(uint32_t dev_addr, uint8_t *reg_addr, uint32_t reg_len,
                           uint8_t *pd, uint32_t dlen)
{
    uint32_t ret = 0;
#ifdef CAMERA_SENSOR_I2C_TASK_MODE
    ret = hal_i2c_task_recv(camera_sensor_dev.bus, dev_addr, reg_addr, reg_len, pd, dlen, 0, NULL);
#else
    ret = hal_i2c_simple_recv(camera_sensor_dev.bus, dev_addr, reg_addr, reg_len, pd, dlen);
#endif
    hal_sys_timer_delay_us(10 * 1000);
    CAMERA_DEBUG(0, "%s, dev_addr=0x%02x, reg_addr=0x%x, pd:0x%02x, dlen:%d",
                    __func__, dev_addr, get_sensor_reg_addr(reg_len, reg_addr), (uint32_t)*pd, dlen);
    return ret;
}

static int camera_i2c_write(uint32_t dev_addr, uint8_t *reg_addr, uint32_t reg_len,
                            uint8_t *pd, uint32_t dlen)
{
    uint8_t txbuf[8];
    uint8_t reqlen = 0;

    if ((reg_addr == NULL) || (pd == NULL))
        return -1;
    memcpy(&txbuf[0], reg_addr, reg_len);
    memcpy(&txbuf[reg_len], pd, dlen);
    reqlen = reg_len + dlen;

    CAMERA_DEBUG(0, "%s, dev_addr:0x%02x, reg_addr:0x%x txdata:0x%02x, reqlen:%d",
                    __func__, dev_addr, get_sensor_reg_addr(reg_len, txbuf), (uint32_t)txbuf[reg_len], reqlen);

#ifdef CAMERA_SENSOR_I2C_TASK_MODE
    return hal_i2c_task_send(camera_sensor_dev.bus, dev_addr, txbuf, reqlen, 0, NULL);
#else
    return hal_i2c_simple_send(camera_sensor_dev.bus, dev_addr, txbuf, reqlen);
#endif
}

static int camerap_readreg(struct CAM_REG_T RegRead, uint8_t *pdata)
{
    uint8_t reg_addr[2] = {0};

    if (RegRead.RegByteNum == 0x1) {
        reg_addr[0] = RegRead.Addr_L;
    } else if (RegRead.RegByteNum == 0x2) {
        reg_addr[1] = RegRead.Addr_L;
        reg_addr[0] = RegRead.Addr_H;
    }

    return camera_i2c_read(camera_sensor_dev.dev_addr, (void *)&reg_addr, RegRead.RegByteNum, pdata, 1);
}

static uint32_t camerap_writereg(struct CAM_REG_T RegWrite)
{
    uint8_t reg_addr[4] = {0};

    if (RegWrite.RegByteNum == 0x1) {
        reg_addr[0] = RegWrite.Addr_L;
    } else if (RegWrite.RegByteNum == 0x2) {
        reg_addr[1] = RegWrite.Addr_L;
        reg_addr[0] = RegWrite.Addr_H;
    }

    return camera_i2c_write(camera_sensor_dev.dev_addr, (void *)reg_addr, RegWrite.RegByteNum, (void *)(&(RegWrite.Data)), 1);
}

static uint32_t camerap_sendrgseq(const struct CAM_REG_T *RegList, uint16_t len)
{
    uint16_t RegCount;
    uint32_t ret = 0;

    for (RegCount = 0; RegCount < len; ++RegCount) {
        ret = camerap_writereg(RegList[RegCount]);
        if (ret) {
            return ret;
        }
        hal_sys_timer_delay_us(10 * 1000);
    }
    return 0;
}

void get_cameraid(void)
{
    uint8_t pdata[1] = {0};
#if defined (CAMERA_I2C_DEV_GC6133) || defined (CAMERA_I2C_DEV_GC032A) || defined (CAMERA_I2C_DEV_GC0310)
    struct CAM_REG_T sensor_id = {0x01, 0xFF, 0xf0, 0x00};
#elif defined (CAMERA_I2C_DEV_OC0TB1B) || defined (CAMERA_I2C_DEV_OS04E10)
    struct CAM_REG_T sensor_id = {0x02, 0x30, 0x0C, 0x00};
#endif

#if defined (CAMERA_I2C_DEV_OC0TB1B) || defined (CAMERA_I2C_DEV_OS04E10)
    camera_sensor_dev.dev_addr = CAMERA_NORMAL_MODE;
#endif
    camerap_readreg(sensor_id, pdata);
    CAMERA_INFO(0, "%s %x", __func__, (uint32_t)pdata[0]);
#if defined (CAMERA_I2C_DEV_OC0TB1B) || defined (CAMERA_I2C_DEV_OS04E10)
    camera_sensor_dev.dev_addr = CAMERA_AO_MODE;
#endif
}

void get_cameracfg(const struct CAM_REG_T *RegList, uint16_t len)
{
    uint8_t pdata[1] = {0};
    uint16_t RegCount;
    uint32_t ret = 0;

    for (RegCount = 0; RegCount < len; ++RegCount) {
        if (RegList[RegCount].RegByteNum == 0x1) {
            if (RegList[RegCount].Addr_L != 0xfe) {
                ret = camerap_readreg(RegList[RegCount], pdata);
                if (ret) {
                    CAMERA_ERROR(0, "%s ret = %x", __func__, ret);
                    return;
                }
            } else {
                ret = camerap_writereg(RegList[RegCount]);
                if (ret) {
                    CAMERA_ERROR(0, "%s ret = %x", __func__, ret);
                    return;
                }
            }
        } else if (RegList[RegCount].RegByteNum == 0x2) {
            ret = camerap_readreg(RegList[RegCount], pdata);
            if (ret) {
                CAMERA_ERROR(0, "%s ret = %x", __func__, ret);
                return;
            }
        }
        pdata[0] = 0;
        hal_sys_timer_delay_us(1000);
    }
    return;
}

struct CAMERA_I2C_DEV *get_current_camera_dev(void)
{
    return &camera_sensor_dev;
}

static void camera_sensor_powerup(void)
{
    POSSIBLY_UNUSED struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[1] = {0};

#ifdef SPICAM_1V8_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)SPICAM_1V8_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(SPICAM_1V8_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(SPICAM_1V8_PIN);
#endif
#ifdef SPICAM_2V8_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)SPICAM_2V8_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(SPICAM_2V8_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(SPICAM_2V8_PIN);
#endif
#ifdef SPICAM_PWDN_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)SPICAM_PWDN_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(SPICAM_PWDN_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(SPICAM_PWDN_PIN);
    hal_gpio_pin_clr(SPICAM_PWDN_PIN);
#endif
#ifdef SPICAM_XSHUTDOWN_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)SPICAM_XSHUTDOWN_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(SPICAM_XSHUTDOWN_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(SPICAM_XSHUTDOWN_PIN);
#endif
#ifdef SPICAM_FSIN_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)SPICAM_FSIN_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(SPICAM_FSIN_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_clr(SPICAM_FSIN_PIN);
#endif
#ifdef SPICAM_STROBE_SID_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)SPICAM_STROBE_SID_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(SPICAM_STROBE_SID_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_clr(SPICAM_STROBE_SID_PIN);
#endif
}

static void camera_sensor_powerdown(void)
{
#ifdef SPICAM_STROBE_SID_PIN
    hal_gpio_pin_clr(SPICAM_STROBE_SID_PIN);
#endif
#ifdef SPICAM_FSIN_PIN
    hal_gpio_pin_clr(SPICAM_FSIN_PIN);
#endif
#ifdef SPICAM_XSHUTDOWN_PIN
    hal_gpio_pin_clr(SPICAM_XSHUTDOWN_PIN);
#endif
#ifdef SPICAM_PWDN_PIN
    hal_gpio_pin_clr(SPICAM_PWDN_PIN);
#endif
#ifdef SPICAM_2V8_PIN
    hal_gpio_pin_clr(SPICAM_2V8_PIN);
#endif
#ifdef SPICAM_1V8_PIN
    hal_gpio_pin_clr(SPICAM_1V8_PIN);
#endif
}

#if defined (CAMERA_I2C_DEV_OC0TB1B)
static HWTIMER_ID fsin_timer = NULL;
static bool fsin_tigger = false;

static void fsin_timer_handler(void *param)
{
    if (fsin_tigger){
        hal_gpio_pin_clr(SPICAM_FSIN_PIN);
        hwtimer_start(fsin_timer, MS_TO_TICKS(FSIN_TIMER_IRQ_PERIOD_MS_LOW));
        fsin_tigger = false;
    }else{
        hal_gpio_pin_set(SPICAM_FSIN_PIN);
        hwtimer_start(fsin_timer, MS_TO_TICKS(FSIN_TIMER_IRQ_PERIOD_MS_HIGH));
        fsin_tigger = true;
    }
}

static void fsin_timer_cfg(void)
{
    fsin_timer = hwtimer_alloc(fsin_timer_handler, 0);
    hwtimer_start(fsin_timer, MS_TO_TICKS(FSIN_TIMER_IRQ_PERIOD_MS_LOW));
}
#elif defined (CAMERA_I2C_DEV_OS04E10)

static int camera_mode_switch_spi2csi(void)
{
    int ret = 0;
    struct CAM_REG_T wakeup_mode = {0x02, 0x10, 0x03, 0x01};

    CAMERA_INFO(0, "%s switch CSI start", __func__);
    /* Set the sensor to wakeup mode */
    camerap_writereg(wakeup_mode);
    /* wait sensor wakeup */
    hal_sys_timer_delay_us(300);

    /* set normal(csi) mode */
    camera_sensor_dev.dev_addr = CAMERA_NORMAL_MODE;
    ret = camerap_sendrgseq(CAMERA_SENSOR_CFG(_Normal_Mode), ARRAY_SIZE(CAMERA_SENSOR_CFG(_Normal_Mode)));
    if (ret) {
        CAMERA_ERROR(0, "CAMERA CSI_MODE INIT FAIL! ret = %x", ret);
        return -1;
    }

    CAMERA_INFO(0, "%s switch CSI end", __func__);
    return 0;
}

static int camera_mode_switch_csi2spi(void)
{
    int ret = 0;
    // uint8_t pdata[1] = {0};
    struct CAM_REG_T sleep_mode = {0x02, 0x01, 0x00, 0x00};
    // struct CAM_REG_T inter_clk_cali = {0x02, 0x2A, 0x08, 0x00};

    CAMERA_INFO(0, "%s switch SPI start", __func__);
    /* Set the sensor to sleep mode */
    camerap_writereg(sleep_mode);
    /* wait sensor sleep */
    hal_sys_timer_delay_us(300);

    /* set AO(spi) mode */
    camera_sensor_dev.dev_addr = CAMERA_AO_MODE;
    ret = camerap_sendrgseq(CAMERA_SENSOR_CFG(_Ao_Mode), ARRAY_SIZE(CAMERA_SENSOR_CFG(_Ao_Mode)));
    if (ret) {
        CAMERA_ERROR(0, "CAMERA SPI_MODE INIT FAIL! ret = %x", ret);
        return -1;
    }

    CAMERA_INFO(0, "%s switch SPI done", __func__);
    return 0;
}

int camera_mode_switch(void)
{
    if(camera_sensor_dev.dev_addr == CAMERA_AO_MODE) {
        return camera_mode_switch_spi2csi();
    } else if (camera_sensor_dev.dev_addr == CAMERA_NORMAL_MODE) {
        return camera_mode_switch_csi2spi();
    } else {
        CAMERA_ERROR(0, "CAMERA SENSOR I2C DEV_ADDR ERR %x", camera_sensor_dev.dev_addr);
        return -1;
    }
}
#endif
#endif //!CAMERA_I2C_DEV_SIM

int spicam_init(enum HAL_SPICAM_ID_T id, struct HAL_SPICAM_CTRL_T *spicam_ctrl)
{
    int ret = 0;
    struct HAL_SPICAM_CONFIG_T spicam_cfg;

    hal_spicam_default_config_get(id, &spicam_cfg);
    hal_spicam_default_config_set(id, &spicam_cfg);

    hal_spicam_open(id, spicam_ctrl);
    hal_spicam_enable_mclk(id, 12);

#ifndef CAMERA_I2C_DEV_SIM
    camera_sensor_powerup();

#if defined (CAMERA_I2C_DEV_OC0TB1B)
    fsin_timer_cfg();
#endif

    ret = camera_i2c_open();
    if (ret) {
        CAMERA_ERROR(0, "I2C OPEN FAIL! ret = %x", ret);
        return -1;
    }
    get_cameraid();

    CAMERA_INFO(0, "sensor_name:%s i2c_bus:%d sensor_addr:%x i2c_speed:%d", camera_sensor_dev.name, \
                        camera_sensor_dev.bus, camera_sensor_dev.dev_addr, camera_sensor_dev.speed);
    ret = camerap_sendrgseq(camera_sensor_dev.camera_init, ARRAY_SIZE(CAMERA_SENSOR_CFG(_Init_PowerOn)));
    if (ret) {
        CAMERA_ERROR(0, "CAMERA SENSOR INIT FAIL! ret = %x", ret);
        return -2;
    }
#ifdef CAMERA_SENSOR_DEBUG
    get_cameracfg(camera_sensor_dev.camera_init, ARRAY_SIZE(CAMERA_SENSOR_CFG(_Init_PowerOn)));
#endif
#endif

    return ret;
}

int spicam_deinit(enum HAL_SPICAM_ID_T id)
{
    uint32_t ret = 0;

#ifndef CAMERA_I2C_DEV_SIM
    ret = camerap_sendrgseq(camera_sensor_dev.camera_deinit, ARRAY_SIZE(CAMERA_SENSOR_CFG(_Deinit_PowerDown)));
    if (ret) {
        CAMERA_ERROR(0, "CAMERA SENSOR DEINIT FAIL! ret = %d", ret);
        return -1;
    }

    ret = camera_i2c_close();
    if (ret) {
        CAMERA_ERROR(0, "I2C CLOSE FAIL! ret = %d", ret);
        return -2;
    }

    camera_sensor_powerdown();
#endif

    hal_spicam_disable_mclk(id);
    hal_spicam_close(id);

    return ret;
}

#endif
