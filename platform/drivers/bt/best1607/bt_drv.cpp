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
#include "string.h"
#ifdef BT_VCO_LINEAR_CALIB
#include <math.h>
#endif
#include "bt_drv.h"
#include "bt_drv_internal.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "hal_intersys.h"
#include "hal_trace.h"
#include "hal_psc.h"
#include "hal_sysfreq.h"
#include "hal_chipid.h"
#include "pmu.h"
#include "nvrecord_dev.h"
#ifdef BTC_CPUDUMP_BASE
#include "bt_drv_cpudump.h"
#endif

#ifdef __BT_RAMRUN_NEW__
#ifdef __ANT_DRIVER_SUPPORT__
#include "bt_drv_ant_ramrun_symbol_1607.h"
#else
#include "bt_drv_ramrun_symbol_1607.h"
#endif // __ANT_DRIVER_SUPPORT__
#include "../../bt_controller/bt_controller.h"
#endif

#ifdef DPD_ONCHIP_CAL
#include "bt_drv_dpd_mem.h"
#endif
//CHIP related
#include "bt_drv_1607_internal.h"
#include "bt_drv_1607_config.h"
#include "bt_1607_reg_map.h"
#include "coex_cfg.h"
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)
bool btdrv_dut_mode_enable = false;
static volatile uint32_t btdrv_tx_flag = 1;

void btdrv_tx(const unsigned char *data, unsigned int len)
{
    BT_DRV_TRACE(0,"tx");
    btdrv_tx_flag = 1;
}

#ifdef NORMAL_TEST_MODE_SWITCH
typedef int (*btdrv_testmode_nonsig_rx_process_func)(const unsigned char *data, unsigned int len);
btdrv_testmode_nonsig_rx_process_func btdrv_nonsig_test_result_callback = NULL;
void btdrv_testmode_register_nonsig_rx_process(btdrv_testmode_nonsig_rx_process_func cb)
{
    btdrv_nonsig_test_result_callback = cb;
}

static void btdrv_testmode_nonsig_rx_handler(const unsigned char *data, unsigned int len)
{
    if(btdrv_nonsig_test_result_callback !=NULL)
    {
        btdrv_nonsig_test_result_callback(data, len);
    }
}
#endif

void btdrv_dut_accessible_mode_manager(const unsigned char *data);

static unsigned int btdrv_rx(const unsigned char *data, unsigned int len)
{
    hal_intersys_stop_recv(HAL_INTERSYS_ID_0);
    if(len > 5 && data[0] == 0x04 && data[1] == 0xff &&
        data[3] == 0x01)
    {
        BT_DRV_TRACE(2,"%s", &data[5]);
    }
    else
    {
        BT_DRV_TRACE(2, "%s len:%d", __func__, len);
        BT_DRV_DUMP("%02x ", data, len > 15 ? 15 : len);
    }

    bt_tester_cmd_receive_evt_analyze(data, len);

#ifdef NORMAL_TEST_MODE_SWITCH
    btdrv_testmode_nonsig_rx_handler(data, len);
#endif
    btdrv_dut_accessible_mode_manager(data);
    hal_intersys_start_recv(HAL_INTERSYS_ID_0);

    return len;
}

////open intersys interface for hci data transfer
static bool hci_has_opened = false;

void btdrv_SendData(const uint8_t *buff,uint8_t len)
{
    if(hci_has_opened)
    {
        btdrv_tx_flag = 0;

        BT_DRV_TRACE(1,"%s", __func__);
        BT_DRV_DUMP("%02x ", buff, len);
        hal_intersys_send(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI, buff, len);

        while( (btdrv_dut_mode_enable==0) && btdrv_tx_flag == 0);
    }
    else
    {
        //only for bridge mode
        btdrv_bridge_send_data(buff, len);
        btdrv_delay(50);
    }
}

void btdrv_hciopen(void)
{
    int ret = 0;

    if (hci_has_opened)
    {
        return;
    }

    hci_has_opened = true;

    ret = hal_intersys_open(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI, btdrv_rx, btdrv_tx, false);

    if (ret)
    {
        BT_DRV_TRACE(0,"Failed to open intersys");
        return;
    }

    hal_intersys_start_recv(HAL_INTERSYS_ID_0);
}

////open intersys interface for hci data transfer
void btdrv_hcioff(void)
{
    if (!hci_has_opened)
    {
        return;
    }
    hci_has_opened = false;

    hal_intersys_close(HAL_INTERSYS_ID_0,HAL_INTERSYS_MSG_HCI);
}

/*  btdrv power on or off the bt controller*/
void btdrv_poweron(uint8_t en)
{
    if (en) {
        hal_psc_bt_enable();
        hal_cmu_bt_clock_enable();
        hal_cmu_bt_reset_clear();
        hal_cmu_bt_module_init();
        btdrv_delay(10);
    } else {
        hal_cmu_bt_reset_set();
        hal_cmu_bt_clock_disable();
        hal_psc_bt_disable();
    }
}

void bt_drv_extra_config_after_init(void)
{
}

#ifdef BT_VCO_LINEAR_CALIB
struct RF_VCO_LINEAR_ITEM
{
    uint16_t reg;
    uint16_t val;
    uint16_t mask;
    uint16_t shift;
    uint16_t delay;
};

static const struct RF_VCO_LINEAR_ITEM vco_linear_cal_rf_set[] =
{
    {0x0190, 0x0001,    0x1, 11, 0},
    {0x0196, 0x0001,    0x1, 12, 0},
    {0x01BA, 0x0001,    0x1, 11, 0},
    {0x01BA, 0x0000,    0x1,  0, 0},
    {0x01CF, 0x0001,    0x1,  4, 0},
    {0x01CC, 0x0006,    0xF,  7, 0},
    {0x005F, 0x0180,  0x1FF,  5, 0},
    {0x009D, 0x005A,   0x7F,  0, 0},
    {0x0095, 0x0001,    0x1,  0, 0},
    {0x0092, 0xAAAA, 0xFFFF,  0, 0},
    {0x0093, 0x236A, 0xFFFF,  0, 0},
    {0x005E, 0x0003,    0x3,  4, 0},
    {0x0061, 0x1000, 0x1FFF,  0, 0},
};

static POSSIBLY_UNUSED uint16_t vco_linear_rf_freq[][2] =
{
    {0x1000, 0x11FF},
    {0x1200, 0x13FF},
    {0x1400, 0x15FF},
    {0x1600, 0x17FF},
    {0x1800, 0x19FF},
    {0x1A00, 0x1BFF},
    {0x1C00, 0x1DFF},
    {0x1E00, 0x1FFF},
};

