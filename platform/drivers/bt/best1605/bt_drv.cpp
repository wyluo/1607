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
#include "nvrecord_dev.h"
#ifdef BTC_CPUDUMP_BASE
#include "bt_drv_cpudump.h"
#endif

#ifdef __BT_RAMRUN_NEW__
#include "bt_drv_ramrun_symbol_1605.h"
#include "../../bt_controller/bt_controller.h"
#endif

#ifndef NOSTD
#include "math.h"
#endif
// CHIP related
#include "bt_drv_1605_internal.h"
#include "bt_drv_1605_config.h"
#include "bt_1605_reg_map.h"
#ifdef TX_IQ_CAL
#include "iqcorrect.h"
#endif
#ifdef RX_IQ_DUMP
#include "hal_btdump.h"
#include "bt_drv_rxdump.h"
#endif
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

const uint16_t dc_iq_rf_set_common[][2] =
{
    {0x0024, 0x0070}, // txgain table 3	bit7:5 3’b011;	bit4 1;

    {0x040b, 0x0301}, // pa_short_en dr		bit1 0; bit0 1;
    {0x0160, 0x00A0}, // adc_sel_dac_ic_dr bit7 1
    {0x000F, 0x0730}, // bt_sw_tx_en/dr bit9:8 11; adc_pu lna_pd bit11 0; bit10 1; bit5 1; bit4 1
    {0x0011, 0x4100}, // rx mixer pd		bit9 0; bit8 1;
    {0x002c, 0x660F}, // i2v_tx_mode		bit14 1;
    {0x0160, 0x00A0}, // rf_sw_rx_en/dr bit6:5 01
    {0x0011, 0x4100}, // rx mixer pd		bit9 0; bit8 1;
    {0x00BF, 0x0014}, // rx_i2v_pd
    // adc config
    {0x002C, 0x2807}, // rx gain
    {0x0095, 0x4838}, // adc_int2_cap,adc_vcm, adc_int2_cap,adc_vcm
    {0x00C2, 0x5F38}, // adc corner
    {0x00C1, 0xAD02}, // adc corner
    {0x0091, 0x6180}, // adc op1 stb adc op1 stb dr
    {0x0145, 0xC328}, // adc inres
    {0x0147, 0xC065}, // adc inres dr
    {0x0101, 0x00A0}, // adc att dr
    {0x0407, 0x0205}, // adc_overflow,adc_vin_sel dr
    {0x0409, 0x1600}, // dc vin sel0
    {0x0097, 0x2FF0}, // dvdd
    {0x0099, 0x303B}, // adc_bias5u
    {0x0501, 0x0010}, // mdll_clk
    {0x050D, 0x4000}, // mdll clk
    {0x0093, 0x0183}, // iqcal pu        bit14:0
    {0x0094, 0x3800}, // iqcal gain      bit13:0
};

const uint32_t dc_iq_dig_store[] =
{
    BT_BES_TESTMODE_ADDR,
    BESMDM_ONE_TONE_SET_GAIN_ADDR,
    BESMDM_ONE_TONE_SET_FREQ_ADDR,
    CMU_REG_58_ADDR,
    CMU_REG_60_ADDR,
    CMU_REG_64_ADDR,
    BESMDM_MIX_MODE_CONFIG_ADDR,
    BESMDM_ONE_TONE_ENERGY_GET_I_ADDR,
    BESMDM_ONE_TONE_ENERGY_GET_Q_ADDR,
};

