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
#include <string.h>
#include "plat_types.h"
#include "bt_drv.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "bt_drv_1600_internal.h"
#include "hal_chipid.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "pmu.h"
#include "reg_xtal_best1600.h"
#include "xtal_best1600.h"
#ifdef __RF_INIT_XTAL_CAP_FROM_NV__
#include "nvrecord_dev.h"
#endif
#include "bt_drv_iq_common.h"

static enum HAL_CHIP_METAL_ID_T bt_metal_id;

//value
#define TX_PWR_16dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xb4c : 0xb56)
#define TX_PWR_15dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xb4a : 0xb52)
#define TX_PWR_14dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xb48 : 0xa55)
#define TX_PWR_13dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xb47 : 0xa52)
#define TX_PWR_12dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xb46 : 0xa50)
#define TX_PWR_11dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xb0c : 0xba7)
#define TX_PWR_10dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xb08 : 0xaaa)
#define TX_PWR_9dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xa09 : 0xaa0)
#define TX_PWR_8dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xa08 : 0xa9a)
#define TX_PWR_7dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xa8b : 0x7a0)
#define TX_PWR_6dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xa89 : 0x6a0)
#define TX_PWR_5dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0xa88 : 0x698)
#define TX_PWR_4dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x996 : 0x694)
#define TX_PWR_3dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x993 : 0x690)
#define TX_PWR_2dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x990 : 0x68e)
#define TX_PWR_1dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x591 : 0x68c)
#define TX_PWR_0dbm_VAL  ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x58e : 0x68a)
#define TX_PWR_N1dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x58c : 0x689)
#define TX_PWR_N2dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x58a : 0x687)
#define TX_PWR_N3dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x589 : 0x592)
#define TX_PWR_N4dbm_VAL ((bt_metal_id == HAL_CHIP_METAL_ID_0) ? 0x587 : 0x590)

#ifndef BT_RF_MAX_XTAL_TUNE_PPB
// Default 10 ppm/bit or 10000 ppb/bit
#define BT_RF_MAX_XTAL_TUNE_PPB                 10000
#endif

#ifndef BT_RF_XTAL_TUNE_FACTOR
// Default 0.2 ppm/bit or 200 ppb/bit
#define BT_RF_XTAL_TUNE_FACTOR                  200
#endif

static uint16_t xtal_fcap = DEFAULT_XTAL_FCAP;
static uint16_t init_xtal_fcap = DEFAULT_XTAL_FCAP;

struct RF_SYS_INIT_ITEM
{
    uint16_t reg;
    uint16_t set;
    uint16_t mask;
    uint16_t delay;
};

static const struct RF_SYS_INIT_ITEM rf_sys_init_tbl[] =
{
    {0x00E9,0x0000,0x000F,1},
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x01,0x0201,1},
    {0x02,0x0808,1},
    {0x03,0x0A09,1},
    {0x04,0x0C1E,1},
    {0x06,0x0C01,1},
    {0x0E,0x0C00,1},
    {0x12,0xFAAD,1},
    {0x16,0x57F4,1},    //0x16[5:4] write 2'b11, fix voltage difference between the two modules in rfpll is large
    {0x21,0x0026,1},    //cnt_en
    {0x28,0x4400,1},    //Fix txpll probabilistic locking to incorrect frequency
    {0x37,0x08BE,1},    //BT/BLE use the same RX gain table
    {0x4D,0x8FAD,1},
    {0x4E,0X8E2D,1},
    {0x4F,0X8E2D,1},
    {0x50,0X8E2D,1},
    {0x51,0X8E2D,1},
    {0x52,0X8E2D,1},
    {0x53,0X8E2D,1},
    {0x54,0X8E2D,1},
    {0x55,0x00C2,1},    //BT/BLE RX gain idx 0
    {0x56,0x00C3,1},    //BT/BLE RX gain idx 1
    {0x57,0x00B3,1},    //BT/BLE RX gain idx 2
    {0x58,0x00A3,1},    //BT/BLE RX gain idx 3
    {0x59,0x0093,1},    //BT/BLE RX gain idx 4
    {0x5A,0x00B3,1},    //BT/BLE RX gain idx 5
    {0x5B,0x00A3,1},    //BT/BLE RX gain idx 6
    {0x5C,0x008B,1},    //BT/BLE RX gain idx 7
    {0x66,0x44B8,1},    //BLE2M LP ADC
    {0x67,0x4400,1},    //filter cap
    {0x9D,0x553C,1},
    {0x9B,0x1FD0,1},    //increase txdco_rbit, optimize acp
    {0x11,0x5195,1},    //div
    {0x15,0x0C00,1},
    {0x18,0x26BA,1},
    {0x19,0x010A,1},    //Fix some channel PLL locking is slow
    {0x1E,0x0066,1},    //tx lo opt 0110 0110
    {0x25,0x4400,1},
    {0x26,0x0a90,1},
    {0xA0,0x1220,1},
    {0xAF,0x4040,1},    //txflt gain
    {0xB1,0x07EC,1},    //enhace tmx driving & channel pwr flatness By walker 20211006
    {0xB3,0x1130,1},    //padrv gain
    {0xBE,0x950C,1},
    {0x81,0x2400,1},
    {0x82,0x4815,1},
    {0x90,0x59D9,1},
    {0x94,0x3f00,1},
    {0x95,0x2011,1},
    {0x96,0x4408,1},
    {0x97,0x46DC,1},
    {0x98,0x1411,1},
    {0x99,0x0044,1},
    {0x8b,0x3000,1},    //dac comp en
    {0x8E,0x259B,1},    //rxflt
    {0x8D,0x0409,1},    //rx i2v
    {0x8C,0x0500,1},
    {0xA5,0xF7D5,1},    //rx vco
    {0x93,0x4494,1},    //tst buffer rx
    {0x91,0x0285,1},
    {0x104,0X4789,1},
    {0x105,0X4409,1},
    {0x106,0X0401,1},
    {0x107,0X0411,1},
    {0x108,0X0421,1},
    {0x109,0X0421,1},
    {0x10A,0X0431,1},
    {0x10B,0X0471,1},
    {0x10C,0X478B,1},
    {0x10D,0X478B,1},
    {0x10E,0X478B,1},
    {0x10F,0X478B,1},
    {0x110,0X478B,1},
    {0x111,0x0403,1},
    {0x112,0x0403,1},
    {0x113,0x0403,1},
    {0x1E7,0x1E87,1},
    {0x124,0x8F94,1},
    {0x125,0x8CA6,1},
    {0x126,0x80A6,1},
    {0x127,0x8030,1},
    {0x128,0x8030,1},
    {0x129,0x8030,1},
    {0x12A,0x8030,1},
    {0x12B,0x8030,1},
    {0x17D,0x2301,1},
    {0x223,0x0007,1},
    {0x224,0x0026,1},
    {0x225,0x0026,1},
    {0x226,0x0030,1},
    {0x227,0x0030,1},
    {0x228,0x0030,1},
    {0x229,0x0030,1},
    {0x22A,0x0030,1},
    {0xA4,0x7FE0,1},    //rx loss pkt low temp
    {0x309,0x0800,1},   //rx loss pkt normal temp
    //for 3M
    {0x38, 0xFF00},
    {0x1E9, 0x10},
    {0x1EA, 0x10},
    {0x1EB, 0x10},
    {0x1EC, 0x1},
    {0x1ED, 0x10},
    {0x1EE, 0x10},
    {0x1EF, 0x10},
    {0x1F0, 0x10},
    {0x203, 0x0038},
};