static void btdrv_set_vco_calib_value(uint8_t chl)
{
    uint16_t cnt_lo_5g_1 = 0;
    uint16_t cnt_lo_5g_2 = 0;
    uint16_t cnt_hi_5g_1 = 0;
    uint16_t cnt_hi_5g_2 = 0;
    uint32_t cnt_lo_5g = 0;
    uint32_t cnt_hi_5g = 0;

    uint16_t cnt_hi_5g_addr = 0x197;
    int32_t diff = 0;
    float ratio = 0;
    uint8_t integer_part = 0;
    float fraction = 0;
    uint16_t fraction_part = 0;

    uint16_t cnt_lo_5g_addr_low = 0x1A5;
    uint16_t cnt_lo_5g_addr_high = 0x1A6;

    BTRF_REG_SET_FIELD(0x61, 0x1FFF, 0, vco_linear_rf_freq[chl][0]);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA0080);
    btdrv_delay(1);
    btdrv_read_rf_reg(0x174, &cnt_lo_5g_1);
    BTRF_REG_GET_FIELD(0x173, 0x1, 0, cnt_lo_5g_2);
    cnt_lo_5g = (cnt_lo_5g_1 << 1) | cnt_lo_5g_2;
    btdrv_write_rf_reg((cnt_lo_5g_addr_low + (chl*2)), (cnt_lo_5g & 0xFFFF));
    btdrv_write_rf_reg((cnt_lo_5g_addr_high + (chl*2)), (cnt_lo_5g >> 16));

    BTRF_REG_SET_FIELD(0x61, 0x1FFF, 0, vco_linear_rf_freq[chl][1]);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA0080);
    btdrv_delay(1);
    btdrv_read_rf_reg(0x174, &cnt_hi_5g_1);
    BTRF_REG_GET_FIELD(0x173, 0x1, 0, cnt_hi_5g_2);
    cnt_hi_5g = (cnt_hi_5g_1 << 1) | cnt_hi_5g_2;
    diff = (int32_t)cnt_hi_5g - (int32_t)cnt_lo_5g;
    ratio = 511.0f / (float)diff;
    integer_part = (uint8_t)ratio;
    fraction = ratio - integer_part;

    fraction_part = (uint16_t)roundf(fraction * 1024.0f);
    btdrv_write_rf_reg((cnt_hi_5g_addr + chl), (((uint16_t)integer_part << 10) | fraction_part));

    // BT_DRV_TRACE(0, "get result from reg cnt_lo_5g:0x%04x, cnt_hi_5g:0x%04x", cnt_lo_5g, cnt_hi_5g);
    // BT_DRV_TRACE(0, "set cnt_hi_5g:0x%04x", (((uint16_t)integer_part << 10) | fraction_part));
}
#endif

#ifdef BT_DRV_RF_INIT
#ifdef BT_VCO_LINEAR_CALIB
static void btdrv_vco_linear_calib(void)
{
    uint32_t vco_linear_set_tbl_size = ARRAY_SIZE(vco_linear_cal_rf_set);
    uint16_t vco_linear_rf_local[vco_linear_set_tbl_size];
    uint16_t value = 0;


    // rf reg store
    for(uint32_t i = 0; i < vco_linear_set_tbl_size; i++) {
        btdrv_read_rf_reg(vco_linear_cal_rf_set[i].reg, &value);
        vco_linear_rf_local[i] = value;
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", vco_linear_cal_rf_set[i].reg, value);
    }

    // rf reg set
    for(uint32_t i = 0; i < vco_linear_set_tbl_size; i++) {
        BTRF_REG_SET_FIELD(vco_linear_cal_rf_set[i].reg, vco_linear_cal_rf_set[i].mask,
        vco_linear_cal_rf_set[i].shift, vco_linear_cal_rf_set[i].val);
        btdrv_delay(vco_linear_cal_rf_set[i].delay);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", vco_linear_cal_rf_set[i].reg, vco_linear_cal_rf_set[i].val);
    }

    // rf pll in cnt mode
    BTRF_REG_SET_FIELD(0x95, 0x1, 0, 0x1);
    btdrv_write_rf_reg(0x93, 0x236A);
    btdrv_write_rf_reg(0x92, 0xAAAA);
    BTRF_REG_SET_FIELD(0x5E, 0x3, 4, 0x3);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0);
    btdrv_delay(1);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA0080);

    for (uint8_t i = 0; i < 8; i++) {
        // set vco freq
        if (i < 4) {
            BTRF_REG_SET_FIELD(0x1CC, 0xF, 7, 0x6);
            BTRF_REG_SET_FIELD(0x9D, 0x7F, 0, 0x5A);
        } else {
            BTRF_REG_SET_FIELD(0x1CC, 0xF, 7, 0x5);
            BTRF_REG_SET_FIELD(0x9D, 0x7F, 0, 0x4F);
        }

        btdrv_set_vco_calib_value(i);

    }

    // rf reg restore
    for (uint32_t i = 0; i < vco_linear_set_tbl_size; i++) {
        btdrv_write_rf_reg(vco_linear_cal_rf_set[i].reg, vco_linear_rf_local[i]);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", vco_linear_cal_rf_set[i].reg, vco_linear_rf_local[i]);
    }

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0);

    // calib en
    BTRF_REG_SET_FIELD(0x190, 0x1, 11, 0x1);

    BT_DRV_TRACE(0, "%s complete.", __func__);
}

static const struct RF_VCO_LINEAR_ITEM vco_linear_cal_rf_5g_set[] =
{
    {0x1119, 0x0016,   0x1F,  5, 0},
    {0x009D, 0x004A,    0x1, 11, 0},
    {0x0060, 0x012E,  0x1FF,  0, 0},
    {0x0190, 0x0001,    0x1, 11, 0},
    {0x10AA, 0x0001,    0x1, 12, 0},
    {0x10B5, 0x01FF,  0x3FF,  0, 0},
    {0x10B3, 0x0000,  0xFFF,  0, 0},
    {0x10B4, 0x0000,  0xFFF,  0, 0},
    {0x10A3, 0x0001,    0xF, 12, 0},
    {0x10A3, 0x000D,    0xF,  8, 0},
    {0x01BA, 0x0001,    0x1, 11, 0},
    {0x01BA, 0x0000,    0x1,  0, 0},
    {0x0095, 0x0001,    0x1,  0, 0},
    {0x0093, 0xAD20, 0xFFFF,  0, 0},
    {0x0092, 0x0000, 0xFFFF,  0, 0},
    {0x10B7, 0x0010,   0xFF,  0, 0},
};

static POSSIBLY_UNUSED void btdrv_get_vco_calib_value_5g(uint32_t *cnt_lo_5g, uint32_t *cnt_hi_5g)
{
    uint16_t cnt_lo_5g_1 = 0;
    uint16_t cnt_lo_5g_2 = 0;
    uint16_t cnt_hi_5g_1 = 0;
    uint16_t cnt_hi_5g_2 = 0;

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA0080);
    BTDIGITAL_REG_SET_FIELD(BT_BES_TESTMODE_5G_ADDR, 0x1, 31, 0x1);
    btdrv_delay(1);

    btdrv_read_rf_reg(0x13C7, &cnt_lo_5g_1);
    BTRF_REG_GET_FIELD(0x1FD, 0x1, 3, cnt_lo_5g_2);
    btdrv_read_rf_reg(0x13C8, &cnt_hi_5g_1);
    BTRF_REG_GET_FIELD(0x1FD, 0x1, 2, cnt_hi_5g_2);

    *cnt_lo_5g = (cnt_lo_5g_1 << 1) | cnt_lo_5g_2;
    *cnt_hi_5g = (cnt_hi_5g_1 << 1) | cnt_hi_5g_2;
}