void btdrv_tx_iq_manual_cal(void)
{
    uint32_t rf_store_tbl_size = ARRAY_SIZE(dc_iq_rf_set_common);
    uint16_t dciq_rf_local[rf_store_tbl_size];

    const uint16_t(*dciq_rf_set_p)[2];
    dciq_rf_set_p = &dc_iq_rf_set_common[0];
    uint32_t dciq_set_tbl_size = ARRAY_SIZE(dc_iq_rf_set_common);

    uint32_t dig_store_tbl_size = ARRAY_SIZE(dc_iq_dig_store);
    uint32_t dciq_dig_local[dig_store_tbl_size];

    uint16_t value = 0;
    uint32_t dig_value = 0;

    // rf reg store common
    for (uint32_t i = 0; i < rf_store_tbl_size; i++) {
        btdrv_read_rf_reg(dc_iq_rf_set_common[i][0], &value);
        dciq_rf_local[i] = value;
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", dc_iq_rf_set_common[i][0], value);
    }

    // rf reg set common
    for (uint32_t i = 0; i < dciq_set_tbl_size; i++) {
        btdrv_write_rf_reg(dciq_rf_set_p[i][0], dciq_rf_set_p[i][1]);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", dciq_rf_set_p[i][0], dciq_rf_set_p[i][1]);
    }

    // dig reg store
    for (uint32_t i = 0; i < dig_store_tbl_size; i++) {
        dig_value = BTDIGITAL_REG(dc_iq_dig_store[i]);
        dciq_dig_local[i] = dig_value;
        // BT_DRV_TRACE(2, "dig reg = %x,v = %x", dc_iq_dig_store[i], dig_value);
    }

    dc_iq_calib_1605();

    // rf reg restore common
    for (uint32_t i = 0; i < rf_store_tbl_size; i++) {
        btdrv_write_rf_reg(dc_iq_rf_set_common[i][0], dciq_rf_local[i]);
        // BT_DRV_TRACE(2, "rf reg = %x,v = %x", dc_iq_rf_set_common[i][0], dciq_rf_local[i]);
    }

    // dig reg restore common
    for (uint32_t i = 0; i < dig_store_tbl_size; i++) {
        BTDIGITAL_REG_WR(dc_iq_dig_store[i], dciq_dig_local[i]);
        // BT_DRV_TRACE(2, "dig reg = %x,v = %x", dc_iq_dig_store[i], dciq_dig_local[i]);
    }

}


#ifdef PMU_NTC_MONITOR
#define NTC_STABLE_CNT                  (5)
#define NTC_TIMER_PERIODIC_NORMAL_MS    (10000)

static void bt_temperature_comp_handler(void const *param);
osTimerDef(bt_temperature_comp_timer, bt_temperature_comp_handler);
static osTimerId bt_temperature_comp_timer_id = NULL;

static int bt_ntc_buf[NTC_STABLE_CNT] = {0, };
static uint32_t bt_ntc_idx = 0;

static POSSIBLY_UNUSED void btdrv_tx_power_temperature_compensate(int temperature)
{

}

#ifdef BT_TWO_POINT_MODE
static POSSIBLY_UNUSED void btdrv_2point_modulation_temperature_compensate(int temperature)
{
    static bool initial = false;
    static int initiaal_temperature = 0xFF;
    static uint32_t k_factor[9];
    uint16_t read_val_0_16 = 0;
    uint16_t read_val_17_18 = 0;
    uint16_t reg_2p_factor_k_addr1 = 0x1081;
    uint16_t reg_2p_factor_k_addr2 = 0x1089;
    uint32_t k_factor_comp_val = 0;
    uint16_t comp_time = 0;

    if (temperature > 25) {
        temperature = 25;
    }

    if (!initial) {
        initiaal_temperature = temperature;

        for (uint8_t chl = 0; chl <= 8; chl++) {
            if (chl > 7) {
                btdrv_read_rf_reg((reg_2p_factor_k_addr1 + chl + 1), &read_val_0_16);
                BTRF_REG_GET_FIELD((reg_2p_factor_k_addr2 + 6), 0x3, (chl - 8)*2, read_val_17_18);
                k_factor[chl] = (read_val_17_18 << 16) | read_val_0_16;
            } else {
                btdrv_read_rf_reg((reg_2p_factor_k_addr1 + chl), &read_val_0_16);
                BTRF_REG_GET_FIELD(reg_2p_factor_k_addr2, 0x3, chl*2, read_val_17_18);
                k_factor[chl] = (read_val_17_18 << 16) | read_val_0_16;
            }
        }

        initial = true;
    }

    if (abs(temperature - initiaal_temperature) > 10) {
        for (uint8_t chl = 0; chl <= 8; chl++) {
            comp_time = (uint16_t)(abs(temperature - initiaal_temperature) / 10 + 0.5f);
                if (temperature > initiaal_temperature) {
                    k_factor_comp_val = (uint32_t)((float)k_factor[chl] / (float)pow(1.03f, comp_time) + 0.5f);
                    k_factor[chl] = k_factor_comp_val;
                } else {
                    k_factor_comp_val = (uint32_t)((float)k_factor[chl] * (float)pow(1.03f, comp_time) + 0.5f);
                    k_factor[chl] = k_factor_comp_val;
                }

            if (chl > 7) {
                // reg_2p_factor_k_2: 0x1D reg_2p_factor_k_3: 0x1F
                btdrv_write_rf_reg((reg_2p_factor_k_addr1 + chl + 1), (k_factor_comp_val & 0xFFFF));
                BTRF_REG_SET_FIELD((reg_2p_factor_k_addr2 + 6), 0x3, (chl - 8)*2, ((k_factor_comp_val & 0x30000) >> 16));
            } else {
                // reg_2p_factor_k_0:0x13    reg_2p_factor_k_1:0x15
                btdrv_write_rf_reg((reg_2p_factor_k_addr1 + chl), (k_factor_comp_val & 0xFFFF));
                BTRF_REG_SET_FIELD(reg_2p_factor_k_addr2, 0x3, chl*2, ((k_factor_comp_val & 0x30000) >> 16));
            }
        }

        initiaal_temperature = temperature;
    }
}
#endif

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
        pmu_temperature_config(t_sum);
        // btdrv_tx_power_temperature_compensate(ctx.temperature);

