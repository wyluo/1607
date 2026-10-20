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
#ifndef __WIFI_DRV_CALI_COMMON_H__
#define __WIFI_DRV_CALI_COMMON_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "patch.h"
#include "plat_addr_map.h"
#include "wifi_drv_cali_rc.h"
#include "wifi_rf_test_def.h"
#include "wifi_drv_cali_vco_linearity.h"
/*********************** macro **********************/
#define cal_dc_num 16

#define N_TXIQ 4

#define SHMEM_9_BYMCU_FOR_BLOCKACC            0x7204f000
#define SHMEM_9_BYWIFI_FOR_BLOCKACC           0x5c00

#define SHMEM_8_BYMCU_FOR_BLOCKACC            0x7204e000
#define SHMEM_8_BYWIFI_FOR_BLOCKACC           0x5800

#define SHMEM_7_BYMCU_FOR_TXMEM               0x7204c000
#define SHMEM_7_BYWIFI_FOR_TXMEM              0x5000

#define SHMEM_4_BYMCU_FOR_RXMEMDUMP           0x72040000
#define SHMEM_4_BYWIFI_FOR_RXMEMDUMP          0x2000

#define SHMEM_WIFI_MEMORY_MODE_OFFSET         0x8000

#define WIFI_CALI_MCU_SRAM_RX                 0x200e0000 //mcu 64k rx
#define WIFI_CALI_MCU_SRAM_TX                 0x200f0000 //mcu 64k tx
#define WIFI_CALI_MCU_SRAM_DPD_XCORR          0x200ec000 //mcu x correlation

#define WIFI_CALI_DIG_SRAM_RX                 0x18000    //dig 64k rx
#define WIFI_CALI_DIG_SRAM_TX                 0x10000    //dig 64k tx
#define WIFI_CALI_DIG_SRAM_DPD_XCORR          0x1b000    //dig dpd x correlation


/*SHAREMEN ADDR BASE*/
#define LOOP_MEM_SEL_SHMEM4                   (1 << 4)
#define LOOP_MEM_SEL_SHMEM5                   (1 << 5)
#define LOOP_MEM_SEL_SHMEM6                   (1 << 6)
#define LOOP_MEM_SEL_SHMEM7                   (1 << 7)
#define LOOP_MEM_SEL_SHMEM8                   (1 << 8)
#define LOOP_MEM_SEL_SHMEM9                   (1 << 9)
#define LOOP_MEM_SHMEM_NUM                    6

#define N_TXIQ 4

#define WIFI_CALI_RECORD_CH_NUM_2G            2 //2g
#define WIFI_CALI_RECORD_CH_NUM_5G            2 //5g

#define WIFI_CALI_FEM_PDT_NUM                 13

#define WIFI_VCO_LINEARIT_CALI_ROW_NUM        8
#define WIFI_VCO_LINEARIT_CALI_COL_NUM        3

#define WIFI_RX_RC_CALI_NUM                   6 //2g, 5g and 6g
#define WIFI_RX_RC_RES_NUM                    WIFI_CALI_RC_I2V_CAP_NUM + WIFI_CALI_RC_ADC_CAP_NUM + WIFI_CALI_RC_ADC_RIN_CSEL_NUM //2g and 5g

#define WIFI_PA_I_CALI_NUM_2G                 2 //2g
#define WIFI_PA_I_CALI_NUM_5G                 5 //5g
#define WIFI_PA_I_CALI_NUM_6G                 2 //6g

#define WIFI_TX_CAP_CALI_CH_NUM_2G            3 //2g
#define WIFI_TX_CAP_CALI_RESULT_REG_NUM_2G    3 //2g

#define WIFI_CONFIG_REG_5G_NUM                40 //5g
#define WIFI_IQ_RES_NUM_5G                    17 //5g

#define WIFI_RX_DC_CALI_5G_NUM                5  //5g and 6g
#define WIFI_RX_DC_RES_NUM                    16 //2g or 5g

#define MAX_TPC_LEVEL                         5  //tpc level 5
#define TX_POWER_RANGE                        25 //5 * 5 1st 5:The adiacent two tpc level tx power diff is 5dBm,;2nd 5:tpc have 6 level.

/*********************** enum **********************/
typedef enum WIFI_CALI_STATUS_ENUM {
    WIFI_CALI_STATUS_STEP1 = 0,
    WIFI_CALI_STATUS_STEP2,
    WIFI_CALI_STATUS_STEP3,
    WIFI_CALI_STATUS_FREQOFT,
    WIFI_CALI_STATUS_RFPLL,
    WIFI_CALI_STATUS_BPPLL,
    WIFI_CALI_STATUS_IDLE,
    WIFI_CALI_STATUS_MAX,

} WIFI_CALI_STATUS_E;