static void btdrv_vco_linear_calib_5g(void)
{
    uint32_t vco_linear_set_tbl_size = ARRAY_SIZE(vco_linear_cal_rf_5g_set);
    uint16_t vco_linear_rf_local[vco_linear_set_tbl_size];
    uint16_t value = 0;

    uint32_t cnt_lo_5g = 0;
    uint32_t cnt_hi_5g = 0;
    uint16_t cnt_lo_5g_addr_low = 0x10B9;
    uint16_t cnt_lo_5g_addr_high = 0x10BA;
    uint16_t cnt_hi_5g_addr = 0x10AB;

    int32_t diff = 0;
    float ratio = 0;
    uint8_t integer_part = 0;
    float fraction = 0;
    uint16_t fraction_part = 0;

    // rf reg store
    for(uint32_t i = 0; i < vco_linear_set_tbl_size; i++) {
        btdrv_read_rf_reg(vco_linear_cal_rf_5g_set[i].reg, &value);
        vco_linear_rf_local[i] = value;
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", vco_linear_cal_rf_5g_set[i].reg, value);
    }

    // rf reg set
    for(uint32_t i = 0; i < vco_linear_set_tbl_size; i++) {
        BTRF_REG_SET_FIELD(vco_linear_cal_rf_5g_set[i].reg, vco_linear_cal_rf_5g_set[i].mask,
        vco_linear_cal_rf_5g_set[i].shift, vco_linear_cal_rf_5g_set[i].val);
        btdrv_delay(vco_linear_cal_rf_5g_set[i].delay);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", vco_linear_cal_rf_5g_set[i].reg, vco_linear_cal_rf_5g_set[i].val);
    }

    for (uint8_t i = 0; i < 8; i++) {
        // set vco freq
        if (i == 0) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x140);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0x0);

            btdrv_write_rf_reg(0x93, 0xA8C0);
            btdrv_write_rf_reg(0x92, 0x0000);
        } else if (i == 1) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x148);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0x200);

            btdrv_write_rf_reg(0x93, 0xAF6A);
            btdrv_write_rf_reg(0x92, 0xAAAA);
        } else if (i == 2) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x1A0);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0x400);

            btdrv_write_rf_reg(0x93, 0xBE6A);
            btdrv_write_rf_reg(0x92, 0xAAAA);
        } else if (i == 3) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x1B0);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0x600);

            btdrv_write_rf_reg(0x93, 0xC795);
            btdrv_write_rf_reg(0x92, 0x5555);
        }  else if (i == 4) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x1C1);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0x800);

            btdrv_write_rf_reg(0x93, 0xD055);
            btdrv_write_rf_reg(0x92, 0x5555);
        } else if (i == 5) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x1CA);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0xA00);

            btdrv_write_rf_reg(0x93, 0xDA55);
            btdrv_write_rf_reg(0x92, 0x5555);
        } else if (i == 6) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x1E0);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0xC00);

            btdrv_write_rf_reg(0x93, 0xE880);
            btdrv_write_rf_reg(0x92, 0x0000);
        } else if (i == 7) {
            BTRF_REG_SET_FIELD(0x60, 0x1FF, 0, 0x1E0);
            BTRF_REG_SET_FIELD(0x10B3, 0xFFF, 0, 0xE00);

            BTRF_REG_SET_FIELD(0x94, 0x1, 0, 0x0);
            btdrv_write_rf_reg(0x93, 0xF3C0);
            btdrv_write_rf_reg(0x92, 0x0000);
            BTRF_REG_SET_FIELD(0x1BA, 0x1, 11, 0x1);
            BTRF_REG_SET_FIELD(0x1BA, 0x1, 0, 0);
        }

        btdrv_get_vco_calib_value_5g(&cnt_lo_5g, &cnt_hi_5g);

        //set calib value
        btdrv_write_rf_reg((cnt_lo_5g_addr_low + 2*i), (cnt_lo_5g & 0xFFFF));
        BTRF_REG_SET_FIELD((cnt_lo_5g_addr_high + 2*i), 0x1, 0, (cnt_lo_5g >> 16));

        diff = (int32_t)cnt_hi_5g - (int32_t)cnt_lo_5g;
        ratio = 511.0f / (float)diff;
        integer_part = (uint8_t)ratio;
        fraction = ratio - integer_part;

        fraction_part = (uint16_t)roundf(fraction * 1024.0f);
        btdrv_write_rf_reg((cnt_hi_5g_addr + i), (((uint16_t)integer_part << 10) | fraction_part));

        // BT_DRV_TRACE(0, "get result from reg cnt_lo_5g:0x%04x, cnt_hi_5g:0x%04x", cnt_lo_5g, cnt_hi_5g);
        // BT_DRV_TRACE(0, "set cnt_hi_5g:0x%04x", (((uint16_t)integer_part << 10) | fraction_part));
    }

    // rf reg restore
    for (uint32_t i = 0; i < vco_linear_set_tbl_size; i++) {
        btdrv_write_rf_reg(vco_linear_cal_rf_5g_set[i].reg, vco_linear_rf_local[i]);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", rccal_rf_set[i], rccal_rf_local[i]);
    }

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0);
    BTDIGITAL_REG_SET_FIELD(BT_BES_TESTMODE_5G_ADDR, 0x1, 31, 0x0);

    // calib en
    BTRF_REG_SET_FIELD(0x190, 0x1, 11, 0x1);

    BT_DRV_TRACE(0, "%s complete.", __func__);
}
#endif
struct RX_RCCAL_CALIB
{
    uint16_t rf_reg;
    uint16_t mask;
    uint16_t shift;
};

static struct RX_RCCAL_CALIB RX_RCCAL_CALIB_RF_REG_TBL[] =
{
    {0x0184, 0xFF, 0},      //bt adc corner
    {0x0184, 0xFF, 8},      //bt adc corner
    {0x0185, 0xFF, 0},      //bt adc corner
    {0x1092, 0x1F, 0},      //bt 2g bw1m adc_rin_csel&i2v_cap
    {0x1092, 0xFF, 5},      //bt 2g bw1m adc_rin_csel&i2v_cap
    {0x1052, 0x1F, 0},      //bt 2g bw2m adc_rin_csel&i2v_cap
    {0x1052, 0xFF, 5},      //bt 2g bw2m adc_rin_csel&i2v_cap
    {0X105A, 0x1F, 0},      //bt 2g bw4m adc_rin_csel&i2v_cap
    {0X105A, 0xFF, 5},      //bt 2g bw4m adc_rin_csel&i2v_cap
    {0x1082, 0x1F, 0},      //bt 2g 8psk adc_rin_csel&i2v_cap
    {0x1082, 0xFF, 5},      //bt 2g 8psk adc_rin_csel&i2v_cap
    {0x107A, 0x1F, 0},      //bt 5g bw1m adc_rin_csel&i2v_cap
    {0x107A, 0xFF, 5},      //bt 5g bw1m adc_rin_csel&i2v_cap
    {0x1062, 0x1F, 0},      //bt 5g bw2m adc_rin_csel&i2v_cap
    {0x1062, 0xFF, 5},      //bt 5g bw2m adc_rin_csel&i2v_cap
    {0x106A, 0x1F, 0},      //bt 5g bw4m adc_rin_csel&i2v_cap
    {0x106A, 0xFF, 5},      //bt 5g bw4m adc_rin_csel&i2v_cap
    {0x1072, 0x1F, 0},      //bt 5g 8psk adc_rin_csel&i2v_cap
    {0x1072, 0xFF, 5},      //bt 5g 8psk adc_rin_csel&i2v_cap
};

