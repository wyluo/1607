/***************************************************************************
 *
 * Copyright 2023-2024 BES.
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
#ifdef CSI_SENS_SC301
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "string.h"
#include "plat_addr_map.h"
#include "hal_location.h"
#include "hal_cache.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_key.h"
#include "hal_i2c.h"
#include "hal_dsi.h"
#include "hal_lcdc.h"
#include "hal_csi.h"
#include "csi_dsi_conf.h"
#include "video_player.h"
#include "camera_drv.h"

#define SC301_SC_MODE_SELECT                0x0100
#define SC301_SC_MODE_SELECT_SW_STANDBY     0x0
#define SC301_SC_MODE_SELECT_STREAMING      0x1

#define SC301_CHIP_ID_HIGH                  0x3107
#define SC301_CHIP_ID_HIGH_BYTE             0xcc
#define SC301_CHIP_ID_LOW                   0x3108
#define SC301_CHIP_ID_LOW_BYTE              0x40

#define SC301_AEC_EXPO_0                    0x3e00
#define SC301_AEC_EXPO_1                    0x3e01
#define SC301_AEC_EXPO_2                    0x3e02


#define SC301_AEC_AGC_ADJ_0                 0x3e06
#define SC301_AEC_AGC_ADJ_1                 0x3e07
#define SC301_AEC_AGC_ADJ_2                 0x3e09

#define SC301_TESTPATTERN                   0xcc

/*
1   301 Byer Pattern Control of BGGR and RGGB

    Due to i5 ISP currently only supporting RGGB, Bayer is implemented through mirror
    1)Method 1：It can be achieved through SC301_ACTIVE_START_LEFT SC301_ACTIVE_START_TOP to control:
            EVEN：BGGR
            ODD：RGGB
    2)Method 2：This is achieved by offsetting the starting position of the top left corner by 1 row and 1 column in the VIN
        pISPData->pIspInputParams->cropInfo.xstart
        pISPData->pIspInputParams->cropInfo.ystart
        By changing the configuration parameters of the mode in the drive
        .dim =
        {
            .xstart = 0, // 1
            .ystart = 0, // 1
        },

2 mirror Control: The mirror image is designed to support the installation direction of the sensor's 90 degree rotation.
        180 degree mirror will affect Bayer format conversion BGGR 《----》RGGB
        Due to the mirror reversing the Byter pattern, it needs to be used in conjunction with 1.
        But there is no guarantee that the original calibration and tuning will work
*/
//  0x06: mirror image
//  0x0 : no mirror image

#define SC301_MIRROR_EN                      0x06  //0x0
#define SC301_UPDOWN_EN                      0x06  //0x0
#define SC301_FLIP_REG                       (SC301_MIRROR_EN|(SC301_UPDOWN_EN<<4))

#define SC301_NATIVE_WIDTH                   1920
#define SC301_NATIVE_HEIGHT                  1080

#define SC301_ACTIVE_WIDTH                   (1920)//(DEBUG_RES_W)//1920 2048 1280
#define SC301_ACTIVE_HEIGHT                  (1080)//(DEBUG_RES_H)//1080 1536 720

// BGGR
// #define SC301_ACTIVE_START_LEFT           (((SC301_NATIVE_WIDTH-SC301_ACTIVE_WIDTH)>>2)<<1)
// #define SC301_ACTIVE_START_TOP            (((SC301_NATIVE_HEIGHT-SC301_ACTIVE_HEIGHT)>>2)<<1)

// RGGB
#define SC301_ACTIVE_START_LEFT              MAX(((((SC301_NATIVE_WIDTH-SC301_ACTIVE_WIDTH)>>2)<<1) + 1),5)
#define SC301_ACTIVE_START_TOP               MAX(((((SC301_NATIVE_HEIGHT-SC301_ACTIVE_HEIGHT)>>2)<<1) + 1),5)

#define SC301_ACTIVE_WIDTH_HIGH              (SC301_ACTIVE_WIDTH>>8)&0x00ff
#define SC301_ACTIVE_WIDTH_LOW               (SC301_ACTIVE_WIDTH)&0x00ff
#define SC301_ACTIVE_HEIGHT_HIGH             (SC301_ACTIVE_HEIGHT>>8)&0x00ff
#define SC301_ACTIVE_HEIGHT_LOW              (SC301_ACTIVE_HEIGHT)&0x00ff