#ifdef BT_TWO_POINT_MODE
        btdrv_2point_modulation_temperature_compensate(ctx.temperature);
#endif

        BT_DRV_TRACE(0,"%s, temperature: %d", __func__, t_sum);
    }
}

static void btdrv_temperature_comp(void)
{
    if (!bt_temperature_comp_timer_id){
        bt_temperature_comp_timer_id = osTimerCreate(osTimer(bt_temperature_comp_timer), osTimerPeriodic, NULL);
    }
    if (bt_temperature_comp_timer_id != NULL) {
        struct PMU_NTC_MONITOR_CTX_T pmu_ntc_monitor_ctx;
        struct PMU_NTC_CTX_T ctx;

        pmu_ntc_ctx_get(&ctx);
        for (uint8_t i = 0; i < NTC_STABLE_CNT; i++) {
            bt_ntc_buf[i] = ctx.temperature;
            bt_ntc_idx++;
        }

        pmu_ntc_monitor_ctx.interval_ms = NTC_TIMER_PERIODIC_NORMAL_MS;
        pmu_ntc_monitor_ctx.enable = true;
        pmu_ntc_monitor_register(PMU_NTC_USER_BT, &pmu_ntc_monitor_ctx);

        osTimerStart(bt_temperature_comp_timer_id, NTC_TIMER_PERIODIC_NORMAL_MS);
    }
}
#endif

#ifndef BTRF_ALREADY_INIT
struct RF_K_FACTOR_CAL_ITEM
{
    uint16_t reg;
    uint16_t val;
    uint16_t mask;
    uint16_t shift;
    uint16_t delay;
};

static const struct RF_K_FACTOR_CAL_ITEM f_factor_cal_rf_set[] =
{
    {0x1070, 0x0000, 0x0003,  3, 0},
    {0x01B9, 0x0001, 0x0001, 12, 0},
    {0x01B9, 0x0001, 0x0001, 10, 0},
    {0x01BA, 0x0001, 0x0001, 12, 0},
    {0x01BA, 0x0001, 0x0001, 10, 0},
    {0x01BA, 0x0000, 0x0001,  7, 0},
    {0x01C2, 0x0001, 0x0001,  0, 0},
    {0x01C1, 0x0040, 0x007F,  0, 0},
    {0x01B9, 0x0001, 0x0001, 11, 0},
    {0x01BA, 0x0001, 0x0001, 11, 1},

    {0x1038, 0x0000, 0x0001,  6, 1},
    {0x103B, 0x0001, 0x0001,  6, 1},    // cal_en
};