void bt_drv_rf_set_bt_hw_agc_enable(bool enable)
{
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0xb6,&val_e2);
    if(enable)
    {
        //open rf bt hw agc mode
        val_e2 |= (1<<1);
    }
    else
    {
        //close rf bt hw agc mode
        val_e2 &= ~(1<<1);
    }
    btdrv_write_rf_reg(0xb6,val_e2);
}

void bt_drv_rf_set_ble_hw_agc_enable(bool enable)
{
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0xb7,&val_e2);
    if(enable)
    {
        //open rf ble hw agc mode
        val_e2 |= (1<<11);
    }
    else
    {
        //close rf ble hw agc mode
        val_e2 &= ~(1<<11);
    }
    btdrv_write_rf_reg(0xb7,val_e2);
}

void bt_drv_rf_set_afh_monitor_gain(void)
{
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0x1e4,&val_e2);//reg_bt_i2v_rin_afh[6:4]
    //i2v_rin_afh = 2 i2v_stb_afh=1
    val_e2 &= ~(7<<4);
    val_e2 |= (2<<4);
    val_e2 &= ~(7<<12); //reg_bt_i2v_stb_afh[14:12]
    val_e2 |= (1<<12); //reg_bt_i2v_stb_afh[14:12]
    btdrv_write_rf_reg(0x1e4,val_e2);


    btdrv_read_rf_reg(0x3cb,&val_e2); //lna_ic = 0 , i2v_gain = 7  lna_ldo_ic = 0xb
    val_e2 &= ~(0xf<<0);//reg_bt_i2v_gain_afh[3:0]
    val_e2 |= (7<<0);

    val_e2 &= ~(3<<4);//reg_bt_adc_vin_sel_afh[5:4]
    val_e2 |= (1<<4);

    val_e2 &= ~(0xF<<8);//reg_bt_lna_ldo_ic_afh[11:8]
    val_e2 |= (0x5<<8);

    val_e2 &= ~(7<<12);// reg_bt_lna_ic_afh[14:12]

    val_e2 &= ~(3<<6);//reg_bt_adc_vin_sel_normal[7:6]
    val_e2 |= (1<<6);

    btdrv_write_rf_reg(0x3cb,val_e2);


    btdrv_read_rf_reg(0x3cc,&val_e2); //flt = 7, hg_en=0, hg=0, rpass=11, rin=00,rfflt=0

    val_e2 = 0x1E0C;

    btdrv_write_rf_reg(0x3cc,val_e2);
}

uint32_t btdrv_rf_get_max_xtal_tune_ppb(void)
{
    return BT_RF_MAX_XTAL_TUNE_PPB;
}

uint32_t btdrv_rf_get_xtal_tune_factor(void)
{
    return BT_RF_XTAL_TUNE_FACTOR;
}

void btdrv_rf_init_xtal_fcap(uint32_t fcap)
{
    xtal_fcap = SET_BITFIELD(xtal_fcap, REG_BT_XTAL_CMOM, fcap);
    init_xtal_fcap = xtal_fcap;
    xtal_bt_xtal_cmom_set(xtal_fcap);
}

uint32_t btdrv_rf_get_init_xtal_fcap(void)
{
    return GET_BITFIELD(init_xtal_fcap, REG_BT_XTAL_CMOM);
}

uint32_t btdrv_rf_get_xtal_fcap(void)
{
    uint16_t val = xtal_bt_xtal_cmom_get();
    return val;
}

void btdrv_rf_set_xtal_fcap(uint32_t fcap, uint8_t is_direct)
{
}

int btdrv_rf_xtal_fcap_busy(uint8_t is_direct)
{
    return 0;
}

uint32_t btdrv_rf_bit_offset_get(void)
{
    return 0;
}

uint16_t btdrv_rf_bitoffset_get(uint8_t conidx)
{
    return bt_drv_reg_op_bitoff_getf(conidx);
}

