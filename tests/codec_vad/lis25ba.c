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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal_trace.h"
#include "hal_i2c.h"
#include "lis25ba.h"
#if 1
#define LIS25BA_TRACE TRACE
#else
#define LIS25BA_TRACE(str,...)
#endif

#define IS25_DEV_ADDR             (0x19)
struct I2C_CTRL_CONFIG_T{
    enum HAL_I2C_ID_T i2c_id;
    uint32_t is_init;
};

static struct I2C_CTRL_CONFIG_T POSSIBLY_UNUSED i2c_ctrl_config = {HAL_I2C_ID_NUM, 0};


// TEST_REG (0Bh)
#define LIS25_TEST_REG       0x0b
// SELF_TEST_EN_TDM
#define LIS25_SELF_TEST_OFFS         0x3
#define LIS25_SELF_TEST_DISABLE            0x0
#define LIS25_SELF_TEST_ENABLE             0x1

// WHO_AM_I (0Fh)
#define LIS25_WHO_AM_I_REG   0x0f
#define LIS25_WHO_AM_I_VALUE     0x20

// TDM_cmax (24h-25h)
#define LIS25_TDM_CMAX_LSB_REG   0x24
// LSB[7:0]
#define LIS25_TDM_CMAX_LSB_OFFS      0x0
#define LIS25_TDM_CMAX_LSB_MARK      0xff

#define LIS25_TDM_CMAX_MSB_REG   0x25
// MSB[3:0]
#define LIS25_TDM_CMAX_MSB_OFFS      0x0
#define LIS25_TDM_CMAX_MSB_MARK      0x0f

// CTRL_REG (26h)
#define LIS25_CTRL_REG       0x26
// ST
#define LIS25_CTRL_ST_OFFS           0x03
#define LIS25_CTRL_ST_DISABLE             0x0
#define LIS25_CTRL_ST_ENABLE              0x1
// PD
#define LIS25_CTRL_PD_OFFS           0x05
#define LIS25_CTRL_PD_NORMAL              0x0
#define LIS25_CTRL_PD_DISABLE             0x1

// TDM_CTRL_REG (2Eh)
#define LIS25_TDM_CTRL_REG   0x2e
// WCLK_fq [1:0]
#define LIS25_TDM_CTRL_WCLK_FQ_OFFS   0x1
#define LIS25_TDM_CTRL_WCLK_FQ_MASK   0x03
#define LIS25_TDM_CTRL_WCLK_FQ_8K         0x00
#define LIS25_TDM_CTRL_WCLK_FQ_16K        0x01
#define LIS25_TDM_CTRL_WCLK_FQ_24K        0x10
// mapping
#define LIS25_TDM_CTRL_MAPP_OFFS      0x4
#define LIS25_TDM_CTRL_MAPP_012           0x0
#define LIS25_TDM_CTRL_MAPP_456           0x1
// data_valid
#define LIS25_TDM_CTRL_DATA_VALID_OFFS 0x5
#define LIS25_TDM_CTRL_DATA_VALID_RISE     0x0
#define LIS25_TDM_CTRL_DATA_VALID_FALLING  0x1
// Delayed
#define LIS25_TDM_CTRL_DELAYED_OFFS    0x6
#define LIS25_TDM_CTRL_DELAYED_NO          0x0
#define LIS25_TDM_CTRL_DELAYED             0x1
// TDM_pd
#define LIS25_TDM_CTRL_PD_OFFS         0x7
#define LIS25_TDM_CTRL_PD_DISABLE          0x1
#define LIS25_TDM_CTRL_PD_ENABLE           0x0