static void btdrv_k_factor_auto_calib(void)
{
#ifndef NOSTD
    uint32_t chl_num = 0;
    uint16_t value = 0;
    uint32_t k_factor_set_tbl_size = ARRAY_SIZE(f_factor_cal_rf_set);

    uint16_t dbg_reg6_val = 0;
    uint16_t dbg_reg7_val = 0;
    uint16_t dbg_reg8_val = 0;
    uint32_t cali_cnt1 = 0;
    uint32_t cali_cnt0 = 0;
    uint16_t cnt_en_time = 0;
    uint16_t vco_base1 = 0;
    uint16_t vco_base0 = 0;
    float cali_base_diff = 0;
    float cali_cnt = 0;
    uint16_t reg_2p_factor_k_addr1 = 0x1081;
    uint16_t reg_2p_factor_k_addr2 = 0x1089;
    float cap = 0;
    uint32_t reg_2p_factor_k = 0;
    uint32_t dig_reg_restore[2];
    uint16_t rfpll_lock_1 = 0;
    uint8_t cnt = 0;

    uint16_t k_factor_rf_local[k_factor_set_tbl_size];

    dig_reg_restore[0] = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    dig_reg_restore[1] = BTDIGITAL_REG(0xD0350320);

    BTDIGITAL_REG_SET_FIELD(0xd0350320, 0x1, 10, 0x0);

    BTRF_REG_SET_FIELD(0x103F, 0xFFF, 0, 0x2F);
    BTRF_REG_SET_FIELD(0x1040, 0x1FF, 0, 0x2F);
    btdrv_write_rf_reg(0x1042, 0x6BFF);
    BTRF_REG_SET_FIELD(0x1041, 0x1FF, 0, 0x2F);
    BTRF_REG_SET_FIELD(0x1043, 0x3FFF, 0, 0x2C28);
    BTRF_REG_SET_FIELD(0x118A, 0x3F, 0, 0x0);

    for (uint8_t chl = 0; chl < 9; chl++) {
        cnt = 0;
        chl_num = 0xA0000 + ((chl + 2) * 10);
        do {
            BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0);
            btdrv_delay(1);
            BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, chl_num);
            btdrv_delay(1);
            BTRF_REG_GET_FIELD(0x53, 0x1, 9, rfpll_lock_1);
            BT_DRV_TRACE(0,"chl_num=0x%x %d,", chl_num, cnt);

            cnt++;

            if (cnt > 2) {
                BT_DRV_TRACE(0,"chl_num=0x%x unlock,", 2402 + chl_num);
                goto exit;
            }
        } while(!rfpll_lock_1);

        // rf reg store
        for(uint32_t i = 0; i < k_factor_set_tbl_size; i++) {
            btdrv_read_rf_reg(f_factor_cal_rf_set[i].reg, &value);
            k_factor_rf_local[i] = value;
            // BT_DRV_TRACE(2, "rf reg = %x,v = %x", f_factor_cal_rf_set[i].reg, value);
        }

        // rf reg set
        for(uint32_t i = 0; i < k_factor_set_tbl_size; i++) {
            BTRF_REG_SET_FIELD(f_factor_cal_rf_set[i].reg, f_factor_cal_rf_set[i].mask,
            f_factor_cal_rf_set[i].shift, f_factor_cal_rf_set[i].val);
            btdrv_delay(f_factor_cal_rf_set[i].delay);
            // BT_DRV_TRACE(2, "rf reg = %x,v = %x", f_factor_cal_rf_set[i].reg, f_factor_cal_rf_set[i].val);
        }


        btdrv_read_rf_reg(0x5A, &dbg_reg6_val);
        btdrv_read_rf_reg(0xD0, &dbg_reg7_val);
        btdrv_read_rf_reg(0xD1, &dbg_reg8_val);

        cali_cnt0 = (((dbg_reg6_val & 0x1800) << 5) | dbg_reg7_val);
        cali_cnt1 = (((dbg_reg6_val & 0x6000) << 3) | dbg_reg8_val);
        BTRF_REG_GET_FIELD(0x1042, 0xFFF, 0, cnt_en_time);
        BTRF_REG_GET_FIELD(0x1043, 0x7F, 0, vco_base0);
        BTRF_REG_GET_FIELD(0x1043, 0x7F, 7, vco_base1);

        cali_base_diff = vco_base1 - vco_base0;

        cali_cnt = (cnt_en_time + 1) / 48;

        BT_DRV_TRACE(0,"cali_cnt1:%x, cali_cnt0=%x", cali_cnt1, cali_cnt0);

        if (cali_cnt1 > cali_cnt0) {
            cap = ((float)(cali_cnt1 - cali_cnt0) / cali_cnt / (float)(32 / 4 * cali_base_diff));
        } else {
            cap = ((float)(0x3FFFF - (cali_cnt0 - cali_cnt1)) / cali_cnt / (float)(32 / 4 * cali_base_diff));
        }

        reg_2p_factor_k = (uint32_t)(2*(1.5f / 512.0f) / cap * float(2 * pow(2, 20)));

        // BT_DRV_TRACE(0,"cali_cnt0 - cali_cnt1:%x, cali_cnt:%f, cali_base_diff:%f", (cali_cnt1 - cali_cnt0), (double)cali_cnt, (double)cali_base_diff);
        // BT_DRV_TRACE(0,"cap=%f  \n", (double)cap);
        // BT_DRV_TRACE(0,"reg_2p_factor_k=%d  \n", reg_2p_factor_k);

        if (chl > 7) {
            // reg_2p_factor_k_2: 0x1D reg_2p_factor_k_3: 0x1F
            btdrv_write_rf_reg((reg_2p_factor_k_addr1 + chl + 1), (reg_2p_factor_k & 0xFFFF));
            BTRF_REG_SET_FIELD((reg_2p_factor_k_addr2 + 6), 0x3, (chl - 8)*2, ((reg_2p_factor_k & 0x30000) >> 16));
        } else {
            // reg_2p_factor_k_0:0x13    reg_2p_factor_k_1:0x15
            btdrv_write_rf_reg((reg_2p_factor_k_addr1 + chl), (reg_2p_factor_k & 0xFFFF));
            BTRF_REG_SET_FIELD(reg_2p_factor_k_addr2, 0x3, chl*2, ((reg_2p_factor_k & 0x30000) >> 16));
        }