void btdrv_rf_log_delay_cal(void)
{
    unsigned short read_value;
    unsigned short write_value;
    BT_DRV_TRACE(1,"%s", __func__);
    BTDIGITAL_REG(0xd0340020) = 0x010e01c0;
    BT_DRV_TRACE(1,"0xd0340020 =%x\n",BTDIGITAL_REG(0xd0340020) );

    btdrv_write_rf_reg(0xd4, 0x000f);
    btdrv_write_rf_reg(0xd5, 0x4000);
    btdrv_write_rf_reg(0xd2, 0x1003);
    btdrv_write_rf_reg(0xa7, 0x004e);
    btdrv_write_rf_reg(0xd4, 0x0000);
    btdrv_write_rf_reg(0xd5, 0x4002);

    BTDIGITAL_REG(0xd0340020) = 0x030e01c1;
    BT_DRV_TRACE(1,"0xd0340020 =%x\n",BTDIGITAL_REG(0xd0340020) );

    btdrv_delay(1);

    btdrv_write_rf_reg(0xd2, 0x5003);

    btdrv_delay(1);

    btdrv_read_rf_reg(0x1e2, &read_value);
    BT_DRV_TRACE(1,"0x1e2 read_value:%x\n",read_value);
    if(read_value == 0xff80)
    {
        btdrv_write_rf_reg(0xd3, 0xffff);
    }
    else
    {
        write_value = ((read_value>>7)&0x0001) | ((read_value & 0x007f)<<1) | ((read_value&0x8000)>>7) | ((read_value&0x7f00)<<1);
        BT_DRV_TRACE(1,"d3 write_value:%x\n",write_value);
        btdrv_write_rf_reg(0xd3, write_value);
    }
    btdrv_delay(1);

    BTDIGITAL_REG(0xd0340020) = 0x010e01c0;
    BT_DRV_TRACE(1,"0xd0340020 =%x\n",BTDIGITAL_REG(0xd0340020) );


    btdrv_write_rf_reg(0xd4, 0x000f);
    btdrv_write_rf_reg(0xd2, 0x1003);
    btdrv_write_rf_reg(0xd5, 0x4000);

}

void btdrv_rf_log_delay_cal_init(void)
{
    unsigned short read_value;
    uint16_t rf_f5_13_7, rf_f5_6_0 = 0;

    BT_DRV_TRACE(1,"%s", __func__);

    BTDIGITAL_REG(0xd0220c00) = 0x000A002A;

    //init
    btdrv_write_rf_reg(0x29c, 0xffb3);
    btdrv_write_rf_reg(0x29d, 0x001f);

    //cal flow
    btdrv_write_rf_reg(0xc2, 0x0);
    //bit9 : reg_rstn_log_cal
    btdrv_read_rf_reg(0xbe, &read_value);
    read_value |= (1 << 9);
    btdrv_write_rf_reg(0xbe, read_value);
    //reg_bt_log_cal_en
    btdrv_read_rf_reg(0x3af, &read_value);
    read_value |= (1 << 0);
    btdrv_write_rf_reg(0x3af, read_value);

    //log_cal_value[14:0]
    btdrv_read_rf_reg(0xf5, &read_value);
    BT_DRV_TRACE(0,"0xf5=0x%x",read_value);
    rf_f5_13_7 = (read_value & 0x3f80) >> 7;
    rf_f5_6_0  = (read_value & 0x7f);

    //0xc2 reg_fdata1[7:1] | 0xc2 reg_fdata2[15:9] | bit0:reg_fdata1_dr | bit8:reg_fdata2_dr
    btdrv_read_rf_reg(0xc2, &read_value);
    read_value = 0x0;
    read_value |= ((rf_f5_6_0 << 1) | (rf_f5_13_7 << 9) | (1<<0) | (1<<8));
    btdrv_write_rf_reg(0xc2, read_value);
    BT_DRV_TRACE(0,"0xc2=0x%x",read_value);

    //cal done
    btdrv_read_rf_reg(0xbe, &read_value);
    read_value &= ~(1 << 9);
    btdrv_write_rf_reg(0xbe, read_value);

    btdrv_read_rf_reg(0x3af, &read_value);
    read_value &= ~(1 << 0);
    btdrv_write_rf_reg(0x3af, read_value);

    BTDIGITAL_REG(0xd0220c00) = 0x0;
}

//rf Image calib
static uint16_t reg9b_val_save = 0;
static uint16_t reg9d_val_save = 0;
static bool vco_tx_currnet_maxed = false;

enum RF_VCO_DRV_CHIP_TYPE_T {
    RF_VCO_DRV_TYPE_0,
    RF_VCO_DRV_TYPE_1,
    RF_VCO_DRV_TYPE_2,
    RF_VCO_DRV_TYPE_3,

    RF_VCO_DRV_TYPE_QTY,
};

// version bit[0] = efuseD bit15, version bit[1] = efuseE bit11
struct RF_VCO_DRV_CALIIBRATION_MAP {
    enum RF_VCO_DRV_CHIP_TYPE_T type;
    uint16_t version;
};

static const struct RF_VCO_DRV_CALIIBRATION_MAP chip_tbl[] = {
    {RF_VCO_DRV_TYPE_0,     0x0},
    {RF_VCO_DRV_TYPE_1,     0x1},
    {RF_VCO_DRV_TYPE_2,     0x2},
    {RF_VCO_DRV_TYPE_3,     0x3},
};

static enum RF_VCO_DRV_CHIP_TYPE_T btdtv_rf_vco_calib_chip_match(void)
{
    int i;
    uint16_t efuseD_val;
    uint16_t efuseE_val;
    uint16_t version = 0;
    enum RF_VCO_DRV_CHIP_TYPE_T chip_type = RF_VCO_DRV_TYPE_QTY;

    pmu_get_efuse(PMU_EFUSE_PAGE_RESERVED_13, &efuseD_val);
    pmu_get_efuse(PMU_EFUSE_PAGE_SAR_VREF, &efuseE_val);
    efuseD_val = !!(efuseD_val & (1 << 15));
    efuseE_val = !!(efuseE_val & (1 << 11));

    version = efuseD_val << 0;
    version |= efuseE_val << 1;