//AXES_CTRL_REG (2Fh)
#define LIS25_AXES_CTRL_REG  0x2f
// ODR_AUTO_EN
#define LIS25_AXES_CTRL_ODR_AUTO_EN_OFFS   0x0
#define LIS25_AXES_CTRL_ODR_AUTO_DISABLE     0x0
#define LIS25_AXES_CTRL_ODR_AUTO_ENABLE      0x1
// Interpolator bypass.
#define LIS25_AXES_CTRL_INTERP_BYPASS_OFFS 0x2
#define LIS25_AXES_CTRL_INTERP_MODE          0x0
#define LIS25_AXES_CTRL_RESAMPLE_MODE        0x1
// AXISX_EN
#define LIS25_AXES_CTRL_AXISX_EN_OFFS      0x5
#define LIS25_AXES_CTRL_AXISX_DISABLE        0x0
#define LIS25_AXES_CTRL_AXISX_ENABLE         0x1
// AXISY_EN
#define LIS25_AXES_CTRL_AXISY_EN_OFFS      0x6
#define LIS25_AXES_CTRL_AXISY_DISABLE        0x0
#define LIS25_AXES_CTRL_AXISY_ENABLE         0x1
// AXISZ_EN
#define LIS25_AXES_CTRL_AXISZ_EN_OFFS      0x7
#define LIS25_AXES_CTRL_AXISZ_DISABLE        0x0
#define LIS25_AXES_CTRL_AXISZ_ENABLE         0x1

// I2C Initialization.
// i2c_id: i2c id.
// cfg: i2c config.
static int32_t i2c_init(enum HAL_I2C_ID_T i2c_id, struct HAL_I2C_CONFIG_T *cfg)
{
    uint32_t ret;

    // I2C open.
    ret = (int32_t)hal_i2c_open(i2c_id, cfg);
    if (ret) {
        LIS25BA_TRACE(3,"%s:%d,hal_i2c_open failed, ret = %d.",
              __func__,__LINE__,ret);
        return (int32_t)ret;
    }
    else{
        LIS25BA_TRACE(2,"%s:%d,i2c open ok.",
              __func__,__LINE__);
    }
    i2c_ctrl_config.i2c_id = i2c_id;
    i2c_ctrl_config.is_init = 1;

    return 0;
}

int32_t tdm_test_i2c_init(void)
{
    struct HAL_I2C_CONFIG_T i2c_cfg;
    int32_t ret;

    // i2s tmd ctrl init.
    memset(&i2c_cfg, 0, sizeof(i2c_cfg));
    i2c_cfg.mode = HAL_I2C_API_MODE_TASK;
    i2c_cfg.use_dma  = 0;
    i2c_cfg.use_sync = 1;
    i2c_cfg.speed = 20000;
    i2c_cfg.as_master = 1;
    ret = i2c_init(HAL_I2C_ID_0, &i2c_cfg);
    if(ret){
        LIS25BA_TRACE(2,"%s: i2c_init fail! ret = %d.",__func__, ret);
        return 1;
    }

    LIS25BA_TRACE(1,"%s: i2c_init done.",__func__);
    return 0;
}

static int32_t _set_reg(uint32_t dev_addr,uint8_t reg,uint8_t val)
{
    enum HAL_I2C_ID_T i2c_id;
    uint8_t buf[2];
    int32_t ret;

    i2c_id = i2c_ctrl_config.i2c_id;
    buf[0] = reg;
    buf[1] = val;
    ret = hal_i2c_send(i2c_id, dev_addr, buf, 1, 1, 0, 0);
    if (ret) {
        LIS25BA_TRACE(3,"%s: i2c send failed,dev_addr = 0x%x,ret = %d\n",
              __func__, dev_addr, ret);
    }

    return ret;
}

static int32_t _get_reg(uint32_t dev_addr,uint8_t reg,uint8_t *val)
{
    enum HAL_I2C_ID_T i2c_id;
    uint8_t buf[2];
    int32_t ret;

    i2c_id = i2c_ctrl_config.i2c_id;
    buf[0] = reg;
    buf[1] = 0;
    ret = hal_i2c_recv(i2c_id, dev_addr, buf, 1, 1, HAL_I2C_RESTART_AFTER_WRITE, 0, 0);
    if (ret) {
        LIS25BA_TRACE(3,"%s:i2c recv failed,dev_addr = 0x%x,ret = %d\n",
              __func__, dev_addr, ret);
    }
    else
    {
        *val = buf[1];
    }

    return ret;
}