exit:
        // rf reg restore
        for (uint32_t i = 0; i < k_factor_set_tbl_size; i++) {
            btdrv_write_rf_reg(f_factor_cal_rf_set[i].reg, k_factor_rf_local[i]);
            // BT_DRV_TRACE(2, "rf reg = %x,v = %x", rccal_rf_set[i], rccal_rf_local[i]);
        }

        BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, dig_reg_restore[0]);
        BTDIGITAL_REG_WR(0xd0350320, dig_reg_restore[1]);
    }
#endif
}
#endif

#ifndef BTRF_ALREADY_INIT
struct RX_RCCAL_CALIB
{
    uint16_t rf_reg;
    uint16_t mask;
    uint16_t shift;
};

static struct RX_RCCAL_CALIB RX_RCCAL_CALIB_RF_REG_TBL[] =
{
    {0X10D0, 0x1FF, 7},
    {0x10C8, 0x1FF, 7},
    {0X10D0,  0x7F, 0},
    {0x10C8,  0x7F, 0},
    {0x02AA, 0x1FF, 7},
    {0x02AA,  0x7F, 0},
};

static void btdrv_rxbb_rccal(void)
{
    uint16_t value = 0;
    uint16_t rccal_count = 0;
    const uint16_t base_count = 0x1B56;
    float quotient = 0.0f;
    float factor;
    uint16_t read_val;
    uint8_t i;

    uint16_t rf_store_11;
    uint16_t rf_store_1007;

    btdrv_read_rf_reg(0x11, &rf_store_11);
    btdrv_read_rf_reg(0x1007, &rf_store_1007);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA0080);

    BTRF_REG_SET_FIELD(0x1007, 0x7, 5, 0x2);
    btdrv_delay(1);
    BTRF_REG_SET_FIELD(0x11, 0x3, 4, 0x3);           //reg_rcosc_pu
    BTRF_REG_SET_FIELD(0x1007, 0x3, 3, 0x3);         //reg_rccal_en
    btdrv_delay(1);

    btdrv_read_rf_reg(0x1006, &value);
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
        for (i = 0; i < ARRAY_SIZE(RX_RCCAL_CALIB_RF_REG_TBL); i++){
            if (RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg == 0x02AA) {
                idx *= 2;
            }
            BTRF_REG_GET_FIELD((RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg + idx), RX_RCCAL_CALIB_RF_REG_TBL[i].mask,
                RX_RCCAL_CALIB_RF_REG_TBL[i].shift, read_val);

            read_val = (uint16_t)((read_val / factor) + 0.5);

            if (read_val > RX_RCCAL_CALIB_RF_REG_TBL[i].mask) {
                read_val = RX_RCCAL_CALIB_RF_REG_TBL[i].mask;
            }

            BTRF_REG_SET_FIELD((RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg + idx), RX_RCCAL_CALIB_RF_REG_TBL[i].mask,
                RX_RCCAL_CALIB_RF_REG_TBL[i].shift, read_val);
            if (RX_RCCAL_CALIB_RF_REG_TBL[i].rf_reg == 0x02AA) {
                idx /= 2;
            }
        }
    }
