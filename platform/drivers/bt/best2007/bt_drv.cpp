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
#include "string.h"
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
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)
#include "math.h"
#ifdef BTC_CPUDUMP_BASE
#include "bt_drv_cpudump.h"
#endif

#ifdef __BT_RAMRUN_NEW__
#include "bt_drv_ramrun_symbol_2007.h"
#include "../../bt_controller/bt_controller.h"
#endif

#ifdef DPD_ONCHIP_CAL
#include "bt_drv_dpd_mem.h"
#endif
//CHIP related
#include "bt_drv_2007_internal.h"
#include "bt_drv_2007_config.h"
bool btdrv_dut_mode_enable = false;
static volatile uint32_t btdrv_tx_flag = 1;

#define btdrv_read_wifi_rf_reg(reg,val)  hal_analogif_reg_read(ISPI_WFRF_REG(reg),val)
#define btdrv_write_wifi_rf_reg(reg,val) hal_analogif_reg_write(ISPI_WFRF_REG(reg),val)
#define WIFIRF_REG_SET_FIELD(reg, mask, shift, v)\
                                                do{ \
                                                    unsigned short tmp; \
                                                    btdrv_read_wifi_rf_reg(reg,&tmp); \
                                                    tmp &= ~(mask<<shift); \
                                                    tmp |= (v<<shift); \
                                                    btdrv_write_wifi_rf_reg(reg,tmp); \
                                                }while(0)

#define WIFIRF_REG_GET_FIELD(reg, mask, shift, v)\
                                                do{ \
                                                    unsigned short tmp; \
                                                    btdrv_read_wifi_rf_reg(reg,&tmp); \
                                                    v = (tmp>>shift)&mask; \
                                                }while(0)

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

#ifdef REDUCE_EDGE_CHL_TXPWR
// Reduce the edge channel tx power(chl0 & chl78), only single hop, optimize DEVM
static bool btdrv_reduce_edge_chl_txpwr_flag = false;
#define REDUCE_EDGE_CHL_TXPWR_1P5_DBM       3
#define BT_TX_TEST_CHL_0                    0x00
#define BT_TX_TEST_CHL_39                   0x27
#define BT_TX_TEST_CHL_78                   0x4e

void btdrv_reduce_edge_chl_txpwr_set(bool btdrv_reduce_edge_chl_txpwr_flag)
{
    uint16_t gsg_nom_q;
    uint16_t gsg_nom_i;
    uint16_t dsg_nom;
    uint16_t gsg_edr_num;
    if (btdrv_reduce_edge_chl_txpwr_flag == false) {
        BTDIGITAL_REG_GET_FIELD(0xD0350308, 0x3FF, 0, gsg_nom_q);
        BTDIGITAL_REG_GET_FIELD(0xD0350308, 0x3FF, 10, gsg_nom_i);
        BTDIGITAL_REG_GET_FIELD(0xD0350344, 0x3FF, 0, dsg_nom);
        BTDIGITAL_REG_GET_FIELD(0xd0350370, 0x3ff, 0, gsg_edr_num);
        gsg_nom_q -= REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        gsg_nom_i -= REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        dsg_nom -= REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        gsg_edr_num -= REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        BTDIGITAL_REG_SET_FIELD(0xD0350344, 0x3FF, 0, dsg_nom);
        BTDIGITAL_REG_SET_FIELD(0xD0350308, 0x3FF, 0, gsg_nom_q);
        BTDIGITAL_REG_SET_FIELD(0xD0350308, 0x3FF, 10, gsg_nom_i);
        BTDIGITAL_REG_SET_FIELD(0xd0350370, 0x3ff, 0, gsg_edr_num);
    } else if (btdrv_reduce_edge_chl_txpwr_flag == true) {
        BTDIGITAL_REG_GET_FIELD(0xD0350308, 0x3FF, 0, gsg_nom_q);
        BTDIGITAL_REG_GET_FIELD(0xD0350308, 0x3FF, 10, gsg_nom_i);
        BTDIGITAL_REG_GET_FIELD(0xD0350344, 0x3FF, 0, dsg_nom);
        BTDIGITAL_REG_GET_FIELD(0xd0350370, 0x3ff, 0, gsg_edr_num);
        gsg_nom_q += REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        gsg_nom_i += REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        dsg_nom += REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        gsg_edr_num += REDUCE_EDGE_CHL_TXPWR_1P5_DBM;
        BTDIGITAL_REG_SET_FIELD(0xD0350344, 0x3FF, 0, dsg_nom);
        BTDIGITAL_REG_SET_FIELD(0xD0350308, 0x3FF, 0, gsg_nom_q);
        BTDIGITAL_REG_SET_FIELD(0xD0350308, 0x3FF, 10, gsg_nom_i);
        BTDIGITAL_REG_SET_FIELD(0xd0350370, 0x3ff, 0, gsg_edr_num);
    }
}

void btdrv_reduce_edge_chl_txpwr_signal_mode(const unsigned char *data)
{
    if(data[0] == 0x04 && data[1] == 0xff && data[3] == 0x18 && data[6] == 0x00 && (data[4] == BT_TX_TEST_CHL_0 || data[4] == BT_TX_TEST_CHL_78)
         && btdrv_reduce_edge_chl_txpwr_flag == false) {
        btdrv_reduce_edge_chl_txpwr_set(btdrv_reduce_edge_chl_txpwr_flag);
        btdrv_reduce_edge_chl_txpwr_flag = true;
    } else if ((data[0] == 0x04 && data[1] == 0xff && data[3] == 0x18 && btdrv_reduce_edge_chl_txpwr_flag == true)
        && (data[6] == 0x01 || (data[4] != BT_TX_TEST_CHL_0 && data[4] != BT_TX_TEST_CHL_78))) {
        btdrv_reduce_edge_chl_txpwr_set(btdrv_reduce_edge_chl_txpwr_flag);
        btdrv_reduce_edge_chl_txpwr_flag = false;
    }
}