#define SC301_ACTIVE_START_LEFT_HIGH         (SC301_ACTIVE_START_LEFT>>8)&0x00ff// 高 16bit
#define SC301_ACTIVE_START_LEFT_LOW          (SC301_ACTIVE_START_LEFT)&0x00ff //低16bit
#define SC301_ACTIVE_START_TOP_HIGH          (SC301_ACTIVE_START_TOP>>8)&0x000ff//高 16bit
#define SC301_ACTIVE_START_TOP_LOW           (SC301_ACTIVE_START_TOP)&0x00ff //低16bit

#define SC301_TIMING_VTS_REG                  0x380e
#define SC301_TIMING_MIN_VTS                  1
#define SC301_TIMING_MAX_VTS                  0xffff
#define SC301_INTEGRATION_MARGIN              20

#define SC301_DIG_GAIN_REG_BASE               0x00
#define SC301_DIG_FINE_GAIN_REG_BASE          0x80
#define SC301_DIG_FINE_GAIN_STEP              0x04
#define SC301_GAIN_STEP                       1024

#define NORM_FRAM_RATE                        30
#define NORM_FRAM_LGTH                        1600
//#define NORM_LINE_TIME                      (uint)(1/NORM_FRAM_RATE/NORM_FRAM_LGTH*4096*1000000)
#define NORM_LINE_TIME                        85333

#define DOL2_FRAM_RATE                        15
#define DOL2_FRAM_LGTH                        1600
//#define DOL2_LINE_TIME                      (uint)(1/DOL2_FRAM_RATE/DOL2_FRAM_LGTH*4096*1000000)
#define DOL2_LINE_TIME                        85333

#define I2C_USER_SC301                       (CAMERA_I2C_USER_4)
#define I2C_ID_SC301                         (CAMERA_I2C_ID_4)
#define I2C_SPEED_SC301                      (CAMERA_I2C_SPEED_100KHZ)
#define I2C_ADDR_SC301                       (0x30)

static bool sens_pwr_status = false;

static enum VP_DEVICE_T       sens_dev_type = VP_DEVICE_SC301;
static enum VP_DEVICE_ID_T    sens_dev_id = VP_DEVICE_ID_0;
static enum CAMERA_I2C_USER_T sens_i2c_user = I2C_USER_SC301;
static enum CAMERA_I2C_ID_T   sens_i2c_id = I2C_ID_SC301;
static uint8_t sens_i2c_addr = I2C_ADDR_SC301;
static uint32_t sens_i2c_speed = I2C_SPEED_SC301;

#define SC301_OP_FLAG                         0

static struct VP_DEVICE_CONFIG_T sens_dev_cfg = {
    .width = SC301_ACTIVE_WIDTH,
    .height = SC301_NATIVE_HEIGHT,
    .fmt = VP_PIXEL_FMT_YUV422,
    .channel_num = VP_CHANNEL_NUM_2,
    .op_flag = SC301_OP_FLAG,
};
struct IMG_SENS_REG_T {
    uint16_t addr;
    uint8_t val;
};