exit:
    //reset
    btdrv_write_rf_reg(0x1007, rf_store_1007);
    btdrv_write_rf_reg(0x11, rf_store_11);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 00);
}
#endif

bool btdrv_get_two_point_mode_flag(void)
{
#ifdef BTRF_ALREADY_INIT
    return false;
#else
    bool two_point_mode_flag = false;
#ifdef BT_TWO_POINT_MODE
    uint16_t read_val = 0;

    pmu_get_efuse(PMU_EFUSE_PAGE_14, &read_val);
    two_point_mode_flag = getbit(read_val, 14);

    two_point_mode_flag = true;
#endif

    return two_point_mode_flag;
#endif
}

#ifdef RF_AM_CLK_EDGE_WORKROUND
static void btdrv_am_clk_edge_workaround(bool tx2p_hv_mode)
{
    static bool negedge;
    static bool initial = false;

    if (!initial) {
        negedge = !tx2p_hv_mode;
    }

    if (negedge && !tx2p_hv_mode) {
        BTRF_REG_SET_FIELD(0x103B, 0x1, 5, 0x0);
        bt_drv_reg_op_am_clk_edge_set(0x1);
        negedge = false;
    } else if (!negedge && tx2p_hv_mode) {
        BTRF_REG_SET_FIELD(0x103B, 0x1, 5, 0x1);
        bt_drv_reg_op_am_clk_edge_set(0x0);
        negedge = true;
    }
}
#endif

static void btdrv_increase_lna_gain_by_efuse(void)
{
    uint16_t read_val = 0;
    uint8_t idx = 0;
    uint16_t sw_agc_addr_base0 = 0x41;
    uint16_t sw_agc_addr_base1 = 0x39;
#ifdef __HW_AGC__
    uint16_t hw_agc_addr_base0 = 0x21D;
    uint16_t hw_agc_addr_base1 = 0x21E;
#endif

    pmu_get_efuse(PMU_EFUSE_PAGE_15, &read_val);

    if (((read_val >> 3) & 0x7) == 0x2) {
        for (idx = 0; idx < 8; idx++) {
            BTRF_REG_SET_FIELD((sw_agc_addr_base0 + idx), 0x1F, 0, 0x1F);
            BTRF_REG_SET_FIELD((sw_agc_addr_base1 + idx), 0xF, 2, 0xA);
#ifdef __HW_AGC__
            BTRF_REG_SET_FIELD((hw_agc_addr_base0 + (idx*3)), 0x1F, 0, 0x1F);
            BTRF_REG_SET_FIELD((hw_agc_addr_base1 + (idx*3)), 0xF, 2, 0xA);
#endif
        }
    }
}

void bt_drv_calibration_init(void)
{
#ifndef BTRF_ALREADY_INIT
    bool two_point_mode_flag = true;

    two_point_mode_flag = btdrv_get_two_point_mode_flag();

    btdrv_increase_lna_gain_by_efuse();

    btdrv_rxbb_rccal();
    if (two_point_mode_flag) {
        btdrv_k_factor_auto_calib();
    }
#ifdef TX_IQ_CAL
    dc_iq_calib_1605();
#endif
#ifdef RX_IQ_DUMP
    hal_btdump_clk_enable();
    btdrv_rx_iq_cal();
    hal_btdump_clk_disable();
#endif
#ifdef PMU_NTC_MONITOR
    btdrv_temperature_comp();
#endif
#endif // BTRF_ALREADY_INIT
}