void btdrv_reduce_edge_chl_txpwr_nosignal_bt_mode(const unsigned char *data)
{
    if(data[0] == 0x01 && data[1] == 0x87 && data[2] == 0xfc && data[3] == 0x1c && data[4] == 0x00 && (data[10] == BT_TX_TEST_CHL_0 || data[10] == BT_TX_TEST_CHL_78)
        && btdrv_reduce_edge_chl_txpwr_flag == false) {
        btdrv_reduce_edge_chl_txpwr_set(btdrv_reduce_edge_chl_txpwr_flag);
        btdrv_reduce_edge_chl_txpwr_flag = true;
    } else if(data[0] == 0x01 && data[1] == 0x87 && data[2] == 0xfc && data[3] == 0x1c && data[4] == 0x00 && data[10] != BT_TX_TEST_CHL_0 && data[10] != BT_TX_TEST_CHL_78
        && btdrv_reduce_edge_chl_txpwr_flag == true) {
        btdrv_reduce_edge_chl_txpwr_set(btdrv_reduce_edge_chl_txpwr_flag);
         btdrv_reduce_edge_chl_txpwr_flag = false;
    }
}

void btdrv_reduce_edge_chl_txpwr_nosignal_ble_mode(const unsigned char *data)
{
    if(data[0] == 0x01 && data[1] == 0x1e && data[3] == 0x03 && data[6] == 0x02 && (data[4] == BT_TX_TEST_CHL_0 || data[4] == BT_TX_TEST_CHL_39)
         && btdrv_reduce_edge_chl_txpwr_flag == false) {
        btdrv_reduce_edge_chl_txpwr_set(btdrv_reduce_edge_chl_txpwr_flag);
        btdrv_reduce_edge_chl_txpwr_flag = true;
    } else if (data[0] == 0x01 && data[1] == 0x1e && data[3] == 0x03 && data[6] == 0x02 && btdrv_reduce_edge_chl_txpwr_flag == true && data[4] != BT_TX_TEST_CHL_0 && data[4] != BT_TX_TEST_CHL_39) {
        btdrv_reduce_edge_chl_txpwr_set(btdrv_reduce_edge_chl_txpwr_flag);
        btdrv_reduce_edge_chl_txpwr_flag = false;
    }
}
#endif

#ifdef __HW_AGC__
void btdrv_hwagc_lock_mode(const unsigned char *data)
{
    if (data[0] == 0x01 && data[1] == 0x87 && data[2] == 0xfc && data[3] == 0x1c && data[4] == 01)
    {
        BTRF_REG_SET_FIELD(0x37D, 0xF, 7, 0x0);
    }
    else if (data[0] == 0x01 && data[1] == 0x87 && data[2] == 0xfc && data[3] == 0x1c && data[4] == 02)
    {
        BTRF_REG_SET_FIELD(0x37D, 0xF, 7, 0xF);
    }
}
#endif

void btdrv_dut_accessible_mode_manager(const unsigned char *data);

