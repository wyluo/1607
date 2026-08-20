/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifdef I3C_TEST

#include "string.h"
#include "stdlib.h"
#include "hal_i3c.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "lsm6dsr_reg.h"
#ifdef RTOS
    #include "cmsis_os.h"
#endif

#define     i3c_number_select  0    //0:sys  i3c0
                                    //1:sys  i3c1
                                    //2:bth  i3c0
                                    //3:bth  i3c1
#define     i3c_spi_select     0    //0:i2c,1:spi

#if 1
    #define I3C_TRACE(s, ...)       TRACE_IMM(0, s, ##__VA_ARGS__)
    #define I3C_DUMP8(n, s, ...)    DUMP8(n, s, ##__VA_ARGS__)
    #define I3C_DUMP16(n, s, ...)   DUMP16(n, s, ##__VA_ARGS__)
#else
    #define I3C_TRACE(s, ...)       TRACE_DUMMY(0, s, ##__VA_ARGS__)
    #define I3C_DUMP8(n, s, ...)
    #define I3C_DUMP16(n, s, ...)
#endif

#if 1
    #define I3C_ASSERT(n, s, ...)     ASSERT(n, s , ##__VA_ARGS__)
#else
    #define I3C_ASSERT(n, s, ...)
#endif

#if 1
    #define I3C_DELAY_MS(ms)        hal_sys_timer_delay(MS_TO_TICKS(ms))
    #define I3C_DELAY_US(us)        hal_sys_timer_delay_us(us)
#else
    #define I3C_DELAY_MS(ms)
    #define I3C_DELAY_US(us)
#endif

/* Private macro -------------------------------------------------------------*/
#define     BOOT_TIME           10//ms

#define     lsm6dsr_address     ((LSM6DSR_I2C_ADD_H & 0xFE)>>1)

#define BUFFER_SIZE_MAX 128
static uint8_t lsm6dsr_buffer[BUFFER_SIZE_MAX + 1] = {0};

#if (i3c_spi_select == 0)
    static uint8_t i3c_id = HAL_I3C_ID_0;
#endif

static int32_t lsm6dsr_write(void *handle, uint8_t reg, const uint8_t *bufp, uint16_t len)
{
    uint16_t i;
    uint32_t ret = 0;

    /* Write command */
    lsm6dsr_buffer[0] = reg;

    if (len > BUFFER_SIZE_MAX) {
        len = BUFFER_SIZE_MAX;
    }

    for (i = 0; i < len; i++) {
        lsm6dsr_buffer[i + 1] = bufp[i];
    }

#if (i3c_spi_select == 0)
    ret = hal_i3c_send(i3c_id, 0, lsm6dsr_buffer, 1, len);
#else
#error "No support for the time being"
#endif
    return (int32_t)ret;
}

static int32_t lsm6dsr_read(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len)
{
#if (i3c_spi_select == 0)
    int ret;

    /* read command */
    bufp[0] = reg;
    ret = hal_i3c_recv(i3c_id, 0, bufp, 1, len);
#else
#error "No support for the time being"
#endif
    return (int32_t)ret;
}

