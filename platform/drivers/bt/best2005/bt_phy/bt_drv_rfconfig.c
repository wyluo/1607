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
#include "plat_types.h"
#include "hal_i2c.h"
#include "hal_uart.h"
#include "bt_drv.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "tgt_hardware.h"
#include "bt_drv_internal.h"
#include "bt_drv_2005_internal.h"
#include "hal_chipid.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "pmu.h"
#include "iqcorrect.h"
#include "hal_btdump.h"
#include "bt_drv_iq_common.h"
#include <string.h>

#define AUTO_CAL                                0

#ifndef BT_RF_MAX_XTAL_TUNE_PPB
// Default 10 ppm/bit or 10000 ppb/bit
#define BT_RF_MAX_XTAL_TUNE_PPB                 10000
#endif

#ifndef BT_RF_XTAL_TUNE_FACTOR
// Default 0.2 ppm/bit or 200 ppb/bit
#define BT_RF_XTAL_TUNE_FACTOR                  200
#endif

#define XTAL_FCAP_NORMAL_SHIFT                  0
#define XTAL_FCAP_NORMAL_MASK                   (0x1FF << XTAL_FCAP_NORMAL_SHIFT)
#define XTAL_FCAP_NORMAL(n)                     BITFIELD_VAL(XTAL_FCAP_NORMAL, n)

#define BT_XTAL_CMOM_DR                         (1 << 9)

#define RF_REG_XTAL_FCAP                        0x95
#define RF_REG_XTAL_CMOM_DR                     0x95

#define SPI_TRIG_RX_NEG_TIMEOUT                 MS_TO_TICKS(3)

#define SPI_TRIG_NEG_TIMEOUT                    SPI_TRIG_RX_NEG_TIMEOUT

enum BIT_OFFSET_CMD_TYPE_T
{
    BIT_OFFSET_CMD_STOP = 0,
    BIT_OFFSET_CMD_START,
    BIT_OFFSET_CMD_ACK,
};

struct TX_PWR_SELECT_ITEM
{
    float pwr_dbm;
    uint16_t pwr_val;
};

struct bt_drv_tx_table_t
{
    uint16_t tbl[16][3];
};


static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {16, 0x24},    //16dbm
    {15, 0x23},    //15dbm
    {14, 0x22},    //14dbm
    {13, 0x21},    //13dbm
    {12, 0x20},    //12dbm
    {11, 0x16},    //11dbm
    {10, 0x15},    //10dbm
    {9,  0x14},    //9dbm
    {8,  0x13},    //8dbm
    {7,  0x12},    //7dbm
    {6,  0x11},    //6dbm
    {5,  0x10},    //5dbm
    {4,  0x07},    //4dbm
    {3,  0x06},    //3dbm
    {2,  0x05},    //2dbm
    {1,  0x04},    //1dbm
    {0,  0x03},    //0dbm
    {-1, 0x02},    //-1dbm
    {-2, 0x01},    //-2dbm
    {-3, 0x00},    //-3dbm
};

struct RF_SYS_INIT_ITEM
{
    uint16_t reg;
    uint16_t set;
    uint16_t mask;
    uint16_t delay;
};

static const struct RF_SYS_INIT_ITEM rf_sys_init_tbl[] =
{
    {0x00A6, 0x1E4E<<0, 0x3FFF<<0, 0},
    {0x009D, 0x0002<<8, 0x000F<<8, 0},
    {0x00D0, 0x0003<<7, 0x000F<<7, 0},
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x00c1, 0x1B80, 0},//padrv fixed gain
    {0x00cb, 0x3902, 0},//pa cascode bias
    {0x00cc, 0x80E4, 0},//pa bias
    {0x00cb, 0x3800, 0},
    {0x00cd, 0x9030, 0},//in band flatness tuing
    {0x00a0, 0x2908, 0},//tune rfpll bw
    {0x0120, 0x3016, 0},//logen in div25 mode
    {0x0121, 0x0350, 0},//vco tx in div25 mode

    {0x0023, 0x28BF, 0},
    {0x0027, 0x2A00, 0},
    {0x0028, 0x3E10, 0},
    {0x002b, 0x0800, 0},
    {0x002c, 0x246C, 0},
    {0x0051, 0x0350, 0},
    {0x0081, 0x0703, 0},
    {0x0090, 0x3848, 0},
    {0x0092, 0x8128, 0},
    {0x0095, 0x0030, 0},
    {0x0096, 0x1957, 0},
    {0x009b, 0x3748, 0},
    {0x009c, 0x2861, 0},
    {0x00bf, 0x1802, 0},
    {0x00c1, 0x1A80, 0},
    {0x00ce, 0x00A4, 0},
    {0x0120, 0x301A, 0},
    {0x013b, 0x042A, 0},
    {0x013c, 0x2850, 0},
    {0x013d, 0x06E4, 0},
    {0x013e, 0x157F, 0},
    {0x013f, 0x0885, 0},

    //rx gain
    {0x0039,0X6878,0},//gain idx 0
    {0x0041,0X034D,0},

    {0x003a,0X485C,0},//gain idx 1
    {0x0042,0X01C6,0},

    {0x003b,0X285C,0},//gain idx 2
    {0x0043,0X01CD,0},

    {0x003c,0X2835,0},//gain idx 3
    {0x0044,0X01C4,0},

    {0x003d,0X2905,0},//gain idx 4
    {0x0045,0X02CD,0},

    {0x003e,0X0115,0},//gain idx 5
    {0x0046,0X01CB,0},

    {0x003f,0X0305,0},//gain idx 6
    {0x0047,0x023B,0},

    {0x0040,0X0305,0},//gain idx 7
    {0x0048,0X01A2,0},
};