static void btdrv_rxbb_rccal(void)
{
    uint16_t value = 0;
    uint16_t rccal_count = 0;
    const uint16_t base_count = 0x62C;
    float quotient = 0.0f;
    float factor;
    uint16_t read_val;
    uint8_t i;

    uint16_t rf_store_A8;

    btdrv_read_rf_reg(0xA8, &rf_store_A8);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA0080);

    BTRF_REG_SET_FIELD(0xA8, 0x1, 5, 0x0);
    BTRF_REG_SET_FIELD(0xA8, 0x1, 0, 0x1);
    BTRF_REG_SET_FIELD(0xA8, 0x7, 1, 0x1);
    BTRF_REG_SET_FIELD(0xA8, 0x1, 4, 0x1);
    BTRF_REG_SET_FIELD(0xA8, 0x1, 5, 0x1);
    btdrv_delay(1);
    BTRF_REG_SET_FIELD(0xA8, 0x1, 5, 0x0);         //reg_rccal_en
    btdrv_delay(1);

    btdrv_read_rf_reg(0xA9, &value);
    BT_DRV_TRACE(2, "%s rf_1006=0x%x", __func__, value);
    //bit12: dig_rccal_finish
    if (getbit(value, 15)) {
        rccal_count = value & 0x7FFF;                //dig_rccal_count[11:0]
        BT_DRV_TRACE(2, "%s rccal_count=0x%x", __func__, rccal_count);
    } else {
        BT_DRV_TRACE(1, "%s dig rccal not finish!!!", __func__);
        goto exit;
    }

    quotient = (float)((float)rccal_count / (float)base_count);
    //TRACE(1, "quotient=%f", (double)quotient);
    if ((quotient > 0.7f) && (quotient < 1.3f)) {
        factor = quotient;
    } else {
        // use efuse calib
        BT_DRV_TRACE(0, "quotient not in range [0.7, 1.3]");
        factor = 1.0f;
    }

    for (uint8_t idx = 0; idx < 8; idx++) {
        for (i = 0; i < ARRAY_SIZE(RX_RCCAL_CALIB_RF_REG_TBL); i++) {
            if (((RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg == 0x184) || (RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg == 0x185))
                && (idx != 0)) {
                continue;
            }

            BTRF_REG_GET_FIELD((RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg + idx), RX_RCCAL_CALIB_RF_REG_TBL[i].mask,
                RX_RCCAL_CALIB_RF_REG_TBL[i].shift, read_val);

            read_val = (uint16_t)((read_val / factor) + 0.5);

            if (read_val > RX_RCCAL_CALIB_RF_REG_TBL[i].mask) {
                read_val = RX_RCCAL_CALIB_RF_REG_TBL[i].mask;
            }

            BTRF_REG_SET_FIELD((RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg + idx), RX_RCCAL_CALIB_RF_REG_TBL[i].mask,
                RX_RCCAL_CALIB_RF_REG_TBL[i].shift, read_val);
        }
    }
exit:
    //reset
    btdrv_write_rf_reg(0xA8, rf_store_A8);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 00);
}
#endif

#ifdef PMU_NTC_MONITOR
static POSSIBLY_UNUSED void btdrv_tx_power_temperature_compensate(int temperature)
{
    static bool initial = false;
    static bool comp_en_initial = false;
    float diff_pwr = 0;
    uint16_t bt_addr_base = 0x11B8;
    uint16_t ble_addr_base = 0x1190;
    uint16_t predrv = 0;
    static int init_temperature = 0;
    static int temperature_base = 0;
    int current_temperature_diff = 0;
    static uint16_t bt_txgain_tbl_predrv[8];
    static uint16_t ble_txgain_tbl_predrv[8];
    static bool bt_temp_comp_flag = false;
    static uint16_t pa_2g_cap = 0;
    uint16_t cap_comp_val = 0;

    if (!initial) {
        for (uint16_t idx = 0; idx <= 7; idx++) {
            BTRF_REG_GET_FIELD((bt_addr_base + idx), 0x1FF, 3, predrv);
            bt_txgain_tbl_predrv[idx] = predrv;
            BTRF_REG_GET_FIELD((ble_addr_base + idx), 0x1FF, 3, predrv);
            ble_txgain_tbl_predrv[idx] = predrv;
            BTRF_REG_GET_FIELD(0x10FE, 0x1F, 3, pa_2g_cap);
            // BT_DRV_TRACE(0,"%s, idx:%d, predrv:0x%x", __func__, idx, bt_txgain_tbl_predrv[idx]);
            // BT_DRV_TRACE(0,"%s, idx:%d, predrv:0x%x", __func__, idx, ble_txgain_tbl_predrv[idx]);
        }

        init_temperature = temperature;
        initial = true;
    }

    if (temperature > init_temperature) {
        diff_pwr = -0.4f * (temperature - init_temperature) / 8;
    } else {
        diff_pwr = -0.8f * (temperature - init_temperature) / 8;
    }

    // BT_DRV_TRACE(0,"%s, diff power:%f", __func__, double(diff_pwr));
    if ((temperature < (init_temperature - 20)) || (temperature > (init_temperature + 20))) {
        if (!comp_en_initial) {
            temperature_base = temperature;

            for (uint16_t idx = 0; idx <= 7; idx++) {
                btdrv_compensate_txpower(bt_txgain_tbl_predrv[idx], idx, diff_pwr, bt_addr_base);
                btdrv_compensate_txpower(ble_txgain_tbl_predrv[idx], idx, diff_pwr, ble_addr_base);
            }

            if (init_temperature > temperature) {
                cap_comp_val = (init_temperature - temperature) / 8;
                if ((cap_comp_val + pa_2g_cap) > 0x1F) {
                    cap_comp_val = 0x1F;
                } else {
                    cap_comp_val = (cap_comp_val + pa_2g_cap) & 0x1F;
                }
                BTRF_REG_SET_FIELD(0x10FE, 0x1F, 3, cap_comp_val);
            }
            comp_en_initial = true;
        }

        current_temperature_diff = ABS(temperature - temperature_base);

        if (current_temperature_diff >= 10) {
            for (uint16_t idx = 0; idx <= 7; idx++) {
                btdrv_compensate_txpower(bt_txgain_tbl_predrv[idx], idx, diff_pwr, bt_addr_base);
                btdrv_compensate_txpower(ble_txgain_tbl_predrv[idx], idx, diff_pwr, ble_addr_base);
            }

            if (init_temperature > temperature) {
                cap_comp_val = (init_temperature - temperature) / 8;
                if ((cap_comp_val + pa_2g_cap) > 0x1F) {
                    cap_comp_val = 0x1F;
                } else {
                    cap_comp_val = (cap_comp_val + pa_2g_cap) & 0x1F;
                }
                BTRF_REG_SET_FIELD(0x10FE, 0x1F, 3, cap_comp_val);
            }
            temperature_base = temperature;
        }
        bt_temp_comp_flag = true;
    } else if (((temperature >= (init_temperature - 15)) && (temperature <= (init_temperature + 15))) && bt_temp_comp_flag) {
        for (uint16_t idx = 0; idx <= 7; idx++) {
            BTRF_REG_SET_FIELD((bt_addr_base + idx), 0x1FF, 3, bt_txgain_tbl_predrv[idx]);
            BTRF_REG_SET_FIELD((ble_addr_base + idx), 0x1FF, 3, ble_txgain_tbl_predrv[idx]);
        }

        comp_en_initial = false;
    }
}

#define NTC_STABLE_CNT                  (5)
#define NTC_TIMER_PERIODIC_NORMAL_MS    (10000)

static void bt_temperature_comp_handler(void const *param);
osTimerDef(bt_temperature_comp_timer, bt_temperature_comp_handler);
static osTimerId bt_temperature_comp_timer_id = NULL;

static int bt_ntc_buf[NTC_STABLE_CNT] = {0, };
static uint32_t bt_ntc_idx = 0;

static void bt_temperature_comp_handler(void const *param)
{
    struct PMU_NTC_CTX_T ctx;
    int ret, t_min, t_max, t_sum;

    ret = pmu_ntc_ctx_get(&ctx);

    if (!ret) {
        bt_ntc_buf[(bt_ntc_idx % NTC_STABLE_CNT)] = ctx.temperature;
        bt_ntc_idx++;
    }

    if (bt_ntc_idx >= NTC_STABLE_CNT) {
        t_sum = 0;
        t_min = bt_ntc_buf[0];
        t_max = bt_ntc_buf[0];

        for (uint8_t i = 0; i < NTC_STABLE_CNT; i++) {
            t_sum += bt_ntc_buf[i];
            if (bt_ntc_buf[i] < t_min) {
                t_min = bt_ntc_buf[i];
            }
            if (bt_ntc_buf[i] > t_max) {
                t_max = bt_ntc_buf[i];
            }
            // BT_DRV_TRACE(0,"%s, bt_ntc_buf[%d]: %d", __func__, i, bt_ntc_buf[i]);
        }

        t_sum = (t_sum - (t_min + t_max)) / (NTC_STABLE_CNT - 2);

        btdrv_tx_power_temperature_compensate(t_sum);
        pmu_temperature_config(t_sum);

        BT_DRV_TRACE(0,"%s, temperature: %d", __func__, t_sum);
    }
}