//RAW10 CSI 2LANE
static struct IMG_SENS_REG_T SC301_normal_setting[] = {
    {0x0103,0x01,},
    {0x0100,0x00,},
    {0x36e9,0x80,},
    {0x37f9,0x80,},
    {0x301c,0x78,},
    {0x301f,0x11,},
    {0x30b8,0x44,},
    {0x3208,SC301_ACTIVE_WIDTH_HIGH,},
    {0x3209,SC301_ACTIVE_WIDTH_LOW,},
    {0x320a,SC301_ACTIVE_HEIGHT_HIGH,},
    {0x320b,SC301_ACTIVE_HEIGHT_LOW,},
    {0x320c,0x04,},
    {0x320d,0x65,},
    {0x320e,0x0c,},
    {0x320f,0x40,},
    {0x3210,SC301_ACTIVE_START_LEFT_HIGH,},
    {0x3211,SC301_ACTIVE_START_LEFT_LOW,},
    {0x3212,SC301_ACTIVE_START_TOP_HIGH,},
    {0x3213,SC301_ACTIVE_START_TOP_LOW,},
    {0x3214,0x11,},
    {0x3215,0x11,},
    {0x3221,SC301_FLIP_REG,},
    {0x3223,0xd0,},
    {0x3231,0x01,},
    {0x3253,0x0c,},
    {0x3274,0x09,},
    {0x3301,0x08,},
    {0x3306,0x58,},
    {0x3308,0x08,},
    {0x330a,0x00,},
    {0x330b,0xe0,},
    {0x330e,0x10,},
    {0x3314,0x14,},
    {0x331e,0x55,},
    {0x331f,0x7d,},
    {0x3333,0x10,},
    {0x3334,0x40,},
    {0x335e,0x06,},
    {0x335f,0x08,},
    {0x3364,0x5e,},
    {0x337c,0x02,},
    {0x337d,0x0a,},
    {0x3390,0x01,},
    {0x3391,0x03,},
    {0x3392,0x07,},
    {0x3393,0x08,},
    {0x3394,0x08,},
    {0x3395,0x08,},
    {0x3396,0x08,},
    {0x3397,0x09,},
    {0x3398,0x1f,},
    {0x3399,0x08,},
    {0x339a,0x0a,},
    {0x339b,0x40,},
    {0x339c,0x88,},
    {0x33a2,0x04,},
    {0x33ad,0x0c,},
    {0x33b1,0x80,},
    {0x33b3,0x30,},
    {0x33f9,0x68,},
    {0x33fb,0x80,},
    {0x33fc,0x48,},
    {0x33fd,0x5f,},
    {0x349f,0x03,},
    {0x34a6,0x48,},
    {0x34a7,0x5f,},
    {0x34a8,0x30,},
    {0x34a9,0x30,},
    {0x34aa,0x00,},
    {0x34ab,0xf0,},
    {0x34ac,0x01,},
    {0x34ad,0x08,},
    {0x34f8,0x5f,},
    {0x34f9,0x10,},
    {0x3630,0xf0,},
    {0x3631,0x85,},
    {0x3632,0x74,},
    {0x3633,0x22,},
    {0x3637,0x4d,},
    {0x3638,0xcb,},
    {0x363a,0x8b,},
    {0x363c,0x08,},
    {0x3640,0x00,},
    {0x3641,0x38,},
    {0x3670,0x4e,},
    {0x3674,0xc0,},
    {0x3675,0xb0,},
    {0x3676,0xa0,},
    {0x3677,0x83,},
    {0x3678,0x87,},
    {0x3679,0x8a,},
    {0x367c,0x49,},
    {0x367d,0x4f,},
    {0x367e,0x48,},
    {0x367f,0x4b,},
    {0x3690,0x33,},
    {0x3691,0x33,},
    {0x3692,0x44,},
    {0x3699,0x8a,},
    {0x369a,0xa1,},
    {0x369b,0xc2,},
    {0x369c,0x48,},
    {0x369d,0x4f,},
    {0x36a2,0x4b,},
    {0x36a3,0x4f,},
    {0x36ea,0x09,},
    {0x36eb,0x0d,},
    {0x36ec,0x1c,},
    {0x36ed,0x25,},
    {0x370f,0x01,},
    {0x3714,0x80,},
    {0x3722,0x09,},
    {0x3724,0x41,},
    {0x3725,0xc1,},
    {0x3728,0x00,},
    {0x3771,0x09,},
    {0x3772,0x05,},
    {0x3773,0x05,},
    {0x377a,0x48,},
    {0x377b,0x49,},
    {0x37fa,0x09,},
    {0x37fb,0x33,},
    {0x37fc,0x11,},
    {0x37fd,0x18,},
    {0x3905,0x8d,},
    {0x391d,0x08,},
    {0x3922,0x1a,},
    {0x3926,0x21,},
    {0x3933,0x80,},
    {0x3934,0x0d,},
    {0x3937,0x6a,},
    {0x3939,0x00,},
    {0x393a,0x0e,},
    {0x39dc,0x02,},
    {0x3e00,0x00,},
    {0x3e01,0x63,},
    {0x3e02,0x80,},
    {0x3e03,0x0b,},
    {0x3e1b,0x2a,},
    {0x4407,0x34,},
    {0x440e,0x02,},
    {0x4501, SC301_TESTPATTERN, },
    {0x5001,0x40,},
    {0x5007,0x80,},
    {0x36e9,0x24,},
    {0x37f9,0x24,},
    {0x0100,0x01,},
};