static unsigned int btdrv_rx(const unsigned char *data, unsigned int len)
{
    hal_intersys_stop_recv(HAL_INTERSYS_ID_0);
    if (len > 5 && data[0] == 0x04 && data[1] == 0xff &&
        data[3] == 0x01)
    {
        BT_DRV_TRACE(2, "%s", &data[5]);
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

#ifdef REDUCE_EDGE_CHL_TXPWR
    btdrv_reduce_edge_chl_txpwr_signal_mode(data);
    btdrv_reduce_edge_chl_txpwr_nosignal_ble_mode(data);
#endif

    return len;
}

////open intersys interface for hci data transfer
static bool hci_has_opened = false;

void btdrv_SendData(const uint8_t *buff, uint8_t len)
{
    if (hci_has_opened)
    {
        btdrv_tx_flag = 0;

        BT_DRV_TRACE(1, "%s", __func__);
        BT_DRV_DUMP("%02x ", buff, len);
        hal_intersys_send(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI, buff, len);

        while ((btdrv_dut_mode_enable == 0) && btdrv_tx_flag == 0);
    }
    else
    {
        // only for bridge mode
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
        BT_DRV_TRACE(0, "Failed to open intersys");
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

    hal_intersys_close(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI);
}

/*  btdrv power on or off the bt controller*/
void btdrv_poweron(uint8_t en)
{
    if (en) {
        hal_psc_bt_enable();
        hal_cmu_bt_clock_enable();
        hal_cmu_bt_reset_clear();
        hal_cmu_bt_module_init();
        btdrv_delay(5);
    } else {
        hal_cmu_bt_reset_set();
        hal_cmu_bt_clock_disable();
        hal_psc_bt_disable();
    }
}

void bt_drv_extra_config_after_init(void)
{
}

const uint16_t dc_iq_rf_set[][2] =
{
    {0x0024, 0x0070},      // dr tx gain4
    // trxon config
    {0x400b, 0x0001},      // pa_short_en dr		bit1 0; bit0 1;
    {0x4008, 0x1005},      //i2v_trx_mode dr	bit12 1; bit3 0; bit2 1;
    {0x002c, 0x660f},      //i2v_tx_mode		bit14 1;
    {0x000f, 0x0730},      //adc_pu lna_pd		bit11 0; bit10 1; bit5 1; bit4 1;
    {0x0011, 0x4100},      // rx mixer pd		bit9 0; bit8 1;
    // adc config
    {0x30E0, 0x0C38},      //adc corner
    {0x002C, 0x660F},      //rx gain
    {0x30DE, 0x0086},      //adc op1 stb
    {0x30E1, 0x0180},      //adc inres
    {0x4007, 0x0245},      //adc vin sel
    {0x002B, 0x1030},      //adc rstb
    // iqcal config
    {0x0093, 0x7FFB},      // iqcal pu		bit14:0
    {0x0094, 0x28BF},      // iqcal gain	bit13:0
    {0x009B, 0x7705},      // rfvco_ldo_vres
    {0x00CF, 0x4A00},      // pa_sel_cap_de
    {0x00CD, 0xf000},      // pa_sel_cap
    {0x1060, 0x0020},      // rf_sw_rx_en
    {0x009d, 0x1f04},
};

const uint32_t dc_iq_dig_store[] =
{
    0xD0220c00,
    0xD0350028,
    0xD035002C,
    0xD0330058,
    0xD0330060,
    0xD0330064,
    0xD0350334,
    0xD0350338,
    0xD035033C,
    0xD0340020,
};

void btdrv_tx_iq_manual_cal(void)
{
    uint32_t rf_store_tbl_size = ARRAY_SIZE(dc_iq_rf_set);
    uint16_t dciq_rf_local[rf_store_tbl_size];

    const uint16_t (*dciq_rf_set_p)[2];
    dciq_rf_set_p = &dc_iq_rf_set[0];
    uint32_t dciq_set_tbl_size = ARRAY_SIZE(dc_iq_rf_set);

    uint32_t dig_store_tbl_size = ARRAY_SIZE(dc_iq_dig_store);
    uint32_t dciq_dig_local[dig_store_tbl_size];

    uint16_t value = 0;
    uint32_t dig_value = 0;

    // rf reg store
    for(uint32_t i = 0; i < rf_store_tbl_size; i++) {
        btdrv_read_rf_reg(dc_iq_rf_set[i][0], &value);
        dciq_rf_local[i] = value;
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", dc_iq_rf_set[i][0], value);
    }

    // rf reg set
    for(uint32_t i = 0; i < dciq_set_tbl_size; i++) {
        btdrv_write_rf_reg(dciq_rf_set_p[i][0], dciq_rf_set_p[i][1]);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", dciq_rf_set_p[i][0], dciq_rf_set_p[i][1]);
    }

    // dig reg store
    for(uint32_t i = 0; i < dig_store_tbl_size; i++) {
        dig_value = BTDIGITAL_REG(dc_iq_dig_store[i]);
        dciq_dig_local[i] = dig_value;
        // BT_DRV_TRACE(2, "dig reg = %x,v = %x", dc_iq_dig_store[i], dig_value);
    }

    dc_iq_calib_2007();

    // rf reg restore
    for(uint32_t i = 0; i < rf_store_tbl_size; i++) {
        btdrv_write_rf_reg(dc_iq_rf_set[i][0], dciq_rf_local[i]);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", dc_iq_rf_set[i][0], dciq_rf_local[i]);
    }

    // dig reg restore
    for(uint32_t i = 0; i < dig_store_tbl_size; i++) {
        BTDIGITAL_REG_WR(dc_iq_dig_store[i], dciq_dig_local[i]);
        // BT_DRV_TRACE(2, "dig reg = %x,v = %x", dc_iq_dig_store[i], dciq_dig_local[i]);
    }
}

static void btdrv_spur_calib_by_efuse(void)
{
    uint16_t bt_dpa_lo_n = 0;
    uint16_t bt_dpa_lo_p = 0;
    uint16_t read_val = 0;

    pmu_get_efuse(PMU_EFUSE_PAGE_RESERVED_16, &read_val);
    if (getbit(read_val, 10)) {
        bt_dpa_lo_p = (read_val >> 5) & 0x1F;
        bt_dpa_lo_n = read_val & 0x1F;

        BT_DRV_TRACE(0,"%s, efuse 0x10:%x, bt_dpa_lo_p:%d, bt_dpa_lo_n:%d", __func__, read_val, bt_dpa_lo_p, bt_dpa_lo_n);

        BTRF_REG_SET_FIELD(0x406E, 0x1F, 10, bt_dpa_lo_p);
        BTRF_REG_SET_FIELD(0x406E, 0x1F, 5, bt_dpa_lo_p);
        BTRF_REG_SET_FIELD(0x406E, 0x1F, 0, bt_dpa_lo_n);
        BTRF_REG_SET_FIELD(0x406D, 0x1F, 10, bt_dpa_lo_n);
    }
}

struct RF_RCCAL_CAL_ITEM
{
    uint16_t reg;
    uint16_t mask;
    uint16_t shift;
};

const uint16_t rccal_rf_set[] =
{
    0xaa,
    0x66,
    0x14a,
    0x14b,
};

static const struct RF_RCCAL_CAL_ITEM rccal_cal_adc_cap[] =
{
    {0x0028, 0xFF, 7},
    {0x00F0, 0xFF, 7},
    {0x00F1, 0xFF, 7},
    {0x00F2, 0xFF, 7},
    {0x00F3, 0xFF, 7},
    {0x00F4, 0xFF, 7},
    {0x00F5, 0xFF, 7},
    {0x00F6, 0xFF, 7},
    {0x00F7, 0xFF, 7},
    {0x30A9, 0xFF, 7},
    {0x30AB, 0xFF, 7},
    {0x30AD, 0xFF, 7},
    {0x30AF, 0xFF, 7},
    {0x30A1, 0xFF, 7},
    {0x30A3, 0xFF, 7},
    {0x30A5, 0xFF, 7},
    {0x30A7, 0xFF, 7},
};

void btdrv_rxbb_rccal(void)
{
    uint16_t value = 0;
    uint16_t rccal_count = 0;
    const uint16_t base_count = 0xF1C;
    float quotient = 0.0f;
    float factor;
    uint16_t adc_cap;
    uint32_t dig_store;
    uint16_t wifi_reg_store = 0;

    uint32_t rf_store_tbl_size = ARRAY_SIZE(rccal_rf_set);
    uint16_t rccal_rf_local[rf_store_tbl_size];

    // wifi interface en
    btdrv_read_wifi_rf_reg(0x66, &wifi_reg_store);
    WIFIRF_REG_SET_FIELD(0x66, 0x7, 12, 0x7);
    // reg restore
    dig_store = BTDIGITAL_REG(0xD0220C00);
    for (uint32_t i = 0; i < rf_store_tbl_size; i++) {
        btdrv_read_wifi_rf_reg(rccal_rf_set[i], &value);
        rccal_rf_local[i] = value;
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", rccal_rf_set[i], value);
    }

    // start calib
    BTDIGITAL_REG_WR(0xD0220C00, 0x000A0080);       //rx on
    btdrv_delay(1);

    WIFIRF_REG_SET_FIELD(0xaa, 0x3, 0, 0x3);           //reg_rcosc_pu
    WIFIRF_REG_SET_FIELD(0x14a, 0xf, 8, 0x9);            //clk_en&start cal
    WIFIRF_REG_SET_FIELD(0x14b, 0x1, 9, 0x1);
    WIFIRF_REG_SET_FIELD(0x14b, 0x1, 8, 0x0);
    WIFIRF_REG_SET_FIELD(0x14b, 0x1, 8, 0x1);
    btdrv_delay(1);

    btdrv_read_wifi_rf_reg(0x206, &value);
    BT_DRV_TRACE(2, "%s rf_103=0x%x", __func__, value);
    //bit15: dig_rccal_finish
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

    for (uint32_t i = 0; i < ARRAY_SIZE(rccal_cal_adc_cap); i++) {
        BTRF_REG_GET_FIELD(rccal_cal_adc_cap[i].reg, rccal_cal_adc_cap[i].mask, rccal_cal_adc_cap[i].shift, adc_cap);
        adc_cap = (uint16_t)((adc_cap/factor) + 0.5);
        BTRF_REG_SET_FIELD(rccal_cal_adc_cap[i].reg, rccal_cal_adc_cap[i].mask, rccal_cal_adc_cap[i].shift, adc_cap);
    }

    exit:
    // rf reg restore
    for (uint32_t i = 0; i < rf_store_tbl_size; i++) {
        btdrv_write_wifi_rf_reg(rccal_rf_set[i], rccal_rf_local[i]);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", rccal_rf_set[i], rccal_rf_local[i]);
    }
    // reset
    BTDIGITAL_REG_WR(0xD0220C00, dig_store);
    btdrv_write_wifi_rf_reg(0x66, wifi_reg_store);
}

void bt_drv_calibration_init(void)
{
    btdrv_spur_calib_by_efuse();
    btdrv_rxbb_rccal();
#ifdef TX_IQ_CAL
    btdrv_tx_iq_manual_cal();
#endif
    btdrv_dpd_cal();
    btdrv_iqimb_mem();
}

void btdrv_start_bt(void)
{
    hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_52M);

    btdrv_common_init();

    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MCU_RF);

    // Symbol init should be done before power on BTC
    bt_drv_reg_op_global_symbols_init();
    /*reg controller crash dump*/
    hal_trace_crash_dump_register(HAL_TRACE_CRASH_DUMP_MODULE_BT, btdrv_btc_fault_dump);
    // rf interface pu
    bt_drv_rf_inf_enable_auto_power_down(false);
    bt_drv_rf_interface_pu(true);
    hal_iomux_power_on_switch(HAL_IOMUX_SWITCH_USER_BT, true);

#ifdef __BT_RAMRUN_NEW__
    bt_controller_open(NULL, NULL);
    BT_DRV_TRACE(1, "bt ramrun %s", BT_CONTROLLER_COMMIT_ID);
    BT_DRV_TRACE(1, "bt ramrun %s", BT_CONTROLLER_COMMIT_DATE);
    btdrv_delay(100);
#else
    // power on BT CPU
    btdrv_poweron(BT_POWERON);
    //config BTC default setting through HCI
#if defined(__USE_INTERSYS_HCI__)
    btdrv_reg_op_select_intersys();
#endif
    // load BTC patch
    btdrv_ins_patch_init();
#endif
#ifdef BTC_CPUDUMP_BASE
    btdrv_cpudump_clk_enable();
    btdrv_cpudump_enable();
#endif

#ifndef BT_PLD_SIMU
    // RF module init
    btdrv_rf_init();
    // Digital module init
    btdrv_digital_init();
    // calibration module init
    bt_drv_calibration_init();
#endif

    btdrv_hciopen();
    btdrv_hciprocess();
    btdrv_hcioff();

    // config BTC default setting by writing BTC SRAM directly
    bt_drv_reg_op_init();

    hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_32K);
}

