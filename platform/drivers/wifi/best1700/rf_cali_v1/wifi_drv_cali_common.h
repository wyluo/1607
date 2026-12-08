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
#ifndef __WIFI_DRV_CALI_COMMON_H__
#define __WIFI_DRV_CALI_COMMON_H__

#ifdef __cplusplus
extern "C" {
#endif


#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"

#include "patch.h"
#include "wifi_rf_test_def.h"
#include "wifi_drv_rf_init.h"
#include "wifi_drv.h"

/*********************** macro **********************/
#define SHMEM_9_BYMCU_FOR_BLOCKACC            0x72047000
#define SHMEM_9_BYWIFI_FOR_BLOCKACC           0x5c00

#define SHMEM_8_BYMCU_FOR_BLOCKACC            0x72046000
#define SHMEM_8_BYWIFI_FOR_BLOCKACC           0x5800

#define SHMEM_7_BYMCU_FOR_TXMEM               0x72044000
#define SHMEM_7_BYWIFI_FOR_TXMEM              0x5000

#define SHMEM_6_BYMCU_FOR_FDIQ                0x72042000 // 8kB
#define SHMEM_6_BYWIFI_FOR_FDIQ               0x4800

#define SHMEM_5_BYMCU_FOR_FDIQMEM             0x72040000 // 8kB
#define SHMEM_5_BYWIFI_FOR_FDIQMEM            0x4000

#define SHMEM_4_BYMCU_FOR_RXMEMDUMP           0x72038000 // 32kB
#define SHMEM_4_BYWIFI_FOR_RXMEMDUMP          0x2000

#define SHMEM_WIFI_MEMORY_MODE_OFFSET         0x8000

#define WIFI_CALI_RECORD_CH_NUM_2G           2 //2g
#define WIFI_CALI_RECORD_CH_NUM_5G           2 //5g

#define WIFI_PA_I_CALI_NUM_2G                1 //2g

#define WIFI_RX_DC_RES_NUM                   24 //2g or 5g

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

typedef enum HWDPD_MODE_ENUM {
    TRIANGLE_DUR_512_16384 = 0,
    TRIANGLE_DUR_512_2048,
    TRIANGLE_DUR_512_1024,
    TRIANGLE_DUR_MAX,

} HWDPD_MODE_ENUM_E;

/*********************** struct **********************/

typedef struct WIFI_CALI_DATA_S
{
    uint32_t crc32;

    // uint32_t cali_flag_one;
    // uint32_t cali_flag_two;//reserve

    //dac
    uint16_t dac_i_way_result[11][2];//11:reg num; 2(0:reg name; 1:reg value)
    uint16_t dac_q_way_result[11][2];

    //rc
    // float fD_rc_rst;
    uint16_t cali_rst_rc[2][28];//5(0:2g20m;1:5g20m); 28(0~24:0x10d9~0x10f1; 25:0x8f; 26:0x2e1 [7:0]; 27:0x2e1 [13:8];)
    /********************** 2g rst *************************/
    //rx dc 2g
    uint16_t rx_dc_ana_rst_2g[1][WIFI_RX_DC_RES_NUM];//2(0:20m;); 24(0x280~0x28f);
    uint32_t rx_dc_dig_rst_2g[1][WIFI_RX_DC_RES_NUM];//2(0:20m;); 24(0x72c03e00~0x72c03e54);

#if WIFI_RF_RECORD_STEP3_DATA
    //record 2g dpd,dc,iq data
    uint16_t ch_2g[WIFI_CALI_RECORD_CH_NUM_2G][2];            //2(0:en; 1:ch)
    uint16_t dpd_compresion_2g[WIFI_CALI_RECORD_CH_NUM_2G][6];//7(L5~L0: 0x3f4 ~ 0x3ef
    uint32_t dpd_tbl_2g[WIFI_CALI_RECORD_CH_NUM_2G][256];     //256(0x72c03700 ~ 0x72c03afc)
    uint32_t dc_2g[WIFI_CALI_RECORD_CH_NUM_2G][6];            //6(L5~L0: 0x72c034dc ~ 0x72c034c8)
    uint32_t iq_2g[WIFI_CALI_RECORD_CH_NUM_2G][6];            //6(L5~L0: 0x72c034c4 ~ 0x72c034b0)
#endif
    //pa i 2g
    uint16_t pa_i_result_2g[WIFI_PA_I_CALI_NUM_2G];//0x18[9:0]; 2(0:result; 1:reserve)


#if WIFI_RF_RECORD_COMPRESION_DATA
    uint16_t ch_compresion[2];            //1(0:en; 1:ch)
    uint16_t data_compresion;             //L5: 0x3f4
#endif

    /********************** 5g rst *************************/
    //rx dc 5g
    uint16_t rx_dc_ana_rst_5g[1][WIFI_RX_DC_RES_NUM];//1(0:20m;); 24(0x280~0x28f);
    uint32_t rx_dc_dig_rst_5g[1][WIFI_RX_DC_RES_NUM];//1(0:20m;);  24(0x72c03e00~0x72c03e54);

#if WIFI_RF_RECORD_STEP3_DATA
    //record 5g dpd,dc,iq data
    uint16_t ch_5g[WIFI_CALI_RECORD_CH_NUM_5G][2];            //2(0:en; 1:ch)
    uint16_t dpd_compresion_5g[WIFI_CALI_RECORD_CH_NUM_5G][6];//7L5~L0: 0x3f4 ~ 0x3ef;
    uint32_t dc_5g[WIFI_CALI_RECORD_CH_NUM_5G][6];            //6(L5~L0: 0x72c034dc ~ 0x72c034c8)
    uint32_t iq_5g[WIFI_CALI_RECORD_CH_NUM_5G][6];            //6(L5~L0: 0x72c034c4 ~ 0x72c034b0)
#endif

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

/********************** extern *************************/
//dac
extern WIFI_CALI_DATA g_wf_cali_mem;
extern WIFI_CALI_DATA *g_wf_cali;

/********************* interface ***********************/
uint32_t SHMEM_ADDR_CONVERT(uint32_t in_addr);

int wifi_drv_cali_heap_init(uint32_t cali_malloc_size);

void wifi_drv_cali_heap_deinit(void);

void* wifi_drv_cali_heap_malloc(uint32_t malloc_size);

void wifi_drv_cali_heap_free(void * prt);

int wifi_cali_switch_ch_and_bw(uint16_t channel, uint16_t bandwidth, uint8_t band);

int wifi_cali_start_notify(uint8_t cali_status);

int wifi_cali_stop_notify(uint8_t cali_status);

void wifi_cali_ask_roc(bool roc_en, uint16_t *p_roc_channel);

void wifi_cali_to_stack_init(WIFI_CALI_STACK_OPS_T *ops);

void wifi_dac_cali_write_result(void);

void wifi_cali_rc_cacult_record(float fD, uint16_t result_index);

void wifi_cali_rc_result_enable(void);

void wifi_cali_rxdc_result_enable(void);

void wifi_cali_pa_i_result_record(uint16_t channel, uint16_t rst_index);

int wifi_cali_result_crc_check(void);

void wifi_cali_result_crc_update(void);

void wifi_cali_connnect_progress(uint16_t channel, uint8_t bandwidth, bool remain_ch, uint8_t band);

void wifi_cali_disconnect_progress(void);

void wifi_cali(uint16_t cali_step, uint16_t channel, uint8_t band);

uint8_t *wifi_get_save_dpd_cali_result(void);

void wifi_drv_cali_set_invalid_ch(uint8_t channel);

void wifi_drv_cali_reset_cali_data(void);

WIFI_CALI_STATUS_E wifi_cali_get_status(void);

void wifi_cali_set_status(WIFI_CALI_STATUS_E cali_status, bool trace_en);

void wifi_cali_print_status_addr(void);

/********************wifi dynamic calibration function start*******************************/
void wifi_cali_init(void);

void wifi_cali_deinit(void);

void wifi_cali_running(bool running);

void wifi_dynamic_cali_en(bool dynamic_en);

void wifi_dynamic_cali_start(void);

void wifi_dynamic_cali_stop(void);

void wifi_cali_set_enable_flag(uint32_t flag, bool enable);

void wifi_drv_clear_cali_flag(void);

uint32_t wifi_cali_get_enable_flag(void);

/******************wifi tx calibration function satrt**************************/
void wifi_rf_set_tpc_level_1700(uint16_t level);

void wifi_tpc_txdgain_com0_en(bool enable);

#if WIFI_TB_TPC_EN //tpc
void wifi_tpc_use_hwtpc(void);

void wifi_tb_tpc_gain_comp_en(bool enable);
#endif

void wifi_cali_step3_channel_diff_cfg(uint16_t cahnnel); // recover 2g 5g diff cfg at step3 cali,eg:0x15d(2g:0xcbb,5g:0x1000)

int wifi_cali_dpd_1700(uint16_t channel);

void wifi_cali_hw_dpd_table_2g(int8_t level_sel);

void wifi_cali_write_dpd_linear_table_2g(void);

void wifi_cali_write_dpd_linear_table_adjust(void);

void print_3dpdtables();
/******************wifi tx calibration dump function satrt**************************/

void BlockAcc_config(uint16_t blockNum, uint8_t TxEn);

void dump_to_sharemem4(uint32_t len);

uint32_t* shmem7tx_dpdloop_shmem4rxdump_notstop(const uint32_t *p_txmemsrc, uint32_t n_txmemlen,
                                                      uint32_t n_rxdumplen, uint8_t b_ifiqsplit);
uint32_t* shmem7tx_dpdloop_shmem4rxdump(const uint32_t *p_txmemsrc, uint32_t n_txmemlen, uint32_t n_rxdumplen,
                                              uint8_t b_ifiqsplit, uint8_t b_ifprintdump,uint32_t n_printlen);
uint32_t* shmem7tx_dpdloop_shmem89_blockacc(const uint32_t *p_txmemsrc, uint32_t n_txmemlen,
                                                  uint32_t n_rxblks, uint8_t b_ifprintdump);
void preset_3dpd_tables_trigger_hwdpd();

/******************wifi tx calibration algorithm function satrt**************************/

int32_t cal_energy_BlockAcc(int32_t* p_st, int len, int step);

int32_t calc_tone_power_blockacc(int32_t* p_st, int len);

void singletone_gen(uint32_t* txsingletone, int fs, int fc, short length, short amp);

#ifdef __cplusplus
}
#endif

#endif