static struct IMG_SENS_REG_T sens_reg_dump_list[] = {
    {0x3208, 0x00,},//SC301_ACTIVE_WIDTH_HIGH
    {0x3209, 0x00,},//SC301_ACTIVE_WIDTH_LOW
    {0x320a, 0x00,},//SC301_ACTIVE_HEIGHT_HIGH
    {0x320b, 0x00,},//SC301_ACTIVE_HEIGHT_LOW
    {0x3210, 0x00,},//SC301_ACTIVE_START_LEFT_HIGH
    {0x3211, 0x00,},//SC301_ACTIVE_START_LEFT_LOW
    {0x3212, 0x00,},//SC301_ACTIVE_START_TOP_HIGH
    {0x3213, 0x00,},//SC301_ACTIVE_START_TOP_LOW
    {0x3221, 0x00,},//SC301_FLIP_REG
    {0x4501, 0x00,},//SC301_TESTPATTERN
};

static int i2c_read(uint16_t reg_addr, uint8_t *val)
{
    int ret;
    uint8_t buf[4] = {0};
    uint32_t len = 0;

    buf[len++] = reg_addr >> 8; //[15:8]
    buf[len++] = reg_addr >> 0; //[7:0]
    ret = camera_device_hw_i2c_recv(sens_i2c_user, sens_i2c_id, sens_i2c_addr,
        buf, len, buf + len, 1);
    if (ret) {
        TRACE(1, "[%s]: WARNING: read error, ret=%x", __func__, ret);
        return -1;
    }
    if(val) {
        *val = buf[len];
    }

#ifdef CSI_SENS_I2C_DEBUG
    TRACE(0, "I2C_RD:[%02x]=%02x", reg_addr, buf[2]);
#endif

    return 0;
}

static int i2c_write(uint16_t reg_addr, uint8_t val)
{
    uint8_t buf[4];
    uint32_t len = 0;
    int ret;

#ifdef CSI_SENS_I2C_DEBUG
    TRACE(0, "I2C_WR:[%02x]=%02x", reg_addr, val);
#endif

    buf[len++] = reg_addr >> 8;
    buf[len++] = reg_addr >> 0;
    buf[len++] = val;
    ret = camera_device_hw_i2c_send(sens_i2c_user, sens_i2c_id, sens_i2c_addr, buf, len);
    if (ret) {
        TRACE(1, "[%s]: WARNING: write error, ret=%x", __func__, ret);
        return -1;
    }
    return 0;
}

static int sensor_bus_read(uint32_t reg_addr, uint32_t *reg_val)
{
    return i2c_read((uint16_t)reg_addr, (uint8_t *)reg_val);
}

static int sensor_bus_write(uint32_t reg_addr, uint32_t reg_val)
{
    return i2c_write((uint16_t)reg_addr, (uint8_t)reg_val);
}

static void sensor_common_init(void)
{
    struct IMG_SENS_REG_T *regs = NULL;
    uint32_t i, num = 0;
    uint32_t image_width, image_height;

    image_width = sens_dev_cfg.width;
    image_height = sens_dev_cfg.height;

    TRACE(1, "[%s]: image: width=%d, height=%d", __func__, image_width, image_height);

        regs = SC301_normal_setting;
        num = ARRAY_SIZE(SC301_normal_setting);

    for (i = 0; i < num; i++) {
        i2c_write(regs[i].addr, regs[i].val);
    }
}

static uint32_t sensor_reg_get_value(uint16_t addr)
{
    uint32_t i;
    struct IMG_SENS_REG_T *regs = sens_reg_dump_list;

    for (i = 0; i < ARRAY_SIZE(sens_reg_dump_list); i++) {
        if (regs[i].addr == addr) {
            return regs[i].val;
        }
    }
    return 0;
}

static void sensor_regs_dump(void)
{
    struct IMG_SENS_REG_T *regs = sens_reg_dump_list;
    uint32_t i;

    TRACE(1, "DUMP_SENS_REGS:");
    for (i = 0; i < ARRAY_SIZE(sens_reg_dump_list); i++) {
        i2c_read(regs[i].addr, &regs[i].val);
        TRACE(1, "SENS REG[%04X]=%02X", regs[i].addr, regs[i].val);
    }
    TRACE(1, "DUMP_END.");

    uint32_t w, h, t[2];
    t[0] = sensor_reg_get_value(0x3208);
    t[1] = sensor_reg_get_value(0x3209);
    w = (t[0]<<8)|t[1];
    t[0] = sensor_reg_get_value(0x320A);
    t[1] = sensor_reg_get_value(0x320B);
    h = (t[0]<<8)|t[1];
    TRACE(1, "[sensor width=%d, height=%d]", w, h);
}

