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
#include "lsm6dso_reg.h"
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
#define    BOOT_TIME       50//ms

/* Self test limits. */
#define    MIN_ST_LIMIT_mg        50.0f
#define    MAX_ST_LIMIT_mg      1700.0f
#define    MIN_ST_LIMIT_mdps   150000.0f
#define    MAX_ST_LIMIT_mdps   700000.0f

/* Self test results. */
#define    ST_PASS     1U
#define    ST_FAIL     0U

#define     lsm6dso_address    ((LSM6DSO_I2C_ADD_H & 0xFE)>>1)

#define BUFFER_SIZE_MAX 128
static uint8_t lsm6dso_buffer[BUFFER_SIZE_MAX + 1] = {0};

#if (i3c_spi_select == 0)
    static uint8_t i3c_id = HAL_I3C_ID_0;
#endif

static int32_t lsm6dso_write(void *handle, uint8_t reg, const uint8_t *bufp, uint16_t len)
{
    uint16_t i;
    uint32_t ret = 0;

    /* Write command */
    lsm6dso_buffer[0] = reg;

    if (len > BUFFER_SIZE_MAX) {
        len = BUFFER_SIZE_MAX;
    }

    for (i = 0; i < len; i++) {
        lsm6dso_buffer[i + 1] = bufp[i];
    }

#if (i3c_spi_select == 0)
    ret = hal_i3c_send(i3c_id, 0, lsm6dso_buffer, 1, len);
#else
#error "No support for the time being"
#endif
    return (int32_t)ret;
}

static int32_t lsm6dso_read(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len)
{
#if (i3c_spi_select == 0)

    uint16_t i;
    uint32_t ret = 0;

    /* read command */
    lsm6dso_buffer[0] = reg;

    if (len > BUFFER_SIZE_MAX) {
        len = BUFFER_SIZE_MAX;
    }

    ret = hal_i3c_recv(i3c_id, 0, lsm6dso_buffer, 1, len);

    for (i = 0; i < len; i++) {
        bufp[i] = lsm6dso_buffer[i + 1];
    }
#else
#error "No support for the time being"
#endif
    return (int32_t)ret;
}

static void lsm6dso_platform_init(void)
{
#if (i3c_spi_select == 0)
    enum HAL_I3C_ERR err;
    struct HAL_I3C_CONFIG_T cfg;
    uint8_t slv_static_addr[1] = {lsm6dso_address};//LSM6DSO

    memset(&cfg, 0, sizeof(struct HAL_I3C_CONFIG_T));
    cfg.mode = HAL_I3C_MODE_SDR0;
    cfg.dev_cnt = 1;
    cfg.speed = 12 * 1000 * 1000;
    cfg.use_dma = 0;
    cfg.i2c_dev_present = 0;
    cfg.inc_broadcast_addr = 1;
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

    err = hal_i3c_ccc_read(i3c_id, 0, CCC_DIR_GETXTIME, 4, lsm6dso_buffer);
    if (err < 0) {
        I3C_TRACE("i3c get dev GETXTIME err:%d", err);
        I3C_ASSERT(0, "%s:%d", __func__, __LINE__);
    } else {
        I3C_TRACE("i3c dev GETXTIME:0x%02X 0x%02X 0x%02X 0x%02X",
                                                                lsm6dso_buffer[0],
                                                                lsm6dso_buffer[1],
                                                                lsm6dso_buffer[2],
                                                                lsm6dso_buffer[3]);
    }
    I3C_TRACE("  ");
    I3C_TRACE("  ");
#else
#error "No support for the time being"
#endif
}

static void lsm6dso_delay(uint32_t ms)
{
    osDelay(ms);
}