struct btdrv_customer_rf_config_t btdrv_rf_customer_config;
void bt_drv_rf_sdk_init(void)
{
    BT_DRV_TRACE(0,"SDK default rf config");
    btdrv_rf_customer_config.config_xtal_en = false;//get value from NV
    btdrv_rf_customer_config.xtal_cap_val = 0;//get value from NV
    //config TX power in dbm
    btdrv_rf_customer_config.config_tx_pwr_en = true;
    btdrv_rf_customer_config.bt_tx_max_pwr  = TX_PWR_16DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_12DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_8DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_5DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_1DBM;//in dbm

    btdrv_rf_customer_config.le_tx_max_pwr  = TX_PWR_15DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_12DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_8DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_5DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_1DBM;//in dbm
    //init BLE convert table
    btdrv_txpwr_conv_tbl[0] = btdrv_rf_customer_config.le_tx_idx0_pwr;
    btdrv_txpwr_conv_tbl[1] = btdrv_rf_customer_config.le_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[2] = btdrv_rf_customer_config.le_tx_idx2_pwr;
    btdrv_txpwr_conv_tbl[3] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[4] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_txpwr_conv_tbl[5] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_txpwr_conv_tbl[6] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_txpwr_conv_tbl[7] = btdrv_rf_customer_config.le_tx_max_pwr;
}

void bt_drv_rf_set_customer_config(struct btdrv_customer_rf_config_t* config)
{
    memset(&btdrv_rf_customer_config, 0, sizeof(struct btdrv_customer_rf_config_t));
    if(config !=NULL)
    {
        btdrv_rf_customer_config = *config;
    }
    else
    {
        bt_drv_rf_sdk_init();
    }
}

static uint16_t bt_rf_txpwr_reg_get(uint8_t idx)
{
    uint16_t rf_reg = 0;
    switch(idx)
    {
        case TX_PWR_IDX_0:
            rf_reg = RF_TX_PWR_IDX0_REG;
            break;
        case TX_PWR_IDX_1:
            rf_reg = RF_TX_PWR_IDX1_REG;
            break;
        case TX_PWR_IDX_2:
            rf_reg = RF_TX_PWR_IDX2_REG;
            break;
        case TX_PWR_IDX_3:
            rf_reg = RF_TX_PWR_IDX3_REG;
            break;
        case TX_PWR_IDX_MAX:
            rf_reg = RF_TX_PWR_IDX4_REG;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
    return rf_reg;
}

uint16_t ble_rf_txpwr_reg_get(uint8_t idx)
{
    uint16_t rf_reg = 0;
    switch(idx)
    {
        case TX_PWR_IDX_0:
            rf_reg = RF_TX_PWR_IDX0_REG;
            break;
        case TX_PWR_IDX_1:
            rf_reg = RF_TX_PWR_IDX1_REG;
            break;
        case TX_PWR_IDX_2:
            rf_reg = RF_TX_PWR_IDX2_REG;
            break;
        case TX_PWR_IDX_3:
            rf_reg = RF_TX_PWR_IDX3_REG;
            break;
        case TX_PWR_IDX_MAX:
            rf_reg = RF_TX_PWR_IDX4_REG;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR BLE tx pwr idx=%d", idx);
            break;
    }

    return rf_reg;
}

int rf_reg_txpwr_val_get(int8_t txpwr_dbm, uint16_t *reg_pwr)
{
    uint32_t txpwr_val = 0;
    uint16_t i = 0;
    uint16_t tbl_size;
    tbl_size = sizeof(tx_pwr_select)/sizeof(tx_pwr_select[0]);
    for(i=0; i< tbl_size; i++){
        if(tx_pwr_select[i].pwr_dbm == txpwr_dbm){
            *reg_pwr = tx_pwr_select[i].pwr_val;
        }
    }
    return txpwr_val;
}

static void bt_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint16_t tx_pwr_val = 0;
    uint16_t rf_reg = bt_rf_txpwr_reg_get(idx);

    rf_reg_txpwr_val_get(val_in_dbm, &tx_pwr_val);
    BTRF_REG_SET_FIELD(rf_reg, 0x3F, 0, tx_pwr_val);

    BT_DRV_TRACE(2, "BT:TX pwr reg=0x%x,[in:%d dbm,out:0x%04x]", rf_reg, val_in_dbm, tx_pwr_val);
}