static int sensor_reset(void)
{
    i2c_write(0x0103, 0x01);
    osDelay(1);

    return 0;
}

static int sensor_get_chip_id(uint8_t cid[])
{
#define CID_H 0xcc
#define CID_L 0x40
    int err = 0;
    uint8_t chip_id[2] = {0};
    i2c_read(0x3107, &chip_id[0]);
    i2c_read(0x3108, &chip_id[1]);

    hal_sys_timer_delay(US_TO_TICKS(5000));
    if (cid) {
        cid[0] = chip_id[0];
        cid[1] = chip_id[1];
    }
    TRACE(1, "probe sensor: CHIP ID: %02x-%02x", chip_id[0], chip_id[1]);
    if ((chip_id[0] == CID_H) && (chip_id[1] == CID_L)) {
        TRACE(1, "[%s]: GOOD CAMERA CHIP ID: [%x-%x]", __func__, chip_id[0],chip_id[1]);
    } else {
        TRACE(1, "[%s]: BAD CAMERA CHIP ID: [%x-%x]", __func__, chip_id[0],chip_id[1]);
        err = 1;
    }
    return err;
}

// test pattern
static int sensor_test_mode(int mode, bool enable)
{
    if (enable) {
        i2c_write(0x4501, SC301_TESTPATTERN);
    } else {
        i2c_write(0x4501, 0x00);
    }
    return 0;
}
static void csi_sensor_phy_disable(void)
{
}

static void csi_sensor_phy_enable(void)
{
}

static void sensor_init(void)
{
    camera_device_hw_pin_init();
}

void sensor_power_on(bool on)
{
    TRACE(0, "[%s]: on=%d", __func__, on);

    if (sens_pwr_status == on) {
        return;
    }
    if (on) {
        camera_device_hw_power_on(sens_dev_id, sens_dev_type);
        camera_device_hw_i2c_open(sens_i2c_user, sens_i2c_id, sens_i2c_speed);
    } else {
        camera_device_hw_power_off(sens_dev_id, sens_dev_type);
        camera_device_hw_i2c_close(sens_i2c_user, sens_i2c_id);
    }
    sens_pwr_status = on;
    (*(volatile uint32_t *)(0x40086028)) = 0xF2FFF2FF;//sid  low
}

static int sensor_open(void)
{
    int ret = 0;
    uint32_t time;

    time = hal_sys_timer_get();

    TRACE(0, "[%s]", __func__);

    sensor_get_chip_id(NULL);

    time = hal_sys_timer_get() - time;
    TRACE(0, "[%s]: okay, cost %d ms", __func__, TICKS_TO_MS(time));
    return ret;
}

static int sensor_get_op_flag(void)
{
    return sens_dev_cfg.op_flag;
}

static int sensor_get_config(struct VP_DEVICE_CONFIG_T *cfg)
{
    if (cfg) {
        *cfg = sens_dev_cfg;
    }
    return 0;
}

static int sensor_set_config(struct VP_DEVICE_CONFIG_T *cfg)
{
    if (cfg) {
        sens_dev_cfg = *cfg;
    }
    return 0;
}

static int sensor_start(void)
{
    TRACE(0, "[%s]", __func__);

    sensor_common_init();
#ifdef CAMERA_TEST_MODE_INIT_ON
    sensor_test_mode(0, true);
#endif
    csi_sensor_phy_enable();
    sensor_regs_dump();

    return 0;
}

static int sensor_stop(void)
{
    TRACE(0, "[%s]", __func__);

    csi_sensor_phy_disable();
    sensor_reset();
    return 0;
}

static int sensor_close(void)
{
    TRACE(0, "[%s]", __func__);

    return 0;
}