typedef enum WIFI_TPC_LEVEL_NUM {
    WIFI_TPC_LEVEL_0 = 0,
    WIFI_TPC_LEVEL_1,
    WIFI_TPC_LEVEL_2,
    WIFI_TPC_LEVEL_3,
    WIFI_TPC_LEVEL_4,
    WIFI_TPC_LEVEL_5,
    WIFI_TPC_LEVEL_INVALID = 0xFF,
} WIFI_TPC_LEVEL_E;

typedef enum {
    WIFI_PWR_BACKOFF_0_0DB    = 0,     /* 0.0 dB */
    WIFI_PWR_BACKOFF_0_5DB    = 5,     /* 0.5 dB */
    WIFI_PWR_BACKOFF_1_0DB    = 10,    /* 1.0 dB */
    WIFI_PWR_BACKOFF_1_5DB    = 15,    /* 1.5 dB */
    WIFI_PWR_BACKOFF_2_0DB    = 20,    /* 2.0 dB */
    WIFI_PWR_BACKOFF_2_5DB    = 25,    /* 2.5 dB */
    WIFI_PWR_BACKOFF_3_0DB    = 30,    /* 3.0 dB */
    WIFI_PWR_BACKOFF_3_5DB    = 35,    /* 3.5 dB */
    WIFI_PWR_BACKOFF_4_0DB    = 40,    /* 4.0 dB */
    WIFI_PWR_BACKOFF_4_5DB    = 45,    /* 4.5 dB */
    WIFI_PWR_BACKOFF_4_6DB    = 46,    /* 4.6 dB */
    WIFI_PWR_BACKOFF_4_8DB    = 48,    /* 4.8 dB */
    WIFI_PWR_BACKOFF_5_0DB    = 50,    /* 5.0 dB */
    WIFI_PWR_BACKOFF_5_2DB    = 52,    /* 5.2 dB */
    WIFI_PWR_BACKOFF_5_5DB    = 55,    /* 5.5 dB */
    WIFI_PWR_BACKOFF_5_6DB    = 56,    /* 5.6 dB */
    WIFI_PWR_BACKOFF_6_0DB    = 60,    /* 6.0 dB */
    WIFI_PWR_BACKOFF_6_5DB    = 65,    /* 6.5 dB */
    WIFI_PWR_BACKOFF_6_8DB    = 68,    /* 6.8 dB */
    WIFI_PWR_BACKOFF_7_0DB    = 70,    /* 7.0 dB */
    WIFI_PWR_BACKOFF_7_5DB    = 75,    /* 7.5 dB */
    WIFI_PWR_BACKOFF_7_8DB    = 78,    /* 7.8 dB */
    WIFI_PWR_BACKOFF_8_0DB    = 80,    /* 8.0 dB */
    WIFI_PWR_BACKOFF_8_5DB    = 85,    /* 8.5 dB */
    WIFI_PWR_BACKOFF_9_0DB    = 90,    /* 9.0 dB */
    WIFI_PWR_BACKOFF_9_5DB    = 95,    /* 9.5 dB */
    WIFI_PWR_BACKOFF_10_0DB   = 100,   /* 10.0 dB */
    WIFI_PWR_BACKOFF_10_5DB   = 105,   /* 10.5 dB */
    WIFI_PWR_BACKOFF_11_0DB   = 110,   /* 11.0 dB */
    WIFI_PWR_BACKOFF_11_5DB   = 115,   /* 11.5 dB */
    WIFI_PWR_BACKOFF_14_5DB   = 145,   /* 14.5 dB */
    WIFI_PWR_BACKOFF_15_5DB   = 155,   /* 15.5 dB */
} WIFI_PWR_BACKOFFT_E;

/*********************** struct **********************/
typedef struct WIFI_TX_POWER_SET_S
{
    uint32_t power_level_base;
    uint16_t old_channel;
} WIFI_TX_POWER_SET_T;

typedef struct {
    uint16_t ana_tbl_row_num;
    uint16_t dig_tbl_row_num;
} wifi_rf_tbl_row_info_t;