    for (i = 0; i < ARRAY_SIZE(chip_tbl); i++) {
        if (chip_tbl[i].version == version) {
            chip_type = chip_tbl[i].type;
            break;
        }
    }
    BT_DRV_TRACE(0, "%s chip_type/version:%d/0x%x", __func__, chip_type, version);

    return chip_type;
}

void btdtv_rf_vco_calib(void)
{
    uint16_t addr = 0;
    enum RF_VCO_DRV_CHIP_TYPE_T chip_type = RF_VCO_DRV_TYPE_QTY;

    chip_type = btdtv_rf_vco_calib_chip_match();

    switch (chip_type) {
        case RF_VCO_DRV_TYPE_0:
            BT_DRV_TRACE(0, "%s Invalid efuse, use default value!", __func__);
            break;
        case RF_VCO_DRV_TYPE_1:
        case RF_VCO_DRV_TYPE_2:
        case RF_VCO_DRV_TYPE_3:
            BTRF_REG_SET_FIELD(0x9B, 0x7f, 6, 0x7f);
            BTRF_REG_SET_FIELD(0x9D, 0x7, 0, 5);
            vco_tx_currnet_maxed = true;
            break;
        default:
            break;
    }

    addr = 0x9b;
    btdrv_read_rf_reg(addr, &reg9b_val_save);
    BT_DRV_TRACE(0, "%s chk %04x=%04x", __func__, addr, reg9b_val_save);
    addr = 0x9d;
    btdrv_read_rf_reg(addr, &reg9d_val_save);
    BT_DRV_TRACE(0, "%s chk %04x=%04x", __func__, addr, reg9d_val_save);
}

void btdtv_rf_vco_drv_workaround(int temperature_celsius)
{
    static bool need_workaround = true;
    uint16_t vco_tx_ldo_vres;

    BT_DRV_TRACE(0, "%s temperature_celsius:%d, need_workaround:%d", __func__, temperature_celsius, need_workaround);
    if (temperature_celsius <= 0 && need_workaround) {
        BTRF_REG_GET_FIELD(0x9D, 0x7, 0, vco_tx_ldo_vres);
        if (vco_tx_ldo_vres < 0x7) {
            vco_tx_ldo_vres++;
        }
        BTRF_REG_SET_FIELD(0x9D, 0x7, 0, vco_tx_ldo_vres);
        if (!vco_tx_currnet_maxed) {
            BTRF_REG_SET_FIELD(0x9B, 0x7f, 6, 0x7f);
        }
        need_workaround = false;
    } else if (temperature_celsius >= 10 && !need_workaround) {
        btdrv_write_rf_reg(0x9B, reg9b_val_save);
        btdrv_write_rf_reg(0x9D, reg9d_val_save);
        need_workaround = true;
    }
}

#ifdef RX_IQ_CAL

int bt_iqimb_test_ex (int mismatch_type);
void bt_iqimb_test_init(void);
extern int iq_gain;
extern int iq_phy;

void dataSort(int *arry,int len)
{
    for (int i = 0; i < len - 1; i++){
        for (int j = 0; j < len - 1 - i; j++){
            if (arry[j] > arry[j + 1]){
                int temp = arry[j + 1];
                arry[j + 1] = arry[j];
                arry[j] = temp;
            }
        }
    }
}

const uint16_t rx_cal_rfreg_set[][2] =
{
    {0xE8, 0x36B1},
    {0xE9, 0x1175},
    {0x3AD, 0x0038},
    {0xBF, 0x0D00},
    {0xC0,0x1E17},
    {0x1E4, 0x0025},
};

const uint16_t rx_cal_rfreg_store[][1] =
{
    {0xE8},
    {0xE9},
    {0x3AD},
    {0xBF},
    {0xC0},
    {0x1E4},
};