void bt_drv_dump_rf_reg(void)
{
    uint16_t read_val = 0;

    TRACE(0, "%s start", __func__);
    // page1
    for (uint16_t i = 0; i <= 1017; i++) {
        btdrv_read_rf_reg(i, &read_val);
        TRACE_IMM(0,"0x%04x: 0x%04x", i, read_val);
        btdrv_delay(1);
    }

    // page2
    for (uint16_t i = 0; i <= 520; i++) {
        btdrv_read_rf_reg((0x1001 + i), &read_val);
        TRACE_IMM(0,"0x%04x: 0x%04x", ((0x1001) + i), read_val);
        btdrv_delay(1);
    }

    // page3
    for (uint16_t i = 0; i <= 184; i++) {
        btdrv_read_rf_reg((0x2001 + i), &read_val);
        TRACE_IMM(0,"0x%04x: 0x%04x", ((0x2001) + i), read_val);
        btdrv_delay(1);
    }

    TRACE(0, "%s done", __func__);
}

static void POSSIBLY_UNUSED bt_drv_dump_modem_reg(void)
{
    // 6e050000-6e050600
    uint32_t read_val = 0;

    for (uint16_t i = 0; i <= 384; i++) {
        read_val = BTDIGITAL_REG((CFG_MODEM_BASE_ADDR + (i << 2)));
        TRACE_IMM(0,"0x%08x: 0x%08x", (CFG_MODEM_BASE_ADDR + (i << 2)), read_val);
        btdrv_delay(1);
    }
}

void POSSIBLY_UNUSED bt_drv_log_power_off_reg_compare(void)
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

#ifdef BTRF_ALREADY_INIT
const static uint32_t btdrv_calib_dig_reg_addr[] =
{
    {BESMDM_REG_TX_DCCOMP_ADDR},
    {BESMDM_IQIMB2_ADDR},
    {BESMDM_REG_TX_DCCOMP2_H_ADDR},
    {BESMDM_TX_DFE_MODE_ADDR},
    {BESMDM_DFE_MODE_PACKAGE_ADDR},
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
}
#endif

void btdrv_start_bt(void)
{
#ifdef BTRF_ALREADY_INIT
    uint32_t btdrv_calib_dig_reg_val[ARRAY_SIZE(btdrv_calib_dig_reg_addr)];
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_52M);

#ifdef BTRF_ALREADY_INIT
    btdrv_backup_dig(btdrv_calib_dig_reg_addr, btdrv_calib_dig_reg_val, ARRAY_SIZE(btdrv_calib_dig_reg_addr));
#endif

    enum HAL_IOMUX_ISPI_OWNER_T ispi_owner;

#ifdef CHIP_SUBSYS_BTH
    ispi_owner = HAL_IOMUX_ISPI_OWNER_BTH;
#else
    ispi_owner = HAL_IOMUX_ISPI_OWNER_SYS;
#endif
    hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RF, ispi_owner);

    btdrv_common_init();
    // Symbol init should be done before power on BTC
    bt_drv_reg_op_global_symbols_init();
    /*reg controller crash dump*/
    hal_trace_crash_dump_register(HAL_TRACE_CRASH_DUMP_MODULE_BT, btdrv_btc_fault_dump);
    // rf interface pu
    bt_drv_rf_interface_pu(true);

    btdrv_poweron(BT_POWERON);
    //Select intersys mode before first HCI

#ifdef BT_EXT_LNA_PA
    int LNA_flag = 0, PA_flag = 0;
#ifdef BT_EXT_LNA
    LNA_flag = 1;
#endif
#ifdef BT_EXT_PA
    PA_flag = 1;
#endif
    btdrv_enable_rf_sw(LNA_flag, PA_flag);
#endif