const uint8_t hci_cmd_enable_dut[] =
{
    0x01, 0x03, 0x18, 0x00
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
    0x01, 0x05, 0x0c, 0x03, 0x02, 0x00, 0x02
};
const uint8_t hci_cmd_hci_reset[] =
{
    0x01, 0x03, 0x0c, 0x00
};

const uint8_t hci_cmd_inquiry_scan_activity[] =
{
    0x01, 0x1e, 0x0c, 0x04, 0x40, 0x00, 0x12, 0x00
};

const uint8_t hci_cmd_page_scan_activity[] =
{
    0x01, 0x1c, 0x0c, 0x04, 0x40, 0x00, 0x12, 0x00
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

// vco test
const uint8_t hci_cmd_start_bt_vco_test[] =
{
    0x01, 0xaa, 0xfc, 0x02, 0x00, 0x02
};
const uint8_t hci_cmd_stop_bt_vco_test[] =
{
    0x01, 0xaa, 0xfc, 0x02, 0x00, 0x04
};

const uint8_t hci_cmd_enable_ibrt_test[] =
{
    0x01, 0xb4, 0xfc, 0x01, 0x01
};

const uint8_t hci_cmd_set_ibrt_mode[] =
{
    0x01, 0xa2, 0xfc, 0x02, 0x01, 0x00
};

void btdrv_testmode_start(void)
{
#ifdef __BLE_NEW_SWAGC_MODE__
    bt_drv_reg_op_ble_sync_agc_mode_set(true);
#endif
}

void btdrv_testmode_end(void)
{
#ifdef __BLE_NEW_SWAGC_MODE__
    bt_drv_reg_op_ble_sync_agc_mode_set(false);
#endif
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
    memset(&hci_cmd_write_name[4], 0, sizeof(hci_cmd_write_name) - 4);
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
    memcpy(&hci_cmd_connect_device[4], addr, 6);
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
    if (btdrv_dut_mode_enable)
    {
        if (data[0] == 0x04 && data[1] == 0x03 && data[2] == 0x0b && data[3] == 0x00)
        {
#ifdef __IBRT_IBRT_TESTMODE__
            if (memcmp(&data[6], bt_addr, 6))
            {
                btdrv_disable_scan();
            }
#else
            btdrv_disable_scan();
#endif
            dut_connect_status = DUT_CONNECT_STATUS_CONNECTED;
        }
        else if (data[0] == 0x04 && data[1] == 0x05 && data[2] == 0x04 && data[3] == 0x00)
        {
            btdrv_enable_dut_again();
            dut_connect_status = DUT_CONNECT_STATUS_DISCONNECTED;
        }
    }
}

void btdrv_feature_default(void)
{
#ifdef __EBQ_TEST__
    const uint8_t feature[] = {0xBF, 0xFE, 0x4F, 0xFe, 0xdb, 0xFF, 0x5b, 0x87};
#else
    const uint8_t feature[] = {0xBF, 0xeE, 0x4D, 0xFe, 0xdb, 0xFf, 0x7b, 0x87};
#endif
    btdrv_send_cmd(HCI_DBG_SET_LOCAL_FEATURE_CMD_OPCODE, 8, feature);
    btdrv_delay(1);
}

void btdrv_hci_reset(void)
{
    btdrv_SendData(hci_cmd_hci_reset, sizeof(hci_cmd_hci_reset));
    btdrv_delay(350);
}

void btdrv_enable_nonsig_tx(uint8_t index)
{
    BT_DRV_TRACE(1, "%s\n", __func__);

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
    BT_DRV_TRACE(1, "%s\n", __func__);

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
static uint16_t vco_test_reg_val_d1 = 0;
#ifdef VCO_TEST_TOOL
static unsigned short vco_test_hack_flag = 0;
static unsigned short vco_test_channel = 0xff;

unsigned short btdrv_get_vco_test_process_flag(void)
{
    return vco_test_hack_flag;
}

bool btdrv_vco_test_bridge_intsys_callback(const unsigned char *data)
{
    bool status = false;
    if (data[0] == 0x01 && data[1] == 0xaa && data[2] == 0xfc && data[3] == 0x02)
    {
        status = true;
        vco_test_hack_flag = data[5];
        vco_test_channel = data[4];
    }

    return status;
}

void btdrv_vco_test_process(uint8_t op)
{
    if (op == 0x02) // vco test start
    {
        if (vco_test_channel != 0xff)
            btdrv_vco_test_start(vco_test_channel);
    }
    else if (op == 0x04) // vco test stop
    {
        btdrv_vco_test_stop();
    }
    vco_test_channel = 0xff;
    vco_test_hack_flag = 0;
}
#endif

void btdrv_vco_test_start(uint8_t chnl)
{
    if (!btdrv_vco_test_running)
    {
        btdrv_vco_test_running = true;
        btdrv_read_rf_reg(0xD1, &vco_test_reg_val_d1);

        btdrv_reg_op_vco_test_start(chnl);

        BTRF_REG_SET_FIELD(0xD1, 0x1, 9, 0); // Transmit signal without modulation
    }
}

void btdrv_vco_test_stop(void)
{
    if (btdrv_vco_test_running)
    {
        btdrv_vco_test_running = false;
        btdrv_reg_op_vco_test_stop();

        if (0 != vco_test_reg_val_d1)
        {
            btdrv_write_rf_reg(0xD1, vco_test_reg_val_d1);
        }
    }
}

void btdrv_stop_bt(void)
{
    bt_drv_rf_inf_enable_auto_power_down(true);
    bt_drv_rf_interface_pu(false);
    btdrv_poweron(BT_POWEROFF);
    hal_iomux_power_on_switch(HAL_IOMUX_SWITCH_USER_BT, false);
}

void btdrv_write_memory(uint8_t wr_type, uint32_t address, const uint8_t *value, uint8_t length)
{
    uint8_t buff[256];
    if (length == 0 || length > 128)
        return;
    buff[0] = 0x01;
    buff[1] = 0x02;
    buff[2] = 0xfc;
    buff[3] = length + 6;
    buff[4] = address & 0xff;
    buff[5] = (address & 0xff00) >> 8;
    buff[6] = (address & 0xff0000) >> 16;
    buff[7] = address >> 24;
    buff[8] = wr_type;
    buff[9] = length;
    memcpy(&buff[10], value, length);
    btdrv_SendData(buff, length + 10);
    btdrv_delay(2);
}

void btdrv_send_cmd(uint16_t opcode, uint8_t cmdlen, const uint8_t *param)
{
    uint8_t buff[256];
    buff[0] = 0x01;
    buff[1] = opcode & 0xff;
    buff[2] = (opcode & 0xff00) >> 8;
    buff[3] = cmdlen;
    if (cmdlen > 0)
        memcpy(&buff[4], param, cmdlen);
    btdrv_SendData(buff, cmdlen + 4);
}

//[26:0] 0x07ffffff
//[27:0] 0x0fffffff

uint32_t btdrv_syn_get_curr_ticks(void)
{
    uint32_t value;

    value = btdrv_reg_op_syn_get_curr_ticks();
    return value;
}

uint32_t btdrv_syn_get_cis_curr_time(void)
{
    uint32_t value;

    value = btdrv_reg_op_syn_get_cis_curr_time();
    return value;
}

#ifdef __SW_TRIG__

uint16_t Tbit_M_ori_flag = 200;
#define RF_DELAY 18

#define ROUNDDOWN(x) ((int)(x))
#define ROUNDUP(x) ((int)(x) + ((x - (int)(x)) > 0 ? 1 : 0))
#define ROUND(x) ((int)((x) + ((x) > 0 ? 0.5 : -0.5)))

uint16_t btdrv_Tbit_M_h_get(uint32_t Tclk_M, int16_t Tbit_M_h_ori)
{
    uint16_t Tbit_M_h;
    Tbit_M_h = Tbit_M_h_ori;
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, Tbit_M_h);
    return Tbit_M_h;
}

uint16_t btdrv_Tbit_M_get(uint32_t Tclk_M, uint16_t Tbit_M_h)
{
    uint16_t Tbit_M;
    if (Tbit_M_h % 2) /// if Tbit_M_h is odd
    {
        Tbit_M = (uint16_t)ROUNDUP(Tbit_M_h / 2) + 1;
    }
    else
    {
        Tbit_M = (uint16_t)ROUNDUP(Tbit_M_h / 2);
    }
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, Tbit_M);
    return Tbit_M;
}