static int32_t _lis25ba_self_test_enable(bool enable)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_TEST_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= ~(0x1 << LIS25_SELF_TEST_OFFS);
    if(enable)
    {
        val |= (LIS25_SELF_TEST_ENABLE << LIS25_SELF_TEST_OFFS);
    }
    else
    {
        val |= (LIS25_SELF_TEST_DISABLE << LIS25_SELF_TEST_OFFS);
    }

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }

    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        return 0;
    }
    else
    {
        return 3;
    }
}

static int32_t _lis25ba_get_chip_id(uint8_t *chip_id)
{
    uint8_t reg;
    uint8_t val = 0;
    int32_t ret;

    reg = LIS25_WHO_AM_I_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }
    *chip_id = val;
    return 0;
}

static int32_t _lis25ba_set_tdm_cmux_lsb(uint8_t lsb)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_TDM_CMAX_LSB_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= (~(LIS25_TDM_CMAX_LSB_MARK << LIS25_TDM_CMAX_LSB_OFFS))&0xff;
    val |= (lsb << LIS25_TDM_CMAX_LSB_OFFS);

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }

    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        return 0;
    }
    else
    {
        return 3;
    }
}

static int32_t _lis25ba_set_tdm_cmux_msb(uint8_t msb)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_TDM_CMAX_MSB_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= ~(LIS25_TDM_CMAX_MSB_MARK << LIS25_TDM_CMAX_MSB_OFFS);
    val |= (msb << LIS25_TDM_CMAX_MSB_OFFS);

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }

    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        return 0;
    }
    else
    {
        return 3;
    }
}

static int32_t _lis25ba_get_tdm_cmux_lsb(uint8_t *lsb)
{
    uint8_t reg;
    uint8_t val;
    int32_t ret;

    reg = LIS25_TDM_CMAX_LSB_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }
    *lsb = ((val >> LIS25_TDM_CMAX_LSB_OFFS) & LIS25_TDM_CMAX_LSB_MARK);
    return ret;
}

static int32_t _lis25ba_get_tdm_cmux_msb(uint8_t *msb)
{
    uint8_t reg;
    uint8_t val;
    int32_t ret;

    reg = LIS25_TDM_CMAX_MSB_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }
    *msb = ((val >> LIS25_TDM_CMAX_MSB_OFFS) & LIS25_TDM_CMAX_MSB_MARK);
    return ret;
}

static int32_t _lis25ba_st_enable(bool enable)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_CTRL_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= ~(1 << LIS25_CTRL_ST_OFFS);
    if(enable)
    {
        val |= (LIS25_CTRL_ST_ENABLE << LIS25_CTRL_ST_OFFS);
    }
    else
    {
        val |= (LIS25_CTRL_ST_DISABLE << LIS25_CTRL_ST_OFFS);
    }

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }

    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        return 0;
    }
    else
    {
        return 3;
    }
}

static int32_t _lis25ba_pd_enable(bool enable)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_CTRL_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= ~(1 << LIS25_CTRL_PD_OFFS);
    if(enable)
    {
        val |= (LIS25_CTRL_PD_NORMAL << LIS25_CTRL_PD_OFFS);
    }
    else
    {
        val |= (LIS25_CTRL_PD_DISABLE << LIS25_CTRL_PD_OFFS);
    }

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }

    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        LIS25BA_TRACE(3,"%s:reg = x%x,val = 0x%x, (0)\n",
              __func__, reg, val);
        return 0;
    }
    else
    {
        return 3;
    }
}