static int sensor_get_bus(struct VP_DEVICE_BUS_T *bus)
{
    if (bus) {
        bus->user = sens_i2c_user;
        bus->id = sens_i2c_id;
        bus->addr = sens_i2c_addr;
        bus->speed = sens_i2c_speed;
#ifdef CSI_SENS_I2C_DEBUG
        TRACE(1, "[%s]: user=%d,id=%d,addr=0x%x,speed=%d",
            __func__, bus->user, bus->id, bus->addr, bus->speed);
#endif
    }

    return 0;
}

static int sensor_set_bus(struct VP_DEVICE_BUS_T *bus)
{
    if (bus) {
        sens_i2c_user = (enum CAMERA_I2C_USER_T)(bus->user);
        sens_i2c_id = (enum CAMERA_I2C_ID_T)(bus->id);
        sens_i2c_addr = bus->addr;
        sens_i2c_speed = bus->speed;
#ifdef CSI_SENS_I2C_DEBUG
        TRACE(1, "[%s]: user=%d,id=%d,addr=0x%x,speed=%d",
            __func__, bus->user, bus->id, bus->addr, bus->speed);
#endif
    }
    return 0;
}

#ifdef CAMERA_DUMMY_DEVICE
static void sensor_dummy_init(void) { }
static void sensor_dummy_power_on(bool on) { }
static int sensor_dummy_get_chip_id(uint8_t cid[]) {return 0;}
static int sensor_dummy_open(void){return 0;}
static int sensor_dummy_start(void){return 0;}
static int sensor_dummy_stop(void){return 0;}
static int sensor_dummy_close(void){return 0;}
static int sensor_dummy_reset(void){return 0;}
static int sensor_dummy_bus_write(uint32_t reg_addr, uint32_t val) {return 0;}
static int sensor_dummy_bus_read(uint32_t reg_addr, uint32_t *val) {return 0;}
static int sensor_dummy_test_mode(int mode, bool enable) {return 0;}
static int sensor_dummy_get_config(struct VP_DEVICE_CONFIG_T *cfg) {return 0;}
static int sensor_dummy_set_config(struct VP_DEVICE_CONFIG_T *cfg) {return 0;}
static int sensor_dummy_get_op_flag(void) {return 0;}
static int sensor_dummy_get_bus(struct VP_DEVICE_BUS_T *bus) {return 0;}
static int sensor_dummy_set_bus(struct VP_DEVICE_BUS_T *bus) {return 0;}

static const struct VP_DEVICE_OPS_T sc301_dum_ops = {
    .name = "SC301_DUMMY",
    .init = sensor_dummy_init,
    .power_on = sensor_dummy_power_on,
    .get_chip_id = sensor_dummy_get_chip_id,
    .open = sensor_dummy_open,
    .start = sensor_dummy_start,
    .stop = sensor_dummy_stop,
    .close = sensor_dummy_close,
    .reset = sensor_dummy_reset,
    .bus_write = sensor_dummy_bus_write,
    .bus_read = sensor_dummy_bus_read,
    .test_mode = sensor_dummy_test_mode,
    .get_config = sensor_dummy_get_config,
    .set_config = sensor_dummy_set_config,
    .op_flag = sensor_dummy_get_op_flag,
    .get_bus = sensor_dummy_get_bus,
    .set_bus = sensor_dummy_set_bus,
};
#endif

static const struct VP_DEVICE_OPS_T sc301_ops = {
    .name = "SC301",
    .init = sensor_init,
    .power_on = sensor_power_on,
    .get_chip_id = sensor_get_chip_id,
    .open = sensor_open,
    .start = sensor_start,
    .stop = sensor_stop,
    .close = sensor_close,
    .reset = sensor_reset,
    .bus_write = sensor_bus_write,
    .bus_read = sensor_bus_read,
    .test_mode = sensor_test_mode,
    .get_config = sensor_get_config,
    .set_config = sensor_set_config,
    .get_op_flag = sensor_get_op_flag,
    .get_bus = sensor_get_bus,
    .set_bus = sensor_set_bus,
};

struct VP_DEVICE_OPS_T *sc301_sensor_ops_get(void)
{
    const struct VP_DEVICE_OPS_T *ops = &sc301_ops;

#ifdef CAMERA_DUMMY_DEVICE
    ops = &sc301_dum_ops;
#endif

    return (struct VP_DEVICE_OPS_T *)ops;
}

#endif /* CSI_SENS_SC301 */