extern "C" int32_t bt_syn_get_clkoffset(uint16_t conhdl)
{
    int32_t offset;

    if (conhdl >= 0x80)
        offset = bt_drv_reg_op_get_clkoffset(conhdl - 0x80);
    else
        offset = 0;

    return offset;
}

int32_t btdrv_slotoff_get(uint16_t conhdl, int32_t clkoff)
{
    int32_t slotoff;

    if (clkoff < 0)
    {
        slotoff = -(int32_t)ROUNDDOWN((-clkoff) / 2);
    }
    else
    {
        if (clkoff % 2)
        {
            slotoff = (int32_t)ROUNDUP(clkoff / 2) + 1;
        }
        else
        {
            slotoff = (int32_t)ROUNDUP(clkoff / 2);
        }
    }
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, slotoff);
    return slotoff;
}

int16_t btdrv_bitoff_get(uint16_t rxbit_1us, int32_t clkoff)
{
    int16_t bitoff;

    bitoff = rxbit_1us - 68 - RF_DELAY;
    BT_DRV_TRACE(1, "[%s] bitoff=%d\n", __func__, bitoff);
    if ((bitoff < 0) && (clkoff % 2))
    {
        bitoff += 624;
    }
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, bitoff);
    return bitoff;
}

uint8_t btdrv_clk_adj_M_get(uint16_t Tbit_M, int16_t bitoff)
{
    uint8_t clk_adj_M;

    if (bitoff >= Tbit_M)
    {
        clk_adj_M = 1;
    }
    else
    {
        clk_adj_M = 0;
    }
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, clk_adj_M);
    return clk_adj_M;
}

