/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifdef TEST_I2C

#include "cmsis_os.h"
#include "hal_i2c.h"
#include "hal_trace.h"
#include <string.h>

/* Just modify the following macro *
 * and variable test_i2c_id_table/chip_id_reg_buf/chip_id_num
 * based on the different slave */
#define I2C_MODE_DEFAULT            HAL_I2C_API_MODE_SIMPLE     /**HAL_I2C_API_MODE_TASK  or  HAL_I2C_API_MODE_SIMPLE**/
#define I2C_USE_DMA                 0                           /**0  or  1**/
#define I2C_CLK_FREQ                (4 * 100 * 1000)
#define I2C_TEST_ADDR               0x44
#define I2C_CHIP_ID_REG_BYTE_NUM    2
#define I2C_CHIP_ID_NO_BYTE_NUM     1
#define I2C_ID_MAX_NUM              8

uint8_t test_i2c_id_table[I2C_ID_MAX_NUM] = {
    1,                                                          /**0:test_case disable i2c0,  1:test_case enable i2c0**/
#ifdef I2C1_BASE
    0,                                                          /**0:test_case disable i2c1,  1:test_case enable i2c1**/
#endif
#ifdef I2C2_BASE
    0,                                                          /**0:test_case disable i2c2,  1:test_case enable i2c2**/
#endif
#ifdef I2C3_BASE
    0,                                                          /**0:test_case disable i2c3,  1:test_case enable i2c3**/
#endif
#ifdef I2C4_BASE
    0,                                                          /**0:test_case disable i2c4,  1:test_case enable i2c4**/
#endif
#ifdef I2C5_BASE
    0,                                                          /**0:test_case disable i2c5,  1:test_case enable i2c5**/
#endif
#ifdef I2C6_BASE
    0,                                                          /**0:test_case disable i2c6,  1:test_case enable i2c6**/
#endif
#ifdef I2C7_BASE
    0,                                                          /**0:test_case disable i2c7,  1:test_case enable i2c7**/
#endif
};

uint8_t chip_id_reg_buf[I2C_CHIP_ID_REG_BYTE_NUM] = {0x37, 0x80,};
uint8_t chip_id_num[I2C_CHIP_ID_NO_BYTE_NUM] = {0,};

uint32_t i2c_task_done = 0;
void test_i2c_handler(enum HAL_I2C_ID_T id, uint32_t transfer_id,
                      const uint8_t *tx_buf, uint32_t tx_len,
                      const uint8_t *rx_buf, uint32_t rx_len,
                      enum HAL_I2C_ERRCODE_T errcode)
{
    i2c_task_done = 1;
    TRACE(0, "current i2c_id:%d, errcode:0x%08x", id, errcode);
}

void test_i2c(void)
{
    uint32_t ret = 0xFF;
    struct HAL_I2C_CONFIG_T i2c_cfg;
    memset(&(i2c_cfg), 0, sizeof(i2c_cfg));

    i2c_cfg.addr_as_slave = 0;
    i2c_cfg.as_master = true;
    i2c_cfg.mode = I2C_MODE_DEFAULT;
    i2c_cfg.rising_time_ns = 0;
    i2c_cfg.use_dma = I2C_USE_DMA;
    i2c_cfg.use_sync = 0;
    i2c_cfg.speed = I2C_CLK_FREQ;

    while (1) {
        //open
        for (uint8_t i = 0; i < I2C_ID_MAX_NUM; i++) {
            if (test_i2c_id_table[i] == 0)
                continue;
            ret = 0xFF;
            ret = hal_i2c_open((enum HAL_I2C_ID_T)i, &i2c_cfg);
            if (ret)
                TRACE(0, "i2c%d open fail, ret = 0x%x", i, ret);
            else
                TRACE(0, "i2c%d open success", i);
        }
        TRACE(0, "  ");

        //recv
        for (uint8_t i = 0; i < I2C_ID_MAX_NUM; i++) {
            if (test_i2c_id_table[i] == 0)
                continue;
            ret = 0xFF;
            memset(chip_id_num, 0, I2C_CHIP_ID_NO_BYTE_NUM);
            if (i2c_cfg.mode == HAL_I2C_API_MODE_SIMPLE) {
                ret = hal_i2c_simple_recv((enum HAL_I2C_ID_T)i, I2C_TEST_ADDR, chip_id_reg_buf, I2C_CHIP_ID_REG_BYTE_NUM, chip_id_num, I2C_CHIP_ID_NO_BYTE_NUM);
            } else if (i2c_cfg.mode == HAL_I2C_API_MODE_TASK) {
                ret = hal_i2c_task_recv((enum HAL_I2C_ID_T)i, I2C_TEST_ADDR, chip_id_reg_buf, I2C_CHIP_ID_REG_BYTE_NUM, chip_id_num, I2C_CHIP_ID_NO_BYTE_NUM, 0, test_i2c_handler);
                while (i2c_task_done == 0) {
                    osDelay(1);
                }
                i2c_task_done = 0;
            }
            for (uint32_t i = 0; i < I2C_CHIP_ID_NO_BYTE_NUM; i++) {
                TRACE(0, "i2c_recv pdata[%d]:0x%x ", i, chip_id_num[i]);
            }
            TRACE(0, "i2c_recv i2c%d, speed:%d ret=0x%x", i, i2c_cfg.speed, ret);
            osDelay(100);
        }
        TRACE(0, "  ");

        TRACE(0, "  ");
        //close
        for (uint8_t i = 0; i < I2C_ID_MAX_NUM; i++) {
            if (test_i2c_id_table[i] == 0)
                continue;
            ret = hal_i2c_close((enum HAL_I2C_ID_T)i);
            TRACE(0, "i2c%d close ret=0x%x", i, ret);
            ret = 0xFF;
        }
        TRACE(0, "  ");
        osDelay(1000);
    }
}
#endif