void btdrv_rx_iq_cal(void)
{
    //uint16_t val;
    uint8_t i;
    uint16_t value = 0;
    uint32_t tx_cal_digreg_store[6];

    //const uint16_t (*rx_cal_rfreg_set_p)[2];
    const uint16_t (*rx_cal_rfreg_store_p)[1];
    //uint32_t rx_reg_set_tbl_size = 0;

    tx_cal_digreg_store[0] = BTDIGITAL_REG(0xD0350214);
    tx_cal_digreg_store[1] = BTDIGITAL_REG(0xd0350218);
    tx_cal_digreg_store[2] = BTDIGITAL_REG(0xd0350240);
    tx_cal_digreg_store[3] = BTDIGITAL_REG(0xD0350300);
    tx_cal_digreg_store[4] = BTDIGITAL_REG(0xD035031c);
    tx_cal_digreg_store[5] = BTDIGITAL_REG(0xD0350320);

    rx_cal_rfreg_store_p = &rx_cal_rfreg_store[0];
    uint32_t rx_reg_store_tbl_size = ARRAY_SIZE(rx_cal_rfreg_store);
    uint16_t rx_cal_rfreg_store[rx_reg_store_tbl_size];
    BT_DRV_TRACE(0,"rx reg_store:\n");
    for(i=0; i< rx_reg_store_tbl_size; i++)
    {
        btdrv_read_rf_reg(rx_cal_rfreg_store_p[i][0],&value);
        rx_cal_rfreg_store[i] = value;
        BT_DRV_TRACE(2,"rx reg=%x,v=%x",rx_cal_rfreg_store_p[i][0],value);
    }


    BT_DRV_TRACE(1,"0xd0350214:%x\n",tx_cal_digreg_store[0]);
    BT_DRV_TRACE(1,"0xD0350218:%x\n",tx_cal_digreg_store[1]);
    BT_DRV_TRACE(1,"0xD0350240:%x\n",tx_cal_digreg_store[2]);
    BT_DRV_TRACE(1,"0xD0350300:%x\n",tx_cal_digreg_store[3]);
    BT_DRV_TRACE(1,"0xD035031c:%x\n",tx_cal_digreg_store[4]);
    BT_DRV_TRACE(1,"0xD0350320:%x\n",tx_cal_digreg_store[5]);

    bt_iqimb_test_init();

    BTDIGITAL_REG(0xd0350218) = 0x00000583;
    BTDIGITAL_REG(0xD0350214) = 0x0;
    BTDIGITAL_REG(0xD0350320) = 0x0001000F;
    BTDIGITAL_REG_SET_FIELD(0xD0350300, 7, 0, 3);
    BTDIGITAL_REG_SET_FIELD(0xD035031c, 0xf, 0, 1);
#ifdef BT_IF_750K
    BTDIGITAL_REG_SET_FIELD(0xD0350320, 0x7f, 0, 0xc);
#elif defined(BT_IF_1P05M)
    BTDIGITAL_REG_SET_FIELD(0xD0350320, 0x7f, 0, 0xf);
#endif
    BTDIGITAL_REG_SET_FIELD(0xd0350240, 0x1, 12, 1);

    while(1) {
        BTDIGITAL_REG(0xd0220c00) = 0x0;
        btdrv_delay(1);
        BTDIGITAL_REG(0xd0220c00) = 0x001BA096;
        BT_DRV_TRACE(1, "0xd0220c00=0x%x", BTDIGITAL_REG(0xd0220c00));
        btdrv_delay(1);
        bt_iqimb_test_ex(1);
        btdrv_delay(5*1000);
    }

    BTDIGITAL_REG(0xd0220c00) = 0x0;
    BTDIGITAL_REG_SET_FIELD(0xD035025c, 0x3, 2, 0);
    BT_DRV_TRACE(0,"25c:%x\n",BTDIGITAL_REG(0xd035025c));

    BT_DRV_TRACE(0,"reg_reset:\n");

    for(i=0; i< rx_reg_store_tbl_size; i++)
    {
        btdrv_write_rf_reg(rx_cal_rfreg_store_p[i][0],rx_cal_rfreg_store[i]);
        BTRF_REG_DUMP(rx_cal_rfreg_store_p[i][0]);
    }

    BTDIGITAL_REG(0xD0350214) = tx_cal_digreg_store[0];
    BTDIGITAL_REG(0xd0350218) = tx_cal_digreg_store[1];
    BTDIGITAL_REG(0xd0350240) = tx_cal_digreg_store[2];
    BTDIGITAL_REG(0xD0350300) = tx_cal_digreg_store[3];
    BTDIGITAL_REG(0xD035031c) = tx_cal_digreg_store[4];
    BTDIGITAL_REG(0xD0350320) = tx_cal_digreg_store[5];

    BT_DRV_TRACE(1,"0xD0350214:%x\n",BTDIGITAL_REG(0xD0350214));
    BT_DRV_TRACE(1,"0xd0350218:%x\n",BTDIGITAL_REG(0xd0350218));
    BT_DRV_TRACE(1,"0xD0350240:%x\n",BTDIGITAL_REG(0xD0350240));
    BT_DRV_TRACE(1,"0xD0350300:%x\n",BTDIGITAL_REG(0xD0350300));
    BT_DRV_TRACE(1,"0xD035031c:%x\n",BTDIGITAL_REG(0xD035031c));
    BT_DRV_TRACE(1,"0xD0350320:%x\n",BTDIGITAL_REG(0xD0350320));
    //BT_DRV_TRACE(1,"0xd0350240:%x\n",BTDIGITAL_REG(0xd0350240));
}
#endif