uint8_t btdrv_clk_adj_S_get(uint8_t clk_adj_M, uint16_t Tbit_M, int16_t bitoff)
{
    uint8_t clk_adj_S;

    if (clk_adj_M > 0)
    {
        int16_t temp = (bitoff - Tbit_M) * 2;
        if (temp > 624)
        {
            clk_adj_S = 1;
        }
        else
        {
            clk_adj_S = 0;
        }
    }
    else
    {
        clk_adj_S = 0;
    }
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, clk_adj_S);
    return clk_adj_S;
}

uint32_t btdrv_Tclk_S_get(uint32_t Tclk_M, uint8_t clk_adj_M,
                          uint8_t clk_adj_S, int32_t slotoff)
{
    uint32_t Tclk_S;
    Tclk_S = Tclk_M - slotoff * 2 + clk_adj_M + clk_adj_S;
    Tclk_S &= 0x0fffffff;
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, Tclk_S);
    return Tclk_S;
}

uint16_t btdrv_Tclk_S_h_get(uint8_t clk_adj_M, uint8_t clk_adj_S,
                            uint16_t Tbit_M, int16_t bitoff)
{
    uint16_t Tclk_S_h;
    if (clk_adj_M == 0)
    {
        Tclk_S_h = (Tbit_M - bitoff) * 2;
    }
    else
    {
        if (clk_adj_S == 1)
        {
            Tclk_S_h = (1248 - (bitoff - Tbit_M) * 2);
        }
        else
        {
            Tclk_S_h = (624 - (bitoff - Tbit_M) * 2);
        }
    }
    BT_DRV_TRACE(1, "[%s]:%d\n", __func__, Tclk_S_h);
    return Tclk_S_h;
}

void btdrv_sw_trig_tg_finecnt_set(uint16_t tg_bitcnt, uint8_t trig_route)
{
    btdrv_reg_op_sw_trig_tg_finecnt_set(tg_bitcnt, trig_route);
}

uint16_t btdrv_sw_trig_tg_finecnt_get(uint8_t trig_route)
{
    uint16_t finecnt = 0;
    finecnt = btdrv_reg_op_sw_trig_tg_finecnt_get(trig_route);
    return finecnt;
}

void btdrv_sw_trig_tg_clkncnt_set(uint32_t num, uint8_t trig_route)
{
    btdrv_reg_op_sw_trig_tg_clkncnt_set(num, trig_route);
}

void btdrv_sw_trig_slave_calculate_and_set(uint16_t conhdl, uint32_t Tclk_M, uint16_t Tbit_M_h_ori, uint8_t trig_route)
{
    uint16_t Tbit_M_h;
    uint16_t Tbit_M;
    uint16_t rxbit_1us;
    int16_t bitoff;
    int32_t clkoff;
    int32_t slotoff;
    uint8_t clk_adj_M;
    uint8_t clk_adj_S;
    uint32_t Tclk_S;
    uint32_t Tclk_S_h;

    Tbit_M_h = Tbit_M_ori_flag;
    Tbit_M = btdrv_Tbit_M_get(Tclk_M, Tbit_M_h);
    rxbit_1us = bt_drv_reg_op_rxbit_1us_get(conhdl);
    clkoff = bt_syn_get_clkoffset(conhdl);
    slotoff = btdrv_slotoff_get(conhdl, clkoff);
    bitoff = btdrv_bitoff_get(rxbit_1us, clkoff);
    clk_adj_M = btdrv_clk_adj_M_get(Tbit_M, bitoff);
    clk_adj_S = btdrv_clk_adj_S_get(clk_adj_M, Tbit_M, bitoff);
    Tclk_S = btdrv_Tclk_S_get(Tclk_M, clk_adj_M, clk_adj_S, slotoff);
    Tclk_S_h = btdrv_Tclk_S_h_get(clk_adj_M, clk_adj_S, Tbit_M, bitoff);

    btdrv_sw_trig_tg_clkncnt_set(Tclk_S, trig_route);
    btdrv_sw_trig_tg_finecnt_set(Tclk_S_h, trig_route);
    btdrv_sw_trig_en_set(trig_route);
    btdrv_reg_op_sw_trig_route_extra_set(trig_route);
}