static void btdrv_temperature_comp(void)
{
    static struct PMU_NTC_MONITOR_CTX_T pmu_ntc_monitor_ctx;

    pmu_ntc_monitor_ctx.interval_ms = 10000;
    pmu_ntc_monitor_ctx.enable = true;

    pmu_ntc_monitor_register(PMU_NTC_USER_BT, &pmu_ntc_monitor_ctx);

    if (!bt_temperature_comp_timer_id){
        bt_temperature_comp_timer_id = osTimerCreate(osTimer(bt_temperature_comp_timer), osTimerPeriodic, NULL);
    }
    if (bt_temperature_comp_timer_id != NULL) {
        osTimerStart(bt_temperature_comp_timer_id, 10000);
    }
}
#endif

void bt_drv_calibration_init(void)
{
#ifdef BT_DRV_RF_INIT
    btdrv_rxbb_rccal();
#ifdef BT_VCO_LINEAR_CALIB
    btdrv_vco_linear_calib();
    btdrv_vco_linear_calib_5g();
#endif
#ifdef TX_IQ_CAL
    dc_iq_calib_1607();
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    BT_DRV_TRACE(1,"bt tpc set skip");
#else
    tpc_giantbl_set();
#endif

#endif
#ifdef DPD_ONCHIP_CAL
    bt_dpd_cali();
#endif
#ifdef TX_IQ_CAL_5G
    dc_iq_calib_1607_5g();
#endif
#ifdef DPD_ONCHIP_CAL_5G
    bt_dpd_cali_5g();
#endif
#ifdef PMU_NTC_MONITOR
    btdrv_temperature_comp();
#endif
#endif
}

void bt_drv_dump_rf_reg(void)
{
    uint16_t read_val = 0;

    TRACE(0, "%s start", __func__);
    // page1
    for (uint16_t i = 0; i <= 1022; i++) {
        btdrv_read_rf_reg(i, &read_val);
        TRACE_IMM(0,"0x%04x: 0x%04x", i, read_val);
        btdrv_delay(1);
    }

    // page2
    for (uint16_t i = 0; i <= 742; i++) {
        btdrv_read_rf_reg((0x1001 + i), &read_val);
        TRACE_IMM(0,"0x%04x: 0x%04x", ((0x1001) + i), read_val);
        btdrv_delay(1);
    }

    // page3
    for (uint16_t i = 0; i <= 814; i++) {
        btdrv_read_rf_reg((0x2001 + i), &read_val);
        TRACE_IMM(0,"0x%04x: 0x%04x", ((0x2001) + i), read_val);
        btdrv_delay(1);
    }

    // page4
    for (uint16_t i = 0; i <= 119; i++) {
        btdrv_read_rf_reg((0x3001 + i), &read_val);
        TRACE_IMM(0,"0x%04x: 0x%04x", ((0x3001) + i), read_val);
        btdrv_delay(1);
    }

    TRACE(0, "%s done", __func__);
}

static void POSSIBLY_UNUSED bt_drv_dump_modem_reg(void)
{
    // 6e050000-6e050600
    uint32_t read_val = 0;

    for (uint16_t i = 0; i <= 1550; i++) {
        read_val = BTDIGITAL_REG((CFG_MODEM_BASE_ADDR + (i << 2)));
        TRACE_IMM(0,"0x%08x: 0x%08x", (CFG_MODEM_BASE_ADDR + (i << 2)), read_val);
        btdrv_delay(1);
    }
}

static void POSSIBLY_UNUSED bt_drv_log_power_off_reg_compare(void)
{
    BT_DRV_TRACE(0, "dump rf reg and modem reg before bt sleep.");
    bt_drv_dump_rf_reg();
    bt_drv_dump_modem_reg();

    // sleep
    btdrv_hciopen();
    btdrv_sleep_config(1);
    osDelay(500);
    btdrv_sleep_config(0);
    btdrv_hcioff();

    BT_DRV_TRACE(0, "dump rf reg and modem reg after bt sleep.");
    bt_drv_dump_rf_reg();
    bt_drv_dump_modem_reg();
}

#if defined(BT_DRV_RF_REINIT)
const static uint32_t btdrv_calib_dig_reg_addr[] =
{
    {BESMDM_INT_TX_DCCOMP_BASE},
    {BESMDM_IQIMB2_ADDR},
    {DPD_DPD_EN},
};

#ifdef TX_IQ_CAL
static uint32_t iq_calib_value = 0;

static void btdrv_backup_iq_calib_value(void)
{
    BTDIGITAL_REG_SET_FIELD(BESMDM_IQIMB2_ADDR, 0x7, 28, 0x0);

    iq_calib_value = BTDIGITAL_REG(BESMDM_INT_TX_IQCOMP_BASE);

    BTDIGITAL_REG_SET_FIELD(BESMDM_IQIMB2_ADDR, 0x7, 28, 0x2);
}

static void btdrv_restore_iq_calib_value(void)
{
    // set iq calib val
    BTDIGITAL_REG_SET_FIELD(BESMDM_IQIMB2_ADDR, 0x7, 28, 0x0);

    for (int i = 0; i < 128; i++) {
        BTDIGITAL_REG_WR(BESMDM_INT_TX_IQCOMP_BASE + 4 * i, iq_calib_value);
    }

    BTDIGITAL_REG_SET_FIELD(BESMDM_IQIMB2_ADDR, 0x7, 28, 0x2);
}
#endif // TX_IQ_CAL

#ifdef DPD_ONCHIP_CAL
static uint32_t* amp_table = NULL;
static uint32_t* amp1_table = NULL;

static void btdrv_backup_dpd_calib_value(void)
{
    amp_table = (uint32_t*)bt_drv_malloc(sizeof(uint32_t) * 128);
    amp1_table = (uint32_t*)bt_drv_malloc(sizeof(uint32_t) * 128);

    BTDIGITAL_REG_SET_FIELD(DPD_TABLE_WRITE_EN, 0x1, 0, 0x1);

    for (uint16_t i = 0; i < 128; i++) {
        amp_table[i] = BTDIGITAL_REG(DPD_AMP0_ADDR + (i << 2));
        amp1_table[i] = BTDIGITAL_REG(DPD_AMP1_ADDR + (i << 2));
    }

    BTDIGITAL_REG_SET_FIELD(DPD_TABLE_WRITE_EN, 0x1, 0, 0x0);
}

static void btdrv_restore_dpd_calib_value(void)
{
    // set iq calib val
    BTDIGITAL_REG_SET_FIELD(DPD_TABLE_WRITE_EN, 0x1, 0, 0x1);

    for (uint16_t i = 0; i < 128; i++) {
        BTDIGITAL_REG_WR(DPD_AMP0_ADDR + (i << 2), amp_table[i]);
        BTDIGITAL_REG_WR(DPD_AMP1_ADDR + (i << 2), amp1_table[i]);
    }

    BTDIGITAL_REG_SET_FIELD(DPD_TABLE_WRITE_EN, 0x1, 0, 0x0);
    bt_drv_free(amp_table);
    bt_drv_free(amp1_table);
}
#endif // DPD_ONCHIP_CAL