struct btdrv_customer_rf_config_t btdrv_rf_customer_config;
void bt_drv_rf_sdk_init(void)
{
    BT_DRV_TRACE(1,"SDK default rf config,metal id=%d", bt_metal_id);
    btdrv_rf_customer_config.config_xtal_en = false;//get value from NV
    btdrv_rf_customer_config.xtal_cap_val = 0;//get value from NV

    //config TX power in dbm
    btdrv_rf_customer_config.config_tx_pwr_en = true;
    if(bt_metal_id == HAL_CHIP_METAL_ID_0)
    {
        btdrv_rf_customer_config.bt_tx_page_pwr = 8;//in dbm
        btdrv_rf_customer_config.bt_tx_max_pwr  = 12;//in dbm
        btdrv_rf_customer_config.le_tx_max_pwr  = 12;//in dbm
        btdrv_rf_customer_config.bt_tx_idx4_pwr  = 8;//in dbm
        btdrv_rf_customer_config.le_tx_idx4_pwr  = 8;//in dbm
        btdrv_rf_customer_config.bt_tx_idx3_pwr  = 4;//in dbm
        btdrv_rf_customer_config.le_tx_idx3_pwr  = 4;//in dbm
        btdrv_rf_customer_config.bt_tx_idx2_pwr  = 1;//in dbm
        btdrv_rf_customer_config.le_tx_idx2_pwr  = 1;//in dbm
        btdrv_rf_customer_config.bt_tx_idx1_pwr  = -2;//in dbm
        btdrv_rf_customer_config.le_tx_idx1_pwr  = -2;//in dbm
        btdrv_rf_customer_config.bt_tx_idx0_pwr  = -4;//in dbm
        btdrv_rf_customer_config.le_tx_idx0_pwr  = -4;//in dbm
    }
    else
    {
        btdrv_rf_customer_config.bt_tx_page_pwr = 8;//in dbm
        btdrv_rf_customer_config.bt_tx_max_pwr  = 16;//in dbm
        btdrv_rf_customer_config.le_tx_max_pwr  = 16;//in dbm
        btdrv_rf_customer_config.bt_tx_idx4_pwr  = 11;//in dbm
        btdrv_rf_customer_config.le_tx_idx4_pwr  = 11;//in dbm
        btdrv_rf_customer_config.bt_tx_idx3_pwr  = 7;//in dbm
        btdrv_rf_customer_config.le_tx_idx3_pwr  = 7;//in dbm
        btdrv_rf_customer_config.bt_tx_idx2_pwr  = 3;//in dbm
        btdrv_rf_customer_config.le_tx_idx2_pwr  = 3;//in dbm
        btdrv_rf_customer_config.bt_tx_idx1_pwr  = 0;//in dbm
        btdrv_rf_customer_config.le_tx_idx1_pwr  = 0;//in dbm
        btdrv_rf_customer_config.bt_tx_idx0_pwr  = -4;//in dbm
        btdrv_rf_customer_config.le_tx_idx0_pwr  = -4;//in dbm
    }

    btdrv_txpwr_conv_tbl[0] = btdrv_rf_customer_config.le_tx_idx0_pwr;
    btdrv_txpwr_conv_tbl[1] = btdrv_rf_customer_config.le_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[2] = btdrv_rf_customer_config.le_tx_idx2_pwr;
    btdrv_txpwr_conv_tbl[3] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[4] = btdrv_rf_customer_config.le_tx_idx4_pwr;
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
            rf_reg = RF_BT_TX_PWR_IDX0_REG;
            break;
        case TX_PWR_IDX_1:
            rf_reg = RF_BT_TX_PWR_IDX1_REG;
            break;
        case TX_PWR_IDX_2:
            rf_reg = RF_BT_TX_PWR_IDX2_REG;
            break;
        case TX_PWR_IDX_3:
            rf_reg = RF_BT_TX_PWR_IDX3_REG;
            break;
        case TX_PWR_IDX_4:
            rf_reg = RF_BT_TX_PWR_IDX4_REG;
            break;
        case TX_PWR_IDX_MAX:
            rf_reg = RF_BT_TX_PWR_IDX5_REG;
            break;
        case TX_PWR_IDX_PAGE:
            rf_reg = RF_BT_TX_PWR_IDX6_REG;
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
            rf_reg = RF_BLE_TX_PWR_IDX0_REG;
            break;
        case TX_PWR_IDX_1:
            rf_reg = RF_BLE_TX_PWR_IDX1_REG;
            break;
        case TX_PWR_IDX_2:
            rf_reg = RF_BLE_TX_PWR_IDX2_REG;
            break;
        case TX_PWR_IDX_3:
            rf_reg = RF_BLE_TX_PWR_IDX3_REG;
            break;
        case TX_PWR_IDX_4:
            rf_reg = RF_BLE_TX_PWR_IDX4_REG;
            break;
        case TX_PWR_IDX_MAX:
            rf_reg = RF_BLE_TX_PWR_IDX5_REG;
            break;
        case TX_PWR_IDX_6:
            rf_reg = RF_BLE_TX_PWR_IDX6_REG;
            break;
        case TX_PWR_IDX_7:
            rf_reg = RF_BLE_TX_PWR_IDX7_REG;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR BLE tx pwr idx=%d", idx);
            break;
    }

    return rf_reg;
}

uint16_t rf_reg_txpwr_val_get(int8_t txpwr_dbm)
{
    uint16_t txpwr_val = 0;
    switch(txpwr_dbm)
    {
        case 0:
            txpwr_val = TX_PWR_0dbm_VAL;
            break;
        case 1:
            txpwr_val = TX_PWR_1dbm_VAL;
            break;
        case 2:
            txpwr_val = TX_PWR_2dbm_VAL;
            break;
        case 3:
            txpwr_val = TX_PWR_3dbm_VAL;
            break;
        case 4:
            txpwr_val = TX_PWR_4dbm_VAL;
            break;
        case 5:
            txpwr_val = TX_PWR_5dbm_VAL;
            break;
        case 6:
            txpwr_val = TX_PWR_6dbm_VAL;
            break;
        case 7:
            txpwr_val = TX_PWR_7dbm_VAL;
            break;
        case 8:
            txpwr_val = TX_PWR_8dbm_VAL;
            break;
        case 9:
            txpwr_val = TX_PWR_9dbm_VAL;
            break;
        case 10:
            txpwr_val = TX_PWR_10dbm_VAL;
            break;
        case 11:
            txpwr_val = TX_PWR_11dbm_VAL;
            break;
        case 12:
            txpwr_val = TX_PWR_12dbm_VAL;
            break;
        case 13:
            txpwr_val = TX_PWR_13dbm_VAL;
            break;
        case 14:
            txpwr_val = TX_PWR_14dbm_VAL;
            break;
        case 15:
            txpwr_val = TX_PWR_15dbm_VAL;
            break;
        case 16:
            txpwr_val = TX_PWR_16dbm_VAL;
            break;
        case -1:
            txpwr_val = TX_PWR_N1dbm_VAL;
            break;
        case -2:
            txpwr_val = TX_PWR_N2dbm_VAL;
            break;
        case -3:
            txpwr_val = TX_PWR_N3dbm_VAL;
            break;
        case -4:
            txpwr_val = TX_PWR_N4dbm_VAL;
            break;
        default:
            if(txpwr_dbm < -4)
            {
                txpwr_val = TX_PWR_N4dbm_VAL;
            }
            else
            {
                txpwr_val = TX_PWR_16dbm_VAL;
            }
            break;
    }

    return txpwr_val;
}

void bt_drv_ble_rf_reg_txpwr_set(uint16_t rf_reg, uint16_t val)
{
    btdrv_write_rf_reg(rf_reg, val);
}

static void bt_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint16_t rf_reg = bt_rf_txpwr_reg_get(idx);
    uint16_t tx_pwr_val = rf_reg_txpwr_val_get(val_in_dbm);
    btdrv_write_rf_reg(rf_reg, tx_pwr_val);

    BT_DRV_TRACE(2, "BT:TX pwr reg=0x%x,[in:%d dbm,out:0x%04x]", rf_reg, val_in_dbm, tx_pwr_val);
}