void btdrv_sw_trig_master_set(uint32_t Tclk_M, uint16_t Tbit_M_h_ori, uint8_t trig_route)
{
    uint16_t Tbit_M_h;

    btdrv_sw_trig_tg_clkncnt_set(Tclk_M, trig_route);
    Tbit_M_h = btdrv_Tbit_M_h_get(Tclk_M, Tbit_M_h_ori);
    btdrv_sw_trig_tg_finecnt_set(Tbit_M_h, trig_route);
    btdrv_sw_trig_en_set(trig_route);
    btdrv_reg_op_sw_trig_route_extra_set(trig_route);
}

#endif

void bt_syn_cancel_tg_ticks(uint8_t trig_route)
{
#ifdef __SW_TRIG__
    btdrv_sw_trig_disable_set(trig_route);
#endif
}

static void btdrv_syn_set_tg_ticks(uint32_t num, uint8_t mode, uint16_t conhdl, uint8_t trig_route)
{
    if (mode == BT_TRIG_MASTER_ROLE)
    {
#ifdef __SW_TRIG__
        BT_DRV_TRACE(1, "[%s] __SW_TRIG__ conhdl=0x%x num=%d trig_route=%d\n", __func__, conhdl, num, trig_route);
        btdrv_sw_trig_master_set(num, Tbit_M_ori_flag, trig_route);
#else
        btdrv_reg_op_syn_set_tg_ticks_master_role();
#endif
    }
    else
    {
#ifdef __SW_TRIG__
        // uint16_t conhdl = btdrv_sync_sw_trig_get_conhdl();
        BT_DRV_TRACE(1, "[%s] __SW_TRIG__ conhdl=0x%x num=%d trig_route=%d\n", __func__, conhdl, num, trig_route);
        btdrv_sw_trig_slave_calculate_and_set(conhdl, num, Tbit_M_ori_flag, trig_route);
#else
        btdrv_reg_op_syn_set_tg_ticks_slave_role(num);
#endif
    }
}

// Can be used by master or slave
// Ref: Master bt clk
uint32_t bt_syn_get_curr_ticks(uint16_t conhdl)
{
    int32_t curr, offset;

    curr = btdrv_syn_get_curr_ticks();

    if (btdrv_is_link_index_valid(btdrv_conhdl_to_linkid(conhdl)))
        offset = bt_drv_reg_op_get_clkoffset(btdrv_conhdl_to_linkid(conhdl));
    else
        offset = 0;
    //    BT_DRV_TRACE(4,"[%s] curr(%d) + offset(%d) = %d", __func__, curr , offset,curr + offset);
    return (curr + offset) & 0x0fffffff;
}

void bt_syn_trig_checker(uint16_t conhdl)
{
}

// Can be used by master or slave
// Ref: Master bt clk
void bt_syn_set_tg_ticks(uint32_t val, uint16_t conhdl, uint8_t mode, uint8_t trig_route, bool no_link_trig)
{
    int32_t offset;
    uint8_t link_id = btdrv_conhdl_to_linkid(conhdl);
    if (no_link_trig == false)
    {
        if (HCI_LINK_INDEX_INVALID == link_id)
        {
            BT_DRV_TRACE(3, "%s,ERR INVALID CONHDL 0x%x!! ca=%p", __func__, conhdl, __builtin_return_address(0));
            return;
        }
    }
    if (btdrv_is_link_index_valid(link_id))
    {
        offset = bt_drv_reg_op_get_clkoffset(link_id);
    }
    else
    {
        offset = 0;
    }

#if !defined(__SW_TRIG__)
    btdrv_reg_op_syn_set_tg_ticks_linkid(link_id);
#endif

    if ((mode == BT_TRIG_MASTER_ROLE) && (offset != 0))
    {
        BT_DRV_TRACE(0, "ERROR OFFSET !!");
    }

#if !defined(__SW_TRIG__)
    val = val >> 1;
    val = val << 1;
    val += 1;
#endif

    bt_syn_cancel_tg_ticks(trig_route);
    BT_DRV_TRACE(4, "bt_syn_set_tg_ticks val:%d num:%d mode:%d conhdl:%02x", val, val - offset, mode, conhdl);
    btdrv_syn_set_tg_ticks(val, mode, conhdl, trig_route);
    bt_syn_trig_checker(conhdl);
}

void bt_syn_ble_set_tg_ticks(uint32_t val, uint8_t trig_route)
{
#ifdef __SW_TRIG__
    uint32_t clkncnt = 0;
    uint16_t finecnt = 0;

    btdrv_syn_clr_trigger(trig_route);
    btdrv_reg_op_bts_to_bt_time(val, &clkncnt, &finecnt);

    btdrv_sw_trig_tg_clkncnt_set(clkncnt, trig_route);
    btdrv_sw_trig_tg_finecnt_set(finecnt, trig_route);
    btdrv_sw_trig_en_set(trig_route);
    btdrv_reg_op_sw_trig_route_extra_set(trig_route);
#endif
}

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

