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
#include "bt_drv_2007_internal.h"
#include "hal_chipid.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "pmu.h"
#include "iqcorrect.h"
#include "hal_btdump.h"
#include "bt_drv_iq_common.h"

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

// static uint16_t xtal_fcap = DEFAULT_XTAL_FCAP;
// static uint16_t init_xtal_fcap = DEFAULT_XTAL_FCAP;

struct bt_drv_tx_table_t
{
    uint16_t tbl[16][3];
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
    {0x00A6,0x1E6E<<0, 0x3FFF<<0, 0},
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x00c1, 0x1B80, 0},//padrv fixed gain
    {0x00cb, 0x3902, 0},//pa cascode bias
    {0x00cc, 0x8104, 0},//pa bias
    {0x00cd, 0x9030, 0},//in band flatness tuing
    {0x00a0, 0x2908, 0},//tune rfpll bw
    {0x0120, 0x3016, 0},//logen in div25 mode
    {0x0121, 0x0350, 0},//vco tx in div25 mode

    {0x0023, 0x289F, 0},
    {0x0027, 0x2A00, 0},
    {0x0028, 0x6E10, 0},
    {0x002b, 0x0800, 0},
    {0x002c, 0x246C, 0},
    {0x0051, 0x0350, 0},
    {0x0081, 0x0703, 0},
    {0x0092, 0x8128, 0},
    {0x0095, 0x0030, 0},
    {0x0096, 0x1957, 0},
    {0x00bf, 0x1802, 0},
    {0x00ce, 0x00A4, 0},
    {0x013c, 0x2850, 0},
    {0x013d, 0x06E4, 0},
    {0x013e, 0x157F, 0},
    {0x013f, 0x0885, 0},

    //rx gain
    {0x0039,0X6878,1},//gain idx 0
    {0x0041,0X034B,1},

    {0x003a,0X485C,1},//gain idx 1
    {0x0042,0X01C6,1},

    {0x003b,0X285C,1},//gain idx 2
    {0x0043,0X01CD,1},

    {0x003c,0X2835,1},//gain idx 3
    {0x0044,0X01C4,1},

    {0x003d,0X2905,1},//gain idx 4
    {0x0045,0X02CD,1},

    {0x003e,0X0115,1},//gain idx 5
    {0x0046,0X01CB,1},

    {0x003f,0X0305,1},//gain idx 6
    {0x0047,0X01B3,1},

    {0x0040,0X0305,1},//gain idx 7
    {0x0048,0X019A,1},
};

void bt_drv_tx_pwr_init(void)
{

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

    bt_drv_tx_pwr_init();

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