static void bt_drv_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint16_t tx_pwr_val = 0;
    uint16_t rf_reg = ble_rf_txpwr_reg_get(idx);

    rf_reg_txpwr_val_get(val_in_dbm, &tx_pwr_val);
    BTRF_REG_SET_FIELD(rf_reg, 0x3F, 6, tx_pwr_val);

    BT_DRV_TRACE(2, "BLE:TX pwr reg=0x%x,[in:%d dbm,out:0x%04x]", rf_reg, val_in_dbm, tx_pwr_val);
}

void bt_drv_tx_pwr_init(void)
{
    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;

    if(cfg.config_tx_pwr_en == true)
    {
        //BT
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_0, cfg.bt_tx_idx0_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_MAX, cfg.bt_tx_max_pwr);
        //BLE
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_0, cfg.le_tx_idx0_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_MAX, cfg.le_tx_max_pwr);
    }
    else
    {
        ASSERT(0, "BT_DRV:pls check TX pwr config");
    }
}

void btdrv_rf_log_delay_calibration_self(void)
{
    uint32_t dig_reg_default;
    uint16_t log_dll_dly2;
    uint16_t log_dll_dly1;
    uint16_t val;

    BT_DRV_TRACE(0, "%s start", __func__);
    dig_reg_default = BTDIGITAL_REG(0xd0220c00);

    // tx on 2448 test_freq 2MHz
    BTDIGITAL_REG_WR(0xd0220c00, 0xa002e);
    btdrv_delay(1);

    BTRF_REG_GET_FIELD(0x58, 0x7F, 7, log_dll_dly2);
    BTRF_REG_GET_FIELD(0x58, 0x7F, 0, log_dll_dly1);
    BT_DRV_TRACE(0, "log_dll_dly2:0x%x, log_dll_dly1:0x%x", log_dll_dly2, log_dll_dly1);
    BTRF_REG_SET_FIELD(0x2e, 0x7F, 7, log_dll_dly2);
    BTRF_REG_SET_FIELD(0x2e, 0x7F, 0, log_dll_dly1);

    btdrv_read_rf_reg(0x2e, &val);
    BT_DRV_TRACE(0, "check 0x2E=0x%x", val);

    BTRF_REG_SET_FIELD(0x2d, 0x7, 11, 0x7);
    BTRF_REG_SET_FIELD(0xc4, 0x1, 0, 0x0);
    BTDIGITAL_REG_WR(0xd0220c00, dig_reg_default);
    BT_DRV_TRACE(0, "%s end", __func__);
}

uint8_t btdrv_rf_init(void)
{
    uint16_t value = 0;
    const uint16_t (*rf_init_tbl_p)[3] = NULL;
    uint32_t tbl_size = 0;
    //uint8_t ret;
    uint8_t i;

    rf_init_tbl_p = &rf_init_tbl_1[0];
    tbl_size = ARRAY_SIZE(rf_init_tbl_1);

    for(i=0; i< tbl_size; i++)
    {
        btdrv_write_rf_reg(rf_init_tbl_p[i][0],rf_init_tbl_p[i][1]);
        if(rf_init_tbl_p[i][2] !=0)
            btdrv_delay(rf_init_tbl_p[i][2]);//delay
        btdrv_read_rf_reg(rf_init_tbl_p[i][0],&value);
        BT_DRV_TRACE(2,"reg=%x,v=%x",rf_init_tbl_p[i][0],value);
    }

    for (i = 0; i < ARRAY_SIZE(rf_sys_init_tbl); i++)
    {
        btdrv_read_rf_reg(rf_sys_init_tbl[i].reg, &value);
        value = (value & ~rf_sys_init_tbl[i].mask) | (rf_sys_init_tbl[i].set & rf_sys_init_tbl[i].mask);
        if (rf_sys_init_tbl[i].delay)
        {
            btdrv_delay(rf_sys_init_tbl[i].delay);
        }
        btdrv_write_rf_reg(rf_sys_init_tbl[i].reg, value);
    }
    //customer option
    bt_drv_rf_set_customer_config(NULL);
    //TX power init
    bt_drv_tx_pwr_init();

    btdrv_rf_log_delay_calibration_self();

    return 1;
}

void bt_drv_rf_set_bt_sync_agc_enable(bool enable)
{
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0x22,&val_e2);
    if(enable)
    {
        //open rf new sync agc mode
        val_e2 |= (1<<3);
    }
    else
    {
        //close rf new sync agc mode
        val_e2 &= ~(1<<3);
    }
    btdrv_write_rf_reg(0x22,val_e2);
}

void bt_drv_rf_set_ble_sync_agc_enable(bool enable)
{
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0x22,&val_e2);
    if(enable)
    {
        //open rf new sync agc mode
        val_e2 |= (1<<2);
    }
    else
    {
        //close rf new sync agc mode
        val_e2 &= ~(1<<2);
    }
    btdrv_write_rf_reg(0x22,val_e2);
}