// pealse use btdrv_is_link_index_valid() check link index whether valid
uint8_t btdrv_conhdl_to_linkid(uint16_t connect_hdl)
{
    // invalid hci handle,such as link disconnected
    if (connect_hdl < HCI_HANDLE_MIN || connect_hdl > HCI_HANDLE_MAX)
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

    for (i = 0; i < ARRAY_SIZE(pinmux_tport); i++)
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

void btdrv_nosig_set_max_power_level(void)
{
}

void btdrv_nosig_clear_max_power_level(void)
{
}

//tx level 0~64
//default tx power 10db - 20*log(d0350308(9:0)/2^d0350300(3:0))
//d0350308(19:10) (9:0) should the same
//d0350300(7:4\3:0) should the same
void btdrv_set_div_bdr_ble_txpower(uint8_t div, uint8_t power_level)
{
    uint32_t reg32 = 0;

    if(power_level >= (uint8_t)pow(2,div)){
        power_level = (uint8_t)pow(2,div);
    }else if(power_level){
        power_level += 1;
    }
    div += div<<4;
    reg32 = BTDIGITAL_REG(BESMDM_GFSK_DSG_DEN_ADDR);
    if((reg32 & 0xff) != div){
        reg32 &= ~0xff;
        reg32 |= div;
        BTDIGITAL_REG_WR(BESMDM_GFSK_DSG_DEN_ADDR, reg32);
    }

    if(power_level > 0x10) {
        power_level = 0x10;
        BT_DRV_TRACE(0,"In order to prevent PA saturation, power_level <= 0x10");
    }

    reg32 = BTDIGITAL_REG(BESMDM_GFSK_DSG_NOM_ADDR);
    reg32&=  ~0xfffff;
    reg32 |= (power_level << 10) | power_level;
    BTDIGITAL_REG_WR(BESMDM_GFSK_DSG_NOM_ADDR, reg32);
}

//tx level 0~64
//default tx power 10db - 20*log(d0350344(9:0)/2^d0350340(3:0))
void btdrv_set_div_edr_txpower(uint8_t div, uint8_t power_level)
{
    uint32_t reg32 = 0;

    if(power_level >= (uint8_t)pow(2,div)){
        power_level = (uint8_t)pow(2,div);
    }else if(power_level){
        power_level += 1;
    }
    reg32 = BTDIGITAL_REG(BESMDM_DPSK_DSG_DEN_ADDR);
    if((reg32 & 0xf) != div){
        reg32 &= ~0xf;
        reg32 |= div;
        BTDIGITAL_REG_WR(BESMDM_DPSK_DSG_DEN_ADDR, reg32);
    }

    if(power_level > 0x10) {
        power_level = 0x10;
        BT_DRV_TRACE(0,"In order to prevent PA saturation, power_level <= 0x10");
    }

    reg32 = BTDIGITAL_REG(BESMDM_DPSK_DSG_NOM_ADDR);
    reg32 &=  ~0x3ff;
    reg32 |= power_level;
    BTDIGITAL_REG_WR(BESMDM_DPSK_DSG_NOM_ADDR, reg32);
}

void btdrv_dpd_cal_2007F(void)
{
    uint32_t dpd_amp0_addr = DPD_AMP0_ADDR;
    uint32_t dpd_amp1_addr = DPD_AMP1_ADDR;
    uint32_t dpd_amp2_addr = DPD_AMP2_ADDR;
    uint32_t dpd_lim_amp_addr = DPD_LIM_AMP_ADDR;
    uint32_t dpd_ph0_addr = DPD_PH0_ADDR;
    uint32_t dpd_ph1_addr = DPD_PH1_ADDR;
    uint32_t dpd_ph2_addr = DPD_PH2_ADDR;
    uint32_t dpd_amp0_val = 0;
    uint32_t dpd_amp1_val = 0;
    uint32_t dpd_amp2_val = 0;
    uint32_t dpd_lim_amp_val = 0;
    uint32_t dpd_ph0_val = 0;
    uint32_t dpd_ph1_val = 0;
    uint32_t dpd_ph2_val = 0;

    besmdm_dpd_mem_write_setf(0x1);    // memory write en
    // ph0 ph1 ph2
    for (int i = 0; i < 128; i++) {
        dpd_ph0_addr = DPD_PH0_ADDR + (i * 4);
        dpd_ph1_addr = DPD_PH1_ADDR + (i * 4);
        dpd_ph2_addr = DPD_PH2_ADDR + (i * 4);
        BTDIGITAL_REG_WR(dpd_ph0_addr, dpd_ph0_val);
        BTDIGITAL_REG_WR(dpd_ph1_addr, dpd_ph1_val);
        BTDIGITAL_REG_WR(dpd_ph2_addr, dpd_ph2_val);
    }

    // lim_amp amp0
    for (int i = 0; i < 128; i++) {
        dpd_lim_amp_val = (i + 1) * 0x80;
        dpd_amp0_val = (i + 1) * 0x80;
        dpd_lim_amp_addr = DPD_LIM_AMP_ADDR + (i * 4);
        dpd_amp0_addr = DPD_AMP0_ADDR + (i * 4);
        if (i == 127) {
            dpd_lim_amp_val = 0x3FFF;
            dpd_amp0_val = 0x3FFF;
        }
        BTDIGITAL_REG_WR(dpd_lim_amp_addr, dpd_lim_amp_val);
        BTDIGITAL_REG_WR(dpd_amp0_addr, dpd_amp0_val);
    }

    // amp1
    for (int i = 0; i < 128; i++) {
        dpd_amp1_addr = DPD_AMP1_ADDR + (i * 4);
        dpd_amp1_val = (i + 1) * 0x80;
        if (i == 127) {
            dpd_amp1_val = 0x3FFF;
        }
        BTDIGITAL_REG_WR(dpd_amp1_addr, dpd_amp1_val);
    }

    // amp2
    for (int i = 0; i < 128; i++) {
        dpd_amp2_addr = DPD_AMP2_ADDR + (i * 4);
        dpd_amp2_val = (i + 1) * 0x80;
        if (i == 127) {
            dpd_amp2_val = 0x3FFF;
        }
        BTDIGITAL_REG_WR(dpd_amp2_addr, dpd_amp2_val);
    }

    besmdm_dpd_mem_write_setf(0x0);    // memory write dr
}

void btdrv_dpd_cal(void)
{
    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();

    // only for 2007F
    if ((chip_version == CHIP_VERSION_2007_B3) || (chip_version == CHIP_VERSION_2007_B4)) {
        btdrv_dpd_cal_2007F();
    }
}

void btdrv_iqimb_mem(void)
{
    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();

    // only for 2007F
    if ((chip_version == CHIP_VERSION_2007_B3) || (chip_version == CHIP_VERSION_2007_B4)) {
        uint32_t iqimb_mem_addr_base = BESMDM_INT_IQIMB2_MEM_BASE;

        besmdm_iqimb__2_en_setf(0x0);

        for (int i = 0; i <= 78; i++) {
            iqimb_mem_addr_base = BESMDM_INT_IQIMB2_MEM_BASE + (i * 4);
            BTDIGITAL_REG_WR(iqimb_mem_addr_base, 0);
        }

        besmdm_iqimb__2_en_setf(0x1);
    }
}