static void bt_drv_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint16_t rf_reg = ble_rf_txpwr_reg_get(idx);
    uint16_t tx_pwr_val = rf_reg_txpwr_val_get(val_in_dbm);
    btdrv_write_rf_reg(rf_reg, tx_pwr_val);

    BT_DRV_TRACE(2, "BLE:TX pwr reg=0x%x,[in:%d dbm,out:0x%04x]", rf_reg, val_in_dbm, tx_pwr_val);
}

void bt_drv_tx_pwr_init(void)
{
    btdrv_write_rf_reg(0xb2,0x4806);

#ifdef BT_TX_PWR_OPTIMIZE
    btdrv_write_rf_reg(0x1E7,0x1E87);
    btdrv_write_rf_reg(0x9E, 0x9D40);
    btdrv_write_rf_reg(0xB2, 0x3006);
#endif

    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;

    if(cfg.config_tx_pwr_en == true)
    {
        //BT
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_0, cfg.bt_tx_idx0_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_4, cfg.bt_tx_idx4_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_MAX, cfg.bt_tx_max_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_PAGE, cfg.bt_tx_page_pwr);
        //BLE
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_0, cfg.le_tx_idx0_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_4, cfg.le_tx_idx4_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_MAX, cfg.le_tx_max_pwr);
    }
    else
    {
        ASSERT(0, "BT_DRV:pls check TX pwr config");
    }
}

void bt_drv_rf_init_xtal_fcap(void)
{
    unsigned int xtal_fcap_temp = DEFAULT_XTAL_FCAP;
    uint16_t xtal_val = 0;

    if(btdrv_rf_customer_config.config_xtal_en == true)
    {
        xtal_fcap_temp = btdrv_rf_customer_config.xtal_cap_val;
        BT_DRV_TRACE(1,"btdrv customer set xtal fcap=0x%x", xtal_fcap_temp);
    }
    else
    {
#ifdef __RF_INIT_XTAL_CAP_FROM_NV__
        if (!nvrec_dev_get_xtal_fcap(&xtal_fcap_temp))
        {
            BT_DRV_TRACE(2,"%s xtal cap=0x%x", __func__, xtal_fcap_temp);
        }
        else
#endif
        {
            xtal_fcap_temp = DEFAULT_XTAL_FCAP;
            BT_DRV_TRACE(1,"%s failed", __func__);
        }
    }

    for (uint32_t i = 0; i<9; i++){
        if ((xtal_fcap_temp) >> (i) & 1) {
            xtal_val |= 1 << i;
            btdrv_rf_init_xtal_fcap(xtal_val);
        }
        btdrv_delay(1);
    }
}

void bt_drv_ble_adv_txpwr_via_advhdl(uint8_t adv_hdl, uint8_t idx, int8_t txpwr_dbm)
{
    uint16_t rf_reg;
    uint16_t txpwr_val;

    BT_DRV_TRACE(2,"set adv_txpwr_via_advhdl hdl 0x%02x idx %d dbm %d", adv_hdl, idx, txpwr_dbm);

    if(idx > 7)
    {
        return;
    }

    if(txpwr_dbm <-3)
    {
        txpwr_dbm += 18;
        bt_drv_reg_op_low_txpwr(true, FACTOR_ATTENUATION_18DBM, BLE_ADV_LOW_TXPWR_MODE, adv_hdl);
    }
    else
    {
        bt_drv_reg_op_low_txpwr(false, FACTOR_ATTENUATION_18DBM, BLE_ADV_LOW_TXPWR_MODE, adv_hdl);
    }

    rf_reg = ble_rf_txpwr_reg_get(idx);
    txpwr_val = rf_reg_txpwr_val_get(txpwr_dbm);

    //bt_drv_reg_op_le_rf_reg_txpwr_set(rf_reg, txpwr_val);
    bt_drv_ble_rf_reg_txpwr_set(rf_reg, txpwr_val);
}

void btdrv_cap_delay_cal(void)
{
    uint16_t value = 0;;
    uint8_t tx_capdly, rx_capdly = 0;

    tx_capdly = value & 0xF;
    rx_capdly = ((value & 0xF0) >> 4);

    if ((0 == tx_capdly) || (0 == rx_capdly)) {
        BT_DRV_TRACE(0, "invalid efuse ,so use default value");
        tx_capdly = rx_capdly = 0x8;
    }

    BTRF_REG_SET_FIELD(0x295, 0xF, 6, tx_capdly);
    BTRF_REG_SET_FIELD(0x2C5, 0xF, 6, rx_capdly);
}

uint8_t btdrv_rf_init(void)
{
    bt_metal_id = hal_get_chip_metal_id();
    uint32_t pmu_id = read_hw_metal_id();
    BT_DRV_TRACE(2, "%s,metal id=%d,PMU id=%d", __func__, bt_metal_id, pmu_id);

    uint16_t value = 0;
    const uint16_t (*rf_init_tbl_p)[3] = NULL;
    uint32_t tbl_size = 0;
    uint8_t i;
    //system RF register init
    for (i = 0; i < ARRAY_SIZE(rf_sys_init_tbl); i++){
        btdrv_read_rf_reg(rf_sys_init_tbl[i].reg, &value);
        value = (value & ~rf_sys_init_tbl[i].mask) | (rf_sys_init_tbl[i].set & rf_sys_init_tbl[i].mask);
        if (rf_sys_init_tbl[i].delay){
            btdrv_delay(rf_sys_init_tbl[i].delay);
        }
        btdrv_write_rf_reg(rf_sys_init_tbl[i].reg, value);
    }
    //common RF register init
    rf_init_tbl_p = &rf_init_tbl_1[0];
    tbl_size = sizeof(rf_init_tbl_1)/sizeof(rf_init_tbl_1[0]);

    for(i=0; i< tbl_size; i++){
        btdrv_write_rf_reg(rf_init_tbl_p[i][0],rf_init_tbl_p[i][1]);
        if(rf_init_tbl_p[i][2] !=0)
            btdrv_delay(rf_init_tbl_p[i][2]);//delay
        btdrv_read_rf_reg(rf_init_tbl_p[i][0],&value);
        BT_DRV_TRACE(2,"reg=%x,v=%x",rf_init_tbl_p[i][0],value);
    }
    btdtv_rf_vco_calib();
    //customer option
    bt_drv_rf_set_customer_config(NULL);
    //TX power init
    bt_drv_tx_pwr_init();
    //XTAL cap init
    bt_drv_rf_init_xtal_fcap();

#ifdef __RF_INIT_BUF_RC_CALIB__
    xtal_buf_rc_set();
#endif
#ifdef __NEW_SWAGC_MODE__
    btdrv_read_rf_reg(0x2a, &value);
    value |= (1<<0);
    btdrv_write_rf_reg(0x2a, value);
#endif

#ifdef __BLE_NEW_SWAGC_MODE__
    bt_drv_reg_op_ble_sync_agc_mode_set(true);
#endif

    return 0;
}