static void lsm6dsr_platform_init(void)
{
#if (i3c_spi_select == 0)
    enum HAL_I3C_ERR err;
    struct HAL_I3C_CONFIG_T cfg;
    uint8_t slv_static_addr[1] = {lsm6dsr_address};//LSM6DSR

    memset(&cfg, 0, sizeof(struct HAL_I3C_CONFIG_T));
    cfg.mode = HAL_I3C_MODE_SDR0;
    cfg.dev_cnt = 1;
    cfg.speed = 12 * 1000 * 1000;
    cfg.use_dma = 1;
    cfg.i2c_dev_present = 0;
    cfg.inc_broadcast_addr = 0;
    cfg.static_addr = slv_static_addr;

    switch (i3c_number_select) {
        case 0:
        case 2: {
            i3c_id = HAL_I3C_ID_0;
            break;
        }
#ifdef I3C1_BASE
        case 1:
        case 3: {
            i3c_id = HAL_I3C_ID_1;
            break;
        }
#endif
        default: {
            I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
            break;
        }
    }
    err = hal_i3c_open(i3c_id, &cfg);
    if (err) {
        I3C_TRACE("hal_i3c_open err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    }

    err = hal_i3c_bus_enumeration(i3c_id, HAL_I3C_ENUM_CMD_DAA);
    if (err < 0) {
        I3C_TRACE("i3c bus enumeration err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c bus enumeration success, dev cnt:%d", err);
    }
    I3C_TRACE("  ");
    /*
    //GETXTIME
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DIR_GETXTIME, 4, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETXTIME err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETXTIME:0x%02X 0x%02X 0x%02X 0x%02X",
                  lsm6dsr_buffer[0],
                  lsm6dsr_buffer[1],
                  lsm6dsr_buffer[2],
                  lsm6dsr_buffer[3]);
    }

    //GETMWL
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DG_GETMWL, 2, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETMWL err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETMWL  :0x%02X 0x%02X",
                  lsm6dsr_buffer[0],
                  lsm6dsr_buffer[1]);
    }

    //GETMRL
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DG_GETMRL, 3, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETMRL err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETMRL  :0x%02X 0x%02X 0x%02X",
                  lsm6dsr_buffer[0],
                  lsm6dsr_buffer[1],
                  lsm6dsr_buffer[2]);
    }

    //GETPID
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DG_GETPID, 6, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETPID err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETPID  :0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                  lsm6dsr_buffer[0],
                  lsm6dsr_buffer[1],
                  lsm6dsr_buffer[2],
                  lsm6dsr_buffer[3],
                  lsm6dsr_buffer[4],
                  lsm6dsr_buffer[5]);
    }

    //GETBCR
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DG_GETBCR, 1, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETBCR err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETBCR  :0x%02X", lsm6dsr_buffer[0]);
    }

    //GETDCR
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DG_GETDCR, 1, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETDCR err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETDCR  :0x%02X", lsm6dsr_buffer[0]);
    }

    //GETSTS
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DG_GETSTS, 2, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETSTS err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETSTS  :0x%02X 0x%02X",
                  lsm6dsr_buffer[0],
                  lsm6dsr_buffer[1]);
    }

    //GETMXDS
    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DG_GETMXDS, 2, lsm6dsr_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETMXDS err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETMXDS :0x%02X 0x%02X",
                  lsm6dsr_buffer[0],
                  lsm6dsr_buffer[1]);
    }
    */
    I3C_TRACE("  ");
#else
#error "No support for the time being"
#endif
}

static void lsm6dsr_delay(uint32_t ms)
{
    osDelay(ms);
}

/* Private variables ---------------------------------------------------------*/
static int16_t data_raw_acceleration[3];
static int16_t data_raw_angular_rate[3];
static int16_t data_raw_temperature;
static float acceleration_mg[3];
static float angular_rate_mdps[3];
static float temperature_degC;
static uint8_t whoamI, rst;

void lsm6dsr_read_data_polling(void)
{
    uint8_t reg;
    uint32_t count = 0;
    stmdev_ctx_t dev_ctx;

    /* Initialize mems driver interface */
    dev_ctx.write_reg = lsm6dsr_write;
    dev_ctx.read_reg = lsm6dsr_read;
    dev_ctx.handle = NULL;

    /* Init test platform */
    lsm6dsr_platform_init();

    /* Wait sensor boot time */
    //lsm6dsr_delay(BOOT_TIME);

    /* Check device ID */
    lsm6dsr_device_id_get(&dev_ctx, &whoamI);
    while (whoamI != LSM6DSR_ID) {
        I3C_TRACE("%d,lsm6dsr id(0x6B)=0x%X", count++, whoamI);
        lsm6dsr_device_id_get(&dev_ctx, &whoamI);
        //lsm6dsr_delay(100);
    }
    I3C_TRACE("%d,lsm6dsr id(0x6B)=0x%X", count++, whoamI);

    /* Restore default configuration */
    I3C_TRACE("---lsm6dsr reset set");
    lsm6dsr_reset_set(&dev_ctx, PROPERTY_ENABLE);
    do {
        lsm6dsr_reset_get(&dev_ctx, &rst);
    } while (rst);

    /* Disable I3C interface */
    I3C_TRACE("---lsm6dsr i3c enable");
    lsm6dsr_i3c_disable_set(&dev_ctx, LSM6DSR_I3C_ENABLE_T_50us);

    /* Enable Block Data Update */
    I3C_TRACE("---lsm6dsr data update set");
    lsm6dsr_block_data_update_set(&dev_ctx, PROPERTY_ENABLE);

    /* Set Output Data Rate */
    I3C_TRACE("---lsm6dsr rate set");
    lsm6dsr_xl_data_rate_set(&dev_ctx, LSM6DSR_XL_ODR_12Hz5);
    lsm6dsr_gy_data_rate_set(&dev_ctx, LSM6DSR_GY_ODR_12Hz5);

    /* Set full scale */
    I3C_TRACE("---lsm6dsr scale set");
    lsm6dsr_xl_full_scale_set(&dev_ctx, LSM6DSR_2g);
    lsm6dsr_gy_full_scale_set(&dev_ctx, LSM6DSR_2000dps);

    /* Configure filtering chain(No aux interface)
     * Accelerometer - LPF1 + LPF2 path
     */
    I3C_TRACE("---lsm6dsr path and filter set");
    lsm6dsr_xl_hp_path_on_out_set(&dev_ctx, LSM6DSR_LP_ODR_DIV_100);
    lsm6dsr_xl_filter_lp2_set(&dev_ctx, PROPERTY_ENABLE);

    count = 0;
    /* Read samples in polling mode */
    while (1) {
        count++;
        /* Read output only if new xl value is available */
        lsm6dsr_xl_flag_data_ready_get(&dev_ctx, &reg);
        if (reg) {
            /* Read acceleration field data */
            memset(data_raw_acceleration, 0x00, 3 * sizeof(int16_t));
            lsm6dsr_acceleration_raw_get(&dev_ctx, data_raw_acceleration);
            acceleration_mg[0] = lsm6dsr_from_fs2g_to_mg(data_raw_acceleration[0]);
            acceleration_mg[1] = lsm6dsr_from_fs2g_to_mg(data_raw_acceleration[1]);
            acceleration_mg[2] = lsm6dsr_from_fs2g_to_mg(data_raw_acceleration[2]);
        } else {
            memset(data_raw_acceleration, 0x00, 3 * sizeof(int16_t));
        }

        lsm6dsr_gy_flag_data_ready_get(&dev_ctx, &reg);
        if (reg) {
            /* Read angular rate field data */
            memset(data_raw_angular_rate, 0x00, 3 * sizeof(int16_t));
            lsm6dsr_angular_rate_raw_get(&dev_ctx, data_raw_angular_rate);
            angular_rate_mdps[0] = lsm6dsr_from_fs2000dps_to_mdps(data_raw_angular_rate[0]);
            angular_rate_mdps[1] = lsm6dsr_from_fs2000dps_to_mdps(data_raw_angular_rate[1]);
            angular_rate_mdps[2] = lsm6dsr_from_fs2000dps_to_mdps(data_raw_angular_rate[2]);
        } else {
            memset(data_raw_angular_rate, 0x00, 3 * sizeof(int16_t));
        }

        lsm6dsr_temp_flag_data_ready_get(&dev_ctx, &reg);
        if (reg) {
            /* Read temperature data */
            memset(&data_raw_temperature, 0x00, sizeof(int16_t));
            lsm6dsr_temperature_raw_get(&dev_ctx, &data_raw_temperature);
            temperature_degC = lsm6dsr_from_lsb_to_celsius(data_raw_temperature);
        } else {
            memset(&data_raw_temperature, 0x00, sizeof(int16_t));
        }

        TRACE_IMM(TR_ATTR_NO_LF, "lsm6dsr Acc/Ang/Tem[mg mdps degC]:%08.2f\t%08.2f\t%08.2f\t",
                  (double)acceleration_mg[0],
                  (double)acceleration_mg[1],
                  (double)acceleration_mg[2]);
        TRACE_IMM(TR_ATTR_NO_TS | TR_ATTR_NO_ID, "%08.2f\t%08.2f\t%08.2f\t%04.2fdegC cnt:%d",
                  (double)angular_rate_mdps[0],
                  (double)angular_rate_mdps[1],
                  (double)angular_rate_mdps[2],
                  (double)temperature_degC,
                  count);

        lsm6dsr_delay(500);
    }
}

#endif