static void btdrv_backup_dig(const uint32_t *addr, uint32_t *store_buf, uint32_t cnt)
{
    uint32_t i = 0;

    for (i = 0; i < cnt; i++) {
        store_buf[i] = BTDIGITAL_REG(addr[i]);
        BT_DRV_TRACE(0,"%s 0x%x: %x",__func__, addr[i], store_buf[i]);
    }

#ifdef TX_IQ_CAL
    btdrv_backup_iq_calib_value();
#endif
#ifdef DPD_ONCHIP_CAL
    btdrv_backup_dpd_calib_value();
#endif
}

static void btdrv_restore_dig(const uint32_t *addr, uint32_t *store_buf, uint32_t cnt)
{
    uint32_t i = 0;

    for (i = 0; i < cnt; i++) {
        BTDIGITAL_REG_WR(addr[i], store_buf[i]);
        BT_DRV_TRACE(0,"%s 0x%x: %x", __func__, addr[i], store_buf[i]);
    }

#ifdef TX_IQ_CAL
    btdrv_restore_iq_calib_value();
#endif
#ifdef DPD_ONCHIP_CAL
    btdrv_restore_dpd_calib_value();
#endif
}
#endif

void btdrv_start_bt(void)
{
#if defined(BT_DRV_RF_REINIT)
    uint32_t btdrv_calib_dig_reg_val[ARRAY_SIZE(btdrv_calib_dig_reg_addr)];
#endif

#ifdef BT_DRV_RF_INIT
    enum HAL_IOMUX_ISPI_OWNER_T ispi_owner;

    ispi_owner = HAL_IOMUX_ISPI_OWNER_SYS;
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RF, ispi_owner);

    pmu_ldo_vsensor_enable(PMU_VSENSOR_USER_BT_RF);

    hal_iomux_set_rf_switch(HAL_IOMUX_RF_SWITCH_USER_BT, true);
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_52M);

#ifdef BT_SYSTEM_104M
    pmu_btc_freq_config(96000000);
#endif

    btdrv_common_init();

#ifdef BT_DRV_RF_REINIT
    btdrv_backup_dig(btdrv_calib_dig_reg_addr, btdrv_calib_dig_reg_val, ARRAY_SIZE(btdrv_calib_dig_reg_addr));
#endif

#ifdef BT_DRV_HCI_INIT
    //Symbol init should be done before power on BTC
    bt_drv_reg_op_global_symbols_init();
    /*reg controller crash dump*/
    hal_trace_crash_dump_register(HAL_TRACE_CRASH_DUMP_MODULE_BT, btdrv_btc_fault_dump);
#endif

    //power on BT CPU
    btdrv_poweron(BT_POWERON);

#if defined(BT_EXT_LNA_PA) && defined(BT_DRV_RF_INIT)
    int LNA_flag = 0,PA_flag = 0;
#ifdef BT_EXT_LNA
    LNA_flag = 1;
#endif
#ifdef BT_EXT_PA
    PA_flag = 1;
#endif
    btdrv_enable_rf_sw(LNA_flag,PA_flag);
#endif

#if !defined(CHIP_ROLE_CP) && defined(BT_DRV_RF_INIT)
    pmu_ldo_vusb_sw1_enable(PMU_VUSB_SW1_USER_BT_RF_PA_BIAS);
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    pmu_ldo_vusb_sw2_enable(PMU_VUSB_SW2_USER_BT_FEM);
#endif
#endif

#ifdef BT_DRV_RF_INIT
#ifndef BT_PLD_SIMU
    //RF module init
    btdrv_rf_init();
    //Digital module init
    btdrv_digital_init();
    //calibration module init
    bt_drv_calibration_init();
    //config BTC default setting through HCI
#endif

    // Clear calib state by resetting the whole bt domain
    hal_cmu_bt_reset_set();
    btdrv_delay(2);
    hal_cmu_bt_sys_reset_clear();
    btdrv_delay(2);
#endif
#ifdef __BT_RAMRUN_NEW__
    bt_controller_open(NULL, NULL);
    BT_DRV_TRACE(1,"bt ramrun %s", BT_CONTROLLER_COMMIT_ID);
    BT_DRV_TRACE(1,"bt ramrun %s", BT_CONTROLLER_COMMIT_DATE);
    btdrv_delay(100);
#else
    hal_cmu_btc_ram_cfg();
    hal_cmu_bt_cpu_reset_clear();
    btdrv_delay(10);
    //load BTC patch
#ifndef BT_PLD_SIMU
    btdrv_ins_patch_init();
#endif
#ifdef BTC_ROM_RAM_BASE
    bt_drv_reg_op_set_sram_offset(BTC_ROM_RAM_BASE - SRAM_BASE_ADDR);
#endif
#endif
#ifdef BTC_CPUDUMP_BASE
    btdrv_cpudump_clk_enable();
    btdrv_cpudump_enable();
#endif
    //Select intersys mode before first HCI
#if defined(__SYS_AS_MAIN__)
    hal_cmu_btpcm_sel_cfg(1);
#endif

    btdrv_delay(30);
#if defined(MCU_WAKEUP_BT_V2) && defined(BT_DRV_HCI_INIT)
    hal_intersys_open(HAL_INTERSYS_ID_1, HAL_INTERSYS_MSG_HCI, NULL, NULL, false);
#endif //MCU_WAKEUP_BT_V2

    //Digital module init
    btdrv_digital_init();

#if defined(TX_IQ_CAL) && defined(BT_DRV_RF_INIT)
    dc_iq_reg_fullband();
#endif
#if defined(TX_IQ_CAL_5G) && defined(BT_DRV_RF_INIT)
    dc_iq_reg_fullband_5g();
#endif

#if defined(BT_DRV_RF_REINIT)
    btdrv_restore_dig(btdrv_calib_dig_reg_addr, btdrv_calib_dig_reg_val, ARRAY_SIZE(btdrv_calib_dig_reg_addr));
#endif

    btdrv_hciopen();
    btdrv_hciprocess();
    btdrv_hcioff();

    //config BTC default setting by writing BTC SRAM directly
    bt_drv_reg_op_init();

#ifdef __BT_FAST_ACK_EN__
    btdrv_ecc_config();
#endif /*__BT_FAST_ACK_EN__*/

#ifdef BT_RF_MODEM_REG_DUMP
    bt_drv_log_power_off_reg_compare();
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_32K);
}

const uint8_t hci_cmd_enable_dut[] =
{
    0x01,0x03, 0x18, 0x00
};
const uint8_t hci_cmd_enable_allscan[] =
{
    0x01, 0x1a, 0x0c, 0x01, 0x03
};
const uint8_t hci_cmd_disable_scan[] =
{
    0x01, 0x1a, 0x0c, 0x01, 0x00
};
const uint8_t hci_cmd_enable_pagescan[] =
{
    0x01, 0x1a, 0x0c, 0x01, 0x02
};
const uint8_t hci_cmd_autoaccept_connect[] =
{
    0x01,0x05, 0x0c, 0x03, 0x02, 0x00, 0x02
};
const uint8_t hci_cmd_hci_reset[] =
{
    0x01,0x03,0x0c,0x00
};

const uint8_t hci_cmd_inquiry_scan_activity[] =
{
    0x01,0x1e,0x0c,0x04,0x40,0x00,0x12,0x00
};

const uint8_t hci_cmd_page_scan_activity[] =
{
    0x01,0x1c,0x0c,0x04,0x40,0x00,0x12,0x00
};


const uint8_t hci_cmd_nonsig_tx_dh1_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x00, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x00, 0x04, 0x04, 0x1b, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_tx_2dh1_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x00, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x04, 0x04, 0x36, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_tx_3dh1_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x00, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x08, 0x04, 0x53, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_tx_2dh3_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x00, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x0a, 0x04, 0x6f, 0x01,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_tx_3dh3_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x00, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x0b, 0x04, 0x28, 0x02,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};