#ifndef BT_PLD_SIMU
    // RF module init
    btdrv_rf_init();
    // Digital module init
    btdrv_digital_init();
    // calibration module init
    bt_drv_calibration_init();
#endif
    // Clear calib state by resetting the whole bt domain
    hal_cmu_bt_reset_set();
    btdrv_delay(2);
    hal_cmu_bt_sys_reset_clear();
    btdrv_delay(2);
#ifdef __BT_RAMRUN_NEW__
    bt_controller_open(NULL, NULL);
    BT_DRV_TRACE(1, "bt ramrun %s", BT_CONTROLLER_COMMIT_ID);
    BT_DRV_TRACE(1, "bt ramrun %s", BT_CONTROLLER_COMMIT_DATE);
    btdrv_delay(100);
#else
    hal_cmu_btc_ram_cfg();
    // power on BT CPU
    btdrv_poweron(BT_POWERON);
    // load BTC patch
    btdrv_ins_patch_init();
#ifdef BTC_ROM_RAM_BASE
    bt_drv_reg_op_set_sram_offset(BTC_ROM_RAM_BASE - SRAM_BASE_ADDR);
#endif
#endif
#ifdef BTC_CPUDUMP_BASE
    btdrv_cpudump_clk_enable();
    btdrv_cpudump_enable();
#endif

#ifdef MCU_WAKEUP_BT_V2
    hal_intersys_open(HAL_INTERSYS_ID_1, HAL_INTERSYS_MSG_HCI, NULL, NULL, false);
#endif //MCU_WAKEUP_BT_V2

    // TX power init
    bt_drv_tx_pwr_init();
    //Digital module init
    btdrv_digital_init();

#if defined(TX_IQ_CAL) && !defined(BTRF_ALREADY_INIT)
    dc_iq_reg_fullband();
#endif
    bes_1605_vco_workaround();

#ifdef BTRF_ALREADY_INIT
    btdrv_restore_dig(btdrv_calib_dig_reg_addr, btdrv_calib_dig_reg_val, ARRAY_SIZE(btdrv_calib_dig_reg_addr));
#endif

    // config BTC default setting through HCI
#if defined(__SYS_AS_MAIN__)
    bt_drv_reg_op_sel_btc_intersys(1);
    hal_cmu_btpcm_sel_cfg(1);
#endif

#ifdef RF_AM_CLK_EDGE_WORKROUND
    pmu_set_dig_set_volt_callback(btdrv_am_clk_edge_workaround);
#endif

    btdrv_hciopen();
    btdrv_hciprocess();
    btdrv_hcioff();

    // config BTC default setting by writing BTC SRAM directly
    bt_drv_reg_op_init();

#ifdef BT_RF_MODEM_REG_DUMP
    bt_drv_log_power_off_reg_compare();
#endif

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
}

void btdrv_testmode_end(void)
{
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
static uint32_t gsg_dphi_nom = 0;
static uint16_t vco_test_reg_val_24 = 0;

void btdrv_vco_test_start(uint8_t chnl)
{
    if (!btdrv_vco_test_running)
    {
        btdrv_vco_test_running = true;
        gsg_dphi_nom = besmdm_gsg_dphi_nom_bt_getf();
        btdrv_read_rf_reg(0x24, &vco_test_reg_val_24);

        btdrv_reg_op_vco_test_start(chnl);

        // Transmit signal without modulation
        besmdm_gsg_dphi_nom_bt_setf(0);
        BTRF_REG_SET_FIELD(0x24, 0x1, 4, 0x1);     //tx gain dr idx3
    }
}

void btdrv_vco_test_stop(void)
{
    if (btdrv_vco_test_running)
    {
        btdrv_vco_test_running = false;
        btdrv_reg_op_vco_test_stop();

        besmdm_gsg_dphi_nom_bt_setf(gsg_dphi_nom);
        btdrv_write_rf_reg(0x24, vco_test_reg_val_24);
    }
}

void btdrv_stop_bt(void)
{
    // rf interface pd
    bt_drv_rf_interface_pu(false);
    /*unregister BT crash dump*/
    hal_trace_crash_dump_register(HAL_TRACE_CRASH_DUMP_MODULE_BT, NULL);

    btdrv_poweron(BT_POWEROFF);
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