void lsm6dso_self_test(void)
{
    int16_t data_raw[3];
    stmdev_ctx_t dev_ctx;
    float val_st_off[3];
    float val_st_on[3];
    float test_val[3];
    uint8_t st_result;
    uint8_t whoamI;
    uint8_t drdy;
    uint8_t rst;
    uint8_t i;
    uint8_t j;
    uint32_t count = 0;

    /* Initialize mems driver interface */
    dev_ctx.write_reg = lsm6dso_write;
    dev_ctx.read_reg = lsm6dso_read;
    dev_ctx.handle = NULL;

    /* Init test platform */
    lsm6dso_platform_init();

    /* Wait sensor boot time */
    //lsm6dso_delay(BOOT_TIME);

    /* Check device ID */
    lsm6dso_device_id_get(&dev_ctx, &whoamI);
    while (whoamI != LSM6DSO_ID) {
        I3C_TRACE("%d,lsm6dso id(0x6C)=0x%X", count++, whoamI);
        lsm6dso_device_id_get(&dev_ctx, &whoamI);
        lsm6dso_delay(1000);
    }
    I3C_TRACE("%d,lsm6dso id(0x6C)=0x%X", count++, whoamI);

    /* Restore default configuration */
    lsm6dso_reset_set(&dev_ctx, PROPERTY_ENABLE);

    do {
        lsm6dso_reset_get(&dev_ctx, &rst);
    } while (rst);

    /* Disable I3C interface */
    lsm6dso_i3c_disable_set(&dev_ctx, LSM6DSO_I3C_DISABLE);
    /* Enable Block Data Update */
    lsm6dso_block_data_update_set(&dev_ctx, PROPERTY_ENABLE);
    /*
     * Accelerometer Self Test
     */
    /* Set Output Data Rate */
    lsm6dso_xl_data_rate_set(&dev_ctx, LSM6DSO_XL_ODR_52Hz);
    /* Set full scale */
    lsm6dso_xl_full_scale_set(&dev_ctx, LSM6DSO_4g);
    /* Wait stable output */
    lsm6dso_delay(100);

    /* Check if new value available */
    do {
        lsm6dso_xl_flag_data_ready_get(&dev_ctx, &drdy);
    } while (!drdy);

    /* Read dummy data and discard it */
    lsm6dso_acceleration_raw_get(&dev_ctx, data_raw);
    /* Read 5 sample and get the average vale for each axis */
    memset(val_st_off, 0x00, 3 * sizeof(float));

    for (i = 0; i < 5; i++) {
        /* Check if new value available */
        do {
            lsm6dso_xl_flag_data_ready_get(&dev_ctx, &drdy);
        } while (!drdy);

        /* Read data and accumulate the mg value */
        lsm6dso_acceleration_raw_get(&dev_ctx, data_raw);

        for (j = 0; j < 3; j++) {
            val_st_off[j] += lsm6dso_from_fs4_to_mg(data_raw[j]);
        }
    }

    /* Calculate the mg average values */
    for (i = 0; i < 3; i++) {
        val_st_off[i] /= 5.0f;
    }

    /* Enable Self Test positive (or negative) */
    lsm6dso_xl_self_test_set(&dev_ctx, LSM6DSO_XL_ST_NEGATIVE);
    //lsm6dso_xl_self_test_set(&dev_ctx, LSM6DSO_XL_ST_POSITIVE);
    /* Wait stable output */
    lsm6dso_delay(100);

    /* Check if new value available */
    do {
        lsm6dso_xl_flag_data_ready_get(&dev_ctx, &drdy);
    } while (!drdy);

    /* Read dummy data and discard it */
    lsm6dso_acceleration_raw_get(&dev_ctx, data_raw);
    /* Read 5 sample and get the average vale for each axis */
    memset(val_st_on, 0x00, 3 * sizeof(float));

    for (i = 0; i < 5; i++) {
        /* Check if new value available */
        do {
            lsm6dso_xl_flag_data_ready_get(&dev_ctx, &drdy);
        } while (!drdy);

        /* Read data and accumulate the mg value */
        lsm6dso_acceleration_raw_get(&dev_ctx, data_raw);

        for (j = 0; j < 3; j++) {
            val_st_on[j] += lsm6dso_from_fs4_to_mg(data_raw[j]);
        }
    }

    /* Calculate the mg average values */
    for (i = 0; i < 3; i++) {
        val_st_on[i] /= 5.0f;
    }

    /* Calculate the mg values for self test */
    for (i = 0; i < 3; i++) {
        test_val[i] = (float)fabs((val_st_on[i] - val_st_off[i]));
    }

    /* Check self test limit */
    st_result = ST_PASS;
    for (i = 0; i < 3; i++) {
        if ((MIN_ST_LIMIT_mg > test_val[i]) ||
            (test_val[i] > MAX_ST_LIMIT_mg)) {
            st_result = ST_FAIL;
        }
    }

    /* Disable Self Test */
    lsm6dso_xl_self_test_set(&dev_ctx, LSM6DSO_XL_ST_DISABLE);
    /* Disable sensor. */
    lsm6dso_xl_data_rate_set(&dev_ctx, LSM6DSO_XL_ODR_OFF);
    /*
     * Gyroscope Self Test
     */
    /* Set Output Data Rate */
    lsm6dso_gy_data_rate_set(&dev_ctx, LSM6DSO_GY_ODR_208Hz);
    /* Set full scale */
    lsm6dso_gy_full_scale_set(&dev_ctx, LSM6DSO_2000dps);
    /* Wait stable output */
    lsm6dso_delay(100);

    /* Check if new value available */
    do {
        lsm6dso_gy_flag_data_ready_get(&dev_ctx, &drdy);
    } while (!drdy);

    /* Read dummy data and discard it */
    lsm6dso_angular_rate_raw_get(&dev_ctx, data_raw);
    /* Read 5 sample and get the average vale for each axis */
    memset(val_st_off, 0x00, 3 * sizeof(float));

    for (i = 0; i < 5; i++) {
        /* Check if new value available */
        do {
            lsm6dso_gy_flag_data_ready_get(&dev_ctx, &drdy);
        } while (!drdy);

        /* Read data and accumulate the mg value */
        lsm6dso_angular_rate_raw_get(&dev_ctx, data_raw);

        for (j = 0; j < 3; j++) {
            val_st_off[j] += lsm6dso_from_fs2000_to_mdps(data_raw[j]);
        }
    }

    /* Calculate the mg average values */
    for (i = 0; i < 3; i++) {
        val_st_off[i] /= 5.0f;
    }

    /* Enable Self Test positive (or negative) */
    lsm6dso_gy_self_test_set(&dev_ctx, LSM6DSO_GY_ST_POSITIVE);
    //lsm6dso_gy_self_test_set(&dev_ctx, LIS2DH12_GY_ST_NEGATIVE);
    /* Wait stable output */
    lsm6dso_delay(100);
    /* Read 5 sample and get the average vale for each axis */
    memset(val_st_on, 0x00, 3 * sizeof(float));

    for (i = 0; i < 5; i++) {
        /* Check if new value available */
        do {
            lsm6dso_gy_flag_data_ready_get(&dev_ctx, &drdy);
        } while (!drdy);

        /* Read data and accumulate the mg value */
        lsm6dso_angular_rate_raw_get(&dev_ctx, data_raw);

        for (j = 0; j < 3; j++) {
            val_st_on[j] += lsm6dso_from_fs2000_to_mdps(data_raw[j]);
        }
    }

    /* Calculate the mg average values */
    for (i = 0; i < 3; i++) {
        val_st_on[i] /= 5.0f;
    }

    /* Calculate the mg values for self test */
    for (i = 0; i < 3; i++) {
        test_val[i] = (float)fabs((val_st_on[i] - val_st_off[i]));
    }

    /* Check self test limit */
    for (i = 0; i < 3; i++) {
        if ((MIN_ST_LIMIT_mdps > test_val[i]) ||
            (test_val[i] > MAX_ST_LIMIT_mdps)) {
            st_result = ST_FAIL;
        }
    }

    /* Disable Self Test */
    lsm6dso_gy_self_test_set(&dev_ctx, LSM6DSO_GY_ST_DISABLE);
    /* Disable sensor. */
    lsm6dso_xl_data_rate_set(&dev_ctx, LSM6DSO_GY_ODR_OFF);

    if (st_result == ST_PASS) {
        I3C_TRACE("Self Test - PASS");
    } else {
        I3C_TRACE("Self Test - FAIL");
    }
}

void lsm6dso_read_data_polling(void)
{
    // TODO: To be improved after the sensor is available
}

#endif