const uint8_t hci_cmd_nonsig_rx_dh1_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x01, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x00, 0x04, 0x00, 0x1b, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_rx_2dh1_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x01, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x04, 0x00, 0x36, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_rx_3dh1_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x01, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x08, 0x00, 0x53, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_rx_2dh3_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x01, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x0a, 0x00, 0x6f, 0x01,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};
const uint8_t hci_cmd_nonsig_rx_3dh3_pn9_t0[] =
{
    0x01, 0x87, 0xfc, 0x1c, 0x01, 0xe8, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x01, 0x01, 0x0b, 0x00, 0x28, 0x02,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff
};

//vco test
const uint8_t hci_cmd_start_bt_vco_test[] =
{
    0x01, 0xaa, 0xfc, 0x02, 0x00,0x02
};
const uint8_t hci_cmd_stop_bt_vco_test[] =
{
    0x01, 0xaa, 0xfc, 0x02, 0x00,0x04
};

const uint8_t hci_cmd_enable_ibrt_test[] =
{
    0x01, 0xb4, 0xfc, 0x01, 0x01
};

const uint8_t hci_cmd_set_ibrt_mode[] =
{
    0x01, 0xa2, 0xfc, 0x02, 0x01,0x00
};

void btdrv_testmode_start(void)
{
#if !defined(__HW_AGC__) && defined(__BLE_NEW_SWAGC_MODE__)
    bt_drv_reg_op_ble_sync_agc_mode_set(true);
#endif // !defined(__HW_AGC__) || defined(__BLE_NEW_SWAGC_MODE__)

#ifdef __HW_AGC__
    bt_drv_rf_high_efficency_rx_gain_ctrl(RX_GAIN_IDX_0);
#endif
}

void btdrv_testmode_end(void)
{
#if !defined(__HW_AGC__) && defined(__BLE_NEW_SWAGC_MODE__)
    bt_drv_reg_op_ble_sync_agc_mode_set(false);
#endif // !defined(__HW_AGC__) || defined(__BLE_NEW_SWAGC_MODE__)
}

void btdrv_write_localinfo(const char *name, uint8_t len, const uint8_t *addr)
{
    uint8_t hci_cmd_write_addr[5+6] =
    {
        0x01, 0x72, 0xfc, 0x07, 0x00
    };

    uint8_t hci_cmd_write_name[248+4] =
    {
        0x01, 0x13, 0x0c, 0xF8
    };
    memset(&hci_cmd_write_name[4], 0, sizeof(hci_cmd_write_name)-4);
    memcpy(&hci_cmd_write_name[4], name, len);
    btdrv_SendData(hci_cmd_write_name, sizeof(hci_cmd_write_name));
    btdrv_delay(50);
    memcpy(&hci_cmd_write_addr[5], addr, 6);
    btdrv_SendData(hci_cmd_write_addr, sizeof(hci_cmd_write_addr));
    btdrv_delay(20);
}

void btdrv_enable_dut(void)
{
    btdrv_SendData(hci_cmd_enable_dut, sizeof(hci_cmd_enable_dut));
    btdrv_delay(100);
    btdrv_SendData(hci_cmd_enable_allscan, sizeof(hci_cmd_enable_allscan));
    btdrv_delay(100);
    btdrv_SendData(hci_cmd_autoaccept_connect, sizeof(hci_cmd_autoaccept_connect));
    btdrv_delay(100);
    btdrv_dut_mode_enable = true;
}

void btdrv_enable_dut_again(void)
{
    btdrv_SendData(hci_cmd_enable_allscan, sizeof(hci_cmd_enable_allscan));
    btdrv_delay(20);
    btdrv_dut_mode_enable = true;
}

void btdrv_enable_ibrt_test(void)
{
    btdrv_SendData(hci_cmd_enable_ibrt_test, sizeof(hci_cmd_enable_ibrt_test));
    btdrv_delay(20);
    btdrv_SendData(hci_cmd_set_ibrt_mode, sizeof(hci_cmd_set_ibrt_mode));
    btdrv_delay(20);
}

void btdrv_connect_ibrt_device(uint8_t *addr)
{
    uint8_t hci_cmd_connect_device[17] =
    {
        0x01, 0x05, 0x04, 0x0D, 0xab, 0x89, 0x67, 0x45, 0x23, 0x01, 0x18, 0xCC,
        0x01, 0x00, 0x00, 0x00, 0x00
    };
    memcpy(&hci_cmd_connect_device[4],addr,6);
    btdrv_SendData(hci_cmd_connect_device, sizeof(hci_cmd_connect_device));
    btdrv_delay(50);
}

void btdrv_disable_scan(void)
{
    btdrv_SendData(hci_cmd_disable_scan, sizeof(hci_cmd_disable_scan));
    btdrv_delay(20);
}

static uint32_t dut_connect_status = DUT_CONNECT_STATUS_DISCONNECTED;

uint32_t btdrv_dut_get_connect_status(void)
{
    return dut_connect_status;
}

void btdrv_enable_dut_again(void);
void btdrv_dut_accessible_mode_manager(const unsigned char *data)
{
    if(btdrv_dut_mode_enable)
    {
        if(data[0]==0x04&&data[1]==0x03&&data[2]==0x0b&&data[3]==0x00)
        {
#ifdef __IBRT_IBRT_TESTMODE__
            if(memcmp(&data[6],bt_addr,6))
            {
                btdrv_disable_scan();
            }
#else
            btdrv_disable_scan();
#endif
            dut_connect_status = DUT_CONNECT_STATUS_CONNECTED;
        }
        else if(data[0]==0x04&&data[1]==0x05&&data[2]==0x04&&data[3]==0x00)
        {
            btdrv_enable_dut_again();
            dut_connect_status = DUT_CONNECT_STATUS_DISCONNECTED;
        }
    }
}

void btdrv_feature_default(void)
{
#ifdef __EBQ_TEST__
    const uint8_t feature[] = {0xBF, 0xFE, 0x4F,0xFe,0xdb,0xFF,0x5b,0x87};
#else
    const uint8_t feature[] = {0xBF, 0xeE, 0x4D,0xFe,0xdb,0xFf,0x7b,0x87};
#endif
    btdrv_send_cmd(HCI_DBG_SET_LOCAL_FEATURE_CMD_OPCODE,8,feature);
    btdrv_delay(1);
}

void btdrv_hci_reset(void)
{
    btdrv_SendData(hci_cmd_hci_reset, sizeof(hci_cmd_hci_reset));
    btdrv_delay(350);
}

void btdrv_enable_nonsig_tx(uint8_t index)
{
    BT_DRV_TRACE(1,"%s\n", __func__);

    if (index == 0)
        btdrv_SendData(hci_cmd_nonsig_tx_2dh1_pn9_t0, sizeof(hci_cmd_nonsig_tx_2dh1_pn9_t0));
    else if (index == 1)
        btdrv_SendData(hci_cmd_nonsig_tx_3dh1_pn9_t0, sizeof(hci_cmd_nonsig_tx_3dh1_pn9_t0));
    else if (index == 2)
        btdrv_SendData(hci_cmd_nonsig_tx_2dh3_pn9_t0, sizeof(hci_cmd_nonsig_tx_2dh1_pn9_t0));
    else if (index == 3)
        btdrv_SendData(hci_cmd_nonsig_tx_3dh3_pn9_t0, sizeof(hci_cmd_nonsig_tx_3dh1_pn9_t0));
    else
        btdrv_SendData(hci_cmd_nonsig_tx_dh1_pn9_t0, sizeof(hci_cmd_nonsig_tx_dh1_pn9_t0));

    btdrv_delay(20);

}