typedef struct WIFI_CALI_DATA_S
{
    uint32_t crc32;
    //dac
    uint16_t dac_i_way_result[11][2];//11:reg num; 2(0:reg name; 1:reg value)
    uint16_t dac_q_way_result[11][2];
    //vco linearity
    uint16_t vco_linearity_result_2g[WIFI_VCO_LINEARIT_CALI_ROW_NUM][WIFI_VCO_LINEARIT_CALI_COL_NUM];
    WIFI_VCO_LINEARITY_RST_T vco_linearity_rst_5g_6g;
    //rc
    // float fD_rc_rst;
    uint16_t cali_rst_rc[WIFI_RX_RC_CALI_NUM][WIFI_RX_RC_RES_NUM];//(0:2g20m; 1:5g20m;
                                //(0~16:0x23B~24B; 17:0x318; 18~34:0x22A~23A)

    /********************** 2g rst *************************/
    //rx dc 2g
    uint16_t rx_dc_ana_rst_2g[WIFI_RX_DC_RES_NUM];// 24(0x280~0x28f);
    uint32_t rx_dc_dig_rst_2g[WIFI_RX_DC_RES_NUM];// 24(0x72c03e00~0x72c03e54);

    //tx_cap 2g
    uint16_t tx_cap_result_2g[WIFI_TX_CAP_CALI_CH_NUM_2G][WIFI_TX_CAP_CALI_RESULT_REG_NUM_2G];////0x0362[4:0],0x035e[12:3],0x035d[4:0]

    //pa i 2g
    uint16_t pa_i_result_2g[WIFI_PA_I_CALI_NUM_2G];//0x99[4:0]; 2(0:result; 1:reserve)

    /********************** 5g rst *************************/
    //rx dc 5g
    uint16_t rx_dc_ana_rst_5g[WIFI_RX_DC_CALI_5G_NUM][WIFI_RX_DC_RES_NUM];// 24(0x2c0~0x2e3);
    uint32_t rx_dc_dig_rst_5g[WIFI_RX_DC_CALI_5G_NUM][WIFI_RX_DC_RES_NUM];// 24(0x72c03e00~0x72c03e54);

    //pa i 5g
    uint16_t pa_i_result_5g[WIFI_PA_I_CALI_NUM_5G + WIFI_PA_I_CALI_NUM_6G];//0x0278 reg_wifi_pa_5g_vcas_i_sel[5:1]

} WIFI_CALI_DATA;

typedef struct WIFI_CALI_STACK_OPS_S
{
    void *env;

    // Request MACHW to switch to a specified channel and bandwidth
    int (*switch_ch_and_bw)(void *env, uint16_t channel, uint16_t bandwidth, uint8_t band);

    // Notify that RF calibration prepare to start
    int (*rf_cali_start)(void *env, uint8_t cali_status);

    // Notify that RF calibration is completed
    int (*rf_cali_stop)(void *env, uint8_t cali_status);

    // Update tx power in real time after update power table
    int (*update_tx_power)(void *env, bool dummy);

    // Request to prevent or allow wifi to go to sleep
    void (*prevent_sleep)(void *env, bool set);

    // Dr open trx path
    int (*rf_cali_trx_en)(void *env, bool en);

    // Ask roc
    void (*ask_roc)(void *env, bool roc_en, uint16_t *p_roc_channel);

} WIFI_CALI_STACK_OPS_T;

typedef struct power_rule_s {
    uint8_t  rf_cap_set;      // RF capability set ID (e.g., RF_CAP_SET_0 ~ RF_CAP_SET_5)
    uint8_t  band;            // Frequency band (e.g., BAND_2G4)
    uint8_t  target_level;    // Target power level (-1 acts as a wildcard)
    uint16_t ch_start;        // Start of the channel range (-1 acts as a wildcard)
    uint16_t ch_end;          // End of the channel range
    int16_t  rst_db;          // Target lookup power
} power_rule_t;

typedef struct level_rule_s {
    uint8_t  rf_cap_set;
    uint8_t  max_level;
    uint8_t  min_level;
} level_rule_t;
/********************** extern *************************/
extern WIFI_CALI_DATA g_wf_cali_mem;
extern WIFI_CALI_DATA *g_wf_cali;

/********************* interface ***********************/
uint32_t SHMEM_ADDR_CONVERT(uint32_t in_addr);

void wifi_cali_to_stack_init(WIFI_CALI_STACK_OPS_T *ops);

void wifi_cali_ask_roc(bool roc_en, uint16_t *p_roc_channel);

int wifi_cali_switch_ch_and_bw(uint16_t channel, uint16_t bandwidth, uint8_t band);