static int32_t _lis25ba_set_tdm(enum LIS25_WCLK_T wclk,
                             enum LIS25_MAPPING_T mapp,
                             enum LIS25_DATA_VALID_T data_valid,
                             enum LIS25_DELAYED_T delayed)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_TDM_CTRL_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= ~(LIS25_TDM_CTRL_WCLK_FQ_MASK << LIS25_TDM_CTRL_WCLK_FQ_OFFS);
    if(wclk == LIS25_WCLK_8K)
    {
        val |= (LIS25_TDM_CTRL_WCLK_FQ_8K << LIS25_TDM_CTRL_WCLK_FQ_OFFS);
    }
    else if(wclk == LIS25_WCLK_16K)
    {
        val |= (LIS25_TDM_CTRL_WCLK_FQ_16K << LIS25_TDM_CTRL_WCLK_FQ_OFFS);
    }
    else
    {
        val |= (LIS25_TDM_CTRL_WCLK_FQ_24K << LIS25_TDM_CTRL_WCLK_FQ_OFFS);
    }

    val &= ~(0x1 << LIS25_TDM_CTRL_MAPP_OFFS);
    if(mapp == LIS25_MAPPING_012)
    {
        val |= (LIS25_TDM_CTRL_MAPP_012 << LIS25_TDM_CTRL_MAPP_OFFS);
    }
    else
    {
        val |= (LIS25_TDM_CTRL_MAPP_456 << LIS25_TDM_CTRL_MAPP_OFFS);
    }

    val &= ~(0x1 << LIS25_TDM_CTRL_DATA_VALID_OFFS);
    if(data_valid == LIS25_DATA_VALID_RISE)
    {
        val |= (LIS25_TDM_CTRL_DATA_VALID_RISE << LIS25_TDM_CTRL_DATA_VALID_OFFS);
    }
    else
    {
        val |= (LIS25_TDM_CTRL_DATA_VALID_FALLING << LIS25_TDM_CTRL_DATA_VALID_OFFS);
    }

    val &= ~(0x1 << LIS25_TDM_CTRL_DELAYED_OFFS);
    if(delayed == LIS25_DELAYED_DISABLE)
    {
        val |= (LIS25_TDM_CTRL_DELAYED_NO << LIS25_TDM_CTRL_DELAYED_OFFS);
    }
    else
    {
        val |= (LIS25_TDM_CTRL_DELAYED << LIS25_TDM_CTRL_DELAYED_OFFS);
    }

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }

    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        return 0;
    }
    else
    {
        return 3;
    }
}

static int32_t _lis25ba_set_tdm_enable(enum LIS25_TDM_ENABLE enable)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_TDM_CTRL_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= ~(0x1 << LIS25_TDM_CTRL_PD_OFFS);
    if(enable == LIS25_TDM_ON)
    {
        val |= (LIS25_TDM_CTRL_PD_ENABLE << LIS25_TDM_CTRL_PD_OFFS);
    }
    else
    {
        val |= (LIS25_TDM_CTRL_PD_DISABLE << LIS25_TDM_CTRL_PD_OFFS);
    }

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }
    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        LIS25BA_TRACE(3,"%s:reg = x%x,val = 0x%x, (0x02)\n",
              __func__, reg, val);
        return 0;
    }
    else
    {
        return 3;
    }
}