void bt_drv_rf_set_bt_sync_agc_enable(bool enable)
{
    uint16_t val = 0;
    btdrv_read_rf_reg(0x36,&val);
    if(enable)
    {
        //open rf new sync agc mode
        val |= (1<<3);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<3);
    }
    btdrv_write_rf_reg(0x36,val);
}

void bt_drv_rf_set_ble_sync_agc_enable(bool enable)
{
    uint16_t val = 0;
    btdrv_read_rf_reg(0x36,&val);
    if(enable)
    {
        //open rf new sync agc mode
        val |= (1<<2);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<2);
    }
    btdrv_write_rf_reg(0x36,val);
}

//switch old swagc and new sync swagc
void bt_drv_select_agc_mode(enum BT_WORK_MODE_T mode)
{
#ifdef __NEW_SWAGC_MODE__
    static uint8_t agc_mode_bak = SWAGC_INIT_MODE;
    uint8_t agc_mode = OLD_SWAGC_MODE;

    switch(mode)
    {
        case BT_A2DP_WORK_MODE:
            agc_mode = NEW_SYNC_SWAGC_MODE;
            break;
        case BT_IDLE_MODE:
        case BT_HFP_WORK_MODE:
            agc_mode = OLD_SWAGC_MODE;
            break;
        default:
            BT_DRV_TRACE(1,"BT_DRV:set error mork mode=%d",mode);
            break;
    }

    if(agc_mode_bak != agc_mode)
    {
        agc_mode_bak = agc_mode;
        BT_DRV_TRACE(1,"BT_DRV:use SW AGC mode=%d[2:OLD,1:NEW sync]",agc_mode);
        bt_drv_reg_op_swagc_mode_set(agc_mode);
    }
#endif
}

void btdrv_txpower_calib(void)
{
    uint16_t read_val;
    int16_t calib_val;
    uint16_t final_val = 0;
    uint8_t padrv_isel = 0;
    uint16_t factor = 1;
    int16_t bt_pwr_freql, bt_pwr_freqm, bt_pwr_freqh;
    float bt_pwr_avg = 0.0f;

    pmu_get_efuse(PMU_EFUSE_PAGE_RESERVED_13, &read_val);
    bt_pwr_freql = read_val & 0x7;
    bt_pwr_freqm = (read_val >> 4) & 0x7;
    bt_pwr_freqh = (read_val >> 8) & 0x7;

    bt_pwr_freql = getbit(read_val, 3)  ? bt_pwr_freql : (-bt_pwr_freql);
    bt_pwr_freqm = getbit(read_val, 7)  ? bt_pwr_freqm : (-bt_pwr_freqm);
    bt_pwr_freqh = getbit(read_val, 11) ? bt_pwr_freqh : (-bt_pwr_freqh);

    bt_pwr_avg = ((float)(bt_pwr_freql + bt_pwr_freqm + bt_pwr_freqh + 1) / 3.0f);
    //TRACE(1, "bt_pwr_avg=%f", (double)bt_pwr_avg);

    if (bt_pwr_avg > 0) {
        calib_val = (int16_t) (bt_pwr_avg + 0.5f);
    } else {
        calib_val = (int16_t) (bt_pwr_avg - 0.5f);
    }
    TRACE(3, "%s efuse D val=0x%x, calib_val=%d",__func__, read_val, calib_val);

    calib_val = 2 * calib_val;              //factor halved, double here
    if(0 == calib_val) {
        return;
    } else if (calib_val >= 6) {
        calib_val -= 3;
    }
    TRACE(1, "final calib_val=%d.",calib_val);

    BTRF_REG_GET_FIELD(0xB3, 0x1F, 0, padrv_isel);
    TRACE(1, "original RF_B3[4:0]:0x%x",padrv_isel);

    if (16 == padrv_isel) {
        factor = 2;         //padrv_isel for different power
    }

    if (calib_val * factor > padrv_isel) {
        final_val = 0;
    } else {
        final_val = padrv_isel - calib_val * factor;
        if (final_val > 0x1F) {
            final_val = 0x1F;
        }
    }

    TRACE(1, "final RF_B3[4:0]:0x%x", final_val);
    BTRF_REG_SET_FIELD(0xB3, 0x1F, 0, final_val);
}

//factor=N/512
void btdrv_set_bdr_ble_txpower(uint8_t txpwr_idx, uint16_t n)
{
    uint32_t reg_base = 0xd03500C4;
    uint32_t reg;
    if(txpwr_idx > 7)
    {
        BT_DRV_TRACE(1, "%s txpwr idx err:%d\n", __func__, txpwr_idx);
        return;
    }

    if(n > 1023)
    {
        BT_DRV_TRACE(1, "%s n err:%d\n", __func__, n);
        return;
    }

    reg = (txpwr_idx / 3) * 4 + reg_base;

    BTDIGITAL_REG_SET_FIELD(reg, 0x3ff, (txpwr_idx % 3) * 10, n);
}