WIFI_CALI_STATUS_E wifi_cali_get_status(void);

void wifi_cali_set_status(WIFI_CALI_STATUS_E cali_status, bool trace_en);

void wifi_cali_print_status_addr(void);

int wifi_drv_cali_set_tx_power(int max_power, int target_power);

uint8_t *wifi_cali_get_save_dpd_cali_result(void);

int wifi_cali_result_crc_check(void);

void wifi_cali_result_crc_update(void);

void wifi_dac_cali_write_result(void);

void wifi_cali_rc_result_enable(void);

void wifi_cali_rxdc_result_enable(void);

void wifi_cali_tx_cap_2g(void);

void wifi_cali_tx_pa_i_2g(void);

void wifi_cali_tx_pa_i_5g(void);

void wifi_cali_2g_pa_i_result_enable(void);

void wifi_cali_5g_pa_i_result_enable(void);

void wifi_cali_reset_cali_data(void);

/********************wifi dynamic calibration function start*******************************/
void wifi_dynamic_cali_en(bool dynamic_en);

void wifi_dynamic_cali_start(void);

void wifi_dynamic_cali_stop(void);

void wifi_cali_init(void);

void wifi_cali_deinit(void);

void wifi_dynamic_cali_flag_set(uint32_t flag, bool enable);

uint32_t wifi_dynamic_cali_flag_get(void);

void wifi_dynamic_cali_clear_cali_flag(void);

/******************wifi tx calibration function satrt**************************/

void wifi_rf_set_tpc_level(uint16_t level);

void wifi_txdgain_com0_en(bool enable);

void wifi_txdgain_com1_en(bool enable);

void wifi_txdgain_com2_en(bool enable);

void wifi_txdgain_com3_en(bool enable);

void wifi_txdgain_all_en(bool enable);

#if WIFI_TB_TPC_EN //tpc
void wifi_tpc_use_hwtpc(void);

void wifi_tb_tpc_gain_comp_en(bool enable);
#endif

void wifi_cali_adc_240M_cfg();

void wifi_cali_write_dpd_linear_table(void);

void wifi_cali_write_dpd_linear_table_adjust(void);

void print_3dpdtables();

/******************wifi tx calibration algorithm function satrt**************************/
void singletone_gen(uint32_t* txsingletone, int fs, int fc, short length, short amp);

uint8_t wifi_cali_get_max_level(uint8_t rf_cap, uint8_t level_rules_count, const level_rule_t level_rules[]);

uint8_t wifi_cali_get_min_level(uint8_t rf_cap, uint8_t level_rules_count, const level_rule_t level_rules[]);

int16_t wifi_cali_find_rst_db(uint8_t rf_cap, uint8_t band, uint8_t level,
                  uint16_t channel, uint8_t power_rules_count, const power_rule_t power_rules[]);

void wifi_cali_iq_by_phaseshift(float Z_1[], float Z_2[], float phi1, float phi2, uint8_t level_sel);

/******************wifi cali**************************/
void wifi_cali_channel_set(uint16_t channel);

uint16_t wifi_cali_channel_get(void);

uint8_t wifi_cali_band_get(void);

void wifi_cali_band_set(uint8_t band);

void wifi_low_latency_status_set(bool enable);

bool wifi_low_latency_status_get(void);

void wifi_drv_cali_set_invalid_ch(uint8_t channel);

void wifi_cali_connnect_progress(uint16_t channel, uint8_t bandwidth, bool remain_ch, uint8_t band);

void wifi_cali_disconnect_progress(void);

void wifi_cali(uint16_t cali_step, uint16_t channel, uint8_t band);

void mat_trans(float *mat_in, float *mat_out, int m, int n);

void mat_trans_d(double *mat_in, double *mat_out,int m,int n);

void mat_mul(float *mat1_in, float *mat2_in, float *mat_out, int m, int n ,int k);

void mat_mul_d(double *mat1_in, double *mat2_in, double *mat_out, int m, int n, int k);

void inv2(float *A, float *B);

int invN(float A[][N_TXIQ], float B[][N_TXIQ], int n);

double my_pow_n(double x, int n);

double myPow(double x, int n);

void inv_n(double *A, double *B, int n);

void inv_n_f(float *A, float *B, int n);

void mat_mul_dxd2d(double *mat1_in, double *mat2_in, double *mat_out, int m, int n, int k);

uint8_t *wifi_get_save_dpd_cali_result(void);

void wifi_drv_cali_reset_cali_data(void);
#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_CALI_COMMON_H__