static int32_t _lis25ba_set_axes(bool ord_auto_enbale,
                            bool interp_bypass,
                            bool x,
                            bool y,
                            bool z)
{
    uint8_t reg;
    uint8_t val;
    uint8_t val_r = 0;
    int32_t ret;

    reg = LIS25_AXES_CTRL_REG;
    val = 0;
    ret = _get_reg(IS25_DEV_ADDR, reg, &val);
    if(ret)
    {
        return 1;
    }

    val &= ~(0x1 << LIS25_AXES_CTRL_ODR_AUTO_EN_OFFS);
    if(ord_auto_enbale)
    {
        val |= (LIS25_AXES_CTRL_ODR_AUTO_ENABLE << LIS25_AXES_CTRL_ODR_AUTO_EN_OFFS);
    }
    else
    {
        val |= (LIS25_AXES_CTRL_ODR_AUTO_DISABLE << LIS25_AXES_CTRL_ODR_AUTO_EN_OFFS);
    }

    val &= ~(0x1 << LIS25_AXES_CTRL_INTERP_BYPASS_OFFS);
    if(interp_bypass)
    {
        val |= (LIS25_AXES_CTRL_INTERP_MODE << LIS25_AXES_CTRL_INTERP_BYPASS_OFFS);
    }
    else
    {
        val |= (LIS25_AXES_CTRL_RESAMPLE_MODE << LIS25_AXES_CTRL_INTERP_BYPASS_OFFS);
    }

    val &= ~(0x1 << LIS25_AXES_CTRL_AXISX_EN_OFFS);
    if(x)
    {
        val |= (LIS25_AXES_CTRL_AXISX_ENABLE << LIS25_AXES_CTRL_AXISX_EN_OFFS);
    }
    else
    {
        val |= (LIS25_AXES_CTRL_AXISX_DISABLE << LIS25_AXES_CTRL_AXISX_EN_OFFS);
    }

    val &= ~(0x1 << LIS25_AXES_CTRL_AXISY_EN_OFFS);
    if(y)
    {
        val |= (LIS25_AXES_CTRL_AXISY_ENABLE << LIS25_AXES_CTRL_AXISY_EN_OFFS);
    }
    else
    {
        val |= (LIS25_AXES_CTRL_AXISY_DISABLE << LIS25_AXES_CTRL_AXISY_EN_OFFS);
    }

    val &= ~(0x1 << LIS25_AXES_CTRL_AXISZ_EN_OFFS);
    if(z)
    {
        val |= (LIS25_AXES_CTRL_AXISZ_ENABLE << LIS25_AXES_CTRL_AXISZ_EN_OFFS);
    }
    else
    {
        val |= (LIS25_AXES_CTRL_AXISZ_DISABLE << LIS25_AXES_CTRL_AXISZ_EN_OFFS);
    }

    ret = _set_reg(IS25_DEV_ADDR, reg, val);
    if(ret)
    {
        return 2;
    }
    _get_reg(IS25_DEV_ADDR, reg, &val_r);
    if(val == val_r)
    {
        LIS25BA_TRACE(3,"%s:reg = x%x,val = 0x%x, (0xe1)\n",
              __func__, reg, val);
        return 0;
    }
    else
    {
        return 3;
    }
}

int32_t lis25ba_self_test_enable(void)
{
    return _lis25ba_self_test_enable(true);
}

int32_t lis25ba_self_test_disable(void)
{
    return _lis25ba_self_test_enable(false);
}

int32_t lis25ba_get_chip_id(uint8_t *chip_id)
{
    int32_t ret;
    ret = _lis25ba_get_chip_id(chip_id);

    return ret;
}

bool lis25ba_chip_id_is_valid(void)
{
    uint8_t chip_id;
    int32_t ret;

    ret = _lis25ba_get_chip_id(&chip_id);
    if(ret)
    {
        return false;
    }
    else
    {
        if(chip_id == LIS25_WHO_AM_I_VALUE)
        {
            return true;
        }
        else
        {
            return false;
        }
    }
}

int32_t lis25ba_set_tdm_cmux(uint8_t lsb, uint8_t msb)
{
    int32_t ret;

    ret = _lis25ba_set_tdm_cmux_lsb(lsb);
    if(ret)
    {
        LIS25BA_TRACE(1,"%s:_lis25ba_set_tdm_cmux_lsb failed.", __func__);
        return ret;
    }

    ret = _lis25ba_set_tdm_cmux_msb(msb);
    if(ret)
    {
        LIS25BA_TRACE(1,"%s:_lis25ba_set_tdm_cmux_msb failed.", __func__);
        return ret;
    }

    return ret;
}

int32_t lis25ba_get_tdm_cmux(uint8_t *lsb,uint8_t *msb)
{
    int32_t ret;

    ret = _lis25ba_get_tdm_cmux_lsb(lsb);
    if(ret)
    {
        LIS25BA_TRACE(1,"%s:_lis25ba_get_tdm_cmux_lsb failed.", __func__);
        return ret;
    }

    _lis25ba_get_tdm_cmux_msb(msb);
    if(ret)
    {
        LIS25BA_TRACE(1,"%s:_lis25ba_get_tdm_cmux_msb failed.", __func__);
        return ret;
    }

    return ret;
}