void btdrv_enable_nonsig_rx(uint8_t index)
{
    BT_DRV_TRACE(1,"%s\n", __func__);

    if (index == 0)
        btdrv_SendData(hci_cmd_nonsig_rx_2dh1_pn9_t0, sizeof(hci_cmd_nonsig_rx_2dh1_pn9_t0));
    else if (index == 1)
        btdrv_SendData(hci_cmd_nonsig_rx_3dh1_pn9_t0, sizeof(hci_cmd_nonsig_rx_3dh1_pn9_t0));
    else if (index == 2)
        btdrv_SendData(hci_cmd_nonsig_rx_2dh3_pn9_t0, sizeof(hci_cmd_nonsig_rx_2dh1_pn9_t0));
    else if (index == 3)
        btdrv_SendData(hci_cmd_nonsig_rx_3dh3_pn9_t0, sizeof(hci_cmd_nonsig_rx_3dh1_pn9_t0));
    else
        btdrv_SendData(hci_cmd_nonsig_rx_dh1_pn9_t0, sizeof(hci_cmd_nonsig_rx_dh1_pn9_t0));

    btdrv_delay(20);
}

static bool btdrv_vco_test_running = false;
static uint32_t gfsk_dig_gain = 0;
static uint32_t dc_gain = 0;
static uint16_t vco_test_reg_val_109B = 0;

void btdrv_vco_test_start(uint8_t chnl)
{
    if (!btdrv_vco_test_running)
    {
        btdrv_vco_test_running = true;
        gfsk_dig_gain = BTDIGITAL_REG(BESMDM_GFSK_DSG_NOM_ADDR);
        dc_gain = BTDIGITAL_REG(BESMDM_INT_TX_DCCOMP_BASE);
        btdrv_read_rf_reg(0x109B, &vco_test_reg_val_109B);

        btdrv_reg_op_vco_test_start(chnl);

        // Transmit signal without modulationf
        besmdm_gfsk_dsg_nom_pack(0x0, 0x0);
        BTDIGITAL_REG_SET_FIELD(BESMDM_INT_TX_DCCOMP_BASE, 0x3FFF, 0, 0x1000);
        BTDIGITAL_REG_SET_FIELD(BESMDM_INT_TX_DCCOMP_BASE, 0x3FFF, 14, 0x1000);
        BTRF_REG_SET_FIELD(0x109B, 0xF, 4, 0xD);     //tx gain dr idx3
    }
}

void btdrv_vco_test_stop(void)
{
    if (btdrv_vco_test_running)
    {
        btdrv_vco_test_running = false;
        btdrv_reg_op_vco_test_stop();

        BTDIGITAL_REG_WR(BESMDM_GFSK_DSG_NOM_ADDR, gfsk_dig_gain);
        BTDIGITAL_REG_WR(BESMDM_INT_TX_DCCOMP_BASE, dc_gain);
        btdrv_write_rf_reg(0x109B, vco_test_reg_val_109B);
    }
}

void btdrv_stop_bt(void)
{
    /*unregister BT crash dump*/
    hal_trace_crash_dump_register(HAL_TRACE_CRASH_DUMP_MODULE_BT, NULL);

    btdrv_poweron(BT_POWEROFF);
    hal_iomux_set_rf_switch(HAL_IOMUX_RF_SWITCH_USER_BT, false);
#if !defined(CHIP_ROLE_CP) && defined(BT_DRV_RF_INIT)
    pmu_ldo_vusb_sw1_disable(PMU_VUSB_SW1_USER_BT_RF_PA_BIAS);
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    pmu_ldo_vusb_sw2_disable(PMU_VUSB_SW2_USER_BT_FEM);
#endif
#endif
}

void btdrv_write_memory(uint8_t wr_type,uint32_t address,const uint8_t *value,uint8_t length)
{
    uint8_t buff[256];
    if(length ==0 || length >128)
        return;
    buff[0] = 0x01;
    buff[1] = 0x02;
    buff[2] = 0xfc;
    buff[3] = length + 6;
    buff[4] = address & 0xff;
    buff[5] = (address &0xff00)>>8;
    buff[6] = (address &0xff0000)>>16;
    buff[7] = address>>24;
    buff[8] = wr_type;
    buff[9] = length;
    memcpy(&buff[10],value,length);
    btdrv_SendData(buff,length+10);
    btdrv_delay(2);
}

void btdrv_send_cmd(uint16_t opcode,uint8_t cmdlen,const uint8_t *param)
{
    uint8_t buff[256];
    buff[0] = 0x01;
    buff[1] = opcode & 0xff;
    buff[2] = (opcode &0xff00)>>8;
    buff[3] = cmdlen;
    if(cmdlen>0)
        memcpy(&buff[4],param,cmdlen);
    btdrv_SendData(buff,cmdlen+4);
}


uint32_t btdrv_syn_get_curr_ticks(void)
{
    return btdrv_reg_op_syn_get_curr_ticks();
}

uint32_t btdrv_syn_get_cis_curr_time(void)
{
    return btdrv_reg_op_syn_get_cis_curr_time();
}

void bt_syn_trig_checker(uint16_t conhdl)
{
}

// Can be used by master or slave
// Used for bt clk calculate to bts
// Hus must read from hw reg, should not use btc sw saved hus
uint32_t bt_syn_ble_bt_time_to_bts(uint32_t hs, uint16_t hus)
{
    return btdrv_reg_op_bt_time_to_bts(hs, HALF_SLOT_INV(hus));
}

void btdrv_enable_playback_triggler(uint8_t triggle_mode)
{
    btdrv_reg_op_enable_playback_triggler(triggle_mode);
}

void btdrv_disable_playback_triggler(void)
{
    btdrv_reg_op_disable_playback_triggler();
}

//pealse use btdrv_is_link_index_valid() check link index whether valid
uint8_t btdrv_conhdl_to_linkid(uint16_t connect_hdl)
{
    //invalid hci handle,such as link disconnected
    if(connect_hdl < HCI_HANDLE_MIN || connect_hdl > HCI_HANDLE_MAX)
    {
        TRACE(2, "ERROR Connect Handle=0x%x ca=%p", connect_hdl, __builtin_return_address(0));
        return HCI_LINK_INDEX_INVALID;
    }
    else
    {
        return (connect_hdl - HCI_HANDLE_MIN);
    }
}

// Trace tport
static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_tport[] =
{
    {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
};

int btdrv_host_gpio_tport_open(void)
{
    uint32_t i;

    for (i=0; i<ARRAY_SIZE(pinmux_tport); i++)
    {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&pinmux_tport[i], 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)pinmux_tport[i].pin, HAL_GPIO_DIR_OUT, 0);
    }
    return 0;
}

int btdrv_gpio_port_set(int port)
{
    hal_gpio_pin_set((enum HAL_GPIO_PIN_T)pinmux_tport[port].pin);
    return 0;
}

int btdrv_gpio_tport_clr(int port)
{
    hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)pinmux_tport[port].pin);
    return 0;
}

#ifdef PCM_FAST_MODE
void btdrv_open_pcm_fast_mode_enable(void)
{
    btdrv_reg_op_open_pcm_fast_mode_enable();
}
void btdrv_open_pcm_fast_mode_disable(void)
{
    btdrv_reg_op_open_pcm_fast_mode_disable();
}
#endif

#if defined(CVSD_BYPASS)
void btdrv_cvsd_bypass_enable(void)
{
    btdrv_reg_op_cvsd_bypass_enable();
}
#endif

void btdrv_enable_rf_sw(int rx_on, int tx_on)
{
    hal_iomux_set_bt_rf_sw(rx_on, tx_on);
}