int32_t lis25ba_st_enable(bool st)
{
    return _lis25ba_st_enable(st);
}

int32_t lis25ba_pb_enable(bool pb)
{
    return _lis25ba_pd_enable(pb);
}


int32_t lis25ba_set_tdm(enum LIS25_WCLK_T wclk,
                           enum LIS25_MAPPING_T mapp,
                           enum LIS25_DATA_VALID_T data_valid,
                           enum LIS25_DELAYED_T delayed)
{
    return _lis25ba_set_tdm(wclk, mapp, data_valid, delayed);
}

int32_t lis25ba_tdm_enable(bool enable)
{
    int32_t ret;

    if(enable)
    {
        ret = _lis25ba_set_tdm_enable(LIS25_TDM_ON);
    }
    else
    {
        ret = _lis25ba_set_tdm_enable(LIS25_TDM_OFF);
    }

    return ret;
}


int32_t lis25ba_set_axes(bool ord_auto_enbale,
                            bool interp_bypass,
                            bool x,
                            bool y,
                            bool z)
{
    return _lis25ba_set_axes(ord_auto_enbale,interp_bypass,x, y, z);
}

int32_t lis25ba_open(void)
{
    bool ret;

    ret = tdm_test_i2c_init();
    if(ret)
    {
       LIS25BA_TRACE(2,"%s: tdm_test_i2c_init failed! ret = %d.",__func__,ret);
       return 1;
    }
    else
    {
       LIS25BA_TRACE(1,"%s: tdm_test_i2c_init ok.",__func__);
    }

    ret = lis25ba_chip_id_is_valid();
    if(ret)
    {
        LIS25BA_TRACE(1,"%s: chip id is valid.",__func__);
    }
    else
    {
        LIS25BA_TRACE(1,"%s:chip_id is invalid!.",__func__);
        return 2;
    }

    LIS25BA_TRACE(1,"%s: done.", __func__);

    return 0;
}

int32_t lis25ba_setup(struct LIST25_CONFIG_T *cfg)
{
    int32_t ret;

    ret = lis25ba_set_tdm(cfg->wclk,
                    cfg->mapp,
                    cfg->data_valid,
                    cfg->delayed);
    if(ret)
    {
        LIS25BA_TRACE(2,"%s: lis25ba_set_tdm failed! ret = %d.", __func__, ret);
        return ret;
    }
    ret = lis25ba_set_axes(cfg->ord_auto_enbale,
                     cfg->interp_bypass,
                     cfg->x,
                     cfg->y,
                     cfg->z);
    if(ret)
    {
        LIS25BA_TRACE(2,"%s: lis25ba_set_axes failed! ret = %d.", __func__, ret);
        return ret;
    }

    LIS25BA_TRACE(1,"%s: done.", __func__);
    return 0;
}

int32_t lis25ba_start(void)
{
    int32_t ret;

    ret = lis25ba_tdm_enable(true);
    if(ret)
    {
        LIS25BA_TRACE(2,"%s: lis25ba_tdm_enable failed! ret = %d.", __func__, ret);
        return ret;
    }

    ret = lis25ba_pb_enable(true);
    if(ret)
    {
        LIS25BA_TRACE(2,"%s: lis25ba_pb_enable failed! ret = %d.", __func__, ret);
        return ret;
    }
    LIS25BA_TRACE(1,"%s: done.", __func__);
    return ret;
}

int32_t lis25ba_stop(void)
{
    int32_t ret;

    ret = lis25ba_tdm_enable(false);
    if(ret)
    {
        LIS25BA_TRACE(2,"%s: lis25ba_tdm_enable failed! ret = %d.", __func__, ret);
        return ret;
    }

    ret = lis25ba_pb_enable(false);
    if(ret)
    {
        LIS25BA_TRACE(2,"%s: lis25ba_pb_enable failed! ret = %d.", __func__, ret);
        return ret;
    }
    LIS25BA_TRACE(1,"%s: done.", __func__);
    return ret;
}

